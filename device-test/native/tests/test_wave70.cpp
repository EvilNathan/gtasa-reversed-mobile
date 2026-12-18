// Differential A/B wave 70: upgrade parsial gelombang 40 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 1264 byte: OS_GetDateTime,
// WaterCreatureManager_c::CanAddWaterCreatureAtPos,
// AND_CurrentThreadAffinityMask, CTheCarGenerators::Process,
// HashFile, CSkidmarks::Init, SetBones,
// COccluder::NearCamera).
// HEAD 06139aa (wave69), verified 12.636/18.265.
//
// Asal parsial: proposals/library2/01-oswrapper-core.md +
// fclass/oswrapper-android.md memberi OS_GetDateTime dan
// AND_CurrentThreadAffinityMask parsial (jam dinding /
// affinity thread harness tak deterministik, wave36);
// proposals/pedvehicle/06-bikes-special.md +
// 10-groups-scanners.md memberi CTheCarGenerators::Process
// parsial (array generator global + spawn);
// proposals/renderware/rq-texdb.md memberi HashFile
// P-FILE; proposals/worldaudio/05-world-markers-fx.md
// memberi CSkidmarks::Init jalur fake-TXD (F2) yang belum
// jadi adapter; proposals/renderware/skin-hanim-tools.md
// memberi SetBones P (transpose -> emu_SkinSetMatrices).
// CanAddWaterCreatureAtPos dan COccluder::NearCamera tidak
// punya tier proposal terdeteksi: badan reversed-nya
// (Vehicles/WaterCreatureManager.cpp, Renderer/Occluder.cpp)
// hanya membaca list creature + tabel info global, resp.
// TheCamera + field fixed-point occluder, jadi alasan
// parsialnya adalah state global yang sama. Semua alasan
// itu gugur dengan perekam GOT pola wave37-69: 16 sink
// wajib diganti perekam preset/queue lewat slot GOT di
// kedua DSO (kandidat nama mangled ledger + awalan "rev_"
// untuk sisi rev; clock_gettime/localtime_r/malloc/free
// adalah nama libc yang sama di kedua DSO; semua slot yang
// ditemukan dipatch) dan 9 global data
// (ms_waterCreatureInfos sebagai basis tabel dengan entri
// guard id=-1, CarGeneratorArray sebagai basis array,
// ProcessCounter/GenerateEvenIfPlayerIsCloseCounter/
// ms_cutsceneProcessing sebagai variabel skalar,
// aSkidmarks/SkidmarkIndexList sebagai basis array,
// gpSkidTex sebagai variabel pointer, TheCamera sebagai
// basis object) dialihkan lewat slot GOT-nya ke storage
// fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Klaim tetap hanya simbol
// yang dipanggil literal pada cabang pembentuk badannya.
// Tidak ada jam/file/TXD/texture/creature/generator/
// kamera hidup: semua yang disentuh badan adalah log
// perekam + storage fabrikasi (DateTime 7 int,
// creature m_next+0x08/m_pObject+0x10/m_id+0x18/
// m_pLeader+0x28, object m_transform+0x08/m_pMat+0x18,
// matrix tx+0x30, generator m_used+0x1D stride 0x20,
// skidmark Status+0x156/bUpdated+0x157 stride 0x158,
// hierarchy numNodes+0x04, occluder int16 +0x00..+0x0A).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// clock_gettime menulis preset sec/nsec, localtime_r
// menulis 9 int tm preset, OS_FileOpen menulis *out
// preset, OS_FileRead menulis byte preset ke buffer
// malloc perekam, emu_SkinSetMatrices membaca 12 kata
// per bone dari pointer argumennya (dan 24 kata stale
// untuk numNodes<=0); perekam lain hanya mencatat /
// mengembalikan queue preset. Perilaku di seberang sink
// (isi clock/localtime/file/TXD/texture/spawn/emu
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op/gagal seeding tidak
// lulus diam-diam.
//
// AND_CurrentThreadAffinityMask adalah satu-satunya
// badan tanpa sink GOT: ia memanggil syscall affinity
// langsung (123 get / 122 set TERAMATI). Determinisme
// dibuat di harness, bukan dengan mengklaim mask
// perangkat: mask awal thread disimpan, subset 2-4 bit
// dari mask itu dipilih + index dicari lewat simulasi
// loop badan (wajib melewati reset bit-clear dan berakhir
// di cpu dalam subset, jadi set-affinity pasti sah),
// mask subset dipasang sebelum tiap sisi, hasil akhir
// dibandingkan dengan simulasi, lalu mask awal dipulihkan
// (case jalan di child fork). Cabang mask==1 hanya
// teramati bila cpu0 termasuk mask awal (index 0 di sana
// membuktikan early-return sebelum loop); cabang cpu>15
// butuh 17 bit berurutan dan tidak teramati di perangkat
// biasa -- keduanya dinyatakan, bukan diklaim teramati.
//
// Ditolak: seluruh daftar hindari wave39-69 tetap (CCheat,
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
// wrapper, GetModelFromName, emu_* sebagai klaim, RenderQueue,
// rwRenderPipelineClose, OS_DebugBreak, nv_set_attrib,
// PerformanceWarning, textureCompare, MoveTexturesCB,
// NVCompressFlush gate, TheGame/Render2dStuffAfterFade,
// ResetEnvMap/SetReflMap/SetEnvMapTexture,
// SetCustomCarPlate/SetupClump,
// StopThread/UnlockLists/android_start_playback/
// null_start_playback/aluHandle/SetRTPriority, Java WarMedia/JNI,
// InitializeShaderCloset, Interior_c::Furnish,
// SurfaceInfos Init, setMatColourAndTextureCB,
// RenderMenus/InitialiseGame, DoRWStuffEndOfFrame,
// Menu/FlowScreen OnBack, Entity UpdateRpHAnim,
// StalacAlloc gate, PedModelInfo SetClump,
// SpecialFX Shutdown, BrightLights/ShinyTexts,
// Im3DDestroyPlatform, DrawStored, CLines, rxPipelineClose,
// UseReducedMaterialListCB, Im2DRenderQuad, android_sigaction,
// RpClumpGtaCancelStream, BreakableDestructor, IdleCam Run,
// ComputePedToFlee, RwGrabScreen, CdStreamSync/ProcSurfaceInfo).
// Catatan: sink emu_SkinSetMatrices di sini hanya perekam,
// bukan klaim emu_*. Pembanding termurah dinilai ulang
// dari ledger: sesudah wave69 tidak ada class >=8 sisa di
// luar daftar hindari, jadi cluster lintas slice 8 simbol
// terkecil yang jujur adalah cluster ini 8/1264
// (148+148+156+156+160+160+168+168). Yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// EventHandler 148/168 (Events), CFileLoader 148/156,
// CFont 148/156, CRope 148, CShadows 148, CStreaming 148,
// CdStreamOpen 148, Interior_c 148/156/168, IsOnScreen 148
// (WaterLevel), NVThreadSpawnJNIThread 148 (JNI),
// __cxx_global_array_dtor 148, OpenGLLights 148, jpeg 148,
// CPlayerInfo/CPlayerSkin/CProjectile 152, Breakable 156,
// AEStream 156, CheckForPump 156 (TextureDatabase),
// EmuShader 156, SetTargetCoords 156 (EmuRenderTarget),
// CFire 160, CUserDisplay 160, OALBuffer 160, barstate 160,
// CGlass/WaterLevel/jpeg/RenderBuffer/TextureDatabase 164,
// CPed::CreateDeadPedMoney 168 (sisa Ped/pickups),
// RealTimeShadow 168, RQ 168, _tr_tally 168 (deflate),
// emu_ShutdownAltRenderTarget 168. Berikutnya sesudah
// cluster ini: WaterCreatureManager_c::Exit 172,
// RtCharsetCreate 176, OS_TimeAccurate 176.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.689 baris / 1.665 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.681 baris / 1.657 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w70_datetime    OS_GetDateTime 0x322028
//   w70_can_add     WaterCreatureManager_c::
//                   CanAddWaterCreatureAtPos 0x6B851C
//   w70_affinity    AND_CurrentThreadAffinityMask 0x3219F4
//   w70_cargen      CTheCarGenerators::Process 0x690560
//   w70_hash_file   HashFile 0x282F90
//   w70_skid_init   CSkidmarks::Init 0x6E2E1C
//   w70_set_bones   SetBones 0x25C978
//   w70_near_camera COccluder::NearCamera 0x6D3754
//
// Cakupan cabang:
// - OS_GetDateTime: clock_gettime(0) return diabaikan,
//   localtime_r(&sec) return diabaikan (null tetap dibaca
//   tm-nya), month=tm_mon+1 di +0x00, day di +0x04,
//   year=tm_year+1900, hour/minute/second, field24=
//   tm_sec/100 (250 -> 2, -150 -> -1 trunc).
// - CanAddWaterCreatureAtPos: list kosong -> 1; id beda
//   dan leader non-null dilewati tanpa deref object
//   (object null); leader sama-id di dalam minSpacing
//   2D (z diabaikan, posisi matrix menang atas transform)
//   -> 0; tepat minSpacing -> 1, sedikit di dalam -> 0;
//   id=-1 membaca entri guard tabel (spacing beda);
//   pos NaN -> 1.
// - AND_CurrentThreadAffinityMask: nama diabaikan
//   (string dan null), loop reset bit-clear + set
//   affinity cpu hasil simulasi, mask awal dipulihkan;
//   mask==1 early-return index 0 bila cpu0 tersedia.
// - CTheCarGenerators::Process: FindPlayerTrain(-1)
//   non-null dan cutscene true early-return counter utuh;
//   counter 0 stride 0,4,...,496; counter 3 -> 1 stride
//   1,5,...,497; counter 5/250 tetap (quirk csinc);
//   slot tak-used dilewati; GenerateEven counter--
//   hanya jalur non-early dan berhenti di 0.
// - HashFile: open(0,&file,name,0) hasil diabaikan
//   (file null tetap size/read/close), malloc(size),
//   read menulis byte, close sebelum hash+free, hash
//   h=h*33+byte lalu h+(h>>5) ("ABCDE" -> 82017357,
//   "xyz" -> 139007, kosong -> 0, malloc null size 0).
// - CSkidmarks::Init: Push, FindTxdSlot("particle"),
//   SetCurrentTxd(slot,null), RwTextureRead(
//   "particleskid",null) -> gpSkidTex (termasuk null,
//   slot -1 diteruskan), Pop; 32 slot Status+
//   bUpdatedThisFrame nol, ID stale utuh; 96 index
//   {2k,2k+1,2k+2,2k+1,2k+2,2k+3}.
// - SetBones: 2 bone transpose 4x3 buang pad word,
//   emu_SkinSetMatrices(static,numNodes); numNodes 0
//   dan -3 tetap memanggil emu tanpa menulis (24 kata
//   stale sama dengan hasil transpose sebelumnya).
// - COccluder::NearCamera: posisi kamera matrix menang
//   atas transform, dist - max(length,width)/2 < 250
//   (tepat 250 -> false, width menang -> true), dimensi
//   negatif fmax, kamera NaN -> false, jauh -> false.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-16 sink wajib + 9 global di
// kedua DSO dan nama slot rev-nya belum terverifikasi
// tanpa run. Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <vector>

