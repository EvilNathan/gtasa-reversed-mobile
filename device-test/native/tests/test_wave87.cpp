// Differential A/B wave 87: upgrade parsial gelombang 57 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 11760 byte:
// RpGeometry2dEffectStreamRead,
// CAEPedAudioEntity::HandleFootstepEvent,
// CStoredCar::RestoreCar,
// CPed::MakeTyresMuddySectorList, CWeather::AddRain,
// CPools::ShutDown, SurfaceInfos_c::LoadSurfaceInfos,
// CBirds::Render).
// HEAD ad2449c (wave86), verified 12.636/18.265.
// Ukuran: 1328+1368+1416+1492+1512+1528+1548+1568 = 11760.
//
// Asal parsial: kandidat wave86 sesudah cluster 9616
// (RpGeometry2dEffectStreamRead 1328 dan
// CAEPedAudioEntity::HandleFootstepEvent 1368 dinilai
// jujur di sini; sisanya 1332-1364 keluarga hindari:
// CCarCtrl/CRenderer/CStreaming/CAEVehicleAudioEntity/
// CFileLoader/CIplStore/CAERadioTrackManager/png_image/
// CCam/CWeapon). Alasan parsialnya sama: stream plugin +
// txd/texture hidup (StreamRead), bank/sound manager +
// permukaan + ped pemain hidup (HandleFootstepEvent),
// streaming + spawn kendaraan hidup (RestoreCar), daftar
// kendaraan + col modelinfo + audio/pad hidup
// (MakeTyresMuddySectorList), cull/kamera/fx hidup
// (AddRain), 17 pool hidup yang dibebaskan (ShutDown),
// file surfinfo.dat hidup (LoadSurfaceInfos), dan buffer
// vertex/render-state hidup (Birds Render). Semua alasan
// itu gugur dengan perekam GOT pola wave37-86: sink wajib
// diganti perekam preset/queue/model lewat slot GOT di
// kedua DSO (kandidat nama mangled ledger + awalan "rev_"
// untuk sisi rev; ctor C1/C2 dan operator delete
// sized/unsized dicoba dua-duanya sebagai kandidat nama
// yang sama; semua slot yang ditemukan dipatch) dan
// global data dialihkan lewat slot GOT-nya ke storage
// fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Klaim tetap hanya simbol
// yang dipanggil literal pada cabang pembentuk badannya.
//
// Panggilan internal murni/tak-diklaim TIDAK dipatch:
// CWeather::AddSandStormParticles di seberang AddRain
// (badannya jalan, teramati lewat perekam rand/fx +
// MobileSettings fabrikasi; bila rev meng-inline-nya log
// tetap sama) dan CMatrix SetTranslate/operator*/dtor di
// seberang Birds Render (matriks lokal m_pRwMat null,
// teramati lewat vertex fabrikasi). Sebaliknya
// operator*(CMatrix,CVector) di seberang
// MakeTyresMuddySectorList DIPATCH sebagai model persis
// (t + basis*offset) agar posisi roda teramati, dan
// SurfaceInfos_c::GetSurfaceIdFromName diganti perekam
// queue (tabel nama 5032 byte di seberang sink tidak
// diklaim). Semantik perekam yang memutasi dinyatakan
// eksplisit: RwStreamReadInt32/Real/Read menyalin byte
// stream fabrikasi per queue dan RwStreamSkip
// memajukannya, CMemoryMgr::Malloc mengembalikan arena
// fabrikasi berurutan, RwTextureRead mengembalikan
// tekstur fabrikasi per urutan panggil, ctor kendaraan
// RestoreCar mengisi field kendaraan fabrikasi dari
// preset (m_pMat/info/flags/baseType/driver/doorlock/
// bomb/phys/upgrades/colours/nitro/radio) dan
// CVehicle::operator new mengembalikan buffer kendaraan
// fabrikasi, SetRemap menyalakan bit engine fabrikasi
// agar pembersihan sesudahnya teramati,
// CWorld::ProcessVerticalLine menulis ground-z preset,
// CSprite::CalcScreenCoors menulis screen + w/h preset,
// FxPrtMult_c ctor menulis 7 float argumennya, CRGBA
// ctor menulis 4 byte argumennya, CFileMgr::LoadLine
// mengembalikan baris fabrikasi per queue, perekam lain
// hanya mencatat/mengembalikan queue preset. Libc
// sscanf/strcmp/strcpy/strncpy/sin/cos/sqrt yang sama di
// kedua sisi jalan apa adanya; rand() DIGANTI perekam
// queue lewat slot GOT "rand" kedua DSO agar urutan/
// nilai acak persis sama. Statik tanpa GOT dibuktikan
// lewat urutan skrip per sisi: particleTxdSlot
// StreamRead (FindTxdSlot hadir skrip pertama, absen
// sesudahnya karena cache), pPrevRain + rainAlpha
// AddRain (timer/splash-mult antar skrip). Tidak ada
// stream/txd/bank/streaming/kendaraan/cull/fx/pool/file/
// render-state hidup: semua yang disentuh badan adalah
// log perekam + storage fabrikasi (geometri plugin slot
// +0x40, efek stride 0x40 pos +0x00/type +0x0C/attr
// +0x10; entity ped-audio 0x1A8 parent +0xA8/scratch
// +0x10, parent flag +0x585/surface +0xEA/mat +0x18;
// stored-car 0x40, kendaraan mat +0x18/info +0x5A/phys
// +0x64/flags +0x568/colours +0x574/upgrades +0x57A/
// driver +0x5A0/nitro +0x5EE/bomb +0x61A/doorlock
// +0x684/baseType +0x734/radio +0x246, streaming-info
// stride 0x14 status +0x10, modelinfo vehicleType
// +0x6C; ped/vehicle pos +0x08/mat +0x18/scan +0x48/
// speed +0x68/mass +0xB0/turnMass +0xB4/model +0x32/
// type +0x734, col minY +0x04/maxX +0x0C/maxY +0x10,
// bloody car +0xA3C/susp +0x9F0 stride 4, bike +0x93C/
// +0x900 stride 8; kamera pos +0x08/heading +0x154/
// splash-dir +0x980, g_fx sistem +0x38/+0x60; pool
// storage +0x00/flags +0x08/size +0x10/owns +0x18;
// surface-info stride 0x0C di this+0x90; burung stride
// 0x44 seperti wave85/86, vertex stride 0x24 pos
// +0x00/colour +0x18/u +0x1C/v +0x20). Perilaku di
// seberang sink (stream/txd/bank/spawn/col/cull/fx/pool/
// file/render sungguhan) bukan badan fungsi-fungsi ini
// dan tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak lulus
// diam-diam. Cabang yang sengaja tidak dibandingkan:
// entryexit payload 0x28 extraFlags (byte stack tak
// terinisialisasi, dimask di dump), token surfinfo
// >= 32 char (sscanf tanpa width), MakeTyres kendaraan
// tanpa matriks (deref tak tercek), RestoreCar
// ModelIndex di luar fabrikasi, AddRain count besar
// (loop partikel dibatasi skrip), Birds FlapTime 0.
//
// Ditolak: seluruh daftar hindari wave39-86 tetap
// (CCheat, NVEvent, RwIm2D/CFont sebagai klaim, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL sebagai
// klaim, NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/CMirrors
// sebagai klaim, im3dpipe, callback traversal Clump/
// Ped/Models, CustomBuilding, RwRenderState sebagai
// klaim, OpenGLLights, CShadowCamera/RealTimeShadow/
// specialfx sebagai klaim, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects/WaterLevel sebagai klaim,
// Grass, CarPlate, CFileLoader sebagai klaim,
// CAEAudioHardware sebagai klaim, p2core, ProcObjects,
// MP3Bank, AEStream sebagai klaim, ColStore/IplStore,
// Shopping, D0 deleting-dtor, CRope/CRopes, CCollision,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo, Fire/
// Projectile/Coronas sebagai klaim/InteriorOffice,
// Events/Main/Entity/Renderer/World sebagai klaim,
// HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, gate/skeleton kecil yang sudah
// ditolak wave61-86 di header file-file itu). Pembanding
// termurah dinilai ulang dari ledger sesudah wave86:
// cluster ini 8/11760 adalah 8 simbol jujur terkecil
// berikutnya; yang setara/lebih kecil di antara
// anggotanya ditolak satu-satu: ES2Shader/CGlass 1304,
// LoadTask MP3Bank/CEventHandler 1308, CCam/Roadsign
// 1312, CCarCtrl/CRenderer/CStreaming 1332,
// CCarCtrl/CAEVehicleAudioEntity 1336, CIplStore/
// CFileLoader 1344, CAERadioTrackManager 1352,
// png_image 1356, CCam/CFileLoader 1360, CWeapon 1364,
// EAXVerbProcess OpenAL 1372, CEventHandler 1376,
// CObjectData::Initialise Init_overlay 1388,
// TextureDatabase/CWeapon 1392, CPhysical/
// CAutomobile::FireTruckControl 1396, CCarCtrl 1404,
// CTaskSimpleFight::LoadMeleeData Init_overlay 1408,
// CAEPedSpeech/CCam 1412, _rwOpenGLNativeTextureReadD3D9/
// build_tree/CPhysical/CMirrors 1436, CStreaming 1448,
// ProcSurfaceInfo_c ProcObjects 1452, basprigl 1460,
// NVEventAppMain 1472, CCam 1480,
// _rwOpenGLRasterSetImage 1496, CEntity 1504,
// CEventHandler/CVehicleModelInfo 1508,
// CVehicleModelInfo::LoadVehicleColours 1512,
// check_header zlib/CFallingGlassPane CGlass 1520,
// CPhysical 1524, png_image_read_background/
// CCustomCarEnvMapPipeline callback 1536, CCarCtrl
// 1536, CWaterLevel 1552, CShadows 1560. Berikutnya
// sesudah cluster ini untuk dinilai kejujurannya:
// CCarCtrl 1572, CAERadioTrackManager 1572, deflate_slow
// 1576, RtBMPImageRead 1584, CPopCycle::Initialise
// Init_overlay 1592, CCarCtrl 1596,
// CPathFind::DoPathSearch 1600, emu_FlushAltRenderTarget/
// CShadows 1612, CAERadioTrackManager 1616,
// CAEPedAudioEntity::HandlePedHit 1640, RtTileRender
// 1644, basprigl 1652, Interior_c/CBrightLights 1660.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.554 baris / 1.530 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.546 baris / 1.522 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w87_stream_read  RpGeometry2dEffectStreamRead
//                    0x6C0E18
//   w87_footstep     CAEPedAudioEntity::HandleFootstepEvent
//                    0x4736DC
//   w87_restore_car  CStoredCar::RestoreCar 0x3D9B60
//   w87_tyres        CPed::MakeTyresMuddySectorList
//                    0x67E8F4
//   w87_add_rain     CWeather::AddRain 0x6F1D1C
//   w87_pools_down   CPools::ShutDown 0x4F1D44
//   w87_surf_load    SurfaceInfos_c::LoadSurfaceInfos
//                    0x4FFF7C
//   w87_birds_render CBirds::Render 0x6C1D6C
//
// Cakupan cabang:
// - StreamRead: num 0 + cache txd slot, light baru +
//   particle + trigger + tipe asing tanpa payload +
//   coverpoint, light lama + roadsign + entryexit +
//   escalator + pedqueue, size mismatch skip + drop.
// - Footstep: flag diam, non-player bank ada/tidak,
//   player water ada/tidak+concrete, concrete, grass,
//   sand hilang+cancel+concrete, metal, permukaan lain.
// - RestoreCar: status belum load, upgrade belum load,
//   automobile bits penuh + bomb, bike, heli, train
//   default automobile, monster/quad/plane/boat/bmx/
//   trailer.
// - Tyres: list kosong, scan/far/slow skip, car wheel
//   hit + blood + force + shake, bike mass-gate, blood
//   off force tetap, tipe lain diam.
// - AddRain: cam/player/tinggi/roof gate, kering,
//   hujan penuh + splash, sesudah hujan timer turun,
//   sandstorm angin, vertical-line gagal sebagian.
// - ShutDown: semua null, campuran size/owns/null
//   array, 17 pool penuh.
// - SurfLoad: file kosong, komentar + baris penuh,
//   token asing tak menyentuh field, overwrite id sama.
// - BirdsRender: num 0, tak aktif, activity/calc gate,
//   satu burung dekat, dua burung fade + akumulasi.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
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

namespace wave87 {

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
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.5f", (double)v);
    return buf;
}
struct Vec3 {
    float x, y, z;
};
std::string vnum(const float* v) {
    return "(" + fnum(v[0]) + "," + fnum(v[1]) + "," +
           fnum(v[2]) + ")";
}
std::string vnum3(Vec3 v) {
    float a[3] = {v.x, v.y, v.z};
    return vnum(a);
}

