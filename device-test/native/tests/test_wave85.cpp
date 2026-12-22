// Differential A/B wave 85: upgrade parsial gelombang 55 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 8352 byte:
// CAECollisionAudioEntity::PlayLoopingCollisionSound,
// CWaterCannon::PushPeds,
// WaterCreatureManager_c::Update,
// CPlayerCrossHair::Render,
// CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker,
// CAECollisionAudioEntity::ReportCollision,
// CEventKnockOffBike::SetPedSafePosition,
// CBirds::Update).
// HEAD 333284e (wave84), verified 12.636/18.265.
// Ukuran: 980+988+1000+1040+1060+1084+1092+1108 = 8352.
//
// Asal parsial: kandidat wave84 sesudah cluster 7264.
// Alasan parsialnya sama: bank suara + tabel surface/
// collision hidup (PlayLooping/ReportCollision), pool ped
// + event group + sistem fx hidup (PushPeds), ped pemain
// + kamera + pool/list creature hidup (WaterMgr Update),
// tekstur corona + RsGlobal + riwayat trail statik hidup
// (CrossHair Render), singleton decision + file .ped/.grp
// hidup (LoadDefaultDecisionMaker), kendaraan/ped/matriks
// + LOS dunia hidup (SetPedSafePosition), dan kamera +
// jam/cuaca + tabel burung hidup (Birds Update). Semua
// alasan itu gugur dengan perekam GOT pola wave37-84: 48
// sink wajib diganti perekam preset/queue/model lewat
// slot GOT di kedua DSO (kandidat nama mangled ledger +
// awalan "rev_" untuk sisi rev; ctor C1/C2 dan dtor D1/D2
// dicoba dua-duanya sebagai kandidat nama yang sama;
// semua slot yang ditemukan dipatch) dan 27 global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi (AEAudioHardware/AESoundManager basis,
// g_surfaceInfos, gCollisionLookup,
// m_pAudioEventVolumes variabel pointer + tabel int8,
// CTimer::m_snTimeInMilliseconds/ms_fTimeStep/
// m_FrameCounter, MI_BASKETBALL/PUNCHBAG/GRASSHOUSE/
// IMY_GRAY_CRATE, CPools::ms_pPedPool variabel pointer,
// g_fx, TheCamera, ms_waterCreatureInfos,
// g_waterCreatureMan, CObject::nNoTempObjects,
// gpCoronaTexture, RsGlobal,
// CDecisionMakerTypes::m_pPedDecisionTypes variabel
// pointer, CWorld::pIgnoreEntity variabel pointer,
// CBirds::aBirds/NumberOfBirds, CGame::currArea,
// CClock::ms_nGameClockHours, CWeather::WeatherRegion).
// Setup per case hanya mematch sink/global mask case itu,
// jadi slot yang hilang hanya menggagalkan case terkait.
// Klaim tetap hanya simbol yang dipanggil literal pada
// cabang pembentuk badannya.
//
// Pengecualian storage: riwayat trail CrossHair
// (OldTargetX/OldTargetY/OldTime) adalah statik TU tanpa
// nama global yang bisa dialihkan; ia di-prime 5 panggilan
// Render dengan Target/jam fabrikasi sebelum panggilan
// terukur dan log priming dibuang per sisi, jadi kelima
// entri riwayat yang teramati lewat sprite adalah nilai
// fabrikasi yang sama di kedua sisi. Baris OldTime[2]
// quirk (baca satu baris lewat deklarasi) hanya menggeser
// nilai yang tidak pernah dibaca balik (Scale memakai
// [idx][0] dari timer), jadi beda .bss tetangga orig vs
// baris ketiga rev tidak teramati lewat Render dan tidak
// diklaim. Panggilan internal murni/tak-diklaim TIDAK
// dipatch: PlayOneShotCollisionSound/
// PlayLoopingCollisionSound/GetCollisionSoundStatus/
// UpdateLoopingCollisionSound/ChooseCollisionSoundID/
// AddCollisionSoundIDToHistory/AddCollisionSoundToList
// di seberang ReportCollision (badannya jalan, teramati
// lewat perekam bank/surface/Initialise/RequestNewSound/
// SetPosition + list/history fabrikasi; scan 301 entri
// AddToList dijaga entri guard sesudah list 300),
// AddCollisionSoundToList di seberang PlayLooping,
// GetRandomWaterCreatureId/CanAddWaterCreatureAtPos di
// seberang WaterMgr Update (teramati lewat perekam rand
// + list/info fabrikasi), LoadDecisionMaker dua overload/
// UnloadDecisionMaker di seberang LoadDefault (teramati
// lewat perekam CFileMgr/CDecision/Add/RemoveDecision-
// Maker; parser sscanf asli jalan atas baris fabrikasi),
// dan CreateNumberOfBirds di seberang Birds Update
// (teramati lewat perekam rand/LOS + aBirds fabrikasi).
// Sebaliknya delete m_pObject di DestroyCreature adalah
// virtual slot 1: objek fabrikasi menulis vptr yang SEMUA
// slotnya perekam berbeda nomor, jadi slot yang beda
// antara orig/rev menggagalkan log; slot virtual 14 ped
// SetPedSafePosition diperlakukan sama (queue bool hanya
// di slot 14). CAESound lokal PlayLooping/PlayOneShot dan
// CEventHitByWaterCannon lokal PushPeds: ctor/dtor
// eksplisit dipatch sebagai sink GOT dan tercatat di tiap
// jalur. Libc sin/cos/atan2/sqrt/log10/floor/sscanf yang
// sama di kedua sisi jalan apa adanya; rand() DIGANTI
// perekam queue lewat slot GOT "rand" kedua DSO agar
// urutan/nilai acak persis sama. Tidak ada bank/pool/
// ped/kamera/file/teks/dunia hidup: semua yang disentuh
// badan adalah log perekam + storage fabrikasi (entitas
// collision history +0x90/active +0x218/list +0x220
// stride 0x20, entitas type +0x5A/model +0x32/moveSpeed
// +0x68/turnSpeed +0x74/vehicleType +0x738, cannon
// aPoints +0x0C/aSpeed +0x18C/aPointsUsed +0x30C stride
// 0xC, pool ped storage/flags/size +0x00/+0x08/+0x10,
// ped stride pool 0x9C8 flags +0x28/mat +0x18/pos
// +0x08/moveSpeed +0x68/intelligence +0x538 eventGroup
// +0xC8/pedFlags +0x584, manager items 0x48 stride/
// pool +0x2400/list +0x2418/lastUpdate +0x2430, creature
// m_pObject +0x10/m_id +0x18/m_delete +0x19/m_pLeader
// +0x28, info creature stride 0x30 minNum +0x08/maxNum
// +0x09/minSpacing +0x10, kamera m_pMat +0x18/transform
// +0x08/DistanceToWater +0xE8/cameraMatrix +0x970,
// playerData m_waterCoverPerc +0xAA di ped +0x540,
// crosshair bActivated +0x00/TargetX +0x04/TargetY
// +0x08, types 0xF1C0 eventIndices +0xC034/defaults
// +0xC1B4/+0xCB50/+0xD4EC/+0xDE88/+0xE824 stride maker
// 0x99C/decision 0x3C, event m_pDraggingPed +0x38/
// m_bWasDriver +0x41 bit0/m_eWeaponUsed +0x42/
// m_nExitDoor +0x43/m_pVehicle +0x48, kendaraan type
// +0x734/field +0x838/+0x7A8, ped heading +0x6C4/+0x6C8/
// ref +0x180/+0x6D8/field +0x6AC, burung stride 0x44
// Coors +0x00/Speed +0x0C/DesiredSpeed +0x18/Orientation
// +0x24/StartMovementTime +0x28/Range +0x34/Activity
// +0x38/bActive +0x3F/bCircle +0x40). Semantik perekam
// yang memutasi dinyatakan eksplisit: Initialise menulis
// field CAESound dari argumennya (RequestNewSound
// membaca field itu), List_c Add/Remove/RemoveHead/
// GetNumItems adalah model persis badan FxList (head
// insertion, unlink tanpa cek membership, RemoveHead
// tail basi), LoadEventIndices menulis eventIndices[i]=
// i%41, CDecision::SetDefault/Set menulis tasks/probs/
// bools fabrikasi dari argumennya dan From menyalin
// 0x3C byte, CFileMgr OpenFile/ReadLine adalah model
// file baris fabrikasi (handle queue, baris queue,
// indeks reset tiap open sukses), operator new decision
// mengembalikan arena types fabrikasi dan ctor-nya
// menolkan arena itu, CMatrix::SetRotateZOnly menulis
// matriks rotasi Z, LimitRadianAngle membungkus ke
// [-pi,pi], GetWaterDepth/GetWaterLevelNoWaves menulis
// nilai preset, perekam lain hanya mencatat/
// mengembalikan queue preset. Perilaku di seberang sink
// (bank/pool/file/LOS/teks sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: surface collision di luar
// tabel lookup 195 (indeks tak tercek), id creature di
// luar 0..6, PlayerIndex CrossHair di luar 0..1
// (riwayat statik tak tercek), eventId decision di luar
// eventIndices fabrikasi, dan matriks kendaraan null
// SetPedSafePosition (deref +0x28 sebelum cek null,
// cabang heading inline mati).
//
// Ditolak: seluruh daftar hindari wave39-84 tetap
// (CCheat, NVEvent, RwIm2D/CFont sebagai klaim, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL sebagai
// klaim, NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/Shader,
// CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding,
// RwRenderState sebagai klaim, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx sebagai klaim,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel sebagai klaim, Grass, CarPlate, CFileLoader
// sebagai klaim, CAEAudioHardware sebagai klaim, p2core,
// ProcObjects, MP3Bank, AEStream sebagai klaim,
// ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/
// Group, CPlayerInfo, Fire/Projectile/Coronas sebagai
// klaim/InteriorOffice, Events/Main/Entity/Renderer/
// World sebagai klaim selain CEventKnockOffBike::
// SetPedSafePosition yang dinilai di sini, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested
// Init/Fx Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/
// Models/Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// gate/skeleton kecil yang sudah ditolak wave61-84 di
// header file-file itu). Pembanding termurah dinilai
// ulang dari ledger sesudah wave84: cluster ini 8/8352
// adalah 8 simbol jujur terkecil berikutnya; yang
// setara/lebih kecil di antara anggotanya ditolak
// satu-satu: CCarCtrl/RtPNG/MP3Bank/CCamera/jpeg/
// CWeapon 928-932, ColStore/global-ctor/deflate/
// CAEVehicleAudioEntity 936-940, TextureDatabase/
// CFileLoader/Shopping/png_image/mpg123 944-956,
// im3dpipe/CCollision/PlantMgr 960-968, WaterLevel/
// CWeapon 980, RtBMP/CIplStore/CWeapon 984, CCarCtrl
// 988, WaterLevel/C3dMarkers 992, Grass/Fire 1000,
// CCheat/CAEVehicleAudioEntity/PostEffects 1004, Radio/
// CAEVehicleAudioEntity/CAEAudioHardware/CRenderer
// 1008-1016, CStreaming/CObject 1020, Coronas 1028,
// OpenGL/Idle/Roadsign 1036, thread/CStreaming 1044,
// OS_FileOpen 1048, CAEVehicleAudioEntity/CCamera/
// CWeapon 1056, OpenAL 1072-1076, CCam/CRenderer 1080,
// ProcObjects 1084, NewTileRendererCB 1092,
// CAEVehicleAudioEntity/CWorld 1100, CEventHandler/
// jpeg 1104. Berikutnya sesudah cluster ini untuk
// dinilai kejujurannya: CWanted::Update 1116,
// EmuShader::AssignShader 1120 (hindari),
// CCarCtrl::UpdateCarOnRails 1120, CEventHandler::
// ComputeShotFiredResponse 1124, CCarCtrl::
// CreateConvoy 1128, CClouds::MovingFogRender 1132
// (hindari), CAEStreamingChannel::Service 1136,
// send_tree 1152 (hindari), CStreaming::RemoveModel
// 1156 (hindari), cBuoyancy::AddSplashParticles 1160.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.570 baris / 1.546 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.562 baris / 1.538 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w85_looping_play  CAECollisionAudioEntity::
//                     PlayLoopingCollisionSound 0x46E9E4
//   w85_push_peds     CWaterCannon::PushPeds 0x6EF6AC
//   w85_water_update  WaterCreatureManager_c::Update
//                     0x6B8098
//   w85_crosshair     CPlayerCrossHair::Render 0x4F0CBC
//   w85_load_default  CDecisionMakerTypesFileLoader::
//                     LoadDefaultDecisionMaker 0x560780
//   w85_report_coll   CAECollisionAudioEntity::
//                     ReportCollision 0x46DF34
//   w85_safe_position CEventKnockOffBike::
//                     SetPedSafePosition 0x449058
//   w85_birds_update  CBirds::Update 0x6C13F0
//
// Cakupan cabang:
// - PlayLooping: grass short-circuit volume -100,
//   63/63 speed selisih + cap level + flag, 63/62 tak
//   terhitung water, metal request null/list terisi.
// - PushPeds: pool kosong, hit titik pertama + nudge
//   tanda cocok, mat null hit titik kedua + nudge
//   overshoot ditolak, slot bebas/collision mati.
// - WaterMgr: cover rendah + destroy creature, jeda
//   waktu belum cukup, spawn sukses leader+follower,
//   sphere visible, depth dangkal/CanAdd gagal, Init
//   gagal kembali ke pool.
// - CrossHair: tak aktif, pemain 0 hijau riwayat
//   priming, pemain 1 biru/pink warna separuh.
// - LoadDefault: semua file hilang, file pertama
//   terparse dua decision, singleton null dialokasi.
// - Report: bank mati, factor/active gate, a=1
//   oneshot model khusus, status 2 update looping,
//   b=1 looping, status 1 looping, friction 67 oneshot.
// - SetPedSafe: tipe 9 driver shift + ref cleanup,
//   weapon 49 naik 0.5, naik 0.6 sukses, semua gagal
//   PositionOut sukses/gagal, mat ped null.
// - Birds: gate area tertutup cull+move circle, spawn
//   seagull, vulture clamp, pigeon terhalang air,
//   gate jam/frame tertutup.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-48 sink wajib + 27 global di
// kedua DSO, nama slot rev-nya, statik riwayat CrossHair,
// dan slot virtual ped/objek belum terverifikasi tanpa
// run. Integrator: regen cases.inc/ledger.inc lewat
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