namespace wave70 {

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
    kManagerListHead = 0x2418,
    kCreatureNext = 0x08,
    kCreatureObject = 0x10,
    kCreatureId = 0x18,
    kCreatureLeader = 0x28,
    kPlaceableTranslate = 0x08,
    kPlaceableMat = 0x18,
    kMatrixTx = 0x30,
    kInfoStride = 0x30,
    kInfoMinSpacing = 0x10,
    kGenStride = 0x20,
    kGenUsed = 0x1D,
    kSkidStride = 0x158,
    kSkidId = 0x140,
    kSkidStatus = 0x156,
    kHierarchyNumNodes = 0x04,
};

struct Fixture {
    alignas(16) int32_t dateTime[8];
    alignas(16) unsigned char manager[0x2438];
    // 9 entri info: [0] guard id=-1, basis tabel = infos+0x30.
    alignas(16) unsigned char infos[9 * kInfoStride];
    alignas(16) unsigned char creatures[3][0x48];
    alignas(16) unsigned char objects[3][0x40];
    alignas(16) unsigned char matrices[3][0x50];
    alignas(16) unsigned char carArray[500 * kGenStride];
    uint8_t processCounter = 0;
    uint8_t generateCounter = 0;
    uint8_t cutscene = 0;
    alignas(16) unsigned char train[0x40];
    alignas(16) unsigned char fileObj[0x40];
    alignas(16) unsigned char hashBuf[512];
    alignas(16) char filename[0x40];
    alignas(16) unsigned char aSkidmarks[32 * kSkidStride];
    void* gpSkidTexVar = nullptr;
    alignas(16) uint16_t skidIndex[96];
    alignas(16) unsigned char texture[0x40];
    alignas(16) unsigned char other[0x40];
    alignas(16) unsigned char hierarchy[0x40];
    alignas(16) uint32_t boneMats[2][16];
    alignas(16) unsigned char camera[0x40];
    alignas(16) unsigned char camMatrix[0x50];
    alignas(16) unsigned char occluder[0x20];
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
        {reinterpret_cast<const unsigned char*>(F.dateTime),
         sizeof F.dateTime, "DATETIME"},
        {F.manager, sizeof F.manager, "MANAGER"},
        {F.infos, sizeof F.infos, "INFOS"},
        {F.creatures[0], sizeof F.creatures, "CREATURES"},
        {F.objects[0], sizeof F.objects, "OBJECTS"},
        {F.matrices[0], sizeof F.matrices, "MATRICES"},
        {F.carArray, sizeof F.carArray, "CARARRAY"},
        {F.train, sizeof F.train, "TRAIN"},
        {F.fileObj, sizeof F.fileObj, "FILE"},
        {F.hashBuf, sizeof F.hashBuf, "HASHBUF"},
        {reinterpret_cast<const unsigned char*>(F.filename),
         sizeof F.filename, "FILENAME"},
        {F.aSkidmarks, sizeof F.aSkidmarks, "ASKIDMARKS"},
        {reinterpret_cast<const unsigned char*>(F.skidIndex),
         sizeof F.skidIndex, "SKIDINDEX"},
        {F.texture, sizeof F.texture, "TEXTURE"},
        {F.other, sizeof F.other, "OTHER"},
        {F.hierarchy, sizeof F.hierarchy, "HIERARCHY"},
        {reinterpret_cast<const unsigned char*>(F.boneMats),
         sizeof F.boneMats, "BONEMATS"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.camMatrix, sizeof F.camMatrix, "CAMMATRIX"},
        {F.occluder, sizeof F.occluder, "OCCLUDER"},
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
    Queue clockRet;
    long long clockSec = 0;
    Queue localPick;  // 0=null, 1=tm ptr
    int32_t tm[9] = {};
    Queue trainPick;  // 0=null, 1=TRAIN
    Queue filePick;   // 0=null, 1=FILE
    Queue openRet;
    Queue fileSize;
    Queue mallocPick; // 0=null, 1=HASHBUF
    Queue readRet;
    Queue closeRet;
    std::string readData;
    Queue findSlot;
    Queue texturePick; // 0=null, 1=TEXTURE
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
int32_t rec_ClockGettime(int32_t clk, void* ts) {
    std::string mark;
    long long ret = qnext(g_pre.clockRet, 0, mark);
    if (ts) {
        wr<long long>(ts, 0, g_pre.clockSec);
        wr<long long>(ts, 8, 999);
    }
    out("clock_gettime(" + num(clk) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_LocaltimeR(long long* t, void* tm) {
    std::string mark;
    long long pick = qnext(g_pre.localPick, 1, mark);
    if (tm)
        for (int i = 0; i < 9; ++i)
            wr<int32_t>(tm, (size_t)i * 4, g_pre.tm[i]);
    void* ret = pick == 1 ? tm : nullptr;
    out("localtime_r(" + num(t ? *t : -1) + ")->" +
        (ret ? "TM" : "null") + mark);
    return ret;
}
void* rec_FindTrain(int32_t player) {
    std::string mark;
    long long pick = qnext(g_pre.trainPick, 0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].train : nullptr;
    out("FindPlayerTrain(" + num(player) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void rec_GenProcess(void* self) {
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(self);
    if (q >= F.carArray && q < F.carArray + sizeof F.carArray)
        out("CCarGenerator::Process(idx=" +
            num((long long)((q - F.carArray) / kGenStride)) + ")");
    else
        out("CCarGenerator::Process(" + tagPtr(self) + ")");
}
int32_t rec_FileOpen(int32_t area, void** file, const char* name,
                     int32_t access) {
    std::string mark;
    long long pick = qnext(g_pre.filePick, 1, mark);
    long long ret = qnext(g_pre.openRet, 0, mark);
    void* handle = pick == 1 ? (void*)g_fix[g_side].fileObj : nullptr;
    if (file) *file = handle;
    out("OS_FileOpen(" + num(area) + "," + (name ? name : "null") +
        "," + num(access) + ")->" + num(ret) + " file=" +
        tagPtr(handle) + mark);
    return (int32_t)ret;
}
int32_t rec_FileSize(void* file) {
    std::string mark;
    long long ret = qnext(g_pre.fileSize, 0, mark);
    out("OS_FileSize(" + tagPtr(file) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_Malloc(unsigned long long size) {
    std::string mark;
    long long pick = qnext(g_pre.mallocPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].hashBuf : nullptr;
    out("malloc(" + unum(size) + ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_FileRead(void* file, void* data, int32_t size) {
    std::string mark;
    long long ret = qnext(g_pre.readRet, 0, mark);
    if (data && !g_pre.readData.empty())
        std::memcpy(data, g_pre.readData.data(),
                    g_pre.readData.size());
    out("OS_FileRead(" + tagPtr(file) + "," + tagPtr(data) + "," +
        num(size) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_FileClose(void* file) {
    std::string mark;
    long long ret = qnext(g_pre.closeRet, 0, mark);
    out("OS_FileClose(" + tagPtr(file) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void rec_Free(void* p) { out("free(" + tagPtr(p) + ")"); }
void rec_PushTxd() { out("CTxdStore::PushCurrentTxd()"); }
int32_t rec_FindTxd(const char* name) {
    std::string mark;
    long long ret = qnext(g_pre.findSlot, 0, mark);
    out(std::string("CTxdStore::FindTxdSlot(") +
        (name ? name : "null") + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void rec_SetTxd(int32_t slot, const char* dbname) {
    out("CTxdStore::SetCurrentTxd(" + num(slot) + "," +
        (dbname ? dbname : "null") + ")");
}
void* rec_TextureRead(const char* name, const char* mask) {
    std::string mark;
    long long pick = qnext(g_pre.texturePick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].texture : nullptr;
    out(std::string("RwTextureRead(") + (name ? name : "null") +
        "," + (mask ? mask : "null") + ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_PopTxd() { out("CTxdStore::PopCurrentTxd()"); }
void rec_SkinSet(float* matrices, int32_t numBones) {
    std::string line =
        "emu_SkinSetMatrices(" +
        std::string(matrices ? "STATIC" : "null") + "," +
        num(numBones) + ") words=[";
    if (matrices) {
        // numBones>0: kata transpose bone itu; <=0: 24 kata
        // stale membuktikan tidak ada tulisan.
        int words = numBones > 0 ? numBones * 12 : 24;
        const uint32_t* w =
            reinterpret_cast<const uint32_t*>(matrices);
        for (int i = 0; i < words; ++i) {
            if (i) line += ",";
            line += unum(w[i]);
        }
    }
    line += "]";
    out(line);
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (int i = 0; i < 8; ++i) F.dateTime[i] = 111;
    // Tabel info: guard id=-1 spacing 2, id0=5, id1=20,
    // id2=10, sisanya 7.
    const float spacings[9] = {2.0f, 5.0f, 20.0f, 10.0f, 7.0f,
                               7.0f, 7.0f, 7.0f, 7.0f};
    for (int i = 0; i < 9; ++i)
        wr<float>(F.infos + i * kInfoStride, kInfoMinSpacing,
                  spacings[i]);
    wr<void*>(F.manager, kManagerListHead, nullptr);
    std::memset(F.carArray, 0, sizeof F.carArray);
    F.processCounter = 0;
    F.generateCounter = 0;
    F.cutscene = 0;
    std::strcpy(F.filename, "data.bin");
    for (int i = 0; i < 32; ++i) {
        unsigned char* slot = F.aSkidmarks + i * kSkidStride;
        wr<uint32_t>(slot, kSkidId, (uint32_t)(0x1000 + i));
        slot[kSkidStatus] = 2;
        slot[kSkidStatus + 1] = 1;
    }
    F.gpSkidTexVar = F.other;
    for (int i = 0; i < 96; ++i) F.skidIndex[i] = 0xBEEF;
    for (int b = 0; b < 2; ++b)
        for (int i = 0; i < 16; ++i)
            F.boneMats[b][i] = (uint32_t)((b + 1) * 100 + i);
    wr<int32_t>(F.hierarchy, kHierarchyNumNodes, 2);
    // Kamera: transform decoy jauh, tanpa matrix.
    wr<float>(F.camera, kPlaceableTranslate + 0, 10000.0f);
    wr<float>(F.camera, kPlaceableTranslate + 4, 0.0f);
    wr<float>(F.camera, kPlaceableTranslate + 8, 0.0f);
    wr<void*>(F.camera, kPlaceableMat, nullptr);
}

std::string dateState(int side) {
    Fixture& F = g_fix[side];
    std::string s = "date=[";
    for (int i = 0; i < 7; ++i) {
        if (i) s += ",";
        s += num(F.dateTime[i]);
    }
    return s + "]";
}
std::string carState(int side) {
    Fixture& F = g_fix[side];
    return "car(counter=" + num(F.processCounter) +
           ",generate=" + num(F.generateCounter) + ")";
}
std::string skidState(int side) {
    Fixture& F = g_fix[side];
    int statusBad = 0, idBad = 0, indexBad = 0;
    for (int i = 0; i < 32; ++i) {
        const unsigned char* slot = F.aSkidmarks + i * kSkidStride;
        if (slot[kSkidStatus] != 0 || slot[kSkidStatus + 1] != 0)
            ++statusBad;
        if (rd<uint32_t>(slot, kSkidId) != (uint32_t)(0x1000 + i))
            ++idBad;
    }
    for (int k = 0; k < 16; ++k) {
        const uint16_t want[6] = {
            (uint16_t)(2 * k),     (uint16_t)(2 * k + 1),
            (uint16_t)(2 * k + 2), (uint16_t)(2 * k + 1),
            (uint16_t)(2 * k + 2), (uint16_t)(2 * k + 3)};
        for (int j = 0; j < 6; ++j)
            if (F.skidIndex[k * 6 + j] != want[j]) ++indexBad;
    }
    return "skid(tex=" + tagPtr(F.gpSkidTexVar) +
           ",statusBad=" + num(statusBad) +
           ",idBad=" + num(idBad) +
           ",indexBad=" + num(indexBad) +
           ",idx0=" + num(F.skidIndex[0]) + "," +
           num(F.skidIndex[1]) + "," + num(F.skidIndex[2]) + "," +
           num(F.skidIndex[3]) + "," + num(F.skidIndex[4]) + "," +
           num(F.skidIndex[5]) +
           ",idx95=" + num(F.skidIndex[95]) + ")";
}

void seedCreature(int side, int idx, int id, int leaderIdx,
                  int objectIdx, int nextIdx) {
    Fixture& F = g_fix[side];
    unsigned char* c = F.creatures[idx];
    wr<void*>(c, kCreatureNext,
              nextIdx >= 0 ? (void*)F.creatures[nextIdx] : nullptr);
    wr<void*>(c, kCreatureObject,
              objectIdx >= 0 ? (void*)F.objects[objectIdx]
                             : nullptr);
    c[kCreatureId] = (uint8_t)id;
    wr<void*>(c, kCreatureLeader,
              leaderIdx >= 0 ? (void*)F.creatures[leaderIdx]
                             : nullptr);
}
void seedObjectPos(int side, int idx, bool useMat, float x, float y,
                   float z) {
    Fixture& F = g_fix[side];
    unsigned char* o = F.objects[idx];
    // Transform decoy jauh; posisi sah di matrix bila useMat.
    wr<float>(o, kPlaceableTranslate + 0, useMat ? 10000.0f : x);
    wr<float>(o, kPlaceableTranslate + 4, useMat ? 10000.0f : y);
    wr<float>(o, kPlaceableTranslate + 8, useMat ? 10000.0f : z);
    if (useMat) {
        wr<float>(F.matrices[idx], kMatrixTx + 0, x);
        wr<float>(F.matrices[idx], kMatrixTx + 4, y);
        wr<float>(F.matrices[idx], kMatrixTx + 8, z);
        wr<void*>(o, kPlaceableMat, F.matrices[idx]);
    } else {
        wr<void*>(o, kPlaceableMat, nullptr);
    }
}
void setUsed(int side, const std::vector<int>& idxs) {
    Fixture& F = g_fix[side];
    for (int i : idxs)
        F.carArray[i * kGenStride + kGenUsed] = 1;
}

// ------------------------------------------------- affinity harness
unsigned long affinityMask() {
    unsigned long buf[16] = {};
    long r = syscall(SYS_sched_getaffinity, 0, sizeof buf, buf);
    if (r < 0) return 0;
    return buf[0];
}
bool setAffinityMask(unsigned long mask) {
    return syscall(SYS_sched_setaffinity, 0, sizeof mask, &mask) ==
           0;
}
struct AffPlan {
    bool ok = false;
    int index = 0;
    unsigned long chosen = 0;
    int cpu = -1;
};
// Cari subset 2-4 bit dari mask awal + index yang loop
// badannya melewati reset bit-clear dan berakhir di cpu
// dalam subset (set-affinity pasti sah, hasil != subset).
AffPlan planAffinity(unsigned long saved) {
    std::vector<int> bits;
    for (int i = 0; i < 32 && bits.size() < 10; ++i)
        if (saved & (1UL << i)) bits.push_back(i);
    if (bits.size() < 2) return AffPlan{};
    for (int index = 1; index <= 32; ++index) {
        size_t subsets = (size_t)1 << bits.size();
        for (size_t s = 0; s < subsets; ++s) {
            unsigned long chosen = 0;
            int pop = 0;
            for (size_t i = 0; i < bits.size(); ++i)
                if (s & ((size_t)1 << i)) {
                    chosen |= 1UL << bits[i];
                    ++pop;
                }
            if (pop < 2 || pop > 4 || chosen == 1) continue;
            int cpu = -1, idx = index;
            bool reset = false, bad = false;
            do {
                if (cpu + 1 >= 31) { bad = true; break; }
                int bit = 1 << (cpu + 1);
                bool clear = (chosen & (unsigned long)bit) == 0;
                if (clear) reset = true;
                --idx;
                cpu = clear ? 1 : cpu + 1;
            } while (idx != 0);
            if (bad || !reset || cpu < 0 || cpu >= 32) continue;
            if (!(chosen & (1UL << cpu))) continue;
            if ((1UL << cpu) == chosen) continue;
            AffPlan p;
            p.ok = true;
            p.index = index;
            p.chosen = chosen;
            p.cpu = cpu;
            return p;
        }
    }
    return AffPlan{};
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

constexpr uint32_t kM_date = 1u << 0;
constexpr uint32_t kM_canAdd = 1u << 1;
constexpr uint32_t kM_affinity = 1u << 2;
constexpr uint32_t kM_cargen = 1u << 3;
constexpr uint32_t kM_hash = 1u << 4;
constexpr uint32_t kM_skid = 1u << 5;
constexpr uint32_t kM_bones = 1u << 6;
constexpr uint32_t kM_near = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"clock_gettime", reinterpret_cast<void*>(&rec_ClockGettime),
     kM_date},
    {"localtime_r", reinterpret_cast<void*>(&rec_LocaltimeR),
     kM_date},
    {"_Z15FindPlayerTraini",
     reinterpret_cast<void*>(&rec_FindTrain), kM_cargen},
    {"_ZN13CCarGenerator7ProcessEv",
     reinterpret_cast<void*>(&rec_GenProcess), kM_cargen},
    {"_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType",
     reinterpret_cast<void*>(&rec_FileOpen), kM_hash},
    {"_Z11OS_FileSizePv", reinterpret_cast<void*>(&rec_FileSize),
     kM_hash},
    {"malloc", reinterpret_cast<void*>(&rec_Malloc), kM_hash},
    {"_Z11OS_FileReadPvS_i",
     reinterpret_cast<void*>(&rec_FileRead), kM_hash},
    {"_Z12OS_FileClosePv", reinterpret_cast<void*>(&rec_FileClose),
     kM_hash},
    {"free", reinterpret_cast<void*>(&rec_Free), kM_hash},
    {"_ZN9CTxdStore14PushCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PushTxd), kM_skid},
    {"_ZN9CTxdStore11FindTxdSlotEPKc",
     reinterpret_cast<void*>(&rec_FindTxd), kM_skid},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
     reinterpret_cast<void*>(&rec_SetTxd), kM_skid},
    {"_Z13RwTextureReadPKcS0_",
     reinterpret_cast<void*>(&rec_TextureRead), kM_skid},
    {"_ZN9CTxdStore13PopCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PopTxd), kM_skid},
    {"_Z19emu_SkinSetMatricesPfi",
     reinterpret_cast<void*>(&rec_SkinSet), kM_bones},
};

struct Vec3 {
    float x, y, z;
};
using DateFn = void (*)(void*);
using CanAddFn = uint8_t (*)(void*, int32_t, Vec3);
using AffinityFn = void (*)(const char*, int32_t);
using VoidFn = void (*)();
using HashFn = uint32_t (*)(const char*);
using BonesFn = void (*)(void*, void*);
using NearFn = uint8_t (*)(void*);
struct Fns {
    DateFn date[2];
    CanAddFn canAdd[2];
    AffinityFn affinity[2];
    VoidFn cargen[2];
    HashFn hash[2];
    VoidFn skid[2];
    BonesFn bones[2];
    NearFn nearCam[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_Z14OS_GetDateTimeP8DateTime", f.date[0],
                f.date[1]) ||
        !c.pair("_ZN22WaterCreatureManager_c24CanAddWaterCreatureAtPosEi7CVector",
                f.canAdd[0], f.canAdd[1]) ||
        !c.pair("_Z29AND_CurrentThreadAffinityMaskPKci",
                f.affinity[0], f.affinity[1]) ||
        !c.pair("_ZN17CTheCarGenerators7ProcessEv", f.cargen[0],
                f.cargen[1]) ||
        !c.pair("_Z8HashFilePKc", f.hash[0], f.hash[1]) ||
        !c.pair("_ZN10CSkidmarks4InitEv", f.skid[0], f.skid[1]) ||
        !c.pair("_ZL8SetBonesPK16RpHAnimHierarchyPK11RwMatrixTag",
                f.bones[0], f.bones[1]) ||
        !c.pair("_ZN9COccluder10NearCameraEv", f.nearCam[0],
                f.nearCam[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.date[side]);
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
                    (std::string("w70 slot GOT ") +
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
            {"_ZN22WaterCreatureManager_c21ms_waterCreatureInfosE",
             (void*)(g_fix[side].infos + kInfoStride), kM_canAdd},
            {"_ZN17CTheCarGenerators17CarGeneratorArrayE",
             (void*)g_fix[side].carArray, kM_cargen},
            {"_ZN17CTheCarGenerators14ProcessCounterE",
             (void*)&g_fix[side].processCounter, kM_cargen},
            {"_ZN17CTheCarGenerators34GenerateEvenIfPlayerIsCloseCounterE",
             (void*)&g_fix[side].generateCounter, kM_cargen},
            {"_ZN12CCutsceneMgr21ms_cutsceneProcessingE",
             (void*)&g_fix[side].cutscene, kM_cargen},
            {"_ZN10CSkidmarks10aSkidmarksE",
             (void*)g_fix[side].aSkidmarks, kM_skid},
            {"_ZL9gpSkidTex", (void*)&g_fix[side].gpSkidTexVar,
             kM_skid},
            {"_ZL17SkidmarkIndexList",
             (void*)g_fix[side].skidIndex, kM_skid},
            {"TheCamera", (void*)g_fix[side].camera, kM_near},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w70 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w70 GOT patch sink+global sisa-kecil");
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

} // namespace wave70

// ------------------------------------------------------------- cases
DT_TEST(wave70, w70_datetime, "_Z14OS_GetDateTimeP8DateTime") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_date)) return;
    script(c,
           {"clock_gettime(0)->-1", "localtime_r(1700000000)->TM",
            "date=[12,31,2023,23,59,250,2]"},
           {"BADPTR", "date=[111"},
           "w70 datetime field offset field24 return diabaikan",
           [&](int side) {
               g_pre.clockSec = 1700000000LL;
               g_pre.clockRet.set({-1});
               g_pre.localPick.set({1});
               // tm: sec,min,hour,mday,mon,year,wday,yday,isdst
               const int32_t tmv[9] = {250, 59, 23, 31, 11,
                                       123, 0, 364, 1};
               std::memcpy(g_pre.tm, tmv, sizeof tmv);
               f.date[side](g_fix[side].dateTime);
               out(dateState(side));
           });
    script(c,
           {"clock_gettime(0)->0", "localtime_r(-5)->null",
            "date=[0,1,1899,0,0,-150,-1]"},
           {"BADPTR"},
           "w70 datetime localtime null tetap dibaca trunc negatif",
           [&](int side) {
               g_pre.clockSec = -5;
               g_pre.clockRet.set({0});
               g_pre.localPick.set({0});
               const int32_t tmv[9] = {-150, 0, 0, 1, -1,
                                       -1, 0, 0, 0};
               std::memcpy(g_pre.tm, tmv, sizeof tmv);
               f.date[side](g_fix[side].dateTime);
               out(dateState(side));
           });
}

DT_TEST(wave70, w70_can_add,
        "_ZN22WaterCreatureManager_c24CanAddWaterCreatureAtPosEi7CVector") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_canAdd)) return;
    script(c, {"ret=1"}, {"ret=0"},
           "w70 canadd list kosong",
           [&](int side) {
               out("ret=" + num(f.canAdd[side](
                                g_fix[side].manager, 2,
                                Vec3{0.0f, 0.0f, 999.0f})));
           });
    script(c, {"ret=0"}, {"ret=1", "BADPTR"},
           "w70 canadd skip id leader lalu tolak dalam spacing",
           [&](int side) {
               Fixture& F = g_fix[side];
               // c0 id beda object null, c1 leader object null,
               // c2 leader sama-id posisi matrix (3,4).
               seedCreature(side, 0, 3, -1, -1, 1);
               seedCreature(side, 1, 2, 0, -1, 2);
               seedCreature(side, 2, 2, -1, 2, -1);
               seedObjectPos(side, 2, true, 3.0f, 4.0f, 100.0f);
               wr<void*>(F.manager, kManagerListHead,
                         F.creatures[0]);
               out("ret=" + num(f.canAdd[side](
                                F.manager, 2,
                                Vec3{0.0f, 0.0f, -100.0f})));
           });
    script(c, {"ret=1", "ret2=0", "ret3=1", "ret4=1"}, {},
           "w70 canadd batas spacing guard id negatif nan",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCreature(side, 0, 2, -1, 0, -1);
               seedObjectPos(side, 0, false, 6.0f, 8.0f, 0.0f);
               wr<void*>(F.manager, kManagerListHead,
                         F.creatures[0]);
               // Tepat 10 dari (0,0): 100<100 salah.
               out("ret=" + num(f.canAdd[side](
                                F.manager, 2, Vec3{0, 0, 0})));
               // Sedikit di dalam.
               out("ret2=" + num(f.canAdd[side](
                                 F.manager, 2,
                                 Vec3{0.1f, 0.0f, 0.0f})));
               // id=-1 spacing guard 2, creature id -1 (255)
               // di (3,0) dari pos (0,0): 9<4 salah; spacing
               // id2=10 akan menolak.
               seedCreature(side, 0, -1, -1, 0, -1);
               seedObjectPos(side, 0, false, 3.0f, 0.0f, 0.0f);
               out("ret3=" + num(f.canAdd[side](
                                 F.manager, -1, Vec3{0, 0, 0})));
               // NaN tidak pernah < spacing^2.
               seedCreature(side, 0, 2, -1, 0, -1);
               seedObjectPos(side, 0, false, 0.0f, 0.0f, 0.0f);
               float nan = std::nanf("");
               out("ret4=" + num(f.canAdd[side](
                                 F.manager, 2,
                                 Vec3{nan, 0.0f, 0.0f})));
           });
}

DT_TEST(wave70, w70_affinity,
        "_Z29AND_CurrentThreadAffinityMaskPKci") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_affinity)) return;
    script(c,
           {"affinity plan=1", "affinity finalSingle=1",
            "affinity restore=1"},
           {"affinity plan=0", "finalSingle=0", "restore=0"},
           "w70 affinity reset loop set cpu simulasi pulih",
           [&](int side) {
               unsigned long saved = affinityMask();
               AffPlan plan = planAffinity(saved);
               out("affinity plan=" + num(plan.ok ? 1 : 0));
               if (!plan.ok) return;
               bool setOk = setAffinityMask(plan.chosen);
               f.affinity[side]("thread-name-ignored", plan.index);
               unsigned long finalMask = affinityMask();
               bool restoreOk = setAffinityMask(saved) &&
                                affinityMask() == saved;
               out("affinity setSubset=" + num(setOk ? 1 : 0));
               out("affinity finalSingle=" +
                   num(finalMask == (1UL << plan.cpu) ? 1 : 0));
               out("affinity restore=" + num(restoreOk ? 1 : 0));
           });
    script(c,
           {"affinity mask1 checked=1", "affinity restore=1"},
           {"checked=0", "restore=0"},
           "w70 affinity mask satu early return bila cpu0 ada",
           [&](int side) {
               unsigned long saved = affinityMask();
               bool available = (saved & 1UL) != 0;
               bool checked = true;
               bool restoreOk = true;
               if (available) {
                   setAffinityMask(1UL);
                   // Index 0 hanya aman bila early-return
                   // mask==1 mendahului loop.
                   f.affinity[side](nullptr, 0);
                   checked = affinityMask() == 1UL;
                   restoreOk = setAffinityMask(saved) &&
                               affinityMask() == saved;
               }
               out("affinity mask1 available=" +
                   num(available ? 1 : 0));
               out("affinity mask1 checked=" +
                   num(checked ? 1 : 0));
               out("affinity restore=" + num(restoreOk ? 1 : 0));
           });
}

DT_TEST(wave70, w70_cargen, "_ZN17CTheCarGenerators7ProcessEv") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_cargen)) return;
    script(c,
           {"FindPlayerTrain(-1)->TRAIN",
            "car(counter=3,generate=2)"},
           {"CCarGenerator::Process"},
           "w70 cargen train early counter utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.processCounter = 3;
               F.generateCounter = 2;
               setUsed(side, {1, 5});
               g_pre.trainPick.set({1});
               f.cargen[side]();
               out(carState(side));
           });
    script(c,
           {"FindPlayerTrain(-1)->null",
            "car(counter=3,generate=2)"},
           {"CCarGenerator::Process"},
           "w70 cargen cutscene early counter utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.processCounter = 3;
               F.generateCounter = 2;
               F.cutscene = 1;
               setUsed(side, {1, 5});
               g_pre.trainPick.set({0});
               f.cargen[side]();
               out(carState(side));
           });
    script(c,
           {"CCarGenerator::Process(idx=0)",
            "CCarGenerator::Process(idx=4)",
            "CCarGenerator::Process(idx=496)",
            "car(counter=0,generate=1)"},
           {"idx=1", "idx=497", "idx=499"},
           "w70 cargen counter nol stride empat",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.processCounter = 0;
               F.generateCounter = 2;
               setUsed(side, {0, 1, 4, 496, 497, 499});
               g_pre.trainPick.set({0});
               f.cargen[side]();
               out(carState(side));
           });
    script(c,
           {"CCarGenerator::Process(idx=1)",
            "CCarGenerator::Process(idx=5)",
            "CCarGenerator::Process(idx=493)",
            "CCarGenerator::Process(idx=497)",
            "car(counter=1,generate=0)"},
           {"idx=0", "idx=4"},
           "w70 cargen counter tiga jadi satu generate berhenti",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.processCounter = 3;
               F.generateCounter = 0;
               setUsed(side, {0, 1, 4, 5, 493, 497});
               g_pre.trainPick.set({0});
               f.cargen[side]();
               out(carState(side));
           });
    script(c,
           {"CCarGenerator::Process(idx=5)",
            "CCarGenerator::Process(idx=497)",
            "car(counter=5,generate=0)",
            "CCarGenerator::Process(idx=250)",
            "CCarGenerator::Process(idx=498)",
            "car(counter=250,generate=0)"},
           {"idx=0", "idx=1"},
           "w70 cargen counter save besar tetap quirk",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.processCounter = 5;
               F.generateCounter = 1;
               setUsed(side, {0, 1, 5, 497});
               g_pre.trainPick.set({0});
               f.cargen[side]();
               out(carState(side));
               std::memset(F.carArray, 0, sizeof F.carArray);
               F.processCounter = 250;
               F.generateCounter = 0;
               setUsed(side, {250, 498, 499});
               g_pre.trainPick.set({0});
               f.cargen[side]();
               out(carState(side));
           });
}

DT_TEST(wave70, w70_hash_file, "_Z8HashFilePKc") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_hash)) return;
    script(c,
           {"OS_FileOpen(0,data.bin,0)->-9 file=FILE",
            "OS_FileSize(FILE)->5", "malloc(5)->HASHBUF",
            "OS_FileRead(FILE,HASHBUF,5)->-7",
            "OS_FileClose(FILE)->-3", "free(HASHBUF)",
            "hash=82017357"},
           {"BADPTR"},
           "w70 hashfile urutan close sebelum hash hasil diabaikan",
           [&](int side) {
               g_pre.filePick.set({1});
               g_pre.openRet.set({-9});
               g_pre.fileSize.set({5});
               g_pre.mallocPick.set({1});
               g_pre.readRet.set({-7});
               g_pre.closeRet.set({-3});
               g_pre.readData = "ABCDE";
               out("hash=" + unum(f.hash[side](
                                  g_fix[side].filename)));
           });
    script(c,
           {"OS_FileOpen(0,data.bin,0)->0 file=null",
            "OS_FileSize(null)->3", "malloc(3)->HASHBUF",
            "OS_FileRead(null,HASHBUF,3)->0",
            "OS_FileClose(null)->0", "hash=139007"},
           {"BADPTR"},
           "w70 hashfile open gagal handle null tetap dipakai",
           [&](int side) {
               g_pre.filePick.set({0});
               g_pre.openRet.set({0});
               g_pre.fileSize.set({3});
               g_pre.mallocPick.set({1});
               g_pre.readData = "xyz";
               out("hash=" + unum(f.hash[side](
                                  g_fix[side].filename)));
           });
    script(c,
           {"OS_FileSize(FILE)->0", "malloc(0)->null",
            "OS_FileRead(FILE,null,0)->0", "free(null)",
            "hash=0"},
           {"BADPTR"},
           "w70 hashfile kosong malloc null hash nol",
           [&](int side) {
               g_pre.filePick.set({1});
               g_pre.fileSize.set({0});
               g_pre.mallocPick.set({0});
               out("hash=" + unum(f.hash[side](
                                  g_fix[side].filename)));
           });
}

