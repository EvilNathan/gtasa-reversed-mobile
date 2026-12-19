// Differential A/B wave 45: upgrade parsial gelombang 15 --
// cluster RwIm3D (baim3d.cpp, 8 simbol tier-P sisa TU itu).
// HEAD 8ea2642, verified 12.636/18.265.
//
// Asal parsial: proposals/renderware/core-pipe-driver.md
// memberi tier P ke tepat 8 simbol ini ("pool/state bisa;
// execute pipeline GL-node tidak" untuk Transform/End/
// RenderIndexedPrimitive/RenderPrimitive/RenderTriangle/
// RenderLine, dan Open/Close di grup yang sama) dan tier A
// ke 5 sisanya (Get/SetTransformPipeline, Get/SetRender-
// Pipeline, _rwIm3DGetPool) yang sudah diklaim wave22.
// Tanpa perekam, badan-badan ini tidak teramati penuh:
// pipeline mana yang dieksekusi (slot per prim-type, null
// pada prim-type invalid), packet data yang diteruskan
// (&curPool vs &curPool.stash), isi stash persis saat
// execute (flags hasil OR 0x18, ltm, indices, numIndices
// hasil truncasi line/tri), kode+argumen error _rwerror/
// RwErrorSet, urutan RxHeapGetGlobalHeap/Alloc/Free dan
// isi buffer indeks heap, serta argumen create/destroy
// platform di Open/Close semuanya bisa salah diam-diam di
// balik return/state akhir yang kebetulan sama. Upgrade
// gelombang ini: sink diganti perekam model lewat slot GOT
// kesepuluh impor (RxPipelineExecute, RxHeapGetGlobalHeap,
// RxHeapAlloc, RxHeapFree, _rwerror, RwErrorSet,
// _rwIm3DCreatePlatformTransformPipeline,
// _rwIm3DCreatePlatformRenderPipelines,
// _rwIm3DDestroyPlatformTransformPipeline,
// _rwIm3DDestroyPlatformRenderPipelines; panggilan PLT
// TERAMATI di source/game/Renderer/RwIm3D.cpp) di kedua DSO
// (pola wave37-44; slot rev "rev_<mangled>", fallback nama
// mangled polos). Dengan itu seluruh badan teramati:
// urutan+argumen panggilan sink persis (termasuk snapshot
// pool/stash pada saat Execute), mutasi globals/module/
// _rwIm3DGlobals yang di-seed kedua sisi (blok engine
// fabrikasi per sisi, RwEngineInstance + _rwIm3DModule.
// globalsOffset menunjuk blok rwImmediGlobals 0xE8 pola
// wave15_rw kOffIm3D), dan return. Perilaku di seberang
// sink (node GL pipeline asli, heap asli, pembuatan
// pipeline platform) bukan badan fungsi-fungsi ini dan
// tidak diklaim di sini; semantik perekam (Execute
// mengembalikan preset, Alloc memberi buffer adapter,
// Create menulis sentinel ke slot platform / tidak menulis
// saat gagal, Destroy hanya mencatat dan tidak menyentuh
// slot, _rwerror mengembalikan 0xE000+code) adalah definisi
// sink adapter, dinyatakan eksplisit, dan model-check per
// skrip memastikan kedua sisi yang sama-sama no-op / gagal
// seeding tidak lulus diam-diam.
//
// Alasan termurah sesudah wave44: tepat 8 simbol (batas
// bawah cluster), satu blok globals 0xE8 + module 8 byte,
// fixture fabrikasi tanpa file/JNI/konteks GL/infra baru,
// dan menutup sisa baim3d.cpp (5 tier-A sudah diklaim).
// Pembanding yang ditolak: im3dpipe create/destroy
// platform 4 simbol (di bawah batas cluster sendirian;
// sink RxPipelineCreate/Lock/AddFragment/Unlock + node
// definition OpenGL lebih banyak per simbol, gelombang
// berikut), callback CClumpModelInfo 12 (pohon RwFrame +
// plugin offset node-name/hierarchy per sisi, lebih mahal
// dari satu blok globals), callback VehicleFree 10
// (traversal RwObject/RwFrame + visibility plugin),
// pipeline CustomBuildingDNPipeline/CustomBuildingPipeline
// 15 (RxPipeline node/fragment + env-map state),
// RwRenderState 12 (state cache _ZL + sink GL jauh lebih
// banyak), OpenGLLights 6 (di bawah batas, state lampu
// GL), CShadowCamera 11 (raster/camera RW hidup),
// TextureDatabaseRuntime 14 (streaming/file/texture DB
// hidup), CPlantMgr/CPostEffects/CWaterLevel (dunia/
// render hidup), CCheat (tail-branch tanpa slot GOT,
// alasan wave39-44), NVEvent (nama storage slot rev belum
// terverifikasi, alasan wave37), RwIm2D/CFont (alasan
// wave32/33), sisa jpeg controller (checkpoint pipeline
// hidup, alasan wave39), deflate/trees zlib (layout
// DeflateState rev tak kompatibel ABI), png_image_*
// (pipeline simplified-API + longjmp), layer mpg123 +
// OpenAL capture/source-v (state decoder/context hidup),
// NvAPKInit/Size/Close (JNIEnv hidup / stub divergen,
// alasan wave41), RQ Draw*/texture-target-shader/rqInit/
// SwapBuffers (alasan wave42), CdStream eecdstream_osw
// (thread/state cdstream), EmuRenderTarget/barstate
// (state GL/cache _ZL hidup), OALSource/OALBuffer
// (context OpenAL hidup), InteriorShop/BreakObject/
// clouds/fluff (dunia/render hidup), skeleton Rs*
// (state _ZL preset-view orig tidak ter-seed, alasan
// wave44), baintogl/basprigl _rwOpenGLRaster* (state
// raster/GL hidup), ImplShader/EmuShader (shader closet +
// compile + lighting hidup), RQES2Texture/Shader (objek
// texture/shader + cache hidup), dan CGlass/C3dMarkers/
// CMirrors (dunia/render hidup).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.899 baris / 1.898 nama unik, klaim
// qualified mangled@addr dihitung klaim namanya; sesudah
// file ini sisa 1.891 baris), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w45_transform       RwIm3DTransform              0x275D54
//   w45_end             RwIm3DEnd                    0x275E20
//   w45_render_indexed  RwIm3DRenderIndexedPrimitive 0x275E70
//   w45_render_prim     RwIm3DRenderPrimitive        0x275FD8
//   w45_render_triangle RwIm3DRenderTriangle         0x27613C
//   w45_render_line     RwIm3DRenderLine             0x276238
//   w45_close           _rwIm3DClose                 0x27676C
//   w45_open            _rwIm3DOpen                  0x2767D8
//
// Cakupan cabang:
// - Transform: normal (numElements/elements/stride 0x24,
//   stash.flags|0x18, ltm, Execute(pipeline-transform,
//   &curPool, 1), return vertices); numVertices=0x10000
//   diterima dan terpotong uint16 jadi 0, ltm null, flags
//   0 -> 0x18, Execute null -> return null; numVertices=
//   0x10001 -> _rwerror(0x32)+RwErrorSet(0,0xE032), nol
//   Execute, pool/stash utuh; numVertices=0 vertices null
//   flags 0xFF -> Execute tetap jalan, return null. Field
//   pad pool/stash dan pipeline lain terbukti utuh.
// - End: elements ada -> return 1, seluruh curPool 0x78
//   nol (termasuk stash), pipeline/module utuh, End kedua
//   return 0; elements null -> return 0, pool utuh.
// - RenderIndexedPrimitive: prim 1 (numIndices 7->6), 3
//   (8->6 dan -8->-6 uint32), 2/4/5 tanpa truncasi
//   (termasuk negatif), pipeline slot per prim-type,
//   Execute(pipe,&stash,0), indices diteruskan, flags/ltm
//   stash warisan utuh, nol RxHeapGetGlobalHeap; prim 6/0/
//   -1 -> _rwerror(0x25,prim)+RwErrorSet, stash.pipeline
//   null tetap dieksekusi, return mengikuti preset Execute;
//   elements null -> _rwerror(0x23), nol Execute, stash
//   utuh.
// - RenderPrimitive: prim 1..5 (RxHeapGetGlobalHeap dulu,
//   numIndices=numElements, indices null, pipeline per
//   slot); prim 6/0 error+Execute(null); elements null ->
//   heap tetap dipanggil, error 0x23, nol Execute, stash
//   utuh.
// - RenderTriangle/RenderLine: heap -> Alloc(6/4) ->
//   indices uint16 terpotong (0x10002->2, -1->65535) ->
//   Execute(triList/lineList,&stash,0) numIndices 3/2 ->
//   Free(buffer yang sama, isi terbaca); Execute null ->
//   return 0, Free tetap; elements null -> heap dipanggil,
//   error 0x23, nol Alloc/Execute/Free, stash utuh.
// - Close: DestroyRenderPipelines(&platformRender) lalu
//   DestroyTransformPipeline(&platformTransform) (offset
//   slot persis dari base engine), numInstances-- (3->2
//   dan 0->-1), globalsOffset/argumen offset+numInstances
//   diabaikan, return instance (termasuk null), globals
//   lain utuh.
// - Open: offset baru 0x800 (module.globalsOffset ditulis,
//   numInstances++ 3->4, _rwIm3DGlobals=engine+0x800, blok
//   0xE8 di-nol-kan dari pola 0xA5, CreateTransform lalu
//   CreateRender dengan slot platform persis, pipeline
//   current tetap nol, return instance, blok lama utuh);
//   CreateTransform gagal -> CreateRender tidak dipanggil
//   (short-circuit), kedua Destroy jalan, numInstances
//   kembali 3, offset/_rwIm3DGlobals tidak di-rollback,
//   return null; CreateRender gagal sesudah transform
//   sukses -> kedua Destroy, numInstances 3, return null.
//
// Kalau slot GOT sink mana pun tidak ada di salah satu
// DSO (panggilan BL langsung / nama slot rev beda dari
// dua kandidat) atau global seeding tidak ter-resolve,
// setup gagal eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT kesepuluh sink
// di kedua DSO, nama slot rev-nya, dan resolusi global
// seeding di orig belum terverifikasi tanpa run.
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