namespace wave85 {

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
std::string esc(const char* s) {
    std::string r;
    for (const unsigned char* p =
             reinterpret_cast<const unsigned char*>(s);
         *p; ++p) {
        if (*p == '\n') r += "\\n";
        else if (*p == '\r') r += "\\r";
        else if (*p == '\t') r += "\\t";
        else if (*p == '\\') r += "\\\\";
        else if (*p >= 0x20 && *p < 0x7F) r += (char)*p;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", *p);
            r += buf;
        }
    }
    return r;
}

struct Fixture {
    // Collision audio.
    alignas(16) unsigned char collEnt[0x27C0];
    alignas(16) unsigned char entA[0x800];
    alignas(16) unsigned char entB[0x800];
    alignas(16) unsigned char entMatA[0x40];
    alignas(16) unsigned char entMatB[0x40];
    alignas(16) unsigned char soundObj[0x80];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char surfaceInfos[0x40];
    int32_t lookup[195][4];
    void* eventVolPtr;
    int8_t eventVols[256];
    int16_t mi[4];
    uint32_t timerMs;
    // PushPeds.
    alignas(16) unsigned char cannon[0x3F8];
    alignas(16) unsigned char pedPool[0x40];
    void* pedPoolPtr;
    alignas(16) unsigned char pedStorage[4 * 0x9C8];
    uint8_t pedFlags[16];
    alignas(16) unsigned char intelligence[0x200];
    alignas(16) unsigned char fxStorage[0x80];
    alignas(16) unsigned char fxSys[0x40];
    float timeStep;
    // WaterCreatureManager.
    alignas(16) unsigned char manager[0x2438];
    alignas(16) unsigned char camera[0xA00];
    alignas(16) unsigned char camMat[0x40];
    alignas(16) unsigned char playerPed[0x600];
    alignas(16) unsigned char playerData[0xC0];
    alignas(16) unsigned char infos[7 * 0x30];
    uint16_t modelIndex[7];
    uint16_t noTemp;
    alignas(16) unsigned char objectObj[0x1F8];
    alignas(16) unsigned char objectMat[0x40];
    // CrossHair.
    alignas(16) unsigned char crossHair[0x10];
    void* coronaTex[10];
    alignas(16) unsigned char coronaTexture[0x40];
    alignas(16) unsigned char raster[0x40];
    alignas(16) unsigned char rsGlobal[0x20];
    // Decision.
    alignas(16) unsigned char types[0xF1C0];
    void* typesPtr;
    // SetPedSafePosition.
    alignas(16) unsigned char event[0x50];
    alignas(16) unsigned char vehicle[0x900];
    alignas(16) unsigned char vehMat[0x40];
    alignas(16) unsigned char pedMat[0x40];
    void* ignorePtr;
    alignas(16) unsigned char refObj[0x40];
    // Birds.
    alignas(16) unsigned char birds[6 * 0x44];
    int32_t numBirds;
    int32_t currArea;
    uint8_t clockHours;
    uint32_t frameCounter;
    int16_t weatherRegion;
    alignas(16) unsigned char other[0x80];
    alignas(16) unsigned char other2[0x80];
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
        {F.collEnt, sizeof F.collEnt, "COLLENT"},
        {F.entA, sizeof F.entA, "ENTA"},
        {F.entB, sizeof F.entB, "ENTB"},
        {F.entMatA, sizeof F.entMatA, "ENTMATA"},
        {F.entMatB, sizeof F.entMatB, "ENTMATB"},
        {F.soundObj, sizeof F.soundObj, "SOUNDOBJ"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.surfaceInfos, sizeof F.surfaceInfos, "SURFACEINFOS"},
        {reinterpret_cast<const unsigned char*>(F.lookup),
         sizeof F.lookup, "LOOKUP"},
        {reinterpret_cast<const unsigned char*>(F.eventVols),
         sizeof F.eventVols, "EVENTVOLS"},
        {F.cannon, sizeof F.cannon, "CANNON"},
        {F.pedPool, sizeof F.pedPool, "PEDPOOL"},
        {F.pedStorage, sizeof F.pedStorage, "PEDSTORAGE"},
        {F.intelligence, sizeof F.intelligence, "INTEL"},
        {F.fxStorage, sizeof F.fxStorage, "FX"},
        {F.fxSys, sizeof F.fxSys, "FXSYS"},
        {F.manager, sizeof F.manager, "MANAGER"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.camMat, sizeof F.camMat, "CAMMAT"},
        {F.playerPed, sizeof F.playerPed, "PLAYERPED"},
        {F.playerData, sizeof F.playerData, "PLAYERDATA"},
        {F.infos, sizeof F.infos, "INFOS"},
        {F.objectObj, sizeof F.objectObj, "OBJECT"},
        {F.objectMat, sizeof F.objectMat, "OBJECTMAT"},
        {F.crossHair, sizeof F.crossHair, "CROSSHAIR"},
        {F.coronaTexture, sizeof F.coronaTexture, "CORONATEX"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.rsGlobal, sizeof F.rsGlobal, "RSGLOBAL"},
        {F.types, sizeof F.types, "TYPES"},
        {F.event, sizeof F.event, "EVENT"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.vehMat, sizeof F.vehMat, "VEHMAT"},
        {F.pedMat, sizeof F.pedMat, "PEDMAT"},
        {F.refObj, sizeof F.refObj, "REFOBJ"},
        {F.birds, sizeof F.birds, "BIRDS"},
        {F.other, sizeof F.other, "OTHER"},
        {F.other2, sizeof F.other2, "OTHER2"},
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
    Queue bankQ;
    Queue requestQ;
    Queue randomQ;
    Queue randQ;
    Queue frictionQ;
    Queue sphereQ;
    Queue depthQ;
    Queue initQ;
    Queue losQ;
    Queue posOkQ;
    Queue outCollQ;
    Queue openQ;
    Queue addMakerQ;
    Queue waterLevelQ;
    float depthVal = 6.0f;
    float levelVal = 2.0f;
    float waterZVal = 0.0f;
    std::vector<std::string> fileLines;
    size_t lineIdx = 0;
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
// Collision audio bersama.
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankQ, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
// Model Initialise: menulis field CAESound dari argumennya.
void rec_SoundInit(void* self, int16_t bank, int16_t sound,
                   void* entity, Vec3 pos, float volume,
                   float rollOff, float frequency, float doppler,
                   uint8_t frameDelay, uint16_t environment,
                   float freqVar, int16_t playTime) {
    out("CAESound::Initialise(" + tagStack(self) +
        ",bank=" + num(bank) + ",sound=" + num(sound) +
        ",ent=" + tagPtr(entity) + ",pos=" + vnum3(pos) +
        ",vol=" + fnum(volume) + ",roll=" + fnum(rollOff) +
        ",freq=" + fnum(frequency) + ",dopp=" + fnum(doppler) +
        ",delay=" + unum(frameDelay) +
        ",env=" + unum(environment) + ",var=" + fnum(freqVar) +
        ",play=" + num(playTime) + ")");
    wr<int16_t>(self, 0x00, bank);
    wr<int16_t>(self, 0x02, sound);
    wr<void*>(self, 0x08, entity);
    wr<void*>(self, 0x10, nullptr);
    wr<int32_t>(self, 0x18, -1);
    wr<float>(self, 0x1C, -1.0f);
    wr<float>(self, 0x20, volume);
    wr<float>(self, 0x24, rollOff);
    wr<float>(self, 0x28, frequency);
    wr<float>(self, 0x2C, freqVar);
    wr<float>(self, 0x30, pos.x);
    wr<float>(self, 0x34, pos.y);
    wr<float>(self, 0x38, pos.z);
    wr<float>(self, 0x5C, doppler);
    wr<uint8_t>(self, 0x60, frameDelay);
    wr<uint16_t>(self, 0x62, environment);
    wr<int16_t>(self, 0x68, playTime);
}
void rec_SoundDtor(void* self) {
    out("CAESound::~CAESound(" + tagStack(self) + ")");
}
void* rec_RequestSound(void* mgr, void* sound) {
    std::string mark;
    long long ok = qnext(g_pre.requestQ, 1, mark);
    void* ret = ok ? sound : nullptr;
    out("CAESoundManager::RequestNewSound(" + tagPtr(mgr) +
        "," + tagStack(sound) +
        ",bank=" + num(rd<int16_t>(sound, 0x00)) +
        ",sound=" + num(rd<int16_t>(sound, 0x02)) +
        ",ent=" + tagPtr(rd<void*>(sound, 0x08)) +
        ",phys=" + tagPtr(rd<void*>(sound, 0x10)) +
        ",vol=" + fnum(rd<float>(sound, 0x20)) +
        ",freq=" + fnum(rd<float>(sound, 0x28)) + ",pos=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const unsigned char*>(sound) + 0x30)) +
        ",env=" + unum(rd<uint16_t>(sound, 0x62)) + ")->" +
        tagStack(ret) + mark);
    return ret;
}
void rec_SoundSetPosition(void* self, Vec3 pos) {
    out("CAESound::SetPosition(" + tagPtr(self) + "," +
        vnum3(pos) + ",vol=" + fnum(rd<float>(self, 0x20)) +
        ",freq=" + fnum(rd<float>(self, 0x28)) + ")");
    wr<float>(self, 0x30, pos.x);
    wr<float>(self, 0x34, pos.y);
    wr<float>(self, 0x38, pos.z);
}
int32_t rec_Random(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = qnext(g_pre.randomQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) +
        "," + num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
// Model surface fabrikasi: grass=10, water=11/62, metal=12.
uint8_t rec_IsGrass(void* self, uint32_t surface) {
    int v = surface == 10 ? 1 : 0;
    out("SurfaceInfos_c::IsAudioGrass(" + tagPtr(self) + "," +
        unum(surface) + ")->" + num(v));
    return (uint8_t)v;
}
uint8_t rec_IsWater(void* self, uint32_t surface) {
    int v = (surface == 11 || surface == 62) ? 1 : 0;
    out("SurfaceInfos_c::IsAudioWater(" + tagPtr(self) + "," +
        unum(surface) + ")->" + num(v));
    return (uint8_t)v;
}
uint8_t rec_IsMetal(void* self, uint32_t surface) {
    int v = surface == 12 ? 1 : 0;
    out("SurfaceInfos_c::IsAudioMetal(" + tagPtr(self) + "," +
        unum(surface) + ")->" + num(v));
    return (uint8_t)v;
}
int32_t rec_Friction(void* self, uint32_t surface) {
    std::string mark;
    long long v = qnext(g_pre.frictionQ, 0, mark);
    out("SurfaceInfos_c::GetFrictionEffect(" + tagPtr(self) +
        "," + unum(surface) + ")->" + num(v) + mark);
    return (int32_t)v;
}
// PushPeds.
void rec_EventCtor(void* self, const Vec3* pos,
                   const Vec3* speed) {
    out("CEventHitByWaterCannon::CEventHitByWaterCannon(" +
        tagStack(self) + "," + vnum3(*pos) + "," +
        vnum3(*speed) + ")");
    std::memset(self, 0x3C, 0x38);
    wr<float>(self, 0x10, pos->x);
    wr<float>(self, 0x14, pos->y);
    wr<float>(self, 0x18, pos->z);
    wr<float>(self, 0x1C, speed->x);
    wr<float>(self, 0x20, speed->y);
    wr<float>(self, 0x24, speed->z);
}
void rec_EventDtor(void* self) {
    out("CEventHitByWaterCannon::~CEventHitByWaterCannon(" +
        tagStack(self) + ")");
}
void rec_EventGroupAdd(void* self, void* event, bool flag) {
    out("CEventGroup::Add(" + tagPtr(self) + "," +
        tagStack(event) + ",pos=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const unsigned char*>(event) + 0x10)) +
        ",speed=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const unsigned char*>(event) + 0x1C)) +
        "," + num(flag ? 1 : 0) + ")");
}
void rec_ApplyMoveForce(void* self, Vec3 force) {
    out("CPhysical::ApplyMoveForce(" + tagPtr(self) + "," +
        vnum3(force) + ")");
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
    out("FxSystem_c::AddParticle(" + tagPtr(system) + "," +
        vnum3(*pos) + "," + vnum3(*vel) +
        ",rate=" + fnum(rate) + ",mult=" +
        vnum(reinterpret_cast<const float*>(mult)) + "," +
        fnum(reinterpret_cast<const float*>(mult)[3]) + "," +
        fnum(a) + "," + fnum(b) + "," + fnum(c) + "," +
        unum(d) + ")");
}
// WaterCreatureManager / Birds bersama.
void* rec_FindPlayerPed(int32_t player) {
    Fixture& F = g_fix[g_side];
    out("FindPlayerPed(" + num(player) + ")->PLAYERPED");
    return F.playerPed;
}
int32_t rec_Rand() {
    std::string mark;
    long long v = qnext(g_pre.randQ, 0, mark);
    out("rand()->" + num(v) + mark);
    return (int32_t)v;
}
uint8_t rec_IsSphereVisible(void* self, const Vec3* pos,
                            float radius) {
    std::string mark;
    long long v = qnext(g_pre.sphereQ, 0, mark);
    out("CCamera::IsSphereVisible(" + tagPtr(self) + "," +
        vnum3(*pos) + "," + fnum(radius) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
uint8_t rec_GetWaterDepth(const Vec3* pos, float* depth,
                          float* level, float* third) {
    std::string mark;
    long long v = qnext(g_pre.depthQ, 1, mark);
    if (v) {
        *depth = g_pre.depthVal;
        *level = g_pre.levelVal;
    }
    out("CWaterLevel::GetWaterDepth(" + vnum3(*pos) +
        ",depth=" + fnum(*depth) + ",level=" + fnum(*level) +
        ",third=" + tagPtr(third) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_CreatureInit(void* self, int32_t id, Vec3* pos,
                         void* leader, float level, float depth) {
    std::string mark;
    long long v = qnext(g_pre.initQ, 1, mark);
    out("WaterCreature_c::Init(" + tagPtr(self) +
        ",id=" + num(id) + "," + vnum3(*pos) + ",leader=" +
        tagPtr(leader) + ",level=" + fnum(level) +
        ",depth=" + fnum(depth) + ")->" + num(v) + mark);
    if (v) {
        wr<uint8_t>(self, 0x18, (uint8_t)id);
        wr<void*>(self, 0x28, leader);
    }
    return (uint8_t)v;
}
void rec_CreatureUpdate(void* self, float dt) {
    out("WaterCreature_c::Update(" + tagPtr(self) +
        ",dt=" + fnum(dt) +
        ",delete=" + unum(rd<uint8_t>(self, 0x19)) + ")");
}
// Model List_c persis FxList: head insertion, unlink tanpa
// cek membership, RemoveHead tail basi.
int32_t rec_ListAdd(void* self, void* item) {
    void* oldHead = rd<void*>(self, 0x00);
    wr<void*>(self, 0x00, item);
    wr<void*>(item, 0x00, nullptr);
    wr<void*>(item, 0x08, oldHead);
    if (oldHead) wr<void*>(oldHead, 0x00, item);
    else wr<void*>(self, 0x08, item);
    int32_t n = rd<int32_t>(self, 0x10);
    wr<int32_t>(self, 0x10, n + 1);
    out("List_c::AddItem(" + tagPtr(self) + "," + tagPtr(item) +
        ")->" + num(n));
    return n;
}
int32_t rec_ListRemove(void* self, void* item) {
    void* next = rd<void*>(item, 0x08);
    void* prev = rd<void*>(item, 0x00);
    if (next) wr<void*>(next, 0x00, prev);
    else wr<void*>(self, 0x08, prev);
    if (prev) wr<void*>(prev, 0x08, next);
    else wr<void*>(self, 0x00, next);
    int32_t n = rd<int32_t>(self, 0x10);
    wr<int32_t>(self, 0x10, n - 1);
    out("List_c::RemoveItem(" + tagPtr(self) + "," +
        tagPtr(item) + ")->" + num(n));
    return n;
}
void* rec_ListRemoveHead(void* self) {
    void* head = rd<void*>(self, 0x00);
    if (head) {
        if (head == rd<void*>(self, 0x08)) {
            wr<void*>(self, 0x08, nullptr);
            wr<void*>(self, 0x00, nullptr);
        } else {
            void* next = rd<void*>(head, 0x08);
            wr<void*>(self, 0x00, next);
            if (next) wr<void*>(next, 0x00, nullptr);
        }
        wr<int32_t>(self, 0x10, rd<int32_t>(self, 0x10) - 1);
    }
    out("List_c::RemoveHead(" + tagPtr(self) + ")->" +
        tagPtr(head));
    return head;
}
int32_t rec_ListNum(void* self) {
    int32_t n = rd<int32_t>(self, 0x10);
    out("List_c::GetNumItems(" + tagPtr(self) + ")->" + num(n));
    return n;
}
void rec_WorldRemove(void* entity) {
    out("CWorld::Remove(" + tagPtr(entity) + ")");
}
template <int N>
long rec_Virt(void* self, long arg) {
    std::string line = "Virt" + num(N) + "(" + tagPtr(self);
    if (N == 14) {
        std::string mark;
        long long v = qnext(g_pre.posOkQ, 0, mark);
        out(line + ",arg=" + num(arg & 0xFF) + ")->" + num(v) +
            mark);
        return (long)v;
    }
    out(line + ")");
    return 0;
}
alignas(8) static void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&rec_Virt<0>),
    reinterpret_cast<void*>(&rec_Virt<1>),
    reinterpret_cast<void*>(&rec_Virt<2>),
    reinterpret_cast<void*>(&rec_Virt<3>),
    reinterpret_cast<void*>(&rec_Virt<4>),
    reinterpret_cast<void*>(&rec_Virt<5>),
    reinterpret_cast<void*>(&rec_Virt<6>),
    reinterpret_cast<void*>(&rec_Virt<7>),
    reinterpret_cast<void*>(&rec_Virt<8>),
    reinterpret_cast<void*>(&rec_Virt<9>),
    reinterpret_cast<void*>(&rec_Virt<10>),
    reinterpret_cast<void*>(&rec_Virt<11>),
    reinterpret_cast<void*>(&rec_Virt<12>),
    reinterpret_cast<void*>(&rec_Virt<13>),
    reinterpret_cast<void*>(&rec_Virt<14>),
    reinterpret_cast<void*>(&rec_Virt<15>),
};
// CrossHair.
int32_t rec_RenderStateSet(int32_t state, void* value) {
    uintptr_t v = reinterpret_cast<uintptr_t>(value);
    std::string vs = v < 0x100 ? num((long long)v) : tagPtr(value);
    out("RwRenderStateSet(" + num(state) + "," + vs + ")->1");
    return 1;
}
void rec_Sprite(float x, float y, float z, float sx, float sy,
                uint8_t r, uint8_t g, uint8_t b, int16_t inten,
                float rhw, float angle, uint8_t alpha) {
    out("CSprite::RenderOneXLUSprite_Rotate_Aspect(x=" +
        fnum(x) + ",y=" + fnum(y) + ",z=" + fnum(z) +
        ",sx=" + fnum(sx) + ",sy=" + fnum(sy) +
        ",r=" + unum(r) + ",g=" + unum(g) + ",b=" + unum(b) +
        ",inten=" + num(inten) + ",rhw=" + fnum(rhw) +
        ",angle=" + fnum(angle) + ",alpha=" + unum(alpha) +
        ")");
}
// Decision.
void rec_LoadEventIndices(void* self) {
    out("CDecisionMakerTypes::LoadEventIndices(" +
        tagPtr(self) + ")");
    for (int i = 0; i < 96; ++i)
        wr<int32_t>(self, 0xC034 + i * 4, i % 41);
}
void rec_RemoveMaker(void* self, int32_t slot) {
    out("CDecisionMakerTypes::RemoveDecisionMaker(" +
        tagPtr(self) + "," + num(slot) + ")");
}
int32_t rec_AddMaker(void* self, const void* maker,
                     uint8_t type, uint8_t flag, int32_t slot) {
    std::string mark;
    long long v = qnext(g_pre.addMakerQ, 0, mark);
    out("CDecisionMakerTypes::AddDecisionMaker(" +
        tagPtr(self) + "," + tagStack(maker) +
        ",type=" + unum(type) + ",flag=" + unum(flag) +
        ",slot=" + num(slot) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_DecisionSetDefault(void* self) {
    out("CDecision::SetDefault(" + tagStack(self) + ")");
    std::memset(self, 0, 0x3C);
    for (int i = 0; i < 6; ++i)
        wr<int32_t>(self, i * 4, 700 + i);
}
void rec_DecisionSet(void* self, int32_t* tasks,
                     float (*probs)[4], int32_t (*bools)[2],
                     float (*unused)[6]) {
    std::string line = "CDecision::Set(" + tagStack(self) +
                       ",tasks=[";
    for (int i = 0; i < 6; ++i) {
        if (i) line += ",";
        line += num(tasks[i]);
    }
    line += "],prob00=" + fnum(probs[0][0]) +
            ",prob03=" + fnum(probs[0][3]) +
            ",bool00=" + num(bools[0][0]) +
            ",bool01=" + num(bools[0][1]) +
            ",unused00=" + fnum(unused[0][0]) + ")";
    out(line);
    std::memset(self, 0, 0x3C);
    for (int i = 0; i < 6; ++i) {
        wr<int32_t>(self, i * 4, tasks[i]);
        for (int j = 0; j < 4; ++j)
            wr<uint8_t>(self, 0x18 + i * 4 + j,
                        (uint8_t)(probs[i][j] * 100.0f));
        wr<uint8_t>(self, 0x30 + i * 2, (uint8_t)bools[i][0]);
        wr<uint8_t>(self, 0x30 + i * 2 + 1, (uint8_t)bools[i][1]);
    }
}
void rec_DecisionFrom(void* self, const void* src) {
    out("CDecision::From(" + tagPtr(self) + "," +
        tagStack(src) + ",task0=" + num(rd<int32_t>(src, 0)) +
        ")");
    std::memcpy(self, src, 0x3C);
}
void rec_FileSetDir(const char* dir) {
    out("CFileMgr::SetDir(\"" + esc(dir) + "\")");
}
uint64_t rec_FileOpen(const char* name, const char* mode) {
    std::string mark;
    long long v = qnext(g_pre.openQ, 0, mark);
    uint64_t handle = v ? 0x1234ull : 0;
    if (v) g_pre.lineIdx = 0;
    out("CFileMgr::OpenFile(\"" + esc(name) + "\",\"" +
        esc(mode) + "\")->" + unum(handle) + mark);
    return handle;
}
int32_t rec_FileReadLine(uint64_t file, char* buf, int32_t size) {
    int32_t ret = 0;
    std::string shown;
    if (g_pre.lineIdx < g_pre.fileLines.size()) {
        const std::string& line = g_pre.fileLines[g_pre.lineIdx++];
        std::strncpy(buf, line.c_str(), (size_t)size - 1);
        buf[size - 1] = '\0';
        ret = 1;
        shown = line;
        if (shown.size() > 40) shown = shown.substr(0, 40) + "...";
    }
    out("CFileMgr::ReadLine(" + unum(file) + ",size=" +
        num(size) + ")->" + num(ret) + ":\"" + esc(shown.c_str()) +
        "\"");
    return ret;
}
void rec_FileClose(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")");
}
void* rec_OperatorNew(unsigned long size) {
    Fixture& F = g_fix[g_side];
    out("operator new(" + unum(size) + ")->TYPES");
    return F.types;
}
void rec_TypesCtor(void* self) {
    out("CDecisionMakerTypes::CDecisionMakerTypes(" +
        tagPtr(self) + ")");
    std::memset(self, 0, 0xF1C0);
}
// SetPedSafePosition.
void rec_SetPedInCar(void* ped) {
    out("CPed::SetPedPositionInCar(" + tagPtr(ped) + ")");
}
float rec_LimitAngle(float angle) {
    const float pi = 3.1415927410125732f;
    float v = angle;
    while (v > pi) v -= 2.0f * pi;
    while (v < -pi) v += 2.0f * pi;
    out("CGeneral::LimitRadianAngle(" + fnum(angle) + ")->" +
        fnum(v));
    return v;
}
void rec_SetRotateZ(void* mat, float angle) {
    out("CMatrix::SetRotateZOnly(" + tagPtr(mat) + "," +
        fnum(angle) + ")");
    float c = std::cos(angle), s = std::sin(angle);
    wr<float>(mat, 0x00, c);
    wr<float>(mat, 0x04, s);
    wr<float>(mat, 0x08, 0.0f);
    wr<float>(mat, 0x10, -s);
    wr<float>(mat, 0x14, c);
    wr<float>(mat, 0x18, 0.0f);
    wr<float>(mat, 0x20, 0.0f);
    wr<float>(mat, 0x24, 0.0f);
    wr<float>(mat, 0x28, 1.0f);
}
uint8_t rec_LineOfSight(const Vec3* a, const Vec3* b, bool b1,
                        bool b2, bool b3, bool b4, bool b5,
                        bool b6, bool b7) {
    std::string mark;
    long long v = qnext(g_pre.losQ, 1, mark);
    out("CWorld::GetIsLineOfSightClear(" + vnum3(*a) + "," +
        vnum3(*b) + "," + num(b1) + num(b2) + num(b3) +
        num(b4) + num(b5) + num(b6) + num(b7) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_PositionOut(void* ped, int32_t door, void* vehicle,
                        bool flag) {
    std::string mark;
    long long v = qnext(g_pre.outCollQ, 1, mark);
    out("CPed::PositionPedOutOfCollision(" + tagPtr(ped) +
        ",door=" + num(door) + "," + tagPtr(vehicle) +
        ",flag=" + num(flag ? 1 : 0) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_CleanUpRef(void* self, void** ref) {
    out("CEntity::CleanUpOldReference(" + tagPtr(self) + "," +
        tagPtr(ref) + ",*ref=" + tagPtr(*ref) + ")");
}
// Birds.
uint8_t rec_WaterNoWaves(float x, float y, float z, float* outZ,
                         float* a, float* b) {
    std::string mark;
    long long v = qnext(g_pre.waterLevelQ, 0, mark);
    if (v) *outZ = g_pre.waterZVal;
    out("CWaterLevel::GetWaterLevelNoWaves(" + fnum(x) + "," +
        fnum(y) + "," + fnum(z) + ",waterZ=" + fnum(*outZ) +
        ",a=" + tagPtr(a) + ",b=" + tagPtr(b) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
// batch67: callee langsung LoadDefault/Birds yang dulu
// jalan asli (crash/asimetris) kini perekam.
void rec_UnloadMaker(int32_t slot) {
    out("CDecisionMakerTypesFileLoader::UnloadDecisionMaker(" +
        num(slot) + ")");
}
uint8_t rec_LoadMakerRef(const char* name, void* maker) {
    out("CDecisionMakerTypesFileLoader::LoadDecisionMaker(\"" +
        esc(name) + "\"," + tagStack(maker) + ")->1");
    return 1;
}
int32_t rec_LoadMakerSlot(const char* name, uint8_t type,
                          uint8_t flag, int32_t slot) {
    out("CDecisionMakerTypesFileLoader::LoadDecisionMaker(\"" +
        esc(name) + "\",type=" + unum(type) +
        ",flag=" + unum(flag) + ",slot=" + num(slot) + ")->0");
    return 0;
}
void rec_MakerCtor(void* self) {
    out("CDecisionMaker::CDecisionMaker(" + tagStack(self) + ")");
    std::memset(self, 0, 0x99C);
}
void rec_CreateBirds(Vec3 pos, Vec3 target, int32_t number,
                     int32_t type, uint8_t check) {
    out("CBirds::CreateNumberOfBirds(" + vnum3(pos) + "," +
        vnum3(target) + ",number=" + num(number) +
        ",type=" + num(type) + ",check=" + unum(check) + ")");
}

// ------------------------------------------------------------- seed
void seedEntity(unsigned char* e, unsigned char* mat, uint8_t type,
                int16_t model) {
    wr<void*>(e, 0x00, (void*)g_fakeVtable);
    wr<float>(e, 0x08, 1.0f);
    wr<float>(e, 0x0C, 2.0f);
    wr<float>(e, 0x10, 3.0f);
    wr<float>(e, 0x14, 0.25f);
    wr<void*>(e, 0x18, mat);
    wr<uint32_t>(e, 0x28, 0x1);
    wr<int16_t>(e, 0x32, model);
    wr<uint8_t>(e, 0x5A, type);
    wr<uint8_t>(e, 0x64, 0x0);
    wr<float>(e, 0x68, 0.0f);
    wr<float>(e, 0x6C, 0.0f);
    wr<float>(e, 0x70, 0.0f);
    wr<float>(e, 0x74, 0.0f);
    wr<float>(e, 0x78, 0.0f);
    wr<float>(e, 0x7C, 0.0f);
    if (mat) {
        wr<float>(mat, 0x00, 1.0f);
        wr<float>(mat, 0x14, 1.0f);
        wr<float>(mat, 0x28, 1.0f);
        wr<float>(mat, 0x30, 10.0f);
        wr<float>(mat, 0x34, 20.0f);
        wr<float>(mat, 0x38, 30.0f);
    }
}
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    // Collision audio.
    for (int i = 0; i < 195; ++i) {
        F.lookup[i][0] = i * 2;
        F.lookup[i][1] = i * 2;
        F.lookup[i][2] = 50;
        F.lookup[i][3] = 100;
        wr<int16_t>(F.collEnt, 0x90 + i * 2, -1);
    }
    wr<int32_t>(F.collEnt, 0x218, 0);
    for (int i = 0; i <= 300; ++i) {
        unsigned char* e = F.collEnt + 0x220 + i * 0x20;
        wr<uint8_t>(e, 0x1D, 195);
        wr<uint8_t>(e, 0x1E, 195);
    }
    // Entri guard sesudah list 300: scan AddToList berhenti.
    wr<void*>(F.collEnt + 0x220 + 300 * 0x20, 0x10, F.soundObj);
    F.eventVolPtr = F.eventVols;
    for (int i = 0; i < 256; ++i)
        F.eventVols[i] = (int8_t)(-5 - (i % 7));
    F.mi[0] = 1001;
    F.mi[1] = 1002;
    F.mi[2] = 1003;
    F.mi[3] = 1004;
    F.timerMs = 10000;
    seedEntity(F.entA, F.entMatA, 1, 100);
    seedEntity(F.entB, F.entMatB, 1, 101);
    wr<float>(F.soundObj, 0x20, -20.0f);
    wr<float>(F.soundObj, 0x28, 0.5f);
    // PushPeds: pool 4 slot, semua bebas (flag -1).
    F.pedPoolPtr = F.pedPool;
    wr<void*>(F.pedPool, 0x00, F.pedStorage);
    wr<void*>(F.pedPool, 0x08, F.pedFlags);
    wr<int32_t>(F.pedPool, 0x10, 4);
    for (int i = 0; i < 16; ++i) F.pedFlags[i] = 0xFF;
    wr<void*>(F.fxStorage, 0x48, F.fxSys);
    F.timeStep = 1.5f;
    // WaterCreatureManager: pool/list kosong.
    for (int i = 0; i < 7; ++i) {
        unsigned char* info = F.infos + i * 0x30;
        F.modelIndex[i] = (uint16_t)(2000 + i);
        wr<void*>(info, 0x00, &F.modelIndex[i]);
        wr<uint8_t>(info, 0x08, 1);
        wr<uint8_t>(info, 0x09, 3);
        wr<float>(info, 0x0C, 4.0f);
        wr<float>(info, 0x10, 10.0f);
        wr<float>(info, 0x14, 0.5f);
        wr<float>(info, 0x18, 3.0f);
        wr<float>(info, 0x1C, 1.0f);
        wr<float>(info, 0x20, 3.5f);
    }
    F.noTemp = 10;
    wr<float>(F.camera, 0x08, 0.0f);
    wr<float>(F.camera, 0x0C, 0.0f);
    wr<float>(F.camera, 0x10, 10.0f);
    wr<void*>(F.camera, 0x18, nullptr);
    wr<float>(F.camera, 0xE8, 100.0f);
    wr<float>(F.camera, 0x970 + 0x04, 0.0f); // matrix xy
    wr<float>(F.camera, 0x970 + 0x14, 1.0f); // matrix yy
    wr<void*>(F.playerPed, 0x540, F.playerData);
    wr<uint8_t>(F.playerData, 0xAA, 0);
    wr<void*>(F.objectObj, 0x00, (void*)g_fakeVtable);
    wr<void*>(F.objectObj, 0x18, F.objectMat);
    wr<float>(F.objectMat, 0x30, 5.0f);
    wr<float>(F.objectMat, 0x34, 6.0f);
    wr<float>(F.objectMat, 0x38, 7.0f);
    // CrossHair.
    wr<uint8_t>(F.crossHair, 0x00, 1);
    wr<float>(F.crossHair, 0x04, 0.1f);
    wr<float>(F.crossHair, 0x08, -0.2f);
    F.coronaTex[8] = F.coronaTexture;
    wr<void*>(F.coronaTexture, 0x00, F.raster);
    wr<int32_t>(F.rsGlobal, 0x08, 800);
    wr<int32_t>(F.rsGlobal, 0x0C, 600);
    // Decision: singleton sudah ada.
    F.typesPtr = F.types;
    // SetPedSafePosition.
    wr<void*>(F.event, 0x38, nullptr);
    wr<uint8_t>(F.event, 0x41, 0);
    wr<int8_t>(F.event, 0x42, 0);
    wr<int8_t>(F.event, 0x43, 2);
    wr<void*>(F.event, 0x48, F.vehicle);
    wr<void*>(F.vehicle, 0x18, F.vehMat);
    wr<int32_t>(F.vehicle, 0x734, 5);
    wr<float>(F.vehMat, 0x00, 1.0f);
    wr<float>(F.vehMat, 0x14, 1.0f);
    wr<float>(F.vehMat, 0x28, 1.0f);
    wr<float>(F.vehMat, 0x30, 100.0f);
    wr<float>(F.vehMat, 0x34, 200.0f);
    wr<float>(F.vehMat, 0x38, 10.0f);
    // Ped = entA, matriks pedMat.
    wr<void*>(F.entA, 0x18, F.pedMat);
    wr<float>(F.pedMat, 0x00, 1.0f);
    wr<float>(F.pedMat, 0x14, 1.0f);
    wr<float>(F.pedMat, 0x28, 1.0f);
    wr<float>(F.pedMat, 0x30, 101.0f);
    wr<float>(F.pedMat, 0x34, 200.0f);
    wr<float>(F.pedMat, 0x38, 10.0f);
    wr<float>(F.entA, 0x6AC, 1.0f);
    wr<uint64_t>(F.entA, 0x584, 0x3);
    F.ignorePtr = F.other2;
    // Birds.
    F.numBirds = 0;
    F.currArea = 0;
    F.clockHours = 12;
    F.frameCounter = 6;
    F.weatherRegion = 0;
}

// ------------------------------------------------------------- dump
void dumpColl(int entries) {
    Fixture& F = g_fix[g_side];
    std::string line =
        "state coll active=" +
        num(rd<int32_t>(F.collEnt, 0x218)) + " hist10=" +
        num(rd<int16_t>(F.collEnt, 0x90 + 10 * 2)) +
        " hist63=" + num(rd<int16_t>(F.collEnt, 0x90 + 63 * 2)) +
        " hist191=" +
        num(rd<int16_t>(F.collEnt, 0x90 + 191 * 2));
    for (int i = 0; i < entries; ++i) {
        const unsigned char* e = F.collEnt + 0x220 + i * 0x20;
        line += " e" + num(i) + "=[" +
                tagPtr(rd<void*>(e, 0x00)) + "," +
                tagPtr(rd<void*>(e, 0x08)) + "," +
                tagStack(rd<void*>(e, 0x10)) +
                ",stop=" + unum(rd<uint32_t>(e, 0x18)) +
                ",st=" + num(rd<int8_t>(e, 0x1C)) +
                ",surf=" + unum(rd<uint8_t>(e, 0x1D)) + "/" +
                unum(rd<uint8_t>(e, 0x1E)) + "]";
    }
    line += " soundVol=" + fnum(rd<float>(F.soundObj, 0x20)) +
            " soundFreq=" + fnum(rd<float>(F.soundObj, 0x28)) +
            " soundPos=" +
            vnum(reinterpret_cast<const float*>(F.soundObj + 0x30));
    out(line);
}
void seedCannonPoint(int i, Vec3 pos, Vec3 speed) {
    Fixture& F = g_fix[g_side];
    wr<float>(F.cannon, 0x0C + i * 0xC, pos.x);
    wr<float>(F.cannon, 0x0C + i * 0xC + 4, pos.y);
    wr<float>(F.cannon, 0x0C + i * 0xC + 8, pos.z);
    wr<float>(F.cannon, 0x18C + i * 0xC, speed.x);
    wr<float>(F.cannon, 0x18C + i * 0xC + 4, speed.y);
    wr<float>(F.cannon, 0x18C + i * 0xC + 8, speed.z);
    wr<uint8_t>(F.cannon, 0x30C + i, 1);
}
unsigned char* seedPoolPed(int slot, Vec3 pos, bool useMat) {
    Fixture& F = g_fix[g_side];
    unsigned char* ped = F.pedStorage + slot * 0x9C8;
    F.pedFlags[slot] = 0;
    wr<uint32_t>(ped, 0x28, 0x1);
    wr<float>(ped, 0x08, pos.x);
    wr<float>(ped, 0x0C, pos.y);
    wr<float>(ped, 0x10, pos.z);
    wr<void*>(ped, 0x18, useMat ? (void*)F.entMatA : nullptr);
    if (useMat) {
        wr<float>(F.entMatA, 0x30, pos.x);
        wr<float>(F.entMatA, 0x34, pos.y);
        wr<float>(F.entMatA, 0x38, pos.z);
    }
    wr<void*>(ped, 0x538, F.intelligence);
    wr<uint64_t>(ped, 0x584, 0x7);
    return ped;
}
void dumpPush() {
    Fixture& F = g_fix[g_side];
    std::string line = "state push";
    for (int slot = 0; slot < 4; ++slot) {
        const unsigned char* ped = F.pedStorage + slot * 0x9C8;
        line += " ped" + num(slot) + "=[flag=" +
                unum(F.pedFlags[slot]) + ",move=" +
                vnum(reinterpret_cast<const float*>(ped + 0x68)) +
                ",pedFlags=" +
                unum(rd<uint64_t>(ped, 0x584)) + "]";
    }
    out(line);
}
unsigned char* creatureAt(int i) {
    return g_fix[g_side].manager + i * 0x48;
}
void seedList(unsigned char* list, const std::vector<int>& items) {
    // Bangun rantai head->... persis urutan items.
    Fixture& F = g_fix[g_side];
    (void)F;
    void* head = nullptr;
    void* tail = nullptr;
    for (size_t k = 0; k < items.size(); ++k) {
        unsigned char* item = creatureAt(items[k]);
        void* prev = k ? (void*)creatureAt(items[k - 1]) : nullptr;
        void* next = k + 1 < items.size()
                         ? (void*)creatureAt(items[k + 1])
                         : nullptr;
        wr<void*>(item, 0x00, prev);
        wr<void*>(item, 0x08, next);
        if (!head) head = item;
        tail = item;
    }
    wr<void*>(list, 0x00, head);
    wr<void*>(list, 0x08, tail);
    wr<int32_t>(list, 0x10, (int32_t)items.size());
}
std::string listDump(const unsigned char* list) {
    std::string s = "[";
    const void* cur = rd<void*>(list, 0x00);
    int guard = 0;
    while (cur && guard++ < 10) {
        if (guard > 1) s += ",";
        s += tagPtr(cur);
        cur = rd<void*>(cur, 0x08);
    }
    s += "]num=" + num(rd<int32_t>(list, 0x10)) +
         ",tail=" + tagPtr(rd<void*>(list, 0x08));
    return s;
}
void dumpWaterMgr() {
    Fixture& F = g_fix[g_side];
    out("state watermgr last=" +
        num(rd<int32_t>(F.manager, 0x2430)) +
        " pool=" + listDump(F.manager + 0x2400) +
        " list=" + listDump(F.manager + 0x2418) +
        " noTemp=" + unum(F.noTemp) +
        " c0obj=" + tagPtr(rd<void*>(creatureAt(0), 0x10)) +
        " c0del=" + unum(rd<uint8_t>(creatureAt(0), 0x19)) +
        " c1leader=" + tagPtr(rd<void*>(creatureAt(1), 0x28)));
}
void dumpDecision() {
    Fixture& F = g_fix[g_side];
    std::string line = "state decision typesPtr=" +
                       tagPtr(F.typesPtr) + " idx0=" +
                       num(rd<int32_t>(F.types, 0xC034)) +
                       " idx95=" +
                       num(rd<int32_t>(F.types, 0xC034 + 95 * 4));
    const int defaults[5] = {0xC1B4, 0xCB50, 0xD4EC, 0xDE88,
                             0xE824};
    for (int d = 0; d < 5; ++d) {
        line += " def" + num(d) + "=[";
        for (int j = 0; j < 3; ++j) {
            if (j) line += ",";
            line += num(rd<int32_t>(F.types,
                                    defaults[d] + j * 0x3C));
        }
        line += ",...," +
                num(rd<int32_t>(F.types,
                                defaults[d] + 40 * 0x3C)) +
                "]";
    }
    out(line);
}
std::string makeDecisionLine(int eventId, int taskBase) {
    std::string line = num(eventId) + ", 9";
    for (int row = 0; row < 6; ++row) {
        line += ", " + num(taskBase + row) +
                ", 0.10, 0.20, 0.30, 0.40, 1, 0"
                ", 1.0, 2.0, 3.0, 4.0, 5.0, 6.0";
    }
    return line;
}
void dumpKnock(uint8_t ret) {
    Fixture& F = g_fix[g_side];
    out("state knock ret=" + unum(ret) +
        " ignore=" + tagPtr(F.ignorePtr) +
        " pedRef180=" + tagPtr(rd<void*>(F.entA, 0x180)) +
        " pedRef6d8=" + tagPtr(rd<void*>(F.entA, 0x6D8)) +
        " heading=" + fnum(rd<float>(F.entA, 0x6C8)) + "/" +
        fnum(rd<float>(F.entA, 0x6C4)) +
        " pedFlags=" + unum(rd<uint64_t>(F.entA, 0x584)) +
        " pedPos=" +
        vnum(reinterpret_cast<const float*>(F.pedMat + 0x30)) +
        " veh838=" + num(rd<int32_t>(F.vehicle, 0x838)) +
        " veh7a8=" + unum(rd<uint8_t>(F.vehicle, 0x7A8)));
}
void dumpBirds() {
    Fixture& F = g_fix[g_side];
    std::string line =
        "state birds num=" + num(F.numBirds);
    for (int i = 0; i < 6; ++i) {
        const unsigned char* b = F.birds + i * 0x44;
        line += " b" + num(i) + "=[act=" +
                unum(rd<uint8_t>(b, 0x3F)) +
                ",activity=" + unum(rd<uint8_t>(b, 0x38)) +
                ",coors=" +
                vnum(reinterpret_cast<const float*>(b)) +
                ",speed=" +
                vnum(reinterpret_cast<const float*>(b + 0x0C)) +
                ",desired=" +
                vnum(reinterpret_cast<const float*>(b + 0x18)) +
                ",orient=" + fnum(rd<float>(b, 0x24)) +
                ",range=" + fnum(rd<float>(b, 0x34)) +
                ",circle=" + unum(rd<uint8_t>(b, 0x40)) + "]";
    }
    out(line);
}
void seedBird(int i, Vec3 coors, Vec3 speed, Vec3 desired,
              float range, uint8_t activity, bool circle) {
    Fixture& F = g_fix[g_side];
    unsigned char* b = F.birds + i * 0x44;
    wr<float>(b, 0x00, coors.x);
    wr<float>(b, 0x04, coors.y);
    wr<float>(b, 0x08, coors.z);
    wr<float>(b, 0x0C, speed.x);
    wr<float>(b, 0x10, speed.y);
    wr<float>(b, 0x14, speed.z);
    wr<float>(b, 0x18, desired.x);
    wr<float>(b, 0x1C, desired.y);
    wr<float>(b, 0x20, desired.z);
    wr<uint32_t>(b, 0x28, 0);
    wr<float>(b, 0x34, range);
    wr<uint8_t>(b, 0x38, activity);
    wr<uint8_t>(b, 0x3F, 1);
    wr<uint8_t>(b, 0x40, circle ? 1 : 0);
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
// batch67 entry-hook (pola wave55): callee direct-bl satu
// TU tanpa slot GOT (WaterCreature Init/Update,
// CreateNumberOfBirds) dan callee se-TU rev
// (Unload/LoadDecisionMaker) diganti perekam di entry.
struct EntryHook {
    void* fn = nullptr;
    unsigned char saved[16] = {};
    bool ok = false;
    bool writeBytes(const unsigned char* bytes) {
        long ps = sysconf(_SC_PAGESIZE);
        if (!fn || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(fn) & ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + 16;
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        std::memcpy(fn, bytes, 16);
        __builtin___clear_cache(static_cast<char*>(fn),
                                static_cast<char*>(fn) + 16);
        return mprotect(reinterpret_cast<void*>(page), len,
                        PROT_READ | PROT_EXEC) == 0;
    }
    bool apply(void* target, void* value) {
        fn = target;
        if (!fn) return false;
        std::memcpy(saved, fn, 16);
        unsigned char bytes[16];
        uint32_t ldr = 0x58000050u; // ldr x16, #8
        uint32_t br = 0xD61F0200u;  // br x16
        std::memcpy(bytes, &ldr, 4);
        std::memcpy(bytes + 4, &br, 4);
        std::memcpy(bytes + 8, &value, 8);
        ok = writeBytes(bytes);
        return ok;
    }
    void restore() {
        if (ok) writeBytes(saved);
        ok = false;
    }
};
struct Sides {
    std::vector<GotPatch> patches;
    std::vector<EntryHook> hooks;
    ~Sides() {
        for (auto& h : hooks) h.restore();
        for (auto& p : patches) p.restore();
    }
};

constexpr uint32_t kM_loop = 1u << 0;
constexpr uint32_t kM_push = 1u << 1;
constexpr uint32_t kM_water = 1u << 2;
constexpr uint32_t kM_cross = 1u << 3;
constexpr uint32_t kM_decision = 1u << 4;
constexpr uint32_t kM_report = 1u << 5;
constexpr uint32_t kM_safe = 1u << 6;
constexpr uint32_t kM_birds = 1u << 7;
constexpr uint32_t kM_coll = kM_loop | kM_report;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_report},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInit), kM_coll},
    {"_ZN8CAESoundD1Ev", "_ZN8CAESoundD2Ev",
     reinterpret_cast<void*>(&rec_SoundDtor), kM_coll},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestSound), kM_coll},
    {"_ZN8CAESound11SetPositionE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_SoundSetPosition), kM_report},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_Random), kM_report},
    {"_ZN14SurfaceInfos_c12IsAudioGrassEj", nullptr,
     reinterpret_cast<void*>(&rec_IsGrass), kM_loop},
    {"_ZN14SurfaceInfos_c12IsAudioWaterEj", nullptr,
     reinterpret_cast<void*>(&rec_IsWater), kM_loop},
    {"_ZN14SurfaceInfos_c12IsAudioMetalEj", nullptr,
     reinterpret_cast<void*>(&rec_IsMetal), kM_loop},
    {"_ZN14SurfaceInfos_c17GetFrictionEffectEj", nullptr,
     reinterpret_cast<void*>(&rec_Friction), kM_report},
    {"_ZN22CEventHitByWaterCannonC1ERK7CVectorS2_",
     "_ZN22CEventHitByWaterCannonC2ERK7CVectorS2_",
     reinterpret_cast<void*>(&rec_EventCtor), kM_push},
    {"_ZN22CEventHitByWaterCannonD1Ev",
     "_ZN22CEventHitByWaterCannonD2Ev",
     reinterpret_cast<void*>(&rec_EventDtor), kM_push},
    {"_ZN11CEventGroup3AddER6CEventb", nullptr,
     reinterpret_cast<void*>(&rec_EventGroupAdd), kM_push},
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_ApplyMoveForce), kM_push},
    {"_ZN11FxPrtMult_cC1Efffffff", "_ZN11FxPrtMult_cC2Efffffff",
     reinterpret_cast<void*>(&rec_FxPrtMultCtor), kM_push},
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
     nullptr, reinterpret_cast<void*>(&rec_FxAddParticle),
     kM_push},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_water},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_water | kM_birds},
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf", nullptr,
     reinterpret_cast<void*>(&rec_IsSphereVisible), kM_water},
    {"_ZN11CWaterLevel13GetWaterDepthERK7CVectorPfS3_S3_",
     nullptr, reinterpret_cast<void*>(&rec_GetWaterDepth),
     kM_water},
    {"_ZN15WaterCreature_c4InitEiP7CVectorPS_ff", nullptr,
     reinterpret_cast<void*>(&rec_CreatureInit), kM_water},
    {"_ZN15WaterCreature_c6UpdateEf", nullptr,
     reinterpret_cast<void*>(&rec_CreatureUpdate), kM_water},
    {"_ZN6List_c7AddItemEP10ListItem_c", nullptr,
     reinterpret_cast<void*>(&rec_ListAdd), kM_water},
    {"_ZN6List_c10RemoveItemEP10ListItem_c", nullptr,
     reinterpret_cast<void*>(&rec_ListRemove), kM_water},
    {"_ZN6List_c10RemoveHeadEv", nullptr,
     reinterpret_cast<void*>(&rec_ListRemoveHead), kM_water},
    {"_ZN6List_c11GetNumItemsEv", nullptr,
     reinterpret_cast<void*>(&rec_ListNum), kM_water},
    {"_ZN6CWorld6RemoveEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_WorldRemove), kM_water},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderStateSet), kM_cross},
    {"_ZN7CSprite32RenderOneXLUSprite_Rotate_AspectEfffffhhhsffh",
     nullptr, reinterpret_cast<void*>(&rec_Sprite), kM_cross},
    {"_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi",
     nullptr, reinterpret_cast<void*>(&rec_UnloadMaker),
     kM_decision},
    {"_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKcR14CDecisionMaker",
     nullptr, reinterpret_cast<void*>(&rec_LoadMakerRef),
     kM_decision},
    {"_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi",
     nullptr, reinterpret_cast<void*>(&rec_LoadMakerSlot),
     kM_decision},
    {"_ZN14CDecisionMakerC2Ev", "_ZN14CDecisionMakerC1Ev",
     reinterpret_cast<void*>(&rec_MakerCtor), kM_decision},
    {"_ZN19CDecisionMakerTypes16LoadEventIndicesEv", nullptr,
     reinterpret_cast<void*>(&rec_LoadEventIndices),
     kM_decision},
    {"_ZN19CDecisionMakerTypes19RemoveDecisionMakerEi", nullptr,
     reinterpret_cast<void*>(&rec_RemoveMaker), kM_decision},
    {"_ZN19CDecisionMakerTypes16AddDecisionMakerERK14CDecisionMakerhhi",
     nullptr, reinterpret_cast<void*>(&rec_AddMaker),
     kM_decision},
    {"_ZN9CDecision10SetDefaultEv", nullptr,
     reinterpret_cast<void*>(&rec_DecisionSetDefault),
     kM_decision},
    {"_ZN9CDecision3SetEPiPA4_fPA2_iPA6_f", nullptr,
     reinterpret_cast<void*>(&rec_DecisionSet), kM_decision},
    {"_ZN9CDecision4FromERKS_", nullptr,
     reinterpret_cast<void*>(&rec_DecisionFrom), kM_decision},
    {"_ZN8CFileMgr6SetDirEPKc", nullptr,
     reinterpret_cast<void*>(&rec_FileSetDir), kM_decision},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr,
     reinterpret_cast<void*>(&rec_FileOpen), kM_decision},
    {"_ZN8CFileMgr8ReadLineEyPci", nullptr,
     reinterpret_cast<void*>(&rec_FileReadLine), kM_decision},
    {"_ZN8CFileMgr9CloseFileEy", nullptr,
     reinterpret_cast<void*>(&rec_FileClose), kM_decision},
    {"_Znwm", nullptr,
     reinterpret_cast<void*>(&rec_OperatorNew), kM_decision},
    {"_ZN19CDecisionMakerTypesC1Ev",
     "_ZN19CDecisionMakerTypesC2Ev",
     reinterpret_cast<void*>(&rec_TypesCtor), kM_decision},
    {"_ZN4CPed19SetPedPositionInCarEv", nullptr,
     reinterpret_cast<void*>(&rec_SetPedInCar), kM_safe},
    {"_ZN8CGeneral16LimitRadianAngleEf", nullptr,
     reinterpret_cast<void*>(&rec_LimitAngle), kM_safe},
    {"_ZN7CMatrix14SetRotateZOnlyEf", nullptr,
     reinterpret_cast<void*>(&rec_SetRotateZ), kM_safe},
    {"_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
     nullptr, reinterpret_cast<void*>(&rec_LineOfSight),
     kM_safe | kM_birds},
    {"_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb", nullptr,
     reinterpret_cast<void*>(&rec_PositionOut), kM_safe},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_CleanUpRef), kM_safe},
    {"_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
     nullptr, reinterpret_cast<void*>(&rec_WaterNoWaves),
     kM_birds},
    {"_ZN6CBirds19CreateNumberOfBirdsE7CVectorS0_iib", nullptr,
     reinterpret_cast<void*>(&rec_CreateBirds), kM_birds},
};