DT_TEST(wave70, w70_skid_init, "_ZN10CSkidmarks4InitEv") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_skid)) return;
    script(c,
           {"CTxdStore::PushCurrentTxd()",
            "CTxdStore::FindTxdSlot(particle)->7",
            "CTxdStore::SetCurrentTxd(7,null)",
            "RwTextureRead(particleskid,null)->TEXTURE",
            "CTxdStore::PopCurrentTxd()",
            "skid(tex=TEXTURE,statusBad=0,idBad=0,indexBad=0,"
            "idx0=0,1,2,1,2,3,idx95=33)"},
           {"BADPTR", "tex=OTHER"},
           "w70 skid init txd texture clear index list",
           [&](int side) {
               g_pre.findSlot.set({7});
               g_pre.texturePick.set({1});
               f.skid[side]();
               out(skidState(side));
           });
    script(c,
           {"CTxdStore::FindTxdSlot(particle)->-1",
            "CTxdStore::SetCurrentTxd(-1,null)",
            "RwTextureRead(particleskid,null)->null",
            "skid(tex=null,statusBad=0,idBad=0,indexBad=0,"
            "idx0=0,1,2,1,2,3,idx95=33)"},
           {"BADPTR", "tex=TEXTURE"},
           "w70 skid init slot negatif texture null tetap clear",
           [&](int side) {
               g_pre.findSlot.set({-1});
               g_pre.texturePick.set({0});
               f.skid[side]();
               out(skidState(side));
           });
}

