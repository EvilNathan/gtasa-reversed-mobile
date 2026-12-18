// Differential A/B wave 72: upgrade parsial gelombang 42 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 1676 byte: CKeyArray::Load,
// CTrainNode::GetLightingFromCollision,
// CVisibilityPlugins::CalculateFadingAtomicAlpha, SkinOpen,
// ImageDetermineExtender,
// WaterCreatureManager_c::TryToFreeUpWaterCreatures,
// RwRGBAGetRasterPixel, HAnimOpen).
// HEAD 3e7c1be (wave71), verified 12.636/18.265.
//
// Asal parsial: proposals/gameanim/09-core-misc-cdstream.md
// memberi CKeyArray::Load parsial; pedvehicle/
// 04-water-train.md memberi GetLightingFromCollision
// parsial (cabang hit butuh CWorld sector/colmodel) dan
// 08-aircraft-boat.md TryToFreeUpWaterCreatures parsial
// (destroy = jalur global Exit); renderware/
// skin-hanim-tools.md memberi SkinOpen P (pipelines-create)
// dan HAnimOpen sekeluarga callback plugin;
// renderware/core-pipe-driver.md memberi
// RwRGBAGetRasterPixel P (lock dispatch stub).
// CalculateFadingAtomicAlpha dan ImageDetermineExtender
// tidak punya tier proposal terdeteksi: badan reversed-nya
// hanya membaca global FadeDistMult/TheCamera/CRenderer +
// object (VisibilityPlugins.cpp) resp. daftar format di
// rwImageGlobals + tabel fungsi engine (RwImage.cpp), jadi
// alasan parsialnya adalah state global/sink yang sama.
// Semua alasan itu gugur dengan perekam GOT pola wave37-71:
// 17 sink wajib diganti perekam preset/queue lewat slot
// GOT di kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; malloc/free/_Znam nama yang sama
// di kedua DSO; semua slot yang ditemukan dipatch), tabel
// fungsi RwEngineInstance fabrikasi (+0xB0 setFromRaster,
// +0x178 fexists, +0x1E0 strcpy, +0x220 strlen, +0x248
// malloc) dan 16 global data dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi (g_waterCreatureMan basis
// manager, CObject::nNoTempObjects uint16, FadeDistMult/
// ms_fFarClipPlane/ms_lowLodDistScale float, TheCamera
// basis, _rpSkinGlobals basis, tiga statik free-list skin,
// RwEngineInstance pointer, imageModule {globalsOffset,
// numInstances}, RpHAnimAtomicGlobals basis, tiga statik
// free-list hanim). Setup per case hanya mematch sink/
// global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Klaim tetap hanya simbol yang
// dipanggil literal pada cabang pembentuk badannya;
// DestroyCreature yang di-inline TryToFreeUpWaterCreatures
// di kedua sisi TIDAK diklaim terpisah, tetapi perilakunya
// (RemoveItem/AddItem global, CWorld::Remove, delete,
// nNoTempObjects--) teramati lewat badan pemanggilnya.
// Callback RpHAnimKeyFrame* di info HAnimOpen dinormalkan
// ke nama simbolnya lewat pair() kedua sisi (callback itu
// sendiri tidak diklaim di file ini). Tidak ada file/
// collision/camera/texture/creature/network hidup: semua
// yang disentuh badan adalah log perekam + storage
// fabrikasi (keyarray pBuffer+0x00/Count+0x08, entry
// pData+0x00/hash+0x08, trainnode coor+0x00..0x04/
// lighting+0x08/calc+0x09, colpoint lighting+0x25,
// modelinfo alpha+0x26/colModel+0x30/lodDistance+0x38,
// colmodel radius+0x24, entity flags+0x28 bit8/pLod+0x50,
// camera LODDistMultiplier+0xF4, skinGlobals freeList+0x28/
// module.numInstances+0x34/matrixCache aligned+0x10
// unaligned+0x18, image format lc+0x00/uc+0x14/next+0x38,
// rwImageGlobals imageFormats+0x230 di engine+0x300,
// creature prev/next/object+0x10/leader+0x28, object
// flags byte+0x2A bit1, image cpPixels+0x18, hanimGlobals
// hierarchyFreeList+0x08, info typeID+0x00/sizes+0x04,+0x08/
// callback+0x10..+0x48/customDataSize+0x50, vtable object
// deleting-dtor slot 1).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// operator new[]/malloc/engine-malloc mengembalikan buffer
// fabrikasi (engine-malloc sengaja +3 tak selaras),
// CFileMgr::Read_old menulis pola byte preset,
// ProcessVerticalLine menulis lighting preset + entity
// fabrikasi (juga pada jalur gagal, untuk membuktikan
// entity diabaikan), List_c RemoveItem/AddItem menjalankan
// semantik list reversed-nya, strcpy/strlen menjalankan
// semantik libc-nya, ImageSetFromRaster menulis 4 byte
// preset ke cpPixels; perekam lain hanya mencatat /
// mengembalikan queue preset. Perilaku di seberang sink
// (isi file/collision/pipeline/texture sungguhan) bukan
// badan fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-71 tetap
// (CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, Emu/Impl/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl,
// RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal, CustomBuilding, RwRenderState, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx, TextureDatabase,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope, CCollision, CAEPedSpeech, Interior, CPlayerInfo,
// Fire/Projectile/Coronas, Events/Main/Entity/Renderer/
// World, HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/ModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/CPhysical
// mahal, CopyObjectsCB, gate/skeleton kecil yang sudah
// ditolak wave61-71 di header file-file itu).
// Pembanding termurah dinilai ulang dari ledger: sesudah
// wave71 tidak ada class >=8 sisa di luar daftar hindari,
// jadi cluster lintas slice 8 simbol terkecil yang jujur
// adalah cluster ini 8/1676
// (196+200+200+208+216+216+220+220). Yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CustomBuilding/Events/DestroyVehicle(Vehicle)/
// StartThread(OpenAL) 196, CAEAudioHardware/AEStream/
// CEntity/CGlass/CRopes/CStreaming/CWorld/CdStream/
// MOB(OpenAL)/RQ 200, CCollision/SpecialFX/CWorld/
// GetNearestDistance/Im2D/RenderQueue/im3dpipe/baintogl
// 204, Plant/Projectile/CStreaming/CWeaponEffects Init/
// OAL/ProcObjects/CarPlate 208, C3dMarker/Events/
// CFileLoader/Projectile/VehicleModelInfo CB/Rs/destroy
// (deflate)/openglUVAnim CB/png_image 212, C3dMarkers/
// CCheat/SetupLighting/VehicleModelInfo 216, MP3Bank/
// CCheat/CObject ctor duplikat/Plant/HeapFreeBlocksNewEntry
// (p2heap)/RQ/SetupScreenSpaceProjection(Im2D)/
// WorldSectorDeinstanceAll traversal 220, MP3Bank/CCheat/
// CFileLoader/CRopes/CStreaming/OAL 224, CarPlate/CGlass/
// CRenderer/CdStream/SetNormalMatrix(CustomBuilding)/
// alc(OpenAL) 228, CRenderer/WaterLevel/ES2Resource 232,
// RealTimeShadow/InteriorShop/Im2D/RQ/Main/Rs 236,
// CShadows/VehicleModelInfo/WaterLevel/DoGameRestart
// (MobileMenu+CCheat)/RxRenderState/CarPlate/
// TextureDatabase/pqdownheap(deflate) 240, CAEPedSpeech/
// AEStream/CFileLoader CB/CHud Init_overlay/specialfx/
// CRope/VehicleModelInfo/InteriorGroup/TextureDatabase
// 244, Main/clouds/fluff/CreateCarColourTexture(loader
// overlay)/RxRenderState/barstate/openglpipe/png_image
// 248. Berikutnya sesudah cluster ini:
// CVehicleRecording::Load 252, RwRasterRead 256,
// CVehicleAnimGroup::ComputeAnimDoorOffsets 260.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.673 baris / 1.649 nama unik,
// klaim qualified hanya menutup baris alamatnya; sesudah
// file ini 1.665 baris / 1.641 nama), dipanggil literal
// di body case-nya pada cabang pembentuk badannya:
//   w72_key_load    CKeyArray::Load 0x66CFAC
//   w72_train_light CTrainNode::GetLightingFromCollision
//                   0x69FD30
//   w72_fade_alpha  CVisibilityPlugins::
//                   CalculateFadingAtomicAlpha 0x6F9FBC
//   w72_skin_open   SkinOpen 0x25D4F0
//   w72_image_ext   ImageDetermineExtender 0x271A70
//   w72_water_free  WaterCreatureManager_c::
//                   TryToFreeUpWaterCreatures 0x6B85B0
//   w72_raster_pix  RwRGBAGetRasterPixel 0x272680
//   w72_hanim_open  HAnimOpen 0x254BCC
//
// Cakupan cabang:
// - Load: Count=size>>3 disimpan sebelum alloc, new[]
//   Count*16, malloc(size), Read_old(file,tmp,size) hasil
//   diabaikan, entry pData=zero-extend word genap/hash=
//   word ganjil, sisa size%8 dibaca tapi bukan entri,
//   *offset+=size penuh, free(tmp), return 1, flag
//   diabaikan; size<8 Count 0 tetap alloc+read.
// - GetLightingFromCollision: calc=1 return lighting
//   tanpa sink; miss pos=(x*0.125,y*0.125,z*0.125+1),
//   ProcessVerticalLine(pos,-1000,col,entity,1,0,0,0,0,0,
//   null) hit -> lighting=col+0x25, calc=1; gagal ->
//   return 0x48 tanpa cache, entity hasil sink diabaikan.
// - CalculateFadingAtomicAlpha: fadeDist=FadeDistMult*22,
//   lodDist=min(lodDistance*LODDistMultiplier,
//   farClip+radius), pLod non-null denom=fadeDist;
//   pLod null t=min(lodDistance,lodDist)>150 ->
//   denom=t/15+10, bIsBIGBuilding lodDist*=lowLodScale;
//   scale=(lodDist+fadeDist-dist)/denom*0.8 clamp atas 1
//   saja (negatif lolos), return trunc(scale*alpha),
//   dist NaN -> 0.
// - SkinOpen: numInstances>0 hanya ++ dan return instance
//   tanpa sink; =0 flags plugin 0x120/0x12E (3/1, +4),
//   PipelinesCreate(flags), FreeListCreate(0x68,blockSize,
//   4,prealloc,&statik), engine malloc 0x400F di-memset 0,
//   aligned=align16(unaligned), ++, return instance juga
//   bila freeList null; offset/size argumen diabaikan.
// - ImageDetermineExtender: end=name+strlen, per format
//   strcpy(end,lc)+fexists lalu strcpy(end,uc)+fexists,
//   hit -> *data=pointer ekstensi di format, return null;
//   habis -> return name, *data utuh, name berakhir
//   ekstensi uc terakhir; daftar kosong hanya strlen.
// - TryToFreeUpWaterCreatures: jalan list `this`, hanya
//   bOffscreen && m_pLeader yang di-destroy (global
//   RemoveItem/AddItem, CWorld::Remove, delete,
//   m_pObject=null, nNoTempObjects--), berhenti sesudah
//   freed>=num termasuk num<=0 tetap membebaskan match
//   pertama; return freed.
// - RwRGBAGetRasterPixel: RasterCreate(0,0,0,0) null ->
//   null; SubRaster(sub,raster,{x,y,1,1}) gagal /
//   ImageCreate(1,1,32) null -> RasterDestroy(sub), null;
//   sukses cpPixels=rgba, engine setFromRaster(image,sub,
//   0), ImageDestroy, RasterDestroy, return rgba.
// - HAnimOpen: FreeListCreate(0x40,blockSize,4,prealloc,
//   &statik) disimpan ke globals.hierarchyFreeList, info
//   {1,0x30,0x30,8 callback keyframe,custom 0} ke
//   RtAnimRegisterInterpolationScheme, return instance
//   bila freeList non-null else null (scheme tetap
//   terdaftar); offset/size diabaikan.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-17 sink wajib + 16 global di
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

