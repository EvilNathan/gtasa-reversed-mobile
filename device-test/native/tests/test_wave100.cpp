// Differential A/B wave 100: upgrade parsial gelombang 70 --
// kantong blanket-avoid CCustomBuildingPipeline +
// CCustomBuildingDNPipeline yang terlewat: 9 simbol, 2092
// byte (Building: CreatePipe 44, CreateCustomObjPipe 176,
// DestroyPipe 48, CustomPipeRenderCB 380 = 648; DN:
// CreatePipe 44, CreateCustomObjPipe 196, DestroyPipe 48,
// CustomPipeInstanceCB 556, CustomPipeRenderCB 600 = 1444).
// HEAD 6f8fa33 (wave99), verified 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.456 baris / 1.432 nama unik, semuanya
// `reversed`; sesudah file ini 1.447 / 1.423. Worker wave99
// menunjuk kantong ini (CCustomBuildingPipeline 4/648)
// sebagai kandidat berikutnya sebelum CFont 7/1920,
// CHAndObject/ProcObjectMan_c per simbol, dan CCredits::
// RenderCredits 24804; audit ulang mengonfirmasi urutan itu
// dan varian DN-nya berbagi infra yang sama persis, jadi
// keduanya diambil sekaligus (9 simbol/2092 byte, tetap
// lebih murah per simbol dari CFont). Asal parsial:
// proposals/renderware/pipes-custom.md memberi kesembilan
// simbol tier B ("F-PIPE: Rx create/lock/fragment/node-
// callback", DestroyPipe "subset null; _rxPipelineDestroy
// nyata dikecualikan", InstanceCB "subset early-return;
// jalur penuh emu_Arrays+instance vertex GL", RenderCB
// "subset count=0/alpha=0; mesh loop emu/render-state/
// DrawStored nyata"); daftar hindari wave39-99 memuatnya
// sebagai blanket-avoid "CustomBuilding"/
// "CCustomBuildingPipeline". Alasan itu gugur per simbol
// oleh infra GOT-recorder wave37-99, dengan alasan baru
// eksplisit: badan kesembilannya hanya membaca field
// fabrikasi (pipe id +0x40/+0x44, nama nodeDef +0x00, mesh
// stride 0x58 dari resEntry+0x34 count uint16 +0x32,
// material texture +0x00/alpha +0x0B/flags +0x1C, texture
// raster +0x00/filter +0x60, raster privateFlags +0x40,
// geometry flags +0x10/+0x13/+0x14/numTexCoordSets +0x24/
// vertexBuffer +0x88, instance +0x04..+0x50), bercabang
// atas guard/flag/preset sink, dan memanggil sink PLT
// biasa. Hal yang dulu tampak menghalangi dinilai ulang
// eksplisit: (1) F-PIPE bukan pipeline hidup: RxPipeline
// Create/Lock/AddFragment/Unlock/FindNodeByName perekam
// preset (pipe/locked/node fabrikasi berbeda tag, jadi
// argumen locked-vs-pipe dan nama nodeDef yang diteruskan
// terbukti), SetInstance/SetRenderCallBack perekam menag
// callback statik internal badan menurut urutan (callback
// itu sendiri -- CustomPipeInstanceCB/RenderCB -- diklaim
// dan dipanggil literal di case-nya sendiri, bukan lewat
// tag ini), _rxPipelineDestroy perekam membuktikan jalur
// gagal lock/fragment/unlock/node (Building) dan
// DestroyPipe non-null yang dulu dikecualikan; perbedaan
// quirk DN (tanpa cek node null: callback dipasang ke node
// null dan pipe tetap dikembalikan) vs Building (destroy +
// null) adalah oracle persis; (2) mesh loop RenderCB
// bukan GL hidup: emu_Enable/DisableAlphaModulate,
// _rwOpenGLSetRenderState(NoExtras), LightsSetMaterial
// Properties, emu_glDisable/glColor4fv, DrawStored (this =
// mesh fabrikasi, ditag indeks mesh), emu_SetSecondVertex
// Color/SetEnvMap/ResetEnvMap/glPopMatrix perekam preset,
// global lighting/colorMaterial/opaqueBlack/DNBalance/
// envMapPluginOffset/RasterExtOffset dialihkan lewat slot
// GOT ke storage fabrikasi per sisi, jadi urutan state,
// skip alpha=0, skip raster-flag (termasuk quirk DN:
// envmap/matrix TIDAK direset pada jalur skip itu), dan
// mutasi _rwOpenGLColorMaterialEnabled=0 + texture+0x61
// terbukti; (3) SetNormalMatrix statik internal DN
// (SENGAJA TIDAK diklaim) dijalankan badan bersama kedua
// sisi di seberang perekam: RwEngineInstance dialihkan ke
// rantai engine/frame fabrikasi, RwMatrixCreate perekam
// mengembalikan dua buffer matrix fabrikasi, RwFrameGetLTM
// perekam mengembalikan LTM berpola, memcpy libc asli
// kedua sisi, dan perekam RwMatrixMultiply mencatat isi
// 16 float kedua matrix persis (LTM tersunting + matrix
// stack diagonal scaleX/scaleY) -- jadi badan statik itu
// terbukti lewat oracle sink-nya tanpa diklaim; doPop
// file-static tanpa slot GOT tidak dialihkan: ia ditulis
// badan itu sendiri (false pada jalur envmap) sebelum
// dibaca pada mesh yang sama, jadi state-nya lahir dari
// badan masing-masing per mesh, bukan seeder; (4) jalur
// penuh InstanceCB bukan GL hidup: emu_ArraysDelete/Reset/
// Indices/Vertex/VertexAttrib/Store dan
// _rxOpenGLAllInOneAtomicInstanceVertexArray perekam
// preset, malloc perekam mengembalikan buffer fabrikasi
// dan mencatat ukuran persis (stride/bufferSize yang
// dihitung badan terbukti dari argumennya), global
// ms_extraVertColourPluginOffset/RwHackNoCompressedTex
// Coords dialihkan per sisi, early-return reinstance/
// vertexBuffer dan mutasi instance +0x04/+0x08/+0x10/
// +0x18/+0x28 adalah state persis. Sink wajib lain diganti
// perekam preset lewat slot GOT di kedua DSO (kandidat
// nama mangled ledger + awalan "rev_" untuk sisi rev;
// semua slot yang ditemukan dipatch). Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang hilang
// hanya menggagalkan case terkait. Klaim hanya simbol yang
// dipanggil literal pada cabang pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-99 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
// klaim, deflate/trees, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/clouds/
// fluff, baintogl/basprigl, RQES2Texture/Shader,
// C3dMarkers sebagai klaim, im3dpipe sebagai klaim,
// CustomBuilding di luar simbol file ini, RwRenderState
// sebagai klaim, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx sebagai klaim,
// TextureDatabaseRuntime/Entry, PlantMgr sebagai klaim,
// CarPlate/Grass/BreakObject/CCollision/FileMgrInit di
// luar simbol wave99, CAEAudioHardware sebagai klaim,
// p2core, ProcObjects, MP3Bank, AEStream sebagai klaim,
// ColStore/IplStore, Shopping, CRope/CRopes,
// CAEPedSpeech, CPlayerInfo, Fire/Projectile/Coronas
// sebagai klaim, Main/Entity/Renderer/World sebagai
// klaim, HandObject/PedModelInfo/Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CPhysical/CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init, CPad::
// UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// gate/skeleton kecil wave61-99, dtor 4/8-byte + D0/gate
// Shutdown, __cxx_global_array_dtor/_GLOBAL__sub_I/
// fragmen e843419/Java_ JNI, Rs*/skeleton ret, RQ/emu/
// ES2/OpenGL GL hidup, jpeg/png_image/mpg123/OpenAL/OAL
// state mesin, NvAPK/NVEvent JNI/EGL hidup, CStreaming/
// CFileLoader loader gate/cache, Interior_c/Group,
// CPostEffects/CWaterLevel/CGlass/CMirrors/CShadows
// render hidup, callback traversal Ped/Models lain).
// Yang lebih murah dari kantong ini ditolak per simbol:
// CCustomBuildingRenderer::Initialise 36/Shutdown 20
// (delegasi gate CustomBuilding), MenuScreen::OnBack 80
// (MobileMenu), CProjectile ctor/D0 +
// CTaskComplexProstituteSolicit dtor (dtor/Projectile),
// CIdleCam (Camera), RenderQueue (RQ), CAEStreamThread
// (AEStream), CCheat, OALSource, TextureDatabaseEntry,
// ES2Texture, CHAndObject, ProcObjectMan_c, CFont,
// CShadowCamera. Penolakan "CustomBuilding" sebagai
// keluarga gugur hanya per simbol dengan alasan di atas.
// CCredits::RenderCredits 24804 dinilai dan ditolak
// gelombang ini: satu simbol 24804 byte jauh lebih mahal
// per simbol dari kantong ini (9 simbol/2092 byte) --
// kandidat berikutnya nilai ulang CFont 7/1920 atau
// CHAndObject/ProcObjectMan_c per simbol sebelum CCredits.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RxPipelineCreate/Lock/AddFragment/Unlock/FindNodeByName
// perekam mengembalikan pipe/locked/node fabrikasi atau
// null preset; RwMatrixCreate perekam mengembalikan
// buffer matrix fabrikasi bergiliran, RwFrameGetLTM
// mengembalikan LTM berpola fabrikasi; malloc perekam
// mengembalikan buffer fabrikasi (ukuran dicatat, isi
// tidak disentuh badan); emu_ArraysStore mengembalikan
// sentinel fabrikasi. Perekam lain hanya mencatat argumen
// persis (pointer ditag nama fabrikasinya, callback statik
// ditag urutan, isi matrix/glColor dicatat) dan
// mengembalikan preset. Tidak ada pipeline/node/GL/emu/
// matrix/engine hidup: semua yang disentuh badan adalah
// log perekam + storage fabrikasi. Perilaku di seberang
// sink (isi Rx pipeline, render-state/GL, DrawStored,
// instance vertex array, registry callback) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: nodeDef null pada
// CreateCustomObjPipe (deref nama tanpa guard di kedua
// kelas), material null / env null / env texture null
// pada jalur envmap DN (deref tanpa guard), bufferSize
// negatif InstanceCB (malloc perekam tetap aman tetapi
// stride negatif bukan cabang pembentuk badan), dan
// count mesh yang melampaui fabrikasi.
//
// Klaim file ini: 9 simbol, 5 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.456 baris /
// 1.432 nama unik; sesudah file ini 1.447 baris /
// 1.423 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w100_building_pipe   CCustomBuildingPipeline::
//                        CreatePipe 0x38C6A4
//                        CCustomBuildingPipeline::
//                        CreateCustomObjPipe 0x38C6D0
//                        CCustomBuildingPipeline::
//                        DestroyPipe 0x38C780
//   w100_dn_pipe         CCustomBuildingDNPipeline::
//                        CreatePipe 0x38B7B0
//                        CCustomBuildingDNPipeline::
//                        CreateCustomObjPipe 0x38B7DC
//                        CCustomBuildingDNPipeline::
//                        DestroyPipe 0x38B8A0
//   w100_building_render CCustomBuildingPipeline::
//                        CustomPipeRenderCB 0x38C990
//   w100_dn_instance     CCustomBuildingDNPipeline::
//                        CustomPipeInstanceCB 0x38BACC
//   w100_dn_render       CCustomBuildingDNPipeline::
//                        CustomPipeRenderCB 0x38BCF8
//
// Cakupan cabang:
// - Pipe (kedua kelas): sukses penuh (id plugin
//   0x53F2009C Building / 0x53F20098 DN di +0x40/+0x44,
//   callback render saja vs instance+render), pipe null,
//   lock null, fragment null, unlock null, node null
//   (Building destroy+null vs DN callback ke null+pipe),
//   CreatePipe sukses/gagal (ObjPipeline + hasil bool),
//   DestroyPipe non-null/null.
// - BuildingRender: count 0, opaque lighting texture,
//   alpha parsial colorMaterial+glColor tanpa texture,
//   alpha 0 skip + meshFlag alpha FF, raster-flag skip
//   dengan DisableAlpha, texture null flags 0x04.
// - DNInstance: reinstance early-return, vertexBuffer
//   early-return, fresh flags 0x18 numTex 2, fresh flags 0
//   numTex 0 tanpa indices, fresh flags 0x08 numTex 1
//   RwHack, reinstance penuh ArraysDelete, reinstance
//   tanpa buffer lama.
// - DNRender: count 0 (SetSecondVertexColor saja),
//   envmap penuh SetNormalMatrix (isi matrix persis),
//   alpha 0 skip + mesh tanpa envmap, raster-flag skip
//   envmap tanpa reset, lighting mati colorMaterial.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat, termasuk malloc dan global berkelas), setup
// case terkait gagal eksplisit: klaim tidak diturunkan ke
// bukti state-akhir saja dan simbol tetap reversed.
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

