// Differential A/B wave 51: upgrade parsial gelombang 21 --
// cluster Core/Game.cpp (15 simbol sisa TU itu: 12 CGame +
// MoveColModelMemory/MoveGeometryMemory/TidyUpModelInfo2).
// HEAD d1c0235 (wave50), verified 12.636/18.265.
//
// Asal parsial: proposals/coremath/g08-cwanted.md memberi
// CGame 4 langsung (sudah diklaim gelombang sebelumnya) +
// 3 parsial (TidyUpMemory/ProcessTidyUpMemory/
// DrasticTidyUpMemory: pool kosong, indeks file-lokal,
// streaming hidup) + 15 tidak-bisa (orkestrasi Init/
// Shutdown/Process global: RW/file/script/audio hidup,
// destruktif, pointer global tak ter-seed identik), dan
// helper Move* di source/game/Core/GameFree.cpp belum
// punya adapter. Alasan-alasan itu gugur dengan perekam
// GOT pola wave37-50: 328 sink diganti perekam preset/
// queue lewat slot GOT di kedua DSO (slot rev
// "rev_<mangled>", fallback nama polos, keduanya dipatch
// bila dua-duanya ada; semua slot bernama sama dipatch),
// dan 58 global data dialihkan lewat slot GOT-nya ke
// storage fabrikasi per sisi (manager/camera/paths/text/
// menu/scene/players/pool/texDb/settings/zones/anims/
// modelInfoPtrs + skalar timer/cutscene/density/dll).
// Setup per case hanya mematch sink/global mask case itu
// (termasuk badan bersarang di bawah), jadi slot yang
// hilang hanya menggagalkan case terkait, bukan seluruh
// file. Tidak ada file/RW/script/audio/streaming hidup:
// semua yang disentuh badan adalah log perekam + storage
// fabrikasi. Panggilan self TIDAK dipatch: Init1/Init2/
// Init3 dari Initialise, ReInitGameObjectVariables +
// ShutDownForRestart dari InitialiseWhenRestarting,
// TidyUpMemory dari ShutDownForRestart/DrasticTidyUp
// Memory, dan TidyUpModelInfo2 (→MoveGeometryMemory→
// MoveMem ter-inline) dari TidyUpMemory/ProcessTidyUp
// Memory menjalankan badan aslinya di kedua sisi di atas
// sink perekam yang sama; simbol-simbol itu diklaim
// case-nya sendiri yang memanggilnya literal (Init1/2/3
// sudah diklaim gelombang sebelumnya). libc
// memset/memmove/strcmp/strcpy TIDAK dipatch: libc yang
// sama jalan di kedua sisi (ZonesVisited, geser array
// texDb, nama script cprace/heist4, aDatFile).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CWorld_Remove preset boleh mengosongkan slot ped
// Players, GenericLoad menulis bool loadFailed preset,
// CRGBA ctor menulis 4 byte warna, GetPad/AddTxdSlot/
// FindTxdSlot/timer/predikat Init/IsPlayerOnAMission
// preset queue, CMemoryMgr::MoveMemory preset identitas/
// pindah-ke-arena-fabrikasi (menyalin 0x100 byte, delta
// rebase teramati sebagai tag arena)/null (quirk MoveMem),
// GetLinkPtr model setia align8(plane+nTri*0x14),
// AsAtomicModelInfoPtr lewat vtable fabrikasi slot 2
// preset self/null, deleting-dtor ped lewat vtable
// fabrikasi slot 1. Perilaku di seberang sink bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Statik file-lokal (Process: bCpraceActive/bHeist4
// Active/eOldMode; ProcessTidyUpMemory: animIndex/
// buildingIndex/dummyIndex; Drastic: bInside;
// gNumMemMoved yang tak pernah dibaca) tidak bisa
// di-seed lewat GOT: case-nya menjalankan skrip orig+rev
// berpasangan dalam urutan tetap dari keadaan muat
// (fork per case), jadi statik kedua sisi berevolusi
// identik dan transisi eOldMode/cprace/heist4 serta
// indeks scan/wrap benar-benar teramati, bukan di-reset
// diam-diam. Re-entrancy Drastic dibuktikan perekam
// LoadAllRequestedModels yang memanggil Drastic lagi di
// tengah (bInside harus membuat panggilan dalam no-op).
// Satu pengecualian slot wajib: 6 statik CGame sendiri
// (bMissionPackGame/currLevel/currArea/aDatFile/
// m_pWorkingMatrix1/2, terdefinisi se-TU dengan
// pemanggilnya) boleh terakses langsung tanpa slot GOT;
// slotnya opsional -- bila ada dipatch ke fabrikasi dan
// nilainya ikut state terbanding, bila tidak ada di
// kedua sisi tulisannya tak teramati (state mencetak
// gameStatics=unpatched) dan klaim bertumpu pada log
// sink + state lain; bila hanya satu sisi yang punya
// slot, state kedua sisi beda dan case gagal jujur.
//
// Ditolak: seluruh daftar hindari wave39-50 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL, NvAPK, RQ, CdStream,
// EmuRenderTarget, OAL, InteriorShop/BreakObject/clouds/
// fluff, Rs*, baintogl, ImplShader, RQES2, CGlass/
// C3dMarkers/CMirrors, im3dpipe, callback Vehicle/
// ClumpModelInfo, CustomBuilding, RwRenderState,
// OpenGLLights, CShadowCamera, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping,
// Building/Dummy D0, CRope, CCollision, CAEPedSpeech,
// Interior_c, CPlayerInfo, Fire/Projectile/Coronas/
// InteriorOffice (sebagai cluster; di sini sebagian
// hanya sink perekam bernama). Pembanding non-hindari
// wave50 dinilai ulang: Events.cpp 12 simbol/6.676 byte
// berisi 5 D0 trap 4-byte sehingga hanya 7 badan nyata
// (di bawah batas cluster 8) + anim ped 2.408/1.216
// byte; Main.cpp 21/6.944 render/RW-frame/RsEvent;
// InteriorGroup_c 15/7.628 dengan SetupPaths 3.204 byte
// + ped/interior hidup. Game.cpp 15/4.896 adalah yang
// termurah dan satu-satunya orkestrasi murni yang semua
// sink-nya bernama; TU lebih kecil byte-nya (HandObject
// 5, PedModelInfo 6, ClumpLoad 5, Roadsign 5, skeleton
// 20, MobileMenu D0 6) di bawah batas sendirian dan
// badannya skin/clump/stream/texture RW, bukan
// orkestrasi bernama, jadi gabungannya lebih mahal dan
// rapuh per simbol daripada cluster ini.
//
// Klaim file ini: 15 simbol, 15 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.829 baris; sesudah file ini
// 1.814 baris), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w51_once            InitialiseOnceBeforeRW 0x4D592C
//   w51_shutdown_rw     ShutdownRenderWare 0x4D595C
//   w51_final_shutdown  FinalShutdown 0x4D5A38
//   w51_initialise      CGame::Initialise 0x4D5A70
//   w51_shutdown        CGame::Shutdown 0x4D5B00
//   w51_reinit          ReInitGameObjectVariables
//                       0x4D5CF0
//   w51_shutdown_restart ShutDownForRestart 0x4D5EF4
//   w51_tidy_up         TidyUpMemory 0x4D601C
//   w51_init_restarting InitialiseWhenRestarting
//                       0x4D6108
//   w51_process         CGame::Process 0x4D62D4
//   w51_move_col        MoveColModelMemory 0x4D6790
//   w51_move_geom       MoveGeometryMemory 0x4D6990
//   w51_tidy_model      TidyUpModelInfo2 0x4D6A08
//   w51_drastic         DrasticTidyUpMemory 0x4D6AF4
//   w51_process_tidy    ProcessTidyUpMemory 0x4D6B40
//
// Cakupan cabang:
// - Once/Final: urutan sink penuh persis + ret.
// - ShutdownRW: texDb count 0 dan 3 (unload depan +
//   geser array tiap putaran), scene world/camera null.
// - Initialise: Init1/2/3 asli; PlantMgr/Roadsign/
//   CarPlate Init gagal (Init1/2 berhenti dini, argumen
//   Initialise tetap lanjut), skipFirstMissionSave=1
//   teramati di CTheScripts_Process, LoadLevel x2.
// - Shutdown: ped null; ped ada + Remove mengosongkan
//   slot (tanpa deleting-dtor); dua ped + Remove tidak
//   mengosongkan (deleting-dtor slot 1 x2); CarFX
//   Shutdown dua kali (quirk), strike/attractor reset.
// - ReInit: gMobileMenu load-flag 0 (cranes/test-script/
//   camera/train) vs 1 (absen); currArea/LOD/FOV/clock/
//   pad clear persis.
// - ShutDownForRestart: ZonesVisited 100 byte nol (byte
//   ke-100 awet), TidyUpMemory asli atas pool hidup,
//   forceVehicleLightsOff reset.
// - TidyUpMemory: pool building/dummy urutan mundur,
//   flag bebas + RwObject null dilewati, AsAtomic null
//   pada entitas pertama, pool kosong; Suspend/Resume.
// - InitWhenRestarting: load-flag 0; flag 1 + loading
//   screen aktif + GenericLoad sukses; flag 1 + loading
//   scene + GenericLoad gagal loadFailed (MessageScreen
//   FES_LOC x50, fade, ShutDownForRestart+ReInit asli,
//   ms_bFailed→LoadFailed); flag 1 tanpa display/pump +
//   gagal FED_LFL tanpa LoadFailed.
// - Process: pause (code/user, kamera ekstra gate
//   gMobileMenu), streaming cepat/lambat (Population
//   sekali/dua kali/tidak, GenerateRandomCars dari
//   waktu streaming sesudah populasi), settings[4],
//   density mode 0/1/2/3 + transisi eOldMode, misi
//   cprace→heist4 (flag tak dibersihkan antar-misi),
//   cutscene running/processing, skip-frame, interesting
//   events gate, posisi kamera RwCamera vs transform.
// - MoveCol: data null; multi-alloc identitas/pindah
//   stop-di-tengah/semua pindah stop=false (ret false
//   quirk)/plane saja/array null/MoveMemory null quirk;
//   single-alloc identitas/pindah stop=true (link plane
//   ditulis, tanpa MoveMem plane)/pindah stop=false
//   plane ikut pindah/inner null + plane null (tanpa
//   GetLinkPtr).
// - MoveGeom: identitas→null, pindah (rebase triangles/
//   preLit/texCoords[0..1] saja, texCoords[2..7] awet
//   quirk, morphTarget parentGeom), null+identitas.
// - TidyModel: AsAtomic null, numRefs>1, identitas,
//   pindah geometry sama (dua atomic diperbarui),
//   pindah geometry beda (entity basi quirk).
// - Drastic: arg diabaikan, re-entrant no-op terbukti,
//   TidyUpMemory asli di dalamnya.
// - ProcessTidy: 10 ronde/pool cap, indeks scan lanjut
//   antar-panggilan, scan sia-sia 1001 entitas (indeks
//   maju melewati entitas terbuang), animIndex maju
//   0x28 per panggilan.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan/akses langsung / nama slot
// rev beda dari dua kandidat), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti state-akhir
// saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-328 sink + 52 global wajib di
// kedua DSO dan nama slot rev-nya belum terverifikasi
// tanpa run. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py. Case yang
// lulus menaikkan tepat simbol daftarnya; tidak ada yang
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

namespace wave51 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", u);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string hashBytes(const void* p, size_t n) {
    const auto* b = static_cast<const unsigned char*>(p);
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= b[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", (unsigned long long)h);
    return buf;
}

struct Pool {
    void* objects;
    int8_t* flags;
    int32_t count;
    int32_t pad;
};

struct Fixture {
    alignas(16) unsigned char camera[0x1000];
    alignas(16) unsigned char paths[0x100];
    alignas(16) unsigned char text[0x100];
    alignas(16) unsigned char frontEnd[0x100];
    alignas(16) unsigned char audioEng[0x100];
    alignas(16) unsigned char mobileMenu[0x100];
    alignas(16) unsigned char scene[0x40];
    alignas(16) unsigned char players[2 * 0x1D8];
    alignas(16) unsigned char breakMan[0x100];
    alignas(16) unsigned char interiorMan[0x100];
    alignas(16) unsigned char procObjMan[0x100];
    alignas(16) unsigned char waterMan[0x100];
    alignas(16) unsigned char fx[0x100];
    alignas(16) unsigned char boneMan[0x100];
    alignas(16) unsigned char ikMan[0x100];
    alignas(16) unsigned char shadowMan[0x100];
    alignas(16) unsigned char fireMan[0x100];
    alignas(16) unsigned char loadMonitor[0x100];
    alignas(16) unsigned char interesting[0x200];
    alignas(16) unsigned char coverList[0x100];
    alignas(16) unsigned char strikeData[0x40];
    alignas(16) unsigned char strikeModel[0x40];
    alignas(16) unsigned char pedAttractor[0x40];
    alignas(16) unsigned char texDb[0x40];
    void* dbArray[8];
    alignas(16) unsigned char dbs[8][0x40];
    int32_t settings[64];
    uint8_t zones[128];
    alignas(16) unsigned char anims[0x4000];
    void* modelPtrs[64];
    alignas(16) unsigned char modelInfos[32][0x80];
    void* modelVtable[4];
    alignas(16) unsigned char modelAtomic[0xA8];
    alignas(16) unsigned char entityAtomic[0xA8];
    alignas(16) unsigned char geometry[0x400];
    alignas(16) unsigned char morph[0x40];
    alignas(16) unsigned char moved[8][0x400];
    alignas(16) unsigned char colModel[0x38];
    alignas(16) unsigned char colData[0x400];
    alignas(16) unsigned char pads[2][0x100];
    alignas(16) unsigned char peds[2][0x100];
    void* pedVtable[4];
    alignas(16) unsigned char rwCam[0x100];
    alignas(16) unsigned char sceneWorld[0x40];
    alignas(16) unsigned char sceneCam[0x40];
    alignas(16) unsigned char workMat[2][0x40];
    alignas(16) unsigned char script[0x40];
    Pool buildingPool;
    Pool dummyPool;
    alignas(16) unsigned char buildingEnts[16][0x60];
    alignas(16) unsigned char dummyEnts[16][0x60];
    int8_t buildingFlags[16];
    int8_t dummyFlags[16];
    char aDatFile[32];
    float density = 0, lod = 0, timeStep = 0;
    int32_t wind = 0, deadTimer = 0, skipSave = 0, gameTxdSlot = 0;
    int32_t currLevel = 0, currArea = 0;
    uint8_t playerInFocus = 0, bCredits = 0, bDoing = 0, bLoading = 0;
    uint8_t skipFrame = 0, gbLA = 0, gbLANo = 0, loadingActive = 0;
    uint8_t codePause = 0, userPause = 0, msFailed = 0, cutProc = 0;
    uint8_t cutRun = 0, forceLights = 0, bMission = 0;
    void* buildingPoolPtr = nullptr;
    void* dummyPoolPtr = nullptr;
    void* activeScripts = nullptr;
    void* work1 = nullptr;
    void* work2 = nullptr;
};
Fixture g_fix[2];
int g_side = 0;
bool g_gamePatched[2] = {false, false};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
        size_t stride;
    };
    const Range ranges[] = {
        {F.camera, sizeof F.camera, "CAMERA", sizeof F.camera},
        {F.paths, sizeof F.paths, "PATHS", sizeof F.paths},
        {F.text, sizeof F.text, "TEXT", sizeof F.text},
        {F.frontEnd, sizeof F.frontEnd, "FRONTENDMENU", sizeof F.frontEnd},
        {F.audioEng, sizeof F.audioEng, "AUDIOENG", sizeof F.audioEng},
        {F.mobileMenu, sizeof F.mobileMenu, "MOBILEMENU", sizeof F.mobileMenu},
        {F.scene, sizeof F.scene, "SCENE", sizeof F.scene},
        {F.players, sizeof F.players, "PLAYER", 0x1D8},
        {F.breakMan, sizeof F.breakMan, "BREAKMAN", sizeof F.breakMan},
        {F.interiorMan, sizeof F.interiorMan, "INTERIORMAN", sizeof F.interiorMan},
        {F.procObjMan, sizeof F.procObjMan, "PROCOBJMAN", sizeof F.procObjMan},
        {F.waterMan, sizeof F.waterMan, "WATERMAN", sizeof F.waterMan},
        {F.fx, sizeof F.fx, "FX", sizeof F.fx},
        {F.boneMan, sizeof F.boneMan, "BONEMAN", sizeof F.boneMan},
        {F.ikMan, sizeof F.ikMan, "IKMAN", sizeof F.ikMan},
        {F.shadowMan, sizeof F.shadowMan, "SHADOWMAN", sizeof F.shadowMan},
        {F.fireMan, sizeof F.fireMan, "FIREMAN", sizeof F.fireMan},
        {F.loadMonitor, sizeof F.loadMonitor, "LOADMONITOR", sizeof F.loadMonitor},
        {F.interesting, sizeof F.interesting, "INTERESTING", sizeof F.interesting},
        {F.coverList, sizeof F.coverList, "COVER", sizeof F.coverList},
        {F.strikeData, sizeof F.strikeData, "STRIKEDATA", sizeof F.strikeData},
        {F.strikeModel, sizeof F.strikeModel, "STRIKEMODEL", sizeof F.strikeModel},
        {F.pedAttractor, sizeof F.pedAttractor, "PEDATTRACTOR", sizeof F.pedAttractor},
        {F.texDb, sizeof F.texDb, "TEXDB", sizeof F.texDb},
        {reinterpret_cast<unsigned char*>(F.dbArray), sizeof F.dbArray, "DBARR", sizeof F.dbArray},
        {F.dbs[0], sizeof F.dbs, "DB", 0x40},
        {reinterpret_cast<unsigned char*>(F.settings), sizeof F.settings, "SETTINGS", sizeof F.settings},
        {F.zones, sizeof F.zones, "ZONES", sizeof F.zones},
        {F.anims, sizeof F.anims, "ANIM", sizeof F.anims},
        {reinterpret_cast<unsigned char*>(F.modelPtrs), sizeof F.modelPtrs, "MODELPTRS", sizeof F.modelPtrs},
        {F.modelInfos[0], sizeof F.modelInfos, "MODELINFO", 0x80},
        {F.modelAtomic, sizeof F.modelAtomic, "MODELATOMIC", sizeof F.modelAtomic},
        {F.entityAtomic, sizeof F.entityAtomic, "ENTITYATOMIC", sizeof F.entityAtomic},
        {F.geometry, sizeof F.geometry, "GEOMETRY", sizeof F.geometry},
        {F.morph, sizeof F.morph, "MORPH", sizeof F.morph},
        {F.moved[0], sizeof F.moved, "MOVED", 0x400},
        {F.colModel, sizeof F.colModel, "COLMODEL", sizeof F.colModel},
        {F.colData, sizeof F.colData, "COLDATA", sizeof F.colData},
        {F.pads[0], sizeof F.pads, "PAD", 0x100},
        {F.peds[0], sizeof F.peds, "PED", 0x100},
        {F.rwCam, sizeof F.rwCam, "RWCAM", sizeof F.rwCam},
        {F.sceneWorld, sizeof F.sceneWorld, "WORLD", sizeof F.sceneWorld},
        {F.sceneCam, sizeof F.sceneCam, "SCENECAM", sizeof F.sceneCam},
        {F.workMat[0], sizeof F.workMat, "WORKMAT", 0x40},
        {F.script, sizeof F.script, "SCRIPT", sizeof F.script},
        {reinterpret_cast<unsigned char*>(&F.buildingPool), sizeof F.buildingPool, "BPOOL", sizeof F.buildingPool},
        {reinterpret_cast<unsigned char*>(&F.dummyPool), sizeof F.dummyPool, "DPOOL", sizeof F.dummyPool},
        {F.buildingEnts[0], sizeof F.buildingEnts, "BENT", 0x60},
        {F.dummyEnts[0], sizeof F.dummyEnts, "DENT", 0x60},
        {reinterpret_cast<unsigned char*>(F.buildingFlags), sizeof F.buildingFlags, "BFLAGS", sizeof F.buildingFlags},
        {reinterpret_cast<unsigned char*>(F.dummyFlags), sizeof F.dummyFlags, "DFLAGS", sizeof F.dummyFlags},
        {reinterpret_cast<unsigned char*>(F.aDatFile), sizeof F.aDatFile, "ADAT", sizeof F.aDatFile},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t off = q - r.base;
        size_t idx = off / r.stride;
        size_t sub = off % r.stride;
        std::string t = r.name;
        if (r.stride != r.n) t += num((long long)idx);
        if (sub) t += "+" + hexOff((long long)sub);
        return t;
    }
    return "BADPTR";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<int> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<int> vals) { v = vals; i = 0; armed = true; }
    int next(int def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue plantInit, roadsignInit, carPlateInit, isMission, genericLoad,
        loadFailed, findTxd, addTxd, cycles, perMs, moveMode, atomicMode;
    bool removeClears = false;
    bool reenterDrastic = false;
    int movedIdx = 0;
};
Preset g_pre;
void resetRun() { g_out.clear(); g_pre = Preset{}; }

