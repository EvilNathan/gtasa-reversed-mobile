// Differential A/B wave 52: upgrade parsial gelombang 22 --
// cluster Core/Init_overlay.cpp orkestrasi Init (12 simbol,
// 3.604 byte: Initialise3D/GameInit/ValidateVersion/
// CameraCreate/LightsCreate + CGame::InitialiseRenderWare/
// InitialiseEssentialsAfterRW/InitialiseCoreDataAfterRW/
// Init1/Init2/Init3 + ReadPlayerCoordsFile).
// HEAD 89cfad2 (wave51), verified 12.636/18.265.
//
// Asal parsial: proposals/coremath/g01-noclass-am.md +
// g02-noclass-nz.md + g08-cwanted.md memberi cluster ini
// tidak-bisa/parsial (RW engine hidup, alokasi RwCamera/
// RpLight asli, file peds.col + infinite loop versi
// invalid, orkestrasi Init global, srand/RsTimer). Alasan
// itu gugur dengan perekam GOT pola wave37-51: 167 sink
// diganti perekam preset/queue lewat slot GOT di kedua
// DSO (slot rev "rev_<mangled>", fallback nama polos,
// keduanya dipatch bila dua-duanya ada; semua slot
// bernama sama dipatch), dan 31 global data dialihkan
// lewat slot GOT-nya ke storage fabrikasi per sisi
// (Scene/RsGlobal/TheCamera/TheText/Paths/Players/
// manager/handling/surface/version_name/pAmbient/
// pDirect/pExtraDirectionals + skalar). Setup per case
// hanya mematch sink/global mask case itu, jadi slot
// yang hilang hanya menggagalkan case terkait. Tidak
// ada RW/file/script/audio hidup: semua yang disentuh
// badan adalah log perekam + storage fabrikasi.
// libc strncmp/strncpy/strcpy/sscanf TIDAK dipatch:
// libc yang sama jalan di kedua sisi (banding versi,
// parse koordinat). Semantik perekam yang memutasi
// dinyatakan eksplisit: CFileMgr::ReadBytes menulis byte
// preset terenkripsi (+0x17) satu per panggilan,
// _rwObjectHasFrameSetFrame menulis frame ke obj+8,
// RwCameraCreate/RwFrameCreate/RwRasterCreate/
// RpLightCreate/RpWorldCreate/RwMatrixCreate/
// CPad::GetPad/operator new[] mengembalikan arena
// fabrikasi preset (termasuk null), RpLightSetColor
// hanya mencatat RGB (alpha memang tak terinisialisasi
// di badan asli, tidak dicatat), predikat Init/preset
// queue untuk semua cabang gagal. Perilaku di seberang
// sink bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua
// sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam. Panggilan self antar-cluster (Validate
// Version/CameraCreate/LightsCreate/CHud::Initialise di
// InitialiseRenderWare, InitialiseRenderWare di
// Initialise3D/GameInit) dipatch sebagai sink dan
// diklaim case-nya sendiri yang memanggilnya literal;
// GameInit rev memanggil Initialise3D se-TU (orig
// meng-inline-nya) sehingga badannya jalan asli di
// kedua sisi di atas sink yang sama.
//
// Pengecualian jujur: jalur ValidateVersion file-hilang/
// versi-invalid adalah infinite loop sengaja di badan
// asli -- TIDAK diuji (hang bukan bukti); hanya jalur
// valid yang diklaim, dan itu cabang pembentuk badannya
// (seek/read/decode/banding/strncpy/close semua
// teramati). ReadPlayerCoordsFile LoadLine=null juga
// tidak diuji (sscanf nullptr crash di badan asli).
// 6 statik CGame sendiri (aDatFile/currLevel/currArea/
// m_pWorkingMatrix1/2; bMissionPackGame tak disentuh
// cluster ini) boleh terakses langsung tanpa slot GOT:
// slotnya opsional -- bila ada dipatch ke fabrikasi dan
// nilainya ikut state terbanding, bila tidak ada di
// kedua sisi tulisannya tak teramati (state mencetak
// gameStatics=unpatched) dan klaim bertumpu pada log
// sink + state lain; bila hanya satu sisi yang punya
// slot, state kedua sisi beda dan case gagal jujur.
//
// Ditolak: seluruh daftar hindari wave39-51 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL, NvAPK, RQ, CdStream,
// EmuRenderTarget, OAL, InteriorShop/BreakObject/clouds/
// fluff, Rs*, baintogl, ImplShader, RQES2, CGlass/
// C3dMarkers/CMirrors, im3dpipe, callback, Custom
// Building, RwRenderState, OpenGLLights, CShadowCamera,
// TextureDatabaseRuntime, PlantMgr/PostEffects/Water
// Level, Grass, CarPlate, CFileLoader, CAEAudioHardware,
// p2core, ProcObjects, MP3Bank, AEStream, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope,
// CCollision, CAEPedSpeech, Interior_c, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Events D0
// trap, Main render, HandObject/PedModelInfo/ClumpLoad/
// Roadsign/skeleton/MobileMenu (sebagian hanya sink
// perekam bernama di sini). Pembanding termurah
// berikutnya dinilai ulang dari ledger: Vehicles/
// Vehicle.cpp 11/1.144 = callback + D0 (daftar hindari),
// barstate 12/6.624 = RwRenderState, RealTimeShadow
// 21/5.628 = CShadowCamera, InteriorGroup_c 15/7.628
// dengan SetupPaths 3.204 + ped/interior hidup, Entity
// 19/9.840, Renderer 25/12.356, World 23/14.056.
// Sisa Init_overlay yang TIDAK diambil: CFont::
// Initialise (daftar hindari), CHud::Initialise +
// cHandlingDataMgr::Initialise + CPedStats::Initialise +
// CAnimManager::Initialise + CWeaponInfo::Initialise
// (nested ReInitialise/LoadHandlingData/LoadPedStats/
// ReadAnimAssociationDefinitions/LoadWeaponData se-TU
// rev tak terpatch GOT sehingga file-parse nyata ikut
// jalan -- lebih mahal/rapuh), dan loader file besar
// CTempColModels/CTimeCycle/CPopCycle/InitModelIndices/
// ReadIniFile/LoadMeleeData/LoadHandlingData/
// LoadPedStats/LoadDefaultDecisionMaker/LoadWeaponData/
// LoadPedGroups/LoadCarGroups (parse file, cluster
// berikutnya). Cluster ini 12/3.604 adalah orkestrasi
// murni termurah yang semua sink-nya bernama.
// GetHitSound di TU yang sama sudah diklaim wave15,
// tidak diambil ulang.
//
// Klaim file ini: 12 simbol, 12 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.814 baris; sesudah file ini
// 1.802 baris), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w52_init3d      Initialise3D 0x55B648
//   w52_renderware  CGame::InitialiseRenderWare 0x55B668
//   w52_gameinit    GameInit 0x55B838
//   w52_validate    ValidateVersion 0x55B85C
//   w52_cameracreate CameraCreate 0x55B978
//   w52_lights      LightsCreate 0x55BDCC
//   w52_essentials  CGame::InitialiseEssentialsAfterRW
//                   0x55C2C4
//   w52_coredata    CGame::InitialiseCoreDataAfterRW
//                   0x55C318
//   w52_init1       CGame::Init1 0x55E394
//   w52_init2       CGame::Init2 0x55F544
//   w52_init3       CGame::Init3 0x55F7F4
//   w52_coords      ReadPlayerCoordsFile 0x55F48C
//
// Cakupan cabang:
// - Init3D: RsRwInitialize gagal (tanpa RenderWare),
//   sukses+RenderWare sukses/gagal.
// - GameInit: Init3D inline asli + srand(RsTimer preset)
//   pada jalur sukses dan gagal RsRwInitialize.
// - Validate: suffix pendek, suffix 60 char, 128 byte
//   tanpa NUL (seek sesudah byte ke-128 quirk), hash
//   version_name persis.
// - CameraCreate: sukses z-buffer/tanpa, camera null
//   (CameraDestroy(null) quirk), frame null, raster
//   word0 null, z-raster null.
// - Lights: world null; 5 lampu penuh (tipe/flags/
//   warna RGB/radius/frame/rotate 160/AddLight urutan),
//   pAmbient/pDirect/pExtraDirectionals teramati.
// - RenderWare: playerhi vs player, camera null,
//   world null (destroy+scene dibersihkan), sukses
//   penuh (texDb load x7, clip plane, bbox, working
//   matrix).
// - Essentials: sukses + 3 cabang gagal berurutan.
// - CoreData: inverse-return IK quirk, NeedsAmazon
//   Download melewati audio, gagal audio/break/bone,
//   handling floats + 42 entri pedStats arena hash.
// - Init1: sukses, PlantMgr gagal, Roadsign gagal;
//   AddTxdSlot queue generic/particle.
// - Init2: sukses (LOD/PlayerInFocus/bCreditsGoing),
//   CarPlate gagal di tengah.
// - Init3: pad clear x2 + 4 manager Init.
// - Coords: file hilang, matrix pos, simple pos, ped
//   null, sscanf gagal.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan/akses langsung / nama slot
// rev beda dari dua kandidat), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti state-akhir
// saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-167 sink + 26 global wajib di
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