namespace wave100 {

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
std::string matDump(const void* p) {
    std::string s = "[";
    for (int i = 0; i < 16; ++i) {
        if (i) s += ",";
        s += fnum(rd<float>(p, (size_t)i * 4));
    }
    return s + "]";
}

struct Fixture {
    alignas(16) unsigned char pipe[0x60];
    alignas(16) unsigned char locked[0x60];
    alignas(16) unsigned char nodeDef[0x20];
    alignas(16) unsigned char node[0x20];
    char nodeName[32];
    alignas(16) unsigned char resEntry[0x200];
    alignas(16) unsigned char materials[4][0x40];
    alignas(16) unsigned char textures[4][0x68];
    alignas(16) unsigned char rasters[4][0x80];
    alignas(16) unsigned char envData[0x10];
    alignas(16) unsigned char rasterExt[0x20];
    alignas(16) unsigned char object[0x40];
    alignas(16) unsigned char geometry[0xC0];
    alignas(16) unsigned char instance[0x58];
    alignas(16) unsigned char indices[0x20];
    alignas(16) unsigned char oldBuf[0x20];
    alignas(16) unsigned char storeResult[0x20];
    alignas(16) unsigned char vertexBuf[0x20];
    alignas(16) unsigned char dayColours[0x20];
    alignas(16) unsigned char nightColours[0x20];
    alignas(16) unsigned char mallocBuf[8192];
    alignas(16) unsigned char matrixBufs[2][0x40];
    alignas(16) unsigned char ltm[0x40];
    alignas(16) unsigned char frame[0x20];
    void* engineBlock[2];
    void* innerBlock[2];
    // Global berkelas yang dialihkan per sisi.
    void* objPipeB;
    void* objPipeDN;
    int32_t lighting;
    int32_t colorMat;
    float opaque[4];
    float dnBalance;
    int32_t envOffset;
    int32_t rasterExtOffset;
    int32_t extraOffset;
    uint8_t rwHack;
    void* engineVar;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t pipeNull = 0;
    int32_t lockNull = 0;
    int32_t fragNull = 0;
    int32_t unlockNull = 0;
    int32_t nodeNull = 0;
    int32_t matrixIdx = 0;
};
Preset g_pre;

void* g_staticCb[4] = {};
int g_staticCbCount = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.pipe) return "pipe";
    if (p == F.locked) return "locked";
    if (p == F.nodeDef) return "nodeDef";
    if (p == F.node) return "node";
    if (p == F.resEntry) return "resEntry";
    for (int i = 0; i < 4; ++i) {
        if (p == F.resEntry + 0x34 + i * 0x58)
            return "mesh" + num(i);
        if (p == F.materials[i]) return "mat" + num(i);
        if (p == F.textures[i]) return "tex" + num(i);
        if (p == F.rasters[i]) return "raster" + num(i);
    }
    if (p == F.envData) return "envData";
    if (p == F.rasterExt) return "rasterExt";
    if (p == F.object) return "object";
    if (p == F.geometry) return "geometry";
    if (p == F.instance) return "instance";
    if (p == F.indices) return "indices";
    if (p == F.oldBuf) return "oldBuf";
    if (p == F.storeResult) return "storeResult";
    if (p == F.vertexBuf) return "vertexBuf";
    if (p == F.dayColours) return "dayColours";
    if (p == F.nightColours) return "nightColours";
    if (p == F.mallocBuf) return "mallocBuf";
    if (p == F.matrixBufs[0]) return "matBuf0";
    if (p == F.matrixBufs[1]) return "matBuf1";
    if (p == F.ltm) return "ltm";
    if (p == F.frame) return "frame";
    if (p == F.opaque) return "opaqueBlack";
    return "other";
}
std::string tagCb(const void* p) {
    if (!p) return "null";
    for (int i = 0; i < g_staticCbCount; ++i)
        if (p == g_staticCb[i]) return "staticCb" + num(i);
    if (g_staticCbCount < 4) {
        g_staticCb[g_staticCbCount] = const_cast<void*>(p);
        return "staticCb" + num(g_staticCbCount++);
    }
    return "cb?";
}
std::string tagValue(void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x10000) return num((long long)v);
    return tagPtr(p);
}