namespace wave72 {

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
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}

enum {
    kManagerPool = 0x2400,
    kManagerList = 0x2418,
    kCreaturePrev = 0x00,
    kCreatureNext = 0x08,
    kCreatureObject = 0x10,
    kCreatureLeader = 0x28,
    kListHead = 0x00,
    kListTail = 0x08,
    kListCount = 0x10,
    kObjectFlagsByte = 0x2A,
    kKeyBuffer = 0x00,
    kKeyCount = 0x08,
    kTrainLighting = 0x08,
    kTrainCalc = 0x09,
    kColLighting = 0x25,
    kModelAlpha = 0x26,
    kModelColModel = 0x30,
    kModelLodDist = 0x38,
    kColRadius = 0x24,
    kEntityFlags = 0x28,
    kEntityLod = 0x50,
    kCameraLodMult = 0xF4,
    kSkinCacheAligned = 0x10,
    kSkinCacheUnaligned = 0x18,
    kSkinFreeList = 0x28,
    kSkinNumInstances = 0x34,
    kFormatUc = 0x14,
    kFormatNext = 0x38,
    kImageGlobalsOff = 0x300,
    kImageFormats = 0x230,
    kImagePixels = 0x18,
    kHanimFreeList = 0x08,
};

struct Fixture {
    alignas(16) unsigned char manager[0x2438];
    alignas(16) unsigned char gmanager[0x2438];
    alignas(16) unsigned char creatures[4][0x48];
    alignas(16) unsigned char objects[4][0x40];
    void* vtable[8];
    uint16_t nTemp = 0;
    alignas(16) unsigned char keyArray[0x10];
    alignas(16) unsigned char keyEntries[8 * 0x10];
    alignas(16) unsigned char tmpBuf[256];
    uint32_t offsetVar = 0;
    alignas(16) unsigned char trainNode[0x10];
    alignas(16) unsigned char modelInfo[0x40];
    alignas(16) unsigned char colModel[0x30];
    alignas(16) unsigned char entity[0x60];
    float fadeMult = 0.0f;
    alignas(16) unsigned char camera[0x100];
    float farClip = 0.0f;
    float lowScale = 0.0f;
    alignas(16) unsigned char skinGlobals[0x70];
    alignas(16) unsigned char skinFreeList[0x38];
    int32_t skinBlockSize = 0;
    int32_t skinPrealloc = 0;
    alignas(16) unsigned char cacheBuf[0x4020];
    alignas(16) unsigned char engine[0x600];
    void* enginePtr = nullptr;
    int32_t imageModule[2];
    alignas(16) unsigned char formats[2][0x40];
    char nameBuf[64];
    const char* extOut = nullptr;
    alignas(16) unsigned char raster[0x40];
    alignas(16) unsigned char other[0x40];
    alignas(16) unsigned char image[0x28];
    uint8_t rgba[4];
    alignas(16) unsigned char hanimGlobals[0x10];
    alignas(16) unsigned char hanimFreeList[0x38];
    int32_t hanimBlockSize = 0;
    int32_t hanimPrealloc = 0;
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
        {F.keyArray, sizeof F.keyArray, "KEYARRAY"},
        {F.keyEntries, sizeof F.keyEntries, "KEYENTRIES"},
        {F.tmpBuf, sizeof F.tmpBuf, "TMPBUF"},
        {F.trainNode, sizeof F.trainNode, "TRAINNODE"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.colModel, sizeof F.colModel, "COLMODEL"},
        {F.entity, sizeof F.entity, "ENTITY"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.skinGlobals, sizeof F.skinGlobals, "SKINGLOBALS"},
        {F.skinFreeList, sizeof F.skinFreeList, "SKINFREELIST"},
        {F.cacheBuf, sizeof F.cacheBuf, "CACHEBUF"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {F.formats[0], sizeof F.formats, "FORMATS"},
        {reinterpret_cast<const unsigned char*>(F.nameBuf),
         sizeof F.nameBuf, "NAMEBUF"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.other, sizeof F.other, "OTHER"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.rgba, sizeof F.rgba, "RGBA"},
        {F.hanimGlobals, sizeof F.hanimGlobals, "HANIMGLOBALS"},
        {F.hanimFreeList, sizeof F.hanimFreeList, "HANIMFREELIST"},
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
    Queue readRet;
    Queue vertResult;   // 0/1
    Queue vertLighting; // byte
    Queue pluginOffset;
    Queue freeListPick; // 0=null, 1=storage arg
    Queue fexists;
    Queue rasterPick;   // 0=null, 1=RASTER
    Queue subPick;
    Queue imagePick;    // 0=null, 1=IMAGE
};
Preset g_pre;
std::vector<std::pair<void*, std::string>> g_cbTags;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}
std::string cbTag(void* p) {
    for (const auto& kv : g_cbTags)
        if (kv.first == p) return kv.second;
    return "BADCB";
}