namespace wave52 {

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

struct Fixture {
    alignas(16) unsigned char camera[0x100];
    alignas(16) unsigned char paths[0x100];
    alignas(16) unsigned char text[0x100];
    alignas(16) unsigned char audioEng[0x100];
    alignas(16) unsigned char scene[0x40];
    alignas(16) unsigned char rsGlobal[0x40];
    alignas(16) unsigned char players[2 * 0x1D8];
    alignas(16) unsigned char ped[0x100];
    alignas(16) unsigned char pedMatrix[0x80];
    alignas(16) unsigned char breakMan[0x100];
    alignas(16) unsigned char boneMan[0x100];
    alignas(16) unsigned char ikMan[0x100];
    alignas(16) unsigned char interiorMan[0x100];
    alignas(16) unsigned char procObjMan[0x100];
    alignas(16) unsigned char waterMan[0x100];
    alignas(16) unsigned char shadowMan[0x100];
    alignas(16) unsigned char fx[0x100];
    alignas(16) unsigned char surface[0x100];
    alignas(16) unsigned char handling[0x100];
    char versionName[64];
    void* pAmbient = nullptr;
    void* pDirect = nullptr;
    void* pExtra[3] = {nullptr, nullptr, nullptr};
    alignas(16) unsigned char rwCam[0x100];
    alignas(16) unsigned char frames[8][0x40];
    alignas(16) unsigned char rasters[4][0x40];
    alignas(16) unsigned char lights[8][0x80];
    alignas(16) unsigned char world[0x40];
    alignas(16) unsigned char matrices[4][0x40];
    alignas(16) unsigned char pads[2][0x100];
    alignas(16) unsigned char pedStats[0x900];
    char lineBuf[128];
    char aDatFile[32];
    int32_t gameTxdSlot = 0, currLevel = 0, currArea = 0;
    float lodDist = 0;
    uint8_t playerInFocus = 0, bCredits = 0;
    void* msPedStats = nullptr;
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
        {F.audioEng, sizeof F.audioEng, "AUDIOENG", sizeof F.audioEng},
        {F.scene, sizeof F.scene, "SCENE", sizeof F.scene},
        {F.rsGlobal, sizeof F.rsGlobal, "RSGLOBAL", sizeof F.rsGlobal},
        {F.players, sizeof F.players, "PLAYER", 0x1D8},
        {F.ped, sizeof F.ped, "PED", sizeof F.ped},
        {F.pedMatrix, sizeof F.pedMatrix, "PEDMAT", sizeof F.pedMatrix},
        {F.breakMan, sizeof F.breakMan, "BREAKMAN", sizeof F.breakMan},
        {F.boneMan, sizeof F.boneMan, "BONEMAN", sizeof F.boneMan},
        {F.ikMan, sizeof F.ikMan, "IKMAN", sizeof F.ikMan},
        {F.interiorMan, sizeof F.interiorMan, "INTERIORMAN", sizeof F.interiorMan},
        {F.procObjMan, sizeof F.procObjMan, "PROCOBJMAN", sizeof F.procObjMan},
        {F.waterMan, sizeof F.waterMan, "WATERMAN", sizeof F.waterMan},
        {F.shadowMan, sizeof F.shadowMan, "SHADOWMAN", sizeof F.shadowMan},
        {F.fx, sizeof F.fx, "FX", sizeof F.fx},
        {F.surface, sizeof F.surface, "SURFACE", sizeof F.surface},
        {F.handling, sizeof F.handling, "HANDLING", sizeof F.handling},
        {F.rwCam, sizeof F.rwCam, "RWCAM", sizeof F.rwCam},
        {F.frames[0], sizeof F.frames, "FRAME", 0x40},
        {F.rasters[0], sizeof F.rasters, "RASTER", 0x40},
        {F.lights[0], sizeof F.lights, "LIGHT", 0x80},
        {F.world, sizeof F.world, "WORLD", sizeof F.world},
        {F.matrices[0], sizeof F.matrices, "MATRIX", 0x40},
        {F.pads[0], sizeof F.pads, "PAD", 0x100},
        {F.pedStats, sizeof F.pedStats, "PEDSTATS", sizeof F.pedStats},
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
    Queue rsInit, renderWare, rsTimer, hiDetail, cameraMode, worldMode,
        camCreateMode, frameMode, rasterMode, rasterWord, openFile,
        amazon, plant, roadsign, carPlate, addTxd;
    Queue boolQ[8];
    std::string bytes;
    size_t byteIdx = 0;
    int frameIdx = 0, rasterIdx = 0, lightIdx = 0, matrixIdx = 0;
};
Preset g_pre;
// Indeks boolQ untuk predikat bernama (satu queue per sink).
enum {
    kQCarFx = 0, kQGrass = 1, kQCustomBld = 2, kQAudio = 3,
    kQBreak = 4, kQBone = 5, kQIk = 6,
};
Queue& queueFor(const char* name) {
    if (std::strcmp(name, "CCarFXRenderer_Initialise") == 0) return g_pre.boolQ[kQCarFx];
    if (std::strcmp(name, "CGrassRenderer_Initialise") == 0) return g_pre.boolQ[kQGrass];
    if (std::strcmp(name, "CCustomBuildingRenderer_Initialise") == 0) return g_pre.boolQ[kQCustomBld];
    if (std::strcmp(name, "CAudioEngine_Initialise") == 0) return g_pre.boolQ[kQAudio];
    if (std::strcmp(name, "BreakManager_c_Init") == 0) return g_pre.boolQ[kQBreak];
    if (std::strcmp(name, "BoneNodeManager_c_Init") == 0) return g_pre.boolQ[kQBone];
    return g_pre.boolQ[kQIk];
}
void resetRun() { g_out.clear(); g_pre = Preset{}; }

using BoolFn = bool (*)();
using VoidFn = void (*)();
using Init3dFn = int32_t (*)(void*);
using CameraCreateFn = void* (*)(int32_t, int32_t, int32_t);
using LightsFn = void* (*)(void*);
using InitFn = bool (*)(const char*);
struct Fns {
    Init3dFn init3d[2];
    BoolFn renderWare[2], essentials[2], coreData[2];
    VoidFn gameInit[2], validate[2], coords[2];
    CameraCreateFn cameraCreate[2];
    LightsFn lights[2];
    InitFn init1[2], init2[2], init3[2];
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
#define RECPF(fn, label) \
    void fn(void* a, float b) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + fbits(b) + ")"); \
    }
#define RECPBB(fn, label) \
    void fn(void* a, uint32_t b, uint32_t c) { \
        out(std::string(label) + "(" + tagPtr(a) + "," + num(b & 0xff) + \
            "," + num(c & 0xff) + ")"); \
    }
#define RECIS(fn, label) \
    void fn(int32_t a, const char* b) { \
        out(std::string(label) + "(" + num(a) + "," + strArg(b) + ")"); \
    }
#define RECBQ(fn, label, queue) \
    bool fn() { \
        std::string mark; \
        int v = g_pre.queue.next(1, mark); \
        out(std::string(label) + "()->" + num(v) + mark); \
        return v != 0; \
    }
#define RECBPQ(fn, label, queueName) \
    bool fn(void* a) { \
        std::string mark; \
        int v = queueFor(label).next(1, mark); \
        out(std::string(label) + "(" + tagPtr(a) + ")->" + num(v) + mark); \
        return v != 0; \
    }
// Predikat bool tanpa-this bernama: queue dipilih dari nama sink.
#define RECBOOLNAMED(fn, label) \
    bool fn() { \
        std::string mark; \
        int v = queueFor(label).next(1, mark); \
        out(std::string(label) + "()->" + num(v) + mark); \
        return v != 0; \
    }