struct Fixture {
    // StreamRead.
    alignas(16) unsigned char geometry[0x100];
    alignas(16) unsigned char streamObj[0x40];
    alignas(16) unsigned char mallocArena[0x4000];
    alignas(16) unsigned char texA[0x40];
    alignas(16) unsigned char texB[0x40];
    int32_t pluginOffset;
    // Footstep.
    alignas(16) unsigned char entity[0x1A8];
    alignas(16) unsigned char parentPed[0x900];
    alignas(16) unsigned char playerPed[0x900];
    alignas(16) unsigned char pedMat[0x40];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char surfInfosObj[0x40];
    int8_t volumes[256];
    int8_t* volumesPtr;
    // RestoreCar / Tyres shared vehicle + model tables.
    alignas(16) unsigned char stored[0x40];
    alignas(16) unsigned char vehicle[0xC68];
    alignas(16) unsigned char bikeVeh[0xC68];
    alignas(16) unsigned char otherVeh[0xC68];
    alignas(16) unsigned char vehMat[0x40];
    alignas(16) unsigned char bikeMat[0x40];
    alignas(16) unsigned char modelInfo[0x100];
    alignas(16) unsigned char colModel[0x40];
    void* modelPtrs[512];
    alignas(16) unsigned char infoForModel[512 * 0x14];
    int8_t comps[2];
    // Tyres.
    alignas(16) unsigned char ped[0x900];
    alignas(16) unsigned char nodes[8 * 0x10];
    alignas(16) unsigned char pad[0x40];
    uint16_t scanCode;
    // AddRain / BirdsRender shared camera.
    alignas(16) unsigned char camera[0xA00];
    alignas(16) unsigned char fxStorage[0x80];
    alignas(16) unsigned char fxSysA[0x40];
    alignas(16) unsigned char fxSysB[0x40];
    alignas(16) unsigned char mobileSettings[0x20];
    float rain;
    float wind;
    float windDir[3];
    float underWater;
    int32_t currArea;
    int32_t streamTimer;
    uint32_t timerMs;
    // ShutDown.
    void* poolPtrs[17];
    alignas(16) unsigned char pools[17 * 0x20];
    alignas(16) unsigned char storageA[0x40];
    alignas(16) unsigned char storageB[0x40];
    alignas(16) unsigned char flagsA[0x40];
    alignas(16) unsigned char flagsB[0x40];
    // SurfLoad.
    alignas(16) unsigned char surfThis[0x90 + 209 * 0x0C];
    // BirdsRender.
    alignas(16) unsigned char birds[6 * 0x44];
    int32_t numBirds;
    int32_t tempIndices;
    int32_t tempVertices;
    uint16_t indexList[512];
    alignas(16) unsigned char vertexBuffer[128 * 0x24];
    void* cloudTexPtrs[2];
    alignas(16) unsigned char cloudTex[0x40];
    alignas(16) unsigned char raster[0x40];
    alignas(16) unsigned char other[0x80];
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
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.streamObj, sizeof F.streamObj, "STREAM"},
        {F.mallocArena, sizeof F.mallocArena, "MALLOC"},
        {F.texA, sizeof F.texA, "TEXA"},
        {F.texB, sizeof F.texB, "TEXB"},
        {F.entity, sizeof F.entity, "ENTITY"},
        {F.parentPed, sizeof F.parentPed, "PARENTPED"},
        {F.playerPed, sizeof F.playerPed, "PLAYERPED"},
        {F.pedMat, sizeof F.pedMat, "PEDMAT"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.surfInfosObj, sizeof F.surfInfosObj, "SURFINFOS"},
        {reinterpret_cast<const unsigned char*>(F.volumes),
         sizeof F.volumes, "VOLUMES"},
        {F.stored, sizeof F.stored, "STORED"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.bikeVeh, sizeof F.bikeVeh, "BIKEVEH"},
        {F.otherVeh, sizeof F.otherVeh, "OTHERVEH"},
        {F.vehMat, sizeof F.vehMat, "VEHMAT"},
        {F.bikeMat, sizeof F.bikeMat, "BIKEMAT"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.colModel, sizeof F.colModel, "COL"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.infoForModel, sizeof F.infoForModel, "INFOFORMODEL"},
        {F.ped, sizeof F.ped, "PED"},
        {F.nodes, sizeof F.nodes, "NODES"},
        {F.pad, sizeof F.pad, "PAD"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.fxStorage, sizeof F.fxStorage, "FX"},
        {F.fxSysA, sizeof F.fxSysA, "FXSYSA"},
        {F.fxSysB, sizeof F.fxSysB, "FXSYSB"},
        {F.mobileSettings, sizeof F.mobileSettings, "MOBILE"},
        {reinterpret_cast<const unsigned char*>(F.poolPtrs),
         sizeof F.poolPtrs, "POOLPTRS"},
        {F.pools, sizeof F.pools, "POOLS"},
        {F.storageA, sizeof F.storageA, "STORAGEA"},
        {F.storageB, sizeof F.storageB, "STORAGEB"},
        {F.flagsA, sizeof F.flagsA, "FLAGSA"},
        {F.flagsB, sizeof F.flagsB, "FLAGSB"},
        {F.surfThis, sizeof F.surfThis, "SURFTHIS"},
        {F.birds, sizeof F.birds, "BIRDS"},
        {reinterpret_cast<const unsigned char*>(F.indexList),
         sizeof F.indexList, "INDEXLIST"},
        {F.vertexBuffer, sizeof F.vertexBuffer, "VERTICES"},
        {F.cloudTex, sizeof F.cloudTex, "CLOUDTEX"},
        {F.raster, sizeof F.raster, "RASTER"},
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
std::string tagStack(const void* p) {
    std::string t = tagPtr(p);
    return t == "BADPTR" ? "STACK" : t;
}
std::string tagSmall(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x10000) return "imm" + unum(v);
    return tagPtr(p);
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
    Queue randQ;
    Queue randomRangeQ;
    Queue bankQ;
    Queue findPedQ;
    Queue findVehQ;
    Queue surfQ;
    Queue arePlayingQ;
    Queue upgradeLoadedQ;
    Queue bloodQ;
    Queue camNoRainQ;
    Queue playerNoRainQ;
    Queue lookingQ;
    Queue carRoofQ;
    Queue vertLineQ;
    Queue calcScreenQ;
    Queue lineQ;
    Queue surfaceIdQ;
    // Stream fabrikasi.
    std::vector<unsigned char> streamBytes;
    size_t streamPos = 0;
    size_t mallocOff = 0;
    int texCalls = 0;
    // RestoreCar ctor preset.
    int32_t vehBaseType = 0;
    uint8_t vehInfo = 0x2A;
    uint64_t vehFlags = 0;
    uint32_t vehHFlags = 0;
    // AddRain / BirdsRender preset.
    float groundZ = 3.5f;
    Vec3 screenPreset{100.0f, 50.0f, 2.0f};
    // SurfLoad baris fabrikasi.
    std::vector<std::string> lines;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}
std::string cstr(const char* s) {
    return s ? std::string("\"") + s + "\"" : "null";
}