void resetRun() {
    g_out.clear();
    g_staticCbCount = 0;
    for (int i = 0; i < 4; ++i) g_staticCb[i] = nullptr;
}

// ---------------------------------------------------------- recorders
void* rec_PipelineCreate() {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.pipeNull ? nullptr : (void*)F.pipe;
    out("RxPipelineCreate()->" + tagPtr(r));
    return r;
}
void* rec_NodeDef() {
    Fixture& F = g_fix[g_side];
    out("RxNodeDefinitionGetOpenGLAtomicAllInOne()->nodeDef");
    return F.nodeDef;
}
void* rec_PipelineLock(void* pipe) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.lockNull ? nullptr : (void*)F.locked;
    out("RxPipelineLock(" + tagPtr(pipe) + ")->" + tagPtr(r));
    return r;
}
void* rec_AddFragment(void* pipe, void* a, void* nodeDef,
                      void* term) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.fragNull ? nullptr : (void*)F.locked;
    out("RxLockedPipeAddFragment(" + tagPtr(pipe) + "," +
        tagPtr(a) + "," + tagPtr(nodeDef) + "," + tagPtr(term) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_PipelineUnlock(void* pipe) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.unlockNull ? nullptr : (void*)F.locked;
    out("RxLockedPipeUnlock(" + tagPtr(pipe) + ")->" + tagPtr(r));
    return r;
}
void* rec_FindNode(void* pipe, const char* name, void* node,
                   void* index) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.nodeNull ? nullptr : (void*)F.node;
    out("RxPipelineFindNodeByName(" + tagPtr(pipe) + ",\"" +
        std::string(name ? name : "null") + "\"," + tagPtr(node) +
        "," + tagPtr(index) + ")->" + tagPtr(r));
    return r;
}
void rec_SetInstanceCb(void* node, void* cb) {
    out("RxOpenGLAllInOneSetInstanceCallBack(" + tagPtr(node) +
        "," + tagCb(cb) + ")");
}
void rec_SetRenderCb(void* node, void* cb) {
    out("RxOpenGLAllInOneSetRenderCallBack(" + tagPtr(node) +
        "," + tagCb(cb) + ")");
}
void rec_PipelineDestroy(void* pipe) {
    out("_rxPipelineDestroy(" + tagPtr(pipe) + ")");
}

void rec_EnableAlpha(float alpha) {
    out("emu_EnableAlphaModulate(" + fnum(alpha) + ")");
}
void rec_DisableAlpha() { out("emu_DisableAlphaModulate()"); }
void rec_SetRenderState(int32_t state, void* value) {
    out("_rwOpenGLSetRenderState(" + num(state) + "," +
        tagValue(value) + ")");
}
void rec_SetRenderStateNoExtras(int32_t state, void* value) {
    out("_rwOpenGLSetRenderStateNoExtras(" + num(state) + "," +
        tagValue(value) + ")");
}
void rec_LightsMaterial(void* material, uint32_t flags) {
    out("_rwOpenGLLightsSetMaterialProperties(" +
        tagPtr(material) + "," + hexnum(flags) + ")");
}
void rec_GlDisable(uint32_t cap) {
    out("emu_glDisable(" + hexnum(cap) + ")");
}
void rec_GlColor4fv(const float* colour) {
    out("emu_glColor4fv(" + tagPtr(colour) + "=[" +
        fnum(colour[0]) + "," + fnum(colour[1]) + "," +
        fnum(colour[2]) + "," + fnum(colour[3]) + "])");
}
void rec_DrawStored(void* self) {
    out("DrawStored(" + tagPtr(self) + ")");
}
void rec_SetSecondVertexColor(uint8_t enable, float balance) {
    out("emu_SetSecondVertexColor(" + num(enable) + "," +
        fnum(balance) + ")");
}
void rec_SetEnvMap(void* rasterExt, float shininess,
                   int32_t refl) {
    out("emu_SetEnvMap(" + tagPtr(rasterExt) + "," +
        fnum(shininess) + "," + num(refl) + ")");
}
void rec_ResetEnvMap() { out("emu_ResetEnvMap()"); }
void rec_GlPopMatrix() { out("emu_glPopMatrix()"); }
void rec_GlPushMatrix() { out("emu_glPushMatrix()"); }
void rec_GlMatrixMode(uint32_t mode) {
    out("emu_glMatrixMode(" + hexnum(mode) + ")");
}
void rec_GlLoadIdentity() { out("emu_glLoadIdentity()"); }
void* rec_MatrixCreate() {
    Fixture& F = g_fix[g_side];
    void* r = F.matrixBufs[g_pre.matrixIdx++ & 1];
    out("RwMatrixCreate()->" + tagPtr(r));
    return r;
}
void rec_MatrixDestroy(void* matrix) {
    out("RwMatrixDestroy(" + tagPtr(matrix) + ")");
}
void* rec_FrameGetLTM(void* frame) {
    Fixture& F = g_fix[g_side];
    out("RwFrameGetLTM(" + tagPtr(frame) + ")->ltm");
    return F.ltm;
}
void* rec_MatrixMultiply(void* dst, const void* a,
                         const void* b) {
    out("RwMatrixMultiply(" + tagPtr(dst) + "," + tagPtr(a) +
        "=" + matDump(a) + "," +
        (tagPtr(b) == "other" ? std::string("stack")
                              : tagPtr(b)) +
        "=" + matDump(b) + ")->" + tagPtr(dst));
    return dst;
}
void rec_ApplyRwMatrix(void* matrix) {
    out("_rwOpenGLApplyRwMatrix(" + tagPtr(matrix) + ")");
}