REC0(rec_ValidateVersion, "ValidateVersion")
REC0(rec_CTxdStore_Initialise, "CTxdStore_Initialise")
REC0(rec_CVisibilityPlugins_Initialise, "CVisibilityPlugins_Initialise")
REC1P(rec_CCamera_Init, "CCamera_Init")
REC0(rec_CFont_Initialise, "CFont_Initialise")
REC0(rec_CHud_Initialise, "CHud_Initialise")
REC0(rec_CPlayerSkin_Initialise, "CPlayerSkin_Initialise")
REC0(rec_CPostEffects_Initialise, "CPostEffects_Initialise")
REC0(rec_CreateDebugFont, "CreateDebugFont")
REC1P(rec_CameraDestroy, "CameraDestroy")
REC2P(rec_RpWorldAddCamera, "RpWorldAddCamera")
REC2P(rec_CCamera_SetRwCamera, "CCamera_SetRwCamera")
REC1P(rec_LightsCreate, "LightsCreate")
RECBQ(rec_UseHiDetailPlayer, "UseHiDetailPlayer", hiDetail)
RECPF(rec_RwCameraSetFarClipPlane, "RwCameraSetFarClipPlane")
RECPF(rec_RwCameraSetNearClipPlane, "RwCameraSetNearClipPlane")
RECPB(rec_CText_Load, "CText_Load")
RECBOOLNAMED(rec_CCarFXRenderer_Initialise, "CCarFXRenderer_Initialise")
RECBOOLNAMED(rec_CGrassRenderer_Initialise, "CGrassRenderer_Initialise")
RECBOOLNAMED(rec_CCustomBuildingRenderer_Initialise, "CCustomBuildingRenderer_Initialise")
REC0(rec_CTimer_Initialise, "CTimer_Initialise")
REC0(rec_CTouchInterface_LoadTouchControls, "CTouchInterface_LoadTouchControls")
REC0(rec_CWidgetListShop_LoadFromFile, "CWidgetListShop_LoadFromFile")
REC0(rec_CTempColModels_Initialise, "CTempColModels_Initialise")
REC1P(rec_cHandlingDataMgr_LoadHandlingData, "cHandlingDataMgr_LoadHandlingData")
REC1P(rec_SurfaceInfos_c_Init, "SurfaceInfos_c_Init")
REC0(rec_CPedStats_LoadPedStats, "CPedStats_LoadPedStats")
REC0(rec_CDecisionMakerTypesFileLoader_LoadDefaultDecisionMaker, "CDecisionMakerTypesFileLoader_LoadDefaultDecisionMaker")
REC1B(rec_CTimeCycle_Initialise, "CTimeCycle_Initialise")
REC0(rec_CPopCycle_Initialise, "CPopCycle_Initialise")
REC0(rec_CVehicleRecording_InitAtStartOfGame, "CVehicleRecording_InitAtStartOfGame")
RECBQ(rec_NeedsAmazonDownload, "NeedsAmazonDownload", amazon)
RECBPQ(rec_CAudioEngine_Initialise, "CAudioEngine_Initialise", CAudioEngine_Initialise)
RECBPQ(rec_BreakManager_c_Init, "BreakManager_c_Init", BreakManager_c_Init)
RECBPQ(rec_BoneNodeManager_c_Init, "BoneNodeManager_c_Init", BoneNodeManager_c_Init)
RECBPQ(rec_IKChainManager_c_Init, "IKChainManager_c_Init", IKChainManager_c_Init)
REC0(rec_CMaths_InitMathsTables, "CMaths_InitMathsTables")
REC0(rec_CPools_Initialise, "CPools_Initialise")
REC0(rec_CPlaceable_InitMatrixArray, "CPlaceable_InitMatrixArray")
REC0(rec_CIniFile_LoadIniFile, "CIniFile_LoadIniFile")
REC0(rec_CGameLogic_InitAtStartOfGame, "CGameLogic_InitAtStartOfGame")
REC0(rec_CGangWars_InitAtStartOfGame, "CGangWars_InitAtStartOfGame")
REC0(rec_CConversations_Clear, "CConversations_Clear")
REC0(rec_CPedToPlayerConversations_Clear, "CPedToPlayerConversations_Clear")
REC0(rec_CQuadTreeNode_InitPool, "CQuadTreeNode_InitPool")
REC0(rec_CReferences_Init, "CReferences_Init")
REC0(rec_CDebug_DebugInitTextBuffer, "CDebug_DebugInitTextBuffer")
REC0(rec_CTagManager_Init, "CTagManager_Init")
REC0(rec_CWeather_Init, "CWeather_Init")
REC0(rec_CCover_Init, "CCover_Init")
REC0(rec_CCullZones_Init, "CCullZones_Init")
REC0(rec_COcclusion_Init, "COcclusion_Init")
REC0(rec_CCollision_Init, "CCollision_Init")
REC0(rec_CBirds_Init, "CBirds_Init")
REC0(rec_CEntryExitManager_Init, "CEntryExitManager_Init")
REC0(rec_CStuntJumpManager_Init, "CStuntJumpManager_Init")
REC0(rec_CSetPieces_Init, "CSetPieces_Init")
REC0(rec_CTheZones_Init, "CTheZones_Init")
REC0(rec_CUserDisplay_Init, "CUserDisplay_Init")
REC0(rec_CMessages_Init, "CMessages_Init")
REC0(rec_CVehicleRecording_Init, "CVehicleRecording_Init")
REC0(rec_CRestart_Initialise, "CRestart_Initialise")
REC0(rec_CWorld_Initialise, "CWorld_Initialise")
REC0(rec_CAnimManager_Initialise, "CAnimManager_Initialise")
REC0(rec_CCutsceneMgr_Initialise, "CCutsceneMgr_Initialise")
REC0(rec_CCarCtrl_Init, "CCarCtrl_Init")
REC0(rec_InitModelIndices, "InitModelIndices")
REC0(rec_CModelInfo_Initialise, "CModelInfo_Initialise")
REC0(rec_CPickups_Init, "CPickups_Init")
REC0(rec_CTheCarGenerators_Init, "CTheCarGenerators_Init")
REC0(rec_CGarages_Init, "CGarages_Init")
REC0(rec_CAudioZones_Init, "CAudioZones_Init")
REC0(rec_CStreaming_InitImageList, "CStreaming_InitImageList")
REC0(rec_CStreaming_ReadIniFile, "CStreaming_ReadIniFile")
REC0(rec_CTaskSimpleFight_LoadMeleeData, "CTaskSimpleFight_LoadMeleeData")
REC0(rec_CCheat_ResetCheats, "CCheat_ResetCheats")
REC1I(rec_CTxdStore_Create, "CTxdStore_Create")
REC1I(rec_CTxdStore_AddRef, "CTxdStore_AddRef")
RECIS(rec_CTxdStore_LoadTxd, "CTxdStore_LoadTxd")
RECIS(rec_CTxdStore_SetCurrentTxd, "CTxdStore_SetCurrentTxd")
RECBQ(rec_CPlantMgr_Initialise, "CPlantMgr_Initialise", plant)
RECBQ(rec_CCustomRoadsignMgr_Initialise, "CCustomRoadsignMgr_Initialise", roadsign)
REC1B(rec_CMessages_ClearAllMessagesDisplayedByGame, "CMessages_ClearAllMessagesDisplayedByGame")
REC1P(rec_CPathFind_Init, "CPathFind_Init")
REC1P(rec_CPathFind_AllocatePathFindInfoMem, "CPathFind_AllocatePathFindInfoMem")
REC1P(rec_Fx_c_Init, "Fx_c_Init")
REC0(rec_CTheZones_PostZoneCreation, "CTheZones_PostZoneCreation")
REC0(rec_CEntryExitManager_PostEntryExitsCreation, "CEntryExitManager_PostEntryExitsCreation")
REC0(rec_TestModelIndices, "TestModelIndices")
REC0(rec_CClothes_Init, "CClothes_Init")
REC0(rec_CWaterLevel_WaterLevelInitialise, "CWaterLevel_WaterLevelInitialise")
REC0(rec_CStreaming_LoadInitialVehicles, "CStreaming_LoadInitialVehicles")
REC0(rec_CStreaming_LoadInitialPeds, "CStreaming_LoadInitialPeds")
REC0(rec_CAnimManager_LoadAnimFiles, "CAnimManager_LoadAnimFiles")
REC0(rec_CStreaming_LoadInitialWeapons, "CStreaming_LoadInitialWeapons")
REC0(rec_CPed_Initialise, "CPed_Initialise")
REC0(rec_CRenderer_Init, "CRenderer_Init")
REC0(rec_CRadar_Initialise, "CRadar_Initialise")
REC0(rec_CRadar_LoadTextures, "CRadar_LoadTextures")
REC0(rec_CWeapon_InitialiseWeapons, "CWeapon_InitialiseWeapons")
REC0(rec_CRoadBlocks_Init, "CRoadBlocks_Init")
REC0(rec_CPopulation_Initialise, "CPopulation_Initialise")
REC0(rec_CCoronas_Init, "CCoronas_Init")
REC0(rec_CShadows_Init, "CShadows_Init")
REC0(rec_CWeaponEffects_Init, "CWeaponEffects_Init")
REC0(rec_CSkidmarks_Init, "CSkidmarks_Init")
REC0(rec_CGlass_Init, "CGlass_Init")
REC0(rec_CGarages_Init_AfterRestart, "CGarages_Init_AfterRestart")
REC0(rec_CTheScripts_Init, "CTheScripts_Init")
REC0(rec_CGangs_Initialise, "CGangs_Initialise")
REC0(rec_CHeli_InitHelis, "CHeli_InitHelis")
REC0(rec_CCranes_InitCranes, "CCranes_InitCranes")
REC0(rec_CMovingThings_Init, "CMovingThings_Init")
REC0(rec_CDarkel_Init, "CDarkel_Init")
REC0(rec_CGridRef_Init, "CGridRef_Init")
REC0(rec_CStats_Init, "CStats_Init")
REC0(rec_CClouds_Init, "CClouds_Init")
REC0(rec_CSpecialFX_Init, "CSpecialFX_Init")
REC0(rec_CRopes_Init, "CRopes_Init")
REC0(rec_CWaterCannons_Init, "CWaterCannons_Init")
REC0(rec_CBridge_Init, "CBridge_Init")
REC0(rec_CPedGroups_Init, "CPedGroups_Init")
REC0(rec_CInformFriendsEventQueue_Init, "CInformFriendsEventQueue_Init")
REC0(rec_CInformGroupEventQueue_Init, "CInformGroupEventQueue_Init")
REC0(rec_CShopping_Init, "CShopping_Init")
REC3S(rec_LoadingScreen, "LoadingScreen")
REC1P(rec_CPathFind_PreparePathData, "CPathFind_PreparePathData")
REC1P(rec_CPlayerInfo_Clear, "CPlayerInfo_Clear")
REC1P(rec_CPlayerInfo_LoadPlayerSkin, "CPlayerInfo_LoadPlayerSkin")
RECFB(rec_CDraw_SetFOV, "CDraw_SetFOV")
RECBQ(rec_CCustomCarPlateMgr_Initialise, "CCustomCarPlateMgr_Initialise", carPlate)
REC1B(rec_CStreaming_LoadAllRequestedModels, "CStreaming_LoadAllRequestedModels")
REC1I(rec_CClock_Initialise, "CClock_Initialise")
RECPBB(rec_CPad_Clear, "CPad_Clear")
REC1P(rec_InteriorManager_c_Init, "InteriorManager_c_Init")
REC1P(rec_ProcObjectMan_c_Init, "ProcObjectMan_c_Init")
REC1P(rec_WaterCreatureManager_c_Init, "WaterCreatureManager_c_Init")
REC1P(rec_CRealTimeShadowManager_Init, "CRealTimeShadowManager_Init")
RECBQ(rec_CGame_InitialiseRenderWare, "CGame_InitialiseRenderWare", renderWare)
REC1I(rec_srand, "srand")
REC3S(rec_LoadingScreen2, "LoadingScreen")
REC1P(rec_CameraDestroy2, "CameraDestroy")
RECPF(rec_RpLightSetRadius, "RpLightSetRadius")
// Perekam khusus (semantik dinyatakan di header file).
int32_t rec_RsRwInitialize(void* a) {
    std::string mark;
    int v = g_pre.rsInit.next(1, mark);
    out("RsRwInitialize(" + tagPtr(a) + ")->" + num(v) + mark);
    return v;
}
uint32_t rec_RsTimer() {
    std::string mark;
    int v = g_pre.rsTimer.next(0, mark);
    out("RsTimer()->" + num(v) + mark);
    return (uint32_t)v;
}
void rec_TextureDatabaseRuntime_Load(const char* a, uint32_t b, int32_t c) {
    out("TextureDatabaseRuntime_Load(" + strArg(a) + "," + num(b & 0xff) +
        "," + num(c) + ")");
}
void* rec_CameraCreate(int32_t w, int32_t h, int32_t z) {
    std::string mark;
    int mode = g_pre.cameraMode.next(1, mark);
    void* ret = mode ? (void*)g_fix[g_side].rwCam : nullptr;
    out("CameraCreate(" + num(w) + "," + num(h) + "," + num(z) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void rec_CameraSize(void* a, void* b, float c, float d) {
    out("CameraSize(" + tagPtr(a) + "," + tagPtr(b) + "," + fbits(c) +
        "," + fbits(d) + ")");
}
void* rec_RpWorldCreate(const float* bbox) {
    std::string mark;
    int mode = g_pre.worldMode.next(1, mark);
    void* ret = mode ? (void*)g_fix[g_side].world : nullptr;
    std::string s = "RpWorldCreate(";
    for (int i = 0; i < 6; ++i) s += (i ? "," : "") + fbits(bbox[i]);
    out(s + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_RwMatrixCreate() {
    int idx = g_pre.matrixIdx++;
    void* ret = idx < 4 ? (void*)g_fix[g_side].matrices[idx] : nullptr;
    out("RwMatrixCreate()->" + tagPtr(ret));
    return ret;
}
void* rec_OperatorNewArray(size_t n) {
    void* ret = g_fix[g_side].pedStats;
    out("operator_new_array(" + num((long long)n) + ")->" + tagPtr(ret));
    return ret;
}
int32_t rec_CTxdStore_AddTxdSlot(const char* a, const char* b, uint32_t c) {
    std::string mark;
    int v = g_pre.addTxd.next(7, mark);
    out("CTxdStore_AddTxdSlot(" + strArg(a) + "," + strArg(b) + "," +
        num(c & 0xff) + ")->" + num(v) + mark);
    return v;
}
void* rec_CPad_GetPad(int32_t i) {
    void* ret = (i >= 0 && i < 2) ? (void*)g_fix[g_side].pads[i] : nullptr;
    out("CPad_GetPad(" + num(i) + ")->" + tagPtr(ret));
    return ret;
}
uint64_t rec_CFileMgr_OpenFile(const char* a, const char* b) {
    std::string mark;
    int v = g_pre.openFile.next(0, mark);
    out("CFileMgr_OpenFile(" + strArg(a) + "," + strArg(b) + ")->" +
        num(v) + mark);
    return (uint64_t)(uint32_t)v;
}
int32_t rec_CFileMgr_Seek(uint64_t f, int32_t off, int32_t whence) {
    out("CFileMgr_Seek(" + num((long long)f) + "," + num(off) + "," +
        num(whence) + ")");
    return 0;
}
int32_t rec_CFileMgr_ReadBytes(uint64_t f, char* dst, int32_t n) {
    int byte = -1;
    if (g_pre.byteIdx < g_pre.bytes.size())
        byte = (unsigned char)g_pre.bytes[g_pre.byteIdx++];
    if (dst && n > 0) dst[0] = (char)byte;
    out("CFileMgr_ReadBytes(" + num((long long)f) + "," + num(n) +
        ")->byte=" + num(byte));
    return n;
}
int32_t rec_CFileMgr_CloseFile(uint64_t f) {
    out("CFileMgr_CloseFile(" + num((long long)f) + ")");
    return 0;
}
char* rec_CFileLoader_LoadLine(uint64_t f) {
    char* ret = g_fix[g_side].lineBuf;
    out("CFileLoader_LoadLine(" + num((long long)f) + ")->" +
        std::string(ret));
    return ret;
}
void rec_CStreaming_LoadScene(const float* v) {
    out("CStreaming_LoadScene(" + fbits(v[0]) + "," + fbits(v[1]) + "," +
        fbits(v[2]) + ")");
}
void* rec_RwCameraCreate() {
    std::string mark;
    int mode = g_pre.camCreateMode.next(1, mark);
    void* ret = mode ? (void*)g_fix[g_side].rwCam : nullptr;
    out("RwCameraCreate()->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_RwFrameCreate() {
    std::string mark;
    int mode = g_pre.frameMode.next(1, mark);
    void* ret = nullptr;
    if (mode && g_pre.frameIdx < 8)
        ret = g_fix[g_side].frames[g_pre.frameIdx++];
    out("RwFrameCreate()->" + tagPtr(ret) + mark);
    return ret;
}
void rec__rwObjectHasFrameSetFrame(void* obj, void* frame) {
    out("_rwObjectHasFrameSetFrame(" + tagPtr(obj) + "," + tagPtr(frame) +
        ")");
    if (obj) wr<void*>(obj, 8, frame);
}
void* rec_RwRasterCreate(int32_t w, int32_t h, int32_t d, int32_t flags) {
    std::string mark, mark2;
    int mode = g_pre.rasterMode.next(1, mark);
    int word = g_pre.rasterWord.next(1, mark2);
    void* ret = nullptr;
    if (mode && g_pre.rasterIdx < 4) {
        ret = g_fix[g_side].rasters[g_pre.rasterIdx++];
        wr<void*>(ret, 0, word ? ret : nullptr);
    }
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," + num(d) + "," +
        num(flags) + ")->" + tagPtr(ret) + mark + mark2);
    return ret;
}
void* rec_RpLightCreate(int32_t type) {
    void* ret = nullptr;
    if (g_pre.lightIdx < 8) ret = g_fix[g_side].lights[g_pre.lightIdx++];
    out("RpLightCreate(" + num(type) + ")->" + tagPtr(ret));
    return ret;
}
void* rec_RpLightSetColor(void* light, const float* colour) {
    // Alpha sengaja tidak dicatat: tak terinisialisasi di badan asli.
    out("RpLightSetColor(" + tagPtr(light) + "," + fbits(colour[0]) +
        "," + fbits(colour[1]) + "," + fbits(colour[2]) + ")");
    return light;
}
void* rec_RwFrameRotate(void* frame, const float* axis, float angle,
                        int32_t combine) {
    out("RwFrameRotate(" + tagPtr(frame) + "," + fbits(axis[0]) + "," +
        fbits(axis[1]) + "," + fbits(axis[2]) + "," + fbits(angle) + "," +
        num(combine) + ")");
    return frame;
}
void* rec_RpWorldAddLight(void* world, void* light) {
    out("RpWorldAddLight(" + tagPtr(world) + "," + tagPtr(light) + ")");
    return world;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    wr<void*>(F.scene, 0, nullptr);
    wr<void*>(F.scene, 8, nullptr);
    wr<int32_t>(F.rsGlobal, 8, 640);
    wr<int32_t>(F.rsGlobal, 0xC, 480);
    wr<void*>(F.players, 0, nullptr);
    wr<void*>(F.players, 0x1D8, nullptr);
    wr<void*>(F.ped, 0x18, nullptr);
    wr<float>(F.ped, 8, 9.0f);
    wr<float>(F.ped, 12, 9.0f);
    wr<float>(F.ped, 16, 9.0f);
    wr<float>(F.pedMatrix, 0x30, 8.0f);
    wr<float>(F.pedMatrix, 0x34, 8.0f);
    wr<float>(F.pedMatrix, 0x38, 8.0f);
    std::memset(F.versionName, 0x5A, sizeof F.versionName);
    F.pAmbient = F.pDirect = nullptr;
    F.pExtra[0] = F.pExtra[1] = F.pExtra[2] = nullptr;
    wr<void*>(F.rwCam, 8, nullptr);
    wr<void*>(F.rwCam, 0x80, nullptr);
    wr<void*>(F.rwCam, 0x88, nullptr);
    std::strcpy(F.lineBuf, "0 0 0");
    std::strcpy(F.aDatFile, "OLD");
    F.gameTxdSlot = 33;
    F.currLevel = 3;
    F.currArea = 5;
    F.lodDist = 111.0f;
    F.playerInFocus = 1;
    F.bCredits = 1;
    F.msPedStats = nullptr;
    F.work1 = F.work2 = nullptr;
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

constexpr uint32_t kM_init3d = 1u << 0;
constexpr uint32_t kM_renderWare = 1u << 1;
constexpr uint32_t kM_gameInit = 1u << 2;
constexpr uint32_t kM_validate = 1u << 3;
constexpr uint32_t kM_cameraCreate = 1u << 4;
constexpr uint32_t kM_lights = 1u << 5;
constexpr uint32_t kM_essentials = 1u << 6;
constexpr uint32_t kM_coreData = 1u << 7;
constexpr uint32_t kM_init1 = 1u << 8;
constexpr uint32_t kM_init2 = 1u << 9;
constexpr uint32_t kM_init3 = 1u << 10;
constexpr uint32_t kM_coords = 1u << 11;

struct Sink { const char* mangled; void* fn; uint32_t mask; };
const Sink kSinks[] = {
    {"_Z15ValidateVersionv", reinterpret_cast<void*>(&rec_ValidateVersion), kM_renderWare},
    {"_ZN9CTxdStore10InitialiseEv", reinterpret_cast<void*>(&rec_CTxdStore_Initialise), kM_renderWare},
    {"_ZN18CVisibilityPlugins10InitialiseEv", reinterpret_cast<void*>(&rec_CVisibilityPlugins_Initialise), kM_renderWare},
    {"_ZN7CCamera4InitEv", reinterpret_cast<void*>(&rec_CCamera_Init), kM_renderWare},
    {"_ZN5CFont10InitialiseEv", reinterpret_cast<void*>(&rec_CFont_Initialise), kM_renderWare},
    {"_ZN4CHud10InitialiseEv", reinterpret_cast<void*>(&rec_CHud_Initialise), kM_renderWare},
    {"_ZN11CPlayerSkin10InitialiseEv", reinterpret_cast<void*>(&rec_CPlayerSkin_Initialise), kM_renderWare},
    {"_ZN12CPostEffects10InitialiseEv", reinterpret_cast<void*>(&rec_CPostEffects_Initialise), kM_renderWare},
    {"_Z15CreateDebugFontv", reinterpret_cast<void*>(&rec_CreateDebugFont), kM_renderWare},
    {"_Z13CameraDestroyP8RwCamera", reinterpret_cast<void*>(&rec_CameraDestroy), kM_renderWare},
    {"_Z16RpWorldAddCameraP7RpWorldP8RwCamera", reinterpret_cast<void*>(&rec_RpWorldAddCamera), kM_renderWare},
    {"_ZN7CCamera11SetRwCameraEP8RwCamera", reinterpret_cast<void*>(&rec_CCamera_SetRwCamera), kM_renderWare},
    {"_Z12LightsCreateP7RpWorld", reinterpret_cast<void*>(&rec_LightsCreate), kM_renderWare},
    {"_ZN22TextureDatabaseRuntime4LoadEPKcb21TextureDatabaseFormat", reinterpret_cast<void*>(&rec_TextureDatabaseRuntime_Load), kM_renderWare},
    {"_Z17UseHiDetailPlayerv", reinterpret_cast<void*>(&rec_UseHiDetailPlayer), kM_renderWare},
    {"_Z12CameraCreateiii", reinterpret_cast<void*>(&rec_CameraCreate), kM_renderWare},
    {"_Z23RwCameraSetFarClipPlaneP8RwCameraf", reinterpret_cast<void*>(&rec_RwCameraSetFarClipPlane), kM_renderWare},
    {"_Z24RwCameraSetNearClipPlaneP8RwCameraf", reinterpret_cast<void*>(&rec_RwCameraSetNearClipPlane), kM_renderWare},
    {"_Z10CameraSizeP8RwCameraP6RwRectff", reinterpret_cast<void*>(&rec_CameraSize), kM_renderWare},
    {"_Z13RpWorldCreateP6RwBBox", reinterpret_cast<void*>(&rec_RpWorldCreate), kM_renderWare},
    {"_Z14RwMatrixCreatev", reinterpret_cast<void*>(&rec_RwMatrixCreate), kM_renderWare},
    {"_ZN5CText4LoadEh", reinterpret_cast<void*>(&rec_CText_Load), kM_essentials},
    {"_ZN14CCarFXRenderer10InitialiseEv", reinterpret_cast<void*>(&rec_CCarFXRenderer_Initialise), kM_essentials},
    {"_ZN14CGrassRenderer10InitialiseEv", reinterpret_cast<void*>(&rec_CGrassRenderer_Initialise), kM_essentials},
    {"_ZN23CCustomBuildingRenderer10InitialiseEv", reinterpret_cast<void*>(&rec_CCustomBuildingRenderer_Initialise), kM_essentials},
    {"_ZN6CTimer10InitialiseEv", reinterpret_cast<void*>(&rec_CTimer_Initialise), kM_essentials},
    {"_ZN15CTouchInterface17LoadTouchControlsEv", reinterpret_cast<void*>(&rec_CTouchInterface_LoadTouchControls), kM_essentials},
    {"_ZN15CWidgetListShop12LoadFromFileEv", reinterpret_cast<void*>(&rec_CWidgetListShop_LoadFromFile), kM_essentials},
    {"_ZN14CTempColModels10InitialiseEv", reinterpret_cast<void*>(&rec_CTempColModels_Initialise), kM_coreData},
    {"_ZN16cHandlingDataMgr16LoadHandlingDataEv", reinterpret_cast<void*>(&rec_cHandlingDataMgr_LoadHandlingData), kM_coreData},
    {"_ZN14SurfaceInfos_c4InitEv", reinterpret_cast<void*>(&rec_SurfaceInfos_c_Init), kM_coreData},
    {"_ZN9CPedStats12LoadPedStatsEv", reinterpret_cast<void*>(&rec_CPedStats_LoadPedStats), kM_coreData},
    {"_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv", reinterpret_cast<void*>(&rec_CDecisionMakerTypesFileLoader_LoadDefaultDecisionMaker), kM_coreData},
    {"_ZN10CTimeCycle10InitialiseEb", reinterpret_cast<void*>(&rec_CTimeCycle_Initialise), kM_coreData},
    {"_ZN9CPopCycle10InitialiseEv", reinterpret_cast<void*>(&rec_CPopCycle_Initialise), kM_coreData},
    {"_ZN17CVehicleRecording17InitAtStartOfGameEv", reinterpret_cast<void*>(&rec_CVehicleRecording_InitAtStartOfGame), kM_coreData},
    {"_Z19NeedsAmazonDownloadv", reinterpret_cast<void*>(&rec_NeedsAmazonDownload), kM_coreData},
    {"_ZN12CAudioEngine10InitialiseEv", reinterpret_cast<void*>(&rec_CAudioEngine_Initialise), kM_coreData},
    {"_ZN14BreakManager_c4InitEv", reinterpret_cast<void*>(&rec_BreakManager_c_Init), kM_coreData},
    {"_ZN17BoneNodeManager_c4InitEv", reinterpret_cast<void*>(&rec_BoneNodeManager_c_Init), kM_coreData},
    {"_ZN16IKChainManager_c4InitEv", reinterpret_cast<void*>(&rec_IKChainManager_c_Init), kM_coreData},
    {"_Znam", reinterpret_cast<void*>(&rec_OperatorNewArray), kM_coreData},
    {"_ZN6CMaths15InitMathsTablesEv", reinterpret_cast<void*>(&rec_CMaths_InitMathsTables), kM_init1},
    {"_ZN6CPools10InitialiseEv", reinterpret_cast<void*>(&rec_CPools_Initialise), kM_init1},
    {"_ZN10CPlaceable15InitMatrixArrayEv", reinterpret_cast<void*>(&rec_CPlaceable_InitMatrixArray), kM_init1},
    {"_ZN8CIniFile11LoadIniFileEv", reinterpret_cast<void*>(&rec_CIniFile_LoadIniFile), kM_init1},
    {"_ZN10CGameLogic17InitAtStartOfGameEv", reinterpret_cast<void*>(&rec_CGameLogic_InitAtStartOfGame), kM_init1},
    {"_ZN9CGangWars17InitAtStartOfGameEv", reinterpret_cast<void*>(&rec_CGangWars_InitAtStartOfGame), kM_init1},
    {"_ZN14CConversations5ClearEv", reinterpret_cast<void*>(&rec_CConversations_Clear), kM_init1},
    {"_ZN25CPedToPlayerConversations5ClearEv", reinterpret_cast<void*>(&rec_CPedToPlayerConversations_Clear), kM_init1},
    {"_ZN13CQuadTreeNode8InitPoolEv", reinterpret_cast<void*>(&rec_CQuadTreeNode_InitPool), kM_init1},
    {"_ZN11CReferences4InitEv", reinterpret_cast<void*>(&rec_CReferences_Init), kM_init1},
    {"_ZN6CDebug19DebugInitTextBufferEv", reinterpret_cast<void*>(&rec_CDebug_DebugInitTextBuffer), kM_init1},
    {"_ZN11CTagManager4InitEv", reinterpret_cast<void*>(&rec_CTagManager_Init), kM_init1},
    {"_ZN8CWeather4InitEv", reinterpret_cast<void*>(&rec_CWeather_Init), kM_init1},
    {"_ZN6CCover4InitEv", reinterpret_cast<void*>(&rec_CCover_Init), kM_init1},
    {"_ZN10CCullZones4InitEv", reinterpret_cast<void*>(&rec_CCullZones_Init), kM_init1},
    {"_ZN10COcclusion4InitEv", reinterpret_cast<void*>(&rec_COcclusion_Init), kM_init1},
    {"_ZN10CCollision4InitEv", reinterpret_cast<void*>(&rec_CCollision_Init), kM_init1},
    {"_ZN6CBirds4InitEv", reinterpret_cast<void*>(&rec_CBirds_Init), kM_init1},
    {"_ZN17CEntryExitManager4InitEv", reinterpret_cast<void*>(&rec_CEntryExitManager_Init), kM_init1},
    {"_ZN17CStuntJumpManager4InitEv", reinterpret_cast<void*>(&rec_CStuntJumpManager_Init), kM_init1},
    {"_ZN10CSetPieces4InitEv", reinterpret_cast<void*>(&rec_CSetPieces_Init), kM_init1},
    {"_ZN9CTheZones4InitEv", reinterpret_cast<void*>(&rec_CTheZones_Init), kM_init1},
    {"_ZN12CUserDisplay4InitEv", reinterpret_cast<void*>(&rec_CUserDisplay_Init), kM_init1},
    {"_ZN9CMessages4InitEv", reinterpret_cast<void*>(&rec_CMessages_Init), kM_init1},
    {"_ZN17CVehicleRecording4InitEv", reinterpret_cast<void*>(&rec_CVehicleRecording_Init), kM_init1},
    {"_ZN8CRestart10InitialiseEv", reinterpret_cast<void*>(&rec_CRestart_Initialise), kM_init1},
    {"_ZN6CWorld10InitialiseEv", reinterpret_cast<void*>(&rec_CWorld_Initialise), kM_init1},
    {"_ZN12CAnimManager10InitialiseEv", reinterpret_cast<void*>(&rec_CAnimManager_Initialise), kM_init1},
    {"_ZN12CCutsceneMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CCutsceneMgr_Initialise), kM_init1},
    {"_ZN8CCarCtrl4InitEv", reinterpret_cast<void*>(&rec_CCarCtrl_Init), kM_init1},
    {"_Z16InitModelIndicesv", reinterpret_cast<void*>(&rec_InitModelIndices), kM_init1},
    {"_ZN10CModelInfo10InitialiseEv", reinterpret_cast<void*>(&rec_CModelInfo_Initialise), kM_init1},
    {"_ZN8CPickups4InitEv", reinterpret_cast<void*>(&rec_CPickups_Init), kM_init1},
    {"_ZN17CTheCarGenerators4InitEv", reinterpret_cast<void*>(&rec_CTheCarGenerators_Init), kM_init1},
    {"_ZN8CGarages4InitEv", reinterpret_cast<void*>(&rec_CGarages_Init), kM_init1},
    {"_ZN11CAudioZones4InitEv", reinterpret_cast<void*>(&rec_CAudioZones_Init), kM_init1},
    {"_ZN10CStreaming13InitImageListEv", reinterpret_cast<void*>(&rec_CStreaming_InitImageList), kM_init1},
    {"_ZN10CStreaming11ReadIniFileEv", reinterpret_cast<void*>(&rec_CStreaming_ReadIniFile), kM_init1},
    {"_ZN16CTaskSimpleFight13LoadMeleeDataEv", reinterpret_cast<void*>(&rec_CTaskSimpleFight_LoadMeleeData), kM_init1},
    {"_ZN6CCheat11ResetCheatsEv", reinterpret_cast<void*>(&rec_CCheat_ResetCheats), kM_init1},
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b", reinterpret_cast<void*>(&rec_CTxdStore_AddTxdSlot), kM_init1},
    {"_ZN9CTxdStore6CreateEi", reinterpret_cast<void*>(&rec_CTxdStore_Create), kM_init1},
    {"_ZN9CTxdStore6AddRefEi", reinterpret_cast<void*>(&rec_CTxdStore_AddRef), kM_init1},
    {"_ZN9CTxdStore7LoadTxdEiPKc", reinterpret_cast<void*>(&rec_CTxdStore_LoadTxd), kM_init1},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", reinterpret_cast<void*>(&rec_CTxdStore_SetCurrentTxd), kM_init1},
    {"_ZN9CPlantMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CPlantMgr_Initialise), kM_init1},
    {"_ZN18CCustomRoadsignMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CCustomRoadsignMgr_Initialise), kM_init1},
    {"_ZN9CMessages31ClearAllMessagesDisplayedByGameEh", reinterpret_cast<void*>(&rec_CMessages_ClearAllMessagesDisplayedByGame), kM_init1},
    {"_ZN9CPathFind4InitEv", reinterpret_cast<void*>(&rec_CPathFind_Init), kM_init1},
    {"_ZN9CPathFind23AllocatePathFindInfoMemEv", reinterpret_cast<void*>(&rec_CPathFind_AllocatePathFindInfoMem), kM_init1},
    {"_ZN4Fx_c4InitEv", reinterpret_cast<void*>(&rec_Fx_c_Init), kM_init1},
    {"_ZN9CTheZones16PostZoneCreationEv", reinterpret_cast<void*>(&rec_CTheZones_PostZoneCreation), kM_init2},
    {"_ZN17CEntryExitManager22PostEntryExitsCreationEv", reinterpret_cast<void*>(&rec_CEntryExitManager_PostEntryExitsCreation), kM_init2},
    {"_Z16TestModelIndicesv", reinterpret_cast<void*>(&rec_TestModelIndices), kM_init2},
    {"_ZN8CClothes4InitEv", reinterpret_cast<void*>(&rec_CClothes_Init), kM_init2},
    {"_ZN11CWaterLevel20WaterLevelInitialiseEv", reinterpret_cast<void*>(&rec_CWaterLevel_WaterLevelInitialise), kM_init2},
    {"_ZN10CStreaming19LoadInitialVehiclesEv", reinterpret_cast<void*>(&rec_CStreaming_LoadInitialVehicles), kM_init2},
    {"_ZN10CStreaming15LoadInitialPedsEv", reinterpret_cast<void*>(&rec_CStreaming_LoadInitialPeds), kM_init2},
    {"_ZN12CAnimManager13LoadAnimFilesEv", reinterpret_cast<void*>(&rec_CAnimManager_LoadAnimFiles), kM_init2},
    {"_ZN10CStreaming18LoadInitialWeaponsEv", reinterpret_cast<void*>(&rec_CStreaming_LoadInitialWeapons), kM_init2},
    {"_ZN4CPed10InitialiseEv", reinterpret_cast<void*>(&rec_CPed_Initialise), kM_init2},
    {"_ZN9CRenderer4InitEv", reinterpret_cast<void*>(&rec_CRenderer_Init), kM_init2},
    {"_ZN6CRadar10InitialiseEv", reinterpret_cast<void*>(&rec_CRadar_Initialise), kM_init2},
    {"_ZN6CRadar12LoadTexturesEv", reinterpret_cast<void*>(&rec_CRadar_LoadTextures), kM_init2},
    {"_ZN7CWeapon17InitialiseWeaponsEv", reinterpret_cast<void*>(&rec_CWeapon_InitialiseWeapons), kM_init2},
    {"_ZN11CRoadBlocks4InitEv", reinterpret_cast<void*>(&rec_CRoadBlocks_Init), kM_init2},
    {"_ZN11CPopulation10InitialiseEv", reinterpret_cast<void*>(&rec_CPopulation_Initialise), kM_init2},
    {"_ZN8CCoronas4InitEv", reinterpret_cast<void*>(&rec_CCoronas_Init), kM_init2},
    {"_ZN8CShadows4InitEv", reinterpret_cast<void*>(&rec_CShadows_Init), kM_init2},
    {"_ZN14CWeaponEffects4InitEv", reinterpret_cast<void*>(&rec_CWeaponEffects_Init), kM_init2},
    {"_ZN10CSkidmarks4InitEv", reinterpret_cast<void*>(&rec_CSkidmarks_Init), kM_init2},
    {"_ZN6CGlass4InitEv", reinterpret_cast<void*>(&rec_CGlass_Init), kM_init2},
    {"_ZN8CGarages17Init_AfterRestartEv", reinterpret_cast<void*>(&rec_CGarages_Init_AfterRestart), kM_init2},
    {"_ZN11CTheScripts4InitEv", reinterpret_cast<void*>(&rec_CTheScripts_Init), kM_init2},
    {"_ZN6CGangs10InitialiseEv", reinterpret_cast<void*>(&rec_CGangs_Initialise), kM_init2},
    {"_ZN5CHeli9InitHelisEv", reinterpret_cast<void*>(&rec_CHeli_InitHelis), kM_init2},
    {"_ZN7CCranes10InitCranesEv", reinterpret_cast<void*>(&rec_CCranes_InitCranes), kM_init2},
    {"_ZN13CMovingThings4InitEv", reinterpret_cast<void*>(&rec_CMovingThings_Init), kM_init2},
    {"_ZN7CDarkel4InitEv", reinterpret_cast<void*>(&rec_CDarkel_Init), kM_init2},
    {"_ZN8CGridRef4InitEv", reinterpret_cast<void*>(&rec_CGridRef_Init), kM_init2},
    {"_ZN6CStats4InitEv", reinterpret_cast<void*>(&rec_CStats_Init), kM_init2},
    {"_ZN7CClouds4InitEv", reinterpret_cast<void*>(&rec_CClouds_Init), kM_init2},
    {"_ZN10CSpecialFX4InitEv", reinterpret_cast<void*>(&rec_CSpecialFX_Init), kM_init2},
    {"_ZN6CRopes4InitEv", reinterpret_cast<void*>(&rec_CRopes_Init), kM_init2},
    {"_ZN13CWaterCannons4InitEv", reinterpret_cast<void*>(&rec_CWaterCannons_Init), kM_init2},
    {"_ZN7CBridge4InitEv", reinterpret_cast<void*>(&rec_CBridge_Init), kM_init2},
    {"_ZN10CPedGroups4InitEv", reinterpret_cast<void*>(&rec_CPedGroups_Init), kM_init2},
    {"_ZN24CInformFriendsEventQueue4InitEv", reinterpret_cast<void*>(&rec_CInformFriendsEventQueue_Init), kM_init2},
    {"_ZN22CInformGroupEventQueue4InitEv", reinterpret_cast<void*>(&rec_CInformGroupEventQueue_Init), kM_init2},
    {"_ZN9CShopping4InitEv", reinterpret_cast<void*>(&rec_CShopping_Init), kM_init2},
    {"_Z13LoadingScreenPKcS0_S0_", reinterpret_cast<void*>(&rec_LoadingScreen), kM_init2|kM_init3},
    {"_ZN9CPathFind15PreparePathDataEv", reinterpret_cast<void*>(&rec_CPathFind_PreparePathData), kM_init2},
    {"_ZN11CPlayerInfo5ClearEv", reinterpret_cast<void*>(&rec_CPlayerInfo_Clear), kM_init2},
    {"_ZN11CPlayerInfo14LoadPlayerSkinEv", reinterpret_cast<void*>(&rec_CPlayerInfo_LoadPlayerSkin), kM_init2},
    {"_ZN5CDraw6SetFOVEfb", reinterpret_cast<void*>(&rec_CDraw_SetFOV), kM_init2},
    {"_ZN18CCustomCarPlateMgr10InitialiseEv", reinterpret_cast<void*>(&rec_CCustomCarPlateMgr_Initialise), kM_init2},
    {"_ZN10CStreaming22LoadAllRequestedModelsEb", reinterpret_cast<void*>(&rec_CStreaming_LoadAllRequestedModels), kM_init2},
    {"_ZN6CClock10InitialiseEj", reinterpret_cast<void*>(&rec_CClock_Initialise), kM_init2},
    {"_ZN4CPad6GetPadEi", reinterpret_cast<void*>(&rec_CPad_GetPad), kM_init3},
    {"_ZN4CPad5ClearEbb", reinterpret_cast<void*>(&rec_CPad_Clear), kM_init3},
    {"_ZN17InteriorManager_c4InitEv", reinterpret_cast<void*>(&rec_InteriorManager_c_Init), kM_init3},
    {"_ZN15ProcObjectMan_c4InitEv", reinterpret_cast<void*>(&rec_ProcObjectMan_c_Init), kM_init3},
    {"_ZN22WaterCreatureManager_c4InitEv", reinterpret_cast<void*>(&rec_WaterCreatureManager_c_Init), kM_init3},
    {"_ZN22CRealTimeShadowManager4InitEv", reinterpret_cast<void*>(&rec_CRealTimeShadowManager_Init), kM_init3},
    {"_Z14RsRwInitializePv", reinterpret_cast<void*>(&rec_RsRwInitialize), kM_init3d|kM_gameInit},
    {"_ZN5CGame20InitialiseRenderWareEv", reinterpret_cast<void*>(&rec_CGame_InitialiseRenderWare), kM_init3d|kM_gameInit},
    {"_Z7RsTimerv", reinterpret_cast<void*>(&rec_RsTimer), kM_gameInit},
    {"srand", reinterpret_cast<void*>(&rec_srand), kM_gameInit},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", reinterpret_cast<void*>(&rec_CFileMgr_OpenFile), kM_validate|kM_coords},
    {"_ZN8CFileMgr4SeekEyii", reinterpret_cast<void*>(&rec_CFileMgr_Seek), kM_validate},
    {"_ZN8CFileMgr9ReadBytesEyPci", reinterpret_cast<void*>(&rec_CFileMgr_ReadBytes), kM_validate},
    {"_ZN8CFileMgr9CloseFileEy", reinterpret_cast<void*>(&rec_CFileMgr_CloseFile), kM_validate|kM_coords},
    {"_Z13LoadingScreenPKcS0_S0_", reinterpret_cast<void*>(&rec_LoadingScreen2), kM_validate},
    {"_ZN11CFileLoader8LoadLineEy", reinterpret_cast<void*>(&rec_CFileLoader_LoadLine), kM_coords},
    {"_ZN10CStreaming9LoadSceneERK7CVector", reinterpret_cast<void*>(&rec_CStreaming_LoadScene), kM_coords},
    {"_Z14RwCameraCreatev", reinterpret_cast<void*>(&rec_RwCameraCreate), kM_cameraCreate},
    {"_Z13RwFrameCreatev", reinterpret_cast<void*>(&rec_RwFrameCreate), kM_cameraCreate|kM_lights},
    {"_Z25_rwObjectHasFrameSetFramePvP7RwFrame", reinterpret_cast<void*>(&rec__rwObjectHasFrameSetFrame), kM_cameraCreate|kM_lights},
    {"_Z14RwRasterCreateiiii", reinterpret_cast<void*>(&rec_RwRasterCreate), kM_cameraCreate},
    {"_Z13CameraDestroyP8RwCamera", reinterpret_cast<void*>(&rec_CameraDestroy2), kM_cameraCreate},
    {"_Z13RpLightCreatei", reinterpret_cast<void*>(&rec_RpLightCreate), kM_lights},
    {"_Z15RpLightSetColorP7RpLightPK10RwRGBAReal", reinterpret_cast<void*>(&rec_RpLightSetColor), kM_lights},
    {"_Z16RpLightSetRadiusP7RpLightf", reinterpret_cast<void*>(&rec_RpLightSetRadius), kM_lights},
    {"_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType", reinterpret_cast<void*>(&rec_RwFrameRotate), kM_lights},
    {"_Z15RpWorldAddLightP7RpWorldP7RpLight", reinterpret_cast<void*>(&rec_RpWorldAddLight), kM_lights},};

struct DataSlot {
    const char* mangled;
    void* value[2];
    uint32_t mask;
    bool optional;
};
const DataSlot kData[] = {
    {"TheCamera", {g_fix[0].camera, g_fix[1].camera}, kM_renderWare, false},
    {"Scene", {g_fix[0].scene, g_fix[1].scene}, kM_renderWare, false},
    {"RsGlobal", {g_fix[0].rsGlobal, g_fix[1].rsGlobal}, kM_renderWare, false},
    {"TheText", {g_fix[0].text, g_fix[1].text}, kM_essentials, false},
    {"AudioEngine", {g_fix[0].audioEng, g_fix[1].audioEng}, kM_coreData, false},
    {"mod_HandlingManager", {g_fix[0].handling, g_fix[1].handling}, kM_coreData, false},
    {"g_surfaceInfos", {g_fix[0].surface, g_fix[1].surface}, kM_coreData, false},
    {"g_breakMan", {g_fix[0].breakMan, g_fix[1].breakMan}, kM_coreData, false},
    {"g_boneNodeMan", {g_fix[0].boneMan, g_fix[1].boneMan}, kM_coreData, false},
    {"g_ikChainMan", {g_fix[0].ikMan, g_fix[1].ikMan}, kM_coreData, false},
    {"_ZN9CPedStats13ms_apPedStatsE", {&g_fix[0].msPedStats, &g_fix[1].msPedStats}, kM_coreData, false},
    {"ThePaths", {g_fix[0].paths, g_fix[1].paths}, kM_init1 | kM_init2, false},
    {"g_fx", {g_fix[0].fx, g_fix[1].fx}, kM_init1, false},
    {"gameTxdSlot", {&g_fix[0].gameTxdSlot, &g_fix[1].gameTxdSlot}, kM_init1, false},
    {"_ZN6CWorld7PlayersE", {g_fix[0].players, g_fix[1].players}, kM_init2 | kM_coords, false},
    {"_ZN6CWorld13PlayerInFocusE", {&g_fix[0].playerInFocus, &g_fix[1].playerInFocus}, kM_init2, false},
    {"_ZN8CCredits13bCreditsGoingE", {&g_fix[0].bCredits, &g_fix[1].bCredits}, kM_init2, false},
    {"_ZN5CDraw15ms_fLODDistanceE", {&g_fix[0].lodDist, &g_fix[1].lodDist}, kM_init2, false},
    {"g_interiorMan", {g_fix[0].interiorMan, g_fix[1].interiorMan}, kM_init3, false},
    {"g_procObjMan", {g_fix[0].procObjMan, g_fix[1].procObjMan}, kM_init3, false},
    {"g_waterCreatureMan", {g_fix[0].waterMan, g_fix[1].waterMan}, kM_init3, false},
    {"g_realTimeShadowMan", {g_fix[0].shadowMan, g_fix[1].shadowMan}, kM_init3, false},
    {"version_name", {g_fix[0].versionName, g_fix[1].versionName}, kM_validate, false},
    {"pAmbient", {&g_fix[0].pAmbient, &g_fix[1].pAmbient}, kM_lights, false},
    {"pDirect", {&g_fix[0].pDirect, &g_fix[1].pDirect}, kM_lights, false},
    {"pExtraDirectionals", {g_fix[0].pExtra, g_fix[1].pExtra}, kM_lights, false},
    // Statik CGame sendiri: opsional (lihat header).
    {"_ZN5CGame8aDatFileE", {g_fix[0].aDatFile, g_fix[1].aDatFile}, kM_init1, true},
    {"_ZN5CGame9currLevelE", {&g_fix[0].currLevel, &g_fix[1].currLevel}, kM_init1, true},
    {"_ZN5CGame8currAreaE", {&g_fix[0].currArea, &g_fix[1].currArea}, kM_init1, true},
    {"_ZN5CGame17m_pWorkingMatrix1E", {&g_fix[0].work1, &g_fix[1].work1}, kM_renderWare, true},
    {"_ZN5CGame17m_pWorkingMatrix2E", {&g_fix[0].work2, &g_fix[1].work2}, kM_renderWare, true},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_Z12Initialise3DPv", f.init3d[0], f.init3d[1]) ||
        !c.pair("_ZN5CGame20InitialiseRenderWareEv", f.renderWare[0], f.renderWare[1]) ||
        !c.pair("_Z8GameInitv", f.gameInit[0], f.gameInit[1]) ||
        !c.pair("_Z15ValidateVersionv", f.validate[0], f.validate[1]) ||
        !c.pair("_Z12CameraCreateiii", f.cameraCreate[0], f.cameraCreate[1]) ||
        !c.pair("_Z12LightsCreateP7RpWorld", f.lights[0], f.lights[1]) ||
        !c.pair("_ZN5CGame27InitialiseEssentialsAfterRWEv", f.essentials[0], f.essentials[1]) ||
        !c.pair("_ZN5CGame25InitialiseCoreDataAfterRWEv", f.coreData[0], f.coreData[1]) ||
        !c.pair("_ZN5CGame5Init1EPKc", f.init1[0], f.init1[1]) ||
        !c.pair("_ZN5CGame5Init2EPKc", f.init2[0], f.init2[1]) ||
        !c.pair("_ZN5CGame5Init3EPKc", f.init3[0], f.init3[1]) ||
        !c.pair("_Z20ReadPlayerCoordsFilev", f.coords[0], f.coords[1]))
        return false;
    g_fns = &f;
    g_gamePatched[0] = g_gamePatched[1] = false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.renderWare[side]);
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
            c.check(found, (std::string("w52 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.mangled).c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + d.mangled, d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            if (std::strcmp(d.mangled, "_ZN5CGame8currAreaE") == 0 ||
                std::strcmp(d.mangled, "_ZN5CGame17m_pWorkingMatrix1E") == 0)
                g_gamePatched[side] = found;
            if (!d.optional) {
                c.check(found, (std::string("w52 slot GOT data ") +
                                (side ? "rev " : "orig ") + d.mangled).c_str());
                if (!found) ok = false;
            }
        }
    }
    c.check(ok, "w52 GOT patch sink+global init-overlay");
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
    std::string s = "state(scene=" + tagPtr(rd<void*>(F.scene, 0)) + "/" +
        tagPtr(rd<void*>(F.scene, 8)) +
        ",gameTxdSlot=" + num(F.gameTxdSlot) +
        ",lod=" + fbits(F.lodDist) +
        ",playerInFocus=" + num(F.playerInFocus) +
        ",bCredits=" + num(F.bCredits) +
        ",version=" + hashBytes(F.versionName, sizeof F.versionName) +
        ",ambient=" + tagPtr(F.pAmbient) +
        ",direct=" + tagPtr(F.pDirect) +
        ",extra=" + tagPtr(F.pExtra[0]) + "/" + tagPtr(F.pExtra[1]) +
        "/" + tagPtr(F.pExtra[2]) +
        ",msPedStats=" + tagPtr(F.msPedStats) +
        ",handling=" + fbits(rd<float>(F.handling, 0)) + "/" +
        fbits(rd<float>(F.handling, 4)) + "/" +
        fbits(rd<float>(F.handling, 8)) + "/" +
        fbits(rd<float>(F.handling, 0xC)) + "/" +
        fbits(rd<float>(F.handling, 0x10)) +
        ",pedStatsHash=" + hashBytes(F.pedStats, 0x8BC) +
        ",pedPos=" + fbits(rd<float>(F.ped, 8)) + "/" +
        fbits(rd<float>(F.ped, 12)) + "/" + fbits(rd<float>(F.ped, 16)) +
        ",pedMatPos=" + fbits(rd<float>(F.pedMatrix, 0x30)) + "/" +
        fbits(rd<float>(F.pedMatrix, 0x34)) + "/" +
        fbits(rd<float>(F.pedMatrix, 0x38));
    if (g_gamePatched[side]) {
        s += ",currArea=" + num(F.currArea) + ",currLevel=" + num(F.currLevel) +
             ",aDatFile=" + std::string(F.aDatFile) +
             ",work=" + tagPtr(F.work1) + "/" + tagPtr(F.work2);
    } else {
        s += ",gameStatics=unpatched";
    }
    return s + ")";
}
std::string encodeVersion(const std::string& plain) {
    std::string enc;
    for (char ch : plain) enc += (char)((unsigned char)ch + 0x17);
    return enc;
}

} // namespace wave52

// ------------------------------------------------------------- cases
DT_TEST(wave52, w52_init3d, "_Z12Initialise3DPv") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_init3d)) return;
    auto run = [&](int side) {
        out("ret=" + num(f.init3d[side](g_fix[side].camera)));
    };
    script(c, {"RsRwInitialize(CAMERA)->0", "ret=0"},
           {"CGame_InitialiseRenderWare"}, "w52 init3d rs gagal", [&](int side) {
               g_pre.rsInit.set({0});
               run(side);
           });
    script(c, {"RsRwInitialize(CAMERA)->1", "CGame_InitialiseRenderWare()->1",
               "ret=1"},
           {}, "w52 init3d sukses", [&](int side) {
               g_pre.rsInit.set({1});
               g_pre.renderWare.set({1});
               run(side);
           });
    script(c, {"RsRwInitialize(CAMERA)->5", "CGame_InitialiseRenderWare()->0",
               "ret=0"},
           {}, "w52 init3d renderware gagal", [&](int side) {
               g_pre.rsInit.set({5});
               g_pre.renderWare.set({0});
               run(side);
           });
}

DT_TEST(wave52, w52_renderware, "_ZN5CGame20InitialiseRenderWareEv") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_renderWare)) return;
    auto run = [&](int side) {
        out("ret=" + num(f.renderWare[side]() ? 1 : 0));
        out(stateLine(side));
    };
    script(c, {"ValidateVersion()", "CTxdStore_Initialise()",
               "CVisibilityPlugins_Initialise()",
               "TextureDatabaseRuntime_Load(mobile,0,6)",
               "TextureDatabaseRuntime_Load(txd,0,6)",
               "TextureDatabaseRuntime_Load(gta3,0,6)",
               "TextureDatabaseRuntime_Load(gta_int,0,6)",
               "TextureDatabaseRuntime_Load(cutscene,0,6)",
               "UseHiDetailPlayer()->1",
               "TextureDatabaseRuntime_Load(playerhi,0,4)",
               "TextureDatabaseRuntime_Load(menu,0,4)",
               "CameraCreate(640,480,1)->RWCAM", "CCamera_Init(CAMERA)",
               "CCamera_SetRwCamera(CAMERA,RWCAM)",
               "RpWorldAddCamera(WORLD,RWCAM)", "LightsCreate(WORLD)",
               "CreateDebugFont()", "CFont_Initialise()", "CHud_Initialise()",
               "CPlayerSkin_Initialise()", "CPostEffects_Initialise()",
               "RwMatrixCreate()->MATRIX0", "RwMatrixCreate()->MATRIX1",
               "ret=1", "scene=WORLD/RWCAM"},
           {"CameraDestroy"}, "w52 renderware sukses hi", [&](int side) {
               g_pre.hiDetail.set({1});
               g_pre.cameraMode.set({1});
               g_pre.worldMode.set({1});
               run(side);
           });
    script(c, {"UseHiDetailPlayer()->0",
               "TextureDatabaseRuntime_Load(player,0,4)", "ret=1"},
           {"playerhi"}, "w52 renderware sukses lo", [&](int side) {
               g_pre.hiDetail.set({0});
               g_pre.cameraMode.set({1});
               g_pre.worldMode.set({1});
               run(side);
           });
    script(c, {"CameraCreate(640,480,1)->null", "ret=0", "scene=null/null"},
           {"CCamera_Init", "RpWorldCreate"}, "w52 renderware camera null",
           [&](int side) {
               g_pre.hiDetail.set({1});
               g_pre.cameraMode.set({0});
               run(side);
           });
    script(c, {"CameraDestroy(RWCAM)", "ret=0", "scene=null/null"},
           {"LightsCreate", "RwMatrixCreate"}, "w52 renderware world null",
           [&](int side) {
               g_pre.hiDetail.set({0});
               g_pre.cameraMode.set({1});
               g_pre.worldMode.set({0});
               run(side);
           });
}