// ---------------------------------------------------------- perekam
// StreamRead.
int32_t rec_FindTxdSlot(const char* name) {
    out("CTxdStore::FindTxdSlot(" + cstr(name) + ")->7");
    return 7;
}
void streamCopy(void* dst, size_t n, std::string& mark) {
    if (g_pre.streamPos + n > g_pre.streamBytes.size()) {
        mark = ":EMPTY";
        std::memset(dst, 0xEE, n);
        g_pre.streamPos = g_pre.streamBytes.size();
        return;
    }
    std::memcpy(dst, g_pre.streamBytes.data() + g_pre.streamPos, n);
    g_pre.streamPos += n;
}
void* rec_StreamReadInt32(void* stream, int32_t* dst, uint32_t n) {
    std::string mark;
    streamCopy(dst, 4, mark);
    out("RwStreamReadInt32(" + tagPtr(stream) + "," + tagStack(dst) +
        "," + unum(n) + ")->" + num(*dst) + mark);
    return stream;
}
void* rec_StreamReadReal(void* stream, float* dst, uint32_t n) {
    std::string mark;
    streamCopy(dst, 12, mark);
    out("RwStreamReadReal(" + tagPtr(stream) + "," + tagStack(dst) +
        "," + unum(n) + ")->" + vnum(dst) + mark);
    return stream;
}
uint32_t rec_StreamRead(void* stream, void* dst, uint32_t n) {
    std::string mark;
    streamCopy(dst, n, mark);
    out("RwStreamRead(" + tagPtr(stream) + "," + tagStack(dst) +
        "," + unum(n) + ")->" + unum(n) + mark);
    return n;
}
void* rec_StreamSkip(void* stream, uint32_t n) {
    std::string mark;
    if (g_pre.streamPos + n > g_pre.streamBytes.size()) {
        mark = ":EMPTY";
        g_pre.streamPos = g_pre.streamBytes.size();
    } else {
        g_pre.streamPos += n;
    }
    out("RwStreamSkip(" + tagPtr(stream) + "," + unum(n) + ")" +
        mark);
    return stream;
}
void* rec_Malloc(size_t n) {
    Fixture& F = g_fix[g_side];
    void* ret = F.mallocArena + g_pre.mallocOff;
    g_pre.mallocOff += (n + 15) & ~size_t(15);
    out("CMemoryMgr::Malloc(" + unum(n) + ")->" + tagPtr(ret));
    return ret;
}
void rec_PushTxd() { out("CTxdStore::PushCurrentTxd()"); }
void rec_SetTxd(int32_t slot, const char* name) {
    out("CTxdStore::SetCurrentTxd(" + num(slot) + "," + cstr(name) +
        ")");
}
void rec_PopTxd() { out("CTxdStore::PopCurrentTxd()"); }
void* rec_TextureRead(const char* name, const char* mask) {
    Fixture& F = g_fix[g_side];
    void* ret = (g_pre.texCalls++ & 1) ? (void*)F.texB
                                       : (void*)F.texA;
    out("RwTextureRead(" + cstr(name) + "," + cstr(mask) + ")->" +
        tagPtr(ret));
    return ret;
}
// Footstep / bersama.
int32_t rec_RandomRange(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = qnext(g_pre.randomRangeQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) + "," +
        num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankQ, 0, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) + "," +
        unum(bank) + "," + num(slot) + ")");
}
void* rec_FindPlayerPed(int32_t player) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.findPedQ, 0, mark);
    void* ret = v == 1 ? (void*)F.playerPed
                : v == 2 ? (void*)F.parentPed
                : v == 3 ? (void*)F.other : nullptr;
    out("FindPlayerPed(" + num(player) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
uint8_t surfCommon(const char* name, void* self, uint32_t surface) {
    std::string mark;
    long long v = qnext(g_pre.surfQ, 0, mark);
    out(std::string("SurfaceInfos_c::") + name + "(" +
        tagPtr(self) + "," + unum(surface) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_SurfWater(void* s, uint32_t v) {
    return surfCommon("IsAudioWater", s, v);
}
uint8_t rec_SurfConcrete(void* s, uint32_t v) {
    return surfCommon("IsAudioConcrete", s, v);
}
uint8_t rec_SurfGrass(void* s, uint32_t v) {
    return surfCommon("IsAudioGrass", s, v);
}
uint8_t rec_SurfLongGrass(void* s, uint32_t v) {
    return surfCommon("IsAudioLongGrass", s, v);
}
uint8_t rec_SurfSand(void* s, uint32_t v) {
    return surfCommon("IsAudioSand", s, v);
}
uint8_t rec_SurfGravel(void* s, uint32_t v) {
    return surfCommon("IsAudioGravel", s, v);
}
uint8_t rec_SurfWood(void* s, uint32_t v) {
    return surfCommon("IsAudioWood", s, v);
}
uint8_t rec_SurfTile(void* s, uint32_t v) {
    return surfCommon("IsAudioTile", s, v);
}
uint8_t rec_SurfMetal(void* s, uint32_t v) {
    return surfCommon("IsAudioMetal", s, v);
}
void rec_SoundInitialise(void* self, int16_t slot, int16_t sound,
                         void* entity, Vec3 pos, float volume,
                         float a, float frequency, float b,
                         uint8_t c, uint16_t env, float var,
                         int16_t play) {
    out("CAESound::Initialise(" + tagPtr(self) + "," + num(slot) +
        "," + num(sound) + "," + tagPtr(entity) + "," + vnum3(pos) +
        "," + fnum(volume) + "," + fnum(a) + "," + fnum(frequency) +
        "," + fnum(b) + "," + unum(c) + "," + unum(env) + "," +
        fnum(var) + "," + num(play) + ")");
}
void rec_RegisterPhysical(void* self, void* entity) {
    out("CAESound::RegisterWithPhysicalEntity(" + tagPtr(self) +
        "," + tagPtr(entity) + ")");
}
void* rec_RequestNewSound(void* self, void* sound) {
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) + "," +
        tagPtr(sound) + ")");
    return sound;
}
int16_t rec_ArePlaying(void* self, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.arePlayingQ, 0, mark);
    out("CAESoundManager::AreSoundsPlayingInBankSlot(" +
        tagPtr(self) + "," + num(slot) + ")->" + num(v) + mark);
    return (int16_t)v;
}
void rec_CancelSlot(void* self, int16_t slot, uint8_t a) {
    out("CAESoundManager::CancelSoundsInBankSlot(" + tagPtr(self) +
        "," + num(slot) + "," + unum(a) + ")");
}
// RestoreCar.
void rec_RequestModel(int32_t model, int32_t flags) {
    out("CStreaming::RequestModel(" + num(model) + "," + num(flags) +
        ")");
}
void rec_RequestUpgrade(int32_t model, int32_t flags) {
    out("CStreaming::RequestVehicleUpgrade(" + num(model) + "," +
        num(flags) + ")");
}
uint8_t rec_UpgradeLoaded(int32_t model) {
    std::string mark;
    long long v = qnext(g_pre.upgradeLoadedQ, 1, mark);
    out("CStreaming::HasVehicleUpgradeLoaded(" + num(model) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
void* rec_VehicleNew(size_t n) {
    Fixture& F = g_fix[g_side];
    out("CVehicle::operator new(" + unum(n) + ")->VEHICLE");
    return F.vehicle;
}
void seedCtorVehicle(void* veh) {
    Fixture& F = g_fix[g_side];
    std::memset(veh, 0xA5, 0xC68);
    wr<void*>(veh, 0x18, F.vehMat);
    wr<uint8_t>(veh, 0x5A, g_pre.vehInfo);
    wr<uint32_t>(veh, 0x64, 0xFFFFFFFFu);
    wr<void*>(veh, 0x5A0, F.other); // pDriver
    wr<uint8_t>(veh, 0x246, 0xEE);
    wr<uint64_t>(veh, 0x568, g_pre.vehFlags);
    wr<uint32_t>(veh, 0x4B8, g_pre.vehHFlags);
    for (int i = 0; i < 15; ++i)
        wr<int16_t>(veh, 0x57A + i * 2, -7);
    wr<int8_t>(veh, 0x5EE, 9);
    wr<uint8_t>(veh, 0x61A, 0xF8);
    wr<int32_t>(veh, 0x684, 7);
    wr<int32_t>(veh, 0x734, g_pre.vehBaseType);
    wr<uint8_t>(veh, 0x800, 0xE0);
}
void ctorCommon(const char* name, void* veh, int32_t model,
                uint8_t createdBy) {
    seedCtorVehicle(veh);
    out(std::string(name) + "(" + tagPtr(veh) + "," + num(model) +
        "," + unum(createdBy) + ")");
}
void rec_CtorMonster(void* v, int32_t m, uint8_t b) {
    ctorCommon("CMonsterTruck::CMonsterTruck", v, m, b);
}
void rec_CtorQuad(void* v, int32_t m, uint8_t b) {
    ctorCommon("CQuadBike::CQuadBike", v, m, b);
}
void rec_CtorHeli(void* v, int32_t m, uint8_t b) {
    ctorCommon("CHeli::CHeli", v, m, b);
}
void rec_CtorPlane(void* v, int32_t m, uint8_t b) {
    ctorCommon("CPlane::CPlane", v, m, b);
}
void rec_CtorBoat(void* v, int32_t m, uint8_t b) {
    ctorCommon("CBoat::CBoat", v, m, b);
}
void rec_CtorBike(void* v, int32_t m, uint8_t b) {
    ctorCommon("CBike::CBike", v, m, b);
}
void rec_CtorBmx(void* v, int32_t m, uint8_t b) {
    ctorCommon("CBmx::CBmx", v, m, b);
}
void rec_CtorTrailer(void* v, int32_t m, uint8_t b) {
    ctorCommon("CTrailer::CTrailer", v, m, b);
}
void rec_CtorAutomobile(void* v, int32_t m, uint8_t b, uint8_t s) {
    seedCtorVehicle(v);
    out("CAutomobile::CAutomobile(" + tagPtr(v) + "," + num(m) +
        "," + unum(b) + "," + unum(s) + ")");
}
void rec_SetupUpgrades(void* self) {
    out("CVehicle::SetupUpgradesAfterLoad(" + tagPtr(self) + ")");
}
void rec_SetRemap(void* self, int32_t paint) {
    // Nyalakan bit engine fabrikasi: badan harus
    // membersihkannya sesudah SetRemap.
    uint64_t flags = rd<uint64_t>(self, 0x568);
    wr<uint64_t>(self, 0x568, flags | 0x10ull);
    out("CVehicle::SetRemap(" + tagPtr(self) + "," + num(paint) +
        ")");
}
// Tyres.
Vec3 rec_MatrixTimesVector(const unsigned char* mat, const Vec3* v) {
    auto f = [&](size_t off) { return rd<float>(mat, off); };
    Vec3 r{f(0x30) + f(0x00) * v->x + f(0x10) * v->y +
               f(0x20) * v->z,
           f(0x34) + f(0x04) * v->x + f(0x14) * v->y +
               f(0x24) * v->z,
           f(0x38) + f(0x08) * v->x + f(0x18) * v->y +
               f(0x28) * v->z};
    out("operator*(CMatrix,CVector)(" + tagPtr(mat) + "," +
        vnum3(*v) + ")->" + vnum3(r));
    return r;
}
uint8_t rec_Blood() {
    std::string mark;
    long long v = qnext(g_pre.bloodQ, 1, mark);
    out("CLocalisation::Blood()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_VehicleAudio(void* self, int32_t event, float volume) {
    out("CAEVehicleAudioEntity::AddAudioEvent(" + tagPtr(self) +
        "," + num(event) + "," + fnum(volume) + ")");
}
void rec_ApplyMoveForce(void* self, Vec3 force) {
    out("CPhysical::ApplyMoveForce(" + tagPtr(self) + "," +
        vnum3(force) + ")");
}
void rec_ApplyTurnForce(void* self, Vec3 force, Vec3 point) {
    out("CPhysical::ApplyTurnForce(" + tagPtr(self) + "," +
        vnum3(force) + "," + vnum3(point) + ")");
}
void* rec_FindPlayerVehicle(int32_t player, uint8_t flag) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.findVehQ, 0, mark);
    void* ret = v == 1 ? (void*)F.vehicle
                : v == 2 ? (void*)F.bikeVeh
                : v == 3 ? (void*)F.other : nullptr;
    out("FindPlayerVehicle(" + num(player) + "," + unum(flag) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_GetPad(int32_t idx) {
    Fixture& F = g_fix[g_side];
    out("CPad::GetPad(" + num(idx) + ")->PAD");
    return F.pad;
}
void rec_StartShake(void* self, int16_t a, uint8_t b, uint32_t c) {
    out("CPad::StartShake(" + tagPtr(self) + "," + num(a) + "," +
        unum(b) + "," + unum(c) + ")");
}

// AddRain.
uint8_t rec_CamNoRain() {
    std::string mark;
    long long v = qnext(g_pre.camNoRainQ, 0, mark);
    out("CCullZones::CamNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_PlayerNoRain() {
    std::string mark;
    long long v = qnext(g_pre.playerNoRainQ, 0, mark);
    out("CCullZones::PlayerNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_LookingFirst(void* self) {
    std::string mark;
    long long v = qnext(g_pre.lookingQ, 0, mark);
    out("CCamera::GetLookingLRBFirstPerson(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_CarHasRoof(void* self) {
    std::string mark;
    long long v = qnext(g_pre.carRoofQ, 0, mark);
    out("CVehicle::CarHasRoof(" + tagPtr(self) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
void rec_RgbaCtor(void* self, uint8_t r, uint8_t g, uint8_t b,
                  uint8_t a) {
    unsigned char* p = static_cast<unsigned char*>(self);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
    out("CRGBA::CRGBA(" + tagStack(self) + "," + unum(r) + "," +
        unum(g) + "," + unum(b) + "," + unum(a) + ")");
}
void rec_FxPrtMultCtor(void* self, float a, float b, float c,
                       float d, float e, float f, float g) {
    out("FxPrtMult_c::FxPrtMult_c(" + tagStack(self) + "," +
        fnum(a) + "," + fnum(b) + "," + fnum(c) + "," +
        fnum(d) + "," + fnum(e) + "," + fnum(f) + "," +
        fnum(g) + ")");
    float vals[7] = {a, b, c, d, e, f, g};
    std::memcpy(self, vals, sizeof vals);
}
void rec_FxAddParticle(void* system, const Vec3* pos,
                       const Vec3* vel, float rate, void* mult,
                       float a, float b, float c, uint8_t d) {
    const float* m = reinterpret_cast<const float*>(mult);
    out("FxSystem_c::AddParticle(" + tagPtr(system) + "," +
        vnum3(*pos) + "," + vnum3(*vel) +
        ",rate=" + fnum(rate) + ",mult=(" + fnum(m[0]) + "," +
        fnum(m[1]) + "," + fnum(m[2]) + "," + fnum(m[3]) +
        "," + fnum(m[4]) + "," + fnum(m[5]) + "," + fnum(m[6]) +
        ")," + fnum(a) + "," + fnum(b) + "," + fnum(c) + "," +
        unum(d) + ")");
}
int32_t rec_Rand() {
    std::string mark;
    long long v = qnext(g_pre.randQ, 0, mark);
    out("rand()->" + num(v) + mark);
    return (int32_t)v;
}
uint8_t rec_VertLine(const Vec3* start, float dist, void* col,
                     void** entity, uint8_t a, uint8_t b,
                     uint8_t c, uint8_t d, uint8_t e, uint8_t f,
                     void* poly) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.vertLineQ, 0, mark);
    wr<float>(col, 0x08, g_pre.groundZ);
    *entity = F.other;
    out("CWorld::ProcessVerticalLine(" + vnum3(*start) + "," +
        fnum(dist) + "," + tagStack(col) + "," +
        unum(a) + "," + unum(b) + "," + unum(c) + "," + unum(d) +
        "," + unum(e) + "," + unum(f) + "," + tagPtr(poly) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
// ShutDown.
void rec_OperatorDelete(void* p) {
    out("operator delete(" + tagPtr(p) + ")");
}
void rec_OperatorDeleteArray(void* p) {
    out("operator delete[](" + tagPtr(p) + ")");
}
// SurfLoad.
uint64_t rec_OpenFile(const char* name, const char* mode) {
    out("CFileMgr::OpenFile(" + cstr(name) + "," + cstr(mode) +
        ")->4660");
    return 4660;
}
char* rec_LoadLine(uint64_t file) {
    static char bufs[8][512];
    static int bufIdx = 0;
    std::string mark;
    long long v = qnext(g_pre.lineQ, -1, mark);
    char* ret = nullptr;
    if (v >= 0 && v < (long long)g_pre.lines.size()) {
        char* buf = bufs[bufIdx++ & 7];
        std::snprintf(buf, sizeof bufs[0], "%s",
                      g_pre.lines[(size_t)v].c_str());
        ret = buf;
    }
    out("CFileLoader::LoadLine(" + unum(file) + ")->" +
        (ret ? cstr(ret) : std::string("null")) + mark);
    return ret;
}
void rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")");
}
uint32_t rec_SurfaceId(void* self, char* name) {
    std::string mark;
    long long v = qnext(g_pre.surfaceIdQ, 0, mark);
    out("SurfaceInfos_c::GetSurfaceIdFromName(" + tagPtr(self) +
        "," + cstr(name) + ")->" + num(v) + mark);
    return (uint32_t)v;
}
// BirdsRender.
uint8_t rec_CalcScreen(const Vec3* pos, Vec3* screen, float* w,
                       float* h, uint8_t checkFar,
                       uint8_t checkNear) {
    std::string mark;
    long long v = qnext(g_pre.calcScreenQ, 0, mark);
    *screen = g_pre.screenPreset;
    *w = 320.0f;
    *h = 240.0f;
    out("CSprite::CalcScreenCoors(" + vnum3(*pos) + "," +
        unum(checkFar) + "," + unum(checkNear) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
void rec_RenderState(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," + tagSmall(value) +
        ")");
}
void rec_RenderOut() {
    out("CBrightLights::RenderOutGeometryBuffer()");
}

// ------------------------------------------------------------- seed
void seedMat(unsigned char* mat, Vec3 trans) {
    std::memset(mat, 0, 0x40);
    wr<float>(mat, 0x00, 1.0f);
    wr<float>(mat, 0x14, 1.0f);
    wr<float>(mat, 0x28, 1.0f);
    wr<float>(mat, 0x30, trans.x);
    wr<float>(mat, 0x34, trans.y);
    wr<float>(mat, 0x38, trans.z);
}
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(F.geometry, 0xA5, sizeof F.geometry);
    std::memset(F.mallocArena, 0xA5, sizeof F.mallocArena);
    F.pluginOffset = 0x40;
    wr<void*>(F.geometry, 0x40, F.other);
    std::memset(F.entity, 0xA5, sizeof F.entity);
    std::memset(F.parentPed, 0, sizeof F.parentPed);
    std::memset(F.playerPed, 0, sizeof F.playerPed);
    seedMat(F.pedMat, {10.0f, 20.0f, 30.0f});
    wr<void*>(F.parentPed, 0x18, F.pedMat);
    wr<void*>(F.entity, 0xA8, F.parentPed);
    std::memset(F.volumes, 0, sizeof F.volumes);
    F.volumes[54] = -5;
    F.volumes[55] = -7;
    F.volumesPtr = F.volumes;
    std::memset(F.stored, 0, sizeof F.stored);
    std::memset(F.vehicle, 0xA5, sizeof F.vehicle);
    std::memset(F.bikeVeh, 0, sizeof F.bikeVeh);
    std::memset(F.otherVeh, 0, sizeof F.otherVeh);
    seedMat(F.vehMat, {0.0f, 0.0f, 0.0f});
    seedMat(F.bikeMat, {0.0f, 0.0f, 0.0f});
    std::memset(F.modelInfo, 0, sizeof F.modelInfo);
    std::memset(F.colModel, 0, sizeof F.colModel);
    wr<void*>(F.modelInfo, 0x30, F.colModel);
    for (int i = 0; i < 512; ++i) F.modelPtrs[i] = F.modelInfo;
    std::memset(F.infoForModel, 0, sizeof F.infoForModel);
    F.comps[0] = 9;
    F.comps[1] = 9;
    std::memset(F.ped, 0, sizeof F.ped);
    std::memset(F.nodes, 0, sizeof F.nodes);
    F.scanCode = 0x1234;
    std::memset(F.camera, 0, sizeof F.camera);
    wr<float>(F.camera, 0x08, 0.0f);
    wr<float>(F.camera, 0x0C, 0.0f);
    wr<float>(F.camera, 0x10, 10.0f);
    wr<float>(F.camera, 0x154, 0.5f);
    wr<float>(F.camera, 0x980, 0.1f);
    wr<float>(F.camera, 0x984, -0.2f);
    std::memset(F.fxStorage, 0, sizeof F.fxStorage);
    wr<void*>(F.fxStorage, 0x38, F.fxSysA);
    wr<void*>(F.fxStorage, 0x60, F.fxSysB);
    std::memset(F.mobileSettings, 0, sizeof F.mobileSettings);
    wr<int32_t>(F.mobileSettings, 0x10, 1);
    F.rain = 0.0f;
    F.wind = 0.0f;
    F.windDir[0] = 0.25f;
    F.windDir[1] = -0.5f;
    F.windDir[2] = 0.75f;
    F.underWater = 0.0f;
    F.currArea = 0;
    F.streamTimer = 500;
    F.timerMs = 10000;
    for (int i = 0; i < 17; ++i) F.poolPtrs[i] = nullptr;
    std::memset(F.pools, 0xA5, sizeof F.pools);
    std::memset(F.surfThis, 0xA5, sizeof F.surfThis);
    std::memset(F.birds, 0, sizeof F.birds);
    F.numBirds = 0;
    F.tempIndices = 9;
    F.tempVertices = 9;
    std::memset(F.indexList, 0xA5, sizeof F.indexList);
    std::memset(F.vertexBuffer, 0xA5, sizeof F.vertexBuffer);
    std::memset(F.cloudTex, 0, sizeof F.cloudTex);
    wr<void*>(F.cloudTex, 0x00, F.raster);
    F.cloudTexPtrs[0] = F.other;
    F.cloudTexPtrs[1] = F.cloudTex;
    std::memset(F.other, 0xA5, sizeof F.other);
}

// ------------------------------------------------------------- dump
void dumpEffects() {
    Fixture& F = g_fix[g_side];
    void* slot = rd<void*>(F.geometry, 0x40);
    std::string line = "state slot=" + tagPtr(slot) +
                       " streamPos=" + unum(g_pre.streamPos);
    if (slot != F.other && slot) {
        const unsigned char* buf =
            static_cast<const unsigned char*>(slot);
        uint32_t count = rd<uint32_t>(buf, 0);
        line += " count=" + unum(count);
        for (uint32_t i = 0; i < count && i < 8; ++i) {
            const unsigned char* e = buf + 4 + i * 0x40;
            line += " e" + num(i) + "=[pos=" +
                    vnum(reinterpret_cast<const float*>(e)) +
                    ",type=" + unum(e[0x0C]) + ",attr=";
            for (int w = 0; w < 6; ++w) {
                const unsigned char* a = e + 0x10 + w * 8;
                void* p = rd<void*>(a, 0);
                std::string t = tagPtr(p);
                if (t != "BADPTR" && p) {
                    line += t;
                } else {
                    // Mask extraFlags entryexit (byte stack).
                    uint64_t v = rd<uint64_t>(a, 0);
                    if (e[0x0C] == 6 && w == 5)
                        v &= ~(uint64_t(0xFF) << 16);
                    char buf2[32];
                    std::snprintf(buf2, sizeof buf2, "%llx",
                                  (unsigned long long)v);
                    line += buf2;
                }
                if (w < 5) line += "/";
            }
            line += "]";
        }
    }
    out(line);
}
void dumpFootstep() {
    Fixture& F = g_fix[g_side];
    out("state parentFlag=" + unum(F.parentPed[0x585]) +
        " parentSurface=" + unum(F.parentPed[0xEA]) +
        " scratch0=" +
        unum(rd<uint32_t>(F.entity, 0x10)));
}
void seedStored(int32_t model, const std::vector<int>& mods) {
    Fixture& F = g_fix[g_side];
    wr<float>(F.stored, 0x00, 100.0f);
    wr<float>(F.stored, 0x04, 200.0f);
    wr<float>(F.stored, 0x08, 30.0f);
    wr<uint32_t>(F.stored, 0x0C, 0x0F0F0F0Fu);
    wr<uint16_t>(F.stored, 0x12, (uint16_t)model);
    for (int i = 0; i < 15; ++i)
        wr<int16_t>(F.stored, 0x14 + i * 2,
                    i < (int)mods.size() ? (int16_t)mods[i]
                                         : (int16_t)-1);
    F.stored[0x32] = 11;
    F.stored[0x33] = 22;
    F.stored[0x34] = 33;
    F.stored[0x35] = 44;
    F.stored[0x36] = 5;
    F.stored[0x37] = (unsigned char)-3;
    F.stored[0x38] = 4;
    F.stored[0x39] = 6;
    F.stored[0x3A] = 2;
    F.stored[0x3B] = 3;
    F.stored[0x3C] = 50;
    F.stored[0x3D] = (unsigned char)-25;
    F.stored[0x3E] = 10;
}
void dumpRestore(void* ret) {
    Fixture& F = g_fix[g_side];
    std::string line = "state ret=" + tagPtr(ret) +
                       " comps=" + num(F.comps[0]) + "," +
                       num(F.comps[1]);
    if (ret) {
        const unsigned char* v = F.vehicle;
        line += " mat=" +
                vnum(reinterpret_cast<const float*>(F.vehMat +
                                                   0x30)) +
                "/" + vnum(reinterpret_cast<const float*>(F.vehMat)) +
                "/" +
                vnum(reinterpret_cast<const float*>(F.vehMat +
                                                   0x10)) +
                "/" +
                vnum(reinterpret_cast<const float*>(F.vehMat +
                                                   0x20)) +
                " info=" + unum(v[0x5A]) +
                " phys=" + unum(rd<uint32_t>(v, 0x64)) +
                " flags=" + unum(rd<uint64_t>(v, 0x568)) +
                " hflags=" + unum(rd<uint32_t>(v, 0x4B8)) +
                " colours=" + unum(v[0x574]) + "," +
                unum(v[0x575]) + "," + unum(v[0x576]) + "," +
                unum(v[0x577]) + " driver=" +
                tagPtr(rd<void*>(v, 0x5A0)) +
                " nitro=" + num(rd<int8_t>(v, 0x5EE)) +
                " bomb=" + unum(v[0x61A]) +
                " door=" + num(rd<int32_t>(v, 0x684)) +
                " radio=" + unum(v[0x246]) +
                " byte800=" + unum(v[0x800]) + " upgrades=";
        for (int i = 0; i < 15; ++i) {
            if (i) line += ",";
            line += num(rd<int16_t>(v, 0x57A + i * 2));
        }
    }
    out(line);
}
void seedTyreVehicle(unsigned char* veh, unsigned char* mat,
                     Vec3 pos, int32_t type, int16_t model,
                     float speedX, float mass) {
    std::memset(veh, 0, 0xC68);
    seedMat(mat, pos);
    wr<void*>(veh, 0x18, mat);
    wr<int16_t>(veh, 0x32, model);
    wr<uint16_t>(veh, 0x48, 0);
    wr<float>(veh, 0x68, speedX);
    wr<float>(veh, 0xB0, mass);
    wr<int32_t>(veh, 0x734, type);
}
void dumpTyres() {
    Fixture& F = g_fix[g_side];
    std::string line = "state";
    const unsigned char* vehs[3] = {F.vehicle, F.bikeVeh,
                                    F.otherVeh};
    const char* names[3] = {"car", "bike", "other"};
    for (int i = 0; i < 3; ++i) {
        line += std::string(" ") + names[i] + "=[scan=" +
                unum(rd<uint16_t>(vehs[i], 0x48)) + ",bloody=";
        size_t base = i == 1 ? 0x93C : 0xA3C;
        for (int w = 0; w < 4; ++w)
            line += unum(vehs[i][base + w]);
        line += "]";
    }
    out(line);
}
void dumpRain() {
    Fixture& F = g_fix[g_side];
    out("state rain=" + fnum(F.rain) + " wind=" + fnum(F.wind) +
        " timer=" + num(F.streamTimer));
}
void dumpPools() {
    Fixture& F = g_fix[g_side];
    std::string line = "state pools=";
    for (int i = 0; i < 17; ++i) {
        if (i) line += ",";
        line += tagPtr(F.poolPtrs[i]);
        if (F.poolPtrs[i]) {
            const unsigned char* p = F.pools + i * 0x20;
            line += "(storage=" + tagPtr(rd<void*>(p, 0x00)) +
                    ",flags=" + tagPtr(rd<void*>(p, 0x08)) +
                    ",size=" + num(rd<int32_t>(p, 0x10)) +
                    ",owns=" + unum(p[0x18]) + ")";
        }
    }
    out(line);
}
void dumpSurf(int id) {
    Fixture& F = g_fix[g_side];
    const unsigned char* info = F.surfThis + 0x90 + id * 0x0C;
    char buf[64];
    std::snprintf(buf, sizeof buf, "%llx",
                  (unsigned long long)rd<uint64_t>(info, 0x02));
    out("state surf" + num(id) + " tyre=" +
        num(rd<int8_t>(info, 0x00)) +
        " wet=" + num(rd<int8_t>(info, 0x01)) + " bits=" + buf);
}
void seedBird(int i, Vec3 coors, float orient, uint32_t flap,
              float scale, float range, uint8_t activity) {
    Fixture& F = g_fix[g_side];
    unsigned char* b = F.birds + i * 0x44;
    wr<float>(b, 0x00, coors.x);
    wr<float>(b, 0x04, coors.y);
    wr<float>(b, 0x08, coors.z);
    wr<float>(b, 0x24, orient);
    wr<uint32_t>(b, 0x2C, flap);
    wr<float>(b, 0x30, scale);
    wr<float>(b, 0x34, range);
    b[0x38] = activity;
    b[0x39] = 200; b[0x3A] = 100; b[0x3B] = 50;
    b[0x3C] = 10; b[0x3D] = 20; b[0x3E] = 30;
    b[0x3F] = 1;
}
void dumpBirdsRender() {
    Fixture& F = g_fix[g_side];
    std::string line = "state indices=" + num(F.tempIndices) +
                       " vertices=" + num(F.tempVertices) +
                       " indexList=";
    for (int i = 0; i < F.tempIndices && i < 120; ++i) {
        if (i) line += ",";
        line += unum(F.indexList[i]);
    }
    line += " verts=";
    for (int i = 0; i < F.tempVertices && i < 32; ++i) {
        const unsigned char* v = F.vertexBuffer + i * 0x24;
        char buf[32];
        std::snprintf(buf, sizeof buf, "%x",
                      rd<uint32_t>(v, 0x18));
        if (i) line += ";";
        line += vnum(reinterpret_cast<const float*>(v)) + "/" +
                buf + "/" + fnum(rd<float>(v, 0x1C)) + "/" +
                fnum(rd<float>(v, 0x20));
    }
    out(line);
}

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

constexpr uint32_t kM_stream = 1u << 0;
constexpr uint32_t kM_foot = 1u << 1;
constexpr uint32_t kM_restore = 1u << 2;
constexpr uint32_t kM_tyres = 1u << 3;
constexpr uint32_t kM_rain = 1u << 4;
constexpr uint32_t kM_pools = 1u << 5;
constexpr uint32_t kM_surf = 1u << 6;
constexpr uint32_t kM_birds = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN9CTxdStore11FindTxdSlotEPKc", nullptr,
     reinterpret_cast<void*>(&rec_FindTxdSlot), kM_stream},
    {"_Z17RwStreamReadInt32P8RwStreamPij", nullptr,
     reinterpret_cast<void*>(&rec_StreamReadInt32), kM_stream},
    {"_Z16RwStreamReadRealP8RwStreamPfj", nullptr,
     reinterpret_cast<void*>(&rec_StreamReadReal), kM_stream},
    {"_Z12RwStreamReadP8RwStreamPvj", nullptr,
     reinterpret_cast<void*>(&rec_StreamRead), kM_stream},
    {"_Z12RwStreamSkipP8RwStreamj", nullptr,
     reinterpret_cast<void*>(&rec_StreamSkip), kM_stream},
    {"_ZN10CMemoryMgr6MallocEm", nullptr,
     reinterpret_cast<void*>(&rec_Malloc), kM_stream},
    {"_ZN9CTxdStore14PushCurrentTxdEv", nullptr,
     reinterpret_cast<void*>(&rec_PushTxd), kM_stream},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", nullptr,
     reinterpret_cast<void*>(&rec_SetTxd), kM_stream},
    {"_ZN9CTxdStore13PopCurrentTxdEv", nullptr,
     reinterpret_cast<void*>(&rec_PopTxd), kM_stream},
    {"_Z13RwTextureReadPKcS0_", nullptr,
     reinterpret_cast<void*>(&rec_TextureRead), kM_stream},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_RandomRange), kM_foot},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_foot},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr,
     reinterpret_cast<void*>(&rec_LoadBank), kM_foot},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed),
     kM_foot | kM_rain},
    {"_ZN14SurfaceInfos_c11IsAudioWaterEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfWater), kM_foot},
    {"_ZN14SurfaceInfos_c15IsAudioConcreteEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfConcrete), kM_foot},
    {"_ZN14SurfaceInfos_c12IsAudioGrassEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfGrass), kM_foot},
    {"_ZN14SurfaceInfos_c16IsAudioLongGrassEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfLongGrass), kM_foot},
    {"_ZN14SurfaceInfos_c11IsAudioSandEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfSand), kM_foot},
    {"_ZN14SurfaceInfos_c13IsAudioGravelEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfGravel), kM_foot},
    {"_ZN14SurfaceInfos_c11IsAudioWoodEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfWood), kM_foot},
    {"_ZN14SurfaceInfos_c11IsAudioTileEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfTile), kM_foot},
    {"_ZN14SurfaceInfos_c12IsAudioMetalEj", nullptr,
     reinterpret_cast<void*>(&rec_SurfMetal), kM_foot},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInitialise),
     kM_foot},
    {"_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_RegisterPhysical), kM_foot},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestNewSound), kM_foot},
    {"_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs", nullptr,
     reinterpret_cast<void*>(&rec_ArePlaying), kM_foot},
    {"_ZN15CAESoundManager22CancelSoundsInBankSlotEsh", nullptr,
     reinterpret_cast<void*>(&rec_CancelSlot), kM_foot},
    {"_ZN10CStreaming12RequestModelEii", nullptr,
     reinterpret_cast<void*>(&rec_RequestModel), kM_restore},
    {"_ZN10CStreaming21RequestVehicleUpgradeEii", nullptr,
     reinterpret_cast<void*>(&rec_RequestUpgrade), kM_restore},
    {"_ZN10CStreaming23HasVehicleUpgradeLoadedEi", nullptr,
     reinterpret_cast<void*>(&rec_UpgradeLoaded), kM_restore},
    {"_ZN8CVehiclenwEm", nullptr,
     reinterpret_cast<void*>(&rec_VehicleNew), kM_restore},
    {"_ZN13CMonsterTruckC1Eih", "_ZN13CMonsterTruckC2Eih",
     reinterpret_cast<void*>(&rec_CtorMonster), kM_restore},
    {"_ZN9CQuadBikeC1Eih", "_ZN9CQuadBikeC2Eih",
     reinterpret_cast<void*>(&rec_CtorQuad), kM_restore},
    {"_ZN5CHeliC1Eih", "_ZN5CHeliC2Eih",
     reinterpret_cast<void*>(&rec_CtorHeli), kM_restore},
    {"_ZN6CPlaneC1Eih", "_ZN6CPlaneC2Eih",
     reinterpret_cast<void*>(&rec_CtorPlane), kM_restore},
    {"_ZN5CBoatC1Eih", "_ZN5CBoatC2Eih",
     reinterpret_cast<void*>(&rec_CtorBoat), kM_restore},
    {"_ZN5CBikeC1Eih", "_ZN5CBikeC2Eih",
     reinterpret_cast<void*>(&rec_CtorBike), kM_restore},
    {"_ZN4CBmxC1Eih", "_ZN4CBmxC2Eih",
     reinterpret_cast<void*>(&rec_CtorBmx), kM_restore},
    {"_ZN8CTrailerC1Eih", "_ZN8CTrailerC2Eih",
     reinterpret_cast<void*>(&rec_CtorTrailer), kM_restore},
    {"_ZN11CAutomobileC1Eihh", "_ZN11CAutomobileC2Eihh",
     reinterpret_cast<void*>(&rec_CtorAutomobile), kM_restore},
    {"_ZN8CVehicle22SetupUpgradesAfterLoadEv", nullptr,
     reinterpret_cast<void*>(&rec_SetupUpgrades), kM_restore},
    {"_ZN8CVehicle8SetRemapEi", nullptr,
     reinterpret_cast<void*>(&rec_SetRemap), kM_restore},
    {"_ZmlRK7CMatrixRK7CVector", nullptr,
     reinterpret_cast<void*>(&rec_MatrixTimesVector), kM_tyres},
    {"_ZN13CLocalisation5BloodEv", nullptr,
     reinterpret_cast<void*>(&rec_Blood), kM_tyres},
    {"_ZN21CAEVehicleAudioEntity13AddAudioEventEif", nullptr,
     reinterpret_cast<void*>(&rec_VehicleAudio), kM_tyres},
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_ApplyMoveForce), kM_tyres},
    {"_ZN9CPhysical14ApplyTurnForceE7CVectorS0_", nullptr,
     reinterpret_cast<void*>(&rec_ApplyTurnForce), kM_tyres},
    {"_Z17FindPlayerVehicleib", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerVehicle),
     kM_tyres | kM_rain},
    {"_ZN4CPad6GetPadEi", nullptr,
     reinterpret_cast<void*>(&rec_GetPad), kM_tyres},
    {"_ZN4CPad10StartShakeEshj", nullptr,
     reinterpret_cast<void*>(&rec_StartShake), kM_tyres},
    {"_ZN10CCullZones9CamNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_CamNoRain), kM_rain},
    {"_ZN10CCullZones12PlayerNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_PlayerNoRain), kM_rain},
    {"_ZN7CCamera24GetLookingLRBFirstPersonEv", nullptr,
     reinterpret_cast<void*>(&rec_LookingFirst), kM_rain},
    {"_ZNK8CVehicle10CarHasRoofEv", nullptr,
     reinterpret_cast<void*>(&rec_CarHasRoof), kM_rain},
    {"_ZN5CRGBAC1Ehhhh", "_ZN5CRGBAC2Ehhhh",
     reinterpret_cast<void*>(&rec_RgbaCtor), kM_rain},
    {"_ZN11FxPrtMult_cC1Efffffff", "_ZN11FxPrtMult_cC2Efffffff",
     reinterpret_cast<void*>(&rec_FxPrtMultCtor), kM_rain},
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
     nullptr, reinterpret_cast<void*>(&rec_FxAddParticle),
     kM_rain},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_rain},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
     nullptr, reinterpret_cast<void*>(&rec_VertLine), kM_rain},
    {"_ZdlPv", "_ZdlPvm",
     reinterpret_cast<void*>(&rec_OperatorDelete), kM_pools},
    {"_ZdaPv", "_ZdaPvm",
     reinterpret_cast<void*>(&rec_OperatorDeleteArray), kM_pools},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr,
     reinterpret_cast<void*>(&rec_OpenFile), kM_surf},
    {"_ZN11CFileLoader8LoadLineEy", nullptr,
     reinterpret_cast<void*>(&rec_LoadLine), kM_surf},
    {"_ZN8CFileMgr9CloseFileEy", nullptr,
     reinterpret_cast<void*>(&rec_CloseFile), kM_surf},
    {"_ZN14SurfaceInfos_c20GetSurfaceIdFromNameEPc", nullptr,
     reinterpret_cast<void*>(&rec_SurfaceId), kM_surf},
    {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb", nullptr,
     reinterpret_cast<void*>(&rec_CalcScreen), kM_birds},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderState), kM_birds},
    {"_ZN13CBrightLights23RenderOutGeometryBufferEv", nullptr,
     reinterpret_cast<void*>(&rec_RenderOut), kM_birds},
};

using StreamFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using FootFn = void (*)(void*, int32_t, float, float, uint8_t);
using RestoreFn = void* (*)(void*);
using TyresFn = void (*)(void*, void*);
using RainFn = void (*)();
using PoolsFn = void (*)();
using SurfFn = void (*)(void*);
using BirdsFn = void (*)();
struct Fns {
    StreamFn stream[2];
    FootFn foot[2];
    RestoreFn restore[2];
    TyresFn tyres[2];
    RainFn rain[2];
    PoolsFn pools[2];
    SurfFn surf[2];
    BirdsFn birds[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZL28RpGeometry2dEffectStreamReadP8RwStreamiPvii",
                f.stream[0], f.stream[1]) ||
        !c.pair("_ZN17CAEPedAudioEntity19HandleFootstepEventEiffh",
                f.foot[0], f.foot[1]) ||
        !c.pair("_ZN10CStoredCar10RestoreCarEv", f.restore[0],
                f.restore[1]) ||
        !c.pair("_ZN4CPed24MakeTyresMuddySectorListER8CPtrList",
                f.tyres[0], f.tyres[1]) ||
        !c.pair("_ZN8CWeather7AddRainEv", f.rain[0], f.rain[1]) ||
        !c.pair("_ZN6CPools8ShutDownEv", f.pools[0], f.pools[1]) ||
        !c.pair("_ZN14SurfaceInfos_c16LoadSurfaceInfosEv",
                f.surf[0], f.surf[1]) ||
        !c.pair("_ZN6CBirds6RenderEv", f.birds[0], f.birds[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.stream[side]);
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
            if (side) {
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
                if (sink.alt)
                    patchSlots(side, std::string("rev_") + sink.alt,
                               sink.fn, found);
            }
            patchSlots(side, sink.name, sink.fn, found);
            if (sink.alt) patchSlots(side, sink.alt, sink.fn, found);
            c.check(found,
                    (std::string("w87 slot GOT ") +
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
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"g2dEffectPluginOffset", nullptr,
             (void*)&F.pluginOffset, kM_stream},
            {"AEAudioHardware", nullptr, (void*)F.audioHw,
             kM_foot},
            {"AESoundManager", nullptr, (void*)F.soundMgr,
             kM_foot},
            {"g_surfaceInfos", nullptr, (void*)F.surfInfosObj,
             kM_foot},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE", nullptr,
             (void*)&F.volumesPtr, kM_foot},
            {"_ZN10CStreaming16ms_aInfoForModelE", nullptr,
             (void*)F.infoForModel, kM_restore},
            {"_ZN17CVehicleModelInfo13ms_compsToUseE", nullptr,
             (void*)F.comps, kM_restore},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
             (void*)F.modelPtrs, kM_restore | kM_tyres},
            {"_ZN6CWorld19ms_nCurrentScanCodeE", nullptr,
             (void*)&F.scanCode, kM_tyres},
            {"_ZN8CWeather4RainE", nullptr, (void*)&F.rain,
             kM_rain},
            {"_ZN8CWeather4WindE", nullptr, (void*)&F.wind,
             kM_rain},
            {"_ZN8CWeather7WindDirE", nullptr, (void*)F.windDir,
             kM_rain},
            {"_ZN8CWeather14UnderWaternessE", nullptr,
             (void*)&F.underWater, kM_rain},
            {"_ZN8CWeather20StreamAfterRainTimerE", nullptr,
             (void*)&F.streamTimer, kM_rain},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_rain},
            {"TheCamera", nullptr, (void*)F.camera,
             kM_rain | kM_birds},
            {"g_fx", nullptr, (void*)F.fxStorage, kM_rain},
            {"_ZN14MobileSettings8settingsE", nullptr,
             (void*)F.mobileSettings, kM_rain},
            {"_ZN6CPools25ms_pPtrNodeSingleLinkPoolE", nullptr,
             (void*)&F.poolPtrs[0], kM_pools},
            {"_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE", nullptr,
             (void*)&F.poolPtrs[1], kM_pools},
            {"_ZN6CPools21ms_pEntryInfoNodePoolE", nullptr,
             (void*)&F.poolPtrs[2], kM_pools},
            {"_ZN6CPools11ms_pPedPoolE", nullptr,
             (void*)&F.poolPtrs[3], kM_pools},
            {"_ZN6CPools15ms_pVehiclePoolE", nullptr,
             (void*)&F.poolPtrs[4], kM_pools},
            {"_ZN6CPools16ms_pBuildingPoolE", nullptr,
             (void*)&F.poolPtrs[5], kM_pools},
            {"_ZN6CPools14ms_pObjectPoolE", nullptr,
             (void*)&F.poolPtrs[6], kM_pools},
            {"_ZN6CPools13ms_pDummyPoolE", nullptr,
             (void*)&F.poolPtrs[7], kM_pools},
            {"_ZN6CPools16ms_pColModelPoolE", nullptr,
             (void*)&F.poolPtrs[8], kM_pools},
            {"_ZN6CPools12ms_pTaskPoolE", nullptr,
             (void*)&F.poolPtrs[9], kM_pools},
            {"_ZN6CPools13ms_pEventPoolE", nullptr,
             (void*)&F.poolPtrs[10], kM_pools},
            {"_ZN6CPools18ms_pPointRoutePoolE", nullptr,
             (void*)&F.poolPtrs[11], kM_pools},
            {"_ZN6CPools19ms_pPatrolRoutePoolE", nullptr,
             (void*)&F.poolPtrs[12], kM_pools},
            {"_ZN6CPools17ms_pNodeRoutePoolE", nullptr,
             (void*)&F.poolPtrs[13], kM_pools},
            {"_ZN6CPools21ms_pTaskAllocatorPoolE", nullptr,
             (void*)&F.poolPtrs[14], kM_pools},
            {"_ZN6CPools23ms_pPedIntelligencePoolE", nullptr,
             (void*)&F.poolPtrs[15], kM_pools},
            {"_ZN6CPools20ms_pPedAttractorPoolE", nullptr,
             (void*)&F.poolPtrs[16], kM_pools},
            {"_ZN6CBirds6aBirdsE", nullptr, (void*)F.birds,
             kM_birds},
            {"_ZN6CBirds13NumberOfBirdsE", nullptr,
             (void*)&F.numBirds, kM_birds},
            {"TempBufferIndicesStored", nullptr,
             (void*)&F.tempIndices, kM_birds},
            {"TempBufferVerticesStored", nullptr,
             (void*)&F.tempVertices, kM_birds},
            {"TempBufferRenderIndexList", nullptr,
             (void*)F.indexList, kM_birds},
            {"TempVertexBuffer", nullptr, (void*)F.vertexBuffer,
             kM_birds},
            {"gpCloudTex", nullptr, (void*)F.cloudTexPtrs,
             kM_birds},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_birds},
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
                    (std::string("w87 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w87 GOT patch sink+global sisa-kecil");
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

} // namespace wave87