namespace wave45 {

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

// Layout TERAMATI RwIm3D.h (baim3d.h/baimmedi.h).
struct Stash { // 0x60
    uint32_t flags;
    uint32_t pad04;
    void* ltm;
    uint32_t numVerts;
    uint32_t pad14;
    void* objVerts;
    void* camVerts;
    void* devVerts;
    void* meshState;
    void* renderState;
    void* pipeline;
    int32_t primType;
    uint32_t pad4C;
    uint16_t* indices;
    uint32_t numIndices;
    uint32_t pad5C;
};
struct Pool { // 0x78
    uint16_t numElements;
    uint16_t pad;
    uint32_t pad04;
    void* elements;
    int32_t stride;
    uint32_t pad14;
    Stash stash;
};
struct RenderPipes { // 0x30, urutan bukan prim-type
    void* triList;
    void* triFan;
    void* triStrip;
    void* lineList;
    void* polyLine;
    void* pointList;
};
struct Globals { // 0xE8
    void* im3DTransformPipeline;
    RenderPipes im3DRenderPipelines;
    void* platformIm3DTransformPipeline;
    RenderPipes platformIm3DRenderPipelines;
    Pool curPool;
};
struct Module { // 0x8
    int32_t globalsOffset;
    int32_t numInstances;
};
static_assert(sizeof(Stash) == 0x60 && sizeof(Pool) == 0x78 &&
              offsetof(Pool, stash) == 0x18 &&
              sizeof(RenderPipes) == 0x30 &&
              offsetof(RenderPipes, lineList) == 0x18 &&
              sizeof(Globals) == 0xE8 &&
              offsetof(Globals, platformIm3DTransformPipeline) ==
                  0x38 &&
              offsetof(Globals, curPool) == 0x70 &&
              sizeof(Module) == 0x8);

constexpr int32_t kOff = 0x400;
constexpr int32_t kOff2 = 0x800;
alignas(16) unsigned char g_eng[2][0x1000];
unsigned char g_vtx[256];
uint16_t g_idx[16];
uint16_t g_heapBuf[8];

// sent() hanya untuk pemakaian runtime; sentinel namespace
// HARUS reinterpret_cast langsung (constant initialization),
// karena .init_array libdtrev di-neuter (batch35 lapis2 wave45:
// sentinel via sent() non-constexpr tetap null dua sisi).
void* sent(uintptr_t v) { return reinterpret_cast<void*>(v); }
void* const kPipeTrans = reinterpret_cast<void*>(uintptr_t(0x51000));
void* const kPipeTri = reinterpret_cast<void*>(uintptr_t(0x51010));
void* const kPipeFan = reinterpret_cast<void*>(uintptr_t(0x51020));
void* const kPipeStrip = reinterpret_cast<void*>(uintptr_t(0x51030));
void* const kPipeLine = reinterpret_cast<void*>(uintptr_t(0x51040));
void* const kPipePoly = reinterpret_cast<void*>(uintptr_t(0x51050));
void* const kPipePoint = reinterpret_cast<void*>(uintptr_t(0x51060));
void* const kPlatTrans = reinterpret_cast<void*>(uintptr_t(0x51100));
void* const kPlatTri = reinterpret_cast<void*>(uintptr_t(0x51110));
void* const kPlatFan = reinterpret_cast<void*>(uintptr_t(0x51120));
void* const kPlatStrip = reinterpret_cast<void*>(uintptr_t(0x51130));
void* const kPlatLine = reinterpret_cast<void*>(uintptr_t(0x51140));
void* const kPlatPoly = reinterpret_cast<void*>(uintptr_t(0x51150));
void* const kPlatPoint = reinterpret_cast<void*>(uintptr_t(0x51160));
void* const kNewPlatTrans = reinterpret_cast<void*>(uintptr_t(0x51200));
void* const kNewPlatTri = reinterpret_cast<void*>(uintptr_t(0x51210));
void* const kNewPlatFan = reinterpret_cast<void*>(uintptr_t(0x51220));
void* const kNewPlatStrip = reinterpret_cast<void*>(uintptr_t(0x51230));
void* const kNewPlatLine = reinterpret_cast<void*>(uintptr_t(0x51240));
void* const kNewPlatPoly = reinterpret_cast<void*>(uintptr_t(0x51250));
void* const kNewPlatPoint = reinterpret_cast<void*>(uintptr_t(0x51260));
void* const kStashPipe = reinterpret_cast<void*>(uintptr_t(0x51300));
void* const kExecRet = reinterpret_cast<void*>(uintptr_t(0x51400));
void* const kHeap = reinterpret_cast<void*>(uintptr_t(0x51500));
void* const kLtm = reinterpret_cast<void*>(uintptr_t(0x51600));
void* const kCam = reinterpret_cast<void*>(uintptr_t(0x51610));
void* const kDev = reinterpret_cast<void*>(uintptr_t(0x51620));
void* const kMesh = reinterpret_cast<void*>(uintptr_t(0x51630));
void* const kRenderState = reinterpret_cast<void*>(uintptr_t(0x51640));
void* const kInstance = reinterpret_cast<void*>(uintptr_t(0x51700));
void* const kGlobalsSentinel = reinterpret_cast<void*>(uintptr_t(0x51800));

Globals* g_curGlobals = nullptr;
unsigned char* g_engBase = nullptr;
std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_vtx) return "VTX";
    if (p == g_idx) return "IDX";
    if (p == g_heapBuf) return "HEAPBUF";
    if (g_curGlobals && p == &g_curGlobals->curPool)
        return "POOL";
    if (g_curGlobals && p == &g_curGlobals->curPool.stash)
        return "STASH";
    if (g_engBase && p == g_engBase + kOff) return "GLOBALS";
    if (g_engBase && p == g_engBase + kOff2) return "GLOBALS2";
    struct Tag { const void* p; const char* name; };
    const Tag tags[] = {
        {kPipeTrans, "P_TRANS"},   {kPipeTri, "P_TRI"},
        {kPipeFan, "P_FAN"},       {kPipeStrip, "P_STRIP"},
        {kPipeLine, "P_LINE"},     {kPipePoly, "P_POLY"},
        {kPipePoint, "P_POINT"},   {kPlatTrans, "PLAT_TRANS"},
        {kPlatTri, "PLAT_TRI"},    {kPlatFan, "PLAT_FAN"},
        {kPlatStrip, "PLAT_STRIP"},{kPlatLine, "PLAT_LINE"},
        {kPlatPoly, "PLAT_POLY"},  {kPlatPoint, "PLAT_POINT"},
        {kNewPlatTrans, "NEW_PLAT_TRANS"},
        {kNewPlatTri, "NEW_PLAT_TRI"},
        {kNewPlatFan, "NEW_PLAT_FAN"},
        {kNewPlatStrip, "NEW_PLAT_STRIP"},
        {kNewPlatLine, "NEW_PLAT_LINE"},
        {kNewPlatPoly, "NEW_PLAT_POLY"},
        {kNewPlatPoint, "NEW_PLAT_POINT"},
        {kStashPipe, "STASH_PIPE"}, {kExecRet, "EXEC_RET"},
        {kHeap, "HEAP"},            {kLtm, "LTM"},
        {kCam, "CAM"},              {kDev, "DEV"},
        {kMesh, "MESH"},            {kRenderState, "RSTATE"},
        {kInstance, "INSTANCE"},
        {kGlobalsSentinel, "GLOBALS_SENT"},
    };
    for (const Tag& t : tags)
        if (p == t.p) return t.name;
    return "BADPTR";
}
std::string slotTag(const void* p) {
    if (!p || !g_engBase) return tagPtr(p);
    long long off = static_cast<const unsigned char*>(p) -
                    g_engBase;
    if (off < 0 || off >= 0x1000) return "BADSLOT";
    return "slot@" + hexOff(off);
}