using BoolFn = bool (*)();
using VoidFn = void (*)();
using InitFn = bool (*)(const char*);
using TidyFn = void (*)(bool, bool);
using DrasticFn = void (*)(bool);
using MoveColFn = bool (*)(void*, bool);
using MoveGeomFn = void* (*)(void*);
using TidyModelFn = bool (*)(void*, bool);
struct Fns {
    BoolFn once[2];
    VoidFn shutdownRW[2], finalShutdown[2];
    InitFn initialise[2];
    BoolFn shutdown[2];
    VoidFn reinit[2], shutdownRestart[2];
    TidyFn tidy[2];
    VoidFn initRestarting[2], process[2];
    MoveColFn moveCol[2];
    MoveGeomFn moveGeom[2];
    TidyModelFn tidyModel[2];
    DrasticFn drastic[2];
    VoidFn processTidy[2];
};
Fns* g_fns = nullptr;

// ---------------------------------------------------------- perekam
std::string strArg(const char* s) { return s ? s : "null"; }
#define REC0(fn, label) void fn() { out(std::string(label) + "()"); }
#define REC1P(fn, label) \
    void fn(void* a) { out(std::string(label) + "(" + tagPtr(a) + ")"); }
#define REC1I(fn, label) \
    void fn(int32_t a) { out(std::string(label) + "(" + num(a) + ")"); }
#define REC1B(fn, label) \
    void fn(uint32_t a) { out(std::string(label) + "(" + num(a & 0xff) + ")"); }
#define REC1S(fn, label) \
    void fn(const char* a) { out(std::string(label) + "(" + strArg(a) + ")"); }
#define REC2P(fn, label) \
    void fn(void* a, void* b) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + tagPtr(b) + ")"); \
    }
#define RECPI(fn, label) \
    void fn(void* a, int32_t b) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + num(b) + ")"); \
    }
#define RECPB(fn, label) \
    void fn(void* a, uint32_t b) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + num(b & 0xff) + ")"); \
    }
#define RECFB(fn, label) \
    void fn(float a, uint32_t b) { \
        out(std::string(label) + "(" + fbits(a) + "," + num(b & 0xff) + ")"); \
    }
#define REC3S(fn, label) \
    void fn(const char* a, const char* b, const char* c) { \
        out(std::string(label) + "(" + strArg(a) + "," + strArg(b) + "," + \
            strArg(c) + ")"); \
    }
#define RECPPF(fn, label) \
    void fn(void* a, void* b, float c) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + tagPtr(b) + "," + \
            fbits(c) + ")"); \
    }
#define RECPF(fn, label) \
    void fn(void* a, float b) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + fbits(b) + ")"); \
    }
#define RECPBB(fn, label) \
    void fn(void* a, uint32_t b, uint32_t c) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + num(b & 0xff) + \
            "," + num(c & 0xff) + ")"); \
    }
#define RECBV(fn, label) \
    void fn(uint32_t a, float x, float y, float z) { \
        out(std::string(label) + "(" + num(a & 0xff) + "," + fbits(x) + \
            "," + fbits(y) + "," + fbits(z) + ")"); \
    }
#define RECPBBB(fn, label) \
    void fn(void* a, uint32_t b, uint32_t c, uint32_t d) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + num(b & 0xff) + \
            "," + num(c & 0xff) + "," + num(d & 0xff) + ")"); \
    }
#define RECIS(fn, label) \
    void fn(int32_t a, const char* b) { \
        out(std::string(label) + "(" + num(a) + "," + strArg(b) + ")"); \
    }
#define RECPSBB(fn, label) \
    void fn(void* a, const char* b, uint32_t c, uint32_t d) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + strArg(b) + "," + \
            num(c & 0xff) + "," + num(d & 0xff) + ")"); \
    }
#define RECB(fn, label, queue) \
    bool fn() { \
        std::string mark; \
        int v = g_pre.queue.next(1, mark); \
        out(std::string(label) + "()->" + num(v) + mark); \
        return v != 0; \
    }
#define RECQ(fn, label, queue, def) \
    uint32_t fn() { \
        std::string mark; \
        int v = g_pre.queue.next(def, mark); \
        out(std::string(label) + "()->" + num(v) + mark); \
        return (uint32_t)v; \
    }

REC1P(rec_BoneNodeManager_c_Exit, "BoneNodeManager_c_Exit")
REC1P(rec_BoneNodeManager_c_Reset, "BoneNodeManager_c_Reset")
REC1P(rec_BreakManager_c_Exit, "BreakManager_c_Exit")
REC1P(rec_BreakManager_c_ResetAll, "BreakManager_c_ResetAll")
RECPF(rec_BreakManager_c_Update, "BreakManager_c_Update")
REC1P(rec_CAnimBlendHierarchy_MoveMemory, "CAnimBlendHierarchy_MoveMemory")
REC0(rec_CAnimManager_Initialise, "CAnimManager_Initialise")
REC0(rec_CAnimManager_LoadAnimFiles, "CAnimManager_LoadAnimFiles")
REC0(rec_CAnimManager_Shutdown, "CAnimManager_Shutdown")
REC1P(rec_CAudioEngine_ResetSoundEffects, "CAudioEngine_ResetSoundEffects")
REC1P(rec_CAudioEngine_ResetStatistics, "CAudioEngine_ResetStatistics")
REC1P(rec_CAudioEngine_Restart, "CAudioEngine_Restart")
REC0(rec_CAudioZones_Init, "CAudioZones_Init")
RECBV(rec_CAudioZones_Update, "CAudioZones_Update")
REC0(rec_CBirds_Init, "CBirds_Init")
REC0(rec_CBirds_Shutdown, "CBirds_Shutdown")
REC0(rec_CBirds_Update, "CBirds_Update")
REC0(rec_CBridge_Init, "CBridge_Init")
REC0(rec_CBridge_Update, "CBridge_Update")
REC1P(rec_CCamera_Init, "CCamera_Init")
REC1P(rec_CCamera_Process, "CCamera_Process")
RECPBBB(rec_CCamera_SetFadeColour, "CCamera_SetFadeColour")
REC2P(rec_CCamera_SetRwCamera, "CCamera_SetRwCamera")
REC0(rec_CCarCtrl_GenerateRandomCars, "CCarCtrl_GenerateRandomCars")
REC0(rec_CCarCtrl_Init, "CCarCtrl_Init")
REC0(rec_CCarCtrl_PruneVehiclesOfInterest, "CCarCtrl_PruneVehiclesOfInterest")
REC0(rec_CCarCtrl_ReInit, "CCarCtrl_ReInit")
REC0(rec_CCarCtrl_RemoveCarsIfThePoolGetsFull, "CCarCtrl_RemoveCarsIfThePoolGetsFull")
REC0(rec_CCarCtrl_RemoveDistantCars, "CCarCtrl_RemoveDistantCars")
REC0(rec_CCarFXRenderer_Shutdown, "CCarFXRenderer_Shutdown")
REC0(rec_CCheat_DoCheats, "CCheat_DoCheats")
REC0(rec_CCheat_ProcessAllCheats, "CCheat_ProcessAllCheats")
REC0(rec_CCheat_ResetCheats, "CCheat_ResetCheats")
REC1I(rec_CClock_Initialise, "CClock_Initialise")
REC0(rec_CClock_Update, "CClock_Update")
REC0(rec_CClothes_Init, "CClothes_Init")
REC0(rec_CClouds_Init, "CClouds_Init")
REC0(rec_CClouds_Shutdown, "CClouds_Shutdown")
REC0(rec_CClouds_Update, "CClouds_Update")
REC0(rec_CColAccel_endCache, "CColAccel_endCache")
REC0(rec_CColAccel_startCache, "CColAccel_startCache")
REC0(rec_CCollision_Init, "CCollision_Init")
REC0(rec_CCollision_Shutdown, "CCollision_Shutdown")
REC0(rec_CCollision_SortOutCollisionAfterLoad, "CCollision_SortOutCollisionAfterLoad")
REC0(rec_CCollision_Update, "CCollision_Update")
REC0(rec_CConversations_Clear, "CConversations_Clear")
REC0(rec_CConversations_Update, "CConversations_Update")
REC0(rec_CCoronas_DoSunAndMoon, "CCoronas_DoSunAndMoon")
REC0(rec_CCoronas_Init, "CCoronas_Init")
REC0(rec_CCoronas_Shutdown, "CCoronas_Shutdown")
REC0(rec_CCoronas_Update, "CCoronas_Update")
REC0(rec_CCover_Init, "CCover_Init")
REC0(rec_CCover_Update, "CCover_Update")
REC0(rec_CCranes_InitCranes, "CCranes_InitCranes")
REC0(rec_CCranes_UpdateCranes, "CCranes_UpdateCranes")
REC0(rec_CCreepingFire_Update, "CCreepingFire_Update")
REC0(rec_CCullZones_Init, "CCullZones_Init")
REC0(rec_CCullZones_Update, "CCullZones_Update")
REC0(rec_CCustomBuildingRenderer_Shutdown, "CCustomBuildingRenderer_Shutdown")
REC0(rec_CCustomBuildingRenderer_Update, "CCustomBuildingRenderer_Update")
REC0(rec_CCustomCarPlateMgr_Shutdown, "CCustomCarPlateMgr_Shutdown")
REC0(rec_CCustomRoadsignMgr_Shutdown, "CCustomRoadsignMgr_Shutdown")
REC0(rec_CCutsceneMgr_Initialise, "CCutsceneMgr_Initialise")
REC0(rec_CCutsceneMgr_Shutdown, "CCutsceneMgr_Shutdown")
REC0(rec_CCutsceneMgr_Update, "CCutsceneMgr_Update")
REC0(rec_CDarkel_Init, "CDarkel_Init")
REC0(rec_CDarkel_Update, "CDarkel_Update")
REC0(rec_CDebug_DebugInitTextBuffer, "CDebug_DebugInitTextBuffer")
REC0(rec_CDecisionMakerTypesFileLoader_ReStart, "CDecisionMakerTypesFileLoader_ReStart")
RECFB(rec_CDraw_SetFOV, "CDraw_SetFOV")
REC0(rec_CEntryExitManager_Init, "CEntryExitManager_Init")
REC0(rec_CEntryExitManager_PostEntryExitsCreation, "CEntryExitManager_PostEntryExitsCreation")
REC0(rec_CEntryExitManager_Shutdown, "CEntryExitManager_Shutdown")
REC0(rec_CEntryExitManager_ShutdownForRestart, "CEntryExitManager_ShutdownForRestart")
REC0(rec_CEntryExitManager_Update, "CEntryExitManager_Update")
REC1S(rec_CFileLoader_LoadLevel, "CFileLoader_LoadLevel")
REC0(rec_CFileMgr_Initialise, "CFileMgr_Initialise")
REC1P(rec_CFireManager_Init, "CFireManager_Init")
REC1P(rec_CFireManager_Shutdown, "CFireManager_Shutdown")
REC1P(rec_CFireManager_Update, "CFireManager_Update")
REC0(rec_CFont_InitPerFrame, "CFont_InitPerFrame")
REC0(rec_CFont_Shutdown, "CFont_Shutdown")
REC1B(rec_CGameLogic_ClearSkip, "CGameLogic_ClearSkip")
REC0(rec_CGameLogic_InitAtStartOfGame, "CGameLogic_InitAtStartOfGame")
REC0(rec_CGameLogic_Update, "CGameLogic_Update")
REC0(rec_CGangWars_InitAtStartOfGame, "CGangWars_InitAtStartOfGame")
REC0(rec_CGangWars_Update, "CGangWars_Update")
REC0(rec_CGangs_Initialise, "CGangs_Initialise")
REC0(rec_CGarages_Init, "CGarages_Init")
REC0(rec_CGarages_Init_AfterRestart, "CGarages_Init_AfterRestart")
REC0(rec_CGarages_Shutdown, "CGarages_Shutdown")
REC0(rec_CGarages_Update, "CGarages_Update")
REC0(rec_CGenericGameStorage_InitRadioStationPositionList, "CGenericGameStorage_InitRadioStationPositionList")
REC0(rec_CGenericGameStorage_RestoreForStartLoad, "CGenericGameStorage_RestoreForStartLoad")
REC0(rec_CGlass_Init, "CGlass_Init")
REC0(rec_CGlass_Update, "CGlass_Update")
REC0(rec_CGrassRenderer_Shutdown, "CGrassRenderer_Shutdown")
REC0(rec_CGridRef_Init, "CGridRef_Init")
REC0(rec_CHID_Update, "CHID_Update")
REC0(rec_CHeli_InitHelis, "CHeli_InitHelis")
REC0(rec_CHeli_UpdateHelis, "CHeli_UpdateHelis")
REC0(rec_CHud_ReInitialise, "CHud_ReInitialise")
REC0(rec_CHud_Shutdown, "CHud_Shutdown")
REC0(rec_CInformFriendsEventQueue_Flush, "CInformFriendsEventQueue_Flush")
REC0(rec_CInformFriendsEventQueue_Init, "CInformFriendsEventQueue_Init")
REC0(rec_CInformGroupEventQueue_Flush, "CInformGroupEventQueue_Flush")
REC0(rec_CInformGroupEventQueue_Init, "CInformGroupEventQueue_Init")
REC0(rec_CIniFile_LoadIniFile, "CIniFile_LoadIniFile")
REC1P(rec_CInterestingEvents_ScanForNearbyEntities, "CInterestingEvents_ScanForNearbyEntities")
REC1P(rec_CLoadMonitor_BeginFrame, "CLoadMonitor_BeginFrame")
REC1P(rec_CLoadMonitor_EndFrame, "CLoadMonitor_EndFrame")
REC0(rec_CLoadingScreen_DisplayPCScreen, "CLoadingScreen_DisplayPCScreen")
REC1B(rec_CLoadingScreen_Shutdown, "CLoadingScreen_Shutdown")
REC0(rec_CLocalisation_Initialise, "CLocalisation_Initialise")
REC0(rec_CMBlur_MotionBlurClose, "CMBlur_MotionBlurClose")
REC0(rec_CMaths_InitMathsTables, "CMaths_InitMathsTables")
REC0(rec_CMemoryMgr_Init, "CMemoryMgr_Init")
RECPSBB(rec_CMenuManager_MessageScreen, "CMenuManager_MessageScreen")
REC1P(rec_CMenuManager_UnloadTextures, "CMenuManager_UnloadTextures")
REC0(rec_CMenuSystem_Initialise, "CMenuSystem_Initialise")
REC1B(rec_CMessages_ClearAllMessagesDisplayedByGame, "CMessages_ClearAllMessagesDisplayedByGame")
REC0(rec_CMessages_Init, "CMessages_Init")
REC0(rec_CModelInfo_Initialise, "CModelInfo_Initialise")
REC0(rec_CModelInfo_ShutDown, "CModelInfo_ShutDown")
REC0(rec_CMovingThings_Init, "CMovingThings_Init")
REC0(rec_CMovingThings_Shutdown, "CMovingThings_Shutdown")
REC0(rec_CMovingThings_Update, "CMovingThings_Update")
REC0(rec_COcclusion_Init, "COcclusion_Init")
RECPBB(rec_CPad_Clear, "CPad_Clear")
REC0(rec_CPad_Initialise, "CPad_Initialise")
REC0(rec_CPad_UpdatePads, "CPad_UpdatePads")
REC1P(rec_CPathFind_AllocatePathFindInfoMem, "CPathFind_AllocatePathFindInfoMem")
REC1P(rec_CPathFind_Init, "CPathFind_Init")
REC1P(rec_CPathFind_PreparePathData, "CPathFind_PreparePathData")
REC1P(rec_CPathFind_ReInit, "CPathFind_ReInit")
REC1P(rec_CPathFind_Shutdown, "CPathFind_Shutdown")
RECPI(rec_CPathFind_UpdateStreaming, "CPathFind_UpdateStreaming")
REC0(rec_CPedGroups_CleanUpForShutDown, "CPedGroups_CleanUpForShutDown")
REC0(rec_CPedGroups_Init, "CPedGroups_Init")
REC0(rec_CPedStats_Shutdown, "CPedStats_Shutdown")
REC0(rec_CPedToPlayerConversations_Clear, "CPedToPlayerConversations_Clear")
REC0(rec_CPedToPlayerConversations_Update, "CPedToPlayerConversations_Update")
REC0(rec_CPedType_Shutdown, "CPedType_Shutdown")
REC0(rec_CPed_Initialise, "CPed_Initialise")
REC0(rec_CPickups_Init, "CPickups_Init")
REC0(rec_CPickups_Update, "CPickups_Update")
REC0(rec_CPlaceable_InitMatrixArray, "CPlaceable_InitMatrixArray")
REC0(rec_CPlane_InitPlaneGenerationAndRemoval, "CPlane_InitPlaneGenerationAndRemoval")
REC0(rec_CPlantMgr_Shutdown, "CPlantMgr_Shutdown")
REC1P(rec_CPlantMgr_Update, "CPlantMgr_Update")
REC1P(rec_CPlayerInfo_Clear, "CPlayerInfo_Clear")
REC1P(rec_CPlayerInfo_DeletePlayerSkin, "CPlayerInfo_DeletePlayerSkin")
REC1P(rec_CPlayerInfo_LoadPlayerSkin, "CPlayerInfo_LoadPlayerSkin")
REC0(rec_CPlayerSkin_Shutdown, "CPlayerSkin_Shutdown")
REC0(rec_CPools_Initialise, "CPools_Initialise")
REC0(rec_CPools_ShutDown, "CPools_ShutDown")
REC0(rec_CPopCycle_Initialise, "CPopCycle_Initialise")
REC0(rec_CPopCycle_Update, "CPopCycle_Update")
REC0(rec_CPopulation_Initialise, "CPopulation_Initialise")
REC1B(rec_CPopulation_Update, "CPopulation_Update")
REC0(rec_CPostEffects_Close, "CPostEffects_Close")
REC0(rec_CPostEffects_ScriptResetForEffects, "CPostEffects_ScriptResetForEffects")
REC0(rec_CPostEffects_Update, "CPostEffects_Update")
REC1P(rec_CPtrListDoubleLink_Flush, "CPtrListDoubleLink_Flush")
REC0(rec_CQuadTreeNode_InitPool, "CQuadTreeNode_InitPool")
REC0(rec_CRadar_Initialise, "CRadar_Initialise")
REC0(rec_CRadar_LoadTextures, "CRadar_LoadTextures")
REC0(rec_CRadar_RemoveRadarSections, "CRadar_RemoveRadarSections")
REC0(rec_CRadar_Shutdown, "CRadar_Shutdown")
REC1P(rec_CRealTimeShadowManager_Exit, "CRealTimeShadowManager_Exit")
REC1P(rec_CRealTimeShadowManager_Init, "CRealTimeShadowManager_Init")
REC0(rec_CReferences_Init, "CReferences_Init")
REC0(rec_CRenderer_Init, "CRenderer_Init")
REC0(rec_CRenderer_Shutdown, "CRenderer_Shutdown")
REC0(rec_CRestart_Initialise, "CRestart_Initialise")
REC0(rec_CRoadBlocks_GenerateRoadBlocks, "CRoadBlocks_GenerateRoadBlocks")
REC0(rec_CRoadBlocks_Init, "CRoadBlocks_Init")
REC0(rec_CRopes_Init, "CRopes_Init")
REC0(rec_CRopes_Shutdown, "CRopes_Shutdown")
REC0(rec_CRopes_Update, "CRopes_Update")
REC0(rec_CSetPieces_Init, "CSetPieces_Init")
REC0(rec_CSetPieces_Update, "CSetPieces_Update")
REC0(rec_CShadows_Init, "CShadows_Init")
REC0(rec_CShadows_Shutdown, "CShadows_Shutdown")
REC0(rec_CShadows_UpdatePermanentShadows, "CShadows_UpdatePermanentShadows")
REC0(rec_CShopping_Init, "CShopping_Init")
REC0(rec_CShopping_ShutdownForRestart, "CShopping_ShutdownForRestart")
REC0(rec_CSkidmarks_Clear, "CSkidmarks_Clear")
REC0(rec_CSkidmarks_Init, "CSkidmarks_Init")
REC0(rec_CSkidmarks_Shutdown, "CSkidmarks_Shutdown")
REC0(rec_CSkidmarks_Update, "CSkidmarks_Update")
REC0(rec_CSpecialFX_Init, "CSpecialFX_Init")
REC0(rec_CSpecialFX_Shutdown, "CSpecialFX_Shutdown")
REC0(rec_CSpecialFX_Update, "CSpecialFX_Update")
REC0(rec_CSprite2d_InitPerFrame, "CSprite2d_InitPerFrame")
REC0(rec_CSprite2d_SetRecipNearClip, "CSprite2d_SetRecipNearClip")
REC0(rec_CStats_Init, "CStats_Init")
REC1B(rec_CStreaming_DisableCopBikes, "CStreaming_DisableCopBikes")
REC0(rec_CStreaming_InitImageList, "CStreaming_InitImageList")
REC0(rec_CStreaming_LoadInitialPeds, "CStreaming_LoadInitialPeds")
REC0(rec_CStreaming_LoadInitialVehicles, "CStreaming_LoadInitialVehicles")
REC0(rec_CStreaming_LoadInitialWeapons, "CStreaming_LoadInitialWeapons")
REC0(rec_CStreaming_ReInit, "CStreaming_ReInit")
REC0(rec_CStreaming_ReadIniFile, "CStreaming_ReadIniFile")
REC0(rec_CStreaming_RemoveBigBuildings, "CStreaming_RemoveBigBuildings")
REC0(rec_CStreaming_RemoveInappropriatePedModels, "CStreaming_RemoveInappropriatePedModels")
REC0(rec_CStreaming_Shutdown, "CStreaming_Shutdown")
REC0(rec_CStreaming_Update, "CStreaming_Update")
REC0(rec_CStuntJumpManager_Init, "CStuntJumpManager_Init")
REC0(rec_CStuntJumpManager_Shutdown, "CStuntJumpManager_Shutdown")
REC0(rec_CStuntJumpManager_ShutdownForRestart, "CStuntJumpManager_ShutdownForRestart")
REC0(rec_CStuntJumpManager_Update, "CStuntJumpManager_Update")
REC0(rec_CTagManager_Init, "CTagManager_Init")
REC0(rec_CTagManager_ShutdownForRestart, "CTagManager_ShutdownForRestart")
REC0(rec_CTaskSequences_CleanUpForShutdown, "CTaskSequences_CleanUpForShutdown")
REC0(rec_CTaskSimpleClimb_Shutdown, "CTaskSimpleClimb_Shutdown")
REC0(rec_CTaskSimpleFight_LoadMeleeData, "CTaskSimpleFight_LoadMeleeData")
REC0(rec_CTempColModels_Shutdown, "CTempColModels_Shutdown")
RECPB(rec_CText_Unload, "CText_Unload")
REC0(rec_CTheCarGenerators_Init, "CTheCarGenerators_Init")
REC0(rec_CTheCarGenerators_Process, "CTheCarGenerators_Process")
REC0(rec_CTheScripts_Init, "CTheScripts_Init")
REC0(rec_CTheScripts_RemoveScriptTextureDictionary, "CTheScripts_RemoveScriptTextureDictionary")
REC0(rec_CTheScripts_StartTestScript, "CTheScripts_StartTestScript")
REC0(rec_CTheScripts_UndoBuildingSwaps, "CTheScripts_UndoBuildingSwaps")
REC0(rec_CTheScripts_UndoEntityInvisibilitySettings, "CTheScripts_UndoEntityInvisibilitySettings")
REC0(rec_CTheZones_Init, "CTheZones_Init")
REC0(rec_CTheZones_PostZoneCreation, "CTheZones_PostZoneCreation")
REC0(rec_CTheZones_ResetZonesRevealed, "CTheZones_ResetZonesRevealed")
REC0(rec_CTheZones_Update, "CTheZones_Update")
REC0(rec_CTimeCycle_InitForRestart, "CTimeCycle_InitForRestart")
REC1B(rec_CTimeCycle_Initialise, "CTimeCycle_Initialise")
REC0(rec_CTimeCycle_Shutdown, "CTimeCycle_Shutdown")
REC0(rec_CTimeCycle_Update, "CTimeCycle_Update")
REC0(rec_CTimer_Initialise, "CTimer_Initialise")
REC0(rec_CTimer_Resume, "CTimer_Resume")
REC0(rec_CTimer_Shutdown, "CTimer_Shutdown")
REC0(rec_CTimer_Stop, "CTimer_Stop")
REC0(rec_CTimer_Suspend, "CTimer_Suspend")
REC0(rec_CTimer_Update, "CTimer_Update")
REC0(rec_CTouchInterface_Clear, "CTouchInterface_Clear")
REC0(rec_CTouchInterface_DeleteAll, "CTouchInterface_DeleteAll")
REC0(rec_CTrain_InitTrains, "CTrain_InitTrains")
REC0(rec_CTrain_Shutdown, "CTrain_Shutdown")
REC0(rec_CTrain_UpdateTrains, "CTrain_UpdateTrains")
REC1I(rec_CTxdStore_AddRef, "CTxdStore_AddRef")
REC1I(rec_CTxdStore_Create, "CTxdStore_Create")
REC0(rec_CTxdStore_GameShutdown, "CTxdStore_GameShutdown")
RECIS(rec_CTxdStore_LoadTxd, "CTxdStore_LoadTxd")
REC1I(rec_CTxdStore_RemoveTxdSlot, "CTxdStore_RemoveTxdSlot")
RECIS(rec_CTxdStore_SetCurrentTxd, "CTxdStore_SetCurrentTxd")
REC0(rec_CTxdStore_Shutdown, "CTxdStore_Shutdown")
REC0(rec_CUserDisplay_Init, "CUserDisplay_Init")
REC0(rec_CUserDisplay_Process, "CUserDisplay_Process")
REC0(rec_CVehicleModelInfo_DeleteVehicleColourTextures, "CVehicleModelInfo_DeleteVehicleColourTextures")
REC0(rec_CVehicleModelInfo_ShutdownEnvironmentMaps, "CVehicleModelInfo_ShutdownEnvironmentMaps")
REC0(rec_CVehicleModelInfo_ShutdownLightTexture, "CVehicleModelInfo_ShutdownLightTexture")
REC0(rec_CVehicleRecording_Init, "CVehicleRecording_Init")
REC0(rec_CVehicleRecording_ShutDown, "CVehicleRecording_ShutDown")
REC0(rec_CVehicle_Shutdown, "CVehicle_Shutdown")
REC0(rec_CVisibilityPlugins_Shutdown, "CVisibilityPlugins_Shutdown")
REC0(rec_CWanted_InitialiseStaticVariables, "CWanted_InitialiseStaticVariables")
REC0(rec_CWanted_UpdateEachFrame, "CWanted_UpdateEachFrame")
REC0(rec_CWaterCannons_Init, "CWaterCannons_Init")
REC0(rec_CWaterCannons_Update, "CWaterCannons_Update")
REC0(rec_CWaterLevel_PreRenderWater, "CWaterLevel_PreRenderWater")
REC0(rec_CWaterLevel_Shutdown, "CWaterLevel_Shutdown")
REC0(rec_CWaterLevel_WaterLevelInitialise, "CWaterLevel_WaterLevelInitialise")
REC0(rec_CWeaponEffects_Init, "CWeaponEffects_Init")
REC0(rec_CWeaponEffects_Shutdown, "CWeaponEffects_Shutdown")
REC0(rec_CWeapon_InitialiseWeapons, "CWeapon_InitialiseWeapons")
REC0(rec_CWeapon_ShutdownWeapons, "CWeapon_ShutdownWeapons")
REC0(rec_CWeapon_UpdateWeapons, "CWeapon_UpdateWeapons")
REC0(rec_CWeather_Init, "CWeather_Init")
REC0(rec_CWeather_Update, "CWeather_Update")
REC0(rec_CWorld_ClearForRestart, "CWorld_ClearForRestart")
REC0(rec_CWorld_Initialise, "CWorld_Initialise")
REC0(rec_CWorld_Process, "CWorld_Process")
REC0(rec_CWorld_ShutDown, "CWorld_ShutDown")
REC1P(rec_CameraDestroy, "CameraDestroy")
REC1I(rec_CdStreamInit, "CdStreamInit")
REC0(rec_CdStreamRemoveImages, "CdStreamRemoveImages")
REC0(rec_CdStreamShutdown, "CdStreamShutdown")
REC0(rec_DestroyDebugFont, "DestroyDebugFont")
REC1P(rec_Fx_c_Exit, "Fx_c_Exit")
REC1P(rec_Fx_c_Init, "Fx_c_Init")
REC1P(rec_Fx_c_Reset, "Fx_c_Reset")
RECPPF(rec_Fx_c_Update, "Fx_c_Update")
REC1P(rec_IKChainManager_c_Exit, "IKChainManager_c_Exit")
REC1P(rec_IKChainManager_c_Reset, "IKChainManager_c_Reset")
REC0(rec_InitModelIndices, "InitModelIndices")
REC1P(rec_InteriorManager_c_Exit, "InteriorManager_c_Exit")
REC1P(rec_InteriorManager_c_Init, "InteriorManager_c_Init")
REC1P(rec_InteriorManager_c_Update, "InteriorManager_c_Update")
REC1P(rec_LightsDestroy, "LightsDestroy")
REC3S(rec_LoadingScreen, "LoadingScreen")
REC0(rec_Menu_ApplyAudioSettings, "Menu_ApplyAudioSettings")
REC1P(rec_MobileMenu_LoadFailed, "MobileMenu_LoadFailed")
REC1P(rec_MobileMenu_Update, "MobileMenu_Update")
REC0(rec_MobileSettings_Initialize, "MobileSettings_Initialize")
REC1P(rec_ProcObjectMan_c_Exit, "ProcObjectMan_c_Exit")
REC1P(rec_ProcObjectMan_c_Init, "ProcObjectMan_c_Init")
REC1P(rec_ProcObjectMan_c_Update, "ProcObjectMan_c_Update")
REC0(rec_Pump_SwapBuffers, "Pump_SwapBuffers")
REC1P(rec_RpWorldDestroy, "RpWorldDestroy")
REC2P(rec_RpWorldRemoveCamera, "RpWorldRemoveCamera")
REC1P(rec_RwMatrixDestroy, "RwMatrixDestroy")
REC0(rec_TestModelIndices, "TestModelIndices")
REC1P(rec_TextureDatabaseRuntime_Unload, "TextureDatabaseRuntime_Unload")
REC1P(rec_WaterCreatureManager_c_Exit, "WaterCreatureManager_c_Exit")
REC1P(rec_WaterCreatureManager_c_Init, "WaterCreatureManager_c_Init")
RECPF(rec_WaterCreatureManager_c_Update, "WaterCreatureManager_c_Update")

