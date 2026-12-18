// Differential A/B wave 68: upgrade parsial gelombang 38 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 656 byte: rwDestroyEntry,
// CBuilding::ReplaceWithNewModel, CWeaponEffects::Shutdown,
// CAEStreamThread::Stop, CMemoryMgr::InternalMalloc,
// ImageAttempRead, AnimOpen, CData::Load).
// HEAD 68c6d33 (wave67), verified 12.636/18.265.
//
// Asal parsial: proposals/renderware/core-pipe-driver.md
// memberi rwDestroyEntry + ImageAttempRead P (static _ZL via
// callback/indirect); proposals/saveloadetc/
// 05-entity-cobject-b.md memberi ReplaceWithNewModel P
// (numRefs=0 -> CStreaming::RemoveModel, RW hidup);
// proposals/saveloadetc/03-saveload-b-weapons-misc.md memberi
// CWeaponEffects::Shutdown parsial (hanya jalur null);
// proposals/worldaudio/09-audio-radio-stream-bank.md memberi
// CAEStreamThread::Stop parsial; proposals/renderware/
// rwstuff-rest.md memberi InternalMalloc tidak-bisa (heap
// utama/small tidak pernah di-init, free-list nol fault);
// proposals/renderware/skin-hanim-tools.md memberi AnimOpen P
// (freelist animasi terisi saat open); proposals/gameanim/
// 09-core-misc-cdstream.md memberi CData::Load parsial.
// Alasan itu gugur dengan perekam GOT pola wave37-67: 10 sink
// wajib diganti perekam preset/queue lewat slot GOT di kedua
// DSO (kandidat nama mangled ledger + awalan "rev_" untuk sisi
// rev; semua slot yang ditemukan dipatch; dtor loader
// dipatch pada nama D1 dan D2), 2 slot fungsi engine
// (RwEngineInstance+0x270 freeListFree, +0x178 fexists)
// diisi perekam di blok engine fabrikasi, dan 4 global data
// (RwEngineInstance sebagai variabel pointer,
// CModelInfo::ms_modelInfoPtrs sebagai basis array,
// gpCrossHairTex sebagai variabel pointer,
// gpCrossHairTexFlight sebagai basis array) dialihkan lewat
// slot GOT-nya ke storage fabrikasi per sisi. Setup per case
// hanya mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. State statik TU
// yang tidak punya slot GOT tidak di-poke langsung: kedua
// heap InternalMalloc dibuktikan lewat identitas `this`
// berbeda+berurutan yang diterima perekam
// CMemoryHeap::Malloc (heap aslinya tidak pernah disentuh
// karena sink-nya perekam), dan statik AnimOpen
// (blockSize/prealloc/space) hanya dibaca lewat argumen
// perekam Create (identitas space pertama-terlihat), nilai
// persisnya dibandingkan orig-vs-rev, bukan diandaikan.
// DeleteRwObject adalah virtual: vtable fabrikasi slot 9
// (urutan slot CEntity TERAMATI di Entity.h) berisi perekam,
// slot lain decoy. Klaim tetap hanya simbol yang dipanggil
// literal pada cabang pembentuk badannya. Tidak ada
// registry/building/texture/thread/heap/image/freelist/file
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (entry parentRegistry+0x68, registry
// size+0x00/orig+0x04/first+0x10/last+0x18, building
// vtable+0x00/modelIndex+0x32, modelInfo numRefs+0x22,
// thread handle+0x00/loader+0x28/initialised+0x30/
// active+0x31, attempt readImage+0x00/image+0x08, CData
// pBuffer+0x00/Count+0x08). Semantik perekam yang memutasi
// dinyatakan eksplisit: perekam malloc-like
// (CMemoryHeap::Malloc, Create, operator new[]) dan
// callback readImage mengembalikan fixture/null preset;
// perekam lain hanya mencatat / mengembalikan queue preset
// (fexists, Read_old). Perilaku di seberang sink (isi
// freeListFree/DeleteRwObject/RemoveModel/RwTextureDestroy/
// dtor loader/ThreadClose/Malloc heap/fexists/readImage/
// Create/Read_old sungguhan) bukan badan fungsi-fungsi ini
// dan tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op/gagal seeding
// tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-67 tetap (CCheat,
// NVEvent, RwIm2D/CFont, jpeg, deflate, png_image, mpg123,
// OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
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
// ShCam CB, DeleteMarkerObject, customCarPipelineSetupAtomicCB,
// cBuoyancy D2, on_dlclose/atexit, rwOpenGLRasterRender
// wrapper, GetModelFromName, emu_Shutdown, RenderQueue::Finish,
// rwRenderPipelineClose, OS_DebugBreak, nv_set_attrib,
// PerformanceWarning, textureCompare, MoveTexturesCB,
// NVCompressFlush gate, TheGame/Render2dStuffAfterFade,
// ResetEnvMap/SetReflMap, SetCustomCarPlate/SetupClump,
// StopThread/UnlockLists/android_start_playback, Java WarMedia,
// InitializeShaderCloset, Interior_c::Furnish,
// SurfaceInfos Init). Catatan: sink CStreaming::RemoveModel
// di sini hanya perekam, bukan klaim CStreaming.
// Pembanding termurah dinilai ulang dari ledger: sesudah
// wave67 tidak ada class >=8 sisa di luar daftar hindari,
// jadi cluster lintas slice 8 simbol terkecil yang jujur
// adalah cluster ini 8/656 (68+76+76+80+80+84+88+104).
// Yang setara/lebih kecil di antara anggotanya ditolak
// satu-satu: setMatColourAndTextureCB 68 (Grass),
// emu_CustomShaderCreate/emu_SetAltRTGrading 68 (EmuShader/
// EmuRenderTarget), png_image_write_memory 68, android_JNI/
// OpenAL_Android_Init 68, RenderMenus/InitialiseGame 68
// (Main/MobileMenu), ShCam CB/DeleteMarkerObject 68,
// ES2Shader::SetActive 72 (RQES2), SetAtomicPipeCB/
// SetHierarchyForSkinAtomic 72 (callback Models),
// DoRWStuffEndOfFrame 72 (Main), null_start_playback 72
// (OpenAL), MenuScreen/FlowScreen::OnBack 80 (MobileMenu),
// CEntity::UpdateRpHAnim 80 (Entity), Fx_c::Init 100
// (nested Init), StalacTite/MiteAlloc 100/104 (gate wave22),
// TextureDatabaseEntry::Delete 100, CPedModelInfo::SetClump
// 100, CSpecialFX::Shutdown 100. Berikutnya sesudah cluster
// ini: test() 112, CLines::RenderLineNoClipping 116 (im3d),
// WaterCreature_c::Exit 120 (World/CObject),
// RpClumpGtaCancelStream 124 (CStreaming),
// BreakableDestructor 124 (BreakObject), RenderEnd 128.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.705 baris / 1.681 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.697 baris / 1.673 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w68_rw_destroy_entry  rwDestroyEntry 0x2814C4
//   w68_replace_model     CBuilding::ReplaceWithNewModel
//                         0x33ABCC
//   w68_weapon_shutdown   CWeaponEffects::Shutdown 0x708CB0
//   w68_stream_stop       CAEStreamThread::Stop 0x486C4C
//   w68_internal_malloc   CMemoryMgr::InternalMalloc 0x6F7908
//   w68_image_attempt     ImageAttempRead 0x2719E8
//   w68_anim_open         AnimOpen 0x287D80
//   w68_cdata_load        CData::Load 0x66D210
//
// Cakupan cabang:
// - rwDestroyEntry: firstRegEntry ada -> size=origSize,
//   first=last=null, lalu freeListFree(data,entry);
//   first null -> registry utuh (size/last decoy), free
//   tetap dipanggil; entry/registry kedua berbeda.
// - ReplaceWithNewModel: DeleteRwObject virtual slot 9
//   dulu (modelIndex lama terbaca perekam), numRefs=0 ->
//   RemoveModel(indeks lama), numRefs!=0 -> tanpa
//   RemoveModel; indeks baru disimpan int16 (truncation
//   0x10005 -> 5), panggilan ulang model kedua.
// - CWeaponEffects::Shutdown: urutan destroy flight[1],
//   flight[0], crosshair + nulling interleaved terbukti
//   dari variabel fabrikasi sesudahnya; panggilan ulang
//   destroy null x3.
// - CAEStreamThread::Stop: initialised+loader -> dtor +
//   operator delete loader (active sudah false saat dtor),
//   ThreadClose(handle) selalu (termasuk belum-init dan
//   handle null), initialised/active false, thread null,
//   loader TIDAK di-null-kan (quirk).
// - InternalMalloc: size<=0x800 heap kecil dulu (sukses
//   tanpa heap utama, null -> fallback heap utama),
//   size>0x800 langsung heap utama; identitas this
//   kecil/utama berbeda+berurutan, hasil diteruskan.
// - ImageAttempRead: fexists=0 -> return name, readImage
//   tidak dipanggil, image decoy utuh; fexists=1 +
//   readImage hasil ada -> image disimpan, return null;
//   readImage null -> image=null disimpan, return name.
// - AnimOpen: Create(0x28, blockSize statik, 4, prealloc
//   statik, space statik) argumen diteruskan persis
//   orig-vs-rev, hasil ada -> return object, hasil null
//   -> return null; argumen int diabaikan.
// - CData::Load: Count=size>>1 sebelum alokasi, new[]
//   size&~1, Read_old(file,buffer,size int32) sesudah
//   pBuffer disimpan, *offset += size (wrap uint32),
//   flag + return Read_old diabaikan, return selalu 1;
//   size ganjil/nol/>2GiB (negatif ke Read_old).
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-10 sink wajib + 4 global di kedua
// DSO dan nama slot rev-nya belum terverifikasi tanpa run;
// urutan case mengasumsikan fork-per-case framework untuk
// statik AnimOpen awal. Integrator: regen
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

namespace wave68 {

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
    kEntryParent = 0x68,
    kRegSize = 0x00,
    kRegOrigSize = 0x04,
    kRegFirst = 0x10,
    kRegLast = 0x18,
    kBuildingModel = 0x32,
    kModelNumRefs = 0x22,
    kThreadHandle = 0x00,
    kThreadLoader = 0x28,
    kThreadInit = 0x30,
    kThreadActive = 0x31,
    kAttemptRead = 0x00,
    kAttemptImage = 0x08,
    kDataBuffer = 0x00,
    kDataCount = 0x08,
    kEngineFexists = 0x178,
    kEngineFreeListFree = 0x270,
};

struct Fixture {
    alignas(16) unsigned char entry[0x80];
    alignas(16) unsigned char entry2[0x80];
    alignas(16) unsigned char registry[0x40];
    alignas(16) unsigned char registry2[0x40];
    alignas(16) unsigned char freeListData[0x40];
    alignas(16) unsigned char engine[0x300];
    void* enginePtr = nullptr;
    alignas(16) unsigned char building[0x70];
    alignas(16) unsigned char modelInfo[0x50];
    alignas(16) unsigned char modelInfo2[0x50];
    void* modelPtrs[64];
    alignas(16) void* vtable[16];
    void* crossTexVar = nullptr;
    void* crossFlightVar[2] = {nullptr, nullptr};
    alignas(16) unsigned char tex0[0x20];
    alignas(16) unsigned char tex1[0x20];
    alignas(16) unsigned char tex2[0x20];
    alignas(16) unsigned char thread[0x40];
    alignas(16) unsigned char loader[0x40];
    alignas(16) unsigned char handle[0x20];
    alignas(16) unsigned char buffer[0x40];
    alignas(16) unsigned char buffer2[0x40];
    alignas(16) char name[0x40];
    alignas(16) unsigned char attempt[0x20];
    alignas(16) unsigned char image[0x20];
    alignas(16) unsigned char imageDecoy[0x20];
    alignas(16) unsigned char object[0x20];
    alignas(16) unsigned char freeListRet[0x40];
    alignas(16) unsigned char dataObj[0x20];
    uint32_t offsetVar = 0;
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
        {F.entry, sizeof F.entry, "ENTRY"},
        {F.entry2, sizeof F.entry2, "ENTRY2"},
        {F.registry, sizeof F.registry, "REGISTRY"},
        {F.registry2, sizeof F.registry2, "REGISTRY2"},
        {F.freeListData, sizeof F.freeListData, "FREELISTDATA"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {F.building, sizeof F.building, "BUILDING"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.modelInfo2, sizeof F.modelInfo2, "MODELINFO2"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {reinterpret_cast<const unsigned char*>(F.vtable),
         sizeof F.vtable, "VTABLE"},
        {F.tex0, sizeof F.tex0, "TEX0"},
        {F.tex1, sizeof F.tex1, "TEX1"},
        {F.tex2, sizeof F.tex2, "TEX2"},
        {F.thread, sizeof F.thread, "THREAD"},
        {F.loader, sizeof F.loader, "LOADER"},
        {F.handle, sizeof F.handle, "HANDLE"},
        {F.buffer, sizeof F.buffer, "BUFFER"},
        {F.buffer2, sizeof F.buffer2, "BUFFER2"},
        {reinterpret_cast<const unsigned char*>(F.name),
         sizeof F.name, "NAME"},
        {F.attempt, sizeof F.attempt, "ATTEMPT"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.imageDecoy, sizeof F.imageDecoy, "IMAGEDECOY"},
        {F.object, sizeof F.object, "OBJECT"},
        {F.freeListRet, sizeof F.freeListRet, "FREELISTRET"},
        {F.dataObj, sizeof F.dataObj, "DATAOBJ"},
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
    Queue heapPick;    // 0=null, 1=BUFFER, 2=BUFFER2
    Queue fexistsRet;
    Queue readPick;    // 0=null, 1=IMAGE
    Queue createPick;  // 0=null, 1=FREELISTRET
    Queue readOldRet;
};
Preset g_pre;
const void* g_heapPtr[2] = {nullptr, nullptr};
const void* g_spacePtr = nullptr;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
    g_heapPtr[0] = g_heapPtr[1] = nullptr;
    g_spacePtr = nullptr;
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}

// ---------------------------------------------------------- perekam
void* rec_FreeListFree(void* list, void* entry) {
    out("engineFreeListFree(" + tagPtr(list) + "," +
        tagPtr(entry) + ")");
    return list;
}
void rec_DeleteRwObject(void* self) {
    out("DeleteRwObject(" + tagPtr(self) + ",model=" +
        num(rd<int16_t>(self, kBuildingModel)) + ")");
}
void rec_RemoveModel(int32_t model) {
    out("CStreaming::RemoveModel(" + num(model) + ")");
}
int32_t rec_TextureDestroy(void* tex) {
    out("RwTextureDestroy(" + tagPtr(tex) + ")");
    return 1;
}
void rec_LoaderDtor(void* loader) {
    out("CAEMP3TrackLoader::~(" + tagPtr(loader) +
        ",active=" +
        num(g_fix[g_side].thread[kThreadActive]) + ")");
}
void rec_Delete(void* p) {
    out("operator delete(" + tagPtr(p) + ")");
}
void rec_ThreadClose(void* handle) {
    out("OS_ThreadClose(" + tagPtr(handle) + ")");
}
void* rec_HeapMalloc(const void* heap,
                     unsigned long long size) {
    std::string mark;
    long long pick = qnext(g_pre.heapPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].buffer
                : pick == 2 ? (void*)g_fix[g_side].buffer2
                            : nullptr;
    std::string tag = "HEAP?";
    for (int i = 0; i < 2; ++i) {
        if (!g_heapPtr[i]) {
            g_heapPtr[i] = heap;
            tag = i == 0 ? "HEAPA" : "HEAPB";
            break;
        }
        if (g_heapPtr[i] == heap) {
            tag = i == 0 ? "HEAPA" : "HEAPB";
            break;
        }
    }
    out("CMemoryHeap::Malloc(" + tag + "," + unum(size) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_Fexists(const char* name) {
    std::string mark;
    long long ret = qnext(g_pre.fexistsRet, 0, mark);
    out(std::string("engineFexists(") +
        (name ? name : "null") + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_ReadImage(const char* name) {
    std::string mark;
    long long pick = qnext(g_pre.readPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].image
                          : nullptr;
    out(std::string("readImage(") + (name ? name : "null") +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_FreeListCreate(int32_t entrySize, int32_t blockSize,
                         int32_t alignment,
                         int32_t prealloc, void* space) {
    std::string mark;
    long long pick = qnext(g_pre.createPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].freeListRet
                          : nullptr;
    std::string spaceTag;
    if (!space) {
        spaceTag = "null";
    } else if (!g_spacePtr) {
        g_spacePtr = space;
        spaceTag = "SPACE";
    } else {
        spaceTag = space == g_spacePtr ? "SPACE" : "SPACE2";
    }
    out("RwFreeListCreateAndPreallocateSpace(" +
        num(entrySize) + "," + num(blockSize) + "," +
        num(alignment) + "," + num(prealloc) + "," + spaceTag +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_NewArray(unsigned long long size) {
    out("operator new[](" + unum(size) + ")->BUFFER");
    return g_fix[g_side].buffer;
}
int32_t rec_ReadOld(unsigned long long file, void* buf,
                    int32_t size) {
    std::string mark;
    long long ret = qnext(g_pre.readOldRet, 0, mark);
    out("CFileMgr::Read_old(" + unum(file) + "," +
        tagPtr(buf) + "," + num(size) + ")->" + num(ret) +
        mark);
    return (int32_t)ret;
}
void rec_Decoy(void* p) { out("DECOY(" + tagPtr(p) + ")"); }

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.enginePtr = F.engine;
    wr<void*>(F.engine, kEngineFexists,
              reinterpret_cast<void*>(&rec_Fexists));
    wr<void*>(F.engine, kEngineFreeListFree,
              reinterpret_cast<void*>(&rec_FreeListFree));
    wr<void*>(F.entry, kEntryParent, F.registry);
    wr<void*>(F.entry2, kEntryParent, F.registry2);
    wr<int32_t>(F.registry, kRegSize, 999);
    wr<int32_t>(F.registry, kRegOrigSize, 123);
    wr<void*>(F.registry, kRegFirst, F.entry);
    wr<void*>(F.registry, kRegLast, F.entry2);
    wr<int32_t>(F.registry2, kRegSize, 888);
    wr<int32_t>(F.registry2, kRegOrigSize, 77);
    wr<void*>(F.registry2, kRegFirst, nullptr);
    wr<void*>(F.registry2, kRegLast, F.entry);
    for (int i = 0; i < 16; ++i)
        F.vtable[i] = reinterpret_cast<void*>(&rec_Decoy);
    F.vtable[9] = reinterpret_cast<void*>(&rec_DeleteRwObject);
    wr<void*>(F.building, 0, F.vtable);
    wr<int16_t>(F.building, kBuildingModel, 5);
    for (void*& p : F.modelPtrs) p = nullptr;
    F.modelPtrs[5] = F.modelInfo;
    F.modelPtrs[7] = F.modelInfo2;
    wr<int16_t>(F.modelInfo, kModelNumRefs, 0);
    wr<int16_t>(F.modelInfo2, kModelNumRefs, 3);
    F.crossTexVar = F.tex0;
    F.crossFlightVar[0] = F.tex1;
    F.crossFlightVar[1] = F.tex2;
    wr<void*>(F.thread, kThreadHandle, F.handle);
    wr<void*>(F.thread, kThreadLoader, F.loader);
    F.thread[kThreadInit] = 1;
    F.thread[kThreadActive] = 1;
    std::strcpy(F.name, "foo.png");
    wr<void*>(F.attempt, kAttemptRead,
              reinterpret_cast<void*>(&rec_ReadImage));
    wr<void*>(F.attempt, kAttemptImage, F.imageDecoy);
    wr<void*>(F.dataObj, kDataBuffer, F.imageDecoy);
    wr<int32_t>(F.dataObj, kDataCount, -55);
    F.offsetVar = 1000;
}

std::string registryState(const unsigned char* reg,
                          const char* name) {
    return std::string(name) + "(size=" +
           num(rd<int32_t>(reg, kRegSize)) + ",first=" +
           tagPtr(rd<void*>(reg, kRegFirst)) + ",last=" +
           tagPtr(rd<void*>(reg, kRegLast)) + ")";
}
std::string threadState(int side) {
    Fixture& F = g_fix[side];
    return "thread(handle=" +
           tagPtr(rd<void*>(F.thread, kThreadHandle)) +
           ",loader=" +
           tagPtr(rd<void*>(F.thread, kThreadLoader)) +
           ",init=" + num(F.thread[kThreadInit]) +
           ",active=" + num(F.thread[kThreadActive]) + ")";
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

constexpr uint32_t kM_destroy = 1u << 0;
constexpr uint32_t kM_replace = 1u << 1;
constexpr uint32_t kM_weapon = 1u << 2;
constexpr uint32_t kM_stop = 1u << 3;
constexpr uint32_t kM_internal = 1u << 4;
constexpr uint32_t kM_image = 1u << 5;
constexpr uint32_t kM_anim = 1u << 6;
constexpr uint32_t kM_cdata = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN10CStreaming11RemoveModelEi",
     reinterpret_cast<void*>(&rec_RemoveModel), kM_replace},
    {"_Z16RwTextureDestroyP9RwTexture",
     reinterpret_cast<void*>(&rec_TextureDestroy), kM_weapon},
    {"_ZN17CAEMP3TrackLoaderD1Ev",
     reinterpret_cast<void*>(&rec_LoaderDtor), kM_stop},
    {"_ZN17CAEMP3TrackLoaderD2Ev",
     reinterpret_cast<void*>(&rec_LoaderDtor), kM_stop},
    {"_ZdlPv", reinterpret_cast<void*>(&rec_Delete), kM_stop},
    {"_Z14OS_ThreadClosePv",
     reinterpret_cast<void*>(&rec_ThreadClose), kM_stop},
    {"_ZN11CMemoryHeap6MallocEm",
     reinterpret_cast<void*>(&rec_HeapMalloc), kM_internal},
    {"_Z35RwFreeListCreateAndPreallocateSpaceiiiiP10RwFreeList",
     reinterpret_cast<void*>(&rec_FreeListCreate), kM_anim},
    {"_Znam", reinterpret_cast<void*>(&rec_NewArray), kM_cdata},
    {"_ZN8CFileMgr8Read_oldEyPci",
     reinterpret_cast<void*>(&rec_ReadOld), kM_cdata},
};

using DestroyFn = void (*)(void*, void*);
using ReplaceFn = void (*)(void*, int32_t);
using VoidFn = void (*)();
using ThisFn = void (*)(void*);
using InternalFn = void* (*)(unsigned long long);
using ImageFn = char* (*)(char*, void*);
using AnimFn = void* (*)(void*, int32_t, int32_t);
using CDataFn = uint8_t (*)(void*, uint32_t,
                            unsigned long long, uint32_t*,
                            uint8_t);
struct Fns {
    DestroyFn destroyEntry[2];
    ReplaceFn replace[2];
    VoidFn weaponShutdown[2];
    ThisFn streamStop[2];
    InternalFn internalMalloc[2];
    ImageFn imageAttempt[2];
    AnimFn animOpen[2];
    CDataFn cdataLoad[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZL14rwDestroyEntryPvS_", f.destroyEntry[0],
                f.destroyEntry[1]) ||
        !c.pair("_ZN9CBuilding19ReplaceWithNewModelEi",
                f.replace[0], f.replace[1]) ||
        !c.pair("_ZN14CWeaponEffects8ShutdownEv",
                f.weaponShutdown[0], f.weaponShutdown[1]) ||
        !c.pair("_ZN15CAEStreamThread4StopEv", f.streamStop[0],
                f.streamStop[1]) ||
        !c.pair("_ZN10CMemoryMgr14InternalMallocEm",
                f.internalMalloc[0], f.internalMalloc[1]) ||
        !c.pair("_ZL15ImageAttempReadPcPv", f.imageAttempt[0],
                f.imageAttempt[1]) ||
        !c.pair("_ZL8AnimOpenPvii", f.animOpen[0],
                f.animOpen[1]) ||
        !c.pair("_ZN5CData4LoadEjyPjh", f.cdataLoad[0],
                f.cdataLoad[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.destroyEntry[side]);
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
                    (std::string("w68 slot GOT ") +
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
             kM_destroy | kM_image},
            // Array: slot menunjuk basis array fabrikasi.
            {"_ZN10CModelInfo16ms_modelInfoPtrsE",
             (void*)g_fix[side].modelPtrs, kM_replace},
            {"gpCrossHairTex", (void*)&g_fix[side].crossTexVar,
             kM_weapon},
            {"gpCrossHairTexFlight",
             (void*)g_fix[side].crossFlightVar, kM_weapon},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w68 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w68 GOT patch sink+global sisa-kecil");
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

} // namespace wave68

// ------------------------------------------------------------- cases
DT_TEST(wave68, w68_rw_destroy_entry, "_ZL14rwDestroyEntryPvS_") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_destroy)) return;
    script(c,
           {"engineFreeListFree(FREELISTDATA,ENTRY)",
            "registry(size=123,first=null,last=null)"},
           {"size=999"}, "w68 destroy reset registry pertama",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.destroyEntry[side](F.entry, F.freeListData);
               out(registryState(F.registry, "registry"));
           });
    script(c,
           {"engineFreeListFree(FREELISTDATA,ENTRY2)",
            "registry2(size=888,first=null,last=ENTRY)"},
           {"size=77"}, "w68 destroy first null registry utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.destroyEntry[side](F.entry2, F.freeListData);
               out(registryState(F.registry2, "registry2"));
               // Entry registry lain sesudahnya: reset
               // registry-nya sendiri tetap jalan.
               f.destroyEntry[side](F.entry, F.freeListData);
               out(registryState(F.registry, "registry"));
           });
}

DT_TEST(wave68, w68_replace_model,
        "_ZN9CBuilding19ReplaceWithNewModelEi") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_replace)) return;
    script(c,
           {"DeleteRwObject(BUILDING,model=5)",
            "CStreaming::RemoveModel(5)", "model=7",
            "DeleteRwObject(BUILDING,model=7)", "model=9"},
           {"DECOY", "RemoveModel(7)"},
           "w68 replace refs0 remove lalu refs3 tanpa",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.replace[side](F.building, 7);
               out("model=" +
                   num(rd<int16_t>(F.building, kBuildingModel)));
               f.replace[side](F.building, 9);
               out("model=" +
                   num(rd<int16_t>(F.building, kBuildingModel)));
           });
    script(c,
           {"DeleteRwObject(BUILDING,model=7)", "model=5"},
           {"RemoveModel", "DECOY"},
           "w68 replace refs bukan nol truncation int16",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.building, kBuildingModel, 7);
               f.replace[side](F.building, 0x10005);
               out("model=" +
                   num(rd<int16_t>(F.building, kBuildingModel)));
           });
}

