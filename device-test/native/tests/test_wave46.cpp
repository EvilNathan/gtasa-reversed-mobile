// Differential A/B wave 46: upgrade parsial gelombang 16 --
// cluster lifecycle RwEngine badevice.cpp (6) + bawines2.cpp
// (4) = 10 simbol. HEAD ab3364e, verified 12.636/18.265.
//
// Asal parsial/tidak: proposals/renderware/core-pipe-driver.md
// memberi tier P ke RwEngineStop/Start/Term ("jalur guard/
// fpSystem stub saja"), _rwDeviceRegisterPlugin/
// _rwOpenGLSystem/_rwOpenGLGetEngineWindowHeight ("subset
// request murni; sisanya device/OS-screen"), dan tier X ke
// RwEngineClose/Open/Init ("lifecycle engine/device utuh,
// destruktif global") serta _rwOpenGLRasterShowRaster
// ("present/swap render-target nyata"). Dengan stub saja
// badan-badan ini tidak teramati penuh: urutan+argumen
// request fpSystem, snapshot registry engineTKList yang
// diteruskan ke Init/DeInitObject, salinan staticGlobals
// <-> heap pada Open/Close, 13 registrasi modul Init
// (ukuran/id/ctor/dtor persis + posisi _rwPipeAttach),
// unwind tiap tahap gagal, opcode rqSwapBuffers + commit
// atomik mainPointer ShowRaster, dan pemetaan RQCaps ->
// _rwSetES2TextureType semuanya bisa salah diam-diam di
// balik return/state akhir yang kebetulan sama. Upgrade
// gelombang ini: sink diganti perekam model lewat slot GOT
// ke-38 impor (_rwerror/RwErrorSet, Init/DeInitObject,
// RwImageSetGamma, _rwDeviceGetHandle, _rwFreeListEnable,
// String/Memory/FileSystem/PluginRegistry Open+Close,
// _rwPipeAttach, _rwPluginRegistryAddPlugin,
// _rwDeviceRegisterPlugin, RwRasterRegisterPlugin,
// _rwOpenGLOpen/Close, _rwSetES2TextureType,
// _rwOpenGLSetInitialRenderState/RenderStateClose,
// _rwOpenGLIm2DOpen, _rwOpenGLSetStandards,
// _rwOpenGLGetMaxSupportedTextureSize, OS_ScreenGetWidth/
// Height, emu_Is/Swap/BindAltRenderTarget,
// emu_ArraysProcessQueue, OS_MutexObtain/Release,
// RenderQueue::Finish/Process/Flush,
// RQRenderTarget::Select; panggilan PLT TERAMATI di
// source/game/Renderer/{RwDevice,BaWinEs2}.cpp) di kedua
// DSO (pola wave37-45; slot rev "rev_<mangled>", fallback
// nama mangled polos), ditambah perekam fpSystem/
// rwmalloc/rwfree yang di-seed lewat blok RwGlobals
// fabrikasi per sisi (RwEngineInstance menunjuk blok
// adapter; layout 0x288 RwDevice.h). Statik TU yang tidak
// bisa di-seed langsung (staticGlobals/engineTKList/
// engineInstancesOpened) ditetapkan ke nilai dikenal lewat
// probe RwEngineClose/Open/Term/Start (diklaim di case-nya
// sendiri) dan dibaca balik lewat snapshot Instance +
// probe _rwGetNumEngineInstances + snapshot registry di
// perekam; ctor/dtor modul dinormalisasi ke nama kanonis
// lewat alamat pair yang di-resolve, bukan dibandingkan
// mentah antar-DSO. Perilaku di seberang sink (device GL/
// OS-screen/present nyata, isi plugin registry asli)
// bukan badan fungsi-fungsi ini dan tidak diklaim di sini;
// semantik perekam (preset return per request/tahap,
// req4 menulis pola RwDevice, req11 mengisi stdFunc,
// rwmalloc memberi blok adapter) adalah definisi sink
// adapter, dinyatakan eksplisit, dan model-check per
// skrip memastikan kedua sisi yang sama-sama no-op/gagal
// seeding tidak lulus diam-diam. _rwOpenGLGetEngine-
// WindowHeight 4-byte adalah tail-branch ke
// OS_ScreenGetHeight: klaimnya dibuktikan log perekam
// GOT + return preset (pola wave44).
//
// Alasan termurah sesudah wave45: tepat 10 simbol, satu
// blok RwGlobals fabrikasi + satu RenderQueue fabrikasi,
// tanpa file/JNI/konteks GL/infra baru, dan menutup sisa
// badevice.cpp (6) + bawines2.cpp (4; 4 sisanya sudah
// diklaim gelombang lama). Pembanding yang ditolak:
// PC_GrassRenderer 8 (DrawTriPlants render atomik/RpAtomic
// hidup per simbol jauh lebih mahal), CustomCarPlateMgr
// 10 (pembuatan texture/raster + charset file), CFileLoader
// 11 (stream RwStream/clump hidup), CAEAudioHardware 12
// (context OpenAL + beat-info), p2core _rxPipelineOpen/
// Close+RxPipelineExecute 3 dari 4 (di bawah batas cluster
// sendirian; state instanced pipeline), callback Vehicle
// 8 (traversal RwObject/RwFrame, alasan wave45), CCheat
// (tail-branch tanpa slot GOT, alasan wave39-45), NVEvent
// (nama storage slot rev belum terverifikasi, alasan
// wave37), RwIm2D/CFont (alasan wave32/33), sisa jpeg
// controller (checkpoint pipeline hidup, alasan wave39),
// deflate/trees zlib (layout DeflateState rev tak
// kompatibel ABI), png_image_* (pipeline simplified-API +
// longjmp), layer mpg123 + OpenAL capture/source-v (state
// decoder/context hidup), NvAPKInit/Size/Close (JNIEnv
// hidup / stub divergen, alasan wave41), RQ Draw*/texture-
// target-shader/rqInit/SwapBuffers (alasan wave42),
// CdStream eecdstream_osw (thread/state cdstream),
// EmuRenderTarget/barstate (state GL/cache _ZL hidup),
// OALSource/OALBuffer (context OpenAL hidup),
// InteriorShop/BreakObject/clouds/fluff (dunia/render
// hidup), skeleton Rs* (state _ZL preset-view orig tidak
// ter-seed, alasan wave44), baintogl/basprigl
// _rwOpenGLRaster* (state raster/GL hidup), ImplShader/
// EmuShader (shader closet + compile + lighting hidup),
// RQES2Texture/Shader (objek texture/shader + cache
// hidup), CGlass/C3dMarkers/CMirrors (dunia/render hidup),
// im3dpipe platform (sink RxPipelineCreate/Lock/
// AddFragment/Unlock, alasan wave45), callback
// CClumpModelInfo (pohon RwFrame + plugin offset, alasan
// wave45), pipeline CustomBuilding (RxPipeline node/
// fragment + env-map), RwRenderState (state cache _ZL +
// sink GL jauh lebih banyak), OpenGLLights (di bawah
// batas, state lampu GL), CShadowCamera (raster/camera RW
// hidup), TextureDatabaseRuntime (streaming/file/texture
// DB hidup), dan PlantMgr/PostEffects/WaterLevel (dunia/
// render hidup).
//
// Klaim file ini: 10 simbol, 10 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.891 baris / 1.890 nama unik, klaim
// qualified mangled@addr dihitung klaim namanya; sesudah
// file ini sisa 1.881 baris), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w46_engine_stop     RwEngineStop                 0x26ED28
//   w46_engine_start    RwEngineStart                0x26EDC8
//   w46_engine_close    RwEngineClose                0x26EEB0
//   w46_engine_open     RwEngineOpen                 0x26EF70
//   w46_engine_term     RwEngineTerm                 0x26F150
//   w46_engine_init     RwEngineInit                 0x26F19C
//   w46_register_plugin _rwDeviceRegisterPlugin      0x242F2C
//   w46_opengl_system   _rwOpenGLSystem              0x242F74
//   w46_show_raster     _rwOpenGLRasterShowRaster    0x2430B0
//   w46_window_height   _rwOpenGLGetEngineWindowHeight 0x2431B8
//
// Cakupan cabang:
// - Stop: req18 hasil diabaikan (0) -> DeInitObject
//   (snapshot registry {648,648,0,0,null,null}) -> req3
//   return 7 diteruskan apa adanya, status 3->2; req3
//   gagal -> _rwerror(0x18,3)+RwErrorSet, status utuh.
// - Start: req2 -> InitObject -> RwImageSetGamma(gamma
//   blok) -> req17 hasil diabaikan -> status 3; InitObject
//   null + req3 sukses -> return 0 tanpa error; + req3
//   gagal -> error req3; req2 gagal -> error req2, nol
//   InitObject.
// - Close: req1 sukses -> Instance pindah ke staticGlobals
//   dengan isi salinan persis (status ditulis 1 sesudah
//   salin), rwfree(blok lama), opened-- terprobe; req1
//   gagal -> error req1, Instance/isi/opened utuh.
// - Open: sukses (req4 menulis dOpenDevice, req0 params,
//   req11 stdFunc 29, opened++, status 2, Instance=heap);
//   req4+req11 gagal tidak membatalkan (error dicatat,
//   tetap sukses); req0 gagal -> rollback salinan ke
//   staticGlobals + rwfree(heap), opened tak naik; params
//   null -> error 0x80000016; device null -> return 0
//   tanpa error; rwmalloc null -> error 0x80000013 arg
//   648; status != 1 -> error 0x80000001; Instance null
//   dipulihkan ke staticGlobals dulu (status 1 sukses,
//   status 3 sesudah probe Start gagal).
// - Term: opened != 0 -> return 0 nol sink; opened == 0
//   -> PluginRegistryClose, FileSystemClose, MemoryClose
//   berurutan (StringClose TIDAK dipanggil), status 0.
// - Init: flags 0 -> _rwFreeListEnable(1) + AllocReal/
//   FreeReal terpasang; flags 1 -> Enable(0) + wrapper
//   (dibuktikan memanggilnya: rwmalloc(entrySize),
//   rwfree(entry)+return freeList); urutan String/Memory/
//   FileSystem/PluginRegistryOpen, 13 AddPlugin
//   (size/id/ctor/dtor/copy=null persis, _rwPipeAttach
//   di antara id 0x409 dan 0x40A), DeviceRegisterPlugin,
//   status 1, resArenaInitSize; gagal String (tanpa
//   cleanup), Memory/FileSystem/PluginRegistry (unwind
//   terbalik), AddPlugin negatif (semua tetap didaftar,
//   DeviceRegisterPlugin short-circuit tidak dipanggil),
//   PipeAttach negatif, DeviceRegisterPlugin gagal;
//   status != 0 -> return 0 sesudah Enable/alloc/free/
//   resArena ditulis, nol tahap Open.
// - RegisterPlugin: RwRasterRegisterPlugin(0x28,0x40C,
//   ctor=_rwGLRasterContextCtor,null,null), offset preset
//   0x40/0/-1 disimpan ke RasterExtOffset apa adanya,
//   return offset>=0.
// - OpenGLSystem: req0 hasil _rwOpenGLOpen diteruskan
//   sebagai boolean; req1/3 sink close; req2 kombinasi
//   RQCaps[5]/[4]/[3] (urutan panggilan 11,12,10, yang
//   terakhir menang) + SetInitialRenderState; req4 salin
//   RwDevice 0x68 persis + Im2DOpen(out) +
//   dgGGlobals.memFuncs=in; req5/10/15 tulis int; req6
//   mode {width,height,32,1} dan numIn!=0 -> 0; req7/8/
//   9/18 no-op return 1; req11 SetStandards(out,numIn);
//   req19 max texture; req22 uint16=2 byte atas utuh;
//   req12/13/14/16/17/20/21/-1/23 -> return 0 nol sink.
// - ShowRaster: skipFrame>0 dan <0 -> decrement, nol
//   opcode; skipFrame=0 -> opcode 46 di cursor sebelum
//   mutex, curQueueingCommand=46, commit mainPointer
//   += delta, mutex on/off, Process hanya non-multiThread,
//   Flush hanya mainPointer+0x400 > queueEnd (termasuk
//   batas persis tidak flush); alt-target swap di awal
//   dan bind/select di ekor, Finish + ArraysProcessQueue(0)
//   selalu, argumen diabaikan.
// - WindowHeight: return preset OS_ScreenGetHeight
//   (1080/0/-5) + log perekamnya.
//
// Kalau slot GOT sink mana pun tidak ada di salah satu
// DSO (panggilan BL langsung / nama slot rev beda dari
// dua kandidat) atau global seeding tidak ter-resolve,
// setup gagal eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT ke-38 sink di
// kedua DSO, nama slot rev-nya, resolusi global seeding
// di orig, dan nilai awal engineInstancesOpened=0 /
// engineTKList={648,648,0,0,null,null} di orig belum
// terverifikasi tanpa run (model-check mematoknya, jadi
// penyimpangan gagal eksplisit, bukan lulus diam-diam).
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdarg>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave46 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) {
    return std::to_string(v);
}
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string hex32(uint32_t v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", v);
    return buf;
}