void rec_ArraysDelete(uint64_t id) {
    Fixture& F = g_fix[g_side];
    std::string t = id == reinterpret_cast<uint64_t>(F.oldBuf)
                        ? "oldBuf"
                        : hexnum(id);
    out("emu_ArraysDelete(" + t + ")");
}
void rec_InstanceVertexArray(void* instance, const void* atomic,
                             const void* geometry, int32_t flags,
                             int32_t numTex, int32_t reinstance,
                             uint8_t* buffer, void* night,
                             void* day) {
    out("_rxOpenGLAllInOneAtomicInstanceVertexArray(" +
        tagPtr(instance) + "," + tagPtr(atomic) + "," +
        tagPtr(geometry) + "," + hexnum((uint32_t)flags) + "," +
        num(numTex) + "," + num(reinstance) + "," +
        tagPtr(buffer) + "," + tagPtr(night) + "," +
        tagPtr(day) + ")");
}
void rec_ArraysReset() { out("emu_ArraysReset()"); }
void rec_ArraysIndices(void* indices, uint32_t type,
                       uint32_t count) {
    out("emu_ArraysIndices(" + tagPtr(indices) + "," +
        hexnum(type) + "," + num(count) + ")");
}
void rec_ArraysVertex(void* buffer, uint32_t a, uint32_t b,
                      uint32_t stride) {
    out("emu_ArraysVertex(" + tagPtr(buffer) + "," + num(a) +
        "," + num(b) + "," + num(stride) + ")");
}
void rec_ArraysVertexAttrib(uint32_t index, int32_t size,
                            uint32_t type, uint8_t normalized,
                            int32_t offset) {
    out("emu_ArraysVertexAttrib(" + num(index) + "," + num(size) +
        "," + hexnum(type) + "," + num(normalized) + "," +
        num(offset) + ")");
}
void* rec_ArraysStore(uint8_t a, uint8_t b) {
    Fixture& F = g_fix[g_side];
    out("emu_ArraysStore(" + num(a) + "," + num(b) +
        ")->storeResult");
    return F.storeResult;
}
void* rec_Malloc(size_t size) {
    Fixture& F = g_fix[g_side];
    void* r = size <= sizeof F.mallocBuf ? (void*)F.mallocBuf
                                         : nullptr;
    out("malloc(" + num((long long)size) + ")->" + tagPtr(r));
    return r;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    std::strncpy(F.nodeName, "atomicAllInOne",
                 sizeof F.nodeName - 1);
    wr<void*>(F.nodeDef, 0x00, F.nodeName);
    wr<uint32_t>(F.pipe, 0x40, 0x11111111u);
    wr<uint32_t>(F.pipe, 0x44, 0x22222222u);
    for (int i = 0; i < 4; ++i) {
        wr<void*>(F.materials[i], 0x00, F.textures[i]);
        F.materials[i][0x0B] = 0xFF;
        wr<int32_t>(F.materials[i], 0x1C, 0);
        wr<void*>(F.materials[i], 0x20, F.envData);
        wr<void*>(F.textures[i], 0x00, F.rasters[i]);
        F.textures[i][0x60] = (uint8_t)(0x30 + i);
        F.textures[i][0x61] = 0x77;
        F.rasters[i][0x40] = 0;
        wr<void*>(F.rasters[i], 0x48, F.rasterExt);
        unsigned char* mesh = F.resEntry + 0x34 + i * 0x58;
        wr<void*>(mesh, 0x48, F.materials[i]);
        wr<int32_t>(mesh, 0x50, 0);
    }
    // Env data: scaleX 16 (2.0), scaleY -8 (-1.0), shininess 128.
    F.envData[0] = 16;
    F.envData[1] = (uint8_t)-8;
    F.envData[4] = 128;
    wr<void*>(F.envData, 0x08, F.textures[3]);
    wr<void*>(F.object, 0x30, F.geometry);
    wr<void*>(F.geometry, 0x88, F.vertexBuf);
    wr<void*>(F.geometry, 0x90, F.dayColours);
    wr<void*>(F.geometry, 0x98, F.nightColours);
    for (int i = 0; i < 16; ++i)
        wr<float>(F.ltm, (size_t)i * 4, 1.0f + 0.5f * (float)i);
    F.engineBlock[0] = F.innerBlock;
    F.innerBlock[1] = F.frame;
    F.engineVar = F.engineBlock;
    F.lighting = 1;
    F.colorMat = 0;
    F.opaque[0] = 0.0f;
    F.opaque[1] = 0.0f;
    F.opaque[2] = 0.0f;
    F.opaque[3] = 1.0f;
    F.dnBalance = 0.75f;
    F.envOffset = 0x20;
    F.rasterExtOffset = 0x48;
    F.extraOffset = 0x90;
    F.rwHack = 0;
}
void setMesh(int side, int idx, uint8_t alpha, int32_t meshFlag,
             int32_t matFlags, int texIdx, uint8_t rasterFlag) {
    Fixture& F = g_fix[side];
    unsigned char* mesh = F.resEntry + 0x34 + idx * 0x58;
    wr<int32_t>(mesh, 0x50, meshFlag);
    F.materials[idx][0x0B] = alpha;
    wr<int32_t>(F.materials[idx], 0x1C, matFlags);
    wr<void*>(F.materials[idx], 0x00,
              texIdx >= 0 ? (void*)F.textures[texIdx] : nullptr);
    if (texIdx >= 0) F.rasters[texIdx][0x40] = rasterFlag;
}
void setCount(int side, uint16_t count) {
    wr<uint16_t>(g_fix[side].resEntry, 0x32, count);
}
void dumpPipeState(int which) {
    Fixture& F = g_fix[g_side];
    out("state pipeIds=" + hexnum(rd<uint32_t>(F.pipe, 0x40)) +
        "," + hexnum(rd<uint32_t>(F.pipe, 0x44)) +
        " objPipe=" +
        tagPtr(which == 0 ? F.objPipeB : F.objPipeDN));
}
void dumpRenderState() {
    Fixture& F = g_fix[g_side];
    out("state lighting=" + num(F.lighting) +
        " colorMat=" + num(F.colorMat) +
        " tex0_61=" + hexnum(F.textures[0][0x61]) +
        " tex3_61=" + hexnum(F.textures[3][0x61]));
}
void dumpInstanceState() {
    Fixture& F = g_fix[g_side];
    out("state inst4=" + hexnum((uint32_t)rd<int32_t>(F.instance, 0x04)) +
        " inst8=" + num(rd<int32_t>(F.instance, 0x08)) +
        " inst10=" + num(rd<int32_t>(F.instance, 0x10)) +
        " inst18=" + tagPtr(rd<void*>(F.instance, 0x18)) +
        " inst28=" + tagPtr(rd<void*>(F.instance, 0x28)));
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

constexpr uint32_t kM_pipeB = 1u << 0;
constexpr uint32_t kM_pipeDN = 1u << 1;
constexpr uint32_t kM_renderB = 1u << 2;
constexpr uint32_t kM_instance = 1u << 3;
constexpr uint32_t kM_renderDN = 1u << 4;
constexpr uint32_t kM_pipe = kM_pipeB | kM_pipeDN;
constexpr uint32_t kM_render = kM_renderB | kM_renderDN;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Z16RxPipelineCreatev",
     reinterpret_cast<void*>(&rec_PipelineCreate), kM_pipe},
    {"_Z39RxNodeDefinitionGetOpenGLAtomicAllInOnev",
     reinterpret_cast<void*>(&rec_NodeDef), kM_pipe},
    {"_Z14RxPipelineLockP10RxPipeline",
     reinterpret_cast<void*>(&rec_PipelineLock), kM_pipe},
    {"_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz",
     reinterpret_cast<void*>(&rec_AddFragment), kM_pipe},
    {"_Z18RxLockedPipeUnlockP10RxPipeline",
     reinterpret_cast<void*>(&rec_PipelineUnlock), kM_pipe},
    {"_Z24RxPipelineFindNodeByNameP10RxPipelinePKcP14RxPipelineNodePi",
     reinterpret_cast<void*>(&rec_FindNode), kM_pipe},
    {"_Z35RxOpenGLAllInOneSetInstanceCallBackP14RxPipelineNodePFiPvP24RxOpenGLMeshInstanceDataiiE",
     reinterpret_cast<void*>(&rec_SetInstanceCb), kM_pipeDN},
    {"_Z33RxOpenGLAllInOneSetRenderCallBackP14RxPipelineNodePFvP10RwResEntryPvhjE",
     reinterpret_cast<void*>(&rec_SetRenderCb), kM_pipe},
    {"_Z18_rxPipelineDestroyP10RxPipeline",
     reinterpret_cast<void*>(&rec_PipelineDestroy), kM_pipe},
    {"_Z23emu_EnableAlphaModulatef",
     reinterpret_cast<void*>(&rec_EnableAlpha), kM_render},
    {"_Z24emu_DisableAlphaModulatev",
     reinterpret_cast<void*>(&rec_DisableAlpha), kM_render},
    {"_Z23_rwOpenGLSetRenderState13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_SetRenderState), kM_render},
    {"_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_SetRenderStateNoExtras),
     kM_render},
    {"_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj",
     reinterpret_cast<void*>(&rec_LightsMaterial), kM_render},
    {"_Z13emu_glDisablej",
     reinterpret_cast<void*>(&rec_GlDisable), kM_render},
    {"_Z14emu_glColor4fvPKf",
     reinterpret_cast<void*>(&rec_GlColor4fv), kM_render},
    {"_ZN24RxOpenGLMeshInstanceData10DrawStoredEv",
     reinterpret_cast<void*>(&rec_DrawStored), kM_render},
    {"_Z24emu_SetSecondVertexColorhf",
     reinterpret_cast<void*>(&rec_SetSecondVertexColor),
     kM_renderDN},
    {"_Z13emu_SetEnvMapPvfi",
     reinterpret_cast<void*>(&rec_SetEnvMap), kM_renderDN},
    {"_Z15emu_ResetEnvMapv",
     reinterpret_cast<void*>(&rec_ResetEnvMap), kM_renderDN},
    {"_Z15emu_glPopMatrixv",
     reinterpret_cast<void*>(&rec_GlPopMatrix), kM_renderDN},
    {"_Z16emu_glPushMatrixv",
     reinterpret_cast<void*>(&rec_GlPushMatrix), kM_renderDN},
    {"_Z16emu_glMatrixModej",
     reinterpret_cast<void*>(&rec_GlMatrixMode), kM_renderDN},
    {"_Z18emu_glLoadIdentityv",
     reinterpret_cast<void*>(&rec_GlLoadIdentity), kM_renderDN},
    {"_Z14RwMatrixCreatev",
     reinterpret_cast<void*>(&rec_MatrixCreate), kM_renderDN},
    {"_Z15RwMatrixDestroyP11RwMatrixTag",
     reinterpret_cast<void*>(&rec_MatrixDestroy), kM_renderDN},
    {"_Z13RwFrameGetLTMP7RwFrame",
     reinterpret_cast<void*>(&rec_FrameGetLTM), kM_renderDN},
    {"_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_",
     reinterpret_cast<void*>(&rec_MatrixMultiply), kM_renderDN},
    {"_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag",
     reinterpret_cast<void*>(&rec_ApplyRwMatrix), kM_renderDN},
    {"_Z16emu_ArraysDeletey",
     reinterpret_cast<void*>(&rec_ArraysDelete), kM_instance},
    {"_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlagiiPhP6RwRGBASA_",
     reinterpret_cast<void*>(&rec_InstanceVertexArray),
     kM_instance},
    {"_Z15emu_ArraysResetv",
     reinterpret_cast<void*>(&rec_ArraysReset), kM_instance},
    {"_Z17emu_ArraysIndicesPvjj",
     reinterpret_cast<void*>(&rec_ArraysIndices), kM_instance},
    {"_Z16emu_ArraysVertexPvjjj",
     reinterpret_cast<void*>(&rec_ArraysVertex), kM_instance},
    {"_Z22emu_ArraysVertexAttribjijhi",
     reinterpret_cast<void*>(&rec_ArraysVertexAttrib),
     kM_instance},
    {"_Z15emu_ArraysStorehh",
     reinterpret_cast<void*>(&rec_ArraysStore), kM_instance},
    {"malloc", reinterpret_cast<void*>(&rec_Malloc), kM_instance},
};