using LoopFn = void (*)(void*, void*, void*, uint8_t, uint8_t,
                        float, Vec3*, uint8_t);
using PushFn = void (*)(void*);
using WaterFn = void (*)(void*, float);
using CrossFn = void (*)(void*, int32_t);
using DecisionFn = void (*)();
using ReportFn = void (*)(void*, void*, void*, uint8_t, uint8_t,
                          Vec3*, Vec3*, float, float, uint8_t,
                          uint8_t);
using SafeFn = uint8_t (*)(void*, void*);
using BirdsFn = void (*)();
struct Fns {
    LoopFn loop[2];
    PushFn push[2];
    WaterFn water[2];
    CrossFn cross[2];
    DecisionFn decision[2];
    ReportFn report[2];
    SafeFn safe[2];
    BirdsFn birds[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN23CAECollisionAudioEntity25PlayLoopingCollisionSoundEP7CEntityS1_hhfR7CVectorh",
                f.loop[0], f.loop[1]) ||
        !c.pair("_ZN12CWaterCannon8PushPedsEv", f.push[0],
                f.push[1]) ||
        !c.pair("_ZN22WaterCreatureManager_c6UpdateEf",
                f.water[0], f.water[1]) ||
        !c.pair("_ZN16CPlayerCrossHair6RenderEi", f.cross[0],
                f.cross[1]) ||
        !c.pair("_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv",
                f.decision[0], f.decision[1]) ||
        !c.pair("_ZN23CAECollisionAudioEntity15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh",
                f.report[0], f.report[1]) ||
        !c.pair("_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed",
                f.safe[0], f.safe[1]) ||
        !c.pair("_ZN6CBirds6UpdateEv", f.birds[0], f.birds[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.loop[side]);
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
            // batch67: hook paksa kedua sisi untuk callee
            // direct-bl/se-TU (slot GOT yang ketemu bisa
            // milik TU lain, panggilan badan direct).
            const bool forceHook =
                !std::strcmp(sink.name,
                             "_ZN15WaterCreature_c4InitEiP7CVectorPS_ff") ||
                !std::strcmp(sink.name,
                             "_ZN15WaterCreature_c6UpdateEf") ||
                !std::strcmp(sink.name,
                             "_ZN6CBirds19CreateNumberOfBirdsE7CVectorS0_iib") ||
                !std::strcmp(sink.name,
                             "_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi") ||
                !std::strcmp(sink.name,
                             "_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKcR14CDecisionMaker") ||
                !std::strcmp(sink.name,
                             "_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi");
            if (forceHook || !found) {
                void* target =
                    side ? c.revFn(sink.name) : c.origFn(sink.name);
                bool dup = false;
                for (auto& h : s.hooks)
                    if (h.fn == target) dup = true;
                if (!dup && target) {
                    s.hooks.emplace_back();
                    if (s.hooks.back().apply(target, sink.fn))
                        found = true;
                } else if (dup) {
                    found = true;
                }
            }
            c.check(found,
                    (std::string("w85 slot GOT ") +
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
            {"AEAudioHardware", nullptr, (void*)F.audioHw,
             kM_report},
            {"AESoundManager", nullptr, (void*)F.soundMgr,
             kM_coll},
            {"g_surfaceInfos", nullptr, (void*)F.surfaceInfos,
             kM_coll},
            {"gCollisionLookup", nullptr, (void*)F.lookup,
             kM_coll},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE",
             "_ZN14CAEAudioEntity21m_pAudioEventVolumesE",
             (void*)&F.eventVolPtr, kM_coll},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs,
             kM_coll | kM_water | kM_cross | kM_birds},
            {"MI_BASKETBALL", nullptr, (void*)&F.mi[0],
             kM_report},
            {"MI_PUNCHBAG", nullptr, (void*)&F.mi[1], kM_report},
            {"MI_GRASSHOUSE", nullptr, (void*)&F.mi[2],
             kM_report},
            {"MI_IMY_GRAY_CRATE", nullptr, (void*)&F.mi[3],
             kM_report},
            {"_ZN6CPools11ms_pPedPoolE", nullptr,
             (void*)&F.pedPoolPtr, kM_push},
            {"g_fx", nullptr, (void*)F.fxStorage, kM_push},
            {"_ZN6CTimer12ms_fTimeStepE", nullptr,
             (void*)&F.timeStep, kM_push | kM_birds},
            {"TheCamera", nullptr, (void*)F.camera,
             kM_water | kM_birds},
            {"_ZN22WaterCreatureManager_c21ms_waterCreatureInfosE",
             nullptr, (void*)F.infos, kM_water},
            {"g_waterCreatureMan", nullptr, (void*)F.manager,
             kM_water},
            {"_ZN7CObject14nNoTempObjectsE", nullptr,
             (void*)&F.noTemp, kM_water},
            {"gpCoronaTexture", nullptr, (void*)F.coronaTex,
             kM_cross},
            {"RsGlobal", nullptr, (void*)F.rsGlobal, kM_cross},
            {"_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE",
             nullptr, (void*)&F.typesPtr, kM_decision},
            {"_ZN6CWorld13pIgnoreEntityE", nullptr,
             (void*)&F.ignorePtr, kM_safe},
            {"_ZN6CBirds6aBirdsE", nullptr, (void*)F.birds,
             kM_birds},
            {"_ZN6CBirds13NumberOfBirdsE", nullptr,
             (void*)&F.numBirds, kM_birds},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_birds},
            {"_ZN6CClock18ms_nGameClockHoursE", nullptr,
             (void*)&F.clockHours, kM_birds},
            {"_ZN6CTimer14m_FrameCounterE", nullptr,
             (void*)&F.frameCounter, kM_birds},
            {"_ZN8CWeather13WeatherRegionE", nullptr,
             (void*)&F.weatherRegion, kM_birds},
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
                    (std::string("w85 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w85 GOT patch sink+global sisa-kecil");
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

} // namespace wave85

// ------------------------------------------------------------- cases
DT_TEST(wave85, w85_looping_play,
        "_ZN23CAECollisionAudioEntity25PlayLoopingCollisionSoundEP7CEntityS1_hhfR7CVectorh") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_loop)) return;
    script(c,
           {"SurfaceInfos_c::IsAudioGrass(SURFACEINFOS,10)->1",
            "CAESound::Initialise(STACK,bank=2,sound=0",
            "vol=-100.00000", "freq=0.60000", "env=4",
            "state coll active=1", "st=2,surf=10/20"},
           {"IsAudioWater", "IsAudioMetal", ":EMPTY"},
           "w85 looping grass",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.requestQ.set({1});
               f.loop[side](F.collEnt, F.entA, F.entB, 10, 20,
                            0.5f, &pos, 0);
               dumpColl(1);
           });
    script(c,
           {"IsAudioGrass(SURFACEINFOS,63)->0",
            "IsAudioMetal(SURFACEINFOS,63)->0",
            "bank=2,sound=1", "vol=-32.52183",
            "RequestNewSound(SOUNDMGR,STACK,bank=2,sound=1",
            ")->null", "state coll active=0"},
           {":EMPTY"},
           "w85 looping 63/63 request null",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.entA, 0x68, 3.0f);
               wr<float>(F.entA, 0x6C, 4.0f);
               Vec3 pos{4.0f, 5.0f, 6.0f};
               g_pre.requestQ.set({0});
               f.loop[side](F.collEnt, F.entA, F.entB, 63, 63,
                            0.5f, &pos, 1);
               dumpColl(1);
           });
    script(c,
           {"IsAudioWater(SURFACEINFOS,62)->1", "bank=2,sound=3",
            "vol=-100.00000", "state coll active=1",
            "st=2,surf=63/62"},
           {"IsAudioMetal", ":EMPTY"},
           "w85 looping 63/62 water",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.entA, 0x68, 3.0f);
               wr<float>(F.entA, 0x6C, 4.0f);
               Vec3 pos{1.0f, 1.0f, 1.0f};
               g_pre.requestQ.set({1});
               f.loop[side](F.collEnt, F.entA, F.entB, 63, 62,
                            0.5f, &pos, 0);
               dumpColl(1);
           });
    script(c,
           {"IsAudioMetal(SURFACEINFOS,12)->1", "bank=2,sound=2",
            "state coll active=1", "st=2,surf=20/12"},
           {":EMPTY"},
           "w85 looping metal list terisi",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.collEnt + 0x220, 0x10, F.other);
               Vec3 pos{2.0f, 2.0f, 2.0f};
               g_pre.requestQ.set({1});
               f.loop[side](F.collEnt, F.entA, F.entB, 20, 12,
                            0.5f, &pos, 0);
               dumpColl(2);
           });
}