// Preset perekam (definisi di header file).
void* g_execRet = nullptr;
int32_t g_createTransRet = 1;
int32_t g_createRenderRet = 1;
void resetRun() {
    g_out.clear();
    g_execRet = kExecRet;
    g_createTransRet = 1;
    g_createRenderRet = 1;
    for (size_t i = 0; i < sizeof g_vtx; ++i)
        g_vtx[i] = (unsigned char)(i * 3 + 1);
    for (int i = 0; i < 16; ++i) g_idx[i] = (uint16_t)(10 + i);
    for (int i = 0; i < 8; ++i) g_heapBuf[i] = 0xEEEE;
}

std::string stashLog(const Stash& st) {
    std::string idxVals;
    if (st.indices == g_heapBuf || st.indices == g_idx)
        idxVals = "[" + unum(st.indices[0]) + "," +
                  unum(st.indices[1]) + "," +
                  unum(st.indices[2]) + "]";
    return "stash(flags=" + unum(st.flags) +
           ",pad04=" + unum(st.pad04) +
           ",ltm=" + tagPtr(st.ltm) +
           ",numVerts=" + unum(st.numVerts) +
           ",pad14=" + unum(st.pad14) +
           ",obj=" + tagPtr(st.objVerts) +
           ",cam=" + tagPtr(st.camVerts) +
           ",dev=" + tagPtr(st.devVerts) +
           ",mesh=" + tagPtr(st.meshState) +
           ",rstate=" + tagPtr(st.renderState) +
           ",pipe=" + tagPtr(st.pipeline) +
           ",prim=" + num(st.primType) +
           ",pad4C=" + unum(st.pad4C) +
           ",indices=" + tagPtr(st.indices) + idxVals +
           ",numIndices=" + unum(st.numIndices) +
           ",pad5C=" + unum(st.pad5C) + ")";
}
std::string poolLog(const Pool& pool) {
    return "pool(num=" + unum(pool.numElements) +
           ",pad=" + unum(pool.pad) +
           ",pad04=" + unum(pool.pad04) +
           ",elements=" + tagPtr(pool.elements) +
           ",stride=" + num(pool.stride) +
           ",pad14=" + unum(pool.pad14) + "," +
           stashLog(pool.stash) + ")";
}
std::string pipesLog(const char* name, const RenderPipes& p) {
    return std::string(name) + "(tri=" + tagPtr(p.triList) +
           ",fan=" + tagPtr(p.triFan) +
           ",strip=" + tagPtr(p.triStrip) +
           ",line=" + tagPtr(p.lineList) +
           ",poly=" + tagPtr(p.polyLine) +
           ",point=" + tagPtr(p.pointList) + ")";
}