// ------------------------------------------------------------- cases
DT_TEST(wave87, w87_stream_read,
        "_ZL28RpGeometry2dEffectStreamReadP8RwStreamiPvii") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_stream)) return;
    auto put32 = [](uint32_t v) {
        unsigned char b[4];
        std::memcpy(b, &v, 4);
        g_pre.streamBytes.insert(g_pre.streamBytes.end(), b, b + 4);
    };
    auto putF = [&](float v) {
        uint32_t u;
        std::memcpy(&u, &v, 4);
        put32(u);
    };
    auto putBytes = [](const std::vector<unsigned char>& b) {
        g_pre.streamBytes.insert(g_pre.streamBytes.end(), b.begin(),
                                 b.end());
    };
    auto header = [&](float x, float y, float z, uint32_t type,
                      uint32_t size) {
        putF(x); putF(y); putF(z); put32(type); put32(size);
    };
    auto lightPayload = [](bool oldForm) {
        std::vector<unsigned char> p(oldForm ? 0x4C : 0x50, 0);
        p[0] = 10; p[1] = 20; p[2] = 30; p[3] = 40;
        auto pf = [&](size_t off, float v) {
            std::memcpy(p.data() + off, &v, 4);
        };
        pf(0x04, 100.0f); pf(0x08, 2.0f); pf(0x0C, 3.0f);
        pf(0x10, 4.0f);
        p[0x14] = 1; p[0x15] = 2; p[0x16] = 3; p[0x17] = 4;
        p[0x18] = 0x21;
        std::memcpy(p.data() + 0x19, "corona", 7);
        std::memcpy(p.data() + 0x31, "shadow", 7);
        p[0x49] = 9;
        p[0x4A] = 0x03;
        if (!oldForm) {
            p[0x4B] = (unsigned char)-5;
            p[0x4C] = 6;
            p[0x4D] = 7;
        }
        return p;
    };
    script(c, {"CTxdStore::FindTxdSlot(\"particle\")->7",
               "state slot=OTHER"},
           {"CMemoryMgr::Malloc", "RwTextureRead"},
           "w87 stream num0 cache txd", [&](int side) {
               Fixture& F = g_fix[side];
               put32(0);
               void* ret = f.stream[side](F.streamObj, 0,
                                          F.geometry, 0, 0);
               out("ret=" + tagPtr(ret));
               dumpEffects();
           });
    script(c, {"RwTextureRead(\"corona\",null)->TEXA",
               "RwTextureRead(\"shadow\",null)->TEXB",
               "CTxdStore::SetCurrentTxd(7,null)", "count=5"},
           {"FindTxdSlot", "RwStreamSkip"},
           "w87 stream light particle trigger asing cover",
           [&](int side) {
               Fixture& F = g_fix[side];
               put32(5);
               header(1.0f, 2.0f, 3.0f, 0, 0x50);
               putBytes(lightPayload(false));
               header(4.0f, 5.0f, 6.0f, 1, 0x18);
               std::vector<unsigned char> part(0x18, 0);
               std::memcpy(part.data(), "smoke", 6);
               putBytes(part);
               header(7.0f, 8.0f, 9.0f, 8, 0x04);
               put32(77);
               header(10.0f, 11.0f, 12.0f, 2, 0x10);
               // Tipe 2: payload tidak dikonsumsi (quirk).
               header(13.0f, 14.0f, 15.0f, 9, 0x0C);
               putF(0.5f); putF(-0.25f); put32(3);
               void* ret = f.stream[side](F.streamObj, 0,
                                          F.geometry, 0, 0);
               out("ret=" + tagPtr(ret));
               dumpEffects();
           });
    script(c, {"CMemoryMgr::Malloc(64)", "count=5"},
           {"FindTxdSlot", "RwStreamSkip"},
           "w87 stream light lama roadsign entry escalator queue",
           [&](int side) {
               Fixture& F = g_fix[side];
               put32(5);
               header(1.0f, 0.0f, 0.0f, 0, 0x4C);
               putBytes(lightPayload(true));
               header(2.0f, 0.0f, 0.0f, 7, 0x58);
               std::vector<unsigned char> road(0x58, 0);
               auto rf = [&](size_t off, float v) {
                   std::memcpy(road.data() + off, &v, 4);
               };
               rf(0x00, 5.0f); rf(0x04, 6.0f); rf(0x08, 0.1f);
               rf(0x0C, 0.2f); rf(0x10, 0.3f);
               uint16_t flags = 0x1234;
               std::memcpy(road.data() + 0x14, &flags, 2);
               for (int i = 0; i < 64; ++i)
                   road[0x16 + i] = (unsigned char)('A' + i % 26);
               putBytes(road);
               header(3.0f, 0.0f, 0.0f, 6, 0x2C);
               std::vector<unsigned char> entry(0x2C, 0);
               auto ef = [&](size_t off, float v) {
                   std::memcpy(entry.data() + off, &v, 4);
               };
               ef(0x00, 1.5f); ef(0x04, 2.5f); ef(0x08, 3.5f);
               ef(0x0C, 4.5f); ef(0x10, 5.5f); ef(0x14, 6.5f);
               ef(0x18, 7.5f);
               int16_t area = 9;
               std::memcpy(entry.data() + 0x1C, &area, 2);
               entry[0x1E] = 1; entry[0x1F] = 2;
               std::memcpy(entry.data() + 0x20, "TITLE", 6);
               entry[0x28] = 8; entry[0x29] = 20;
               entry[0x2A] = 0x5A;
               putBytes(entry);
               header(4.0f, 0.0f, 0.0f, 10, 0x28);
               std::vector<unsigned char> esc(0x28);
               for (int i = 0; i < 0x28; ++i)
                   esc[i] = (unsigned char)(i * 3 + 1);
               putBytes(esc);
               header(5.0f, 0.0f, 0.0f, 3, 0x38);
               std::vector<unsigned char> queue(0x38, 0);
               auto qf = [&](size_t off, float v) {
                   std::memcpy(queue.data() + off, &v, 4);
               };
               int32_t qtype = 44;
               std::memcpy(queue.data(), &qtype, 4);
               qf(0x04, 1.0f); qf(0x08, 0.0f); qf(0x0C, 0.0f);
               qf(0x10, 0.0f); qf(0x14, 1.0f); qf(0x18, 0.0f);
               qf(0x1C, 0.0f); qf(0x20, 0.0f); qf(0x24, 1.0f);
               std::memcpy(queue.data() + 0x28, "SCRIPT", 7);
               int32_t interest = 55;
               std::memcpy(queue.data() + 0x30, &interest, 4);
               int16_t look = 6, qflags = 7;
               std::memcpy(queue.data() + 0x34, &look, 2);
               std::memcpy(queue.data() + 0x36, &qflags, 2);
               putBytes(queue);
               void* ret = f.stream[side](F.streamObj, 0,
                                          F.geometry, 0, 0);
               out("ret=" + tagPtr(ret));
               dumpEffects();
           });
    script(c, {"RwStreamSkip(STREAM,16)", "RwStreamSkip(STREAM,8)",
               "count=1"},
           {"FindTxdSlot", "RwTextureRead"},
           "w87 stream mismatch skip drop", [&](int side) {
               Fixture& F = g_fix[side];
               put32(3);
               header(1.0f, 1.0f, 1.0f, 0, 0x10);
               putBytes(std::vector<unsigned char>(0x10, 0x11));
               header(2.0f, 2.0f, 2.0f, 8, 0x08);
               putBytes(std::vector<unsigned char>(0x08, 0x22));
               header(3.0f, 3.0f, 3.0f, 9, 0x0C);
               putF(1.0f); putF(2.0f); put32(9);
               void* ret = f.stream[side](F.streamObj, 0,
                                          F.geometry, 0, 0);
               out("ret=" + tagPtr(ret));
               dumpEffects();
           });
}