DT_TEST(wave52, w52_gameinit, "_Z8GameInitv") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_gameInit)) return;
    script(c, {"RsRwInitialize(null)->1", "CGame_InitialiseRenderWare()->1",
               "RsTimer()->12345", "srand(12345)"},
           {}, "w52 gameinit sukses", [&](int side) {
               g_pre.rsInit.set({1});
               g_pre.renderWare.set({1});
               g_pre.rsTimer.set({12345});
               f.gameInit[side]();
           });
    script(c, {"RsRwInitialize(null)->0", "RsTimer()->777", "srand(777)"},
           {"CGame_InitialiseRenderWare"}, "w52 gameinit rs gagal",
           [&](int side) {
               g_pre.rsInit.set({0});
               g_pre.rsTimer.set({777});
               f.gameInit[side]();
           });
}

DT_TEST(wave52, w52_validate, "_Z15ValidateVersionv") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_validate)) return;
    auto run = [&](int side, const std::string& plain) {
        g_pre.openFile.set({4660});
        g_pre.bytes = encodeVersion(plain);
        f.validate[side]();
        out(stateLine(side));
    };
    // Jalur invalid/hilang = infinite loop asli, sengaja tidak diuji.
    script(c, {"CFileMgr_OpenFile(models\\coll\\peds.col,rb)->4660",
               "CFileMgr_Seek(4660,100,0)", "CFileMgr_Seek(4660,99,1)",
               "CFileMgr_CloseFile(4660)"},
           {"LoadingScreen"}, "w52 validate suffix pendek", [&](int side) {
               run(side, std::string("grandtheftauto3v1.0") + '\0');
           });
    script(c, {"CFileMgr_CloseFile(4660)"}, {"LoadingScreen"},
           "w52 validate suffix 60", [&](int side) {
               run(side, "grandtheftauto3" + std::string(60, 'A') + '\0');
           });
    script(c, {"CFileMgr_CloseFile(4660)"}, {"LoadingScreen"},
           "w52 validate 128 tanpa nul", [&](int side) {
               run(side, "grandtheftauto3" + std::string(113, 'B'));
           });
}