// Perekam sink.
void* recExecute(void* pipeline, void* data, int32_t flag) {
    std::string s = "Execute(pipe=" + tagPtr(pipeline) +
                    ",data=" + tagPtr(data) +
                    ",flag=" + num(flag);
    if (g_curGlobals)
        s += "," + poolLog(g_curGlobals->curPool);
    out(s + ")->" + tagPtr(g_execRet));
    return g_execRet;
}
void* recHeap() {
    out("RxHeapGetGlobalHeap()->HEAP");
    return kHeap;
}
void* recAlloc(void* heap, uint32_t size) {
    for (int i = 0; i < 8; ++i) g_heapBuf[i] = 0xEEEE;
    out("RxHeapAlloc(" + tagPtr(heap) +
        ",size=" + unum(size) + ")->HEAPBUF");
    return g_heapBuf;
}
void recFree(void* heap, void* mem) {
    std::string vals;
    if (mem == g_heapBuf)
        vals = "[" + unum(g_heapBuf[0]) + "," +
               unum(g_heapBuf[1]) + "," + unum(g_heapBuf[2]) +
               "]";
    out("RxHeapFree(" + tagPtr(heap) + "," + tagPtr(mem) +
        vals + ")");
}
int32_t recRwerror(int32_t code, ...) {
    std::string s = "_rwerror(code=" + hexOff(code);
    if (code == 0x25) {
        va_list ap;
        va_start(ap, code);
        int32_t prim = va_arg(ap, int32_t);
        va_end(ap);
        s += ",prim=" + num(prim);
    }
    int32_t ret = 0xE000 + code;
    out(s + ")->" + hexOff(ret));
    return ret;
}
void recErrorSet(void* error) {
    const int32_t* e = static_cast<const int32_t*>(error);
    out("RwErrorSet(" + num(e[0]) + "," + hexOff(e[1]) + ")");
}
int32_t recCreateTrans(void** slot) {
    out("CreatePlatformTransformPipeline(" + slotTag(slot) +
        ")->" + num(g_createTransRet));
    if (g_createTransRet) *slot = kNewPlatTrans;
    return g_createTransRet;
}
int32_t recCreateRender(RenderPipes* pipes) {
    out("CreatePlatformRenderPipelines(" + slotTag(pipes) +
        ")->" + num(g_createRenderRet));
    if (g_createRenderRet) {
        pipes->triList = kNewPlatTri;
        pipes->triFan = kNewPlatFan;
        pipes->triStrip = kNewPlatStrip;
        pipes->lineList = kNewPlatLine;
        pipes->polyLine = kNewPlatPoly;
        pipes->pointList = kNewPlatPoint;
    }
    return g_createRenderRet;
}
void recDestroyTrans(void** slot) {
    out("DestroyPlatformTransformPipeline(" + slotTag(slot) +
        ",*" + slotTag(slot) + "=" + tagPtr(*slot) + ")");
}
void recDestroyRender(RenderPipes* pipes) {
    out("DestroyPlatformRenderPipelines(" + slotTag(pipes) +
        "," + pipesLog("slots", *pipes) + ")");
}

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave41-44).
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
    Module* module[2] = {};
    void** im3dGlobals[2] = {};
    void* savedEngine[2] = {};
    Module savedModule[2] = {};
    void* savedIm3dGlobals[2] = {};
    bool resolved = false;

    template <typename T>
    T* pick(dt::Ctx& c, int side, const char* name) {
        return side ? c.rev<T*>(name) : c.orig<T*>(name);
    }
    bool resolve(dt::Ctx& c) {
        for (int side = 0; side < 2; ++side) {
            engine[side] =
                pick<void*>(c, side, "RwEngineInstance");
            module[side] = pick<Module>(c, side, "_rwIm3DModule");
            im3dGlobals[side] =
                pick<void*>(c, side, "_rwIm3DGlobals");
            if (!engine[side] || !module[side] ||
                !im3dGlobals[side]) {
                c.check(false,
                        side ? "w45 global rev tidak ter-resolve"
                             : "w45 global orig tidak ter-resolve");
                return false;
            }
            savedEngine[side] = *engine[side];
            savedModule[side] = *module[side];
            savedIm3dGlobals[side] = *im3dGlobals[side];
        }
        resolved = true;
        return true;
    }
    Globals* globalsAt(int side, int32_t off) {
        return reinterpret_cast<Globals*>(g_eng[side] + off);
    }
    // Seed dasar tiap skrip: nilai dikenal, bukan asumsi
    // nilai awal (ctor orig jalan saat dlopen, rev tidak).
    void seedBase(int side) {
        std::memset(g_eng[side], 0xA5, sizeof g_eng[side]);
        Globals* g = globalsAt(side, kOff);
        std::memset(g, 0x5A, sizeof *g);
        g->im3DTransformPipeline = kPipeTrans;
        g->im3DRenderPipelines = {kPipeTri, kPipeFan, kPipeStrip,
                                  kPipeLine, kPipePoly,
                                  kPipePoint};
        g->platformIm3DTransformPipeline = kPlatTrans;
        g->platformIm3DRenderPipelines = {
            kPlatTri, kPlatFan, kPlatStrip,
            kPlatLine, kPlatPoly, kPlatPoint};
        Pool& pool = g->curPool;
        pool.numElements = 7;
        pool.pad = 0xBEEF;
        pool.pad04 = 0x11223344;
        pool.elements = g_vtx;
        pool.stride = 99;
        pool.pad14 = 0x55667788;
        Stash& st = pool.stash;
        st.flags = 0x1234;
        st.pad04 = 0x22334455;
        st.ltm = kLtm;
        st.numVerts = 11;
        st.pad14 = 0x33445566;
        st.objVerts = g_vtx;
        st.camVerts = kCam;
        st.devVerts = kDev;
        st.meshState = kMesh;
        st.renderState = kRenderState;
        st.pipeline = kStashPipe;
        st.primType = 9;
        st.pad4C = 0x44556677;
        st.indices = g_idx;
        st.numIndices = 13;
        st.pad5C = 0x55667799;
        *engine[side] = g_eng[side];
        *module[side] = {kOff, 3};
        *im3dGlobals[side] = kGlobalsSentinel;
        g_engBase = g_eng[side];
        g_curGlobals = g;
    }
    std::string stateLog(int side, int32_t off = kOff) {
        Globals* g = globalsAt(side, off);
        Globals* save = g_curGlobals;
        g_curGlobals = g;
        std::string s =
            "state(off=" + hexOff(off) +
            ",trans=" + tagPtr(g->im3DTransformPipeline) + "," +
            pipesLog("render", g->im3DRenderPipelines) +
            ",platTrans=" +
            tagPtr(g->platformIm3DTransformPipeline) + "," +
            pipesLog("platRender",
                     g->platformIm3DRenderPipelines) +
            "," + poolLog(g->curPool) +
            ",module={off=" + num(module[side]->globalsOffset) +
            ",num=" + num(module[side]->numInstances) +
            "},im3dGlobals=" + tagPtr(*im3dGlobals[side]) +
            ",engine=" +
            (*engine[side] == g_eng[side] ? "ENG" : "BADENG") +
            ")";
        g_curGlobals = save;
        return s;
    }
    void restore() {
        if (!resolved) return;
        for (int side = 0; side < 2; ++side) {
            *engine[side] = savedEngine[side];
            *module[side] = savedModule[side];
            *im3dGlobals[side] = savedIm3dGlobals[side];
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

using TransformFn = void* (*)(void*, uint32_t, void*, uint32_t);
using EndFn = int32_t (*)();
using RenderIndexedFn = int32_t (*)(int32_t, uint16_t*, int32_t);
using RenderPrimFn = int32_t (*)(int32_t);
using RenderTriangleFn = int32_t (*)(int32_t, int32_t, int32_t);
using RenderLineFn = int32_t (*)(int32_t, int32_t);
using CloseFn = void* (*)(void*, int32_t, int32_t);
using OpenFn = void* (*)(void*, int32_t, int32_t);

struct Fns {
    TransformFn transform[2];
    EndFn end[2];
    RenderIndexedFn renderIndexed[2];
    RenderPrimFn renderPrim[2];
    RenderTriangleFn renderTriangle[2];
    RenderLineFn renderLine[2];
    CloseFn close[2];
    OpenFn open[2];
};

// Patch kesepuluh slot sink kedua DSO; anchor =
// RwIm3DTransform per sisi (setup, klaimnya di case
// w45_transform). Nama slot orig = mangled sink; rev =
// "rev_<mangled>", fallback mangled polos.
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_Z15RwIm3DTransformP18RxObjSpace3DVertexj"
                "P11RwMatrixTagj",
                f.transform[0], f.transform[1]) ||
        !c.pair("_Z9RwIm3DEndv", f.end[0], f.end[1]) ||
        !c.pair("_Z28RwIm3DRenderIndexedPrimitive"
                "15RwPrimitiveTypePti",
                f.renderIndexed[0], f.renderIndexed[1]) ||
        !c.pair("_Z21RwIm3DRenderPrimitive15RwPrimitiveType",
                f.renderPrim[0], f.renderPrim[1]) ||
        !c.pair("_Z20RwIm3DRenderTriangleiii",
                f.renderTriangle[0], f.renderTriangle[1]) ||
        !c.pair("_Z16RwIm3DRenderLineii", f.renderLine[0],
                f.renderLine[1]) ||
        !c.pair("_Z12_rwIm3DClosePvii", f.close[0], f.close[1]) ||
        !c.pair("_Z11_rwIm3DOpenPvii", f.open[0], f.open[1]))
        return false;
    if (!s.seed.resolve(c)) return false;
    g_seed = &s.seed;
    struct Sink {
        const char* mangled;
        void* fn;
    };
    const Sink sinks[] = {
        {"_Z17RxPipelineExecuteP10RxPipelinePvi",
         reinterpret_cast<void*>(&recExecute)},
        {"_Z19RxHeapGetGlobalHeapv",
         reinterpret_cast<void*>(&recHeap)},
        {"_Z11RxHeapAllocP6RxHeapj",
         reinterpret_cast<void*>(&recAlloc)},
        {"_Z10RxHeapFreeP6RxHeapPv",
         reinterpret_cast<void*>(&recFree)},
        {"_Z8_rwerroriz", reinterpret_cast<void*>(&recRwerror)},
        {"_Z10RwErrorSetP7RwError",
         reinterpret_cast<void*>(&recErrorSet)},
        {"_Z38_rwIm3DCreatePlatformTransformPipeline"
         "PP10RxPipeline",
         reinterpret_cast<void*>(&recCreateTrans)},
        {"_Z36_rwIm3DCreatePlatformRenderPipelines"
         "P21rwIm3DRenderPipelines",
         reinterpret_cast<void*>(&recCreateRender)},
        {"_Z39_rwIm3DDestroyPlatformTransformPipeline"
         "PP10RxPipeline",
         reinterpret_cast<void*>(&recDestroyTrans)},
        {"_Z37_rwIm3DDestroyPlatformRenderPipelines"
         "P21rwIm3DRenderPipelines",
         reinterpret_cast<void*>(&recDestroyRender)},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            void* anchor =
                reinterpret_cast<void*>(f.transform[side]);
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
                    (std::string("w45 slot GOT ") +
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
    c.check(ok, "w45 GOT patch sink RwIm3D");
    return ok;
}

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, std::initializer_list<const char*> want,
            const char* what, F&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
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
            // Diagnostik batch34 cluster E: log aktual ikut
            // dilaporkan (dipotong) agar model-hilang bisa
            // dibedakan dari divergensi tanpa rerun buta.
            c.check(false,
                    (std::string(what) + " model hilang: " + w +
                     " log=[" + joined.substr(0, 2000) + "]")
                        .c_str());
            return;
        }
    }
    c.check(true, what);
}