// Layout TERAMATI RwDevice.h/BaIntoGl.h/RenderQueue.h.
struct RwDevice { // 0x68
    float gammaCorrection;
    uint32_t pad04;
    void* fpSystem;
    float zBufferNear;
    float zBufferFar;
    void* fpRender[10];
};
struct MemFuncs { // 0x20
    void* rwmalloc;
    void* rwfree;
    void* rwrealloc;
    void* rwcalloc;
};
struct Globals { // 0x288
    void* curCamera;
    void* curWorld;
    uint16_t renderFrame;
    uint16_t lightFrame;
    uint32_t pad14;
    RwDevice dOpenDevice; // 0x18
    void* stdFunc[29];    // 0x80
    unsigned char pad168[0x248 - 0x168];
    MemFuncs memoryFuncs; // 0x248
    void* memoryAlloc;    // 0x268
    void* memoryFree;     // 0x270
    void* metrics;        // 0x278
    int32_t engineStatus; // 0x280
    uint32_t resArenaInitSize;
};
struct Registry { // 0x20
    int32_t sizeOfStruct;
    int32_t origSizeOfStruct;
    int32_t maxSizeOfStruct;
    int32_t staticAlloc;
    void* firstRegEntry;
    void* lastRegEntry;
};
struct DgGlobals { // 0x10
    void* curCamera;
    void* memFuncs;
};
struct Queue { // 0x430, hanya field yang disentuh
    unsigned char pad000[0x3E8];
    bool multiThread; // 0x3E8
    bool useMutex;    // 0x3E9
    unsigned char pad3EA[6];
    void* commandMutex;   // 0x3F0
    char* queueStart;     // 0x3F8
    char* queueEnd;       // 0x400
    char* renderPointer;  // 0x408
    bool flushQueue;      // 0x410
    bool finishQueue;     // 0x411
    unsigned char pad412[6];
    char* mainPointer;     // 0x418
    char* mainWorkPointer; // 0x420
    int32_t curQueueingCommand; // 0x428
    uint32_t pad42C;
};
static_assert(sizeof(RwDevice) == 0x68 &&
              offsetof(RwDevice, fpSystem) == 0x08 &&
              sizeof(Globals) == 0x288 &&
              offsetof(Globals, dOpenDevice) == 0x18 &&
              offsetof(Globals, stdFunc) == 0x80 &&
              offsetof(Globals, memoryFuncs) == 0x248 &&
              offsetof(Globals, memoryAlloc) == 0x268 &&
              offsetof(Globals, engineStatus) == 0x280 &&
              sizeof(Registry) == 0x20 &&
              offsetof(Queue, multiThread) == 0x3E8 &&
              offsetof(Queue, commandMutex) == 0x3F0 &&
              offsetof(Queue, mainPointer) == 0x418 &&
              offsetof(Queue, curQueueingCommand) == 0x428 &&
              sizeof(Queue) == 0x430);

alignas(16) Globals g_eng[2];
alignas(16) Globals g_heap[2];
alignas(16) Queue g_queue[2];
alignas(16) unsigned char g_qbuf[2][0x1000];
alignas(16) RwDevice g_dev;
alignas(16) unsigned char g_outBuf[256];
alignas(16) unsigned char g_params[16];
alignas(16) MemFuncs g_memArg;
alignas(16) unsigned char g_freeList[0x38];

// sent() hanya untuk pemakaian runtime; sentinel namespace
// HARUS reinterpret_cast langsung (constant initialization),
// karena .init_array libdtrev di-neuter (batch35 lapis2 wave45:
// sentinel via sent() non-constexpr tetap null dua sisi).
void* sent(uintptr_t v) { return reinterpret_cast<void*>(v); }
void* const kCam = reinterpret_cast<void*>(uintptr_t(0x61000));
void* const kWorld = reinterpret_cast<void*>(uintptr_t(0x61010));
void* const kMetrics = reinterpret_cast<void*>(uintptr_t(0x61020));
void* const kMutex = reinterpret_cast<void*>(uintptr_t(0x61030));
void* const kDgCam = reinterpret_cast<void*>(uintptr_t(0x61040));
void* const kDgMem = reinterpret_cast<void*>(uintptr_t(0x61050));
void* const kEntry = reinterpret_cast<void*>(uintptr_t(0x61060));
void* const kRealloc = reinterpret_cast<void*>(uintptr_t(0x61070));
void* const kCalloc = reinterpret_cast<void*>(uintptr_t(0x61080));
void* const kAllocSent = reinterpret_cast<void*>(uintptr_t(0x61090));
void* const kFreeSent = reinterpret_cast<void*>(uintptr_t(0x610A0));