// ---------------------------------------------------------- perekam
void* rec_NewArray(unsigned long long size) {
    void* ret = g_fix[g_side].keyEntries;
    out("operator new[](" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void* rec_Malloc(unsigned long long size) {
    void* ret = g_fix[g_side].tmpBuf;
    out("malloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_Free(void* p) { out("free(" + tagPtr(p) + ")"); }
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
int32_t rec_VerticalLine(const float* pos, float distZ, void* col,
                         void** entity, int32_t b0, int32_t b1,
                         int32_t b2, int32_t b3, int32_t b4,
                         int32_t b5, void* stored) {
    std::string mark, mark2;
    long long result = qnext(g_pre.vertResult, 0, mark);
    long long lighting = qnext(g_pre.vertLighting, 0, mark2);
    Fixture& F = g_fix[g_side];
    if (col) wr<uint8_t>(col, kColLighting, (uint8_t)lighting);
    if (entity) *entity = F.objects[result ? 0 : 1];
    out("CWorld::ProcessVerticalLine(pos=" + fnum(pos[0]) + "," +
        fnum(pos[1]) + "," + fnum(pos[2]) + ",dist=" +
        fnum(distZ) + ",flags=" + num(b0 & 1) + num(b1 & 1) +
        num(b2 & 1) + num(b3 & 1) + num(b4 & 1) + num(b5 & 1) +
        ",stored=" + tagPtr(stored) + ")->" + num(result) +
        " light=" + num(lighting) + mark + mark2);
    return (int32_t)result;
}
int32_t rec_PluginOffset(uint32_t id) {
    std::string mark;
    long long ret = qnext(g_pre.pluginOffset, -1, mark);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", id);
    out(std::string("RwEngineGetPluginOffset(") + buf + ")->" +
        num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_PipelinesCreate(uint32_t flags) {
    out("_rpSkinPipelinesCreate(" + num(flags) + ")->1");
    return 1;
}
void* rec_FreeListCreate(int32_t entrySize, int32_t perBlock,
                         int32_t align, int32_t prealloc,
                         void* storage) {
    std::string mark;
    long long pick = qnext(g_pre.freeListPick, 1, mark);
    void* ret = pick == 1 ? storage : nullptr;
    out("RwFreeListCreateAndPreallocateSpace(" + num(entrySize) +
        "," + num(perBlock) + "," + num(align) + "," +
        num(prealloc) + "," + tagPtr(storage) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void* rec_EngineMalloc(unsigned long long size) {
    void* ret = g_fix[g_side].cacheBuf + 3;
    out("engineMalloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
int32_t rec_Fexists(const char* name) {
    std::string mark;
    long long ret = qnext(g_pre.fexists, 0, mark);
    out(std::string("fexists(") + (name ? name : "null") + ")->" +
        num(ret) + mark);
    return (int32_t)ret;
}
char* rec_Strcpy(char* dst, const char* src) {
    std::string s = src ? src : "null";
    if (dst && src) std::strcpy(dst, src);
    out("strcpy(" + tagPtr(dst) + "," + s + ")");
    return dst;
}
unsigned long long rec_Strlen(const char* s) {
    unsigned long long n = s ? std::strlen(s) : 0;
    out(std::string("strlen(") + (s ? s : "null") + ")->" +
        unum(n));
    return n;
}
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
void rec_WorldRemove(void* entity) {
    out("CWorld::Remove(" + tagPtr(entity) + ")");
}
void rec_DeleteObject(void* obj) {
    out("deleteObject(" + tagPtr(obj) + ")");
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
void* rec_SubRaster(void* sub, void* parent, const int32_t* rect) {
    std::string mark;
    long long pick = qnext(g_pre.subPick, 1, mark);
    void* ret = pick == 1 ? sub : nullptr;
    out("RwRasterSubRaster(" + tagPtr(sub) + "," + tagPtr(parent) +
        ",rect=" + num(rect[0]) + "," + num(rect[1]) + "," +
        num(rect[2]) + "," + num(rect[3]) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_ImageCreate(int32_t w, int32_t h, int32_t depth) {
    std::string mark;
    long long pick = qnext(g_pre.imagePick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].image : nullptr;
    out("RwImageCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_ImageSetFromRaster(void* image, void* sub,
                               int32_t arg) {
    void* pixels = rd<void*>(image, kImagePixels);
    if (pixels) {
        unsigned char* dst = static_cast<unsigned char*>(pixels);
        dst[0] = 11; dst[1] = 22; dst[2] = 33; dst[3] = 44;
    }
    out("engineSetFromRaster(" + tagPtr(image) + "," +
        tagPtr(sub) + "," + num(arg) + ",cpPixels=" +
        tagPtr(pixels) + ")->1");
    return 1;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")->1");
    return 1;
}
int32_t rec_RasterDestroy(void* raster) {
    out("RwRasterDestroy(" + tagPtr(raster) + ")->1");
    return 1;
}
int32_t rec_RegisterScheme(void* info) {
    std::string s = "RtAnimRegisterInterpolationScheme(type=" +
        num(rd<int32_t>(info, 0x00)) + ",interp=" +
        num(rd<int32_t>(info, 0x04)) + ",anim=" +
        num(rd<int32_t>(info, 0x08)) + ",cb=";
    for (int i = 0; i < 8; ++i) {
        if (i) s += ",";
        s += cbTag(rd<void*>(info, 0x10 + i * 8));
    }
    s += ",custom=" + num(rd<int32_t>(info, 0x50)) + ")->1";
    out(s);
    return 1;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (int i = 0; i < 8; ++i) F.vtable[i] = nullptr;
    F.vtable[1] = reinterpret_cast<void*>(&rec_DeleteObject);
    F.nTemp = 10;
    for (int i = 0; i < 4; ++i) {
        wr<void*>(F.creatures[i], kCreatureObject, nullptr);
        wr<void*>(F.creatures[i], kCreatureLeader, nullptr);
    }
    F.offsetVar = 100;
    wr<void*>(F.keyArray, kKeyBuffer, F.other);
    wr<uint32_t>(F.keyArray, kKeyCount, 999);
    F.enginePtr = F.engine;
    wr<void*>(F.engine, 0xB0,
             reinterpret_cast<void*>(&rec_ImageSetFromRaster));
    wr<void*>(F.engine, 0x178,
             reinterpret_cast<void*>(&rec_Fexists));
    wr<void*>(F.engine, 0x1E0,
             reinterpret_cast<void*>(&rec_Strcpy));
    wr<void*>(F.engine, 0x220,
             reinterpret_cast<void*>(&rec_Strlen));
    wr<void*>(F.engine, 0x248,
             reinterpret_cast<void*>(&rec_EngineMalloc));
    F.imageModule[0] = kImageGlobalsOff;
    F.imageModule[1] = 7;
    wr<void*>(F.engine + kImageGlobalsOff, kImageFormats, nullptr);
    F.extOut = reinterpret_cast<const char*>(F.other);
    F.skinBlockSize = 33;
    F.skinPrealloc = 7;
    F.hanimBlockSize = 99;
    F.hanimPrealloc = 3;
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
std::string keyState(int side, int entries) {
    Fixture& F = g_fix[side];
    std::string s = "key(buf=" +
        tagPtr(rd<void*>(F.keyArray, kKeyBuffer)) + ",count=" +
        num(rd<uint32_t>(F.keyArray, kKeyCount)) + ",offset=" +
        num(F.offsetVar) + ",entries=[";
    for (int i = 0; i < entries; ++i) {
        if (i) s += ";";
        unsigned char* e = F.keyEntries + i * 0x10;
        s += hex32((uint32_t)(uintptr_t)rd<void*>(e, 0)) + "/" +
             hex32(rd<uint32_t>(e, 8));
    }
    return s + "])";
}
std::string trainState(int side) {
    Fixture& F = g_fix[side];
    return "train(light=" + num(F.trainNode[kTrainLighting]) +
           ",calc=" + num(F.trainNode[kTrainCalc]) + ")";
}
std::string skinState(int side) {
    Fixture& F = g_fix[side];
    long long sum = 0;
    for (int i = 3; i < 3 + 0x400F; ++i) sum += F.cacheBuf[i];
    return "skin(num=" +
           num(rd<int32_t>(F.skinGlobals, kSkinNumInstances)) +
           ",freeList=" +
           tagPtr(rd<void*>(F.skinGlobals, kSkinFreeList)) +
           ",unaligned=" +
           tagPtr(rd<void*>(F.skinGlobals, kSkinCacheUnaligned)) +
           ",aligned=" +
           tagPtr(rd<void*>(F.skinGlobals, kSkinCacheAligned)) +
           ",cacheSum=" + num(sum) +
           ",before=" + num(F.cacheBuf[2]) +
           ",after=" + num(F.cacheBuf[3 + 0x400F]) + ")";
}
std::string waterState(int side) {
    Fixture& F = g_fix[side];
    return "water(gList" + listState(F.gmanager, kManagerList) +
           ",gPool" + listState(F.gmanager, kManagerPool) +
           ",nTemp=" + num(F.nTemp) + ")";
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

constexpr uint32_t kM_key = 1u << 0;
constexpr uint32_t kM_train = 1u << 1;
constexpr uint32_t kM_fade = 1u << 2;
constexpr uint32_t kM_skin = 1u << 3;
constexpr uint32_t kM_image = 1u << 4;
constexpr uint32_t kM_water = 1u << 5;
constexpr uint32_t kM_raster = 1u << 6;
constexpr uint32_t kM_hanim = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Znam", reinterpret_cast<void*>(&rec_NewArray), kM_key},
    {"malloc", reinterpret_cast<void*>(&rec_Malloc), kM_key},
    {"free", reinterpret_cast<void*>(&rec_Free), kM_key},
    {"_ZN8CFileMgr8Read_oldEyPci",
     reinterpret_cast<void*>(&rec_ReadOld), kM_key},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
     "RP7CEntitybbbbbbP15CStoredCollPoly",
     reinterpret_cast<void*>(&rec_VerticalLine), kM_train},
    {"_Z23RwEngineGetPluginOffsetj",
     reinterpret_cast<void*>(&rec_PluginOffset), kM_skin},
    {"_Z22_rpSkinPipelinesCreatej",
     reinterpret_cast<void*>(&rec_PipelinesCreate), kM_skin},
    {"_Z35RwFreeListCreateAndPreallocateSpaceiiiiP10RwFreeList",
     reinterpret_cast<void*>(&rec_FreeListCreate),
     kM_skin | kM_hanim},
    {"_ZN6List_c10RemoveItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_ListRemoveItem), kM_water},
    {"_ZN6List_c7AddItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_ListAddItem), kM_water},
    {"_ZN6CWorld6RemoveEP7CEntity",
     reinterpret_cast<void*>(&rec_WorldRemove), kM_water},
    {"_Z14RwRasterCreateiiii",
     reinterpret_cast<void*>(&rec_RasterCreate), kM_raster},
    {"_Z17RwRasterSubRasterP8RwRasterS0_P6RwRect",
     reinterpret_cast<void*>(&rec_SubRaster), kM_raster},
    {"_Z13RwImageCreateiii",
     reinterpret_cast<void*>(&rec_ImageCreate), kM_raster},
    {"_Z14RwImageDestroyP7RwImage",
     reinterpret_cast<void*>(&rec_ImageDestroy), kM_raster},
    {"_Z15RwRasterDestroyP8RwRaster",
     reinterpret_cast<void*>(&rec_RasterDestroy), kM_raster},
    {"_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo",
     reinterpret_cast<void*>(&rec_RegisterScheme), kM_hanim},
};

using KeyFn = uint8_t (*)(void*, uint32_t, unsigned long long,
                          uint32_t*, uint8_t);
using TrainFn = uint8_t (*)(void*);
using FadeFn = int32_t (*)(void*, void*, float);
using OpenFn = void* (*)(void*, int32_t, int32_t);
using ImageExtFn = char* (*)(char*, void*);
using WaterFn = int32_t (*)(void*, int32_t);
using RasterPixFn = void* (*)(void*, void*, int32_t, int32_t);
struct Fns {
    KeyFn key[2];
    TrainFn train[2];
    FadeFn fade[2];
    OpenFn skin[2];
    ImageExtFn imageExt[2];
    WaterFn water[2];
    RasterPixFn rasterPix[2];
    OpenFn hanim[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN9CKeyArray4LoadEjyPjh", f.key[0], f.key[1]) ||
        !c.pair("_ZN10CTrainNode24GetLightingFromCollisionEv",
                f.train[0], f.train[1]) ||
        !c.pair("_ZN18CVisibilityPlugins26CalculateFadingAtomic"
                "AlphaEP14CBaseModelInfoP7CEntityf",
                f.fade[0], f.fade[1]) ||
        !c.pair("_ZL8SkinOpenPvii", f.skin[0], f.skin[1]) ||
        !c.pair("_ZL22ImageDetermineExtenderPcPv", f.imageExt[0],
                f.imageExt[1]) ||
        !c.pair("_ZN22WaterCreatureManager_c25TryToFreeUpWater"
                "CreaturesEi", f.water[0], f.water[1]) ||
        !c.pair("_Z20RwRGBAGetRasterPixelP6RwRGBAP8RwRasterii",
                f.rasterPix[0], f.rasterPix[1]) ||
        !c.pair("_ZL9HAnimOpenPvii", f.hanim[0], f.hanim[1]))
        return false;
    if (want & kM_hanim) {
        // Normalisasi alamat callback info ke nama simbol;
        // callback sendiri tidak diklaim file ini.
        g_cbTags.clear();
        const struct {
            const char* mangled;
            const char* tag;
        } cbs[] = {
            {"_Z20RpHAnimKeyFrameApplyPvS_", "Apply"},
            {"_Z20RpHAnimKeyFrameBlendPvS_S_f", "Blend"},
            {"_Z26RpHAnimKeyFrameInterpolatePvS_S_fS_",
             "Interpolate"},
            {"_Z18RpHAnimKeyFrameAddPvS_S_", "Add"},
            {"_Z23RpHAnimKeyFrameMulRecipPvS_", "MulRecip"},
            {"_Z25RpHAnimKeyFrameStreamReadP8RwStream"
             "P15RtAnimAnimation", "StreamRead"},
            {"_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimation"
             "P8RwStream", "StreamWrite"},
            {"_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation",
             "StreamGetSize"},
        };
        for (const auto& cb : cbs) {
            void* o = nullptr;
            void* r = nullptr;
            if (!c.pair(cb.mangled, o, r)) return false;
            g_cbTags.push_back({o, cb.tag});
            g_cbTags.push_back({r, cb.tag});
        }
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.key[side]);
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
                    (std::string("w72 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            const char* alt;
            void* value;
            uint32_t mask;
        };
        const Global globals[] = {
            {"FadeDistMult", nullptr,
             (void*)&g_fix[side].fadeMult, kM_fade},
            {"TheCamera", nullptr, (void*)g_fix[side].camera,
             kM_fade},
            {"_ZN9CRenderer16ms_fFarClipPlaneE", nullptr,
             (void*)&g_fix[side].farClip, kM_fade},
            {"_ZN9CRenderer18ms_lowLodDistScaleE", nullptr,
             (void*)&g_fix[side].lowScale, kM_fade},
            {"_rpSkinGlobals", nullptr,
             (void*)g_fix[side].skinGlobals, kM_skin},
            {"_ZL24_rpSkinFreeListBlockSize", nullptr,
             (void*)&g_fix[side].skinBlockSize, kM_skin},
            {"_ZL29_rpSkinFreeListPreallocBlocks", nullptr,
             (void*)&g_fix[side].skinPrealloc, kM_skin},
            {"_ZL15_rpSkinFreeList", nullptr,
             (void*)g_fix[side].skinFreeList, kM_skin},
            {"RwEngineInstance", nullptr,
             (void*)&g_fix[side].enginePtr,
             kM_skin | kM_image | kM_raster},
            {"_ZL11imageModule", "_ZL11imageModule.0",
             (void*)g_fix[side].imageModule, kM_image},
            {"_Z18g_waterCreatureMan", nullptr,
             (void*)g_fix[side].gmanager, kM_water},
            {"_ZN7CObject14nNoTempObjectsE", nullptr,
             (void*)&g_fix[side].nTemp, kM_water},
            {"RpHAnimAtomicGlobals", nullptr,
             (void*)g_fix[side].hanimGlobals, kM_hanim},
            {"_ZL25_rpHAnimHierarchyFreeList", nullptr,
             (void*)g_fix[side].hanimFreeList, kM_hanim},
            {"_ZL34_rpHAnimHierarchyFreeListBlockSize", nullptr,
             (void*)&g_fix[side].hanimBlockSize, kM_hanim},
            {"_ZL39_rpHAnimHierarchyFreeListPreallocBlocks",
             nullptr, (void*)&g_fix[side].hanimPrealloc, kM_hanim},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
                if (g.alt)
                    patchSlots(side, std::string("rev_") + g.alt,
                               g.value, found);
            }
            patchSlots(side, g.name, g.value, found);
            if (g.alt) patchSlots(side, g.alt, g.value, found);
            c.check(found,
                    (std::string("w72 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w72 GOT patch sink+global sisa-kecil");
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

} // namespace wave72

// ------------------------------------------------------------- cases
DT_TEST(wave72, w72_key_load, "_ZN9CKeyArray4LoadEjyPjh") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_key)) return;
    script(c,
           {"operator new[](48)->KEYENTRIES", "malloc(25)->TMPBUF",
            "CFileMgr::Read_old(424242,TMPBUF,25)->-77",
            "free(TMPBUF)", "ret=1",
            "key(buf=KEYENTRIES,count=3,offset=125,entries=["
            "160f0801/322b241d;4e473f38/6a635c55;"
            "867f7871/a29b948d])"},
           {"BADPTR"},
           "w72 keyload tiga entri sisa satu offset penuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readRet.set({-77});
               out("ret=" + num(f.key[side](F.keyArray, 25, 424242,
                                            &F.offsetVar, 1)));
               out(keyState(side, 3));
           });
    script(c,
           {"operator new[](0)->KEYENTRIES", "malloc(7)->TMPBUF",
            "CFileMgr::Read_old(0,TMPBUF,7)->0", "ret=1",
            "key(buf=KEYENTRIES,count=0,offset=107,entries=[])"},
           {"BADPTR"},
           "w72 keyload size di bawah entri count nol flag beda",
           [&](int side) {
               Fixture& F = g_fix[side];
               out("ret=" + num(f.key[side](F.keyArray, 7, 0,
                                            &F.offsetVar, 0)));
               out(keyState(side, 0));
           });
}

DT_TEST(wave72, w72_train_light,
        "_ZN10CTrainNode24GetLightingFromCollisionEv") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_train)) return;
    auto seedNode = [](int side, int16_t x, int16_t y, int16_t z,
                       uint8_t light, uint8_t calc) {
        Fixture& F = g_fix[side];
        wr<int16_t>(F.trainNode, 0, x);
        wr<int16_t>(F.trainNode, 2, y);
        wr<int16_t>(F.trainNode, 4, z);
        F.trainNode[kTrainLighting] = light;
        F.trainNode[kTrainCalc] = calc;
    };
    script(c, {"ret=119", "train(light=119,calc=1)"},
           {"ProcessVerticalLine", "BADPTR"},
           "w72 trainlight cache hit tanpa sink",
           [&](int side) {
               seedNode(side, 800, -400, 160, 119, 1);
               out("ret=" + num(f.train[side](g_fix[side].trainNode)));
               out(trainState(side));
           });
    script(c,
           {"CWorld::ProcessVerticalLine(pos=100.0,-50.0,21.0,"
            "dist=-1000.0,flags=100000,stored=null)->1 light=171",
            "ret=171", "train(light=171,calc=1)", "ret2=171"},
           {"BADPTR", ":EMPTY"},
           "w72 trainlight miss hit cache lalu hit lagi",
           [&](int side) {
               seedNode(side, 800, -400, 160, 17, 0);
               g_pre.vertResult.set({1});
               g_pre.vertLighting.set({171});
               out("ret=" + num(f.train[side](g_fix[side].trainNode)));
               out(trainState(side));
               out("ret2=" +
                   num(f.train[side](g_fix[side].trainNode)));
           });
    script(c,
           {"flags=100000,stored=null)->0 light=34", "ret=72",
            "train(light=17,calc=0)", "ret2=34",
            "train(light=34,calc=1)"},
           {"BADPTR", ":EMPTY"},
           "w72 trainlight gagal 0x48 tanpa cache coba lagi",
           [&](int side) {
               seedNode(side, -16, 24, -8, 17, 0);
               g_pre.vertResult.set({0, 1});
               g_pre.vertLighting.set({34, 34});
               out("ret=" + num(f.train[side](g_fix[side].trainNode)));
               out(trainState(side));
               out("ret2=" +
                   num(f.train[side](g_fix[side].trainNode)));
               out(trainState(side));
           });
}

DT_TEST(wave72, w72_fade_alpha,
        "_ZN18CVisibilityPlugins26CalculateFadingAtomicAlphaEP14CBaseModelInfoP7CEntityf") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_fade)) return;
    auto seedFade = [](int side, float fadeMult, float lod,
                       uint8_t alpha, float radius, float camMult,
                       float farClip, bool hasLod, bool big,
                       float lowScale) {
        Fixture& F = g_fix[side];
        F.fadeMult = fadeMult;
        wr<float>(F.modelInfo, kModelLodDist, lod);
        F.modelInfo[kModelAlpha] = alpha;
        wr<void*>(F.modelInfo, kModelColModel, F.colModel);
        wr<float>(F.colModel, kColRadius, radius);
        wr<float>(F.camera, kCameraLodMult, camMult);
        F.farClip = farClip;
        F.lowScale = lowScale;
        wr<void*>(F.entity, kEntityLod,
                  hasLod ? (void*)F.other : nullptr);
        wr<uint32_t>(F.entity, kEntityFlags, big ? (1u << 8) : 0u);
    };
    script(c, {"alpha=160", "alpha=0", "alpha=-567"},
           {"BADPTR"},
           "w72 fadealpha plod denom fade negatif tanpa clamp",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFade(side, 1.0f, 100.0f, 200, 10.0f, 1.0f,
                        1000.0f, true, false, 1.0f);
               out("alpha=" +
                   num(f.fade[side](F.modelInfo, F.entity, 100.0f)));
               out("alpha=" +
                   num(f.fade[side](F.modelInfo, F.entity, 122.0f)));
               out("alpha=" +
                   num(f.fade[side](F.modelInfo, F.entity, 200.0f)));
           });
    script(c, {"alpha=128", "alpha=75"},
           {"BADPTR"},
           "w72 fadealpha farclip denom t bigbuilding scale",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFade(side, 1.0f, 300.0f, 200, 10.0f, 1.0f,
                        250.0f, false, true, 0.5f);
               out("alpha=" +
                   num(f.fade[side](F.modelInfo, F.entity, 130.0f)));
               seedFade(side, 1.0f, 200.0f, 100, 0.0f, 1.0f,
                        1000.0f, false, false, 1.0f);
               out("alpha=" +
                   num(f.fade[side](F.modelInfo, F.entity, 200.0f)));
           });
    script(c, {"alpha=255", "alpha=0"},
           {"BADPTR"},
           "w72 fadealpha clamp atas satu nan nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFade(side, 0.5f, 100.0f, 255, 10.0f, 2.0f,
                        1000.0f, false, false, 1.0f);
               out("alpha=" +
                   num(f.fade[side](F.modelInfo, F.entity, 0.0f)));
               out("alpha=" + num(f.fade[side](F.modelInfo, F.entity,
                                               std::nanf(""))));
           });
}

DT_TEST(wave72, w72_skin_open, "_ZL8SkinOpenPvii") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_skin)) return;
    script(c, {"ret=OTHER", "skin(num=3"},
           {"RwEngineGetPluginOffset", "_rpSkinPipelinesCreate",
            "engineMalloc", "BADPTR"},
           "w72 skinopen instance kedua hanya increment",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.skinGlobals, kSkinNumInstances, 2);
               out("ret=" +
                   tagPtr(f.skin[side](F.other, 123, 456)));
               out(skinState(side));
           });
    script(c,
           {"RwEngineGetPluginOffset(0x120)->5",
            "RwEngineGetPluginOffset(0x12e)->-1",
            "_rpSkinPipelinesCreate(3)->1",
            "RwFreeListCreateAndPreallocateSpace(104,33,4,7,"
            "SKINFREELIST)->SKINFREELIST",
            "engineMalloc(16399)->CACHEBUF+0x3", "ret=OTHER",
            "skin(num=1,freeList=SKINFREELIST,"
            "unaligned=CACHEBUF+0x3,aligned=CACHEBUF+0x10,"
            "cacheSum=0,before=90,after=90)"},
           {"BADPTR", ":EMPTY"},
           "w72 skinopen pertama flags3 cache align memset",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.skinGlobals, kSkinNumInstances, 0);
               g_pre.pluginOffset.set({5, -1});
               g_pre.freeListPick.set({1});
               out("ret=" + tagPtr(f.skin[side](F.other, 0, 0)));
               out(skinState(side));
           });
    script(c,
           {"_rpSkinPipelinesCreate(5)->1",
            "RwFreeListCreateAndPreallocateSpace(104,33,4,7,"
            "SKINFREELIST)->null",
            "ret=OTHER", "skin(num=1,freeList=null"},
           {"BADPTR", ":EMPTY"},
           "w72 skinopen flags5 freelist null tetap instance",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.skinGlobals, kSkinNumInstances, 0);
               g_pre.pluginOffset.set({-1, 9});
               g_pre.freeListPick.set({0});
               out("ret=" + tagPtr(f.skin[side](F.other, -7, 99)));
               out(skinState(side));
           });
}