DT_TEST(wave85, w85_push_peds, "_ZN12CWaterCannon8PushPedsEv") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_push)) return;
    script(c,
           {"state push ped0=[flag=255"},
           {"AddParticle", "CEventGroup::Add", ":EMPTY"},
           "w85 push pool kosong",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.pedPool, 0x10, 0);
               f.push[side](F.cannon);
               dumpPush();
           });
    script(c,
           {"CEventHitByWaterCannon::CEventHitByWaterCannon(STACK,(0.00000,0.00000,0.00000),(2.00000,-1.00000,0.00000))",
            "CEventGroup::Add(INTEL+0xc8,STACK",
            "CPhysical::ApplyMoveForce(PEDSTORAGE+0x1390,(0.00000,0.00000,1.50000))",
            "FxSystem_c::AddParticle(FXSYS,(1.00000,1.00000,1.00000)",
            "ped2=[flag=0,move=(0.00000,0.50000,0.25000),pedFlags=4]"},
           {":EMPTY"},
           "w85 push hit titik pertama",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCannonPoint(0, {0.0f, 0.0f, 0.0f},
                               {2.0f, -1.0f, 0.0f});
               seedCannonPoint(1, {10.0f, 10.0f, 10.0f},
                               {0.0f, 0.0f, 1.0f});
               unsigned char* ped =
                   seedPoolPed(2, {1.0f, 1.0f, 1.0f}, true);
               wr<float>(ped, 0x6C, 0.5f);
               wr<float>(ped, 0x70, 0.25f);
               seedPoolPed(0, {5.0f, 5.0f, 5.0f}, false);
               seedPoolPed(3, {10.0f, 5.0f, 5.0f}, false);
               f.push[side](F.cannon);
               dumpPush();
           });
    script(c,
           {"CEventGroup::Add(INTEL+0xc8,STACK,pos=(10.00000,0.00000,0.00000),speed=(1.00000,3.00000,0.00000)",
            "ped1=[flag=0,move=(1.09000,0.00000,0.00000),pedFlags=4]"},
           {":EMPTY"},
           "w85 push mat null nudge overshoot",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCannonPoint(0, {0.0f, 0.0f, 0.0f},
                               {0.0f, 0.0f, 0.0f});
               seedCannonPoint(1, {10.0f, 0.0f, 0.0f},
                               {1.0f, 3.0f, 0.0f});
               seedCannonPoint(2, {5.0f, 10.0f, 10.0f},
                               {0.0f, 0.0f, 0.0f});
               unsigned char* ped =
                   seedPoolPed(1, {9.0f, 1.0f, 1.0f}, false);
               wr<float>(ped, 0x68, 1.0f);
               f.push[side](F.cannon);
               dumpPush();
           });
    script(c,
           {"state push ped0=[flag=0,move=(0.00000,0.00000,0.00000),pedFlags=7]"},
           {"AddParticle", "CEventGroup::Add", ":EMPTY"},
           "w85 push collision mati",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCannonPoint(0, {0.0f, 0.0f, 0.0f},
                               {1.0f, 1.0f, 1.0f});
               seedCannonPoint(1, {10.0f, 10.0f, 10.0f},
                               {1.0f, 1.0f, 1.0f});
               unsigned char* ped =
                   seedPoolPed(0, {1.0f, 1.0f, 1.0f}, false);
               wr<uint32_t>(ped, 0x28, 0x0);
               f.push[side](F.cannon);
               dumpPush();
           });
}