// Alamat pair untuk normalisasi nama ctor/dtor + AllocReal.
struct NamedAddr {
    void* addr[2] = {};
    const char* name = "";
};
std::vector<NamedAddr> g_named;
int g_side = 0;
void* g_staticPtr[2] = {};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == &g_eng[g_side]) return "ENG";
    if (p == &g_heap[g_side]) return "HEAP";
    if (p == &g_dev) return "DEV";
    if (p == g_outBuf) return "OUT";
    if (p == g_params) return "PARAMS";
    if (p == &g_memArg) return "MEMARG";
    if (p == &g_queue[g_side]) return "QUEUE";
    if (p == g_freeList) return "FREELIST";
    if (g_staticPtr[g_side] && p == g_staticPtr[g_side])
        return "STATIC";
    const unsigned char* q =
        static_cast<const unsigned char*>(p);
    if (q >= g_qbuf[g_side] &&
        q < g_qbuf[g_side] + sizeof g_qbuf[g_side])
        return "QBUF+" + hexOff(q - g_qbuf[g_side]);
    if (q >= reinterpret_cast<const unsigned char*>(
                 &g_eng[g_side]) &&
        q < reinterpret_cast<const unsigned char*>(
                &g_eng[g_side]) +
                sizeof(Globals))
        return "ENG+" +
               hexOff(q - reinterpret_cast<const unsigned char*>(
                              &g_eng[g_side]));
    if (q >= reinterpret_cast<const unsigned char*>(
                 &g_heap[g_side]) &&
        q < reinterpret_cast<const unsigned char*>(
                &g_heap[g_side]) +
                sizeof(Globals))
        return "HEAP+" +
               hexOff(q - reinterpret_cast<const unsigned char*>(
                              &g_heap[g_side]));
    if (q >= g_outBuf && q < g_outBuf + sizeof g_outBuf)
        return "OUT+" + hexOff(q - g_outBuf);
    struct Tag { const void* p; const char* name; };
    const Tag tags[] = {
        {kCam, "CAM"},         {kWorld, "WORLD"},
        {kMetrics, "METRICS"}, {kMutex, "MUTEX"},
        {kDgCam, "DGCAM"},     {kDgMem, "DGMEM"},
        {kEntry, "ENTRY"},     {kRealloc, "REALLOC"},
        {kCalloc, "CALLOC"},   {kAllocSent, "ALLOC_SENT"},
        {kFreeSent, "FREE_SENT"},
    };
    for (const Tag& t : tags)
        if (p == t.p) return t.name;
    for (const NamedAddr& n : g_named)
        if (p == n.addr[g_side]) return n.name;
    // Sentinel stdFunc/render hasil pola perekam/seed.
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v >= 0x62000 && v < 0x63000)
        return "SENT" + hexOff((long long)(v - 0x62000));
    return "BADPTR";
}
std::string fnName(const void* p) {
    if (!p) return "null";
    for (const NamedAddr& n : g_named)
        if (p == n.addr[g_side]) return n.name;
    return "BADFN";
}
std::string registryLog(const Registry* r) {
    if (!r) return "registry=null";
    return "registry{size=" + num(r->sizeOfStruct) +
           ",orig=" + num(r->origSizeOfStruct) +
           ",max=" + num(r->maxSizeOfStruct) +
           ",static=" + num(r->staticAlloc) +
           ",first=" + tagPtr(r->firstRegEntry) +
           ",last=" + tagPtr(r->lastRegEntry) + "}";
}
std::string deviceLog(const RwDevice& d) {
    uint32_t gamma;
    std::memcpy(&gamma, &d.gammaCorrection, 4);
    return "device{gamma=" + hex32(gamma) +
           ",fpSystem=" + tagPtr(d.fpSystem) +
           ",render0=" + tagPtr(d.fpRender[0]) +
           ",render9=" + tagPtr(d.fpRender[9]) + "}";
}

// Preset perekam (definisi di header file).
int32_t g_fpRet[32];
bool g_deviceNull = false;
bool g_mallocNull = false;
void* g_initObjectRet = nullptr;
int32_t g_stringRet = 1, g_memoryRet = 1, g_fsRet = 1;
int32_t g_registryRet = 1, g_pipeRet = 0;
int32_t g_devicePluginRet = 1;
int32_t g_addPluginFailId = -1;
int32_t g_rasterPluginRet = 0x40;
int32_t g_glOpenRet = 1;
int32_t g_screenW = 1920, g_screenH = 1080;
int32_t g_maxTex = 4096;
int32_t g_altSeq[4] = {0, 0, 0, 0};
int g_altIdx = 0;
void resetRun() {
    g_out.clear();
    for (int i = 0; i < 32; ++i) g_fpRet[i] = 1;
    g_deviceNull = false;
    g_mallocNull = false;
    g_initObjectRet = &g_eng[g_side];
    g_stringRet = g_memoryRet = g_fsRet = 1;
    g_registryRet = 1;
    g_pipeRet = 0;
    g_devicePluginRet = 1;
    g_addPluginFailId = -1;
    g_rasterPluginRet = 0x40;
    g_glOpenRet = 1;
    g_screenW = 1920;
    g_screenH = 1080;
    g_maxTex = 4096;
    g_altSeq[0] = g_altSeq[1] = g_altSeq[2] = g_altSeq[3] = 0;
    g_altIdx = 0;
    std::memset(g_outBuf, 0xA5, sizeof g_outBuf);
    std::memset(g_params, 0x3C, sizeof g_params);
    std::memset(g_qbuf[g_side], 0x5A, sizeof g_qbuf[g_side]);
}

// Perekam fpSystem/rwmalloc/rwfree (di-seed ke blok).
int32_t recFpSystem(int32_t request, void* outP, void* inP,
                    int32_t numIn) {
    int32_t ret = (request >= 0 && request < 32)
                      ? g_fpRet[request]
                      : 1;
    std::string s = "fpSystem(req=" + num(request) +
                    ",out=" + tagPtr(outP) +
                    ",in=" + tagPtr(inP) +
                    ",numIn=" + num(numIn) + ")->" + num(ret);
    if (request == 4 && outP) {
        std::memcpy(outP, &g_dev, sizeof g_dev);
        s += " " + deviceLog(*static_cast<RwDevice*>(outP));
    }
    if (request == 11 && outP) {
        void** std = static_cast<void**>(outP);
        for (int i = 0; i < 29; ++i)
            std[i] = sent(0x62000 + i * 16);
        s += " std[0]=" + tagPtr(std[0]) +
             " std[28]=" + tagPtr(std[28]);
    }
    out(s);
    return ret;
}
void* recMalloc(unsigned long size) {
    void* ret = g_mallocNull ? nullptr
                             : static_cast<void*>(&g_heap[g_side]);
    out("rwmalloc(size=" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void recFree(void* p) { out("rwfree(" + tagPtr(p) + ")"); }

// Perekam sink GOT.
int32_t recRwerror(int32_t code, ...) {
    std::string s = "_rwerror(code=" + hex32((uint32_t)code);
    if (code == 0x18 ||
        code == static_cast<int32_t>(0x80000013)) {
        va_list ap;
        va_start(ap, code);
        int32_t extra = va_arg(ap, int32_t);
        va_end(ap);
        s += ",extra=" + num(extra);
    }
    int32_t ret = static_cast<int32_t>(
        0xE0000000u | ((uint32_t)code & 0xFFFFFu));
    out(s + ")->" + hex32((uint32_t)ret));
    return ret;
}
void recErrorSet(void* error) {
    const int32_t* e = static_cast<const int32_t*>(error);
    out("RwErrorSet(" + num(e[0]) + "," +
        hex32((uint32_t)e[1]) + ")");
}
void* recInitObject(const Registry* r, void* obj) {
    out("InitObject(" + registryLog(r) +
        ",obj=" + tagPtr(obj) + ")->" + tagPtr(g_initObjectRet));
    return g_initObjectRet;
}
void recDeInitObject(const Registry* r, void* obj) {
    out("DeInitObject(" + registryLog(r) +
        ",obj=" + tagPtr(obj) + ")");
}
int32_t recSetGamma(float gamma) {
    uint32_t bits;
    std::memcpy(&bits, &gamma, 4);
    out("RwImageSetGamma(" + hex32(bits) + ")->1");
    return 1;
}
RwDevice* recDeviceGetHandle() {
    RwDevice* ret = g_deviceNull ? nullptr : &g_dev;
    out("_rwDeviceGetHandle()->" + tagPtr(ret));
    return ret;
}
void recFreeListEnable(int32_t enable) {
    out("_rwFreeListEnable(" + num(enable) + ")");
}
int32_t recStringOpen() {
    out("_rwStringOpen()->" + num(g_stringRet));
    return g_stringRet;
}
void recStringClose() { out("_rwStringClose()"); }
int32_t recMemoryOpen(const MemFuncs* f) {
    out("_rwMemoryOpen(" + tagPtr(f) + ")->" + num(g_memoryRet));
    return g_memoryRet;
}
void recMemoryClose() { out("_rwMemoryClose()"); }
int32_t recFsOpen() {
    out("_rwFileSystemOpen()->" + num(g_fsRet));
    return g_fsRet;
}
void recFsClose() { out("_rwFileSystemClose()"); }
int32_t recRegistryOpen() {
    out("_rwPluginRegistryOpen()->" + num(g_registryRet));
    return g_registryRet;
}
void recRegistryClose() { out("_rwPluginRegistryClose()"); }
int32_t recPipeAttach() {
    out("_rwPipeAttach()->" + num(g_pipeRet));
    return g_pipeRet;
}
int32_t recAddPlugin(Registry* r, int32_t size, uint32_t id,
                     void* ctor, void* dtor, void* copy) {
    int32_t ret = ((int32_t)id == g_addPluginFailId)
                      ? -1
                      : (int32_t)(0x100 + (id & 0xFF));
    out("AddPlugin(" + registryLog(r) +
        ",size=" + num(size) + ",id=" + hex32(id) +
        ",ctor=" + fnName(ctor) + ",dtor=" + fnName(dtor) +
        ",copy=" + tagPtr(copy) + ")->" + num(ret));
    return ret;
}
int32_t recDeviceRegisterPlugin() {
    out("_rwDeviceRegisterPlugin()->" + num(g_devicePluginRet));
    return g_devicePluginRet;
}
int32_t recRasterRegisterPlugin(int32_t size, uint32_t id,
                                void* ctor, void* dtor,
                                void* copy) {
    out("RwRasterRegisterPlugin(size=" + num(size) +
        ",id=" + hex32(id) + ",ctor=" + fnName(ctor) +
        ",dtor=" + fnName(dtor) + ",copy=" + tagPtr(copy) +
        ")->" + num(g_rasterPluginRet));
    return g_rasterPluginRet;
}
int32_t recGlOpen() {
    out("_rwOpenGLOpen()->" + num(g_glOpenRet));
    return g_glOpenRet;
}
void recGlClose() { out("_rwOpenGLClose()"); }
void recSetTexType(int32_t platform) {
    out("_rwSetES2TextureType(" + num(platform) + ")");
}
void recSetInitial() { out("_rwOpenGLSetInitialRenderState()"); }
void recRenderStateClose() {
    out("_rwOpenGLRenderStateClose()");
}
void recIm2DOpen(RwDevice* d) {
    out("_rwOpenGLIm2DOpen(" + tagPtr(d) + ") " +
        (d ? deviceLog(*d) : std::string("null")));
}
void recSetStandards(void* standards, int32_t numStandards) {
    out("_rwOpenGLSetStandards(" + tagPtr(standards) + "," +
        num(numStandards) + ")");
}
int32_t recMaxTex() {
    out("_rwOpenGLGetMaxSupportedTextureSize()->" +
        num(g_maxTex));
    return g_maxTex;
}
int32_t recScreenW() {
    out("OS_ScreenGetWidth()->" + num(g_screenW));
    return g_screenW;
}
int32_t recScreenH() {
    out("OS_ScreenGetHeight()->" + num(g_screenH));
    return g_screenH;
}
int32_t recIsAlt() {
    int32_t ret = g_altSeq[g_altIdx < 4 ? g_altIdx : 3];
    ++g_altIdx;
    out("emu_IsAltRenderTarget()->" + num(ret));
    return ret;
}
void recSwapAlt() { out("emu_SwapAltRenderTarget()"); }
void recBindAlt() { out("emu_BindAltRenderTarget()"); }
void recArraysQueue(unsigned char arg) {
    out("emu_ArraysProcessQueue(" + unum(arg) + ")");
}
void recMutexObtain(void* m) {
    out("OS_MutexObtain(" + tagPtr(m) + ")");
}
void recMutexRelease(void* m) {
    out("OS_MutexRelease(" + tagPtr(m) + ")");
}
std::string queueLog() {
    const Queue& q = g_queue[g_side];
    return "queue{multi=" + num(q.multiThread) +
           ",mutex=" + num(q.useMutex) +
           ",main=" + tagPtr(q.mainPointer) +
           ",work=" + tagPtr(q.mainWorkPointer) +
           ",end=" + tagPtr(q.queueEnd) +
           ",curCmd=" + num(q.curQueueingCommand) + "}";
}
void recQueueFinish(void* self) {
    out("RenderQueue::Finish(" + tagPtr(self) + ") " +
        queueLog());
}
int32_t recQueueProcess(void* self) {
    out("RenderQueue::Process(" + tagPtr(self) + ") " +
        queueLog());
    return 1;
}
void recQueueFlush(void* self) {
    out("RenderQueue::Flush(" + tagPtr(self) + ") " +
        queueLog());
}
void recTargetSelect(void* target, bool flag) {
    out("RQRenderTarget::Select(" + tagPtr(target) + "," +
        num(flag) + ")");
}

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave41-45).
void** findGotSlot(void* fnPtr, const char* name) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return nullptr;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return nullptr;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return nullptr;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!jmprel || !symtab || !strtab) return nullptr;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel =
            reinterpret_cast<const Elf64_Rela*>(jmprel + off);
        unsigned sym = ELF64_R_SYM(rel->r_info);
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        const char* symName =
            reinterpret_cast<const char*>(strtab + s->st_name);
        if (std::strcmp(symName, name) == 0)
            return reinterpret_cast<void**>(base + rel->r_offset);
    }
    return nullptr;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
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