DT_TEST(wave87, w87_footstep,
        "_ZN17CAEPedAudioEntity19HandleFootstepEventEiffh") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_foot)) return;
    script(c, {"state parentFlag=2"},
           {"GetRandomNumberInRange", "LoadSoundBank",
            "CAESound::Initialise"},
           "w87 footstep flag diam", [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0x585] = 0x02;
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 3);
               dumpFootstep();
           });
    script(c, {"FindPlayerPed(-1)->PLAYERPED",
               "CAESound::Initialise(ENTITY+0x10,41,3,ENTITY,"
               "(10.00000,20.00000,30.00000),-16.00000"},
           {"LoadSoundBank", "IsAudioWater"},
           "w87 footstep nonplayer bank ada", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randomRangeQ.set({2, 3});
               g_pre.findPedQ.set({1});
               g_pre.bankQ.set({1});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 3);
               dumpFootstep();
           });
    script(c, {"CAEAudioHardware::LoadSoundBank(AUDIOHW,0,41)"},
           {"CAESound::Initialise", "IsAudioWater"},
           "w87 footstep nonplayer bank tidak ada",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randomRangeQ.set({0});
               g_pre.findPedQ.set({0});
               g_pre.bankQ.set({0});
               f.foot[side](F.entity, 55, -10.0f, 1.0f, 3);
               dumpFootstep();
           });
    script(c, {"SurfaceInfos_c::IsAudioWater(SURFINFOS,7)->1",
               "CAESound::Initialise(ENTITY+0x10,32,2,ENTITY"},
           {"LoadSoundBank", "IsAudioConcrete"},
           "w87 footstep player water", [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0xEA] = 9;
               g_pre.randomRangeQ.set({1, 2});
               g_pre.findPedQ.set({2});
               g_pre.surfQ.set({1});
               g_pre.bankQ.set({1});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 7);
               dumpFootstep();
           });
    script(c, {"CAEAudioHardware::LoadSoundBank(AUDIOHW,128,32)",
               "CAESound::Initialise(ENTITY+0x10,41,4,ENTITY"},
           {"IsAudioConcrete"},
           "w87 footstep water hilang concrete", [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0xEA] = 9;
               g_pre.randomRangeQ.set({1, 4});
               g_pre.findPedQ.set({2});
               g_pre.surfQ.set({0, 1});
               g_pre.bankQ.set({0, 1});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 7);
               dumpFootstep();
           });
    script(c, {"SurfaceInfos_c::IsAudioConcrete(SURFINFOS,9)->1",
               "CAEAudioHardware::LoadSoundBank(AUDIOHW,0,41)"},
           {"CAESound::Initialise", "IsAudioGrass"},
           "w87 footstep concrete bank hilang", [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0xEA] = 9;
               g_pre.randomRangeQ.set({1});
               g_pre.findPedQ.set({2});
               g_pre.surfQ.set({0, 0, 1});
               g_pre.bankQ.set({0});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 7);
               dumpFootstep();
           });
    script(c, {"SurfaceInfos_c::IsAudioGrass(SURFINFOS,9)->1",
               "CAESound::Initialise(ENTITY+0x10,30,3,ENTITY"},
           {"LoadSoundBank", "IsAudioSand"},
           "w87 footstep grass", [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0xEA] = 9;
               g_pre.randomRangeQ.set({1, 3});
               g_pre.findPedQ.set({2});
               g_pre.surfQ.set({0, 0, 0, 1});
               g_pre.bankQ.set({1});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 7);
               dumpFootstep();
           });
    script(c, {"SurfaceInfos_c::IsAudioSand(SURFINFOS,9)->1",
               "CAESoundManager::CancelSoundsInBankSlot(SOUNDMGR,"
               "30,0)",
               "CAEAudioHardware::LoadSoundBank(AUDIOHW,4,30)",
               "CAESound::Initialise(ENTITY+0x10,41,5,ENTITY"},
           {"IsAudioGravel"},
           "w87 footstep sand hilang cancel concrete",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0xEA] = 9;
               g_pre.randomRangeQ.set({1, 5});
               g_pre.findPedQ.set({2});
               g_pre.surfQ.set({0, 0, 0, 0, 0, 1});
               g_pre.bankQ.set({0, 1});
               g_pre.arePlayingQ.set({2});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 7);
               dumpFootstep();
           });
    script(c, {"SurfaceInfos_c::IsAudioMetal(SURFINFOS,9)->1",
               "CAESound::Initialise(ENTITY+0x10,30,1,ENTITY"},
           {"LoadSoundBank"},
           "w87 footstep metal", [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0xEA] = 9;
               g_pre.randomRangeQ.set({1, 1});
               g_pre.findPedQ.set({2});
               // water x2, concrete, grass, long, sand, gravel,
               // wood, tile, metal.
               g_pre.surfQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 1});
               g_pre.bankQ.set({1});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 7);
               dumpFootstep();
           });
    script(c, {"CAESound::Initialise(ENTITY+0x10,41,2,ENTITY"},
           {"LoadSoundBank", "AreSoundsPlayingInBankSlot"},
           "w87 footstep permukaan lain concrete", [&](int side) {
               Fixture& F = g_fix[side];
               F.parentPed[0xEA] = 9;
               g_pre.randomRangeQ.set({1, 2});
               g_pre.findPedQ.set({2});
               g_pre.surfQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
               g_pre.bankQ.set({1});
               f.foot[side](F.entity, 54, -10.0f, 1.0f, 7);
               dumpFootstep();
           });
}