DT_TEST(wave52, w52_cameracreate, "_Z12CameraCreateiii") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_cameraCreate)) return;
    auto run = [&](int side, int z) {
        void* ret = f.cameraCreate[side](640, 480, z);
        Fixture& F = g_fix[side];
        out("ret=" + tagPtr(ret) + ",frame=" +
            tagPtr(rd<void*>(F.rwCam, 8)) + ",fb=" +
            tagPtr(rd<void*>(F.rwCam, 0x80)) + ",zb=" +
            tagPtr(rd<void*>(F.rwCam, 0x88)));
    };
    script(c, {"RwCameraCreate()->RWCAM", "RwFrameCreate()->FRAME0",
               "_rwObjectHasFrameSetFrame(RWCAM,FRAME0)",
               "RwRasterCreate(640,480,0,2)->RASTER0",
               "RwRasterCreate(640,480,0,1)->RASTER1",
               "ret=RWCAM,frame=FRAME0,fb=RASTER0,zb=RASTER1"},
           {"CameraDestroy"}, "w52 cameracreate sukses z", [&](int side) {
               g_pre.camCreateMode.set({1});
               g_pre.frameMode.set({1});
               g_pre.rasterMode.set({1, 1});
               g_pre.rasterWord.set({1, 1});
               run(side, 1);
           });
    script(c, {"ret=RWCAM,frame=FRAME0,fb=RASTER0,zb=null"},
           {"CameraDestroy", "RwRasterCreate(640,480,0,1)"},
           "w52 cameracreate sukses tanpa z", [&](int side) {
               g_pre.camCreateMode.set({1});
               g_pre.frameMode.set({1});
               g_pre.rasterMode.set({1});
               g_pre.rasterWord.set({1});
               run(side, 0);
           });
    script(c, {"RwCameraCreate()->null", "CameraDestroy(null)", "ret=null"},
           {"RwFrameCreate"}, "w52 cameracreate camera null", [&](int side) {
               g_pre.camCreateMode.set({0});
               run(side, 1);
           });
    script(c, {"CameraDestroy(RWCAM)", "ret=null"}, {},
           "w52 cameracreate frame null", [&](int side) {
               g_pre.camCreateMode.set({1});
               g_pre.frameMode.set({0});
               g_pre.rasterMode.set({1, 1});
               g_pre.rasterWord.set({1, 1});
               run(side, 1);
           });
    script(c, {"CameraDestroy(RWCAM)", "ret=null"}, {},
           "w52 cameracreate fb word null", [&](int side) {
               g_pre.camCreateMode.set({1});
               g_pre.frameMode.set({1});
               g_pre.rasterMode.set({1, 1});
               g_pre.rasterWord.set({0, 1});
               run(side, 1);
           });
    script(c, {"CameraDestroy(RWCAM)", "ret=null"}, {},
           "w52 cameracreate zb null", [&](int side) {
               g_pre.camCreateMode.set({1});
               g_pre.frameMode.set({1});
               g_pre.rasterMode.set({1, 0});
               g_pre.rasterWord.set({1, 1});
               run(side, 1);
           });
}