DT_TEST(wave68, w68_weapon_shutdown,
        "_ZN14CWeaponEffects8ShutdownEv") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_weapon)) return;
    script(c,
           {"RwTextureDestroy(TEX2)", "RwTextureDestroy(TEX1)",
            "RwTextureDestroy(TEX0)",
            "vars(null,null,null)",
            "RwTextureDestroy(null)"},
           {}, "w68 weapon shutdown urutan+nulling+ulang",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.weaponShutdown[side]();
               out("vars(" + tagPtr(F.crossFlightVar[1]) + "," +
                   tagPtr(F.crossFlightVar[0]) + "," +
                   tagPtr(F.crossTexVar) + ")");
               f.weaponShutdown[side]();
               out("again");
           });
}

DT_TEST(wave68, w68_stream_stop, "_ZN15CAEStreamThread4StopEv") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_stop)) return;
    script(c,
           {"CAEMP3TrackLoader::~(LOADER,active=0)",
            "operator delete(LOADER)", "OS_ThreadClose(HANDLE)",
            "thread(handle=null,loader=LOADER,init=0,active=0)"},
           {}, "w68 stop init loader dihapus loader tak dinull",
           [&](int side) {
               f.streamStop[side](g_fix[side].thread);
               out(threadState(side));
           });
    script(c,
           {"OS_ThreadClose(HANDLE)",
            "thread(handle=null,loader=LOADER,init=0,active=0)"},
           {"CAEMP3TrackLoader", "operator delete"},
           "w68 stop belum init loader utuh close tetap",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.thread[kThreadInit] = 0;
               f.streamStop[side](F.thread);
               out(threadState(side));
           });
    script(c,
           {"OS_ThreadClose(null)",
            "thread(handle=null,loader=null,init=0,active=0)"},
           {"CAEMP3TrackLoader", "operator delete"},
           "w68 stop loader null handle null",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.thread, kThreadHandle, nullptr);
               wr<void*>(F.thread, kThreadLoader, nullptr);
               f.streamStop[side](F.thread);
               out(threadState(side));
           });
}