DT_TEST(wave70, w70_set_bones,
        "_ZL8SetBonesPK16RpHAnimHierarchyPK11RwMatrixTag") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_bones)) return;
    script(c,
           {"emu_SkinSetMatrices(STATIC,2) words=[100,104,108,"
            "112,101,105,109,113,102,106,110,114,200,204,208,"
            "212,201,205,209,213,202,206,210,214]"},
           {"103", "203", "BADPTR"},
           "w70 setbones transpose dua bone buang pad",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.hierarchy, kHierarchyNumNodes, 2);
               f.bones[side](F.hierarchy, F.boneMats);
           });
    script(c,
           {"emu_SkinSetMatrices(STATIC,0) words=[100,104,108,"
            "112,101,105,109,113,102,106,110,114,200,204,208,"
            "212,201,205,209,213,202,206,210,214]",
            "emu_SkinSetMatrices(STATIC,-3) words=[100,104,108,"
            "112,101,105,109,113,102,106,110,114,200,204,208,"
            "212,201,205,209,213,202,206,210,214]"},
           {"BADPTR"},
           "w70 setbones nol negatif emu tetap stale utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.hierarchy, kHierarchyNumNodes, 0);
               f.bones[side](F.hierarchy, F.boneMats);
               wr<int32_t>(F.hierarchy, kHierarchyNumNodes, -3);
               f.bones[side](F.hierarchy, F.boneMats);
           });
}