struct Fns {
    void* fn[9][2];
};
const char* const kClaimNames[9] = {
    "_ZN23CCustomBuildingPipeline10CreatePipeEv",
    "_ZN23CCustomBuildingPipeline19CreateCustomObjPipeEv",
    "_ZN23CCustomBuildingPipeline11DestroyPipeEv",
    "_ZN23CCustomBuildingPipeline18CustomPipeRenderCBEP10RwResEntryPvhj",
    "_ZN25CCustomBuildingDNPipeline10CreatePipeEv",
    "_ZN25CCustomBuildingDNPipeline19CreateCustomObjPipeEv",
    "_ZN25CCustomBuildingDNPipeline11DestroyPipeEv",
    "_ZN25CCustomBuildingDNPipeline20CustomPipeInstanceCBEPvP24RxOpenGLMeshInstanceDataii",
    "_ZN25CCustomBuildingDNPipeline18CustomPipeRenderCBEP10RwResEntryPvhj",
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
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w100 slot GOT ") +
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
            {"_ZN23CCustomBuildingPipeline11ObjPipelineE",
             (void*)&F.objPipeB, kM_pipeB},
            {"_ZN25CCustomBuildingDNPipeline11ObjPipelineE",
             (void*)&F.objPipeDN, kM_pipeDN},
            {"_rwOpenGLLightingEnabled", (void*)&F.lighting,
             kM_render},
            {"_rwOpenGLColorMaterialEnabled", (void*)&F.colorMat,
             kM_render},
            {"_rwOpenGLOpaqueBlack", (void*)F.opaque, kM_render},
            {"_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE",
             (void*)&F.dnBalance, kM_renderDN},
            {"_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE",
             (void*)&F.envOffset, kM_renderDN},
            {"RasterExtOffset", (void*)&F.rasterExtOffset,
             kM_renderDN},
            {"RwEngineInstance", (void*)&F.engineVar, kM_renderDN},
            {"_ZN25CCustomBuildingDNPipeline30ms_extraVertColourPluginOffsetE",
             (void*)&F.extraOffset, kM_instance},
            {"RwHackNoCompressedTexCoords", (void*)&F.rwHack,
             kM_instance},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w100 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w100 GOT patch sink+global CustomBuilding");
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

// Skrip pipe bersama; base = indeks CreatePipe kelas itu,
// which 0=Building 1=DN (quirk node null + callback beda).
void pipeScripts(dt::Ctx& c, Fns& f, int base, int which,
                 const char* pluginId) {
    using CreatePipeFn = int32_t (*)();
    using CreateObjFn = void* (*)();
    using DestroyFn = void (*)();
    auto callObj = [&](int side) {
        void* r = reinterpret_cast<CreateObjFn>(f.fn[base + 1][side])();
        out("result=" + tagPtr(r));
        dumpPipeState(which);
    };
    std::string cbs =
        which == 0
            ? "RxOpenGLAllInOneSetRenderCallBack(node,staticCb0)"
            : "RxOpenGLAllInOneSetInstanceCallBack(node,staticCb0)\n"
              "RxOpenGLAllInOneSetRenderCallBack(node,staticCb1)";
    script(c,
           {"RxPipelineCreate()->pipe\n"
            "RxNodeDefinitionGetOpenGLAtomicAllInOne()->nodeDef\n"
            "RxPipelineLock(pipe)->locked\n"
            "RxLockedPipeAddFragment(locked,null,nodeDef,null)"
            "->locked\n"
            "RxLockedPipeUnlock(locked)->locked\n"
            "RxPipelineFindNodeByName(pipe,\"atomicAllInOne\","
            "null,null)->node",
            cbs, "result=pipe",
            std::string("state pipeIds=") + pluginId + "," +
                pluginId + " objPipe=null"},
           {"_rxPipelineDestroy"},
           which == 0 ? "w100 building createobj sukses"
                      : "w100 dn createobj sukses",
           [&](int side) { callObj(side); });
    script(c, {"RxPipelineCreate()->null", "result=null",
               "state pipeIds=0x11111111,0x22222222"},
           {"RxPipelineLock", "_rxPipelineDestroy", "CallBack"},
           which == 0 ? "w100 building createobj pipe null"
                      : "w100 dn createobj pipe null",
           [&](int side) {
               g_pre.pipeNull = 1;
               callObj(side);
           });
    script(c,
           {"RxPipelineLock(pipe)->null\n_rxPipelineDestroy(pipe)",
            "result=null"},
           {"RxLockedPipeAddFragment", "CallBack"},
           which == 0 ? "w100 building createobj lock null"
                      : "w100 dn createobj lock null",
           [&](int side) {
               g_pre.lockNull = 1;
               callObj(side);
           });
    script(c,
           {"RxLockedPipeAddFragment(locked,null,nodeDef,null)"
            "->null\n_rxPipelineDestroy(pipe)",
            "result=null"},
           {"RxLockedPipeUnlock", "CallBack"},
           which == 0 ? "w100 building createobj fragment null"
                      : "w100 dn createobj fragment null",
           [&](int side) {
               g_pre.fragNull = 1;
               callObj(side);
           });
    script(c,
           {"RxLockedPipeUnlock(locked)->null\n"
            "_rxPipelineDestroy(pipe)",
            "result=null"},
           {"RxPipelineFindNodeByName", "CallBack"},
           which == 0 ? "w100 building createobj unlock null"
                      : "w100 dn createobj unlock null",
           [&](int side) {
               g_pre.unlockNull = 1;
               callObj(side);
           });
    if (which == 0) {
        script(c,
               {"RxPipelineFindNodeByName(pipe,\"atomicAllInOne\","
                "null,null)->null\n_rxPipelineDestroy(pipe)",
                "result=null",
                "state pipeIds=0x11111111,0x22222222"},
               {"CallBack"},
               "w100 building createobj node null destroy",
               [&](int side) {
                   g_pre.nodeNull = 1;
                   callObj(side);
               });
    } else {
        script(c,
               {"RxPipelineFindNodeByName(pipe,\"atomicAllInOne\","
                "null,null)->null",
                "RxOpenGLAllInOneSetInstanceCallBack(null,"
                "staticCb0)",
                "RxOpenGLAllInOneSetRenderCallBack(null,"
                "staticCb1)",
                "result=pipe",
                std::string("state pipeIds=") + pluginId + "," +
                    pluginId},
               {"_rxPipelineDestroy"},
               "w100 dn createobj node null tetap pipe quirk",
               [&](int side) {
                   g_pre.nodeNull = 1;
                   callObj(side);
               });
    }
    script(c,
           {"result=1",
            std::string("state pipeIds=") + pluginId + "," +
                pluginId + " objPipe=pipe"},
           {"_rxPipelineDestroy"},
           which == 0 ? "w100 building createpipe sukses"
                      : "w100 dn createpipe sukses",
           [&](int side) {
               int32_t r =
                   reinterpret_cast<CreatePipeFn>(f.fn[base][side])();
               out("result=" + num(r));
               dumpPipeState(which);
           });
    script(c,
           {"RxPipelineLock(pipe)->null", "result=0",
            "objPipe=null"},
           {"CallBack"},
           which == 0 ? "w100 building createpipe gagal"
                      : "w100 dn createpipe gagal",
           [&](int side) {
               g_pre.lockNull = 1;
               int32_t r =
                   reinterpret_cast<CreatePipeFn>(f.fn[base][side])();
               out("result=" + num(r));
               dumpPipeState(which);
           });
    script(c, {"_rxPipelineDestroy(pipe)", "objPipe=null"}, {},
           which == 0 ? "w100 building destroypipe non-null"
                      : "w100 dn destroypipe non-null",
           [&](int side) {
               Fixture& F = g_fix[side];
               if (which == 0) F.objPipeB = F.pipe;
               else F.objPipeDN = F.pipe;
               reinterpret_cast<DestroyFn>(f.fn[base + 2][side])();
               dumpPipeState(which);
           });
    script(c, {"objPipe=null"}, {"_rxPipelineDestroy"},
           which == 0 ? "w100 building destroypipe null"
                      : "w100 dn destroypipe null",
           [&](int side) {
               reinterpret_cast<DestroyFn>(f.fn[base + 2][side])();
               dumpPipeState(which);
           });
}

} // namespace wave100