DT_TEST(wave72, w72_image_ext, "_ZL22ImageDetermineExtenderPcPv") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_image)) return;
    auto seedFormats = [](int side, bool two) {
        Fixture& F = g_fix[side];
        std::memcpy(F.formats[0], ".png", 5);
        std::memcpy(F.formats[0] + kFormatUc, ".PNG", 5);
        wr<void*>(F.formats[0], kFormatNext,
                  two ? (void*)F.formats[1] : nullptr);
        std::memcpy(F.formats[1], ".jpg", 5);
        std::memcpy(F.formats[1] + kFormatUc, ".JPG", 5);
        wr<void*>(F.formats[1], kFormatNext, nullptr);
        wr<void*>(F.engine + kImageGlobalsOff, kImageFormats,
                  (void*)F.formats[0]);
    };
    script(c,
           {"strlen(tex)->3", "strcpy(NAMEBUF+0x3,.png)",
            "fexists(tex.png)->0", "strcpy(NAMEBUF+0x3,.PNG)",
            "fexists(tex.PNG)->1", "ret=null",
            "ext=FORMATS+0x14", "name=tex.PNG"},
           {"BADPTR", ":EMPTY"},
           "w72 imageext hit uc format pertama",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFormats(side, true);
               std::strcpy(F.nameBuf, "tex");
               g_pre.fexists.set({0, 1});
               out("ret=" + tagPtr(f.imageExt[side](
                               F.nameBuf, &F.extOut)));
               out("ext=" + tagPtr(F.extOut));
               out(std::string("name=") + F.nameBuf);
           });
    script(c,
           {"fexists(tex.png)->0", "fexists(tex.PNG)->0",
            "fexists(tex.jpg)->0", "fexists(tex.JPG)->0",
            "ret=NAMEBUF", "ext=OTHER", "name=tex.JPG"},
           {"BADPTR", ":EMPTY"},
           "w72 imageext habis return name ext utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedFormats(side, true);
               std::strcpy(F.nameBuf, "tex");
               g_pre.fexists.set({0, 0, 0, 0});
               out("ret=" + tagPtr(f.imageExt[side](
                               F.nameBuf, &F.extOut)));
               out("ext=" + tagPtr(F.extOut));
               out(std::string("name=") + F.nameBuf);
           });
    script(c, {"strlen(abc)->3", "ret=NAMEBUF", "name=abc"},
           {"strcpy", "fexists", "BADPTR"},
           "w72 imageext daftar kosong hanya strlen",
           [&](int side) {
               Fixture& F = g_fix[side];
               std::strcpy(F.nameBuf, "abc");
               out("ret=" + tagPtr(f.imageExt[side](
                               F.nameBuf, &F.extOut)));
               out(std::string("name=") + F.nameBuf);
           });
}