DT_TEST(wave85, w85_water_update,
        "_ZN22WaterCreatureManager_c6UpdateEf") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_water)) return;
    script(c,
           {"WaterCreature_c::Update(MANAGER,dt=0.50000,delete=1)",
            "List_c::RemoveItem(MANAGER+0x2418,MANAGER)",
            "List_c::AddItem(MANAGER+0x2400,MANAGER)",
            "CWorld::Remove(OBJECT)", "Virt1(OBJECT)",
            "noTemp=9", "c0obj=null"},
           {"rand()", "WaterCreature_c::Init", ":EMPTY"},
           "w85 water cover rendah destroy",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedList(F.manager + 0x2418, {0, 1});
               seedList(F.manager + 0x2400, {2});
               wr<void*>(creatureAt(0), 0x10, F.objectObj);
               wr<uint8_t>(creatureAt(0), 0x19, 1);
               f.water[side](F.manager, 0.5f);
               dumpWaterMgr();
           });
    script(c,
           {"state watermgr last=9500"},
           {"rand()", "WaterCreature_c::Init", ":EMPTY"},
           "w85 water jeda belum cukup",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.playerData, 0xAA, 60);
               wr<int32_t>(F.manager, 0x2430, 9500);
               seedList(F.manager + 0x2400, {0, 1});
               f.water[side](F.manager, 0.5f);
               dumpWaterMgr();
           });
    script(c,
           {"CCamera::IsSphereVisible(CAMERA,(25.00000,0.00000,10.00000),3.00000)->0",
            "CWaterLevel::GetWaterDepth((25.00000,0.00000,10.00000),depth=6.00000,level=2.00000",
            "WaterCreature_c::Init(MANAGER,id=0",
            "leader=null,level=2.00000,depth=6.00000)->1",
            "WaterCreature_c::Init(MANAGER+0x48,id=0",
            "leader=MANAGER,",
            "list=[MANAGER+0x48,MANAGER]num=2",
            "c1leader=MANAGER"},
           {":EMPTY"},
           "w85 water spawn sukses",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.playerData, 0xAA, 60);
               seedList(F.manager + 0x2400, {0, 1, 2});
               g_pre.randQ.set({2147483647LL, 1073741824LL, 0, 0,
                                0, 32768});
               g_pre.sphereQ.set({0});
               g_pre.depthQ.set({1});
               g_pre.initQ.set({1, 1});
               f.water[side](F.manager, 0.5f);
               dumpWaterMgr();
           });
    script(c,
           {"IsSphereVisible(CAMERA,(25.00000,0.00000,10.00000),3.00000)->1",
            "state watermgr last=10000"},
           {"GetWaterDepth", "WaterCreature_c::Init", ":EMPTY"},
           "w85 water sphere visible",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.playerData, 0xAA, 60);
               seedList(F.manager + 0x2400, {0, 1});
               g_pre.randQ.set({2147483647LL, 1073741824LL, 0});
               g_pre.sphereQ.set({1});
               f.water[side](F.manager, 0.5f);
               dumpWaterMgr();
           });
    script(c,
           {"GetWaterDepth((25.00000,0.00000,10.00000),depth=3.00000",
            "state watermgr last=10000"},
           {"WaterCreature_c::Init", ":EMPTY"},
           "w85 water depth dangkal",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.playerData, 0xAA, 60);
               seedList(F.manager + 0x2400, {0, 1});
               g_pre.randQ.set({2147483647LL, 1073741824LL, 0});
               g_pre.sphereQ.set({0});
               g_pre.depthQ.set({1});
               g_pre.depthVal = 3.0f;
               f.water[side](F.manager, 0.5f);
               dumpWaterMgr();
           });
    script(c,
           {"WaterCreature_c::Update(MANAGER+0x168,dt=0.50000,delete=0)",
            "list=[MANAGER+0x168]num=1"},
           {"WaterCreature_c::Init", ":EMPTY"},
           "w85 water CanAdd gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.playerData, 0xAA, 60);
               seedList(F.manager + 0x2400, {0, 1});
               seedList(F.manager + 0x2418, {5});
               wr<void*>(creatureAt(5), 0x10, F.objectObj);
               wr<uint8_t>(creatureAt(5), 0x18, 0);
               wr<float>(F.objectMat, 0x30, 26.0f);
               wr<float>(F.objectMat, 0x34, 0.0f);
               wr<float>(F.objectMat, 0x38, 10.0f);
               g_pre.randQ.set({2147483647LL, 1073741824LL, 0, 0,
                                0});
               g_pre.sphereQ.set({0});
               g_pre.depthQ.set({1});
               f.water[side](F.manager, 0.5f);
               dumpWaterMgr();
           });
    script(c,
           {"WaterCreature_c::Init(MANAGER,id=0",
            ")->0", "List_c::AddItem(MANAGER+0x2400,MANAGER)",
            "list=[]num=0"},
           {":EMPTY"},
           "w85 water Init gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.playerData, 0xAA, 60);
               seedList(F.manager + 0x2400, {0, 1});
               g_pre.randQ.set({2147483647LL, 1073741824LL, 0, 0,
                                0, 32768});
               g_pre.sphereQ.set({0});
               g_pre.depthQ.set({1});
               g_pre.initQ.set({0});
               f.water[side](F.manager, 0.5f);
               dumpWaterMgr();
           });
}