// ------------------------------------------------------------- cases
DT_TEST(wave100, w100_building_pipe,
        "_ZN23CCustomBuildingPipeline10CreatePipeEv",
        "_ZN23CCustomBuildingPipeline19CreateCustomObjPipeEv",
        "_ZN23CCustomBuildingPipeline11DestroyPipeEv") {
    using namespace wave100;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pipeB)) return;
    pipeScripts(c, f, 0, 0, "0x53f2009c");
}

DT_TEST(wave100, w100_dn_pipe,
        "_ZN25CCustomBuildingDNPipeline10CreatePipeEv",
        "_ZN25CCustomBuildingDNPipeline19CreateCustomObjPipeEv",
        "_ZN25CCustomBuildingDNPipeline11DestroyPipeEv") {
    using namespace wave100;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pipeDN)) return;
    pipeScripts(c, f, 4, 1, "0x53f20098");
}

DT_TEST(wave100, w100_building_render,
        "_ZN23CCustomBuildingPipeline18CustomPipeRenderCBEP10RwResEntryPvhj") {
    using namespace wave100;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_renderB)) return;
    using RenderFn = void (*)(void*, void*, uint8_t, uint32_t);
    auto call = [&](int side, uint32_t flags) {
        Fixture& F = g_fix[side];
        reinterpret_cast<RenderFn>(f.fn[3][side])(F.resEntry,
                                                  nullptr, 0,
                                                  flags);
        dumpRenderState();
    };
    script(c, {"state lighting=1 colorMat=0"},
           {"DrawStored", "SetRenderState", "emu_"},
           "w100 building render count nol", [&](int side) {
               setCount(side, 0);
               call(side, 0x8C);
           });
    script(c,
           {"_rwOpenGLSetRenderState(12,0)\n"
            "_rwOpenGLLightsSetMaterialProperties(mat0,0x8c)\n"
            "_rwOpenGLSetRenderStateNoExtras(1,raster0)\n"
            "_rwOpenGLSetRenderState(9,48)\n"
            "DrawStored(mesh0)"},
           {"emu_EnableAlphaModulate", "emu_glColor4fv",
            "emu_DisableAlphaModulate"},
           "w100 building render opaque lighting texture",
           [&](int side) {
               setCount(side, 1);
               setMesh(side, 0, 0xFF, 0, 0, 0, 0);
               call(side, 0x8C);
           });
    script(c,
           {"emu_EnableAlphaModulate(0.501961)\n"
            "_rwOpenGLSetRenderState(12,1)\n"
            "emu_glDisable(0xb57)\n"
            "emu_glColor4fv(opaqueBlack=[0.000000,0.000000,"
            "0.000000,1.000000])\n"
            "_rwOpenGLSetRenderState(1,null)\n"
            "DrawStored(mesh0)\n"
            "emu_DisableAlphaModulate()",
            "state lighting=0 colorMat=0"},
           {"LightsSetMaterialProperties", "NoExtras"},
           "w100 building render alpha colormaterial glcolor",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.lighting = 0;
               F.colorMat = 1;
               setCount(side, 1);
               setMesh(side, 0, 128, 0, 0, 0, 0);
               call(side, 0);
           });
    script(c,
           {"emu_EnableAlphaModulate(1.000000)",
            "_rwOpenGLSetRenderState(12,1)", "DrawStored(mesh1)",
            "emu_DisableAlphaModulate()"},
           {"DrawStored(mesh0)", "emu_glColor4fv",
            "LightsSetMaterialProperties"},
           "w100 building render alpha nol skip meshflag",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.lighting = 0;
               F.colorMat = 0;
               setCount(side, 2);
               setMesh(side, 0, 0, 1, 0, 0, 0);
               setMesh(side, 1, 0xFF, 7, 0, 1, 0);
               call(side, 0x08);
           });
    script(c,
           {"emu_EnableAlphaModulate(0.250980)",
            "_rwOpenGLLightsSetMaterialProperties(mat0,0x80)",
            "emu_DisableAlphaModulate()"},
           {"DrawStored", "NoExtras", "_rwOpenGLSetRenderState(9"},
           "w100 building render raster flag skip",
           [&](int side) {
               setCount(side, 1);
               setMesh(side, 0, 64, 0, 0, 0, 1);
               call(side, 0x80);
           });
    script(c,
           {"_rwOpenGLSetRenderState(12,0)",
            "_rwOpenGLLightsSetMaterialProperties(mat0,0x4)",
            "_rwOpenGLSetRenderState(1,null)", "DrawStored(mesh0)"},
           {"NoExtras", "emu_EnableAlphaModulate"},
           "w100 building render texture null flags empat",
           [&](int side) {
               setCount(side, 1);
               setMesh(side, 0, 0xFF, 0, 0, -1, 0);
               call(side, 0x04);
           });
}