DT_TEST(wave68, w68_internal_malloc,
        "_ZN10CMemoryMgr14InternalMallocEm") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_internal)) return;
    script(c,
           {"CMemoryHeap::Malloc(HEAPA,2048)->BUFFER",
            "alloc->BUFFER",
            "CMemoryHeap::Malloc(HEAPB,2049)->BUFFER2",
            "alloc->BUFFER2",
            "CMemoryHeap::Malloc(HEAPA,16)->null",
            "CMemoryHeap::Malloc(HEAPB,16)->BUFFER",
            "CMemoryHeap::Malloc(HEAPA,0)->BUFFER2"},
           {"HEAP?"}, "w68 internal batas 0x800 fallback utama",
           [&](int side) {
               g_pre.heapPick.set({1, 2, 0, 1, 2});
               out("alloc->" +
                   tagPtr(f.internalMalloc[side](0x800)));
               out("alloc->" +
                   tagPtr(f.internalMalloc[side](0x801)));
               out("alloc->" +
                   tagPtr(f.internalMalloc[side](16)));
               out("alloc->" + tagPtr(f.internalMalloc[side](0)));
           });
    script(c,
           {"CMemoryHeap::Malloc(HEAPA,32)->null",
            "CMemoryHeap::Malloc(HEAPB,32)->null",
            "alloc->null"},
           {"HEAP?"}, "w68 internal kedua heap null",
           [&](int side) {
               g_pre.heapPick.set({0, 0});
               out("alloc->" +
                   tagPtr(f.internalMalloc[side](32)));
           });
}