DT_TEST(wave85, w85_crosshair,
        "_ZN16CPlayerCrossHair6RenderEi") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_cross)) return;
    script(c,
           {"state crosshair aktif=0"},
           {"RwRenderStateSet", "RenderOneXLUSprite", ":EMPTY"},
           "w85 crosshair tak aktif",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.crossHair, 0x00, 0);
               f.cross[side](F.crossHair, 0);
               out("state crosshair aktif=0");
           });
    script(c,
           {"RwRenderStateSet(8,0)", "RwRenderStateSet(1,RASTER)",
            "r=0,g=255,b=50", "r=0,g=127,b=25",
            "r=0,g=15,b=3", "RwRenderStateSet(8,1)",
            "RwRenderStateSet(6,1)"},
           {":EMPTY"},
           "w85 crosshair pemain0",
           [&](int side) {
               Fixture& F = g_fix[side];
               for (int k = 0; k < 5; ++k) {
                   wr<float>(F.crossHair, 0x04, 0.02f * k);
                   wr<float>(F.crossHair, 0x08, -0.01f * k);
                   F.timerMs = 1000 + k;
                   f.cross[side](F.crossHair, 0);
               }
               g_out.clear();
               wr<float>(F.crossHair, 0x04, 0.2f);
               wr<float>(F.crossHair, 0x08, 0.3f);
               F.timerMs = 1234;
               f.cross[side](F.crossHair, 0);
           });
    script(c,
           {"r=50,g=0,b=255", "r=25,g=0,b=127", "r=3,g=0,b=15"},
           {":EMPTY"},
           "w85 crosshair pemain1",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.rsGlobal, 0x08, 640);
               wr<int32_t>(F.rsGlobal, 0x0C, 480);
               for (int k = 0; k < 5; ++k) {
                   wr<float>(F.crossHair, 0x04, -0.03f * k);
                   wr<float>(F.crossHair, 0x08, 0.04f * k);
                   F.timerMs = 2000 + k;
                   f.cross[side](F.crossHair, 1);
               }
               g_out.clear();
               wr<float>(F.crossHair, 0x04, -0.2f);
               wr<float>(F.crossHair, 0x08, -0.3f);
               F.timerMs = 2345;
               f.cross[side](F.crossHair, 1);
           });
}