// Global yang di-seed per sisi.
struct Seed {
    void** engine[2] = {};
    int32_t* rasterExt[2] = {};
    DgGlobals* dg[2] = {};
    bool* caps[2] = {};
    void** queue[2] = {};
    int32_t* skip[2] = {};
    void* savedEngine[2] = {};
    int32_t savedRasterExt[2] = {};
    DgGlobals savedDg[2] = {};
    bool savedCaps[2][16] = {};
    void* savedQueue[2] = {};
    int32_t savedSkip[2] = {};
    bool resolved = false;

    template <typename T>
    T* pick(dt::Ctx& c, int side, const char* name) {
        return side ? c.rev<T*>(name) : c.orig<T*>(name);
    }
    bool resolve(dt::Ctx& c) {
        for (int side = 0; side < 2; ++side) {
            engine[side] = pick<void*>(c, side, "RwEngineInstance");
            rasterExt[side] =
                pick<int32_t>(c, side, "RasterExtOffset");
            dg[side] = pick<DgGlobals>(c, side, "dgGGlobals");
            caps[side] = pick<bool>(c, side, "RQCaps");
            queue[side] = pick<void*>(c, side, "renderQueue");
            skip[side] = pick<int32_t>(c, side, "skipFrame");
            if (!engine[side] || !rasterExt[side] || !dg[side] ||
                !caps[side] || !queue[side] || !skip[side]) {
                c.check(false,
                        side ? "w46 global rev tidak ter-resolve"
                             : "w46 global orig tidak ter-resolve");
                return false;
            }
            savedEngine[side] = *engine[side];
            savedRasterExt[side] = *rasterExt[side];
            savedDg[side] = *dg[side];
            std::memcpy(savedCaps[side], caps[side], 16);
            savedQueue[side] = *queue[side];
            savedSkip[side] = *skip[side];
        }
        resolved = true;
        return true;
    }
    void seedGlobals(Globals& g, int32_t status) {
        std::memset(&g, 0xA5, sizeof g);
        g.curCamera = kCam;
        g.curWorld = kWorld;
        g.renderFrame = 0x1234;
        g.lightFrame = 0x5678;
        g.dOpenDevice.gammaCorrection = 1.5f;
        g.dOpenDevice.fpSystem =
            reinterpret_cast<void*>(&recFpSystem);
        g.dOpenDevice.zBufferNear = 0.25f;
        g.dOpenDevice.zBufferFar = 100.0f;
        for (int i = 0; i < 10; ++i)
            g.dOpenDevice.fpRender[i] = sent(0x62100 + i * 16);
        for (int i = 0; i < 29; ++i)
            g.stdFunc[i] = sent(0x62200 + i * 16);
        g.memoryFuncs.rwmalloc =
            reinterpret_cast<void*>(&recMalloc);
        g.memoryFuncs.rwfree = reinterpret_cast<void*>(&recFree);
        g.memoryFuncs.rwrealloc = kRealloc;
        g.memoryFuncs.rwcalloc = kCalloc;
        g.memoryAlloc = kAllocSent;
        g.memoryFree = kFreeSent;
        g.metrics = kMetrics;
        g.engineStatus = status;
        g.resArenaInitSize = 0x1234;
    }
    // Seed dasar tiap skrip: nilai dikenal, bukan asumsi
    // nilai awal (ctor orig jalan saat dlopen, rev tidak).
    // Statik TU (staticGlobals/opened/registry) TIDAK
    // di-reset di sini; skrip menetapkannya lewat probe.
    void seedBase(int side) {
        g_side = side;
        seedGlobals(g_eng[side], 2);
        seedGlobals(g_heap[side], 9);
        std::memset(&g_dev, 0x3C, sizeof g_dev);
        g_dev.gammaCorrection = 2.5f;
        g_dev.fpSystem = reinterpret_cast<void*>(&recFpSystem);
        for (int i = 0; i < 10; ++i)
            g_dev.fpRender[i] = sent(0x62300 + i * 16);
        g_memArg.rwmalloc = reinterpret_cast<void*>(&recMalloc);
        g_memArg.rwfree = reinterpret_cast<void*>(&recFree);
        g_memArg.rwrealloc = kRealloc;
        g_memArg.rwcalloc = kCalloc;
        std::memset(&g_queue[side], 0xA5, sizeof g_queue[side]);
        Queue& q = g_queue[side];
        q.multiThread = false;
        q.useMutex = false;
        q.commandMutex = kMutex;
        q.queueStart = reinterpret_cast<char*>(g_qbuf[side]);
        q.queueEnd = reinterpret_cast<char*>(g_qbuf[side]) + 0x1000;
        q.renderPointer = q.queueStart;
        q.flushQueue = false;
        q.finishQueue = false;
        q.mainPointer = q.queueStart + 0x100;
        q.mainWorkPointer = q.queueStart + 0x100;
        q.curQueueingCommand = 9;
        *engine[side] = &g_eng[side];
        *rasterExt[side] = 0x777;
        dg[side]->curCamera = kDgCam;
        dg[side]->memFuncs = kDgMem;
        std::memset(caps[side], 0, 16);
        *queue[side] = &g_queue[side];
        *skip[side] = 0;
    }
    std::string globalsLog(const Globals* g) {
        if (!g) return "globals=null";
        uint32_t gamma;
        std::memcpy(&gamma, &g->dOpenDevice.gammaCorrection, 4);
        return "globals{cam=" + tagPtr(g->curCamera) +
               ",gamma=" + hex32(gamma) +
               ",fpSystem=" + tagPtr(g->dOpenDevice.fpSystem) +
               ",render0=" + tagPtr(g->dOpenDevice.fpRender[0]) +
               ",std0=" + tagPtr(g->stdFunc[0]) +
               ",std28=" + tagPtr(g->stdFunc[28]) +
               ",malloc=" + tagPtr(g->memoryFuncs.rwmalloc) +
               ",free=" + tagPtr(g->memoryFuncs.rwfree) +
               ",alloc=" + fnName(g->memoryAlloc) +
               ",freeFn=" + fnName(g->memoryFree) +
               ",metrics=" + tagPtr(g->metrics) +
               ",status=" + num(g->engineStatus) +
               ",resArena=" + hex32(g->resArenaInitSize) + "}";
    }
    std::string stateLog(int side) {
        g_side = side;
        const Globals* inst =
            static_cast<const Globals*>(*engine[side]);
        return "state(instance=" + tagPtr(inst) + "," +
               globalsLog(inst) +
               ",rasterExt=" + num(*rasterExt[side]) +
               ",dgCam=" + tagPtr(dg[side]->curCamera) +
               ",dgMem=" + tagPtr(dg[side]->memFuncs) +
               ",skip=" + num(*skip[side]) + "," + queueLog() +
               ")";
    }
    void restore() {
        if (!resolved) return;
        for (int side = 0; side < 2; ++side) {
            *engine[side] = savedEngine[side];
            *rasterExt[side] = savedRasterExt[side];
            *dg[side] = savedDg[side];
            std::memcpy(caps[side], savedCaps[side], 16);
            *queue[side] = savedQueue[side];
            *skip[side] = savedSkip[side];
        }
        resolved = false;
    }
};