Globals* cur(int side) { return g_seed->globalsAt(side, kOff); }

} // namespace wave45

// ------------------------------------------------------------- cases
DT_TEST(wave45, w45_transform,
        "_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Execute(pipe=P_TRANS,data=POOL,flag=1,pool(num=5,",
            "elements=VTX,stride=36,",
            "stash(flags=88,", "ltm=LTM,", "ret=VTX"},
           "w45 transform normal", [&](int side) {
               void* ret = f.transform[side](g_vtx, 5, kLtm, 0x40);
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side));
           });
    // 0x10000 diterima, numElements terpotong jadi 0.
    script(c,
           {"Execute(pipe=P_TRANS,data=POOL,flag=1,pool(num=0,",
            "stash(flags=24,", "ltm=null,", "ret=null"},
           "w45 transform 0x10000", [&](int side) {
               g_execRet = nullptr;
               void* ret =
                   f.transform[side](g_vtx, 0x10000, nullptr, 0);
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side));
           });
    // Di atas batas: error saja, pool/stash utuh.
    script(c,
           {"_rwerror(code=0x32)->0xe032", "RwErrorSet(0,0xe032)",
            "sinks=2", "pool(num=7,", "elements=null,stride=99",
            "ret=null"},
           "w45 transform too-many", [&](int side) {
               cur(side)->curPool.elements = nullptr;
               int before = (int)g_out.size();
               void* ret =
                   f.transform[side](g_vtx, 0x10001, kLtm, 0x40);
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"Execute(pipe=P_TRANS,data=POOL,flag=1,pool(num=0,",
            "elements=null,stride=36", "stash(flags=255,",
            "ret=null"},
           "w45 transform zero-null", [&](int side) {
               void* ret =
                   f.transform[side](nullptr, 0, kLtm, 0xFF);
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave45, w45_end, "_Z9RwIm3DEndv") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"ret1=1", "ret2=0", "sinks=0",
            "pool(num=0,pad=0,pad04=0,elements=null,stride=0,",
            "stash(flags=0,", "trans=P_TRANS"},
           "w45 end active", [&](int side) {
               int before = (int)g_out.size();
               int ret1 = f.end[side]();
               int ret2 = f.end[side]();
               long long nsinks =
                   (long long)g_out.size() - before;
               out("ret1=" + num(ret1));
               out("ret2=" + num(ret2));
               out("sinks=" + num(nsinks));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"ret=0", "sinks=0", "pool(num=7,",
            "elements=null,stride=99", "stash(flags=4660,"},
           "w45 end inactive", [&](int side) {
               cur(side)->curPool.elements = nullptr;
               int before = (int)g_out.size();
               int ret = f.end[side]();
               long long nsinks =
                   (long long)g_out.size() - before;
               out("ret=" + num(ret));
               out("sinks=" + num(nsinks));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave45, w45_render_indexed,
        "_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Sapuan prim valid + truncasi line/tri + negatif.
    script(c,
           {"Execute(pipe=P_LINE,data=STASH,flag=0,",
            "pipe=P_LINE,prim=1,", "numIndices=6,",
            "Execute(pipe=P_TRI,data=STASH,flag=0,",
            "numIndices=4294967290,",
            "Execute(pipe=P_POLY,data=STASH,flag=0,",
            "Execute(pipe=P_STRIP,data=STASH,flag=0,",
            "numIndices=4294967291,",
            "Execute(pipe=P_FAN,data=STASH,flag=0,",
            "stash(flags=4660,", "ltm=LTM,", "rets=1,1,1,1,1,1"},
           "w45 indexed prims", [&](int side) {
               std::string rets = "rets=";
               const struct { int32_t prim; int32_t n; } calls[] = {
                   {1, 7}, {3, 8}, {3, -8},
                   {2, 7}, {4, -5}, {5, 0},
               };
               bool first = true;
               for (auto call : calls) {
                   if (!first) rets += ",";
                   first = false;
                   rets += num(f.renderIndexed[side](
                       call.prim, g_idx, call.n));
               }
               out(rets);
               out(s.seed.stateLog(side));
           });
    // Prim invalid: error, pipeline null tetap dieksekusi.
    script(c,
           {"_rwerror(code=0x25,prim=6)->0xe025",
            "RwErrorSet(0,0xe025)",
            "Execute(pipe=null,data=STASH,flag=0,",
            "pipe=null,prim=6,", "numIndices=9,",
            "_rwerror(code=0x25,prim=0)->0xe025",
            "_rwerror(code=0x25,prim=-1)->0xe025",
            "rets=0,1,1"},
           "w45 indexed invalid", [&](int side) {
               g_execRet = nullptr;
               std::string rets = "rets=";
               rets += num(f.renderIndexed[side](6, g_idx, 9));
               g_execRet = kExecRet;
               rets += "," + num(f.renderIndexed[side](0, g_idx, 4));
               rets += "," +
                       num(f.renderIndexed[side](-1, g_idx, 4));
               out(rets);
               out(s.seed.stateLog(side));
           });
    script(c,
           {"_rwerror(code=0x23)->0xe023", "RwErrorSet(0,0xe023)",
            "sinks=2", "ret=0", "pipe=STASH_PIPE,prim=9,",
            "numIndices=13,"},
           "w45 indexed no-transform", [&](int side) {
               cur(side)->curPool.elements = nullptr;
               int before = (int)g_out.size();
               int ret = f.renderIndexed[side](3, g_idx, 6);
               long long nsinks =
                   (long long)g_out.size() - before;
               out("ret=" + num(ret));
               out("sinks=" + num(nsinks));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave45, w45_render_prim,
        "_Z21RwIm3DRenderPrimitive15RwPrimitiveType") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"RxHeapGetGlobalHeap()->HEAP",
            "Execute(pipe=P_LINE,data=STASH,flag=0,",
            "indices=null,numIndices=7,",
            "Execute(pipe=P_POLY,data=STASH,flag=0,",
            "Execute(pipe=P_TRI,data=STASH,flag=0,",
            "Execute(pipe=P_STRIP,data=STASH,flag=0,",
            "Execute(pipe=P_FAN,data=STASH,flag=0,",
            "rets=1,1,1,1,1"},
           "w45 prim prims", [&](int side) {
               std::string rets = "rets=";
               bool first = true;
               for (int32_t prim : {1, 2, 3, 4, 5}) {
                   if (!first) rets += ",";
                   first = false;
                   rets += num(f.renderPrim[side](prim));
               }
               out(rets);
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RxHeapGetGlobalHeap()->HEAP",
            "_rwerror(code=0x25,prim=6)->0xe025",
            "Execute(pipe=null,data=STASH,flag=0,",
            "pipe=null,prim=6,", "indices=null,numIndices=7,",
            "_rwerror(code=0x25,prim=0)->0xe025", "rets=0,1"},
           "w45 prim invalid", [&](int side) {
               g_execRet = nullptr;
               std::string rets = "rets=";
               rets += num(f.renderPrim[side](6));
               g_execRet = kExecRet;
               rets += "," + num(f.renderPrim[side](0));
               out(rets);
               out(s.seed.stateLog(side));
           });
    // Heap tetap dipanggil walau tidak ada transform.
    script(c,
           {"RxHeapGetGlobalHeap()->HEAP",
            "_rwerror(code=0x23)->0xe023", "sinks=3", "ret=0",
            "pipe=STASH_PIPE,prim=9,", "numIndices=13,"},
           "w45 prim no-transform", [&](int side) {
               cur(side)->curPool.elements = nullptr;
               int before = (int)g_out.size();
               int ret = f.renderPrim[side](3);
               long long nsinks =
                   (long long)g_out.size() - before;
               out("ret=" + num(ret));
               out("sinks=" + num(nsinks));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave45, w45_render_triangle,
        "_Z20RwIm3DRenderTriangleiii") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"RxHeapGetGlobalHeap()->HEAP",
            "RxHeapAlloc(HEAP,size=6)->HEAPBUF",
            "Execute(pipe=P_TRI,data=STASH,flag=0,",
            "pipe=P_TRI,prim=3,",
            "indices=HEAPBUF[1,2,65535],numIndices=3,",
            "RxHeapFree(HEAP,HEAPBUF[1,2,65535])", "ret=1"},
           "w45 triangle normal", [&](int side) {
               out("ret=" + num(f.renderTriangle[side](
                                1, 0x10002, -1)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RxHeapAlloc(HEAP,size=6)->HEAPBUF",
            "indices=HEAPBUF[0,5,9],numIndices=3,",
            "RxHeapFree(HEAP,HEAPBUF[0,5,9])", "ret=0"},
           "w45 triangle exec-null", [&](int side) {
               g_execRet = nullptr;
               out("ret=" +
                   num(f.renderTriangle[side](0, 5, 9)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RxHeapGetGlobalHeap()->HEAP",
            "_rwerror(code=0x23)->0xe023", "sinks=3", "ret=0",
            "pipe=STASH_PIPE,prim=9,", "numIndices=13,"},
           "w45 triangle no-transform", [&](int side) {
               cur(side)->curPool.elements = nullptr;
               int before = (int)g_out.size();
               int ret = f.renderTriangle[side](1, 2, 3);
               long long nsinks =
                   (long long)g_out.size() - before;
               out("ret=" + num(ret));
               out("sinks=" + num(nsinks));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave45, w45_render_line, "_Z16RwIm3DRenderLineii") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"RxHeapGetGlobalHeap()->HEAP",
            "RxHeapAlloc(HEAP,size=4)->HEAPBUF",
            "Execute(pipe=P_LINE,data=STASH,flag=0,",
            "pipe=P_LINE,prim=1,",
            "indices=HEAPBUF[9029,7,61166],numIndices=2,",
            "RxHeapFree(HEAP,HEAPBUF[9029,7,61166])", "ret=1"},
           "w45 line normal", [&](int side) {
               out("ret=" +
                   num(f.renderLine[side](0x12345, 7)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RxHeapAlloc(HEAP,size=4)->HEAPBUF",
            "indices=HEAPBUF[3,4,61166],numIndices=2,",
            "RxHeapFree(HEAP,HEAPBUF[3,4,61166])", "ret=0"},
           "w45 line exec-null", [&](int side) {
               g_execRet = nullptr;
               out("ret=" + num(f.renderLine[side](3, 4)));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"RxHeapGetGlobalHeap()->HEAP",
            "_rwerror(code=0x23)->0xe023", "sinks=3", "ret=0",
            "pipe=STASH_PIPE,prim=9,", "numIndices=13,"},
           "w45 line no-transform", [&](int side) {
               cur(side)->curPool.elements = nullptr;
               int before = (int)g_out.size();
               int ret = f.renderLine[side](1, 2);
               long long nsinks =
                   (long long)g_out.size() - before;
               out("ret=" + num(ret));
               out("sinks=" + num(nsinks));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave45, w45_close, "_Z12_rwIm3DClosePvii") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Slot platform: render di 0x400+0x40, transform 0x438.
    script(c,
           {"DestroyPlatformRenderPipelines(slot@0x440,",
            "slots(tri=PLAT_TRI,fan=PLAT_FAN,strip=PLAT_STRIP,"
            "line=PLAT_LINE,poly=PLAT_POLY,point=PLAT_POINT))",
            "DestroyPlatformTransformPipeline(slot@0x438,"
            "*slot@0x438=PLAT_TRANS)",
            "ret=INSTANCE", "module={off=1024,num=2}",
            "im3dGlobals=GLOBALS_SENT", "trans=P_TRANS"},
           "w45 close normal", [&](int side) {
               void* ret = f.close[side](kInstance, 999, 777);
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side));
           });
    script(c,
           {"ret=null", "module={off=1024,num=-1}"},
           "w45 close null-zero", [&](int side) {
               s.seed.module[side]->numInstances = 0;
               void* ret = f.close[side](nullptr, 0, 0);
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side));
           });
}