DT_TEST(wave85, w85_load_default,
        "_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_decision)) return;
    // batch67: model dari disasm 0x560780 -- Unload x20,
    // MakerCtor sekali, 5x(SetDefault x41 + Load(name,maker)
    // + From x41), 8 ped + 2 grp Load(name,type,0,-1).
    // Callee itu perekam (hook/slot), bukan jalan asli.
    script(c,
           {"CDecisionMakerTypes::LoadEventIndices(TYPES)",
            "UnloadDecisionMaker(0)",
            "UnloadDecisionMaker(19)",
            "CDecisionMaker::CDecisionMaker(STACK)",
            "LoadDecisionMaker(\"RANDOM.ped\",STACK)->1",
            "CDecision::From(TYPES+0xc1b4,STACK,task0=700)",
            "LoadDecisionMaker(\"MISSION.grp\",STACK)->1",
            "LoadDecisionMaker(\"GangMbr.ped\",type=0,flag=0,slot=-1)->0",
            "LoadDecisionMaker(\"Indoors.ped\",type=0,flag=0,slot=-1)->0",
            "LoadDecisionMaker(\"RANDOM.grp\",type=1,flag=0,slot=-1)->0",
            "LoadDecisionMaker(\"RANDOM2.grp\",type=1,flag=0,slot=-1)->0",
            "def0=[700,700,700,...,700]",
            "def4=[700,700,700,...,700]"},
           {"CFileMgr::", "RemoveDecisionMaker",
            "AddDecisionMaker", "operator new", ":EMPTY"},
           "w85 loaddefault singleton ada",
           [&](int side) {
               (void)side;
               f.decision[side]();
               dumpDecision();
           });
    script(c,
           {"operator new(61888)->TYPES",
            "CDecisionMakerTypes::CDecisionMakerTypes(TYPES)",
            "CDecisionMakerTypes::LoadEventIndices(TYPES)",
            "state decision typesPtr=TYPES",
            "def0=[700,700,700,...,700]"},
           {":EMPTY"},
           "w85 loaddefault singleton null",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.typesPtr = nullptr;
               f.decision[side]();
               dumpDecision();
           });
}