Seed* g_seed = nullptr;
struct Sides {
    std::vector<GotPatch> patches;
    Seed seed;
    ~Sides() {
        for (auto& p : patches) p.restore();
        seed.restore();
    }
};

using StopFn = int32_t (*)();
using StartFn = int32_t (*)();
using CloseFn = int32_t (*)();
using OpenFn = int32_t (*)(void*);
using TermFn = int32_t (*)();
using InitFn = int32_t (*)(const MemFuncs*, uint32_t, uint32_t);
using RegisterFn = int32_t (*)();
using SystemFn = int32_t (*)(int32_t, void*, void*, int32_t);
using ShowFn = int32_t (*)(void*, void*, int32_t);
using HeightFn = int32_t (*)();
using NumInstancesFn = int32_t (*)();

struct Fns {
    StopFn stop[2];
    StartFn start[2];
    CloseFn close[2];
    OpenFn open[2];
    TermFn term[2];
    InitFn init[2];
    RegisterFn registerPlugin[2];
    SystemFn system[2];
    ShowFn show[2];
    HeightFn height[2];
    NumInstancesFn numInstances[2];
};

// Patch ke-38 slot sink kedua DSO; anchor = RwEngineInit
// per sisi (setup, klaimnya di case w46_engine_init).
// Nama slot orig = mangled sink; rev = "rev_<mangled>",
// fallback mangled polos.
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_Z12RwEngineStopv", f.stop[0], f.stop[1]) ||
        !c.pair("_Z13RwEngineStartv", f.start[0], f.start[1]) ||
        !c.pair("_Z13RwEngineClosev", f.close[0], f.close[1]) ||
        !c.pair("_Z12RwEngineOpenP18RwEngineOpenParams",
                f.open[0], f.open[1]) ||
        !c.pair("_Z12RwEngineTermv", f.term[0], f.term[1]) ||
        !c.pair("_Z12RwEngineInitPK17RwMemoryFunctionsjj",
                f.init[0], f.init[1]) ||
        !c.pair("_Z23_rwDeviceRegisterPluginv",
                f.registerPlugin[0], f.registerPlugin[1]) ||
        !c.pair("_Z15_rwOpenGLSystemiPvS_i", f.system[0],
                f.system[1]) ||
        !c.pair("_Z25_rwOpenGLRasterShowRasterPvS_i", f.show[0],
                f.show[1]) ||
        !c.pair("_Z30_rwOpenGLGetEngineWindowHeightv",
                f.height[0], f.height[1]) ||
        !c.pair("_Z24_rwGetNumEngineInstancesv",
                f.numInstances[0], f.numInstances[1]))
        return false;
    if (!s.seed.resolve(c)) return false;
    g_seed = &s.seed;
    g_staticPtr[0] = g_staticPtr[1] = nullptr;
    // Nama kanonis ctor/dtor modul + AllocReal/FreeReal +
    // ctor raster: alamat pair per sisi.
    g_named.clear();
    struct Named { const char* mangled; const char* name; };
    const Named named[] = {
        {"_Z12_rwErrorOpenPvii", "_rwErrorOpen"},
        {"_Z13_rwErrorClosePvii", "_rwErrorClose"},
        {"_Z13_rwVectorOpenPvii", "_rwVectorOpen"},
        {"_Z14_rwVectorClosePvii", "_rwVectorClose"},
        {"_Z12_rwColorOpenPvii", "_rwColorOpen"},
        {"_Z13_rwColorClosePvii", "_rwColorClose"},
        {"_Z13_rwMatrixOpenPvii", "_rwMatrixOpen"},
        {"_Z14_rwMatrixClosePvii", "_rwMatrixClose"},
        {"_Z12_rwFrameOpenPvii", "_rwFrameOpen"},
        {"_Z13_rwFrameClosePvii", "_rwFrameClose"},
        {"_Z17_rwStreamModuleOpenPvii", "_rwStreamModuleOpen"},
        {"_Z18_rwStreamModuleClosePvii", "_rwStreamModuleClose"},
        {"_Z13_rwCameraOpenPvii", "_rwCameraOpen"},
        {"_Z14_rwCameraClosePvii", "_rwCameraClose"},
        {"_Z12_rwImageOpenPvii", "_rwImageOpen"},
        {"_Z13_rwImageClosePvii", "_rwImageClose"},
        {"_Z13_rwRasterOpenPvii", "_rwRasterOpen"},
        {"_Z14_rwRasterClosePvii", "_rwRasterClose"},
        {"_Z14_rwTextureOpenPvii", "_rwTextureOpen"},
        {"_Z15_rwTextureClosePvii", "_rwTextureClose"},
        {"_Z21_rwRenderPipelineOpenPvii",
         "_rwRenderPipelineOpen"},
        {"_Z22_rwRenderPipelineClosePvii",
         "_rwRenderPipelineClose"},
        {"_Z11_rwIm3DOpenPvii", "_rwIm3DOpen"},
        {"_Z12_rwIm3DClosePvii", "_rwIm3DClose"},
        {"_Z16_rwResourcesOpenPvii", "_rwResourcesOpen"},
        {"_Z17_rwResourcesClosePvii", "_rwResourcesClose"},
        {"_ZL22_rwGLRasterContextCtorPvii",
         "_rwGLRasterContextCtor"},
        {"_Z20_rwFreeListAllocRealP10RwFreeList",
         "_rwFreeListAllocReal"},
        {"_Z19_rwFreeListFreeRealP10RwFreeListPv",
         "_rwFreeListFreeReal"},
    };
    for (const Named& n : named) {
        NamedAddr na;
        na.name = n.name;
        na.addr[0] = c.orig<void*>(n.mangled);
        na.addr[1] = c.rev<void*>(n.mangled);
        if (!na.addr[0] || !na.addr[1]) {
            c.check(false, n.mangled);
            return false;
        }
        g_named.push_back(na);
    }
    // Sentinel seed juga harus ternama di globalsLog.
    g_named.push_back(
        {{kAllocSent, kAllocSent}, "ALLOC_SENT"});
    g_named.push_back({{kFreeSent, kFreeSent}, "FREE_SENT"});
    g_named.push_back({{reinterpret_cast<void*>(&recMalloc),
                        reinterpret_cast<void*>(&recMalloc)},
                       "REC_MALLOC"});
    g_named.push_back(
        {{reinterpret_cast<void*>(&recFpSystem),
          reinterpret_cast<void*>(&recFpSystem)},
         "REC_FPSYSTEM"});
    g_named.push_back({{reinterpret_cast<void*>(&recFree),
                        reinterpret_cast<void*>(&recFree)},
                       "REC_FREE"});
    struct Sink {
        const char* mangled;
        void* fn;
    };
    const Sink sinks[] = {
        {"_Z8_rwerroriz", reinterpret_cast<void*>(&recRwerror)},
        {"_Z10RwErrorSetP7RwError",
         reinterpret_cast<void*>(&recErrorSet)},
        {"_Z27_rwPluginRegistryInitObjectPK16RwPluginRegistryPv",
         reinterpret_cast<void*>(&recInitObject)},
        {"_Z29_rwPluginRegistryDeInitObjectPK16RwPluginRegistryPv",
         reinterpret_cast<void*>(&recDeInitObject)},
        {"_Z15RwImageSetGammaf",
         reinterpret_cast<void*>(&recSetGamma)},
        {"_Z18_rwDeviceGetHandlev",
         reinterpret_cast<void*>(&recDeviceGetHandle)},
        {"_Z17_rwFreeListEnablei",
         reinterpret_cast<void*>(&recFreeListEnable)},
        {"_Z13_rwStringOpenv",
         reinterpret_cast<void*>(&recStringOpen)},
        {"_Z14_rwStringClosev",
         reinterpret_cast<void*>(&recStringClose)},
        {"_Z13_rwMemoryOpenPK17RwMemoryFunctions",
         reinterpret_cast<void*>(&recMemoryOpen)},
        {"_Z14_rwMemoryClosev",
         reinterpret_cast<void*>(&recMemoryClose)},
        {"_Z17_rwFileSystemOpenv",
         reinterpret_cast<void*>(&recFsOpen)},
        {"_Z18_rwFileSystemClosev",
         reinterpret_cast<void*>(&recFsClose)},
        {"_Z21_rwPluginRegistryOpenv",
         reinterpret_cast<void*>(&recRegistryOpen)},
        {"_Z22_rwPluginRegistryClosev",
         reinterpret_cast<void*>(&recRegistryClose)},
        {"_Z13_rwPipeAttachv",
         reinterpret_cast<void*>(&recPipeAttach)},
        {"_Z26_rwPluginRegistryAddPluginP16RwPluginRegistryij"
         "PFPvS1_iiES3_PFS1_S1_PKviiE",
         reinterpret_cast<void*>(&recAddPlugin)},
        {"_Z23_rwDeviceRegisterPluginv",
         reinterpret_cast<void*>(&recDeviceRegisterPlugin)},
        {"_Z22RwRasterRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
         reinterpret_cast<void*>(&recRasterRegisterPlugin)},
        {"_Z13_rwOpenGLOpenv",
         reinterpret_cast<void*>(&recGlOpen)},
        {"_Z14_rwOpenGLClosev",
         reinterpret_cast<void*>(&recGlClose)},
        {"_Z20_rwSetES2TextureType12RwPlatformID",
         reinterpret_cast<void*>(&recSetTexType)},
        {"_Z30_rwOpenGLSetInitialRenderStatev",
         reinterpret_cast<void*>(&recSetInitial)},
        {"_Z25_rwOpenGLRenderStateClosev",
         reinterpret_cast<void*>(&recRenderStateClose)},
        {"_Z17_rwOpenGLIm2DOpenP8RwDevice",
         reinterpret_cast<void*>(&recIm2DOpen)},
        {"_Z21_rwOpenGLSetStandardsPPFiPvS_iEi",
         reinterpret_cast<void*>(&recSetStandards)},
        {"_Z35_rwOpenGLGetMaxSupportedTextureSizev",
         reinterpret_cast<void*>(&recMaxTex)},
        {"_Z17OS_ScreenGetWidthv",
         reinterpret_cast<void*>(&recScreenW)},
        {"_Z18OS_ScreenGetHeightv",
         reinterpret_cast<void*>(&recScreenH)},
        {"_Z21emu_IsAltRenderTargetv",
         reinterpret_cast<void*>(&recIsAlt)},
        {"_Z23emu_SwapAltRenderTargetv",
         reinterpret_cast<void*>(&recSwapAlt)},
        {"_Z23emu_BindAltRenderTargetv",
         reinterpret_cast<void*>(&recBindAlt)},
        {"_Z22emu_ArraysProcessQueueh",
         reinterpret_cast<void*>(&recArraysQueue)},
        {"_Z14OS_MutexObtainPv",
         reinterpret_cast<void*>(&recMutexObtain)},
        {"_Z15OS_MutexReleasePv",
         reinterpret_cast<void*>(&recMutexRelease)},
        {"_ZN11RenderQueue6FinishEv",
         reinterpret_cast<void*>(&recQueueFinish)},
        {"_ZN11RenderQueue7ProcessEv",
         reinterpret_cast<void*>(&recQueueProcess)},
        {"_ZN11RenderQueue5FlushEv",
         reinterpret_cast<void*>(&recQueueFlush)},
        {"_ZN14RQRenderTarget6SelectEPS_b",
         reinterpret_cast<void*>(&recTargetSelect)},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            void* anchor =
                reinterpret_cast<void*>(f.init[side]);
            void** slot = nullptr;
            if (side) {
                std::string revName =
                    std::string("rev_") + sink.mangled;
                slot = findGotSlot(anchor, revName.c_str());
                if (!slot) slot = findGotSlot(anchor, sink.mangled);
            } else {
                slot = findGotSlot(anchor, sink.mangled);
            }
            c.check(slot != nullptr,
                    (std::string("w46 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.mangled)
                        .c_str());
            if (!slot) {
                ok = false;
                continue;
            }
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, sink.fn)) ok = false;
        }
    }
    c.check(ok, "w46 GOT patch sink RwEngine/bawines2");
    return ok;
}

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, std::initializer_list<const char*> want,
            const char* what, F&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        resetRun();
        g_seed->seedBase(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg = std::string(what) + " log beda @" +
                          num((long long)i) + " orig=" +
                          (i < logs[0].size() ? logs[0][i]
                                              : "<habis>") +
                          " rev=" +
                          (i < logs[1].size() ? logs[1][i]
                                              : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const char* w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, what);
}