DT_TEST(wave100, w100_dn_instance,
        "_ZN25CCustomBuildingDNPipeline20CustomPipeInstanceCBEPvP24RxOpenGLMeshInstanceDataii") {
    using namespace wave100;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_instance)) return;
    using InstanceFn = int32_t (*)(void*, void*, int32_t, int32_t);
    auto call = [&](int side, int32_t reinstance) {
        Fixture& F = g_fix[side];
        int32_t r = reinterpret_cast<InstanceFn>(f.fn[7][side])(
            F.object, F.instance, 0, reinstance);
        out("result=" + num(r));
        dumpInstanceState();
    };
    auto setGeom = [&](int side, int32_t flags, int32_t numTex,
                       uint16_t field14, uint8_t field13) {
        Fixture& F = g_fix[side];
        wr<int32_t>(F.geometry, 0x10, flags);
        wr<int32_t>(F.geometry, 0x24, numTex);
        wr<uint16_t>(F.geometry, 0x14, field14);
        F.geometry[0x13] = field13;
    };
    script(c, {"result=1", "inst4=0x18"},
           {"malloc", "emu_Arrays", "VertexArray"},
           "w100 dn instance reinstance early return",
           [&](int side) {
               setGeom(side, 0x18, 2, 0, 0);
               call(side, 1);
           });
    script(c, {"result=1", "inst28=vertexBuf"},
           {"malloc", "emu_Arrays", "VertexArray"},
           "w100 dn instance vertexbuffer early return",
           [&](int side) {
               setGeom(side, 0x18, 2, 5, 1);
               call(side, 0);
           });
    script(c,
           {"malloc(320)->mallocBuf\n"
            "_rxOpenGLAllInOneAtomicInstanceVertexArray("
            "instance,object,geometry,0x18,2,0,mallocBuf,"
            "nightColours,dayColours)\n"
            "emu_ArraysReset()\n"
            "emu_ArraysIndices(indices,0x1403,42)\n"
            "emu_ArraysVertex(mallocBuf,10,320,32)\n"
            "emu_ArraysVertexAttrib(0,3,0x1406,0,0)\n"
            "emu_ArraysVertexAttrib(2,3,0x1406,0,12)\n"
            "emu_ArraysVertexAttrib(3,4,0x1401,1,24)\n"
            "emu_ArraysVertexAttrib(6,4,0x1401,1,28)\n"
            "emu_ArraysVertexAttrib(1,2,0x1403,0,32)\n"
            "emu_ArraysStore(0,1)->storeResult",
            "result=1", "inst8=32 inst10=320 inst18=storeResult"},
           {"emu_ArraysDelete"},
           "w100 dn instance fresh flags18 numtex2",
           [&](int side) {
               Fixture& F = g_fix[side];
               setGeom(side, 0x18, 2, 5, 0);
               wr<int32_t>(F.instance, 0x0C, 10);
               wr<void*>(F.instance, 0x40, F.indices);
               wr<uint32_t>(F.instance, 0x3C, 42);
               call(side, 0);
           });
    script(c,
           {"malloc(60)->mallocBuf",
            "emu_ArraysVertex(mallocBuf,3,60,20)",
            "emu_ArraysVertexAttrib(0,3,0x1406,0,0)",
            "emu_ArraysStore(0,1)->storeResult", "inst8=20"},
           {"emu_ArraysIndices", "emu_ArraysVertexAttrib(1",
            "emu_ArraysVertexAttrib(3"},
           "w100 dn instance fresh flags0 tanpa indices",
           [&](int side) {
               Fixture& F = g_fix[side];
               setGeom(side, 0, 0, 5, 0);
               wr<int32_t>(F.instance, 0x0C, 3);
               call(side, 0);
           });
    script(c,
           {"malloc(80)->mallocBuf",
            "emu_ArraysVertexAttrib(3,4,0x1401,1,12)",
            "emu_ArraysVertexAttrib(6,4,0x1401,1,16)",
            "emu_ArraysVertexAttrib(1,2,0x1406,0,20)",
            "inst8=20 inst10=80"},
           {"emu_ArraysVertexAttrib(2"},
           "w100 dn instance fresh flags8 numtex1 rwhack",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.rwHack = 1;
               setGeom(side, 0x08, 1, 5, 0);
               wr<int32_t>(F.instance, 0x0C, 4);
               call(side, 0);
           });
    script(c,
           {"emu_ArraysDelete(oldBuf)\n"
            "malloc(111)->mallocBuf",
            "_rxOpenGLAllInOneAtomicInstanceVertexArray("
            "instance,object,geometry,0x10,1,1,mallocBuf,"
            "nightColours,dayColours)",
            "emu_ArraysVertexAttrib(1,2,0x1403,0,24)",
            "emu_ArraysStore(1,1)->storeResult",
            "inst10=111 inst18=storeResult"},
           {"emu_ArraysVertexAttrib(3"},
           "w100 dn instance reinstance penuh delete lama",
           [&](int side) {
               Fixture& F = g_fix[side];
               setGeom(side, 0x10, 1, 5, 0);
               wr<int32_t>(F.instance, 0x0C, 6);
               wr<int32_t>(F.instance, 0x08, 24);
               wr<int32_t>(F.instance, 0x10, 111);
               wr<void*>(F.instance, 0x18, F.oldBuf);
               call(side, 1);
           });
    script(c,
           {"malloc(55)->mallocBuf",
            "emu_ArraysStore(1,1)->storeResult", "result=1"},
           {"emu_ArraysDelete"},
           "w100 dn instance reinstance tanpa buffer lama",
           [&](int side) {
               Fixture& F = g_fix[side];
               setGeom(side, 0, 0, 5, 0);
               wr<int32_t>(F.instance, 0x0C, 2);
               wr<int32_t>(F.instance, 0x08, 20);
               wr<int32_t>(F.instance, 0x10, 55);
               call(side, 1);
           });
}