DT_TEST(wave87, w87_restore_car, "_ZN10CStoredCar10RestoreCarEv") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_restore)) return;
    script(c, {"CStreaming::RequestModel(100,8)",
               "CStreaming::RequestVehicleUpgrade(5,0)",
               "CStreaming::RequestVehicleUpgrade(7,0)",
               "state ret=null comps=9,9"},
           {"HasVehicleUpgradeLoaded", "operator new"},
           "w87 restore status belum load", [&](int side) {
               Fixture& F = g_fix[side];
               seedStored(100, {5, -1, 7});
               wr<uint8_t>(F.infoForModel, 100 * 0x14 + 0x10, 2);
               void* ret = f.restore[side](F.stored);
               dumpRestore(ret);
           });
    script(c, {"CStreaming::HasVehicleUpgradeLoaded(7)->0",
               "state ret=null comps=9,9"},
           {"operator new", "SetupUpgradesAfterLoad"},
           "w87 restore upgrade belum load", [&](int side) {
               Fixture& F = g_fix[side];
               seedStored(100, {5, -1, 7});
               wr<uint8_t>(F.infoForModel, 100 * 0x14 + 0x10, 1);
               g_pre.upgradeLoadedQ.set({1, 0});
               void* ret = f.restore[side](F.stored);
               dumpRestore(ret);
           });
    script(c, {"CAutomobile::CAutomobile(VEHICLE,100,1,1)",
               "CVehicle::SetupUpgradesAfterLoad(VEHICLE)",
               "CVehicle::SetRemap(VEHICLE,2)", "ret=VEHICLE",
               "comps=-3,4", "bomb=fe", "door=1", "radio=5"},
           {},
           "w87 restore automobile bits penuh", [&](int side) {
               Fixture& F = g_fix[side];
               seedStored(100, {5, -1, 7});
               wr<uint16_t>(F.stored, 0x10, 0xFF);
               wr<uint8_t>(F.infoForModel, 100 * 0x14 + 0x10, 1);
               wr<int32_t>(F.modelInfo, 0x6C, 0);
               g_pre.upgradeLoadedQ.set({1, 1});
               g_pre.vehBaseType = 0;
               g_pre.vehFlags = 0xFFFFFFFFFFFFFFFFull;
               g_pre.vehHFlags = 0;
               void* ret = f.restore[side](F.stored);
               dumpRestore(ret);
           });
    script(c, {"CBike::CBike(VEHICLE,100,1)", "byte800=f0",
               "bomb=f8"},
           {},
           "w87 restore bike stereo", [&](int side) {
               Fixture& F = g_fix[side];
               seedStored(100, {});
               wr<uint16_t>(F.stored, 0x10, 0x20);
               wr<uint8_t>(F.infoForModel, 100 * 0x14 + 0x10, 1);
               wr<int32_t>(F.modelInfo, 0x6C, 9);
               g_pre.vehBaseType = 9;
               g_pre.vehFlags = 0;
               g_pre.vehHFlags = 0xFFFFFFFFu;
               void* ret = f.restore[side](F.stored);
               dumpRestore(ret);
           });
    script(c, {"CHeli::CHeli(VEHICLE,100,1)", "ret=VEHICLE"},
           {"CAutomobile::CAutomobile"},
           "w87 restore heli", [&](int side) {
               Fixture& F = g_fix[side];
               seedStored(100, {});
               wr<uint8_t>(F.infoForModel, 100 * 0x14 + 0x10, 1);
               wr<int32_t>(F.modelInfo, 0x6C, 3);
               g_pre.vehBaseType = 3;
               void* ret = f.restore[side](F.stored);
               dumpRestore(ret);
           });
    script(c, {"CAutomobile::CAutomobile(VEHICLE,100,1,1)"},
           {"CHeli::CHeli", "CBike::CBike"},
           "w87 restore train default automobile", [&](int side) {
               Fixture& F = g_fix[side];
               seedStored(100, {});
               wr<uint8_t>(F.infoForModel, 100 * 0x14 + 0x10, 1);
               wr<int32_t>(F.modelInfo, 0x6C, 6);
               g_pre.vehBaseType = 6;
               void* ret = f.restore[side](F.stored);
               dumpRestore(ret);
           });
    const struct {
        int32_t type;
        const char* ctor;
    } kTypes[] = {
        {1, "CMonsterTruck::CMonsterTruck(VEHICLE,100,1)"},
        {2, "CQuadBike::CQuadBike(VEHICLE,100,1)"},
        {4, "CPlane::CPlane(VEHICLE,100,1)"},
        {5, "CBoat::CBoat(VEHICLE,100,1)"},
        {10, "CBmx::CBmx(VEHICLE,100,1)"},
        {11, "CTrailer::CTrailer(VEHICLE,100,1)"},
    };
    for (const auto& t : kTypes) {
        script(c, {t.ctor, "ret=VEHICLE"}, {},
               "w87 restore tipe kendaraan", [&](int side) {
                   Fixture& F = g_fix[side];
                   seedStored(100, {});
                   wr<uint8_t>(F.infoForModel,
                               100 * 0x14 + 0x10, 1);
                   wr<int32_t>(F.modelInfo, 0x6C, t.type);
                   g_pre.vehBaseType = t.type;
                   void* ret = f.restore[side](F.stored);
                   dumpRestore(ret);
               });
    }
}

DT_TEST(wave87, w87_tyres,
        "_ZN4CPed24MakeTyresMuddySectorListER8CPtrList") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_tyres)) return;
    auto seedList = [](const std::vector<unsigned char*>& vehs) {
        Fixture& F = g_fix[g_side];
        for (size_t i = 0; i < vehs.size(); ++i) {
            unsigned char* node = F.nodes + i * 0x10;
            wr<void*>(node, 0x00, vehs[i]);
            wr<void*>(node, 0x08,
                      i + 1 < vehs.size()
                          ? (void*)(F.nodes + (i + 1) * 0x10)
                          : nullptr);
        }
    };
    auto seedPed = [](Vec3 pos, float mass, float turnMass) {
        Fixture& F = g_fix[g_side];
        wr<float>(F.ped, 0x08, pos.x);
        wr<float>(F.ped, 0x0C, pos.y);
        wr<float>(F.ped, 0x10, pos.z);
        wr<float>(F.ped, 0xB0, mass);
        wr<float>(F.ped, 0xB4, turnMass);
    };
    auto seedCol = []() {
        Fixture& F = g_fix[g_side];
        wr<float>(F.colModel, 0x04, -2.0f); // minY
        wr<float>(F.colModel, 0x0C, 1.0f);  // maxX
        wr<float>(F.colModel, 0x10, 2.0f);  // maxY
    };
    script(c, {"state car=[scan=0"}, {"operator*(CMatrix"},
           "w87 tyres list kosong", [&](int side) {
               Fixture& F = g_fix[side];
               seedPed({0.0f, 0.0f, 0.0f}, 500.0f, 3000.0f);
               f.tyres[side](F.ped, F.nodes);
               dumpTyres();
           });
    script(c, {"car=[scan=4660", "bike=[scan=4660",
               "other=[scan=4660"},
           {"operator*(CMatrix", "CLocalisation::Blood"},
           "w87 tyres scan far slow skip", [&](int side) {
               Fixture& F = g_fix[side];
               seedPed({0.0f, 0.0f, 0.0f}, 500.0f, 3000.0f);
               seedCol();
               seedTyreVehicle(F.vehicle, F.vehMat,
                               {0.0f, 0.0f, 0.0f}, 0, 100, 5.0f,
                               1000.0f);
               wr<uint16_t>(F.vehicle, 0x48, 0x1234);
               seedTyreVehicle(F.bikeVeh, F.bikeMat,
                               {50.0f, 0.0f, 0.0f}, 9, 100, 5.0f,
                               200.0f);
               seedTyreVehicle(F.otherVeh, F.pedMat,
                               {0.0f, 0.0f, 0.0f}, 0, 100, 0.1f,
                               1000.0f);
               seedList({F.vehicle, F.bikeVeh, F.otherVeh});
               f.tyres[side](F.ped, F.nodes);
               dumpTyres();
           });
    script(c, {"operator*(CMatrix,CVector)(VEHMAT,"
               "(-1.00000,2.00000,0.00000))->"
               "(-1.00000,2.00000,0.00000)",
               "CAEVehicleAudioEntity::AddAudioEvent("
               "VEHICLE+0x198,120,0.00000)",
               "CPhysical::ApplyMoveForce(VEHICLE,"
               "(0.00000,0.00000,25.00000))",
               "CPhysical::ApplyTurnForce(VEHICLE,"
               "(0.00000,0.00000,50.00000),"
               "(-1.00000,2.00000,0.00000))",
               "CPad::StartShake(PAD,300,70,0)",
               "car=[scan=4660,bloody=1000"},
           {},
           "w87 tyres car hit blood force shake", [&](int side) {
               Fixture& F = g_fix[side];
               seedPed({-1.0f, 2.0f, 0.0f}, 500.0f, 3000.0f);
               seedCol();
               seedTyreVehicle(F.vehicle, F.vehMat,
                               {0.0f, 0.0f, 0.0f}, 0, 100, 5.0f,
                               1000.0f);
               F.vehicle[0xA3C + 1] = 0; // bloody wheel1 bebas
               wr<float>(F.vehicle, 0x9F0 + 4, 0.5f);
               seedList({F.vehicle});
               g_pre.bloodQ.set({1});
               g_pre.findVehQ.set({1});
               f.tyres[side](F.ped, F.nodes);
               dumpTyres();
           });
    script(c, {"CLocalisation::Blood()->1",
               "bike=[scan=4660,bloody=1000"},
           {"ApplyMoveForce", "StartShake"},
           "w87 tyres bike mass gate", [&](int side) {
               Fixture& F = g_fix[side];
               seedPed({0.0f, 1.6f, 0.0f}, 500.0f, 3000.0f);
               seedCol();
               seedTyreVehicle(F.bikeVeh, F.bikeMat,
                               {0.0f, 0.0f, 0.0f}, 9, 100, 5.0f,
                               50.0f);
               wr<float>(F.bikeVeh, 0x900 + 8, 1.5f);
               seedList({F.bikeVeh});
               g_pre.bloodQ.set({1});
               f.tyres[side](F.ped, F.nodes);
               dumpTyres();
           });
    script(c, {"CLocalisation::Blood()->0",
               "CPhysical::ApplyMoveForce(VEHICLE,"
               "(0.00000,0.00000,50.00000))",
               "car=[scan=4660,bloody=0000"},
           {"StartShake", "AddAudioEvent"},
           "w87 tyres blood off force tetap", [&](int side) {
               Fixture& F = g_fix[side];
               seedPed({1.0f, -2.0f, 0.0f}, 2000.0f, 1000.0f);
               seedCol();
               seedTyreVehicle(F.vehicle, F.vehMat,
                               {0.0f, 0.0f, 0.0f}, 0, 100, 5.0f,
                               1000.0f);
               seedList({F.vehicle});
               g_pre.bloodQ.set({0});
               g_pre.findVehQ.set({0});
               f.tyres[side](F.ped, F.nodes);
               dumpTyres();
           });
    script(c, {"other=[scan=4660"},
           {"operator*(CMatrix", "CLocalisation::Blood"},
           "w87 tyres tipe lain diam", [&](int side) {
               Fixture& F = g_fix[side];
               seedPed({0.0f, 0.0f, 0.0f}, 500.0f, 3000.0f);
               seedCol();
               seedTyreVehicle(F.otherVeh, F.pedMat,
                               {0.0f, 0.0f, 0.0f}, 5, 100, 5.0f,
                               1000.0f);
               seedList({F.otherVeh});
               f.tyres[side](F.ped, F.nodes);
               dumpTyres();
           });
}