Globals* eng(int side) { return &g_eng[side]; }
void logOpened(Fns& f, int side, const char* tag) {
    out(std::string(tag) + "=" + num(f.numInstances[side]()));
}
// Probe Close: tetapkan staticGlobals = salinan ENG seed
// (status ditulis 1), Instance=STATIC, opened--.
void establishStatic(Sides& s, Fns& f, int side) {
    g_fpRet[1] = 1;
    out("probeClose=" + num(f.close[side]()));
    g_staticPtr[side] = *s.seed.engine[side];
    logOpened(f, side, "openedAfterEstablish");
}
// Sesuaikan engineInstancesOpened ke target lewat probe
// Open (naik) / Close (turun), terbatas.
void adjustOpened(Sides& s, Fns& f, int side, int32_t target) {
    for (int guard = 0; guard < 8; ++guard) {
        int32_t cur = f.numInstances[side]();
        if (cur == target) break;
        if (cur < target) {
            // Open dari blok ENG status=1: opened++ tanpa
            // Close pendahulu (net +1).
            s.seed.seedBase(side);
            eng(side)->engineStatus = 1;
            out("probeOpen=" + num(f.open[side](g_params)));
        } else {
            s.seed.seedBase(side);
            g_fpRet[1] = 1;
            out("probeCloseDown=" + num(f.close[side]()));
            g_staticPtr[side] = *s.seed.engine[side];
        }
    }
    logOpened(f, side, "openedAdjusted");
}

} // namespace wave46