DT_TEST(wave70, w70_near_camera, "_ZN9COccluder10NearCameraEv") {
    using namespace wave70;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_near)) return;
    auto seedOcc = [](int side, int16_t cx, int16_t cy, int16_t cz,
                      int16_t len, int16_t wid) {
        unsigned char* o = g_fix[side].occluder;
        wr<int16_t>(o, 0x00, cx);
        wr<int16_t>(o, 0x02, cy);
        wr<int16_t>(o, 0x04, cz);
        wr<int16_t>(o, 0x06, len);
        wr<int16_t>(o, 0x08, wid);
    };
    script(c, {"ret=1", "ret2=0", "ret3=1"}, {},
           "w70 nearcamera matrix menang batas tepat width menang",
           [&](int side) {
               Fixture& F = g_fix[side];
               // Kamera matrix (0,0,0), transform decoy jauh.
               wr<float>(F.camMatrix, kMatrixTx + 0, 0.0f);
               wr<float>(F.camMatrix, kMatrixTx + 4, 0.0f);
               wr<float>(F.camMatrix, kMatrixTx + 8, 0.0f);
               wr<void*>(F.camera, kPlaceableMat, F.camMatrix);
               // Centre 100, maxDim 100: 100-50<250.
               seedOcc(side, 400, 0, 0, 400, 200);
               out("ret=" + num(f.nearCam[side](F.occluder)));
               // Centre 300, maxDim 100: tepat 250 -> false.
               seedOcc(side, 1200, 0, 0, 400, 200);
               out("ret2=" + num(f.nearCam[side](F.occluder)));
               // Width 200 menang: 300-100<250.
               seedOcc(side, 1200, 0, 0, 400, 800);
               out("ret3=" + num(f.nearCam[side](F.occluder)));
           });
    script(c, {"ret=1", "ret2=0", "ret3=0"}, {},
           "w70 nearcamera dimensi negatif nan jauh",
           [&](int side) {
               Fixture& F = g_fix[side];
               // Kamera transform (0,0,0) tanpa matrix.
               wr<float>(F.camera, kPlaceableTranslate + 0, 0.0f);
               wr<float>(F.camera, kPlaceableTranslate + 4, 0.0f);
               wr<float>(F.camera, kPlaceableTranslate + 8, 0.0f);
               wr<void*>(F.camera, kPlaceableMat, nullptr);
               // fmax(-100,-50)=-50: 0-(-25)<250.
               seedOcc(side, 0, 0, 0, -400, -200);
               out("ret=" + num(f.nearCam[side](F.occluder)));
               wr<float>(F.camera, kPlaceableTranslate + 0,
                         std::nanf(""));
               seedOcc(side, 0, 0, 0, 400, 200);
               out("ret2=" + num(f.nearCam[side](F.occluder)));
               wr<float>(F.camera, kPlaceableTranslate + 0, 0.0f);
               seedOcc(side, -16000, 0, 0, 400, 200);
               out("ret3=" + num(f.nearCam[side](F.occluder)));
           });
}