DT_TEST(wave100, w100_dn_render,
        "_ZN25CCustomBuildingDNPipeline18CustomPipeRenderCBEP10RwResEntryPvhj") {
    using namespace wave100;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_renderDN)) return;
    using RenderFn = void (*)(void*, void*, uint8_t, uint32_t);
    auto call = [&](int side, uint32_t flags) {
        Fixture& F = g_fix[side];
        reinterpret_cast<RenderFn>(f.fn[8][side])(F.resEntry,
                                                  nullptr, 0,
                                                  flags);
        dumpRenderState();
    };
    script(c,
           {"emu_SetSecondVertexColor(1,0.750000)\n"
            "emu_SetSecondVertexColor(0,0.000000)"},
           {"DrawStored", "SetRenderState", "emu_SetEnvMap"},
           "w100 dn render count nol", [&](int side) {
               setCount(side, 0);
               call(side, 0x8C);
           });
    script(c,
           {"emu_SetSecondVertexColor(1,0.750000)",
            "_rwOpenGLSetRenderState(12,0)",
            "_rwOpenGLLightsSetMaterialProperties(mat0,0x84)",
            "emu_SetEnvMap(rasterExt,0.752941,0)\n"
            "emu_glMatrixMode(0x1702)\n"
            "emu_glPushMatrix()\n"
            "emu_glLoadIdentity()\n"
            "RwMatrixCreate()->matBuf0\n"
            "RwMatrixCreate()->matBuf1\n"
            "RwFrameGetLTM(frame)->ltm\n"
            "RwMatrixMultiply(matBuf1,matBuf0=[1.000000,"
            "1.500000,2.000000,0.000000,3.000000,3.500000,"
            "4.000000,4.500000,5.000000,5.500000,6.000000,"
            "6.500000,0.000000,0.000000,0.000000,8.500000],"
            "stack=[2.000000,0.000000,0.000000,0.000000,"
            "0.000000,-1.000000,0.000000,0.000000,0.000000,"
            "0.000000,1.000000,0.000000,2.000000,-1.000000,"
            "0.000000,0.000000])->matBuf1\n"
            "_rwOpenGLApplyRwMatrix(matBuf1)\n"
            "RwMatrixDestroy(matBuf0)\n"
            "RwMatrixDestroy(matBuf1)",
            "_rwOpenGLSetRenderStateNoExtras(1,raster0)",
            "_rwOpenGLSetRenderState(9,48)", "DrawStored(mesh0)",
            "emu_ResetEnvMap()\n"
            "emu_glPopMatrix()\n"
            "emu_glMatrixMode(0x1700)",
            "emu_SetSecondVertexColor(0,0.000000)",
            "tex3_61=0x11"},
           {"emu_EnableAlphaModulate", "emu_glColor4fv"},
           "w100 dn render envmap penuh matrix persis",
           [&](int side) {
               setCount(side, 1);
               setMesh(side, 0, 0xFF, 0, 1, 0, 0);
               call(side, 0x84);
           });
    script(c,
           {"emu_SetSecondVertexColor(1,0.750000)",
            "DrawStored(mesh1)",
            "emu_SetSecondVertexColor(0,0.000000)"},
           {"DrawStored(mesh0)", "emu_SetEnvMap",
            "emu_ResetEnvMap"},
           "w100 dn render alpha nol skip tanpa envmap",
           [&](int side) {
               setCount(side, 2);
               setMesh(side, 0, 0, 1, 1, 0, 0);
               setMesh(side, 1, 0xFF, 0, 0, 1, 0);
               call(side, 0x84);
           });
    script(c,
           {"emu_EnableAlphaModulate(0.250980)",
            "emu_SetEnvMap(rasterExt,0.752941,0)",
            "emu_DisableAlphaModulate()",
            "emu_SetSecondVertexColor(0,0.000000)"},
           {"DrawStored", "emu_ResetEnvMap", "emu_glPopMatrix",
            "NoExtras"},
           "w100 dn render raster flag skip envmap tanpa reset",
           [&](int side) {
               setCount(side, 1);
               setMesh(side, 0, 64, 0, 1, 0, 1);
               call(side, 0x80);
           });
    script(c,
           {"emu_EnableAlphaModulate(0.501961)",
            "emu_glDisable(0xb57)",
            "emu_glColor4fv(opaqueBlack=[0.000000,0.000000,"
            "0.000000,1.000000])",
            "_rwOpenGLSetRenderState(1,null)", "DrawStored(mesh0)",
            "emu_DisableAlphaModulate()",
            "state lighting=0 colorMat=0"},
           {"LightsSetMaterialProperties", "emu_SetEnvMap"},
           "w100 dn render lighting mati colormaterial",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.lighting = 0;
               F.colorMat = 1;
               setCount(side, 1);
               setMesh(side, 0, 128, 0, 0, 0, 0);
               call(side, 0);
           });
}