DT_TEST(wave52, w52_lights, "_Z12LightsCreateP7RpWorld") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_lights)) return;
    script(c, {"ret=null"}, {"RpLightCreate"}, "w52 lights world null",
           [&](int side) {
               out("ret=" + tagPtr(f.lights[side](nullptr)));
               out(stateLine(side));
           });
    script(c, {"RpLightCreate(2)->LIGHT0", "RpLightSetColor(LIGHT0,",
               "RpLightCreate(1)->LIGHT1", "RpLightSetRadius(LIGHT1,",
               "RwFrameCreate()->FRAME0",
               "_rwObjectHasFrameSetFrame(LIGHT1,FRAME0)",
               "RwFrameRotate(FRAME0,", "RpWorldAddLight(WORLD,LIGHT0)",
               "RpWorldAddLight(WORLD,LIGHT1)",
               "RpWorldAddLight(WORLD,LIGHT2)",
               "RpWorldAddLight(WORLD,LIGHT3)",
               "RpWorldAddLight(WORLD,LIGHT4)", "ret=WORLD",
               "ambient=LIGHT0", "direct=LIGHT1",
               "extra=LIGHT2/LIGHT3/LIGHT4"},
           {}, "w52 lights penuh", [&](int side) {
               g_pre.frameMode.set({1, 1, 1, 1});
               void* ret = f.lights[side](g_fix[side].world);
               out("ret=" + tagPtr(ret));
               std::string flags = "flags=";
               for (int i = 0; i < 5; ++i)
                   flags += num(g_fix[side].lights[i][2]) + "/";
               out(flags);
               out(stateLine(side));
           });
}