DT_TEST(wave87, w87_add_rain, "_ZN8CWeather7AddRainEv") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_rain)) return;
    script(c, {"CCullZones::CamNoRain()->1"},
           {"rand()", "FxSystem_c::AddParticle"},
           "w87 rain cam gate", [&](int side) {
               g_pre.camNoRainQ.set({1});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"FindPlayerPed(-1)->PLAYERPED"},
           {"rand()", "FxSystem_c::AddParticle"},
           "w87 rain player gate", [&](int side) {
               Fixture& F = g_fix[side];
               F.playerPed[0x4B] = 1;
               g_pre.camNoRainQ.set({0});
               g_pre.playerNoRainQ.set({0});
               g_pre.findPedQ.set({1, 1});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"state rain=1.00000"},
           {"rand()", "FxSystem_c::AddParticle"},
           "w87 rain kamera tinggi gate", [&](int side) {
               Fixture& F = g_fix[side];
               F.rain = 1.0f;
               wr<float>(F.camera, 0x10, 1000.0f);
               g_pre.camNoRainQ.set({0});
               g_pre.playerNoRainQ.set({0});
               g_pre.findPedQ.set({0});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"CVehicle::CarHasRoof(VEHICLE)->1"},
           {"rand()", "FxSystem_c::AddParticle"},
           "w87 rain roof gate", [&](int side) {
               g_pre.camNoRainQ.set({0});
               g_pre.playerNoRainQ.set({0});
               g_pre.findPedQ.set({0});
               g_pre.lookingQ.set({1});
               g_pre.findVehQ.set({1});
               g_pre.carRoofQ.set({1});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"state rain=0.00000 wind=0.00000 timer=500"},
           {"FxSystem_c::AddParticle", "CRGBA::CRGBA"},
           "w87 rain kering diam", [&](int side) {
               g_pre.camNoRainQ.set({0});
               g_pre.playerNoRainQ.set({0});
               g_pre.findPedQ.set({0});
               g_pre.lookingQ.set({0});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"CWorld::ProcessVerticalLine(",
               "FxSystem_c::AddParticle(FXSYSB,",
               "FxSystem_c::AddParticle(FXSYSA,",
               "timer=800"},
           {":EMPTY"},
           "w87 rain penuh splash", [&](int side) {
               Fixture& F = g_fix[side];
               F.rain = 1.0f;
               g_pre.camNoRainQ.set({0, 0});
               g_pre.playerNoRainQ.set({0});
               g_pre.findPedQ.set({0});
               g_pre.lookingQ.set({0});
               g_pre.vertLineQ.set({1, 1, 1, 1, 1});
               std::vector<long long> rands;
               for (int i = 0; i < 5; ++i) {
                   rands.push_back(1 << 30); // dist rand01
                   rands.push_back(2);       // angle genap
                   for (int j = 0; j < 17 * 3; ++j)
                       rands.push_back(1 << 30);
               }
               rands.push_back(3); // rand()%3==0 splash
               rands.push_back(1 << 30);
               rands.push_back(1 << 30);
               rands.push_back(1 << 30);
               g_pre.randQ.set(rands);
               f.rain[side]();
               dumpRain();
           });
    script(c, {"timer=799"},
           {"FxSystem_c::AddParticle", ":EMPTY"},
           "w87 rain sesudah hujan timer turun", [&](int side) {
               Fixture& F = g_fix[side];
               F.rain = 0.0f;
               F.streamTimer = 800;
               g_pre.camNoRainQ.set({0, 0});
               g_pre.playerNoRainQ.set({0});
               g_pre.findPedQ.set({0});
               g_pre.lookingQ.set({0});
               g_pre.randQ.set({4}); // rand()%3!=0
               f.rain[side]();
               dumpRain();
           });
    script(c, {"FxSystem_c::AddParticle(FXSYSA,",
               "timer=798"},
           {":EMPTY"},
           "w87 rain sandstorm angin", [&](int side) {
               Fixture& F = g_fix[side];
               F.rain = 0.05f;
               F.wind = 2.0f;
               F.streamTimer = 799;
               g_pre.camNoRainQ.set({0, 0});
               g_pre.playerNoRainQ.set({0, 0});
               g_pre.findPedQ.set({0});
               g_pre.lookingQ.set({0});
               // AddSandStormParticles internal: setting=1
               // melewati gate pertama, rand%3==0, lalu
               // addSplashParticle 3 rand01.
               g_pre.randQ.set({3, 1 << 30, 1 << 30, 1 << 30});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"CWorld::ProcessVerticalLine(",
               "FxSystem_c::AddParticle(FXSYSB,"},
           {":EMPTY", "FxSystem_c::AddParticle(FXSYSA,"},
           "w87 rain vertical gagal sebagian", [&](int side) {
               Fixture& F = g_fix[side];
               F.rain = 0.4f;
               F.wind = 0.0f;
               F.streamTimer = 798;
               g_pre.camNoRainQ.set({0, 0});
               g_pre.playerNoRainQ.set({0});
               g_pre.findPedQ.set({0});
               g_pre.lookingQ.set({0});
               g_pre.vertLineQ.set({0, 1});
               std::vector<long long> rands;
               // i=0: dist + r ganjil + angle rand, vert gagal.
               rands.push_back(1 << 30);
               rands.push_back(3);
               rands.push_back(128);
               // i=1: dist + r genap, inner 15 x 3 rand.
               rands.push_back(1 << 30);
               rands.push_back(2);
               for (int j = 0; j < 15 * 3; ++j)
                   rands.push_back(1 << 30);
               rands.push_back(4); // tanpa splash akhir
               g_pre.randQ.set(rands);
               f.rain[side]();
               dumpRain();
           });
}

DT_TEST(wave87, w87_pools_down, "_ZN6CPools8ShutDownEv") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pools)) return;
    auto seedPool = [](int idx, int32_t size, uint8_t owns,
                       void* storage, void* flags) {
        Fixture& F = g_fix[g_side];
        unsigned char* p = F.pools + idx * 0x20;
        std::memset(p, 0xA5, 0x20);
        wr<void*>(p, 0x00, storage);
        wr<void*>(p, 0x08, flags);
        wr<int32_t>(p, 0x10, size);
        wr<int32_t>(p, 0x14, 7);
        p[0x18] = owns;
        F.poolPtrs[idx] = p;
    };
    script(c, {"state pools=null,null"}, {"operator delete"},
           "w87 pools semua null", [&](int side) {
               f.pools[side]();
               dumpPools();
           });
    script(c, {"operator delete[](FLAGSB)",
               "operator delete[](STORAGEA)",
               "operator delete[](FLAGSA)",
               "operator delete(POOLS)",
               "operator delete(POOLS+0x60)"},
           {"operator delete[](STORAGEB)"},
           "w87 pools campuran", [&](int side) {
               Fixture& F = g_fix[side];
               // size 0: array tidak dibebaskan, pointer tetap.
               seedPool(0, 0, 1, F.storageA, F.flagsA);
               // owns 0: array tidak dibebaskan, dinolkan.
               seedPool(1, 5, 0, F.storageB, F.flagsB);
               // storage null: hanya flags dibebaskan.
               seedPool(2, 3, 1, nullptr, F.flagsB);
               // normal: kedua array dibebaskan.
               seedPool(3, 2, 1, F.storageA, F.flagsA);
               f.pools[side]();
               dumpPools();
           });
    script(c, {"operator delete(POOLS+0x200)"}, {":EMPTY"},
           "w87 pools 17 penuh", [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 17; ++i)
                   seedPool(i, 1, 1, F.storageA, F.flagsA);
               f.pools[side]();
               dumpPools();
           });
}

DT_TEST(wave87, w87_surf_load,
        "_ZN14SurfaceInfos_c16LoadSurfaceInfosEv") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_surf)) return;
    script(c, {"CFileMgr::OpenFile(\"data\\\\surfinfo.dat\",\"r\")",
               "CFileMgr::CloseFile(4660)"},
           {"GetSurfaceIdFromName"},
           "w87 surf file kosong", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lineQ.set({-1});
               f.surf[side](F.surfThis);
               dumpSurf(0);
           });
    script(c, {"SurfaceInfos_c::GetSurfaceIdFromName(SURFTHIS,"
               "\"ROAD1\")->5",
               "state surf5 tyre=12 wet=50"},
           {},
           "w87 surf baris penuh", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {
                   "; komentar",
                   "",
                   "ROAD1 ROAD 1.25 0.5 SANDY SPARKS "
                   "1 0 1 0 1 0 1 0 1 0 1 2 3 1 0 1 0 1 0 1 0 "
                   "1 0 1 0 1 0 1 1 0 1 SAND"};
               g_pre.lineQ.set({0, 1, 2, -1});
               g_pre.surfaceIdQ.set({5});
               f.surf[side](F.surfThis);
               dumpSurf(5);
           });
    script(c, {"state surf0 tyre=-5 wet=-25"},
           {},
           "w87 surf token asing", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {
                   "XXX1 XXXX -0.5 -0.25 XXXX XXXX "
                   "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 "
                   "0 0 0 0 0 0 0 0 0 0 0 0 0 XXXX"};
               g_pre.lineQ.set({0, -1});
               g_pre.surfaceIdQ.set({0});
               f.surf[side](F.surfThis);
               dumpSurf(0);
           });
    script(c, {"state surf5 tyre=20 wet=100"},
           {},
           "w87 surf overwrite id sama", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {
                   "A1 RUBBER 1.0 1.0 DEFAULT NONE "
                   "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 "
                   "0 0 0 0 0 0 0 0 0 0 0 0 0 NONE",
                   "A1 WET 2.0 1.0 MUDDY SPARKS "
                   "1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 "
                   "1 1 1 1 1 1 1 1 1 1 DUST"};
               g_pre.lineQ.set({0, 1, -1});
               g_pre.surfaceIdQ.set({5, 5});
               f.surf[side](F.surfThis);
               dumpSurf(5);
           });
}

DT_TEST(wave87, w87_birds_render, "_ZN6CBirds6RenderEv") {
    using namespace wave87;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_birds)) return;
    script(c, {"state indices=9 vertices=9"},
           {"CalcScreenCoors", "RwRenderStateSet"},
           "w87 birds num0", [&](int side) {
               Fixture& F = g_fix[side];
               F.numBirds = 0;
               seedBird(0, {0.0f, 0.0f, 0.0f}, 0.0f, 1000, 1.0f,
                        40.0f, 1);
               f.birds[side]();
               dumpBirdsRender();
           });
    script(c, {"state indices=0 vertices=0"},
           {"CalcScreenCoors", "RwRenderStateSet"},
           "w87 birds tak aktif", [&](int side) {
               Fixture& F = g_fix[side];
               F.numBirds = 2;
               f.birds[side]();
               dumpBirdsRender();
           });
    script(c, {"CSprite::CalcScreenCoors(",
               "state indices=0 vertices=0"},
           {"RwRenderStateSet", "RenderOutGeometryBuffer"},
           "w87 birds activity calc gate", [&](int side) {
               Fixture& F = g_fix[side];
               F.numBirds = 2;
               seedBird(0, {1.0f, 2.0f, 3.0f}, 0.0f, 1000, 1.0f,
                        40.0f, 3);
               seedBird(1, {4.0f, 5.0f, 6.0f}, 0.0f, 1000, 1.0f,
                        40.0f, 1);
               g_pre.calcScreenQ.set({1, 0});
               f.birds[side]();
               dumpBirdsRender();
           });
    script(c, {"RwRenderStateSet(10,imm5)",
               "RwRenderStateSet(1,RASTER)",
               "CBrightLights::RenderOutGeometryBuffer()",
               "state indices=60 vertices=16"},
           {},
           "w87 birds satu dekat", [&](int side) {
               Fixture& F = g_fix[side];
               F.numBirds = 1;
               F.timerMs = 10000;
               seedBird(0, {0.0f, 0.0f, 10.0f}, 0.5f, 1000, 2.0f,
                        40.0f, 1);
               g_pre.calcScreenQ.set({1});
               f.birds[side]();
               dumpBirdsRender();
           });
    script(c, {"state indices=120 vertices=32",
               "RwRenderStateSet(14,null)"},
           {},
           "w87 birds dua fade akumulasi", [&](int side) {
               Fixture& F = g_fix[side];
               F.numBirds = 2;
               F.timerMs = 12345;
               // Jauh dari kamera (0,0,10): alpha memudar.
               seedBird(0, {30.0f, 0.0f, 10.0f}, 0.0f, 800, 1.0f,
                        40.0f, 2);
               seedBird(1, {0.0f, 0.0f, 10.0f}, 1.0f, 600, 0.5f,
                        40.0f, 1);
               g_pre.calcScreenQ.set({1, 1});
               f.birds[side]();
               dumpBirdsRender();
           });
}