DT_TEST(wave72, w72_water_free,
        "_ZN22WaterCreatureManager_c25TryToFreeUpWaterCreaturesEi") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_water)) return;
    auto seedCreatures = [](int side, int n, const bool* eligible,
                            const bool* leader) {
        Fixture& F = g_fix[side];
        for (int i = 0; i < n; ++i) {
            unsigned char* cr = F.creatures[i];
            wr<void*>(cr, kCreaturePrev,
                      i ? (void*)F.creatures[i - 1] : nullptr);
            wr<void*>(cr, kCreatureNext,
                      i + 1 < n ? (void*)F.creatures[i + 1]
                                : nullptr);
            wr<void*>(cr, kCreatureObject, F.objects[i]);
            wr<void*>(F.objects[i], 0, F.vtable);
            F.objects[i][kObjectFlagsByte] =
                eligible[i] ? (uint8_t)0x02 : (uint8_t)0x00;
            wr<void*>(cr, kCreatureLeader,
                      leader[i] ? (void*)F.creatures[0] : nullptr);
        }
        void* head = n ? (void*)F.creatures[0] : nullptr;
        void* tail = n ? (void*)F.creatures[n - 1] : nullptr;
        seedList(F.manager, kManagerList, head, tail, n);
        seedList(F.gmanager, kManagerList, head, tail, n);
        seedList(F.gmanager, kManagerPool, nullptr, nullptr, 0);
    };
    script(c,
           {"List_c::RemoveItem(GMANAGER+0x2418,CREATURES)->4",
            "List_c::AddItem(GMANAGER+0x2400,CREATURES)->0",
            "CWorld::Remove(OBJECTS)", "deleteObject(OBJECTS)",
            "List_c::RemoveItem(GMANAGER+0x2418,CREATURES+0xd8)"
            "->3",
            "List_c::AddItem(GMANAGER+0x2400,CREATURES+0xd8)->1",
            "ret=2",
            "water(gList(head=CREATURES+0x48,"
            "tail=CREATURES+0x90,count=2),"
            "gPool(head=CREATURES+0xd8,tail=CREATURES,count=2),"
            "nTemp=8)"},
           {"BADPTR", "RemoveItem(MANAGER"},
           "w72 waterfree dua eligible sela ineligible",
           [&](int side) {
               const bool eligible[4] = {true, true, false, true};
               const bool leader[4] = {true, false, true, true};
               seedCreatures(side, 4, eligible, leader);
               out("ret=" + num(f.water[side](g_fix[side].manager,
                                              2)));
               out(waterState(side));
           });
    script(c, {"ret=1", "nTemp=9"},
           {"BADPTR"},
           "w72 waterfree num nol tetap bebaskan pertama",
           [&](int side) {
               const bool eligible[2] = {true, true};
               const bool leader[2] = {true, true};
               seedCreatures(side, 2, eligible, leader);
               out("ret=" + num(f.water[side](g_fix[side].manager,
                                              0)));
               out(waterState(side));
           });
    script(c, {"ret=0", "ret2=1"},
           {"BADPTR"},
           "w72 waterfree kosong nol num negatif satu",
           [&](int side) {
               const bool none[1] = {false};
               seedCreatures(side, 0, none, none);
               out("ret=" + num(f.water[side](g_fix[side].manager,
                                              5)));
               const bool eligible[2] = {true, true};
               const bool leader[2] = {true, true};
               seedCreatures(side, 2, eligible, leader);
               out("ret2=" + num(f.water[side](g_fix[side].manager,
                                               -3)));
           });
}