DT_TEST(wave52, w52_essentials, "_ZN5CGame27InitialiseEssentialsAfterRWEv") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_essentials)) return;
    auto run = [&](int side) {
        out("ret=" + num(f.essentials[side]() ? 1 : 0));
    };
    script(c, {"CText_Load(TEXT,0)", "CCarFXRenderer_Initialise()->1",
               "CGrassRenderer_Initialise()->1",
               "CCustomBuildingRenderer_Initialise()->1",
               "CTimer_Initialise()", "CTouchInterface_LoadTouchControls()",
               "CWidgetListShop_LoadFromFile()", "ret=1"},
           {}, "w52 essentials sukses", [&](int side) {
               g_pre.boolQ[kQCarFx].set({1});
               g_pre.boolQ[kQGrass].set({1});
               g_pre.boolQ[kQCustomBld].set({1});
               run(side);
           });
    script(c, {"CCarFXRenderer_Initialise()->0", "ret=0"},
           {"CGrassRenderer_Initialise"}, "w52 essentials carfx gagal",
           [&](int side) {
               g_pre.boolQ[kQCarFx].set({0});
               run(side);
           });
    script(c, {"CGrassRenderer_Initialise()->0", "ret=0"},
           {"CCustomBuildingRenderer_Initialise"},
           "w52 essentials grass gagal", [&](int side) {
               g_pre.boolQ[kQCarFx].set({1});
               g_pre.boolQ[kQGrass].set({0});
               run(side);
           });
    script(c, {"CCustomBuildingRenderer_Initialise()->0", "ret=0"},
           {"CTimer_Initialise"}, "w52 essentials custom gagal",
           [&](int side) {
               g_pre.boolQ[kQCarFx].set({1});
               g_pre.boolQ[kQGrass].set({1});
               g_pre.boolQ[kQCustomBld].set({0});
               run(side);
           });
}