// ------------------------------------------------------------- cases
DT_TEST(wave46, w46_engine_stop, "_Z12RwEngineStopv") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"fpSystem(req=18,out=null,in=null,numIn=0)->0",
            "DeInitObject(registry{size=648,orig=648,max=0,"
            "static=0,first=null,last=null},obj=ENG)",
            "fpSystem(req=3,out=null,in=null,numIn=0)->7",
            "ret=7", "status=2"},
           "w46 stop success", [&](int side) {
               eng(side)->engineStatus = 3;
               g_fpRet[18] = 0;
               g_fpRet[3] = 7;
               out("ret=" + num(f.stop[side]()));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x18,extra=3)->0xe0000018",
            "RwErrorSet(0,0xe0000018)", "ret=0", "status=3"},
           "w46 stop req3 fail", [&](int side) {
               eng(side)->engineStatus = 3;
               g_fpRet[3] = 0;
               out("ret=" + num(f.stop[side]()));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_engine_start, "_Z13RwEngineStartv") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"fpSystem(req=2,out=null,in=null,numIn=0)->1",
            "InitObject(registry{size=648,orig=648,max=0,"
            "static=0,first=null,last=null},obj=ENG)->ENG",
            "RwImageSetGamma(0x3fc00000)->1",
            "fpSystem(req=17,out=null,in=null,numIn=0)->0",
            "ret=1", "status=3"},
           "w46 start success", [&](int side) {
               g_fpRet[17] = 0;
               out("ret=" + num(f.start[side]()));
               out(s.seed.stateLog(side));
           });
    script(c, {"InitObject(", ")->null", "ret=0", "sinks=3",
               "status=2"},
           "w46 start initobj fail req3 ok", [&](int side) {
               g_initObjectRet = nullptr;
               int before = (int)g_out.size();
               out("ret=" + num(f.start[side]()));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x18,extra=3)->0xe0000018",
            "RwErrorSet(0,0xe0000018)", "ret=0", "status=2"},
           "w46 start initobj fail req3 fail", [&](int side) {
               g_initObjectRet = nullptr;
               g_fpRet[3] = 0;
               out("ret=" + num(f.start[side]()));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x18,extra=2)->0xe0000018",
            "RwErrorSet(0,0xe0000018)", "ret=0", "sinks=3",
            "status=2"},
           "w46 start req2 fail", [&](int side) {
               g_fpRet[2] = 0;
               int before = (int)g_out.size();
               out("ret=" + num(f.start[side]()));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_engine_close, "_Z13RwEngineClosev") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"opened0=0",
            "fpSystem(req=1,out=null,in=null,numIn=0)->1",
            "rwfree(ENG)", "ret=1", "opened=-1",
            "instance=STATIC", "status=1", "gamma=0x3fc00000"},
           "w46 close success", [&](int side) {
               eng(side)->engineStatus = 3;
               logOpened(f, side, "opened0");
               out("ret=" + num(f.close[side]()));
               g_staticPtr[side] = *s.seed.engine[side];
               logOpened(f, side, "opened");
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x18,extra=1)->0xe0000018",
            "RwErrorSet(0,0xe0000018)", "ret=0", "opened=-1",
            "instance=ENG", "status=3"},
           "w46 close req1 fail", [&](int side) {
               eng(side)->engineStatus = 3;
               g_fpRet[1] = 0;
               out("ret=" + num(f.close[side]()));
               logOpened(f, side, "opened");
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_engine_open,
        "_Z12RwEngineOpenP18RwEngineOpenParams") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"rwmalloc(size=648)->HEAP", "_rwDeviceGetHandle()->DEV",
            "fpSystem(req=4,out=HEAP+0x18,in=HEAP+0x248,"
            "numIn=0)->1",
            "gamma=0x40200000",
            "fpSystem(req=0,out=null,in=PARAMS,numIn=0)->1",
            "fpSystem(req=11,out=HEAP+0x80,in=null,numIn=29)->1",
            "ret=1", "instance=HEAP", "status=2",
            "std0=SENT0x0", "std28=SENT0x1c0"},
           "w46 open success", [&](int side) {
               establishStatic(s, f, side);
               out("ret=" + num(f.open[side](g_params)));
               logOpened(f, side, "opened");
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x18,extra=4)->0xe0000018",
            "_rwerror(code=0x18,extra=11)->0xe0000018", "ret=1",
            "instance=HEAP", "status=2"},
           "w46 open req4 req11 fail non-abort", [&](int side) {
               establishStatic(s, f, side);
               g_fpRet[4] = 0;
               g_fpRet[11] = 0;
               out("ret=" + num(f.open[side](g_params)));
               logOpened(f, side, "opened");
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x18,extra=0)->0xe0000018",
            "rwfree(HEAP)", "ret=0", "instance=STATIC",
            "status=1", "gamma=0x40200000"},
           "w46 open req0 fail rollback", [&](int side) {
               establishStatic(s, f, side);
               g_fpRet[0] = 0;
               out("ret=" + num(f.open[side](g_params)));
               logOpened(f, side, "opened");
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x80000016)->0xe0000016",
            "RwErrorSet(0,0xe0000016)", "ret=0", "sinks=2",
            "instance=STATIC", "status=1"},
           "w46 open params null", [&](int side) {
               establishStatic(s, f, side);
               int before = (int)g_out.size();
               out("ret=" + num(f.open[side](nullptr)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
    script(c, {"_rwDeviceGetHandle()->null", "ret=0",
               "instance=STATIC", "status=1"},
           "w46 open device null", [&](int side) {
               establishStatic(s, f, side);
               g_deviceNull = true;
               out("ret=" + num(f.open[side](g_params)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"rwmalloc(size=648)->null",
            "_rwerror(code=0x80000013,extra=648)->0xe0000013",
            "RwErrorSet(0,0xe0000013)", "ret=0",
            "instance=STATIC", "status=1"},
           "w46 open malloc null", [&](int side) {
               establishStatic(s, f, side);
               g_mallocNull = true;
               out("ret=" + num(f.open[side](g_params)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x80000001)->0xe0000001", "ret=0",
            "sinks=2", "instance=ENG", "status=2"},
           "w46 open status not 1", [&](int side) {
               int before = (int)g_out.size();
               out("ret=" + num(f.open[side](g_params)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
    script(c, {"ret=1", "instance=HEAP", "status=2"},
           "w46 open instance null status1", [&](int side) {
               establishStatic(s, f, side);
               *s.seed.engine[side] = nullptr;
               out("ret=" + num(f.open[side](g_params)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"probeStart=1",
            "_rwerror(code=0x80000001)->0xe0000001", "ret=0",
            "instance=STATIC", "status=3"},
           "w46 open instance null status3", [&](int side) {
               establishStatic(s, f, side);
               out("probeStart=" + num(f.start[side]()));
               *s.seed.engine[side] = nullptr;
               out("ret=" + num(f.open[side](g_params)));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_engine_term, "_Z12RwEngineTermv") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"opened0=0", "_rwPluginRegistryClose()",
            "_rwFileSystemClose()", "_rwMemoryClose()", "ret=1",
            "sinks=3", "status=0"},
           "w46 term success", [&](int side) {
               eng(side)->engineStatus = 3;
               logOpened(f, side, "opened0");
               int before = (int)g_out.size();
               out("ret=" + num(f.term[side]()));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
    script(c, {"openedAdjusted=1", "ret=0", "sinks=0",
               "status=3"},
           "w46 term blocked opened1", [&](int side) {
               adjustOpened(s, f, side, 1);
               s.seed.seedBase(side);
               eng(side)->engineStatus = 3;
               int before = (int)g_out.size();
               out("ret=" + num(f.term[side]()));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"openedAdjusted=0", "_rwPluginRegistryClose()",
            "_rwFileSystemClose()", "_rwMemoryClose()", "ret=1",
            "status=0"},
           "w46 term success again", [&](int side) {
               adjustOpened(s, f, side, 0);
               s.seed.seedBase(side);
               eng(side)->engineStatus = 3;
               out("ret=" + num(f.term[side]()));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_engine_init,
        "_Z12RwEngineInitPK17RwMemoryFunctionsjj") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Tetapkan staticGlobals status=0: establish (status1,
    // opened--), sesuaikan opened=0, Instance=STATIC,
    // probe Term menulis status 0 ke staticGlobals.
    auto resetInit = [&](int side) {
        establishStatic(s, f, side);
        adjustOpened(s, f, side, 0);
        *s.seed.engine[side] = g_staticPtr[side];
        out("probeTerm=" + num(f.term[side]()));
    };

    script(c,
           {"_rwFreeListEnable(1)", "_rwStringOpen()->1",
            "_rwMemoryOpen(MEMARG)->1", "_rwFileSystemOpen()->1",
            "_rwPluginRegistryOpen()->1",
            "AddPlugin(registry{size=648,orig=648,max=0,"
            "static=0,first=null,last=null},size=8,id=0x40f,"
            "ctor=_rwErrorOpen,dtor=_rwErrorClose,copy=null)"
            "->271",
            "id=0x409,ctor=_rwRenderPipelineOpen,"
            "dtor=_rwRenderPipelineClose",
            "_rwPipeAttach()->0",
            "id=0x40a,ctor=_rwIm3DOpen,dtor=_rwIm3DClose",
            "id=0x40b,ctor=_rwResourcesOpen,"
            "dtor=_rwResourcesClose",
            "_rwDeviceRegisterPlugin()->1", "ret=1",
            "instance=STATIC", "status=1", "resArena=0x7777",
            "alloc=_rwFreeListAllocReal",
            "freeFn=_rwFreeListFreeReal"},
           "w46 init success flags0", [&](int side) {
               resetInit(side);
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x7777)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwFreeListEnable(0)", "ret=1", "status=1",
            "resArena=0x8888", "alloc=BADFN", "freeFn=BADFN",
            "wrapperAlloc=HEAP", "rwmalloc(size=291)->HEAP",
            "rwfree(ENTRY)", "wrapperFree=FREELIST"},
           "w46 init success flags1 wrappers", [&](int side) {
               resetInit(side);
               out("ret=" +
                   num(f.init[side](&g_memArg, 1, 0x8888)));
               out(s.seed.stateLog(side));
               Globals* inst = static_cast<Globals*>(
                   *s.seed.engine[side]);
               std::memset(g_freeList, 0, sizeof g_freeList);
               *reinterpret_cast<int32_t*>(g_freeList) = 291;
               using AllocFn = void* (*)(void*);
               using FreeFn = void* (*)(void*, void*);
               void* a = reinterpret_cast<AllocFn>(
                   inst->memoryAlloc)(g_freeList);
               out("wrapperAlloc=" + tagPtr(a));
               void* fr = reinterpret_cast<FreeFn>(
                   inst->memoryFree)(g_freeList, kEntry);
               out("wrapperFree=" + tagPtr(fr));
           });
    script(c, {"_rwStringOpen()->0", "ret=0", "sinks=2",
               "status=0"},
           "w46 init string fail no cleanup", [&](int side) {
               resetInit(side);
               g_stringRet = 0;
               int before = (int)g_out.size();
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x1111)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwMemoryOpen(MEMARG)->0", "_rwStringClose()",
            "ret=0", "status=0"},
           "w46 init memory fail", [&](int side) {
               resetInit(side);
               g_memoryRet = 0;
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x1111)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwFileSystemOpen()->0", "_rwMemoryClose()",
            "_rwStringClose()", "ret=0", "status=0"},
           "w46 init filesystem fail", [&](int side) {
               resetInit(side);
               g_fsRet = 0;
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x1111)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwPluginRegistryOpen()->0", "_rwFileSystemClose()",
            "_rwMemoryClose()", "_rwStringClose()", "ret=0",
            "status=0"},
           "w46 init registry fail", [&](int side) {
               resetInit(side);
               g_registryRet = 0;
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x1111)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"id=0x402,ctor=_rwMatrixOpen,dtor=_rwMatrixClose,"
            "copy=null)->-1",
            "id=0x40b,ctor=_rwResourcesOpen",
            "_rwPluginRegistryClose()", "_rwFileSystemClose()",
            "_rwMemoryClose()", "_rwStringClose()", "ret=0",
            "devicePluginCalls=0", "status=0"},
           "w46 init addplugin negative", [&](int side) {
               resetInit(side);
               g_addPluginFailId = 0x402;
               int before = (int)g_out.size();
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x1111)));
               int calls = 0;
               for (size_t i = before; i < g_out.size(); ++i)
                   if (g_out[i].find("_rwDeviceRegisterPlugin") !=
                       std::string::npos)
                       ++calls;
               out("devicePluginCalls=" + num(calls));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwPipeAttach()->-1", "_rwPluginRegistryClose()",
            "ret=0", "devicePluginCalls=0", "status=0"},
           "w46 init pipeattach negative", [&](int side) {
               resetInit(side);
               g_pipeRet = -1;
               int before = (int)g_out.size();
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x1111)));
               int calls = 0;
               for (size_t i = before; i < g_out.size(); ++i)
                   if (g_out[i].find("_rwDeviceRegisterPlugin") !=
                       std::string::npos)
                       ++calls;
               out("devicePluginCalls=" + num(calls));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwDeviceRegisterPlugin()->0",
            "_rwPluginRegistryClose()", "_rwFileSystemClose()",
            "_rwMemoryClose()", "_rwStringClose()", "ret=0",
            "status=0"},
           "w46 init device plugin fail", [&](int side) {
               resetInit(side);
               g_devicePluginRet = 0;
               out("ret=" +
                   num(f.init[side](&g_memArg, 0, 0x1111)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwFreeListEnable(0)", "ret=0", "sinks=1",
            "status=1", "resArena=0x9999", "alloc=BADFN"},
           "w46 init status nonzero early", [&](int side) {
               establishStatic(s, f, side);
               int before = (int)g_out.size();
               out("ret=" +
                   num(f.init[side](&g_memArg, 1, 0x9999)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_register_plugin,
        "_Z23_rwDeviceRegisterPluginv") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"RwRasterRegisterPlugin(size=40,id=0x40c,"
            "ctor=_rwGLRasterContextCtor,dtor=null,copy=null)"
            "->64",
            "ret=1", "rasterExt=64"},
           "w46 register offset 0x40", [&](int side) {
               out("ret=" + num(f.registerPlugin[side]()));
               out(s.seed.stateLog(side));
           });
    script(c, {"->0", "ret=1", "rasterExt=0"},
           "w46 register offset 0", [&](int side) {
               g_rasterPluginRet = 0;
               out("ret=" + num(f.registerPlugin[side]()));
               out(s.seed.stateLog(side));
           });
    script(c, {"->-1", "ret=0", "rasterExt=-1"},
           "w46 register offset -1", [&](int side) {
               g_rasterPluginRet = -1;
               out("ret=" + num(f.registerPlugin[side]()));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_opengl_system, "_Z15_rwOpenGLSystemiPvS_i") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"_rwOpenGLOpen()->5", "ret0=1", "_rwOpenGLOpen()->0",
            "ret0b=0", "_rwOpenGLClose()", "ret1=1",
            "_rwOpenGLRenderStateClose()", "ret3=1"},
           "w46 system open close", [&](int side) {
               g_glOpenRet = 5;
               out("ret0=" +
                   num(f.system[side](0, g_outBuf, g_params, 0)));
               g_glOpenRet = 0;
               out("ret0b=" +
                   num(f.system[side](0, g_outBuf, g_params, 0)));
               out("ret1=" +
                   num(f.system[side](1, g_outBuf, g_params, 0)));
               out("ret3=" +
                   num(f.system[side](3, g_outBuf, g_params, 0)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwSetES2TextureType(11)",
            "_rwSetES2TextureType(12)",
            "_rwSetES2TextureType(10)",
            "_rwOpenGLSetInitialRenderState()", "ret2=1",
            "sinksNone=1"},
           "w46 system req2 caps", [&](int side) {
               s.seed.caps[side][3] = true;
               s.seed.caps[side][4] = true;
               s.seed.caps[side][5] = true;
               out("ret2=" +
                   num(f.system[side](2, g_outBuf, g_params, 0)));
               std::memset(s.seed.caps[side], 0, 16);
               int before = (int)g_out.size();
               out("ret2none=" +
                   num(f.system[side](2, g_outBuf, g_params, 0)));
               out("sinksNone=" +
                   num((long long)g_out.size() - before));
               s.seed.caps[side][5] = true;
               out("ret2pvr=" +
                   num(f.system[side](2, g_outBuf, g_params, 0)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwDeviceGetHandle()->DEV",
            "_rwOpenGLIm2DOpen(OUT) device{gamma=0x40200000",
            "ret4=1", "dgMem=MEMARG", "dgCam=DGCAM",
            "outDevice=device{gamma=0x40200000"},
           "w46 system req4", [&](int side) {
               out("ret4=" + num(f.system[side](
                                 4, g_outBuf, &g_memArg, 0)));
               out("outDevice=" + deviceLog(
                       *reinterpret_cast<RwDevice*>(g_outBuf)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"ret5=1 out5=1", "OS_ScreenGetWidth()->1920",
            "OS_ScreenGetHeight()->1080",
            "ret6=1 mode=1920,1080,32,1", "ret6b=0",
            "ret7=1", "ret8=1", "ret9=1", "ret18=1",
            "ret10=1 out10=0", "ret15=1 out15=0",
            "_rwOpenGLSetStandards(OUT,29)", "ret11=1",
            "_rwOpenGLGetMaxSupportedTextureSize()->4096",
            "ret19=1 out19=4096", "ret22=1 out22=2,0xa5a5"},
           "w46 system pure requests", [&](int side) {
               auto call = [&](int32_t req, int32_t numIn) {
                   std::memset(g_outBuf, 0xA5, sizeof g_outBuf);
                   return f.system[side](req, g_outBuf, g_params,
                                         numIn);
               };
               int32_t r5 = call(5, 0);
               out("ret5=" + num(r5) + " out5=" +
                   num(*reinterpret_cast<int32_t*>(g_outBuf)));
               int32_t r6 = call(6, 0);
               int32_t* mode =
                   reinterpret_cast<int32_t*>(g_outBuf);
               out("ret6=" + num(r6) + " mode=" + num(mode[0]) +
                   "," + num(mode[1]) + "," + num(mode[2]) +
                   "," + num(mode[3]));
               out("ret6b=" + num(call(6, 3)));
               out("ret7=" + num(call(7, 0)));
               out("ret8=" + num(call(8, 0)));
               out("ret9=" + num(call(9, 0)));
               out("ret18=" + num(call(18, 0)));
               int32_t r10 = call(10, 0);
               out("ret10=" + num(r10) + " out10=" +
                   num(*reinterpret_cast<int32_t*>(g_outBuf)));
               int32_t r15 = call(15, 0);
               out("ret15=" + num(r15) + " out15=" +
                   num(*reinterpret_cast<int32_t*>(g_outBuf)));
               out("ret11=" + num(call(11, 29)));
               int32_t r19 = call(19, 0);
               out("ret19=" + num(r19) + " out19=" +
                   num(*reinterpret_cast<int32_t*>(g_outBuf)));
               int32_t r22 = call(22, 0);
               out("ret22=" + num(r22) + " out22=" +
                   num(*reinterpret_cast<uint16_t*>(g_outBuf)) +
                   "," +
                   hex32(*reinterpret_cast<uint16_t*>(
                       g_outBuf + 2)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"defaults=0,0,0,0,0,0,0,0,0", "sinks=0"},
           "w46 system default requests", [&](int side) {
               const int32_t reqs[] = {12, 13, 14, 16, 17,
                                       20, 21, -1, 23};
               int before = (int)g_out.size();
               std::string rets;
               for (int i = 0; i < 9; ++i) {
                   if (i) rets += ",";
                   rets += num(f.system[side](reqs[i], g_outBuf,
                                              g_params, 0));
               }
               out("defaults=" + rets);
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_show_raster,
        "_Z25_rwOpenGLRasterShowRasterPvS_i") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"emu_IsAltRenderTarget()->1",
            "emu_SwapAltRenderTarget()",
            "RenderQueue::Finish(QUEUE)", "ret=1", "skip=1",
            "emu_ArraysProcessQueue(0)",
            "emu_IsAltRenderTarget()->0",
            "RQRenderTarget::Select(null,1)", "curCmd=9"},
           "w46 show skip2 alt swap", [&](int side) {
               *s.seed.skip[side] = 2;
               g_altSeq[0] = 1;
               g_altSeq[1] = 0;
               out("ret=" +
                   num(f.show[side](g_outBuf, g_params, 7)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RenderQueue::Finish(QUEUE)", "opcode=46",
            "OS_MutexObtain(MUTEX)", "OS_MutexRelease(MUTEX)",
            "emu_ArraysProcessQueue(0)",
            "emu_BindAltRenderTarget()", "ret=1", "skip=0",
            "main=QBUF+0x104", "work=QBUF+0x104", "curCmd=46"},
           "w46 show queue mutex multithread", [&](int side) {
               Queue& q = g_queue[side];
               q.useMutex = true;
               q.multiThread = true;
               g_altSeq[0] = 0;
               g_altSeq[1] = 1;
               out("ret=" +
                   num(f.show[side](g_outBuf, g_params, 7)));
               out("opcode=" +
                   num(*reinterpret_cast<int32_t*>(
                       g_qbuf[side] + 0x100)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RenderQueue::Process(QUEUE)",
            "RenderQueue::Flush(QUEUE)", "ret=1",
            "main=QBUF+0xc04", "work=QBUF+0xc04"},
           "w46 show process flush", [&](int side) {
               Queue& q = g_queue[side];
               q.mainPointer =
                   reinterpret_cast<char*>(g_qbuf[side]) + 0xC00;
               q.mainWorkPointer = q.mainPointer;
               out("ret=" +
                   num(f.show[side](g_outBuf, g_params, 7)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RenderQueue::Process(QUEUE)", "ret=1",
            "main=QBUF+0xc00", "flushCalls=0"},
           "w46 show flush boundary exact", [&](int side) {
               Queue& q = g_queue[side];
               q.mainPointer =
                   reinterpret_cast<char*>(g_qbuf[side]) + 0xBFC;
               q.mainWorkPointer = q.mainPointer;
               int before = (int)g_out.size();
               out("ret=" +
                   num(f.show[side](g_outBuf, g_params, 7)));
               int calls = 0;
               for (size_t i = before; i < g_out.size(); ++i)
                   if (g_out[i].find("RenderQueue::Flush") !=
                       std::string::npos)
                       ++calls;
               out("flushCalls=" + num(calls));
               out(s.seed.stateLog(side));
           });
    script(c, {"ret=1", "skip=-2", "curCmd=9"},
           "w46 show skip negative", [&](int side) {
               *s.seed.skip[side] = -1;
               out("ret=" +
                   num(f.show[side](g_outBuf, g_params, 7)));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave46, w46_window_height,
        "_Z30_rwOpenGLGetEngineWindowHeightv") {
    using namespace wave46;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"OS_ScreenGetHeight()->1080", "ret=1080",
            "OS_ScreenGetHeight()->0", "ret0=0",
            "OS_ScreenGetHeight()->-5", "retNeg=-5"},
           "w46 window height", [&](int side) {
               out("ret=" + num(f.height[side]()));
               g_screenH = 0;
               out("ret0=" + num(f.height[side]()));
               g_screenH = -5;
               out("retNeg=" + num(f.height[side]()));
               out(s.seed.stateLog(side));
           });
}