DT_TEST(wave72, w72_raster_pix,
        "_Z20RwRGBAGetRasterPixelP6RwRGBAP8RwRasterii") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_raster)) return;
    script(c,
           {"RwRasterCreate(0,0,0,0)->RASTER",
            "RwRasterSubRaster(RASTER,OTHER,rect=3,-2,1,1)"
            "->RASTER",
            "RwImageCreate(1,1,32)->IMAGE",
            "engineSetFromRaster(IMAGE,RASTER,0,cpPixels=RGBA)"
            "->1",
            "RwImageDestroy(IMAGE)->1",
            "RwRasterDestroy(RASTER)->1", "ret=RGBA",
            "rgba=11,22,33,44"},
           {"BADPTR", ":EMPTY"},
           "w72 rasterpix sukses cpPixels rgba",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.rasterPick.set({1});
               g_pre.subPick.set({1});
               g_pre.imagePick.set({1});
               out("ret=" + tagPtr(f.rasterPix[side](
                               F.rgba, F.other, 3, -2)));
               out("rgba=" + num(F.rgba[0]) + "," + num(F.rgba[1]) +
                   "," + num(F.rgba[2]) + "," + num(F.rgba[3]));
           });
    script(c, {"RwRasterCreate(0,0,0,0)->null", "ret=null"},
           {"RwRasterSubRaster", "RwRasterDestroy", "BADPTR"},
           "w72 rasterpix create gagal null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.rasterPick.set({0});
               out("ret=" + tagPtr(f.rasterPix[side](
                               F.rgba, F.other, 0, 0)));
           });
    script(c,
           {"RwRasterSubRaster(RASTER,OTHER,rect=1,2,1,1)->null",
            "RwRasterDestroy(RASTER)->1", "ret=null"},
           {"RwImageCreate", "engineSetFromRaster", "BADPTR"},
           "w72 rasterpix subraster gagal destroy",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.rasterPick.set({1});
               g_pre.subPick.set({0});
               out("ret=" + tagPtr(f.rasterPix[side](
                               F.rgba, F.other, 1, 2)));
           });
    script(c,
           {"RwImageCreate(1,1,32)->null",
            "RwRasterDestroy(RASTER)->1", "ret=null"},
           {"engineSetFromRaster", "RwImageDestroy", "BADPTR"},
           "w72 rasterpix image gagal destroy raster",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.rasterPick.set({1});
               g_pre.subPick.set({1});
               g_pre.imagePick.set({0});
               out("ret=" + tagPtr(f.rasterPix[side](
                               F.rgba, F.other, 1, 2)));
           });
}