DT_TEST(wave52, w52_coredata, "_ZN5CGame25InitialiseCoreDataAfterRWEv") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_coreData)) return;
    auto run = [&](int side) {
        out("ret=" + num(f.coreData[side]() ? 1 : 0));
        out(stateLine(side));
    };
    auto arm = [&](int amazon, int audio, int brk, int bone, int ik) {
        g_pre.amazon.set({amazon});
        g_pre.boolQ[kQAudio].set({audio});
        g_pre.boolQ[kQBreak].set({brk});
        g_pre.boolQ[kQBone].set({bone});
        g_pre.boolQ[kQIk].set({ik});
    };
    script(c, {"CTempColModels_Initialise()",
               "cHandlingDataMgr_LoadHandlingData(HANDLING)",
               "SurfaceInfos_c_Init(SURFACE)",
               "operator_new_array(2236)->PEDSTATS",
               "CPedStats_LoadPedStats()",
               "CDecisionMakerTypesFileLoader_LoadDefaultDecisionMaker()",
               "CTimeCycle_Initialise(0)", "CPopCycle_Initialise()",
               "CVehicleRecording_InitAtStartOfGame()",
               "NeedsAmazonDownload()->0",
               "CAudioEngine_Initialise(AUDIOENG)->1",
               "BreakManager_c_Init(BREAKMAN)->1",
               "BoneNodeManager_c_Init(BONEMAN)->1",
               "IKChainManager_c_Init(IKMAN)->1", "ret=0",
               "msPedStats=PEDSTATS"},
           {}, "w52 coredata inverse ik", [&](int side) {
               arm(0, 1, 1, 1, 1);
               run(side);
           });
    script(c, {"IKChainManager_c_Init(IKMAN)->0", "ret=1"}, {},
           "w52 coredata ik gagal ret1", [&](int side) {
               arm(0, 1, 1, 1, 0);
               run(side);
           });
    script(c, {"NeedsAmazonDownload()->1", "ret=0"},
           {"CAudioEngine_Initialise"}, "w52 coredata amazon",
           [&](int side) {
               arm(1, 1, 1, 1, 1);
               run(side);
           });
    script(c, {"CAudioEngine_Initialise(AUDIOENG)->0", "ret=0"},
           {"BreakManager_c_Init"}, "w52 coredata audio gagal",
           [&](int side) {
               arm(0, 0, 1, 1, 1);
               run(side);
           });
    script(c, {"BreakManager_c_Init(BREAKMAN)->0", "ret=0"},
           {"BoneNodeManager_c_Init"}, "w52 coredata break gagal",
           [&](int side) {
               arm(0, 1, 0, 1, 1);
               run(side);
           });
    script(c, {"BoneNodeManager_c_Init(BONEMAN)->0", "ret=0"},
           {"IKChainManager_c_Init"}, "w52 coredata bone gagal",
           [&](int side) {
               arm(0, 1, 1, 0, 1);
               run(side);
           });
}

DT_TEST(wave52, w52_init1, "_ZN5CGame5Init1EPKc") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_init1)) return;
    auto run = [&](int side) {
        out("ret=" + num(f.init1[side]("DATA\\GTA.DAT") ? 1 : 0));
        out(stateLine(side));
    };
    script(c, {"CMaths_InitMathsTables()", "CPools_Initialise()",
               "CTxdStore_AddTxdSlot(generic,txd,0)->7", "CTxdStore_Create(7)",
               "CTxdStore_AddRef(7)",
               "CTxdStore_AddTxdSlot(particle,txd,1)->8",
               "CTxdStore_LoadTxd(8,MODELS\\PARTICLE.TXD)",
               "CTxdStore_AddRef(8)", "CTxdStore_SetCurrentTxd(7,null)",
               "CPlantMgr_Initialise()->1",
               "CCustomRoadsignMgr_Initialise()->1", "CReferences_Init()",
               "CMessages_ClearAllMessagesDisplayedByGame(0)",
               "CWorld_Initialise()", "CAnimManager_Initialise()",
               "InitModelIndices()", "CPathFind_Init(PATHS)",
               "CPathFind_AllocatePathFindInfoMem(PATHS)",
               "CTaskSimpleFight_LoadMeleeData()", "CCheat_ResetCheats()",
               "Fx_c_Init(FX)", "ret=1", "gameTxdSlot=7"},
           {}, "w52 init1 sukses", [&](int side) {
               g_pre.plant.set({1});
               g_pre.roadsign.set({1});
               g_pre.addTxd.set({7, 8});
               run(side);
           });
    script(c, {"CPlantMgr_Initialise()->0", "ret=0", "gameTxdSlot=7"},
           {"CCustomRoadsignMgr_Initialise", "Fx_c_Init"},
           "w52 init1 plant gagal", [&](int side) {
               g_pre.plant.set({0});
               g_pre.addTxd.set({7, 8});
               run(side);
           });
    script(c, {"CCustomRoadsignMgr_Initialise()->0", "ret=0"},
           {"CReferences_Init", "Fx_c_Init"}, "w52 init1 roadsign gagal",
           [&](int side) {
               g_pre.plant.set({1});
               g_pre.roadsign.set({0});
               g_pre.addTxd.set({7, 8});
               run(side);
           });
}

DT_TEST(wave52, w52_init2, "_ZN5CGame5Init2EPKc") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_init2)) return;
    auto run = [&](int side) {
        out("ret=" + num(f.init2[side]("IGNORED.DAT") ? 1 : 0));
        out(stateLine(side));
    };
    script(c, {"LoadingScreen(Loading the Game,Add Particles,null)",
               "CPathFind_PreparePathData(PATHS)",
               "CPlayerInfo_Clear(PLAYER0)", "CPlayerInfo_Clear(PLAYER1)",
               "CPlayerInfo_LoadPlayerSkin(PLAYER0)", "TestModelIndices()",
               "CCustomCarPlateMgr_Initialise()->1",
               "CStreaming_LoadInitialVehicles()",
               "CStreaming_LoadAllRequestedModels(0)",
               "CAnimManager_LoadAnimFiles()", "CPed_Initialise()",
               "CRenderer_Init()", "CRadar_Initialise()",
               "LoadingScreen(null,null,null)", "CWeapon_InitialiseWeapons()",
               "CPopulation_Initialise()", "CCoronas_Init()", "CShadows_Init()",
               "CTheScripts_Init()", "CClock_Initialise(1000)",
               "CShopping_Init()", "ret=1", "playerInFocus=0",
               "bCredits=0"},
           {}, "w52 init2 sukses", [&](int side) {
               g_pre.carPlate.set({1});
               run(side);
           });
    script(c, {"CCustomCarPlateMgr_Initialise()->0", "ret=0"},
           {"CStreaming_LoadInitialVehicles", "CShopping_Init"},
           "w52 init2 carplate gagal", [&](int side) {
               g_pre.carPlate.set({0});
               run(side);
           });
}

DT_TEST(wave52, w52_init3, "_ZN5CGame5Init3EPKc") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_init3)) return;
    script(c, {"LoadingScreen(Loading the Game,Load scene,null)",
               "CPad_GetPad(0)->PAD0", "CPad_Clear(PAD0,1,1)",
               "CPad_GetPad(1)->PAD1", "CPad_Clear(PAD1,1,1)",
               "LoadingScreen(Loading the Game,Procedural Interiors,null)",
               "InteriorManager_c_Init(INTERIORMAN)",
               "ProcObjectMan_c_Init(PROCOBJMAN)",
               "WaterCreatureManager_c_Init(WATERMAN)",
               "CRealTimeShadowManager_Init(SHADOWMAN)", "ret=1"},
           {}, "w52 init3", [&](int side) {
               out("ret=" + num(f.init3[side]("IGNORED.DAT") ? 1 : 0));
           });
}

DT_TEST(wave52, w52_coords, "_Z20ReadPlayerCoordsFilev") {
    using namespace wave52;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_coords)) return;
    auto run = [&](int side) {
        f.coords[side]();
        out(stateLine(side));
    };
    script(c, {"CFileMgr_OpenFile(playercoords.txt,r)->0"},
           {"CFileLoader_LoadLine", "CStreaming_LoadScene",
            "CFileMgr_CloseFile"},
           "w52 coords file hilang", [&](int side) {
               g_pre.openFile.set({0});
               run(side);
           });
    script(c, {"CFileLoader_LoadLine(4660)->1.5 -2.5 3.25",
               "CStreaming_LoadScene(", "CFileMgr_CloseFile(4660)"},
           {}, "w52 coords matrix pos", [&](int side) {
               g_pre.openFile.set({4660});
               std::strcpy(g_fix[side].lineBuf, "1.5 -2.5 3.25");
               wr<void*>(g_fix[side].players, 0, g_fix[side].ped);
               wr<void*>(g_fix[side].ped, 0x18, g_fix[side].pedMatrix);
               run(side);
           });
    script(c, {"CStreaming_LoadScene(", "CFileMgr_CloseFile(4660)"}, {},
           "w52 coords simple pos", [&](int side) {
               g_pre.openFile.set({4660});
               std::strcpy(g_fix[side].lineBuf, "4 5 6");
               wr<void*>(g_fix[side].players, 0, g_fix[side].ped);
               wr<void*>(g_fix[side].ped, 0x18, nullptr);
               run(side);
           });
    script(c, {"CFileMgr_CloseFile(4660)"}, {"CStreaming_LoadScene"},
           "w52 coords ped null", [&](int side) {
               g_pre.openFile.set({4660});
               std::strcpy(g_fix[side].lineBuf, "4 5 6");
               run(side);
           });
    script(c, {"CFileMgr_CloseFile(4660)"}, {"CStreaming_LoadScene"},
           "w52 coords sscanf gagal", [&](int side) {
               g_pre.openFile.set({4660});
               std::strcpy(g_fix[side].lineBuf, "bukan angka");
               wr<void*>(g_fix[side].players, 0, g_fix[side].ped);
               run(side);
           });
}