DT_TEST(wave85, w85_report_coll,
        "_ZN23CAECollisionAudioEntity15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_report)) return;
    script(c,
           {"IsSoundBankLoaded(AUDIOHW,39,2)->0",
            "state coll active=0"},
           {"CAESound::Initialise", ":EMPTY"},
           "w85 report bank mati",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({0});
               f.report[side](F.collEnt, F.entA, F.entB, 20, 30,
                              &pos, nullptr, 1.0f, 1.0f, 0, 0);
               dumpColl(1);
           });
    script(c,
           {"IsSoundBankLoaded(AUDIOHW,39,2)->1",
            "state coll active=0"},
           {"CAESound::Initialise", ":EMPTY"},
           "w85 report factor nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({1});
               f.report[side](F.collEnt, F.entA, F.entB, 20, 30,
                              &pos, nullptr, 1.0f, 0.0f, 0, 0);
               dumpColl(1);
           });
    script(c,
           {"state coll active=300"},
           {"CAESound::Initialise", ":EMPTY"},
           "w85 report active penuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.collEnt, 0x218, 300);
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({1});
               f.report[side](F.collEnt, F.entA, F.entB, 20, 30,
                              &pos, nullptr, 1.0f, 1.0f, 0, 0);
               dumpColl(1);
           });
    script(c,
           {"CAESound::Initialise(STACK,bank=2,sound=382",
            "env=1060", "CAESound::Initialise(STACK,bank=2,sound=90",
            "state coll active=1", "hist191=382",
            "st=1,surf=191/45"},
           {":EMPTY"},
           "w85 report a1 oneshot model khusus",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.entA, 0x32, 342);
               wr<int16_t>(F.entB, 0x32, 344);
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({1});
               g_pre.requestQ.set({1, 0});
               f.report[side](F.collEnt, F.entA, F.entB, 20, 30,
                              &pos, nullptr, 1.0f, 1.0f, 1, 0);
               dumpColl(1);
           });
    script(c,
           {"CAESound::SetPosition(SOUNDOBJ,(4.00000,5.00000,6.00000),vol=-21.00000,freq=0.60000)",
            "stop=10100,st=2,surf=63/188"},
           {"CAESound::Initialise", ":EMPTY"},
           "w85 report status2 update looping",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.entA, 0x5A, 2);
               wr<int32_t>(F.entA, 0x738, 5);
               wr<float>(F.entA, 0x68, 3.0f);
               wr<float>(F.entA, 0x6C, 4.0f);
               wr<uint8_t>(F.entB, 0x5A, 2);
               wr<int32_t>(F.entB, 0x738, 10);
               unsigned char* e = F.collEnt + 0x220;
               wr<void*>(e, 0x00, F.entA);
               wr<void*>(e, 0x08, F.entB);
               wr<void*>(e, 0x10, F.soundObj);
               wr<int8_t>(e, 0x1C, 2);
               wr<uint8_t>(e, 0x1D, 63);
               wr<uint8_t>(e, 0x1E, 188);
               Vec3 pos{4.0f, 5.0f, 6.0f};
               g_pre.bankQ.set({1});
               f.report[side](F.collEnt, F.entA, F.entB, 20, 30,
                              &pos, nullptr, 1.0f, 1.0f, 0, 1);
               dumpColl(1);
           });
    script(c,
           {"IsAudioGrass(SURFACEINFOS,10)->1", "bank=2,sound=0",
            "st=2,surf=10/20"},
           {":EMPTY"},
           "w85 report b1 looping",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({1});
               g_pre.requestQ.set({1});
               f.report[side](F.collEnt, F.entA, F.entB, 10, 20,
                              &pos, nullptr, 1.0f, 1.0f, 0, 1);
               dumpColl(1);
           });
    script(c,
           {"bank=2,sound=1", "state coll active=1",
            "st=2,surf=20/30"},
           {":EMPTY"},
           "w85 report status1 looping",
           [&](int side) {
               Fixture& F = g_fix[side];
               unsigned char* e = F.collEnt + 0x220;
               wr<void*>(e, 0x00, F.entA);
               wr<void*>(e, 0x08, F.entB);
               wr<void*>(e, 0x10, F.soundObj);
               wr<int8_t>(e, 0x1C, 1);
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({1});
               g_pre.requestQ.set({1});
               f.report[side](F.collEnt, F.entA, F.entB, 20, 30,
                              &pos, nullptr, 1.0f, 1.0f, 0, 0);
               dumpColl(2);
           });
    script(c,
           {"GetFrictionEffect(SURFACEINFOS,30)->2",
            "CAESound::Initialise(STACK,bank=2,sound=134",
            "st=1,surf=67/30"},
           {":EMPTY"},
           "w85 report friction 67 oneshot",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.entA, 0x5A, 2);
               wr<int32_t>(F.entA, 0x738, 5);
               wr<float>(F.entMatA, 0x20, 0.0f);
               wr<float>(F.entMatA, 0x24, 0.0f);
               wr<float>(F.entMatA, 0x28, 1.0f);
               Vec3 pos{1.0f, 2.0f, 3.0f};
               Vec3 normal{0.0f, 0.0f, 1.0f};
               g_pre.bankQ.set({1});
               g_pre.frictionQ.set({2});
               g_pre.requestQ.set({1, 1});
               f.report[side](F.collEnt, F.entA, F.entB, 20, 30,
                              &pos, &normal, 1.0f, 1.0f, 0, 0);
               dumpColl(2);
           });
}

DT_TEST(wave85, w85_safe_position,
        "_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_safe)) return;
    script(c,
           {"CPed::SetPedPositionInCar(ENTA)",
            "CGeneral::LimitRadianAngle(3.14159)->3.14159",
            "CMatrix::SetRotateZOnly(PEDMAT,3.14159)",
            "Virt14(ENTA,arg=0)->0",
            "GetIsLineOfSightClear((100.00000,200.00000,10.00000),(101.00000,200.00000,10.00000),1000100)->1",
            "CEntity::CleanUpOldReference(REFOBJ,ENTA+0x6d8,*ref=REFOBJ)",
            "state knock ret=1 ignore=null pedRef180=VEHICLE pedRef6d8=null",
            "veh838=0 veh7a8=0"},
           {"PositionPedOutOfCollision", ":EMPTY"},
           "w85 safe tipe9 shift ref cleanup",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.vehicle, 0x734, 9);
               wr<int32_t>(F.vehicle, 0x838, 77);
               wr<uint8_t>(F.vehicle, 0x7A8, 9);
               wr<float>(F.vehMat, 0x28, -1.0f);
               wr<void*>(F.entA, 0x6D8, F.refObj);
               g_pre.posOkQ.set({0});
               g_pre.losQ.set({1});
               uint8_t ret = f.safe[side](F.event, F.entA);
               dumpKnock(ret);
           });
    script(c,
           {"Virt14(ENTA,arg=0)->0",
            "pedPos=(101.00000,200.00000,10.50000)",
            "state knock ret=1"},
           {"SetPedPositionInCar", "PositionPedOutOfCollision",
            ":EMPTY"},
           "w85 safe weapon49 naik 0.5",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int8_t>(F.event, 0x42, 49);
               g_pre.posOkQ.set({0, 0});
               g_pre.losQ.set({1, 1});
               uint8_t ret = f.safe[side](F.event, F.entA);
               dumpKnock(ret);
           });
    script(c,
           {"Virt14(ENTA,arg=0)->1",
            "pedPos=(101.00000,200.00000,10.60000)",
            "state knock ret=1"},
           {"PositionPedOutOfCollision", ":EMPTY"},
           "w85 safe naik 0.6 sukses",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.posOkQ.set({1, 0});
               g_pre.losQ.set({1});
               uint8_t ret = f.safe[side](F.event, F.entA);
               dumpKnock(ret);
           });
    script(c,
           {"CPed::PositionPedOutOfCollision(ENTA,door=2,VEHICLE,flag=0)->1",
            "pedPos=(101.00000,200.00000,9.40000)",
            "state knock ret=1 ignore=null"},
           {":EMPTY"},
           "w85 safe semua gagal positionout sukses",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.posOkQ.set({1, 1, 1});
               g_pre.outCollQ.set({1});
               uint8_t ret = f.safe[side](F.event, F.entA);
               dumpKnock(ret);
           });
    script(c,
           {"PositionPedOutOfCollision(ENTA,door=2,VEHICLE,flag=0)->0",
            "state knock ret=0 ignore=null",
            "pedFlags=3"},
           {":EMPTY"},
           "w85 safe positionout gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.entA, 0x6D8, F.refObj);
               g_pre.posOkQ.set({1, 1, 1});
               g_pre.outCollQ.set({0});
               uint8_t ret = f.safe[side](F.event, F.entA);
               dumpKnock(ret);
           });
    script(c,
           {"heading=0.00000/0.00000", "state knock ret=1"},
           {"CMatrix::SetRotateZOnly", "PositionPedOutOfCollision",
            ":EMPTY"},
           "w85 safe mat ped null",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.entA, 0x18, nullptr);
               g_pre.posOkQ.set({0});
               g_pre.losQ.set({1});
               uint8_t ret = f.safe[side](F.event, F.entA);
               dumpKnock(ret);
           });
}

DT_TEST(wave85, w85_birds_update, "_ZN6CBirds6UpdateEv") {
    using namespace wave85;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_birds)) return;
    script(c,
           {"state birds num=1",
            "b0=[act=0,activity=0,coors=(100.00000,0.00000,10.00000)",
            "b1=[act=1,activity=1"},
           {"rand()", "GetWaterLevelNoWaves", ":EMPTY"},
           "w85 birds gate area cull move circle",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.currArea = 1;
               F.numBirds = 2;
               seedBird(0, {100.0f, 0.0f, 10.0f},
                        {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
                        40.0f, 0, false);
               seedBird(1, {0.0f, 0.0f, 10.0f},
                        {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f},
                        40.0f, 1, true);
               f.birds[side]();
               dumpBirds();
           });
    script(c,
           {"GetWaterLevelNoWaves(",
            "waterZ=0.00000,a=null,b=null)->0",
            "CBirds::CreateNumberOfBirds((0.45000,44.99775,14.00000),(0.00000,8.00000,14.00000),number=1,type=0,check=1)",
            "state birds num=1"},
           {":EMPTY"},
           "w85 birds spawn seagull",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.camera, 0xE8, 10.0f);
               F.numBirds = 1;
               seedBird(0, {0.0f, 0.0f, 10.0f},
                        {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
                        100.0f, 0, false);
               g_pre.randQ.set({0, 111, 222, 0, 0, 128});
               g_pre.waterLevelQ.set({0});
               f.birds[side]();
               dumpBirds();
           });
    script(c,
           {"GetWaterLevelNoWaves(",
            "waterZ=0.00000,a=null,b=null)->1",
            "CBirds::CreateNumberOfBirds(",
            "number=1,type=1,check=1)",
            "state birds num=2"},
           {":EMPTY"},
           "w85 birds spawn vulture clamp",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.weatherRegion = 4;
               F.numBirds = 2;
               seedBird(0, {0.0f, 0.0f, 10.0f},
                        {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
                        100.0f, 0, false);
               seedBird(1, {1.0f, 0.0f, 10.0f},
                        {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
                        100.0f, 0, false);
               g_pre.randQ.set({65535, 111, 222, 1073741824LL, 1,
                                64});
               g_pre.waterLevelQ.set({1});
               g_pre.waterZVal = 0.0f;
               f.birds[side]();
               dumpBirds();
           });
    script(c,
           {"waterZ=20.00000,a=null,b=null)->1",
            "state birds num=1"},
           {"GetIsLineOfSightClear", ":EMPTY"},
           "w85 birds pigeon terhalang air",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numBirds = 1;
               seedBird(0, {0.0f, 0.0f, 10.0f},
                        {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
                        100.0f, 0, false);
               g_pre.randQ.set({0, 111, 222, 0, 0, 128});
               g_pre.waterLevelQ.set({1});
               g_pre.waterZVal = 20.0f;
               f.birds[side]();
               dumpBirds();
           });
    script(c,
           {"state birds num=1", "b0=[act=1,activity=1"},
           {"rand()", "GetWaterLevelNoWaves", ":EMPTY"},
           "w85 birds gate jam tertutup",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.clockHours = 3;
               F.numBirds = 1;
               seedBird(0, {0.0f, 0.0f, 10.0f},
                        {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f},
                        100.0f, 1, false);
               f.birds[side]();
               dumpBirds();
           });
}