DT_TEST(wave45, w45_open, "_Z11_rwIm3DOpenPvii") {
    using namespace wave45;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Sukses di offset baru: blok di-nol-kan, slot platform
    // 0x800+0x38/0x40, current tetap nol, blok lama utuh.
    script(c,
           {"CreatePlatformTransformPipeline(slot@0x838)->1",
            "CreatePlatformRenderPipelines(slot@0x840)->1",
            "ret=INSTANCE",
            "state(off=0x800,trans=null,",
            "render(tri=null,fan=null,strip=null,line=null,"
            "poly=null,point=null)",
            "platTrans=NEW_PLAT_TRANS",
            "platRender(tri=NEW_PLAT_TRI,fan=NEW_PLAT_FAN,"
            "strip=NEW_PLAT_STRIP,line=NEW_PLAT_LINE,"
            "poly=NEW_PLAT_POLY,point=NEW_PLAT_POINT)",
            "pool(num=0,pad=0,pad04=0,elements=null,stride=0,",
            "module={off=2048,num=4}", "im3dGlobals=GLOBALS2",
            "state(off=0x400,trans=P_TRANS,"},
           "w45 open success", [&](int side) {
               void* ret = f.open[side](kInstance, kOff2, 777);
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side, kOff2));
               out(s.seed.stateLog(side, kOff));
           });
    // CreateTransform gagal: render tidak dipanggil, kedua
    // destroy jalan, numInstances kembali, tanpa rollback.
    script(c,
           {"CreatePlatformTransformPipeline(slot@0x838)->0",
            "DestroyPlatformRenderPipelines(slot@0x840,",
            "slots(tri=null,fan=null,strip=null,line=null,"
            "poly=null,point=null))",
            "DestroyPlatformTransformPipeline(slot@0x838,"
            "*slot@0x838=null)",
            "sinks=3", "ret=null", "platTrans=null",
            "module={off=2048,num=3}", "im3dGlobals=GLOBALS2"},
           "w45 open trans-fail", [&](int side) {
               g_createTransRet = 0;
               int before = (int)g_out.size();
               void* ret = f.open[side](kInstance, kOff2, 1);
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side, kOff2));
           });
    // CreateRender gagal sesudah transform sukses.
    script(c,
           {"CreatePlatformTransformPipeline(slot@0x838)->1",
            "CreatePlatformRenderPipelines(slot@0x840)->0",
            "DestroyPlatformRenderPipelines(slot@0x840,",
            "DestroyPlatformTransformPipeline(slot@0x838,"
            "*slot@0x838=NEW_PLAT_TRANS)",
            "sinks=4", "ret=null", "platTrans=NEW_PLAT_TRANS",
            "module={off=2048,num=3}", "im3dGlobals=GLOBALS2"},
           "w45 open render-fail", [&](int side) {
               g_createRenderRet = 0;
               int before = (int)g_out.size();
               void* ret = f.open[side](kInstance, kOff2, 1);
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out("ret=" + tagPtr(ret));
               out(s.seed.stateLog(side, kOff2));
           });
}