DT_TEST(wave68, w68_image_attempt, "_ZL15ImageAttempReadPcPv") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_image)) return;
    script(c,
           {"engineFexists(foo.png)->1",
            "readImage(foo.png)->IMAGE", "ret=null",
            "image=IMAGE"},
           {"IMAGEDECOY"}, "w68 image ada return null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fexistsRet.set({1});
               g_pre.readPick.set({1});
               out("ret=" +
                   tagPtr(f.imageAttempt[side](F.name, F.attempt)));
               out("image=" +
                   tagPtr(rd<void*>(F.attempt, kAttemptImage)));
           });
    script(c,
           {"engineFexists(foo.png)->1",
            "readImage(foo.png)->null", "ret=NAME",
            "image=null"},
           {"IMAGEDECOY"}, "w68 image read null return name",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fexistsRet.set({1});
               g_pre.readPick.set({0});
               out("ret=" +
                   tagPtr(f.imageAttempt[side](F.name, F.attempt)));
               out("image=" +
                   tagPtr(rd<void*>(F.attempt, kAttemptImage)));
           });
    script(c,
           {"engineFexists(foo.png)->0", "ret=NAME",
            "image=IMAGEDECOY"},
           {"readImage"}, "w68 image tidak ada decoy utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.fexistsRet.set({0});
               out("ret=" +
                   tagPtr(f.imageAttempt[side](F.name, F.attempt)));
               out("image=" +
                   tagPtr(rd<void*>(F.attempt, kAttemptImage)));
           });
}