// Perekam khusus (semantik dinyatakan di header file).
RECB(rec_CPlantMgr_Initialise, "CPlantMgr_Initialise", plantInit)
RECB(rec_CCustomRoadsignMgr_Initialise, "CCustomRoadsignMgr_Initialise", roadsignInit)
RECB(rec_CCustomCarPlateMgr_Initialise, "CCustomCarPlateMgr_Initialise", carPlateInit)
RECB(rec_CTheScripts_IsPlayerOnAMission, "CTheScripts_IsPlayerOnAMission", isMission)
RECQ(rec_CTimer_GetCurrentTimeInCycles, "CTimer_GetCurrentTimeInCycles", cycles, 0)
RECQ(rec_CTimer_GetCyclesPerMillisecond, "CTimer_GetCyclesPerMillisecond", perMs, 1000)

void rec_CWorld_Remove(void* ped) {
    out("CWorld_Remove(" + tagPtr(ped) + ")");
    if (g_pre.removeClears) {
        Fixture& F = g_fix[g_side];
        for (int i = 0; i < 2; ++i)
            if (rd<void*>(F.players, i * 0x1D8) == ped)
                wr<void*>(F.players, i * 0x1D8, nullptr);
    }
}
void rec_CTheScripts_Process() {
    out("CTheScripts_Process(skip=" + num(g_fix[g_side].skipSave) + ")");
}
void rec_CStreaming_LoadAllRequestedModels(uint32_t a) {
    out("CStreaming_LoadAllRequestedModels(" + num(a & 0xff) + ")");
    if (g_pre.reenterDrastic) {
        g_pre.reenterDrastic = false;
        out("REENTER-DRASTIC-BEGIN");
        if (g_fns) g_fns->drastic[g_side](true);
        out("REENTER-DRASTIC-END");
    }
}
void rec_CRGBA_CRGBA(void* self, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    unsigned char* p = static_cast<unsigned char*>(self);
    p[0] = (unsigned char)r; p[1] = (unsigned char)g;
    p[2] = (unsigned char)b; p[3] = (unsigned char)a;
    out("CRGBA_CRGBA(" + tagPtr(self) + "," + num(r & 0xff) + "," +
        num(g & 0xff) + "," + num(b & 0xff) + "," + num(a & 0xff) + ")");
}
void* rec_CPad_GetPad(int32_t i) {
    void* ret = (i >= 0 && i < 2) ? (void*)g_fix[g_side].pads[i] : nullptr;
    out("CPad_GetPad(" + num(i) + ")->" + tagPtr(ret));
    return ret;
}
bool rec_CGenericGameStorage_GenericLoad(bool& failed) {
    std::string mark, mark2;
    int v = g_pre.genericLoad.next(1, mark);
    int f = g_pre.loadFailed.next(0, mark2);
    failed = f != 0;
    out("CGenericGameStorage_GenericLoad()->" + num(v) + mark +
        ",failed=" + num(f) + mark2);
    return v != 0;
}
int32_t rec_CTxdStore_AddTxdSlot(const char* a, const char* b, uint32_t c) {
    std::string mark;
    int v = g_pre.addTxd.next(7, mark);
    out("CTxdStore_AddTxdSlot(" + strArg(a) + "," + strArg(b) + "," +
        num(c & 0xff) + ")->" + num(v) + mark);
    return v;
}
int32_t rec_CTxdStore_FindTxdSlot(const char* a) {
    std::string mark;
    int v = g_pre.findTxd.next(9, mark);
    out("CTxdStore_FindTxdSlot(" + strArg(a) + ")->" + num(v) + mark);
    return v;
}
void* rec_CMemoryMgr_MoveMemory(void* p) {
    std::string mark;
    int mode = g_pre.moveMode.next(0, mark);
    void* ret = p;
    if (mode == 1 && p) {
        int idx = g_pre.movedIdx++;
        ret = idx < 8 ? (void*)g_fix[g_side].moved[idx] : nullptr;
        if (ret) std::memcpy(ret, p, 0x100);
    } else if (mode == 2) {
        ret = nullptr;
    }
    out("CMemoryMgr_MoveMemory(" + tagPtr(p) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_CCollisionData_GetLinkPtr(void* self) {
    int32_t nTri = rd<int16_t>(self, 4);
    char* plane = rd<char*>(self, 0x30);
    void* link = plane + ((nTri * 0x14 + 7) & ~7);
    out("CCollisionData_GetLinkPtr(" + tagPtr(self) + ")->" + tagPtr(link));
    return link;
}
void* recAsAtomic(void* self) {
    std::string mark;
    int mode = g_pre.atomicMode.next(0, mark);
    void* ret = mode ? nullptr : self;
    out("AsAtomicModelInfoPtr(" + tagPtr(self) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void recPedDtor(void* self) {
    out("PedDeletingDtor(" + tagPtr(self) + ")");
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    wr<void*>(F.camera, 0x18, nullptr);
    wr<float>(F.camera, 8, 1.0f);
    wr<float>(F.camera, 12, 2.0f);
    wr<float>(F.camera, 16, 3.0f);
    wr<void*>(F.camera, 0x930, F.rwCam);
    wr<float>(F.rwCam, 0x30, 4.0f);
    wr<float>(F.rwCam, 0x34, 5.0f);
    wr<float>(F.rwCam, 0x38, 6.0f);
    wr<void*>(F.scene, 0, F.sceneWorld);
    wr<void*>(F.scene, 8, F.sceneCam);
    F.work1 = F.workMat[0];
    F.work2 = F.workMat[1];
    wr<int32_t>(F.texDb, 4, 0);
    wr<void*>(F.texDb, 8, F.dbArray);
    for (int i = 0; i < 8; ++i) F.dbArray[i] = F.dbs[i];
    F.mobileMenu[0x6D] = 0;
    wr<int32_t>(F.mobileMenu, 0x24, 0);
    wr<void*>(F.mobileMenu, 0x30, nullptr);
    for (int32_t& v : F.settings) v = 0;
    for (uint8_t& v : F.zones) v = 0x7F;
    F.interesting[0x14C] = 0;
    wr<void*>(F.players, 0, nullptr);
    wr<void*>(F.players, 0x1D8, nullptr);
    F.buildingPool = {F.buildingEnts, F.buildingFlags, 0, 0};
    F.dummyPool = {F.dummyEnts, F.dummyFlags, 0, 0};
    F.buildingPoolPtr = &F.buildingPool;
    F.dummyPoolPtr = &F.dummyPool;
    for (int i = 0; i < 16; ++i) {
        F.buildingFlags[i] = -1;
        F.dummyFlags[i] = -1;
        wr<void*>(F.buildingEnts[i], 0x20, nullptr);
        wr<int16_t>(F.buildingEnts[i], 0x32, (int16_t)(10 + i));
        wr<void*>(F.dummyEnts[i], 0x20, nullptr);
        wr<int16_t>(F.dummyEnts[i], 0x32, (int16_t)(20 + i));
    }
    for (void*& v : F.modelPtrs) v = nullptr;
    for (int m = 10; m < 36; ++m) F.modelPtrs[m] = F.modelInfos[m - 10];
    F.modelVtable[0] = nullptr;
    F.modelVtable[1] = nullptr;
    F.modelVtable[2] = reinterpret_cast<void*>(&recAsAtomic);
    F.modelVtable[3] = nullptr;
    for (int i = 0; i < 32; ++i) {
        wr<void*>(F.modelInfos[i], 0, F.modelVtable);
        wr<int16_t>(F.modelInfos[i], 0x22, 1);
        wr<void*>(F.modelInfos[i], 0x40, F.modelAtomic);
    }
    wr<void*>(F.modelAtomic, 0x30, F.geometry);
    wr<void*>(F.entityAtomic, 0x30, F.geometry);
    wr<void*>(F.geometry, 0x38, F.geometry + 0x200);
    wr<void*>(F.geometry, 0x40, F.geometry + 0x210);
    for (int i = 0; i < 8; ++i)
        wr<void*>(F.geometry, 0x48 + i * 8, F.geometry + 0x220 + i * 0x10);
    wr<void*>(F.geometry, 0xA0, F.morph);
    wr<void*>(F.morph, 0, nullptr);
    F.colModel[0x29] = 0;
    wr<void*>(F.colModel, 0x30, nullptr);
    wr<int16_t>(F.colData, 4, 2);
    wr<void*>(F.colData, 8, F.colData + 0x100);
    wr<void*>(F.colData, 0x10, F.colData + 0x110);
    wr<void*>(F.colData, 0x18, F.colData + 0x120);
    wr<void*>(F.colData, 0x20, F.colData + 0x130);
    wr<void*>(F.colData, 0x28, F.colData + 0x140);
    wr<void*>(F.colData, 0x30, F.colData + 0x200);
    wr<void*>(F.colData, 0x200 + 40, nullptr);
    F.pedVtable[0] = nullptr;
    F.pedVtable[1] = reinterpret_cast<void*>(&recPedDtor);
    F.pedVtable[2] = nullptr;
    F.pedVtable[3] = nullptr;
    std::memcpy(F.script + 0x10, "other", 6);
    F.activeScripts = F.script;
    wr<void*>(F.strikeData, 8, F.camera);
    wr<void*>(F.strikeModel, 0x30, F.camera);
    wr<int32_t>(F.pedAttractor, 4, 123);
    std::strcpy(F.aDatFile, "OLD");
    F.density = 2.5f; F.lod = 111.0f; F.timeStep = 25.0f;
    F.wind = 77; F.deadTimer = 555; F.skipSave = 9; F.gameTxdSlot = 33;
    F.currLevel = 3; F.currArea = 5;
    F.playerInFocus = 1; F.bCredits = 1; F.bDoing = 1; F.bLoading = 0;
    F.skipFrame = 0; F.gbLA = 1; F.gbLANo = 1; F.loadingActive = 0;
    F.codePause = 0; F.userPause = 0; F.msFailed = 0; F.cutProc = 0;
    F.cutRun = 0; F.forceLights = 1; F.bMission = 1;
}

void setPool(Fixture& F, bool building, int count, int liveMask, int rwMask) {
    Pool& p = building ? F.buildingPool : F.dummyPool;
    p.count = count;
    for (int i = 0; i < 16; ++i) {
        int8_t& flag = building ? F.buildingFlags[i] : F.dummyFlags[i];
        flag = (liveMask >> i & 1) ? 0 : -1;
        unsigned char* ent = building ? F.buildingEnts[i] : F.dummyEnts[i];
        wr<void*>(ent, 0x20, (rwMask >> i & 1) ? (void*)F.entityAtomic : nullptr);
    }
}
void setPed(Fixture& F, int i, bool present) {
    wr<void*>(F.players, i * 0x1D8, present ? (void*)F.peds[i] : nullptr);
    wr<void*>(F.peds[i], 0, F.pedVtable);
}

// ------------------------------------------------------- GOT perekam
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return slots;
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
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(base + rel->r_offset));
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
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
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

constexpr uint32_t kM_once = 1u << 0;
constexpr uint32_t kM_shutdownRW = 1u << 1;
constexpr uint32_t kM_final = 1u << 2;
constexpr uint32_t kM_initialise = 1u << 3;
constexpr uint32_t kM_shutdown = 1u << 4;
constexpr uint32_t kM_reinit = 1u << 5;
constexpr uint32_t kM_shutdownRestart = 1u << 6;
constexpr uint32_t kM_tidy = 1u << 7;
constexpr uint32_t kM_initRestarting = 1u << 8;
constexpr uint32_t kM_process = 1u << 9;
constexpr uint32_t kM_moveCol = 1u << 10;
constexpr uint32_t kM_moveGeom = 1u << 11;
constexpr uint32_t kM_tidyModel = 1u << 12;
constexpr uint32_t kM_drastic = 1u << 13;
constexpr uint32_t kM_processTidy = 1u << 14;

struct Sink { const char* mangled; void* fn; uint32_t mask; };
const Sink kSinks[] = {
    {"_ZN17BoneNodeManager_c4ExitEv", reinterpret_cast<void*>(&rec_BoneNodeManager_c_Exit), kM_shutdown},
    {"_ZN17BoneNodeManager_c5ResetEv", reinterpret_cast<void*>(&rec_BoneNodeManager_c_Reset), kM_shutdownRestart|kM_initRestarting},
    {"_ZN14BreakManager_c4ExitEv", reinterpret_cast<void*>(&rec_BreakManager_c_Exit), kM_shutdown},
    {"_ZN14BreakManager_c8ResetAllEv", reinterpret_cast<void*>(&rec_BreakManager_c_ResetAll), kM_shutdownRestart|kM_initRestarting},
    {"_ZN14BreakManager_c6UpdateEf", reinterpret_cast<void*>(&rec_BreakManager_c_Update), kM_process},
    {"_ZN19CAnimBlendHierarchy10MoveMemoryEv", reinterpret_cast<void*>(&rec_CAnimBlendHierarchy_MoveMemory), kM_processTidy},
    {"_ZN12CAnimManager10InitialiseEv", reinterpret_cast<void*>(&rec_CAnimManager_Initialise), kM_initialise},
    {"_ZN12CAnimManager13LoadAnimFilesEv", reinterpret_cast<void*>(&rec_CAnimManager_LoadAnimFiles), kM_initialise},
    {"_ZN12CAnimManager8ShutdownEv", reinterpret_cast<void*>(&rec_CAnimManager_Shutdown), kM_shutdown},
    {"_ZN12CAudioEngine17ResetSoundEffectsEv", reinterpret_cast<void*>(&rec_CAudioEngine_ResetSoundEffects), kM_initRestarting},
    {"_ZN12CAudioEngine15ResetStatisticsEv", reinterpret_cast<void*>(&rec_CAudioEngine_ResetStatistics), kM_reinit|kM_initRestarting},
    {"_ZN12CAudioEngine7RestartEv", reinterpret_cast<void*>(&rec_CAudioEngine_Restart), kM_initRestarting},
    {"_ZN11CAudioZones4InitEv", reinterpret_cast<void*>(&rec_CAudioZones_Init), kM_initialise},
    {"_ZN11CAudioZones6UpdateEb7CVector", reinterpret_cast<void*>(&rec_CAudioZones_Update), kM_process},
    {"_ZN6CBirds4InitEv", reinterpret_cast<void*>(&rec_CBirds_Init), kM_initialise},
    {"_ZN6CBirds8ShutdownEv", reinterpret_cast<void*>(&rec_CBirds_Shutdown), kM_shutdown},
    {"_ZN6CBirds6UpdateEv", reinterpret_cast<void*>(&rec_CBirds_Update), kM_process},
    {"_ZN7CBridge4InitEv", reinterpret_cast<void*>(&rec_CBridge_Init), kM_initialise},
    {"_ZN7CBridge6UpdateEv", reinterpret_cast<void*>(&rec_CBridge_Update), kM_process},
    {"_ZN7CCamera4InitEv", reinterpret_cast<void*>(&rec_CCamera_Init), kM_reinit|kM_initRestarting},
    {"_ZN7CCamera7ProcessEv", reinterpret_cast<void*>(&rec_CCamera_Process), kM_initialise|kM_reinit|kM_initRestarting|kM_process},
    {"_ZN7CCamera13SetFadeColourEhhh", reinterpret_cast<void*>(&rec_CCamera_SetFadeColour), kM_initRestarting},
    {"_ZN7CCamera11SetRwCameraEP8RwCamera", reinterpret_cast<void*>(&rec_CCamera_SetRwCamera), kM_reinit|kM_initRestarting},
    {"_ZN8CCarCtrl18GenerateRandomCarsEv", reinterpret_cast<void*>(&rec_CCarCtrl_GenerateRandomCars), kM_process},
    {"_ZN8CCarCtrl4InitEv", reinterpret_cast<void*>(&rec_CCarCtrl_Init), kM_initialise},
    {"_ZN8CCarCtrl23PruneVehiclesOfInterestEv", reinterpret_cast<void*>(&rec_CCarCtrl_PruneVehiclesOfInterest), kM_process},
    {"_ZN8CCarCtrl6ReInitEv", reinterpret_cast<void*>(&rec_CCarCtrl_ReInit), kM_reinit|kM_initRestarting},
    {"_ZN8CCarCtrl27RemoveCarsIfThePoolGetsFullEv", reinterpret_cast<void*>(&rec_CCarCtrl_RemoveCarsIfThePoolGetsFull), kM_process},
    {"_ZN8CCarCtrl17RemoveDistantCarsEv", reinterpret_cast<void*>(&rec_CCarCtrl_RemoveDistantCars), kM_process},
    {"_ZN14CCarFXRenderer8ShutdownEv", reinterpret_cast<void*>(&rec_CCarFXRenderer_Shutdown), kM_shutdown},
    {"_ZN6CCheat8DoCheatsEv", reinterpret_cast<void*>(&rec_CCheat_DoCheats), kM_process},
    {"_ZN6CCheat16ProcessAllCheatsEv", reinterpret_cast<void*>(&rec_CCheat_ProcessAllCheats), kM_process},
    {"_ZN6CCheat11ResetCheatsEv", reinterpret_cast<void*>(&rec_CCheat_ResetCheats), kM_initialise},
    {"_ZN6CClock10InitialiseEj", reinterpret_cast<void*>(&rec_CClock_Initialise), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN6CClock6UpdateEv", reinterpret_cast<void*>(&rec_CClock_Update), kM_process},
    {"_ZN8CClothes4InitEv", reinterpret_cast<void*>(&rec_CClothes_Init), kM_initialise},
    {"_ZN7CClouds4InitEv", reinterpret_cast<void*>(&rec_CClouds_Init), kM_initialise},
    {"_ZN7CClouds8ShutdownEv", reinterpret_cast<void*>(&rec_CClouds_Shutdown), kM_shutdown},
    {"_ZN7CClouds6UpdateEv", reinterpret_cast<void*>(&rec_CClouds_Update), kM_process},
    {"_ZN9CColAccel8endCacheEv", reinterpret_cast<void*>(&rec_CColAccel_endCache), kM_initialise},
    {"_ZN9CColAccel10startCacheEv", reinterpret_cast<void*>(&rec_CColAccel_startCache), kM_initialise},
    {"_ZN14CCollisionData10GetLinkPtrEv", reinterpret_cast<void*>(&rec_CCollisionData_GetLinkPtr), kM_moveCol},
    {"_ZN10CCollision4InitEv", reinterpret_cast<void*>(&rec_CCollision_Init), kM_initialise},
    {"_ZN10CCollision8ShutdownEv", reinterpret_cast<void*>(&rec_CCollision_Shutdown), kM_shutdown},
    {"_ZN10CCollision25SortOutCollisionAfterLoadEv", reinterpret_cast<void*>(&rec_CCollision_SortOutCollisionAfterLoad), kM_initRestarting},
    {"_ZN10CCollision6UpdateEv", reinterpret_cast<void*>(&rec_CCollision_Update), kM_process},
    {"_ZN14CConversations5ClearEv", reinterpret_cast<void*>(&rec_CConversations_Clear), kM_initialise|kM_shutdownRestart|kM_initRestarting},
    {"_ZN14CConversations6UpdateEv", reinterpret_cast<void*>(&rec_CConversations_Update), kM_process},
    {"_ZN8CCoronas12DoSunAndMoonEv", reinterpret_cast<void*>(&rec_CCoronas_DoSunAndMoon), kM_process},
    {"_ZN8CCoronas4InitEv", reinterpret_cast<void*>(&rec_CCoronas_Init), kM_initialise},
    {"_ZN8CCoronas8ShutdownEv", reinterpret_cast<void*>(&rec_CCoronas_Shutdown), kM_shutdown},
    {"_ZN8CCoronas6UpdateEv", reinterpret_cast<void*>(&rec_CCoronas_Update), kM_process},
    {"_ZN6CCover4InitEv", reinterpret_cast<void*>(&rec_CCover_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN6CCover6UpdateEv", reinterpret_cast<void*>(&rec_CCover_Update), kM_process},
    {"_ZN7CCranes10InitCranesEv", reinterpret_cast<void*>(&rec_CCranes_InitCranes), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN7CCranes12UpdateCranesEv", reinterpret_cast<void*>(&rec_CCranes_UpdateCranes), kM_process},
    {"_ZN13CCreepingFire6UpdateEv", reinterpret_cast<void*>(&rec_CCreepingFire_Update), kM_process},
    {"_ZN10CCullZones4InitEv", reinterpret_cast<void*>(&rec_CCullZones_Init), kM_initialise},
    {"_ZN10CCullZones6UpdateEv", reinterpret_cast<void*>(&rec_CCullZones_Update), kM_process},
    {"_ZN23CCustomBuildingRenderer8ShutdownEv", reinterpret_cast<void*>(&rec_CCustomBuildingRenderer_Shutdown), kM_shutdown},
    {"_ZN23CCustomBuildingRenderer6UpdateEv", reinterpret_cast<void*>(&rec_CCustomBuildingRenderer_Update), kM_process},
    {"_ZN18CCustomCarPlateMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CCustomCarPlateMgr_Initialise), kM_initialise},
    {"_ZN18CCustomCarPlateMgr8ShutdownEv", reinterpret_cast<void*>(&rec_CCustomCarPlateMgr_Shutdown), kM_shutdown},
    {"_ZN18CCustomRoadsignMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CCustomRoadsignMgr_Initialise), kM_initialise},
    {"_ZN18CCustomRoadsignMgr8ShutdownEv", reinterpret_cast<void*>(&rec_CCustomRoadsignMgr_Shutdown), kM_shutdown},
    {"_ZN12CCutsceneMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CCutsceneMgr_Initialise), kM_initialise},
    {"_ZN12CCutsceneMgr8ShutdownEv", reinterpret_cast<void*>(&rec_CCutsceneMgr_Shutdown), kM_shutdown},
    {"_ZN12CCutsceneMgr6UpdateEv", reinterpret_cast<void*>(&rec_CCutsceneMgr_Update), kM_process},
    {"_ZN7CDarkel4InitEv", reinterpret_cast<void*>(&rec_CDarkel_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN7CDarkel6UpdateEv", reinterpret_cast<void*>(&rec_CDarkel_Update), kM_process},
    {"_ZN6CDebug19DebugInitTextBufferEv", reinterpret_cast<void*>(&rec_CDebug_DebugInitTextBuffer), kM_initialise},
    {"_ZN29CDecisionMakerTypesFileLoader7ReStartEv", reinterpret_cast<void*>(&rec_CDecisionMakerTypesFileLoader_ReStart), kM_reinit|kM_initRestarting},
    {"_ZN5CDraw6SetFOVEfb", reinterpret_cast<void*>(&rec_CDraw_SetFOV), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN17CEntryExitManager4InitEv", reinterpret_cast<void*>(&rec_CEntryExitManager_Init), kM_initialise},
    {"_ZN17CEntryExitManager22PostEntryExitsCreationEv", reinterpret_cast<void*>(&rec_CEntryExitManager_PostEntryExitsCreation), kM_initialise},
    {"_ZN17CEntryExitManager8ShutdownEv", reinterpret_cast<void*>(&rec_CEntryExitManager_Shutdown), kM_shutdown},
    {"_ZN17CEntryExitManager18ShutdownForRestartEv", reinterpret_cast<void*>(&rec_CEntryExitManager_ShutdownForRestart), kM_shutdownRestart|kM_initRestarting},
    {"_ZN17CEntryExitManager6UpdateEv", reinterpret_cast<void*>(&rec_CEntryExitManager_Update), kM_process},
    {"_ZN11CFileLoader9LoadLevelEPKc", reinterpret_cast<void*>(&rec_CFileLoader_LoadLevel), kM_initialise},
    {"_ZN8CFileMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CFileMgr_Initialise), kM_once},
    {"_ZN12CFireManager4InitEv", reinterpret_cast<void*>(&rec_CFireManager_Init), kM_reinit|kM_initRestarting},
    {"_ZN12CFireManager8ShutdownEv", reinterpret_cast<void*>(&rec_CFireManager_Shutdown), kM_shutdownRestart|kM_initRestarting},
    {"_ZN12CFireManager6UpdateEv", reinterpret_cast<void*>(&rec_CFireManager_Update), kM_process},
    {"_ZN5CFont12InitPerFrameEv", reinterpret_cast<void*>(&rec_CFont_InitPerFrame), kM_process},
    {"_ZN5CFont8ShutdownEv", reinterpret_cast<void*>(&rec_CFont_Shutdown), kM_shutdownRW},
    {"_ZN10CGameLogic9ClearSkipEb", reinterpret_cast<void*>(&rec_CGameLogic_ClearSkip), kM_shutdownRestart|kM_initRestarting},
    {"_ZN10CGameLogic17InitAtStartOfGameEv", reinterpret_cast<void*>(&rec_CGameLogic_InitAtStartOfGame), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN10CGameLogic6UpdateEv", reinterpret_cast<void*>(&rec_CGameLogic_Update), kM_process},
    {"_ZN9CGangWars17InitAtStartOfGameEv", reinterpret_cast<void*>(&rec_CGangWars_InitAtStartOfGame), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN9CGangWars6UpdateEv", reinterpret_cast<void*>(&rec_CGangWars_Update), kM_process},
    {"_ZN6CGangs10InitialiseEv", reinterpret_cast<void*>(&rec_CGangs_Initialise), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN8CGarages4InitEv", reinterpret_cast<void*>(&rec_CGarages_Init), kM_initialise},
    {"_ZN8CGarages17Init_AfterRestartEv", reinterpret_cast<void*>(&rec_CGarages_Init_AfterRestart), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN8CGarages8ShutdownEv", reinterpret_cast<void*>(&rec_CGarages_Shutdown), kM_shutdown},
    {"_ZN8CGarages6UpdateEv", reinterpret_cast<void*>(&rec_CGarages_Update), kM_process},
    {"_ZN19CGenericGameStorage11GenericLoadERb", reinterpret_cast<void*>(&rec_CGenericGameStorage_GenericLoad), kM_initRestarting},
    {"_ZN19CGenericGameStorage28InitRadioStationPositionListEv", reinterpret_cast<void*>(&rec_CGenericGameStorage_InitRadioStationPositionList), kM_initRestarting},
    {"_ZN19CGenericGameStorage19RestoreForStartLoadEv", reinterpret_cast<void*>(&rec_CGenericGameStorage_RestoreForStartLoad), kM_initRestarting},
    {"_ZN6CGlass4InitEv", reinterpret_cast<void*>(&rec_CGlass_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN6CGlass6UpdateEv", reinterpret_cast<void*>(&rec_CGlass_Update), kM_process},
    {"_ZN14CGrassRenderer8ShutdownEv", reinterpret_cast<void*>(&rec_CGrassRenderer_Shutdown), kM_shutdown},
    {"_ZN8CGridRef4InitEv", reinterpret_cast<void*>(&rec_CGridRef_Init), kM_initialise},
    {"_ZN4CHID6UpdateEv", reinterpret_cast<void*>(&rec_CHID_Update), kM_process},
    {"_ZN5CHeli9InitHelisEv", reinterpret_cast<void*>(&rec_CHeli_InitHelis), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN5CHeli11UpdateHelisEv", reinterpret_cast<void*>(&rec_CHeli_UpdateHelis), kM_process},
    {"_ZN4CHud12ReInitialiseEv", reinterpret_cast<void*>(&rec_CHud_ReInitialise), kM_shutdown|kM_reinit|kM_initRestarting},
    {"_ZN4CHud8ShutdownEv", reinterpret_cast<void*>(&rec_CHud_Shutdown), kM_shutdownRW},
    {"_ZN24CInformFriendsEventQueue5FlushEv", reinterpret_cast<void*>(&rec_CInformFriendsEventQueue_Flush), kM_shutdown},
    {"_ZN24CInformFriendsEventQueue4InitEv", reinterpret_cast<void*>(&rec_CInformFriendsEventQueue_Init), kM_initialise},
    {"_ZN22CInformGroupEventQueue5FlushEv", reinterpret_cast<void*>(&rec_CInformGroupEventQueue_Flush), kM_shutdown},
    {"_ZN22CInformGroupEventQueue4InitEv", reinterpret_cast<void*>(&rec_CInformGroupEventQueue_Init), kM_initialise},
    {"_ZN8CIniFile11LoadIniFileEv", reinterpret_cast<void*>(&rec_CIniFile_LoadIniFile), kM_initialise},
    {"_ZN18CInterestingEvents21ScanForNearbyEntitiesEv", reinterpret_cast<void*>(&rec_CInterestingEvents_ScanForNearbyEntities), kM_process},
    {"_ZN12CLoadMonitor10BeginFrameEv", reinterpret_cast<void*>(&rec_CLoadMonitor_BeginFrame), kM_process},
    {"_ZN12CLoadMonitor8EndFrameEv", reinterpret_cast<void*>(&rec_CLoadMonitor_EndFrame), kM_process},
    {"_ZN14CLoadingScreen15DisplayPCScreenEv", reinterpret_cast<void*>(&rec_CLoadingScreen_DisplayPCScreen), kM_initRestarting},
    {"_ZN14CLoadingScreen8ShutdownEb", reinterpret_cast<void*>(&rec_CLoadingScreen_Shutdown), kM_shutdownRW},
    {"_ZN13CLocalisation10InitialiseEv", reinterpret_cast<void*>(&rec_CLocalisation_Initialise), kM_once},
    {"_ZN6CMBlur15MotionBlurCloseEv", reinterpret_cast<void*>(&rec_CMBlur_MotionBlurClose), kM_shutdown},
    {"_ZN6CMaths15InitMathsTablesEv", reinterpret_cast<void*>(&rec_CMaths_InitMathsTables), kM_initialise},
    {"_ZN10CMemoryMgr4InitEv", reinterpret_cast<void*>(&rec_CMemoryMgr_Init), kM_once},
    {"_ZN10CMemoryMgr10MoveMemoryEPv", reinterpret_cast<void*>(&rec_CMemoryMgr_MoveMemory), kM_shutdownRestart|kM_tidy|kM_initRestarting|kM_moveCol|kM_moveGeom|kM_tidyModel|kM_drastic|kM_processTidy},
    {"_ZN12CMenuManager13MessageScreenEPcbb", reinterpret_cast<void*>(&rec_CMenuManager_MessageScreen), kM_initRestarting},
    {"_ZN12CMenuManager14UnloadTexturesEv", reinterpret_cast<void*>(&rec_CMenuManager_UnloadTextures), kM_shutdownRestart|kM_initRestarting},
    {"_ZN11CMenuSystem10InitialiseEv", reinterpret_cast<void*>(&rec_CMenuSystem_Initialise), kM_reinit|kM_initRestarting},
    {"_ZN9CMessages31ClearAllMessagesDisplayedByGameEh", reinterpret_cast<void*>(&rec_CMessages_ClearAllMessagesDisplayedByGame), kM_initialise},
    {"_ZN9CMessages4InitEv", reinterpret_cast<void*>(&rec_CMessages_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN10CModelInfo10InitialiseEv", reinterpret_cast<void*>(&rec_CModelInfo_Initialise), kM_initialise},
    {"_ZN10CModelInfo8ShutDownEv", reinterpret_cast<void*>(&rec_CModelInfo_ShutDown), kM_shutdown},
    {"_ZN13CMovingThings4InitEv", reinterpret_cast<void*>(&rec_CMovingThings_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN13CMovingThings8ShutdownEv", reinterpret_cast<void*>(&rec_CMovingThings_Shutdown), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN13CMovingThings6UpdateEv", reinterpret_cast<void*>(&rec_CMovingThings_Update), kM_process},
    {"_ZN10COcclusion4InitEv", reinterpret_cast<void*>(&rec_COcclusion_Init), kM_initialise},
    {"_ZN4CPad5ClearEbb", reinterpret_cast<void*>(&rec_CPad_Clear), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN4CPad6GetPadEi", reinterpret_cast<void*>(&rec_CPad_GetPad), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN4CPad10InitialiseEv", reinterpret_cast<void*>(&rec_CPad_Initialise), kM_once},
    {"_ZN4CPad10UpdatePadsEv", reinterpret_cast<void*>(&rec_CPad_UpdatePads), kM_process},
    {"_ZN9CPathFind23AllocatePathFindInfoMemEv", reinterpret_cast<void*>(&rec_CPathFind_AllocatePathFindInfoMem), kM_initialise},
    {"_ZN9CPathFind4InitEv", reinterpret_cast<void*>(&rec_CPathFind_Init), kM_initialise},
    {"_ZN9CPathFind15PreparePathDataEv", reinterpret_cast<void*>(&rec_CPathFind_PreparePathData), kM_initialise},
    {"_ZN9CPathFind6ReInitEv", reinterpret_cast<void*>(&rec_CPathFind_ReInit), kM_reinit|kM_initRestarting},
    {"_ZN9CPathFind8ShutdownEv", reinterpret_cast<void*>(&rec_CPathFind_Shutdown), kM_final},
    {"_ZN9CPathFind15UpdateStreamingEb", reinterpret_cast<void*>(&rec_CPathFind_UpdateStreaming), kM_process},
    {"_ZN10CPedGroups18CleanUpForShutDownEv", reinterpret_cast<void*>(&rec_CPedGroups_CleanUpForShutDown), kM_shutdown},
    {"_ZN10CPedGroups4InitEv", reinterpret_cast<void*>(&rec_CPedGroups_Init), kM_initialise},
    {"_ZN9CPedStats8ShutdownEv", reinterpret_cast<void*>(&rec_CPedStats_Shutdown), kM_final},
    {"_ZN25CPedToPlayerConversations5ClearEv", reinterpret_cast<void*>(&rec_CPedToPlayerConversations_Clear), kM_initialise|kM_shutdownRestart|kM_initRestarting},
    {"_ZN25CPedToPlayerConversations6UpdateEv", reinterpret_cast<void*>(&rec_CPedToPlayerConversations_Update), kM_process},
    {"_ZN8CPedType8ShutdownEv", reinterpret_cast<void*>(&rec_CPedType_Shutdown), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN4CPed10InitialiseEv", reinterpret_cast<void*>(&rec_CPed_Initialise), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN8CPickups4InitEv", reinterpret_cast<void*>(&rec_CPickups_Init), kM_initialise},
    {"_ZN8CPickups6UpdateEv", reinterpret_cast<void*>(&rec_CPickups_Update), kM_process},
    {"_ZN10CPlaceable15InitMatrixArrayEv", reinterpret_cast<void*>(&rec_CPlaceable_InitMatrixArray), kM_initialise},
    {"_ZN6CPlane29InitPlaneGenerationAndRemovalEv", reinterpret_cast<void*>(&rec_CPlane_InitPlaneGenerationAndRemoval), kM_initRestarting},
    {"_ZN9CPlantMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CPlantMgr_Initialise), kM_initialise},
    {"_ZN9CPlantMgr8ShutdownEv", reinterpret_cast<void*>(&rec_CPlantMgr_Shutdown), kM_shutdown},
    {"_ZN9CPlantMgr6UpdateERK7CVector", reinterpret_cast<void*>(&rec_CPlantMgr_Update), kM_process},
    {"_ZN11CPlayerInfo5ClearEv", reinterpret_cast<void*>(&rec_CPlayerInfo_Clear), kM_initialise|kM_shutdown|kM_reinit|kM_shutdownRestart|kM_initRestarting},
    {"_ZN11CPlayerInfo16DeletePlayerSkinEv", reinterpret_cast<void*>(&rec_CPlayerInfo_DeletePlayerSkin), kM_shutdownRW},
    {"_ZN11CPlayerInfo14LoadPlayerSkinEv", reinterpret_cast<void*>(&rec_CPlayerInfo_LoadPlayerSkin), kM_initialise},
    {"_ZN11CPlayerSkin8ShutdownEv", reinterpret_cast<void*>(&rec_CPlayerSkin_Shutdown), kM_shutdownRW},
    {"_ZN6CPools10InitialiseEv", reinterpret_cast<void*>(&rec_CPools_Initialise), kM_initialise},
    {"_ZN6CPools8ShutDownEv", reinterpret_cast<void*>(&rec_CPools_ShutDown), kM_shutdown},
    {"_ZN9CPopCycle10InitialiseEv", reinterpret_cast<void*>(&rec_CPopCycle_Initialise), kM_reinit|kM_initRestarting},
    {"_ZN9CPopCycle6UpdateEv", reinterpret_cast<void*>(&rec_CPopCycle_Update), kM_process},
    {"_ZN11CPopulation10InitialiseEv", reinterpret_cast<void*>(&rec_CPopulation_Initialise), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN11CPopulation6UpdateEb", reinterpret_cast<void*>(&rec_CPopulation_Update), kM_process},
    {"_ZN12CPostEffects5CloseEv", reinterpret_cast<void*>(&rec_CPostEffects_Close), kM_shutdownRW},
    {"_ZN12CPostEffects21ScriptResetForEffectsEv", reinterpret_cast<void*>(&rec_CPostEffects_ScriptResetForEffects), kM_reinit|kM_initRestarting},
    {"_ZN12CPostEffects6UpdateEv", reinterpret_cast<void*>(&rec_CPostEffects_Update), kM_process},
    {"_ZN18CPtrListDoubleLink5FlushEv", reinterpret_cast<void*>(&rec_CPtrListDoubleLink_Flush), kM_shutdown},
    {"_ZN13CQuadTreeNode8InitPoolEv", reinterpret_cast<void*>(&rec_CQuadTreeNode_InitPool), kM_initialise},
    {"_ZN5CRGBAC1Ehhhh", reinterpret_cast<void*>(&rec_CRGBA_CRGBA), kM_initRestarting},
    {"_ZN6CRadar10InitialiseEv", reinterpret_cast<void*>(&rec_CRadar_Initialise), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN6CRadar12LoadTexturesEv", reinterpret_cast<void*>(&rec_CRadar_LoadTextures), kM_initialise},
    {"_ZN6CRadar19RemoveRadarSectionsEv", reinterpret_cast<void*>(&rec_CRadar_RemoveRadarSections), kM_shutdownRestart|kM_initRestarting},
    {"_ZN6CRadar8ShutdownEv", reinterpret_cast<void*>(&rec_CRadar_Shutdown), kM_shutdown},
    {"_ZN22CRealTimeShadowManager4ExitEv", reinterpret_cast<void*>(&rec_CRealTimeShadowManager_Exit), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN22CRealTimeShadowManager4InitEv", reinterpret_cast<void*>(&rec_CRealTimeShadowManager_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN11CReferences4InitEv", reinterpret_cast<void*>(&rec_CReferences_Init), kM_initialise},
    {"_ZN9CRenderer4InitEv", reinterpret_cast<void*>(&rec_CRenderer_Init), kM_initialise},
    {"_ZN9CRenderer8ShutdownEv", reinterpret_cast<void*>(&rec_CRenderer_Shutdown), kM_shutdown},
    {"_ZN8CRestart10InitialiseEv", reinterpret_cast<void*>(&rec_CRestart_Initialise), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN11CRoadBlocks18GenerateRoadBlocksEv", reinterpret_cast<void*>(&rec_CRoadBlocks_GenerateRoadBlocks), kM_process},
    {"_ZN11CRoadBlocks4InitEv", reinterpret_cast<void*>(&rec_CRoadBlocks_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN6CRopes4InitEv", reinterpret_cast<void*>(&rec_CRopes_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN6CRopes8ShutdownEv", reinterpret_cast<void*>(&rec_CRopes_Shutdown), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN6CRopes6UpdateEv", reinterpret_cast<void*>(&rec_CRopes_Update), kM_process},
    {"_ZN10CSetPieces4InitEv", reinterpret_cast<void*>(&rec_CSetPieces_Init), kM_initialise|kM_shutdownRestart|kM_initRestarting},
    {"_ZN10CSetPieces6UpdateEv", reinterpret_cast<void*>(&rec_CSetPieces_Update), kM_process},
    {"_ZN8CShadows4InitEv", reinterpret_cast<void*>(&rec_CShadows_Init), kM_initialise},
    {"_ZN8CShadows8ShutdownEv", reinterpret_cast<void*>(&rec_CShadows_Shutdown), kM_shutdown},
    {"_ZN8CShadows22UpdatePermanentShadowsEv", reinterpret_cast<void*>(&rec_CShadows_UpdatePermanentShadows), kM_process},
    {"_ZN9CShopping4InitEv", reinterpret_cast<void*>(&rec_CShopping_Init), kM_initialise},
    {"_ZN9CShopping18ShutdownForRestartEv", reinterpret_cast<void*>(&rec_CShopping_ShutdownForRestart), kM_shutdownRestart|kM_initRestarting},
    {"_ZN10CSkidmarks5ClearEv", reinterpret_cast<void*>(&rec_CSkidmarks_Clear), kM_reinit|kM_initRestarting},
    {"_ZN10CSkidmarks4InitEv", reinterpret_cast<void*>(&rec_CSkidmarks_Init), kM_initialise},
    {"_ZN10CSkidmarks8ShutdownEv", reinterpret_cast<void*>(&rec_CSkidmarks_Shutdown), kM_shutdown},
    {"_ZN10CSkidmarks6UpdateEv", reinterpret_cast<void*>(&rec_CSkidmarks_Update), kM_process},
    {"_ZN10CSpecialFX4InitEv", reinterpret_cast<void*>(&rec_CSpecialFX_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN10CSpecialFX8ShutdownEv", reinterpret_cast<void*>(&rec_CSpecialFX_Shutdown), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN10CSpecialFX6UpdateEv", reinterpret_cast<void*>(&rec_CSpecialFX_Update), kM_process},
    {"_ZN9CSprite2d12InitPerFrameEv", reinterpret_cast<void*>(&rec_CSprite2d_InitPerFrame), kM_process},
    {"_ZN9CSprite2d16SetRecipNearClipEv", reinterpret_cast<void*>(&rec_CSprite2d_SetRecipNearClip), kM_process},
    {"_ZN6CStats4InitEv", reinterpret_cast<void*>(&rec_CStats_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN10CStreaming15DisableCopBikesEb", reinterpret_cast<void*>(&rec_CStreaming_DisableCopBikes), kM_reinit|kM_initRestarting},
    {"_ZN10CStreaming13InitImageListEv", reinterpret_cast<void*>(&rec_CStreaming_InitImageList), kM_initialise},
    {"_ZN10CStreaming22LoadAllRequestedModelsEb", reinterpret_cast<void*>(&rec_CStreaming_LoadAllRequestedModels), kM_initialise|kM_drastic},
    {"_ZN10CStreaming15LoadInitialPedsEv", reinterpret_cast<void*>(&rec_CStreaming_LoadInitialPeds), kM_initialise},
    {"_ZN10CStreaming19LoadInitialVehiclesEv", reinterpret_cast<void*>(&rec_CStreaming_LoadInitialVehicles), kM_initialise},
    {"_ZN10CStreaming18LoadInitialWeaponsEv", reinterpret_cast<void*>(&rec_CStreaming_LoadInitialWeapons), kM_initialise},
    {"_ZN10CStreaming6ReInitEv", reinterpret_cast<void*>(&rec_CStreaming_ReInit), kM_shutdownRestart|kM_initRestarting},
    {"_ZN10CStreaming11ReadIniFileEv", reinterpret_cast<void*>(&rec_CStreaming_ReadIniFile), kM_initialise},
    {"_ZN10CStreaming18RemoveBigBuildingsEv", reinterpret_cast<void*>(&rec_CStreaming_RemoveBigBuildings), kM_initRestarting},
    {"_ZN10CStreaming28RemoveInappropriatePedModelsEv", reinterpret_cast<void*>(&rec_CStreaming_RemoveInappropriatePedModels), kM_reinit|kM_initRestarting},
    {"_ZN10CStreaming8ShutdownEv", reinterpret_cast<void*>(&rec_CStreaming_Shutdown), kM_shutdown},
    {"_ZN10CStreaming6UpdateEv", reinterpret_cast<void*>(&rec_CStreaming_Update), kM_process},
    {"_ZN17CStuntJumpManager4InitEv", reinterpret_cast<void*>(&rec_CStuntJumpManager_Init), kM_initialise},
    {"_ZN17CStuntJumpManager8ShutdownEv", reinterpret_cast<void*>(&rec_CStuntJumpManager_Shutdown), kM_shutdown},
    {"_ZN17CStuntJumpManager18ShutdownForRestartEv", reinterpret_cast<void*>(&rec_CStuntJumpManager_ShutdownForRestart), kM_shutdownRestart|kM_initRestarting},
    {"_ZN17CStuntJumpManager6UpdateEv", reinterpret_cast<void*>(&rec_CStuntJumpManager_Update), kM_process},
    {"_ZN11CTagManager4InitEv", reinterpret_cast<void*>(&rec_CTagManager_Init), kM_initialise},
    {"_ZN11CTagManager18ShutdownForRestartEv", reinterpret_cast<void*>(&rec_CTagManager_ShutdownForRestart), kM_shutdownRestart|kM_initRestarting},
    {"_ZN14CTaskSequences18CleanUpForShutdownEv", reinterpret_cast<void*>(&rec_CTaskSequences_CleanUpForShutdown), kM_shutdown},
    {"_ZN16CTaskSimpleClimb8ShutdownEv", reinterpret_cast<void*>(&rec_CTaskSimpleClimb_Shutdown), kM_shutdown},
    {"_ZN16CTaskSimpleFight13LoadMeleeDataEv", reinterpret_cast<void*>(&rec_CTaskSimpleFight_LoadMeleeData), kM_initialise},
    {"_ZN14CTempColModels8ShutdownEv", reinterpret_cast<void*>(&rec_CTempColModels_Shutdown), kM_final},
    {"_ZN5CText6UnloadEh", reinterpret_cast<void*>(&rec_CText_Unload), kM_final},
    {"_ZN17CTheCarGenerators4InitEv", reinterpret_cast<void*>(&rec_CTheCarGenerators_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN17CTheCarGenerators7ProcessEv", reinterpret_cast<void*>(&rec_CTheCarGenerators_Process), kM_process},
    {"_ZN11CTheScripts4InitEv", reinterpret_cast<void*>(&rec_CTheScripts_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN11CTheScripts18IsPlayerOnAMissionEv", reinterpret_cast<void*>(&rec_CTheScripts_IsPlayerOnAMission), kM_process},
    {"_ZN11CTheScripts7ProcessEv", reinterpret_cast<void*>(&rec_CTheScripts_Process), kM_initialise|kM_reinit|kM_initRestarting|kM_process},
    {"_ZN11CTheScripts29RemoveScriptTextureDictionaryEv", reinterpret_cast<void*>(&rec_CTheScripts_RemoveScriptTextureDictionary), kM_shutdown},
    {"_ZN11CTheScripts15StartTestScriptEv", reinterpret_cast<void*>(&rec_CTheScripts_StartTestScript), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN11CTheScripts17UndoBuildingSwapsEv", reinterpret_cast<void*>(&rec_CTheScripts_UndoBuildingSwaps), kM_shutdownRestart|kM_initRestarting},
    {"_ZN11CTheScripts30UndoEntityInvisibilitySettingsEv", reinterpret_cast<void*>(&rec_CTheScripts_UndoEntityInvisibilitySettings), kM_shutdownRestart|kM_initRestarting},
    {"_ZN9CTheZones4InitEv", reinterpret_cast<void*>(&rec_CTheZones_Init), kM_initialise},
    {"_ZN9CTheZones16PostZoneCreationEv", reinterpret_cast<void*>(&rec_CTheZones_PostZoneCreation), kM_initialise},
    {"_ZN9CTheZones18ResetZonesRevealedEv", reinterpret_cast<void*>(&rec_CTheZones_ResetZonesRevealed), kM_shutdownRestart|kM_initRestarting},
    {"_ZN9CTheZones6UpdateEv", reinterpret_cast<void*>(&rec_CTheZones_Update), kM_process},
    {"_ZN10CTimeCycle14InitForRestartEv", reinterpret_cast<void*>(&rec_CTimeCycle_InitForRestart), kM_initRestarting},
    {"_ZN10CTimeCycle10InitialiseEb", reinterpret_cast<void*>(&rec_CTimeCycle_Initialise), kM_reinit|kM_initRestarting},
    {"_ZN10CTimeCycle8ShutdownEv", reinterpret_cast<void*>(&rec_CTimeCycle_Shutdown), kM_shutdown},
    {"_ZN10CTimeCycle6UpdateEv", reinterpret_cast<void*>(&rec_CTimeCycle_Update), kM_process},
    {"_ZN6CTimer22GetCurrentTimeInCyclesEv", reinterpret_cast<void*>(&rec_CTimer_GetCurrentTimeInCycles), kM_process},
    {"_ZN6CTimer23GetCyclesPerMillisecondEv", reinterpret_cast<void*>(&rec_CTimer_GetCyclesPerMillisecond), kM_process},
    {"_ZN6CTimer10InitialiseEv", reinterpret_cast<void*>(&rec_CTimer_Initialise), kM_reinit|kM_initRestarting},
    {"_ZN6CTimer6ResumeEv", reinterpret_cast<void*>(&rec_CTimer_Resume), kM_shutdownRestart|kM_tidy|kM_initRestarting|kM_drastic},
    {"_ZN6CTimer8ShutdownEv", reinterpret_cast<void*>(&rec_CTimer_Shutdown), kM_shutdownRestart|kM_initRestarting},
    {"_ZN6CTimer4StopEv", reinterpret_cast<void*>(&rec_CTimer_Stop), kM_initRestarting},
    {"_ZN6CTimer7SuspendEv", reinterpret_cast<void*>(&rec_CTimer_Suspend), kM_shutdownRestart|kM_tidy|kM_initRestarting|kM_drastic},
    {"_ZN6CTimer6UpdateEv", reinterpret_cast<void*>(&rec_CTimer_Update), kM_initRestarting},
    {"_ZN15CTouchInterface5ClearEv", reinterpret_cast<void*>(&rec_CTouchInterface_Clear), kM_process},
    {"_ZN15CTouchInterface9DeleteAllEv", reinterpret_cast<void*>(&rec_CTouchInterface_DeleteAll), kM_shutdown},
    {"_ZN6CTrain10InitTrainsEv", reinterpret_cast<void*>(&rec_CTrain_InitTrains), kM_reinit|kM_initRestarting},
    {"_ZN6CTrain8ShutdownEv", reinterpret_cast<void*>(&rec_CTrain_Shutdown), kM_shutdown},
    {"_ZN6CTrain12UpdateTrainsEv", reinterpret_cast<void*>(&rec_CTrain_UpdateTrains), kM_process},
    {"_ZN9CTxdStore6AddRefEi", reinterpret_cast<void*>(&rec_CTxdStore_AddRef), kM_initialise},
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b", reinterpret_cast<void*>(&rec_CTxdStore_AddTxdSlot), kM_initialise},
    {"_ZN9CTxdStore6CreateEi", reinterpret_cast<void*>(&rec_CTxdStore_Create), kM_initialise},
    {"_ZN9CTxdStore11FindTxdSlotEPKc", reinterpret_cast<void*>(&rec_CTxdStore_FindTxdSlot), kM_shutdown},
    {"_ZN9CTxdStore12GameShutdownEv", reinterpret_cast<void*>(&rec_CTxdStore_GameShutdown), kM_shutdown},
    {"_ZN9CTxdStore7LoadTxdEiPKc", reinterpret_cast<void*>(&rec_CTxdStore_LoadTxd), kM_initialise},
    {"_ZN9CTxdStore13RemoveTxdSlotEi", reinterpret_cast<void*>(&rec_CTxdStore_RemoveTxdSlot), kM_shutdown},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", reinterpret_cast<void*>(&rec_CTxdStore_SetCurrentTxd), kM_initialise},
    {"_ZN9CTxdStore8ShutdownEv", reinterpret_cast<void*>(&rec_CTxdStore_Shutdown), kM_final},
    {"_ZN12CUserDisplay4InitEv", reinterpret_cast<void*>(&rec_CUserDisplay_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN12CUserDisplay7ProcessEv", reinterpret_cast<void*>(&rec_CUserDisplay_Process), kM_process},
    {"_ZN17CVehicleModelInfo27DeleteVehicleColourTexturesEv", reinterpret_cast<void*>(&rec_CVehicleModelInfo_DeleteVehicleColourTextures), kM_shutdown},
    {"_ZN17CVehicleModelInfo23ShutdownEnvironmentMapsEv", reinterpret_cast<void*>(&rec_CVehicleModelInfo_ShutdownEnvironmentMaps), kM_shutdown},
    {"_ZN17CVehicleModelInfo20ShutdownLightTextureEv", reinterpret_cast<void*>(&rec_CVehicleModelInfo_ShutdownLightTexture), kM_shutdown},
    {"_ZN17CVehicleRecording4InitEv", reinterpret_cast<void*>(&rec_CVehicleRecording_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN17CVehicleRecording8ShutDownEv", reinterpret_cast<void*>(&rec_CVehicleRecording_ShutDown), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN8CVehicle8ShutdownEv", reinterpret_cast<void*>(&rec_CVehicle_Shutdown), kM_shutdown},
    {"_ZN18CVisibilityPlugins8ShutdownEv", reinterpret_cast<void*>(&rec_CVisibilityPlugins_Shutdown), kM_shutdownRW},
    {"_ZN7CWanted25InitialiseStaticVariablesEv", reinterpret_cast<void*>(&rec_CWanted_InitialiseStaticVariables), kM_reinit|kM_initRestarting},
    {"_ZN7CWanted15UpdateEachFrameEv", reinterpret_cast<void*>(&rec_CWanted_UpdateEachFrame), kM_process},
    {"_ZN13CWaterCannons4InitEv", reinterpret_cast<void*>(&rec_CWaterCannons_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN13CWaterCannons6UpdateEv", reinterpret_cast<void*>(&rec_CWaterCannons_Update), kM_process},
    {"_ZN11CWaterLevel14PreRenderWaterEv", reinterpret_cast<void*>(&rec_CWaterLevel_PreRenderWater), kM_process},
    {"_ZN11CWaterLevel8ShutdownEv", reinterpret_cast<void*>(&rec_CWaterLevel_Shutdown), kM_shutdown},
    {"_ZN11CWaterLevel20WaterLevelInitialiseEv", reinterpret_cast<void*>(&rec_CWaterLevel_WaterLevelInitialise), kM_initialise},
    {"_ZN14CWeaponEffects4InitEv", reinterpret_cast<void*>(&rec_CWeaponEffects_Init), kM_initialise|kM_initRestarting},
    {"_ZN14CWeaponEffects8ShutdownEv", reinterpret_cast<void*>(&rec_CWeaponEffects_Shutdown), kM_shutdown},
    {"_ZN7CWeapon17InitialiseWeaponsEv", reinterpret_cast<void*>(&rec_CWeapon_InitialiseWeapons), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN7CWeapon15ShutdownWeaponsEv", reinterpret_cast<void*>(&rec_CWeapon_ShutdownWeapons), kM_shutdown},
    {"_ZN7CWeapon13UpdateWeaponsEv", reinterpret_cast<void*>(&rec_CWeapon_UpdateWeapons), kM_process},
    {"_ZN8CWeather4InitEv", reinterpret_cast<void*>(&rec_CWeather_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN8CWeather6UpdateEv", reinterpret_cast<void*>(&rec_CWeather_Update), kM_process},
    {"_ZN6CWorld15ClearForRestartEv", reinterpret_cast<void*>(&rec_CWorld_ClearForRestart), kM_shutdownRestart|kM_initRestarting},
    {"_ZN6CWorld10InitialiseEv", reinterpret_cast<void*>(&rec_CWorld_Initialise), kM_initialise},
    {"_ZN6CWorld7ProcessEv", reinterpret_cast<void*>(&rec_CWorld_Process), kM_process},
    {"_ZN6CWorld6RemoveEP7CEntity", reinterpret_cast<void*>(&rec_CWorld_Remove), kM_shutdown},
    {"_ZN6CWorld8ShutDownEv", reinterpret_cast<void*>(&rec_CWorld_ShutDown), kM_shutdown},
    {"_Z13CameraDestroyP8RwCamera", reinterpret_cast<void*>(&rec_CameraDestroy), kM_shutdownRW},
    {"_Z12CdStreamIniti", reinterpret_cast<void*>(&rec_CdStreamInit), kM_once},
    {"_Z20CdStreamRemoveImagesv", reinterpret_cast<void*>(&rec_CdStreamRemoveImages), kM_shutdown},
    {"_Z16CdStreamShutdownv", reinterpret_cast<void*>(&rec_CdStreamShutdown), kM_final},
    {"_Z16DestroyDebugFontv", reinterpret_cast<void*>(&rec_DestroyDebugFont), kM_shutdownRW},
    {"_ZN4Fx_c4ExitEv", reinterpret_cast<void*>(&rec_Fx_c_Exit), kM_shutdown},
    {"_ZN4Fx_c4InitEv", reinterpret_cast<void*>(&rec_Fx_c_Init), kM_initialise},
    {"_ZN4Fx_c5ResetEv", reinterpret_cast<void*>(&rec_Fx_c_Reset), kM_shutdownRestart|kM_initRestarting},
    {"_ZN4Fx_c6UpdateEP8RwCameraf", reinterpret_cast<void*>(&rec_Fx_c_Update), kM_process},
    {"_ZN16IKChainManager_c4ExitEv", reinterpret_cast<void*>(&rec_IKChainManager_c_Exit), kM_shutdown},
    {"_ZN16IKChainManager_c5ResetEv", reinterpret_cast<void*>(&rec_IKChainManager_c_Reset), kM_shutdownRestart|kM_initRestarting},
    {"_Z16InitModelIndicesv", reinterpret_cast<void*>(&rec_InitModelIndices), kM_initialise},
    {"_ZN17InteriorManager_c4ExitEv", reinterpret_cast<void*>(&rec_InteriorManager_c_Exit), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN17InteriorManager_c4InitEv", reinterpret_cast<void*>(&rec_InteriorManager_c_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN17InteriorManager_c6UpdateEv", reinterpret_cast<void*>(&rec_InteriorManager_c_Update), kM_process},
    {"_Z13LightsDestroyP7RpWorld", reinterpret_cast<void*>(&rec_LightsDestroy), kM_shutdownRW},
    {"_Z13LoadingScreenPKcS0_S0_", reinterpret_cast<void*>(&rec_LoadingScreen), kM_initialise},
    {"_Z23Menu_ApplyAudioSettingsv", reinterpret_cast<void*>(&rec_Menu_ApplyAudioSettings), kM_initRestarting},
    {"_ZN10MobileMenu10LoadFailedEv", reinterpret_cast<void*>(&rec_MobileMenu_LoadFailed), kM_initRestarting},
    {"_ZN10MobileMenu6UpdateEv", reinterpret_cast<void*>(&rec_MobileMenu_Update), kM_process},
    {"_ZN14MobileSettings10InitializeEv", reinterpret_cast<void*>(&rec_MobileSettings_Initialize), kM_once},
    {"_ZN15ProcObjectMan_c4ExitEv", reinterpret_cast<void*>(&rec_ProcObjectMan_c_Exit), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN15ProcObjectMan_c4InitEv", reinterpret_cast<void*>(&rec_ProcObjectMan_c_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN15ProcObjectMan_c6UpdateEv", reinterpret_cast<void*>(&rec_ProcObjectMan_c_Update), kM_process},
    {"_Z16Pump_SwapBuffersv", reinterpret_cast<void*>(&rec_Pump_SwapBuffers), kM_initRestarting},
    {"_Z14RpWorldDestroyP7RpWorld", reinterpret_cast<void*>(&rec_RpWorldDestroy), kM_shutdownRW},
    {"_Z19RpWorldRemoveCameraP7RpWorldP8RwCamera", reinterpret_cast<void*>(&rec_RpWorldRemoveCamera), kM_shutdownRW},
    {"_Z15RwMatrixDestroyP11RwMatrixTag", reinterpret_cast<void*>(&rec_RwMatrixDestroy), kM_shutdownRW},
    {"_Z16TestModelIndicesv", reinterpret_cast<void*>(&rec_TestModelIndices), kM_initialise},
    {"_ZN22TextureDatabaseRuntime6UnloadEv", reinterpret_cast<void*>(&rec_TextureDatabaseRuntime_Unload), kM_shutdownRW},
    {"_ZN22WaterCreatureManager_c4ExitEv", reinterpret_cast<void*>(&rec_WaterCreatureManager_c_Exit), kM_shutdown|kM_shutdownRestart|kM_initRestarting},
    {"_ZN22WaterCreatureManager_c4InitEv", reinterpret_cast<void*>(&rec_WaterCreatureManager_c_Init), kM_initialise|kM_reinit|kM_initRestarting},
    {"_ZN22WaterCreatureManager_c6UpdateEf", reinterpret_cast<void*>(&rec_WaterCreatureManager_c_Update), kM_process},
};
struct DataSlot { const char* mangled; void* value[2]; uint32_t mask; bool optional; };
const DataSlot kData[] = {
    {"AudioEngine", {g_fix[0].audioEng, g_fix[1].audioEng}, kM_reinit|kM_initRestarting, false},
    {"_ZN5CGame8aDatFileE", {g_fix[0].aDatFile, g_fix[1].aDatFile}, kM_initialise, true},
    {"_ZN5CGame16bMissionPackGameE", {&g_fix[0].bMission, &g_fix[1].bMission}, kM_initRestarting, true},
    {"_ZN5CGame8currAreaE", {&g_fix[0].currArea, &g_fix[1].currArea}, kM_initialise|kM_reinit|kM_initRestarting, true},
    {"_ZN5CGame9currLevelE", {&g_fix[0].currLevel, &g_fix[1].currLevel}, kM_initialise|kM_initRestarting, true},
    {"_ZN5CGame17m_pWorkingMatrix1E", {&g_fix[0].work1, &g_fix[1].work1}, kM_shutdownRW, true},
    {"_ZN5CGame17m_pWorkingMatrix2E", {&g_fix[0].work2, &g_fix[1].work2}, kM_shutdownRW, true},
    {"_ZN8CCarCtrl20CarDensityMultiplierE", {&g_fix[0].density, &g_fix[1].density}, kM_process, false},
    {"FrontEndMenuManager", {g_fix[0].frontEnd, g_fix[1].frontEnd}, kM_shutdownRestart|kM_initRestarting, false},
    {"_ZN6CWorld13PlayerInFocusE", {&g_fix[0].playerInFocus, &g_fix[1].playerInFocus}, kM_initialise|kM_reinit|kM_initRestarting, false},
    {"_ZN6CWorld7PlayersE", {g_fix[0].players, g_fix[1].players}, kM_initialise|kM_shutdown|kM_reinit|kM_initRestarting, false},
    {"Scene", {g_fix[0].scene, g_fix[1].scene}, kM_shutdownRW|kM_reinit|kM_initRestarting, false},
    {"TheCamera", {g_fix[0].camera, g_fix[1].camera}, kM_initialise|kM_reinit|kM_initRestarting|kM_process, false},
    {"ThePaths", {g_fix[0].paths, g_fix[1].paths}, kM_final|kM_initialise|kM_reinit|kM_initRestarting|kM_process, false},
    {"TheText", {g_fix[0].text, g_fix[1].text}, kM_final, false},
    {"_ZN9CTheZones12ZonesVisitedE", {g_fix[0].zones, g_fix[1].zones}, kM_shutdownRestart|kM_initRestarting, false},
    {"_ZN8CCredits13bCreditsGoingE", {&g_fix[0].bCredits, &g_fix[1].bCredits}, kM_initialise, false},
    {"_ZN6CWorld19bDoingCarCollisionsE", {&g_fix[0].bDoing, &g_fix[1].bDoing}, kM_reinit|kM_initRestarting, false},
    {"bLoadingScene", {&g_fix[0].bLoading, &g_fix[1].bLoading}, kM_initRestarting, false},
    {"_ZN6CTimer21bSkipProcessThisFrameE", {&g_fix[0].skipFrame, &g_fix[1].skipFrame}, kM_process, false},
    {"gFireManager", {g_fix[0].fireMan, g_fix[1].fireMan}, kM_reinit|kM_shutdownRestart|kM_initRestarting|kM_process, false},
    {"gMobileMenu", {g_fix[0].mobileMenu, g_fix[1].mobileMenu}, kM_reinit|kM_initRestarting|kM_process, false},
    {"g_InterestingEvents", {g_fix[0].interesting, g_fix[1].interesting}, kM_process, false},
    {"g_LoadMonitor", {g_fix[0].loadMonitor, g_fix[1].loadMonitor}, kM_process, false},
    {"g_boneNodeMan", {g_fix[0].boneMan, g_fix[1].boneMan}, kM_shutdown|kM_shutdownRestart|kM_initRestarting, false},
    {"g_breakMan", {g_fix[0].breakMan, g_fix[1].breakMan}, kM_shutdown|kM_shutdownRestart|kM_initRestarting|kM_process, false},
    {"g_fx", {g_fix[0].fx, g_fix[1].fx}, kM_initialise|kM_shutdown|kM_shutdownRestart|kM_initRestarting|kM_process, false},
    {"g_ikChainMan", {g_fix[0].ikMan, g_fix[1].ikMan}, kM_shutdown|kM_shutdownRestart|kM_initRestarting, false},
    {"g_interiorMan", {g_fix[0].interiorMan, g_fix[1].interiorMan}, kM_initialise|kM_shutdown|kM_reinit|kM_shutdownRestart|kM_initRestarting|kM_process, false},
    {"g_procObjMan", {g_fix[0].procObjMan, g_fix[1].procObjMan}, kM_initialise|kM_shutdown|kM_reinit|kM_shutdownRestart|kM_initRestarting|kM_process, false},
    {"g_realTimeShadowMan", {g_fix[0].shadowMan, g_fix[1].shadowMan}, kM_initialise|kM_shutdown|kM_reinit|kM_shutdownRestart|kM_initRestarting, false},
    {"g_waterCreatureMan", {g_fix[0].waterMan, g_fix[1].waterMan}, kM_initialise|kM_shutdown|kM_reinit|kM_shutdownRestart|kM_initRestarting|kM_process, false},
    {"gameTxdSlot", {&g_fix[0].gameTxdSlot, &g_fix[1].gameTxdSlot}, kM_initialise|kM_shutdown, false},
    {"gbLARiots", {&g_fix[0].gbLA, &g_fix[1].gbLA}, kM_reinit|kM_initRestarting, false},
    {"gbLARiots_NoPoliceCars", {&g_fix[0].gbLANo, &g_fix[1].gbLANo}, kM_reinit|kM_initRestarting, false},
    {"_ZN14CLoadingScreen9m_bActiveE", {&g_fix[0].loadingActive, &g_fix[1].loadingActive}, kM_initRestarting, false},
    {"_ZN6CTimer11m_CodePauseE", {&g_fix[0].codePause, &g_fix[1].codePause}, kM_process, false},
    {"_ZN6CCover26m_ListOfProcessedBuildingsE", {g_fix[0].coverList, g_fix[1].coverList}, kM_shutdown, false},
    {"_ZN6CTimer11m_UserPauseE", {&g_fix[0].userPause, &g_fix[1].userPause}, kM_process, false},
    {"_ZN13CEventScanner22m_sDeadPedWalkingTimerE", {&g_fix[0].deadTimer, &g_fix[1].deadTimer}, kM_initRestarting, false},
    {"_ZN16CTaskSimpleFight16m_sStrikeColDataE", {g_fix[0].strikeData, g_fix[1].strikeData}, kM_shutdown, false},
    {"_ZN16CTaskSimpleFight17m_sStrikeColModelE", {g_fix[0].strikeModel, g_fix[1].strikeModel}, kM_shutdown, false},
    {"_ZN14MobileSettings8settingsE", {g_fix[0].settings, g_fix[1].settings}, kM_process, false},
    {"_ZN12CAnimManager14ms_aAnimationsE", {g_fix[0].anims, g_fix[1].anims}, kM_processTidy, false},
    {"_ZN19CGenericGameStorage10ms_bFailedE", {&g_fix[0].msFailed, &g_fix[1].msFailed}, kM_initRestarting, false},
    {"_ZN12CCutsceneMgr21ms_cutsceneProcessingE", {&g_fix[0].cutProc, &g_fix[1].cutProc}, kM_process, false},
    {"_ZN12CCutsceneMgr10ms_runningE", {&g_fix[0].cutRun, &g_fix[1].cutRun}, kM_process, false},
    {"_ZN5CDraw15ms_fLODDistanceE", {&g_fix[0].lod, &g_fix[1].lod}, kM_initialise|kM_reinit|kM_initRestarting, false},
    {"_ZN6CTimer12ms_fTimeStepE", {&g_fix[0].timeStep, &g_fix[1].timeStep}, kM_process, false},
    {"_ZN8CVehicle24ms_forceVehicleLightsOffE", {&g_fix[0].forceLights, &g_fix[1].forceLights}, kM_shutdownRestart|kM_initRestarting, false},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", {g_fix[0].modelPtrs, g_fix[1].modelPtrs}, kM_shutdownRestart|kM_tidy|kM_initRestarting|kM_tidyModel|kM_drastic|kM_processTidy, false},
    {"_ZN6CPools16ms_pBuildingPoolE", {&g_fix[0].buildingPoolPtr, &g_fix[1].buildingPoolPtr}, kM_shutdownRestart|kM_tidy|kM_initRestarting|kM_drastic|kM_processTidy, false},
    {"_ZN6CPools13ms_pDummyPoolE", {&g_fix[0].dummyPoolPtr, &g_fix[1].dummyPoolPtr}, kM_shutdownRestart|kM_tidy|kM_initRestarting|kM_drastic|kM_processTidy, false},
    {"_ZN11CTheScripts14pActiveScriptsE", {&g_fix[0].activeScripts, &g_fix[1].activeScripts}, kM_process, false},
    {"_ZN13CPedAttractor8ms_tasksE", {g_fix[0].pedAttractor, g_fix[1].pedAttractor}, kM_shutdown, false},
    {"skipFirstMissionSave", {&g_fix[0].skipSave, &g_fix[1].skipSave}, kM_initialise, false},
    {"_ZN22TextureDatabaseRuntime6loadedE", {g_fix[0].texDb, g_fix[1].texDb}, kM_shutdownRW, false},
    {"_ZN14CWindModifiers6NumberE", {&g_fix[0].wind, &g_fix[1].wind}, kM_process, false},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN5CGame22InitialiseOnceBeforeRWEv", f.once[0], f.once[1]) ||
        !c.pair("_ZN5CGame18ShutdownRenderWareEv", f.shutdownRW[0], f.shutdownRW[1]) ||
        !c.pair("_ZN5CGame13FinalShutdownEv", f.finalShutdown[0], f.finalShutdown[1]) ||
        !c.pair("_ZN5CGame10InitialiseEPKc", f.initialise[0], f.initialise[1]) ||
        !c.pair("_ZN5CGame8ShutdownEv", f.shutdown[0], f.shutdown[1]) ||
        !c.pair("_ZN5CGame25ReInitGameObjectVariablesEv", f.reinit[0], f.reinit[1]) ||
        !c.pair("_ZN5CGame18ShutDownForRestartEv", f.shutdownRestart[0], f.shutdownRestart[1]) ||
        !c.pair("_ZN5CGame12TidyUpMemoryEbb", f.tidy[0], f.tidy[1]) ||
        !c.pair("_ZN5CGame24InitialiseWhenRestartingEv", f.initRestarting[0], f.initRestarting[1]) ||
        !c.pair("_ZN5CGame7ProcessEv", f.process[0], f.process[1]) ||
        !c.pair("_Z18MoveColModelMemoryR9CColModelb", f.moveCol[0], f.moveCol[1]) ||
        !c.pair("_Z18MoveGeometryMemoryP10RpGeometry", f.moveGeom[0], f.moveGeom[1]) ||
        !c.pair("_Z16TidyUpModelInfo2P7CEntityb", f.tidyModel[0], f.tidyModel[1]) ||
        !c.pair("_ZN5CGame19DrasticTidyUpMemoryEb", f.drastic[0], f.drastic[1]) ||
        !c.pair("_ZN5CGame19ProcessTidyUpMemoryEv", f.processTidy[0], f.processTidy[1]))
        return false;
    g_fns = &f;
    g_gamePatched[0] = g_gamePatched[1] = false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.once[side]);
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches) if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + sink.mangled, sink.fn, found);
            patchSlots(side, sink.mangled, sink.fn, found);
            c.check(found, (std::string("w51 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.mangled).c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + d.mangled, d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            if (std::strcmp(d.mangled, "_ZN5CGame8currAreaE") == 0)
                g_gamePatched[side] = found;
            if (!d.optional) {
                c.check(found, (std::string("w51 slot GOT data ") +
                                (side ? "rev " : "orig ") + d.mangled).c_str());
                if (!found) ok = false;
            }
        }
    }
    c.check(ok, "w51 GOT patch sink+global game");
    return ok;
}

template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what, F&& fn) {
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
        while (i < logs[0].size() && i < logs[1].size() && logs[0][i] == logs[1][i]) ++i;
        std::string msg = std::string(what) + " log beda @" + num((long long)i) +
            " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) + " model absen dilanggar: " + w).c_str());
            return;
        }
    }
    c.check(true, what);
}

std::string stateLine(int side) {
    Fixture& F = g_fix[side];
    std::string s = "state(density=" + fbits(F.density) +
        ",lod=" + fbits(F.lod) + ",wind=" + num(F.wind) +
        ",deadTimer=" + num(F.deadTimer) + ",skipSave=" + num(F.skipSave) +
        ",gameTxdSlot=" + num(F.gameTxdSlot) +
        ",playerInFocus=" + num(F.playerInFocus) +
        ",bCredits=" + num(F.bCredits) + ",bDoing=" + num(F.bDoing) +
        ",gbLA=" + num(F.gbLA) + "/" + num(F.gbLANo) +
        ",forceLights=" + num(F.forceLights) +
        ",msFailed=" + num(F.msFailed) +
        ",cut=" + num(F.cutProc) + "/" + num(F.cutRun) +
        ",pause=" + num(F.codePause) + "/" + num(F.userPause) +
        ",skipFrame=" + num(F.skipFrame) +
        ",loading=" + num(F.loadingActive) + "/" + num(F.bLoading) +
        ",mobileFlag=" + num(F.mobileMenu[0x6D]) +
        ",scene=" + tagPtr(rd<void*>(F.scene, 0)) + "/" +
        tagPtr(rd<void*>(F.scene, 8)) +
        ",texCount=" + num(rd<int32_t>(F.texDb, 4)) +
        ",ped=" + tagPtr(rd<void*>(F.players, 0)) + "/" +
        tagPtr(rd<void*>(F.players, 0x1D8)) +
        ",strike=" + tagPtr(rd<void*>(F.strikeData, 8)) + "/" +
        tagPtr(rd<void*>(F.strikeModel, 0x30)) +
        ",pedAttr=" + num(rd<int32_t>(F.pedAttractor, 4)) +
        ",zones=" + hashBytes(F.zones, sizeof F.zones) +
        ",settings4=" + num(F.settings[4]) +
        ",settings44=" + num(F.settings[44]);
    if (g_gamePatched[side]) {
        s += ",currArea=" + num(F.currArea) + ",currLevel=" + num(F.currLevel) +
             ",bMission=" + num(F.bMission) + ",aDatFile=" + F.aDatFile +
             ",work=" + tagPtr(F.work1) + "/" + tagPtr(F.work2);
    } else {
        s += ",gameStatics=unpatched";
    }
    return s + ")";
}
std::string colState(const char* name, unsigned char* d) {
    return std::string(name) + "{sphere=" + tagPtr(rd<void*>(d, 8)) +
        ",box=" + tagPtr(rd<void*>(d, 0x10)) +
        ",line=" + tagPtr(rd<void*>(d, 0x18)) +
        ",vert=" + tagPtr(rd<void*>(d, 0x20)) +
        ",tri=" + tagPtr(rd<void*>(d, 0x28)) +
        ",plane=" + tagPtr(rd<void*>(d, 0x30)) + "}";
}
std::string geomState(const char* name, unsigned char* g) {
    std::string s = std::string(name) + "{tri=" + tagPtr(rd<void*>(g, 0x38)) +
        ",preLit=" + tagPtr(rd<void*>(g, 0x40));
    for (int i = 0; i < 8; ++i)
        s += ",tex" + num(i) + "=" + tagPtr(rd<void*>(g, 0x48 + i * 8));
    s += ",morph=" + tagPtr(rd<void*>(g, 0xA0)) +
         ",morphParent=" + tagPtr(rd<void*>(g_fix[g_side].morph, 0)) + "}";
    return s;
}

} // namespace wave51

// ------------------------------------------------------------- cases
DT_TEST(wave51, w51_once, "_ZN5CGame22InitialiseOnceBeforeRWEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_once)) return;
    script(c, {"CMemoryMgr_Init()", "MobileSettings_Initialize()",
               "CLocalisation_Initialise()", "CFileMgr_Initialise()",
               "CdStreamInit(5)", "CPad_Initialise()", "ret=1"},
           {}, "w51 once", [&](int side) {
               out("ret=" + num(f.once[side]() ? 1 : 0));
           });
}

DT_TEST(wave51, w51_shutdown_rw, "_ZN5CGame18ShutdownRenderWareEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_shutdownRW)) return;
    auto run = [&](int side) {
        f.shutdownRW[side]();
        out(stateLine(side));
    };
    script(c, {"RwMatrixDestroy(", "CLoadingScreen_Shutdown(0)",
               "CHud_Shutdown()", "CFont_Shutdown()",
               "CPlayerInfo_DeletePlayerSkin(PLAYER0)",
               "CPlayerInfo_DeletePlayerSkin(PLAYER1)",
               "CPlayerSkin_Shutdown()", "DestroyDebugFont()",
               "LightsDestroy(WORLD)", "CVisibilityPlugins_Shutdown()",
               "RpWorldRemoveCamera(WORLD,SCENECAM)",
               "RpWorldDestroy(WORLD)", "CameraDestroy(SCENECAM)",
               "CPostEffects_Close()", "scene=null/null", "texCount=0"},
           {"TextureDatabaseRuntime_Unload"},
           "w51 shutdown-rw texdb kosong", run);
    script(c, {"TextureDatabaseRuntime_Unload(DB0)",
               "TextureDatabaseRuntime_Unload(DB1)",
               "TextureDatabaseRuntime_Unload(DB2)",
               "scene=null/null", "texCount=0"},
           {"TextureDatabaseRuntime_Unload(DB3)"},
           "w51 shutdown-rw texdb 3", [&](int side) {
               wr<int32_t>(g_fix[side].texDb, 4, 3);
               run(side);
           });
}

DT_TEST(wave51, w51_final_shutdown, "_ZN5CGame13FinalShutdownEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_final)) return;
    script(c, {"CPathFind_Shutdown(PATHS)", "CTempColModels_Shutdown()",
               "CTxdStore_Shutdown()", "CPedStats_Shutdown()",
               "CText_Unload(TEXT,0)", "CdStreamShutdown()"},
           {}, "w51 final shutdown", [&](int side) {
               f.finalShutdown[side]();
               out(stateLine(side));
           });
}

DT_TEST(wave51, w51_initialise, "_ZN5CGame10InitialiseEPKc") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_initialise)) return;
    auto run = [&](int side) {
        g_pre.addTxd.set({7, 8});
        bool ret = f.initialise[side]("DATA\\GTA.DAT");
        out("ret=" + num(ret ? 1 : 0));
        out(stateLine(side));
    };
    script(c, {"CTxdStore_AddTxdSlot(generic,txd,0)->7",
               "CTxdStore_AddTxdSlot(particle,txd,1)->8",
               "CPlantMgr_Initialise()->1",
               "CCustomRoadsignMgr_Initialise()->1",
               "CFileLoader_LoadLevel(DATA\\DEFAULT.DAT)",
               "CFileLoader_LoadLevel(DATA\\GTA.DAT)",
               "LoadingScreen(Loading the Game,Start script,null)",
               "CTheScripts_StartTestScript()",
               "CTheScripts_Process(skip=1)",
               "CCamera_Process(CAMERA)",
               "CCustomCarPlateMgr_Initialise()->1",
               "bCredits=0", "skipSave=0", "gameTxdSlot=7", "ret=1"},
           {}, "w51 initialise normal", run);
    script(c, {"CPlantMgr_Initialise()->0",
               "CFileLoader_LoadLevel(DATA\\GTA.DAT)", "ret=1"},
           {"CCustomRoadsignMgr_Initialise", "CReferences_Init"},
           "w51 initialise plant gagal", [&](int side) {
               g_pre.plantInit.set({0});
               run(side);
           });
    script(c, {"CCustomRoadsignMgr_Initialise()->0", "ret=1"},
           {"CReferences_Init"},
           "w51 initialise roadsign gagal", [&](int side) {
               g_pre.roadsignInit.set({0});
               run(side);
           });
    script(c, {"CCustomCarPlateMgr_Initialise()->0", "ret=1"},
           {"CStreaming_LoadInitialVehicles"},
           "w51 initialise carplate gagal", [&](int side) {
               g_pre.carPlateInit.set({0});
               run(side);
           });
}

DT_TEST(wave51, w51_shutdown, "_ZN5CGame8ShutdownEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_shutdown)) return;
    auto run = [&](int side) {
        bool ret = f.shutdown[side]();
        out("ret=" + num(ret ? 1 : 0));
        out(stateLine(side));
    };
    script(c, {"BreakManager_c_Exit(BREAKMAN)",
               "InteriorManager_c_Exit(INTERIORMAN)",
               "CPlantMgr_Shutdown()", "CCarFXRenderer_Shutdown()",
               "CPlayerInfo_Clear(PLAYER0)", "CPlayerInfo_Clear(PLAYER1)",
               "CTxdStore_RemoveTxdSlot(33)", "CTxdStore_FindTxdSlot(particle)->9",
               "CTxdStore_RemoveTxdSlot(9)",
               "strike=null/null", "pedAttr=0", "ped=null/null", "ret=1"},
           {"CWorld_Remove", "PedDeletingDtor"},
           "w51 shutdown ped null", run);
    script(c, {"CWorld_Remove(PED0)", "ped=null/null", "ret=1"},
           {"PedDeletingDtor"},
           "w51 shutdown remove mengosongkan", [&](int side) {
               setPed(g_fix[side], 0, true);
               g_pre.removeClears = true;
               run(side);
           });
    script(c, {"CWorld_Remove(PED0)", "CWorld_Remove(PED1)",
               "PedDeletingDtor(PED0)", "PedDeletingDtor(PED1)",
               "ped=null/null", "ret=1"},
           {}, "w51 shutdown dua ped dtor", [&](int side) {
               setPed(g_fix[side], 0, true);
               setPed(g_fix[side], 1, true);
               run(side);
           });
}

DT_TEST(wave51, w51_reinit, "_ZN5CGame25ReInitGameObjectVariablesEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_reinit)) return;
    auto run = [&](int side) {
        f.reinit[side]();
        out(stateLine(side));
    };
    script(c, {"CCamera_Init(CAMERA)", "CCamera_SetRwCamera(CAMERA,SCENECAM)",
               "CDraw_SetFOV(0x42f00000,0)", "lod=0x43fa0000",
               "CClock_Initialise(1000)", "CCranes_InitCranes()",
               "CTheScripts_StartTestScript()", "CTheScripts_Process(skip=9)",
               "CTrain_InitTrains()", "CPad_GetPad(0)->PAD0",
               "CPad_Clear(PAD0,1,1)", "CPad_GetPad(1)->PAD1",
               "CPad_Clear(PAD1,1,1)", "bDoing=0", "gbLA=0/0",
               "playerInFocus=0"},
           {}, "w51 reinit flag0", run);
    script(c, {"CCamera_Init(CAMERA)", "CPad_Clear(PAD0,1,1)"},
           {"CCranes_InitCranes", "CTheScripts_StartTestScript",
            "CTrain_InitTrains"},
           "w51 reinit flag1", [&](int side) {
               g_fix[side].mobileMenu[0x6D] = 1;
               run(side);
           });
}

DT_TEST(wave51, w51_shutdown_restart, "_ZN5CGame18ShutDownForRestartEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_shutdownRestart)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        f.shutdownRestart[side]();
        int zonesZero = 1;
        for (int i = 0; i < 100; ++i) if (F.zones[i]) zonesZero = 0;
        out("zones100zero=" + num(zonesZero) +
            ",zones100=" + num(F.zones[100]));
        out(stateLine(side));
    };
    script(c, {"CVehicleRecording_ShutDown()",
               "CPlayerInfo_Clear(PLAYER0)", "CPlayerInfo_Clear(PLAYER1)",
               "zones100zero=1", "zones100=127",
               "CTimer_Suspend()", "AsAtomicModelInfoPtr(MODELINFO0)->MODELINFO0",
               "CMemoryMgr_MoveMemory(GEOMETRY)->GEOMETRY",
               "CTimer_Resume()", "forceLights=0"},
           {}, "w51 shutdown-restart pool hidup", [&](int side) {
               setPool(g_fix[side], true, 1, 1, 1);
               run(side);
           });
    script(c, {"zones100zero=1", "forceLights=0"},
           {"AsAtomicModelInfoPtr"},
           "w51 shutdown-restart pool kosong", run);
}

DT_TEST(wave51, w51_tidy_up, "_ZN5CGame12TidyUpMemoryEbb") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_tidy)) return;
    script(c, {"CTimer_Suspend()",
               "AsAtomicModelInfoPtr(MODELINFO3)->null",
               "AsAtomicModelInfoPtr(MODELINFO0)->MODELINFO0",
               "AsAtomicModelInfoPtr(MODELINFO11)->MODELINFO11",
               "AsAtomicModelInfoPtr(MODELINFO10)->MODELINFO10",
               "CMemoryMgr_MoveMemory(GEOMETRY)->GEOMETRY",
               "CTimer_Resume()"},
           {"AsAtomicModelInfoPtr(MODELINFO2)",
            "AsAtomicModelInfoPtr(MODELINFO1)"},
           "w51 tidy pool campuran", [&](int side) {
               Fixture& F = g_fix[side];
               // building: hidup 0,2,3; rw 0,1,3 -> tidy 3 lalu 0
               setPool(F, true, 4, 0xD, 0xB);
               setPool(F, false, 2, 0x3, 0x3);
               g_pre.atomicMode.set({1, 0, 0, 0});
               f.tidy[side](true, false);
               out(stateLine(side));
           });
    script(c, {"CTimer_Suspend()", "CTimer_Resume()"},
           {"AsAtomicModelInfoPtr", "CMemoryMgr_MoveMemory"},
           "w51 tidy pool kosong arg diabaikan", [&](int side) {
               f.tidy[side](false, true);
               out(stateLine(side));
           });
}

DT_TEST(wave51, w51_init_restarting,
        "_ZN5CGame24InitialiseWhenRestartingEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_initRestarting)) return;
    auto run = [&](int side) {
        f.initRestarting[side]();
        out(stateLine(side));
    };
    script(c, {"CRGBA_CRGBA(BADPTR,255,255,255,255)",
               "CTimer_Initialise()", "deadTimer=0",
               "CCranes_InitCranes()", "CTimeCycle_InitForRestart()",
               "CTimer_Update()", "CAudioEngine_ResetSoundEffects(AUDIOENG)",
               "CAudioEngine_Restart(AUDIOENG)", "Menu_ApplyAudioSettings()"},
           {"CLoadingScreen_DisplayPCScreen", "Pump_SwapBuffers",
            "CGenericGameStorage_GenericLoad"},
           "w51 init-restarting flag0", run);
    script(c, {"CLoadingScreen_DisplayPCScreen()",
               "CGenericGameStorage_RestoreForStartLoad()",
               "CStreaming_RemoveBigBuildings()",
               "CGenericGameStorage_InitRadioStationPositionList()",
               "CGenericGameStorage_GenericLoad()->1,failed=0",
               "CTrain_InitTrains()", "mobileFlag=0"},
           {"Pump_SwapBuffers", "CMenuManager_MessageScreen"},
           "w51 init-restarting load sukses", [&](int side) {
               Fixture& F = g_fix[side];
               F.mobileMenu[0x6D] = 1;
               F.loadingActive = 1;
               g_pre.genericLoad.set({1});
               run(side);
           });
    script(c, {"Pump_SwapBuffers()",
               "CGenericGameStorage_GenericLoad()->0,failed=1",
               "CMenuManager_MessageScreen(FRONTENDMENU,FES_LOC,1,0)",
               "CCamera_SetFadeColour(CAMERA,0,0,0)",
               "CTimer_Stop()", "CCollision_SortOutCollisionAfterLoad()",
               "MobileMenu_LoadFailed(MOBILEMENU)",
               "msFailed=0", "mobileFlag=0"},
           {"CLoadingScreen_DisplayPCScreen"},
           "w51 init-restarting load gagal failed", [&](int side) {
               Fixture& F = g_fix[side];
               F.mobileMenu[0x6D] = 1;
               F.bLoading = 1;
               F.msFailed = 1;
               g_pre.genericLoad.set({0});
               g_pre.loadFailed.set({1});
               run(side);
           });
    script(c, {"CGenericGameStorage_GenericLoad()->0,failed=0",
               "CMenuManager_MessageScreen(FRONTENDMENU,FED_LFL,1,0)",
               "mobileFlag=0"},
           {"CLoadingScreen_DisplayPCScreen", "Pump_SwapBuffers",
            "MobileMenu_LoadFailed"},
           "w51 init-restarting load gagal polos", [&](int side) {
               g_fix[side].mobileMenu[0x6D] = 1;
               g_pre.genericLoad.set({0});
               g_pre.loadFailed.set({0});
               run(side);
           });
}

DT_TEST(wave51, w51_process, "_ZN5CGame7ProcessEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_process)) return;
    // Statik eOldMode/bCpraceActive/bHeist4Active berevolusi
    // berpasangan; urutan skrip di bawah tetap (lihat header).
    auto run = [&](int side) {
        f.process[side]();
        out(stateLine(side));
    };
    script(c, {"CPad_UpdatePads()", "CTouchInterface_Clear()",
               "CHID_Update()", "CLoadMonitor_BeginFrame(LOADMONITOR)",
               "CStreaming_Update()", "CCutsceneMgr_Update()",
               "CCamera_Process(CAMERA)", "CHeli_UpdateHelis()",
               "CCheat_ProcessAllCheats()", "CWaterLevel_PreRenderWater()"},
           {"MobileMenu_Update", "CClock_Update", "CPopulation_Update"},
           "w51 process pause kode", [&](int side) {
               Fixture& F = g_fix[side];
               F.codePause = 1;
               g_pre.cycles.set({0, 1000});
               g_pre.perMs.set({1000, 1000});
               run(side);
           });
    script(c, {"MobileMenu_Update(MOBILEMENU)",
               "CAudioZones_Update(0,0x40800000,0x40a00000,0x40c00000)",
               "wind=0", "CSprite2d_SetRecipNearClip()",
               "CCheat_DoCheats()", "CPopulation_Update(1)",
               "CTheCarGenerators_Process()",
               "CInterestingEvents_ScanForNearbyEntities(INTERESTING)",
               "CPlantMgr_Update(RWCAM+0x30)",
               "CCarCtrl_GenerateRandomCars()",
               "Fx_c_Update(FX,RWCAM,0x3f000000)",
               "BreakManager_c_Update(BREAKMAN,0x41c80000)",
               "WaterCreatureManager_c_Update(WATERMAN,0x3f000000)",
               "density=0x3f000000", "settings4=2", "settings44=1"},
           {"CPopulation_Update(0)"},
           "w51 process cepat density1", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.camera, 0x18, F.rwCam);
               F.settings[4] = 2;
               F.settings[44] = 1;
               F.interesting[0x14C] = 1;
               g_pre.cycles.set({0, 2000, 3000, 4000});
               g_pre.perMs.set({1000, 1000, 1000, 1000});
               g_pre.isMission.set({0});
               run(side);
           });
    script(c, {"CAudioZones_Update(0,0x3f800000,0x40000000,0x40400000)",
               "CPopulation_Update(0)", "CPlantMgr_Update(CAMERA+0x8)",
               "density=0x3f400000", "settings44=0"},
           {"CCarCtrl_GenerateRandomCars", "CTheCarGenerators_Process",
            "CPickups_Update", "CInterestingEvents_ScanForNearbyEntities"},
           "w51 process lambat cprace", [&](int side) {
               Fixture& F = g_fix[side];
               F.cutRun = 1;
               F.skipFrame = 1;
               F.settings[44] = 0;
               std::memcpy(F.script + 0x10, "cprace", 7);
               g_pre.cycles.set({0, 10000});
               g_pre.perMs.set({1000, 1000});
               g_pre.isMission.set({1});
               run(side);
           });
    script(c, {"CPopulation_Update(1)", "density=0x3f800000",
               "settings44=2"},
           {"CCarCtrl_GenerateRandomCars"},
           "w51 process heist4 streaming sesudah populasi", [&](int side) {
               Fixture& F = g_fix[side];
               F.settings[44] = 2;
               std::memcpy(F.script + 0x10, "heist4", 7);
               g_pre.cycles.set({0, 1000, 2000, 9000});
               g_pre.perMs.set({1000, 1000, 1000, 1000});
               g_pre.isMission.set({1});
               run(side);
           });
    script(c, {"density=0x40200000", "settings44=2"},
           {}, "w51 process density mode sama", [&](int side) {
               Fixture& F = g_fix[side];
               F.settings[44] = 2;
               g_pre.cycles.set({0, 10000});
               g_pre.perMs.set({1000, 1000});
               g_pre.isMission.set({0});
               run(side);
           });
    script(c, {"CHeli_UpdateHelis()", "density=0x40200000",
               "settings44=3", "cut=1/0"},
           {"MobileMenu_Update", "CCamera_Process", "CClock_Update"},
           "w51 process pause user density lain", [&](int side) {
               Fixture& F = g_fix[side];
               F.userPause = 1;
               F.cutProc = 1;
               wr<int32_t>(F.mobileMenu, 0x24, 1);
               F.settings[44] = 3;
               g_pre.cycles.set({0, 1000});
               g_pre.perMs.set({1000, 1000});
               run(side);
           });
}

DT_TEST(wave51, w51_move_col, "_Z18MoveColModelMemoryR9CColModelb") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_moveCol)) return;
    auto run = [&](int side, bool stop, bool movedState) {
        Fixture& F = g_fix[side];
        bool ret = f.moveCol[side](F.colModel, stop);
        out("ret=" + num(ret ? 1 : 0) +
            ",data=" + tagPtr(rd<void*>(F.colModel, 0x30)) + "," +
            colState("col", F.colData) +
            (movedState ? "," + colState("moved", F.moved[0]) +
                              ",link=" +
                              tagPtr(rd<void*>(F.moved[0], 0x228))
                        : std::string("")));
    };
    auto multi = [&](int side) {
        wr<void*>(g_fix[side].colModel, 0x30, g_fix[side].colData);
    };
    auto single = [&](int side) {
        Fixture& F = g_fix[side];
        F.colModel[0x29] = 2;
        wr<void*>(F.colModel, 0x30, F.colData);
    };
    script(c, {"ret=0,data=null"}, {"CMemoryMgr_MoveMemory"},
           "w51 move-col data null",
           [&](int side) { run(side, true, false); });
    script(c, {"CMemoryMgr_MoveMemory(COLDATA+0x100)->COLDATA+0x100",
               "CMemoryMgr_MoveMemory(COLDATA+0x120)->COLDATA+0x120",
               "CMemoryMgr_MoveMemory(COLDATA+0x110)->COLDATA+0x110",
               "CMemoryMgr_MoveMemory(COLDATA+0x200)->COLDATA+0x200",
               "ret=0,data=COLDATA"},
           {}, "w51 move-col multi identitas", [&](int side) {
               multi(side);
               run(side, false, false);
           });
    script(c, {"CMemoryMgr_MoveMemory(COLDATA+0x100)->MOVED0",
               "ret=1", "sphere=MOVED0", "line=COLDATA+0x120"},
           {"CMemoryMgr_MoveMemory(COLDATA+0x120)"},
           "w51 move-col multi sphere pindah stop", [&](int side) {
               multi(side);
               g_pre.moveMode.set({1});
               run(side, true, false);
           });
    script(c, {"CMemoryMgr_MoveMemory(COLDATA+0x120)->MOVED0",
               "ret=1", "line=MOVED0"},
           {"CMemoryMgr_MoveMemory(COLDATA+0x110)"},
           "w51 move-col multi line pindah stop", [&](int side) {
               multi(side);
               g_pre.moveMode.set({0, 1});
               run(side, true, false);
           });
    script(c, {"ret=0", "sphere=MOVED0", "line=MOVED1", "box=MOVED2",
               "vert=MOVED3", "tri=MOVED4", "plane=MOVED5"},
           {}, "w51 move-col multi semua pindah stop false",
           [&](int side) {
               multi(side);
               g_pre.moveMode.set({1, 1, 1, 1, 1, 1});
               run(side, false, false);
           });
    script(c, {"ret=1", "plane=MOVED0"},
           {}, "w51 move-col multi plane saja stop", [&](int side) {
               multi(side);
               g_pre.moveMode.set({0, 0, 0, 0, 0, 1});
               run(side, true, false);
           });
    script(c, {"ret=0", "sphere=null"},
           {"CMemoryMgr_MoveMemory(COLDATA+0x100)"},
           "w51 move-col multi sphere null", [&](int side) {
               multi(side);
               wr<void*>(g_fix[side].colData, 8, nullptr);
               run(side, false, false);
           });
    script(c, {"CMemoryMgr_MoveMemory(COLDATA+0x100)->null",
               "ret=1", "sphere=null"},
           {"CMemoryMgr_MoveMemory(COLDATA+0x120)"},
           "w51 move-col multi pindah null quirk", [&](int side) {
               multi(side);
               g_pre.moveMode.set({2});
               run(side, true, false);
           });
    script(c, {"CMemoryMgr_MoveMemory(COLDATA)->COLDATA",
               "CMemoryMgr_MoveMemory(COLDATA+0x200)->COLDATA+0x200",
               "ret=0,data=COLDATA"},
           {"CCollisionData_GetLinkPtr"},
           "w51 move-col single identitas", [&](int side) {
               single(side);
               run(side, false, false);
           });
    script(c, {"CMemoryMgr_MoveMemory(COLDATA)->MOVED0",
               "CCollisionData_GetLinkPtr(MOVED0)->MOVED0+0x228",
               "ret=1,data=MOVED0", "sphere=MOVED0+0x100",
               "box=MOVED0+0x110", "line=MOVED0+0x120",
               "vert=MOVED0+0x130", "tri=MOVED0+0x140",
               "plane=MOVED0+0x200", "link=MOVED0"},
           {"CMemoryMgr_MoveMemory(MOVED0+0x200)"},
           "w51 move-col single pindah stop", [&](int side) {
               single(side);
               g_pre.moveMode.set({1});
               run(side, true, true);
           });
    script(c, {"CMemoryMgr_MoveMemory(MOVED0+0x200)->MOVED1",
               "ret=0,data=MOVED0", "plane=MOVED1", "link=MOVED0"},
           {}, "w51 move-col single pindah plane ikut", [&](int side) {
               single(side);
               g_pre.moveMode.set({1, 1});
               run(side, false, true);
           });
    script(c, {"ret=0,data=MOVED0", "sphere=null", "box=null",
               "line=MOVED0+0x120", "plane=null"},
           {"CCollisionData_GetLinkPtr"},
           "w51 move-col single inner null", [&](int side) {
               single(side);
               Fixture& F = g_fix[side];
               wr<void*>(F.colData, 8, nullptr);
               wr<void*>(F.colData, 0x10, nullptr);
               wr<void*>(F.colData, 0x30, nullptr);
               g_pre.moveMode.set({1});
               run(side, false, true);
           });
}

DT_TEST(wave51, w51_move_geom, "_Z18MoveGeometryMemoryP10RpGeometry") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_moveGeom)) return;
    script(c, {"CMemoryMgr_MoveMemory(GEOMETRY)->GEOMETRY", "ret=null"},
           {}, "w51 move-geom identitas", [&](int side) {
               void* ret = f.moveGeom[side](g_fix[side].geometry);
               out("ret=" + tagPtr(ret) + "," +
                   geomState("geom", g_fix[side].geometry));
           });
    script(c, {"CMemoryMgr_MoveMemory(GEOMETRY)->MOVED0", "ret=MOVED0",
               "tri=MOVED0+0x200", "preLit=MOVED0+0x210",
               "tex0=MOVED0+0x220", "tex1=MOVED0+0x230",
               "tex2=GEOMETRY+0x240", "tex7=GEOMETRY+0x290",
               "morph=MORPH", "morphParent=MOVED0"},
           {}, "w51 move-geom pindah", [&](int side) {
               g_pre.moveMode.set({1});
               void* ret = f.moveGeom[side](g_fix[side].geometry);
               out("ret=" + tagPtr(ret) + "," +
                   geomState("moved", g_fix[side].moved[0]));
           });
    script(c, {"CMemoryMgr_MoveMemory(null)->null", "ret=null"},
           {}, "w51 move-geom null identitas", [&](int side) {
               void* ret = f.moveGeom[side](nullptr);
               out("ret=" + tagPtr(ret));
           });
}

DT_TEST(wave51, w51_tidy_model, "_Z16TidyUpModelInfo2P7CEntityb") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_tidyModel)) return;
    auto run = [&](int side, bool stop) {
        Fixture& F = g_fix[side];
        wr<void*>(F.buildingEnts[0], 0x20, F.entityAtomic);
        bool ret = f.tidyModel[side](F.buildingEnts[0], stop);
        out("ret=" + num(ret ? 1 : 0) +
            ",modelGeom=" + tagPtr(rd<void*>(F.modelAtomic, 0x30)) +
            ",entityGeom=" + tagPtr(rd<void*>(F.entityAtomic, 0x30)));
    };
    script(c, {"AsAtomicModelInfoPtr(MODELINFO0)->null", "ret=0"},
           {"CMemoryMgr_MoveMemory"},
           "w51 tidy-model atomic null", [&](int side) {
               g_pre.atomicMode.set({1});
               run(side, true);
           });
    script(c, {"AsAtomicModelInfoPtr(MODELINFO0)->MODELINFO0", "ret=0"},
           {"CMemoryMgr_MoveMemory"},
           "w51 tidy-model numRefs", [&](int side) {
               wr<int16_t>(g_fix[side].modelInfos[0], 0x22, 2);
               run(side, true);
           });
    script(c, {"CMemoryMgr_MoveMemory(GEOMETRY)->GEOMETRY", "ret=0",
               "modelGeom=GEOMETRY", "entityGeom=GEOMETRY"},
           {}, "w51 tidy-model identitas",
           [&](int side) { run(side, true); });
    script(c, {"CMemoryMgr_MoveMemory(GEOMETRY)->MOVED0", "ret=1",
               "modelGeom=MOVED0", "entityGeom=MOVED0"},
           {}, "w51 tidy-model pindah sama", [&](int side) {
               g_pre.moveMode.set({1});
               run(side, true);
           });
    script(c, {"ret=0", "modelGeom=MOVED0",
               "entityGeom=GEOMETRY+0x300"},
           {}, "w51 tidy-model pindah beda basi", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.entityAtomic, 0x30, F.geometry + 0x300);
               g_pre.moveMode.set({1});
               run(side, false);
           });
}

DT_TEST(wave51, w51_drastic, "_ZN5CGame19DrasticTidyUpMemoryEb") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_drastic)) return;
    script(c, {"CTimer_Suspend()",
               "AsAtomicModelInfoPtr(MODELINFO0)->MODELINFO0",
               "CStreaming_LoadAllRequestedModels(0)",
               "REENTER-DRASTIC-BEGIN", "REENTER-DRASTIC-END",
               "CTimer_Resume()"},
           {}, "w51 drastic reentrant", [&](int side) {
               setPool(g_fix[side], true, 1, 1, 1);
               g_pre.reenterDrastic = true;
               f.drastic[side](true);
               out(stateLine(side));
           });
    script(c, {"CTimer_Suspend()",
               "CStreaming_LoadAllRequestedModels(0)", "CTimer_Resume()"},
           {"AsAtomicModelInfoPtr", "REENTER-DRASTIC"},
           "w51 drastic polos arg diabaikan", [&](int side) {
               f.drastic[side](false);
               out(stateLine(side));
           });
}

DT_TEST(wave51, w51_process_tidy, "_ZN5CGame19ProcessTidyUpMemoryEv") {
    using namespace wave51;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_processTidy)) return;
    // Indeks anim/building/dummy berevolusi berpasangan;
    // urutan skrip tetap (lihat header).
    auto live = [&](int side) {
        Fixture& F = g_fix[side];
        setPool(F, true, 3, 0x7, 0x7);
        setPool(F, false, 2, 0x3, 0x3);
        f.processTidy[side]();
        out(stateLine(side));
    };
    script(c, {"AsAtomicModelInfoPtr(MODELINFO0)->MODELINFO0",
               "AsAtomicModelInfoPtr(MODELINFO1)->MODELINFO1",
               "AsAtomicModelInfoPtr(MODELINFO2)->MODELINFO2",
               "AsAtomicModelInfoPtr(MODELINFO10)->MODELINFO10",
               "AsAtomicModelInfoPtr(MODELINFO11)->MODELINFO11",
               "CAnimBlendHierarchy_MoveMemory(ANIM)"},
           {}, "w51 process-tidy ronde pertama", live);
    script(c, {"CAnimBlendHierarchy_MoveMemory(ANIM+0x28)"},
           {}, "w51 process-tidy indeks lanjut", live);
    script(c, {"CAnimBlendHierarchy_MoveMemory(ANIM+0x50)"},
           {"AsAtomicModelInfoPtr", "CMemoryMgr_MoveMemory"},
           "w51 process-tidy scan sia-sia", [&](int side) {
               Fixture& F = g_fix[side];
               setPool(F, true, 3, 0, 0x7);
               setPool(F, false, 2, 0, 0x3);
               f.processTidy[side]();
               out(stateLine(side));
           });
    script(c, {"AsAtomicModelInfoPtr(MODELINFO1)->MODELINFO1",
               "AsAtomicModelInfoPtr(MODELINFO11)->MODELINFO11",
               "CAnimBlendHierarchy_MoveMemory(ANIM+0x78)"},
           {}, "w51 process-tidy sesudah scan sia-sia", live);
}