DT_TEST(wave72, w72_hanim_open, "_ZL9HAnimOpenPvii") {
    using namespace wave72;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_hanim)) return;
    script(c,
           {"RwFreeListCreateAndPreallocateSpace(64,99,4,3,"
            "HANIMFREELIST)->HANIMFREELIST",
            "RtAnimRegisterInterpolationScheme(type=1,interp=48,"
            "anim=48,cb=Apply,Blend,Interpolate,Add,MulRecip,"
            "StreamRead,StreamWrite,StreamGetSize,custom=0)->1",
            "ret=OTHER", "freeList=HANIMFREELIST"},
           {"BADCB", "BADPTR", ":EMPTY"},
           "w72 hanimopen sukses info callback lengkap",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.freeListPick.set({1});
               out("ret=" +
                   tagPtr(f.hanim[side](F.other, 123, 456)));
               out("freeList=" + tagPtr(rd<void*>(
                       F.hanimGlobals, kHanimFreeList)));
           });
    script(c,
           {"RwFreeListCreateAndPreallocateSpace(64,99,4,3,"
            "HANIMFREELIST)->null",
            "RtAnimRegisterInterpolationScheme(type=1",
            "ret=null", "freeList=null"},
           {"BADCB", "BADPTR", ":EMPTY"},
           "w72 hanimopen freelist null scheme tetap daftar",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.freeListPick.set({0});
               out("ret=" + tagPtr(f.hanim[side](F.other, 0, 0)));
               out("freeList=" + tagPtr(rd<void*>(
                       F.hanimGlobals, kHanimFreeList)));
           });
}