DT_TEST(wave68, w68_anim_open, "_ZL8AnimOpenPvii") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_anim)) return;
    script(c,
           {"RwFreeListCreateAndPreallocateSpace(40,", ",4,",
            ",SPACE)->FREELISTRET", "open->OBJECT"},
           {"SPACE2", "open->null"},
           "w68 anim open sukses return object",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.createPick.set({1});
               out("open->" +
                   tagPtr(f.animOpen[side](F.object, 111, 222)));
           });
    script(c,
           {"RwFreeListCreateAndPreallocateSpace(40,", ",4,",
            ",SPACE)->null", "open->null"},
           {"SPACE2", "open->OBJECT"},
           "w68 anim open create null return null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.createPick.set({0});
               out("open->" +
                   tagPtr(f.animOpen[side](F.object, -1, 0)));
           });
}

DT_TEST(wave68, w68_cdata_load, "_ZN5CData4LoadEjyPjh") {
    using namespace wave68;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_cdata)) return;
    script(c,
           {"operator new[](100)->BUFFER",
            "CFileMgr::Read_old(1234605616436508552,BUFFER,101)"
            "->999",
            "load->1", "count=50", "buffer=BUFFER",
            "offset=1101"},
           {"IMAGEDECOY"}, "w68 cdata ganjil flag return diabaikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readOldRet.set({999});
               out("load->" +
                   num(f.cdataLoad[side](
                       F.dataObj, 101, 0x1122334455667788ULL,
                       &F.offsetVar, 7)));
               out("count=" +
                   num(rd<int32_t>(F.dataObj, kDataCount)));
               out("buffer=" +
                   tagPtr(rd<void*>(F.dataObj, kDataBuffer)));
               out("offset=" + unum(F.offsetVar));
           });
    script(c,
           {"operator new[](0)->BUFFER",
            "CFileMgr::Read_old(42,BUFFER,0)->0", "load->1",
            "count=0", "offset=1000"},
           {}, "w68 cdata nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readOldRet.set({0});
               out("load->" +
                   num(f.cdataLoad[side](F.dataObj, 0, 42,
                                         &F.offsetVar, 0)));
               out("count=" +
                   num(rd<int32_t>(F.dataObj, kDataCount)));
               out("offset=" + unum(F.offsetVar));
           });
    script(c,
           {"operator new[](2147483650)->BUFFER",
            "CFileMgr::Read_old(42,BUFFER,-2147483646)->-5",
            "load->1", "count=1073741825", "offset=2147483634"},
           {}, "w68 cdata besar negatif read wrap offset",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.offsetVar = 0xFFFFFFF0u;
               g_pre.readOldRet.set({-5});
               out("load->" +
                   num(f.cdataLoad[side](F.dataObj, 0x80000002u,
                                         42, &F.offsetVar, 255)));
               out("count=" +
                   num(rd<int32_t>(F.dataObj, kDataCount)));
               out("offset=" + unum(F.offsetVar));
           });
}
