// Differential A/B wave 86: upgrade parsial gelombang 56 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 9616 byte:
// CWanted::Update,
// cBuoyancy::AddSplashParticles,
// CEventKnockOffBike::CalcForcesAndAnims,
// CShotInfo::Update,
// CAEPoliceScannerAudioEntity::AddAudioEvent,
// CCheckpoint::Render,
// COcclusion::ProcessBeforeRendering,
// CBirds::CreateNumberOfBirds).
// HEAD ba332bc (wave85), verified 12.636/18.265.
// Ukuran: 1116+1160+1196+1196+1204+1204+1220+1320 = 9616.
//
// Asal parsial: kandidat wave85 sesudah cluster 8352.
// Alasan parsialnya sama: pool ped/kendaraan + stats +
// scanner hidup (Wanted Update), sistem fx + audio ped/
// engine hidup (AddSplashParticles), kendaraan/ped/matriks
// hidup (CalcForcesAndAnims), tabel 100 shot + owner ped +
// fire manager/audio hidup (ShotInfo Update), zona + tabel
// crime/area TU + statik scanner + ped pemain hidup
// (PoliceScanner AddAudioEvent), marker 3d + tekstur flag +
// air hidup (Checkpoint Render), daftar occluder + kamera
// hidup (ProcessBeforeRendering), dan LOS dunia + tabel
// burung hidup (CreateNumberOfBirds). Semua alasan itu
// gugur dengan perekam GOT pola wave37-85: 45 sink wajib
// diganti perekam preset/queue/model lewat slot GOT di
// kedua DSO (kandidat nama mangled ledger + awalan "rev_"
// untuk sisi rev; ctor C1/C2 dicoba dua-duanya sebagai
// kandidat nama yang sama; semua slot yang ditemukan
// dipatch) dan 39 global data dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi (CTimer::m_snTimeInMilli-
// seconds/ms_fTimeStep/m_FrameCounter, CCheat::m_aCheats-
// Active, CDarkel::Status, CWeather::WeatherRegion,
// CGame::currArea, CPools::ms_pPedPool/ms_pVehiclePool
// variabel pointer, CWanted::nMaximumWantedLevel, g_fx,
// AudioEngine, gaShotInfo, gFireManager, TheCamera, 11
// statik scanner s_*, C3dMarkers::ms_directionArrows,
// gpFinishFlagTex variabel pointer, 9 statik COcclusion
// aOccluders/aInteriorOccluders/aActiveOccluders/
// NumInteriorOccludersOnMap/NumActiveOccluders/FarAwayList/
// NearbyList/ListWalkThroughFA/PreviousListWalkThroughFA,
// CBirds::aBirds/NumberOfBirds). Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang hilang
// hanya menggagalkan case terkait. Klaim tetap hanya
// simbol yang dipanggil literal pada cabang pembentuk
// badannya.
//
// Tabel TU-local const (crime/area scanner, flock offset
// burung, anim/dir CalcForces, crime value Wanted) adalah
// .rodata kedua sisi dengan nilai sama dan teramati lewat
// slot/anim/level yang ditulis badan; ia tidak dialihkan
// dan tidak diklaim terpisah. Panggilan internal murni/
// tak-diklaim TIDAK dipatch: WorkOutPolicePresence/
// UpdateCrimesQ/ReportCrimeNow/UpdateWantedLevel di
// seberang Wanted Update (badannya jalan, teramati lewat
// perekam stats/vehicle/pool/scanner + state wanted
// fabrikasi) dan OccluderHidesBehind di seberang
// ProcessBeforeRendering (teramati lewat active fabrikasi
// yang ditulis model ProcessOneOccluder). Sebaliknya
// CVector::Normalise DIPATCH sebagai model persis (magSq
// <= 0 -> x=1) agar arah splash/flock teramati, dan
// GetAngleBetweenPoints/LimitAngle adalah model derajat
// atan2/bungkus [-180,180] yang dinyatakan eksplisit.
// Semantik perekam yang memutasi dinyatakan eksplisit:
// FxPrtMult_c ctor menulis 7 float argumennya (halve
// size/life badan terbaca di AddParticle), SprayPaintWorld
// menulis vektor up preset, CalcScreenCoors menulis screen
// + w/h preset, GetWaterLevelNoWaves menulis level preset,
// ProcessOneOccluder menulis DistToCam queue + LinesUsed=1
// + garis fabrikasi (BaseY=-DistToCam) agar cull
// OccluderHidesBehind deterministik, GetWeaponInfo
// mengembalikan info fabrikasi per queue, FindPlayerPed/
// Wanted/Vehicle mengembalikan objek fabrikasi per queue,
// perekam lain hanya mencatat/mengembalikan queue preset.
// Libc sin/cos/atan2/sqrt/pow yang sama di kedua sisi jalan
// apa adanya; rand() DIGANTI perekam queue lewat slot GOT
// "rand" kedua DSO agar urutan/nilai acak persis sama.
// Tidak ada pool/ped/kendaraan/zona/marker/kamera/dunia
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (wanted 0x3A0 crime stride 0x28 di
// +0x38/pursuit +0x2B8/scanner +0x308, pool head
// objects/flags/size +0x00/+0x08/+0x10 ped stride 0x9C8
// type +0x720 vehicle stride 0xC68 flag +0x568/model
// +0x32/type +0x5A, physical moveSpeed +0x68/mat +0x18/
// type +0x5A/intelligence +0x538/playerData +0x540, event
// colSpeed +0x10/colNormal +0x1C/impulse +0x28/dirn
// +0x40/weapon +0x42/vehicle +0x48, ped mass +0xB0/vel
// +0x68/ref +0x180/flags +0x584, kendaraan mass +0xB0/
// type +0x734/subtype +0x738/bikeFlag +0xB94/+0xA08, shot
// stride 0x30 type +0x00/pos +0x04/vel +0x10/radius
// +0x1C/owner +0x20/expiry +0x28/active +0x2C/sprayDone
// +0x2D, owner type +0x5A/intelligence +0x538 near-ped
// [70..85], ped dekat flag +0x585/+0x66, weaponInfo flags
// +0x18/damage +0x22, zona label +0x08/x1..y2 int16
// +0x10..+0x18, scanner slot stride 4 bank/sound int16,
// checkpoint 0x38 type +0x00/id +0x04/colour +0x08/pulse
// +0x0C/rotate +0x0E/pos +0x10/dir +0x1C/pulseFrac +0x28/
// size +0x2C/multiSize +0x34, arrow stride 0x30 active
// +0x00/pos +0x04/size +0x10/normal +0x14/rgba +0x20,
// occluder stride 0x12 centre int16 +0x00/length +0x06/
// width +0x08/next 15-bit +0x10, active stride 0xAC line
// stride 0x14/dist +0x78/linesUsed +0x7A, burung stride
// 0x44 seperti wave85). Perilaku di seberang sink (pool/
// fx/fire/zona/marker/LOS sungguhan) bukan badan fungsi-
// fungsi ini dan tidak diklaim; model-check hadir+absen
// per skrip memastikan kedua sisi yang sama-sama no-op
// tidak lulus diam-diam. Cabang yang sengaja tidak
// dibandingkan: crime type di luar 2..22 pada ReportCrime-
// Now internal, shot owner intelligence null (deref tak
// tercek), checkpoint type-1 gpFinishFlagTex null (deref
// tak tercek), occluder index daftar di luar fabrikasi,
// dan CreateNumberOfBirds number > 6 (indeks flock offset
// melewati tabel).
//
// Ditolak: seluruh daftar hindari wave39-85 tetap
// (CCheat, NVEvent, RwIm2D/CFont sebagai klaim, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL sebagai
// klaim, NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/Shader,
// CGlass/C3dMarkers/CMirrors sebagai klaim, im3dpipe,
// callback traversal Clump/Ped/Models, CustomBuilding,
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
// CalcForcesAndAnims yang dinilai di sini (kelas yang sama
// dengan SetPedSafePosition wave85), HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested
// Init/Fx Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/
// Models/Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// gate/skeleton kecil yang sudah ditolak wave61-85 di
// header file-file itu). Pembanding termurah dinilai
// ulang dari ledger sesudah wave85: cluster ini 8/9616
// adalah 8 simbol jujur terkecil berikutnya; yang
// setara/lebih kecil di antara anggotanya ditolak
// satu-satu: CAEVehicleAudioEntity/CWorld 1100,
// CEventHandler/jpeg 1104, EmuShader/CCarCtrl 1120,
// CEventHandler 1124, CCarCtrl 1128, Clouds 1132,
// CAEStreamingChannel 1136 (keluarga AEStream), CCarCtrl/
// send_tree 1152, CStreaming 1156, CGlass 1168, PadHandler
// Rs/RtPNG 1172, CAEVehicleAudioEntity/CCam/CCarCtrl/
// CWeapon 1180, CAEVehicleAudioEntity 1188,
// DedicatedProcess OpenAL/deflate 1192, CWeapon 1196,
// CEventHandler 1204, CFireManager/CRenderer 1208, jpeg
// 1208, CWorld 1212, CEventDamage 1216 (keluarga Events),
// CCamera/CCarCtrl/CStreaming 1220, _rwOpenGL 1224,
// CRopes 1232, CObject 1240, CCarCtrl 1248, CCam/CWeapon/
// Interior/TextureDatabase 1256, CFileLoader/CGlass/
// MixDirect OpenAL 1268, CCam 1276-1276, CCarCtrl 1296,
// openGLSubmit 1296, CGlass/ES2Shader 1304,
// CEventHandler/LoadTask MP3Bank-ZIP 1308. Berikutnya
// sesudah cluster ini untuk dinilai kejujurannya:
// RpGeometry2dEffectStreamRead 1328, CCarCtrl 1332,
// CRenderer 1332, CStreaming 1332, CAEVehicleAudioEntity
// 1336, CCarCtrl 1336, CFileLoader 1344, CIplStore 1344,
// CAERadioTrackManager 1352, png_image 1356, CCam 1360,
// CFileLoader 1360, CWeapon 1364,
// CAEPedAudioEntity::HandleFootstepEvent 1368.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.562 baris / 1.538 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.554 baris / 1.530 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w86_wanted_update CWanted::Update 0x504F00
//   w86_splash        cBuoyancy::AddSplashParticles
//                     0x6922AC
//   w86_calc_forces   CEventKnockOffBike::
//                     CalcForcesAndAnims 0x448BAC
//   w86_shot_update   CShotInfo::Update 0x7004A8
//   w86_scanner_add   CAEPoliceScannerAudioEntity::
//                     AddAudioEvent 0x479E68
//   w86_checkpoint    CCheckpoint::Render 0x6E8314
//   w86_occlusion     COcclusion::ProcessBeforeRendering
//                     0x6D3290
//   w86_create_birds  CBirds::CreateNumberOfBirds
//                     0x6C1844
//
// Cakupan cabang:
// - Wanted: chase mulai/tick/berhenti+stats, parole
//   kedaluwarsa, decrease drop-2 + crime report + pursuit
//   compact, decrease terblokir region + backoff berubah,
//   presence polisi menahan decrease, crime menaikkan
//   level + scanner.
// - Splash: speed <= 0.05 diam, kendaraan clamp speed +
//   halve, ped wake + audio, ped swim-task skip wake.
// - CalcForces: weapon 49 subtype-10, 0, 53, 54 bikeFlag,
//   dirn 0 lambat, dirn 1 cepat, dirn 3 lambat, dirn asing.
// - Shot: owner invalid dibersihkan, flamethrower cars/
//   world fire, spraycan damage + reflect + frontend,
//   extinguisher padam, expiry + decay + radius tumbuh.
// - Scanner: event/crime gate, zona null/asing, sukses
//   arah + kendaraan warna, swim, busy/disabled/next-time.
// - Checkpoint: type0 clamp air + arrow, type1 sprite,
//   type2 tanpa air, type3 jauh/dekat, type6 alpha wrap,
//   type4, type asing diam, arrow penuh.
// - Occlusion: interior + cull hides, main-map far/near
//   pindah daftar, resume walk, cap 28 active.
// - CreateBirds: seagull, vulture circle/flap besar,
//   pigeon, type asing, LOS terblokir, number 0, slot
//   penuh.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-45 sink wajib + 39 global di
// kedua DSO, nama slot rev-nya, dan tabel TU-local belum
// terverifikasi tanpa run. Integrator: regen cases.inc/
// ledger.inc lewat device-test/tools/gen_includes.py.
// Case yang lulus menaikkan tepat simbol daftarnya; tidak
// ada yang verified karena ditulis.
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

namespace wave86 {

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
    // Wanted + pools.
    alignas(16) unsigned char wanted[0x3A0];
    alignas(16) unsigned char otherWanted[0x3A0];
    alignas(16) unsigned char pedPool[0x20];
    alignas(16) unsigned char vehPool[0x20];
    void* pedPoolPtr;
    void* vehPoolPtr;
    alignas(16) unsigned char pedStorage[4 * 0x9C8];
    alignas(16) unsigned char vehStorage[3 * 0xC68];
    int8_t pedPoolFlags[8];
    int8_t vehPoolFlags[8];
    uint8_t cheats[0x80];
    uint16_t darkel;
    uint16_t weatherRegion;
    int32_t currArea;
    int32_t maxWanted;
    uint32_t timerMs;
    float timeStep;
    uint32_t frameCounter;
    // Splash / CalcForces shared physical+ped+vehicle.
    alignas(16) unsigned char physical[0x600];
    alignas(16) unsigned char physMat[0x40];
    alignas(16) unsigned char intelligence[0x400];
    alignas(16) unsigned char playerData[0xC0];
    alignas(16) unsigned char fxStorage[0x80];
    alignas(16) unsigned char audioEngine[0x40];
    alignas(16) unsigned char event[0x50];
    alignas(16) unsigned char ped[0x800];
    alignas(16) unsigned char vehicle[0xC00];
    alignas(16) unsigned char vehMat[0x40];
    alignas(16) unsigned char other[0x80];
    // ShotInfo.
    alignas(16) unsigned char shots[100 * 0x30];
    alignas(16) unsigned char weaponInfos[4 * 0x40];
    alignas(16) unsigned char fireManager[0x40];
    alignas(16) unsigned char ownerPed[0x600];
    alignas(16) unsigned char ownerMat[0x40];
    alignas(16) unsigned char nearPedA[0x600];
    alignas(16) unsigned char nearPedB[0x600];
    alignas(16) unsigned char nearMat[0x40];
    alignas(16) unsigned char playerPed[0x800];
    // Police scanner statics.
    alignas(16) unsigned char camera[0x100];
    alignas(16) unsigned char zone[0x20];
    uint32_t scanNextTime;
    uint8_t scanDisabled;
    int16_t scanState;
    void* scanControlling;
    int16_t scanFirst[10];
    int16_t scanSecond[10];
    int16_t scanSlotState[5];
    void* scanCurrent;
    uint32_t scanStartTime;
    uint32_t scanAbortTime;
    int16_t scanSection;
    // Checkpoint.
    alignas(16) unsigned char checkpoint[0x38];
    alignas(16) unsigned char arrows[5 * 0x30];
    alignas(16) unsigned char finishTex[0x40];
    alignas(16) unsigned char raster[0x40];
    void* finishTexPtr;
    // Occlusion.
    alignas(16) unsigned char occluders[16 * 0x12];
    alignas(16) unsigned char interiorOccluders[40 * 0x12];
    alignas(16) unsigned char activeOccluders[28 * 0xAC];
    int32_t numInterior;
    int32_t numActive;
    int16_t farList;
    int16_t nearList;
    int16_t walkList;
    int16_t prevWalkList;
    // Birds.
    alignas(16) unsigned char birds[6 * 0x44];
    int32_t numBirds;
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
        {F.wanted, sizeof F.wanted, "WANTED"},
        {F.otherWanted, sizeof F.otherWanted, "OTHERWANTED"},
        {F.pedPool, sizeof F.pedPool, "PEDPOOL"},
        {F.vehPool, sizeof F.vehPool, "VEHPOOL"},
        {F.pedStorage, sizeof F.pedStorage, "PEDSTORAGE"},
        {F.vehStorage, sizeof F.vehStorage, "VEHSTORAGE"},
        {F.physical, sizeof F.physical, "PHYSICAL"},
        {F.physMat, sizeof F.physMat, "PHYSMAT"},
        {F.intelligence, sizeof F.intelligence, "INTEL"},
        {F.playerData, sizeof F.playerData, "PLAYERDATA"},
        {F.fxStorage, sizeof F.fxStorage, "FX"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENGINE"},
        {F.event, sizeof F.event, "EVENT"},
        {F.ped, sizeof F.ped, "PED"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.vehMat, sizeof F.vehMat, "VEHMAT"},
        {F.other, sizeof F.other, "OTHER"},
        {F.shots, sizeof F.shots, "SHOTS"},
        {F.weaponInfos, sizeof F.weaponInfos, "WEAPONINFOS"},
        {F.fireManager, sizeof F.fireManager, "FIREMGR"},
        {F.ownerPed, sizeof F.ownerPed, "OWNERPED"},
        {F.ownerMat, sizeof F.ownerMat, "OWNERMAT"},
        {F.nearPedA, sizeof F.nearPedA, "NEARPEDA"},
        {F.nearPedB, sizeof F.nearPedB, "NEARPEDB"},
        {F.nearMat, sizeof F.nearMat, "NEARMAT"},
        {F.playerPed, sizeof F.playerPed, "PLAYERPED"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.zone, sizeof F.zone, "ZONE"},
        {reinterpret_cast<const unsigned char*>(F.scanFirst),
         sizeof F.scanFirst, "SCANFIRST"},
        {reinterpret_cast<const unsigned char*>(F.scanSecond),
         sizeof F.scanSecond, "SCANSECOND"},
        {F.checkpoint, sizeof F.checkpoint, "CHECKPOINT"},
        {F.arrows, sizeof F.arrows, "ARROWS"},
        {F.finishTex, sizeof F.finishTex, "FINISHTEX"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.occluders, sizeof F.occluders, "OCCLUDERS"},
        {F.interiorOccluders, sizeof F.interiorOccluders,
         "INTOCCLUDERS"},
        {F.activeOccluders, sizeof F.activeOccluders,
         "ACTIVEOCCLUDERS"},
        {F.birds, sizeof F.birds, "BIRDS"},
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
    Queue gangQ;
    Queue vehQ;
    Queue lawQ;
    Queue aliveQ;
    Queue randQ;
    Queue swimQ;
    Queue jetQ;
    Queue isPlayerQ;
    Queue validQ;
    Queue controlQ;
    Queue localDirQ;
    Queue findPedQ;
    Queue extinguishQ;
    Queue sprayQ;
    Queue weaponInfoQ;
    Queue randomQ;
    Queue zoneQ;
    Queue findWantedQ;
    Queue remapQ;
    Queue calcScreenQ;
    Queue waterQ;
    Queue losQ;
    Queue processQ;
    Queue distQ;
    Vec3 coorsPreset{0.0f, 0.0f, 0.0f};
    Vec3 screenPreset{100.0f, 50.0f, 2.0f};
    Vec3 sprayUp{0.0f, 0.0f, 1.0f};
    float waterLevelVal = 0.0f;
    int callCount = 0;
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
// Wanted bersama.
void rec_StatRecord(uint16_t stat, float value) {
    out("CStats::SetNewRecordStat(" + unum(stat) + "," +
        fnum(value) + ")");
}
void rec_StatValue(uint16_t stat, float value) {
    out("CStats::SetStatValue(" + unum(stat) + "," +
        fnum(value) + ")");
}
void rec_StatIncrement(uint16_t stat, float value) {
    out("CStats::IncrementStat(" + unum(stat) + "," +
        fnum(value) + ")");
}
uint8_t rec_GangWar() {
    std::string mark;
    long long v = qnext(g_pre.gangQ, 0, mark);
    out("CGangWars::GangWarFightingGoingOn()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_Forbidden(uint8_t flag) {
    out("CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(" +
        unum(flag) + ")");
}
void* rec_FindVehicle(int32_t player, uint8_t flag) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.vehQ, 0, mark);
    void* ret = v == 1 ? (void*)F.vehicle
                : v == 2 ? (void*)F.other : nullptr;
    out("FindPlayerVehicle(" + num(player) + "," + unum(flag) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
uint8_t rec_LawVehicle(void* self) {
    std::string mark;
    long long v = qnext(g_pre.lawQ, 0, mark);
    out("CVehicle::IsLawEnforcementVehicle(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
Vec3 rec_FindCoors(int32_t player) {
    out("FindPlayerCoors(" + num(player) + ")->" +
        vnum3(g_pre.coorsPreset));
    return g_pre.coorsPreset;
}
uint8_t rec_PedAlive(void* self) {
    std::string mark;
    long long v = qnext(g_pre.aliveQ, 1, mark);
    out("CPed::IsAlive(" + tagPtr(self) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_ScannerAdd(void* self, int32_t eventId, int32_t crime,
                    const Vec3* pos) {
    out("CAEPoliceScannerAudioEntity::AddAudioEvent(" +
        tagPtr(self) + "," + num(eventId) + "," + num(crime) +
        "," + vnum3(*pos) + ")");
}
// Splash / birds bersama.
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
void rec_Normalise(Vec3* self) {
    float magSq = std::fma(self->z, self->z,
                           std::fma(self->x, self->x,
                                    self->y * self->y));
    if (magSq <= 0.0f) {
        self->x = 1.0f;
    } else {
        float inv = 1.0f / std::sqrt(magSq);
        self->x *= inv;
        self->y *= inv;
        self->z *= inv;
    }
    out("CVector::Normalise()->" + vnum3(*self));
}
float rec_LimitAngle(float angle) {
    float v = angle;
    while (v > 180.0f) v -= 360.0f;
    while (v < -180.0f) v += 360.0f;
    out("CGeneral::LimitAngle(" + fnum(angle) + ")->" + fnum(v));
    return v;
}
float rec_AngleBetween(float x1, float y1, float x2, float y2) {
    float v = std::atan2(y2 - y1, x2 - x1) * 57.29577951308232f;
    out("CGeneral::GetAngleBetweenPoints(" + fnum(x1) + "," +
        fnum(y1) + "," + fnum(x2) + "," + fnum(y2) + ")->" +
        fnum(v));
    return v;
}
void* rec_TaskSwim(void* self) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.swimQ, 0, mark);
    void* ret = v ? (void*)F.other : nullptr;
    out("CPedIntelligence::GetTaskSwim(" + tagPtr(self) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_TaskJetPack(void* self) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.jetQ, 0, mark);
    void* ret = v ? (void*)F.other : nullptr;
    out("CPedIntelligence::GetTaskJetPack(" + tagPtr(self) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_PedAudioAdd(void* self, int32_t eventId, float volume,
                     float frequency, void* physical,
                     uint8_t surface, int32_t event2,
                     uint32_t delay) {
    out("CAEPedAudioEntity::AddAudioEvent(" + tagPtr(self) +
        "," + num(eventId) + "," + fnum(volume) + "," +
        fnum(frequency) + "," + tagPtr(physical) + "," +
        unum(surface) + "," + num(event2) + "," + unum(delay) +
        ")");
}
void rec_ReportSplash(void* self, void* physical, float volume,
                      uint8_t flag) {
    out("CAudioEngine::ReportWaterSplash(" + tagPtr(self) +
        "," + tagPtr(physical) + "," + fnum(volume) + "," +
        unum(flag) + ")");
}
// CalcForces.
void rec_ApplyMoveForce(void* self, Vec3 force) {
    out("CPhysical::ApplyMoveForce(" + tagPtr(self) + "," +
        vnum3(force) + ")");
}
uint8_t rec_IsPlayer(void* self) {
    std::string mark;
    long long v = qnext(g_pre.isPlayerQ, 1, mark);
    out("CPed::IsPlayer(" + tagPtr(self) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
// ShotInfo.
uint8_t rec_PedValid(void* self) {
    std::string mark;
    long long v = qnext(g_pre.validQ, 1, mark);
    out("CPed::IsPointerValid(" + tagPtr(self) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
uint8_t rec_PedControl(void* self) {
    std::string mark;
    long long v = qnext(g_pre.controlQ, 1, mark);
    out("CPed::IsPedInControl(" + tagPtr(self) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
int32_t rec_LocalDirection(void* self, const float* dir) {
    std::string mark;
    long long v = qnext(g_pre.localDirQ, 0, mark);
    out("CPed::GetLocalDirection(" + tagPtr(self) + ",(" +
        fnum(dir[0]) + "," + fnum(dir[1]) + "))->" + num(v) +
        mark);
    return (int32_t)v;
}
void* rec_FindPlayerPed(int32_t player) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.findPedQ, 0, mark);
    void* ret = v == 1 ? (void*)F.other
                : v == 2 ? nullptr : (void*)F.playerPed;
    out("FindPlayerPed(" + num(player) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_StartFire(void* self, void* target, void* owner,
                    float radius, uint8_t flag, uint32_t time,
                    int8_t count) {
    out("CFireManager::StartFire(" + tagPtr(self) + "," +
        tagPtr(target) + "," + tagPtr(owner) + "," +
        fnum(radius) + "," + unum(flag) + "," + unum(time) +
        "," + num(count) + ")");
    return nullptr;
}
uint8_t rec_Extinguish(void* self, Vec3 pos, float radius,
                       float volume) {
    std::string mark;
    long long v = qnext(g_pre.extinguishQ, 0, mark);
    out("CFireManager::ExtinguishPointWithWater(" +
        tagPtr(self) + "," + vnum3(pos) + "," + fnum(radius) +
        "," + fnum(volume) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
int32_t rec_SprayPaint(Vec3* pos, Vec3* up, float radius,
                       uint8_t flag) {
    std::string mark;
    long long v = qnext(g_pre.sprayQ, 0, mark);
    *up = g_pre.sprayUp;
    out("CWorld::SprayPaintWorld(" + vnum3(*pos) + ",up=" +
        vnum3(*up) + "," + fnum(radius) + "," + unum(flag) +
        ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_SetCarsOnFire(float x, float y, float z, float radius,
                       void* owner) {
    out("CWorld::SetCarsOnFire(" + fnum(x) + "," + fnum(y) +
        "," + fnum(z) + "," + fnum(radius) + "," +
        tagPtr(owner) + ")");
}
void rec_SetWorldOnFire(float x, float y, float z, float radius,
                        void* owner) {
    out("CWorld::SetWorldOnFire(" + fnum(x) + "," + fnum(y) +
        "," + fnum(z) + "," + fnum(radius) + "," +
        tagPtr(owner) + ")");
}
void rec_FrontendAudio(void* self, int32_t eventId, float a,
                       float b) {
    out("CAudioEngine::ReportFrontendAudioEvent(" +
        tagPtr(self) + "," + num(eventId) + "," + fnum(a) +
        "," + fnum(b) + ")");
}
void rec_GenerateDamage(void* ped, void* owner, int32_t type,
                        int32_t damage, int32_t piece,
                        int32_t direction) {
    out("CWeapon::GenerateDamageEvent(" + tagPtr(ped) + "," +
        tagPtr(owner) + "," + num(type) + "," + num(damage) +
        "," + num(piece) + "," + num(direction) + ")");
}
void* rec_GetWeaponInfo(int32_t type, int8_t skill) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.weaponInfoQ, 0, mark);
    void* ret = F.weaponInfos + (v & 3) * 0x40;
    out("CWeaponInfo::GetWeaponInfo(" + num(type) + "," +
        num(skill) + ")->" + tagPtr(ret) + mark);
    return ret;
}
// Police scanner.
int32_t rec_RandomRange(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = qnext(g_pre.randomQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) +
        "," + num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void* rec_FindZone(const Vec3* pos, uint8_t flag) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.zoneQ, 1, mark);
    void* ret = v ? (void*)F.zone : nullptr;
    out("CTheZones::FindSmallestZoneForPosition(" +
        vnum3(*pos) + "," + unum(flag) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_FindWanted(int32_t player) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.findWantedQ, 1, mark);
    void* ret = v ? (void*)F.otherWanted : (void*)F.wanted;
    out("FindPlayerWanted(" + num(player) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_RemapIndex(void* self) {
    std::string mark;
    long long v = qnext(g_pre.remapQ, -1, mark);
    out("CVehicle::GetRemapIndex(" + tagPtr(self) + ")->" +
        num(v) + mark);
    return (int32_t)v;
}
// Checkpoint.
void* rec_PlaceMarker(uint64_t id, uint16_t type, Vec3* pos,
                      float size, uint8_t r, uint8_t g, uint8_t b,
                      uint8_t a, uint16_t pulsePeriod,
                      float pulseFraction, int16_t rotateRate,
                      float nx, float ny, float nz, uint8_t flag) {
    out("C3dMarkers::PlaceMarker(" + unum(id) + "," + unum(type) +
        "," + vnum3(*pos) + "," + fnum(size) + ",rgba=(" +
        unum(r) + "," + unum(g) + "," + unum(b) + "," + unum(a) +
        ")," + unum(pulsePeriod) + "," + fnum(pulseFraction) +
        "," + num(rotateRate) + ",n=(" + fnum(nx) + "," +
        fnum(ny) + "," + fnum(nz) + ")," + unum(flag) + ")");
    return nullptr;
}
uint8_t rec_CalcScreen(const Vec3* pos, Vec3* screen, float* w,
                       float* h, uint8_t checkFar,
                       uint8_t checkNear) {
    std::string mark;
    long long v = qnext(g_pre.calcScreenQ, 1, mark);
    *screen = g_pre.screenPreset;
    *w = 4.0f;
    *h = 2.0f;
    out("CSprite::CalcScreenCoors(" + vnum3(*pos) +
        ",screen=" + vnum3(*screen) + ",w=" + fnum(*w) +
        ",h=" + fnum(*h) + "," + unum(checkFar) + "," +
        unum(checkNear) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_Sprite(float x, float y, float z, float sizeX,
                float sizeY, uint8_t r, uint8_t g, uint8_t b,
                int16_t intensity, float rhw, uint8_t alpha,
                uint8_t flipU, uint8_t flipV, float u1, float u2) {
    out("CSprite::RenderOneXLUSprite(" + fnum(x) + "," + fnum(y) +
        "," + fnum(z) + "," + fnum(sizeX) + "," + fnum(sizeY) +
        ",rgb=(" + unum(r) + "," + unum(g) + "," + unum(b) +
        ")," + num(intensity) + "," + fnum(rhw) + "," +
        unum(alpha) + "," + unum(flipU) + "," + unum(flipV) +
        "," + fnum(u1) + "," + fnum(u2) + ")");
}
uint8_t rec_WaterNoWaves(float x, float y, float z, float* level,
                         float* big, float* small) {
    std::string mark;
    long long v = qnext(g_pre.waterQ, 0, mark);
    if (v) *level = g_pre.waterLevelVal;
    out("CWaterLevel::GetWaterLevelNoWaves(" + fnum(x) + "," +
        fnum(y) + "," + fnum(z) + ",level=" + fnum(*level) +
        ",big=" + tagPtr(big) + ",small=" + tagPtr(small) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
int32_t rec_RenderState(int32_t state, void* value) {
    uintptr_t v = reinterpret_cast<uintptr_t>(value);
    std::string shown = v < 0x10000 ? unum(v) : tagPtr(value);
    out("RwRenderStateSet(" + num(state) + "," + shown + ")");
    return 1;
}
// Occlusion: model ProcessOneOccluder.
uint8_t rec_ProcessOne(void* self, void* active) {
    std::string mark;
    std::string mark2;
    long long v = qnext(g_pre.processQ, 1, mark);
    long long dist = qnext(g_pre.distQ, 10, mark2);
    ++g_pre.callCount;
    if (v) {
        std::memset(active, 0, 0xAC);
        wr<float>(active, 0x04, -(float)dist); // line0 BaseY
        wr<float>(active, 0x08, 1.0f);        // line0 DeltaX
        wr<float>(active, 0x10, 1.0f);        // line0 Length
        wr<int16_t>(active, 0x78, (int16_t)dist);
        wr<int8_t>(active, 0x7A, 1);
    }
    out("COccluder::ProcessOneOccluder#" +
        num(g_pre.callCount) + "(" + tagPtr(self) + "," +
        tagPtr(active) + ",dist=" + num(dist) + ")->" + num(v) +
        mark + mark2);
    return (uint8_t)v;
}
// Birds.
uint8_t rec_LineOfSight(const Vec3* a, const Vec3* b, uint8_t f1,
                        uint8_t f2, uint8_t f3, uint8_t f4,
                        uint8_t f5, uint8_t f6, uint8_t f7) {
    std::string mark;
    long long v = qnext(g_pre.losQ, 1, mark);
    out("CWorld::GetIsLineOfSightClear(" + vnum3(*a) + "," +
        vnum3(*b) + "," + unum(f1) + unum(f2) + unum(f3) +
        unum(f4) + unum(f5) + unum(f6) + unum(f7) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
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
    std::memset(&F, 0, sizeof F);
    F.timerMs = 10000;
    F.timeStep = 1.0f;
    F.frameCounter = 0;
    F.maxWanted = 9200;
    F.pedPoolPtr = F.pedPool;
    F.vehPoolPtr = F.vehPool;
    wr<void*>(F.pedPool, 0x00, F.pedStorage);
    wr<void*>(F.pedPool, 0x08, F.pedPoolFlags);
    wr<int32_t>(F.pedPool, 0x10, 4);
    wr<void*>(F.vehPool, 0x00, F.vehStorage);
    wr<void*>(F.vehPool, 0x08, F.vehPoolFlags);
    wr<int32_t>(F.vehPool, 0x10, 3);
    for (int i = 0; i < 8; ++i) {
        F.pedPoolFlags[i] = -1;
        F.vehPoolFlags[i] = -1;
    }
    wr<float>(F.wanted, 0x14, 1.0f); // multiplier
    // Physical/ped/vehicle bersama.
    seedMat(F.physMat, {10.0f, 20.0f, 30.0f});
    wr<void*>(F.physical, 0x18, F.physMat);
    wr<float>(F.physical, 0x08, 10.0f);
    wr<float>(F.physical, 0x0C, 20.0f);
    wr<float>(F.physical, 0x10, 30.0f);
    wr<void*>(F.physical, 0x538, F.intelligence);
    wr<void*>(F.physical, 0x540, F.playerData);
    wr<float>(F.playerData, 0xAC, 7.5f);
    wr<void*>(F.fxStorage, 0x68, F.fxStorage + 0x68);
    wr<void*>(F.fxStorage, 0x70, F.fxStorage + 0x70);
    seedMat(F.vehMat, {1.0f, 2.0f, 3.0f});
    wr<void*>(F.vehicle, 0x18, F.vehMat);
    wr<float>(F.ped, 0xB0, 70.0f);
    wr<float>(F.vehicle, 0xB0, 1400.0f);
    wr<void*>(F.event, 0x48, F.vehicle);
    // ShotInfo: owner + near peds + weapon infos.
    seedMat(F.ownerMat, {0.0f, 0.0f, 0.0f});
    wr<void*>(F.ownerPed, 0x18, F.ownerMat);
    wr<uint8_t>(F.ownerPed, 0x5A, 3);
    wr<void*>(F.ownerPed, 0x538, F.intelligence);
    seedMat(F.nearMat, {1.0f, 0.0f, 0.0f});
    wr<void*>(F.nearPedA, 0x18, F.nearMat);
    wr<void*>(F.nearPedB, 0x18, F.nearMat);
    for (int i = 0; i < 4; ++i)
        wr<int16_t>(F.weaponInfos + i * 0x40, 0x22, 7);
    // Scanner: zone ALDEA, bounds -100..100.
    std::memcpy(F.zone + 0x08, "ALDEA\0\0\0", 8);
    wr<int16_t>(F.zone, 0x10, -100);
    wr<int16_t>(F.zone, 0x12, -100);
    wr<int16_t>(F.zone, 0x16, 100);
    wr<int16_t>(F.zone, 0x18, 100);
    for (int i = 0; i < 10; ++i) {
        F.scanFirst[i] = -9;
        F.scanSecond[i] = -9;
    }
    for (int i = 0; i < 5; ++i) F.scanSlotState[i] = -9;
    // Checkpoint bawaan.
    wr<uint16_t>(F.checkpoint, 0x00, 4);
    wr<uint32_t>(F.checkpoint, 0x04, 77);
    F.checkpoint[0x08] = 10;
    F.checkpoint[0x09] = 20;
    F.checkpoint[0x0A] = 30;
    F.checkpoint[0x0B] = 200;
    wr<uint16_t>(F.checkpoint, 0x0C, 1000);
    wr<int16_t>(F.checkpoint, 0x0E, 5);
    wr<float>(F.checkpoint, 0x10, 1.0f);
    wr<float>(F.checkpoint, 0x14, 2.0f);
    wr<float>(F.checkpoint, 0x18, 3.0f);
    wr<float>(F.checkpoint, 0x1C, 0.0f);
    wr<float>(F.checkpoint, 0x20, 1.0f);
    wr<float>(F.checkpoint, 0x24, 0.0f);
    wr<float>(F.checkpoint, 0x28, 0.25f);
    wr<float>(F.checkpoint, 0x2C, 2.0f);
    wr<float>(F.checkpoint, 0x34, 3.0f);
    wr<void*>(F.finishTex, 0x00, F.raster);
    F.finishTexPtr = F.finishTex;
    // Occlusion: daftar kosong, next -1.
    F.farList = -1;
    F.nearList = -1;
    F.walkList = -1;
    F.prevWalkList = -1;
    for (int i = 0; i < 16; ++i)
        wr<int16_t>(F.occluders + i * 0x12, 0x10, -1);
    for (int i = 0; i < 40; ++i)
        wr<int16_t>(F.interiorOccluders + i * 0x12, 0x10, -1);
    // Birds: nilai basi teramati.
    for (int i = 0; i < 6; ++i) {
        unsigned char* bird = F.birds + i * 0x44;
        wr<float>(bird, 0x00, 100.0f + i);
        wr<float>(bird, 0x04, 200.0f + i);
        wr<float>(bird, 0x08, 300.0f + i);
        wr<float>(bird, 0x30, 9.0f);
        bird[0x39] = 1;
        bird[0x3C] = 2;
    }
}
void dumpWanted() {
    Fixture& F = g_fix[g_side];
    std::string line = "wanted n=" +
        num(rd<int32_t>(F.wanted, 0x00)) +
        " paroleN=" + num(rd<int32_t>(F.wanted, 0x04)) +
        " lastDec=" + unum(rd<uint32_t>(F.wanted, 0x08)) +
        " lastChange=" + unum(rd<uint32_t>(F.wanted, 0x0C)) +
        " paroleTime=" + unum(rd<uint32_t>(F.wanted, 0x10)) +
        " cops=" + unum(F.wanted[0x18]) +
        " maxCops=" + unum(F.wanted[0x19]) +
        " maxCars=" + unum(F.wanted[0x1A]) +
        " chance=" + unum(rd<uint16_t>(F.wanted, 0x1C)) +
        " flags=" + unum(F.wanted[0x1E]) +
        " chase=" + unum(rd<uint32_t>(F.wanted, 0x20)) +
        " chaseCounter=" + unum(rd<uint32_t>(F.wanted, 0x24)) +
        " counting=" + unum(F.wanted[0x28]) +
        " level=" + num(rd<int32_t>(F.wanted, 0x2C)) +
        " paroleLevel=" + num(rd<int32_t>(F.wanted, 0x30)) +
        " storedBackOff=" + unum(F.wanted[0x398]) + " crimes=[";
    for (int i = 0; i < 4; ++i) {
        unsigned char* crime = F.wanted + 0x38 + i * 0x28;
        if (i) line += ";";
        line += num(rd<int32_t>(crime, 0x00)) + "/" +
                unum(crime[0x20]) + "/" + unum(crime[0x21]);
    }
    line += "] pursuit=[";
    for (int i = 0; i < 10; ++i) {
        if (i) line += ";";
        line += tagPtr(rd<void*>(F.wanted, 0x2B8 + i * 8));
    }
    out(line + "]");
}
void seedCrime(int idx, int32_t type, uint32_t timeQ,
               Vec3 pos, uint8_t reported, uint8_t dontCare) {
    Fixture& F = g_fix[g_side];
    unsigned char* crime = F.wanted + 0x38 + idx * 0x28;
    wr<int32_t>(crime, 0x00, type);
    wr<uint64_t>(crime, 0x08, 1000 + idx);
    wr<uint32_t>(crime, 0x10, timeQ);
    wr<float>(crime, 0x14, pos.x);
    wr<float>(crime, 0x18, pos.y);
    wr<float>(crime, 0x1C, pos.z);
    crime[0x20] = reported;
    crime[0x21] = dontCare;
}
void dumpShot(int idx) {
    Fixture& F = g_fix[g_side];
    unsigned char* shot = F.shots + idx * 0x30;
    out("shot" + num(idx) + " type=" +
        num(rd<int32_t>(shot, 0x00)) + " pos=" +
        vnum(reinterpret_cast<const float*>(shot + 0x04)) +
        " vel=" +
        vnum(reinterpret_cast<const float*>(shot + 0x10)) +
        " radius=" + fnum(rd<float>(shot, 0x1C)) + " owner=" +
        tagPtr(rd<void*>(shot, 0x20)) + " expiry=" +
        fnum(rd<float>(shot, 0x28)) + " active=" +
        unum(shot[0x2C]) + " sprayDone=" + unum(shot[0x2D]));
}
void seedShot(int idx, int32_t type, Vec3 pos, Vec3 vel,
              float radius, void* owner, float expiry) {
    Fixture& F = g_fix[g_side];
    unsigned char* shot = F.shots + idx * 0x30;
    wr<int32_t>(shot, 0x00, type);
    wr<float>(shot, 0x04, pos.x);
    wr<float>(shot, 0x08, pos.y);
    wr<float>(shot, 0x0C, pos.z);
    wr<float>(shot, 0x10, vel.x);
    wr<float>(shot, 0x14, vel.y);
    wr<float>(shot, 0x18, vel.z);
    wr<float>(shot, 0x1C, radius);
    wr<void*>(shot, 0x20, owner);
    wr<float>(shot, 0x28, expiry);
    shot[0x2C] = 1;
}
void dumpScanner() {
    Fixture& F = g_fix[g_side];
    std::string line = "scanner state=" + num(F.scanState) +
        " next=" + unum(F.scanNextTime) +
        " disabled=" + unum(F.scanDisabled) + " controlling=" +
        tagPtr(F.scanControlling) + " current=" +
        tagPtr(F.scanCurrent) + " start=" +
        unum(F.scanStartTime) + " abort=" +
        unum(F.scanAbortTime) + " section=" +
        num(F.scanSection) + " first=[";
    for (int i = 0; i < 5; ++i) {
        if (i) line += ";";
        line += num(F.scanFirst[i * 2]) + "/" +
                num(F.scanFirst[i * 2 + 1]);
    }
    line += "] second=[";
    for (int i = 0; i < 5; ++i) {
        if (i) line += ";";
        line += num(F.scanSecond[i * 2]) + "/" +
                num(F.scanSecond[i * 2 + 1]);
    }
    line += "] slotState=[";
    for (int i = 0; i < 5; ++i) {
        if (i) line += ";";
        line += num(F.scanSlotState[i]);
    }
    out(line + "]");
}
void dumpCheckpoint() {
    Fixture& F = g_fix[g_side];
    std::string line = "checkpoint pos=" +
        vnum(reinterpret_cast<const float*>(F.checkpoint + 0x10)) +
        " arrows=[";
    for (int i = 0; i < 5; ++i) {
        unsigned char* arrow = F.arrows + i * 0x30;
        if (i) line += ";";
        line += unum(arrow[0x00]) + ":" +
                vnum(reinterpret_cast<const float*>(arrow + 0x04)) +
                "/" + fnum(rd<float>(arrow, 0x10)) + "/" +
                vnum(reinterpret_cast<const float*>(arrow + 0x14)) +
                "/" + num(rd<int32_t>(arrow, 0x20)) + "," +
                num(rd<int32_t>(arrow, 0x24)) + "," +
                num(rd<int32_t>(arrow, 0x28)) + "," +
                num(rd<int32_t>(arrow, 0x2C));
    }
    out(line + "]");
}
void seedOccluder(unsigned char* base, int idx, int16_t cx,
                  int16_t cy, int16_t cz, int16_t next) {
    unsigned char* occ = base + idx * 0x12;
    wr<int16_t>(occ, 0x00, cx);
    wr<int16_t>(occ, 0x02, cy);
    wr<int16_t>(occ, 0x04, cz);
    wr<int16_t>(occ, 0x10, next & 0x7FFF);
}
void dumpOcclusion() {
    Fixture& F = g_fix[g_side];
    std::string line = "occlusion numActive=" + num(F.numActive) +
        " far=" + num(F.farList) + " near=" + num(F.nearList) +
        " walk=" + num(F.walkList) + " prevWalk=" +
        num(F.prevWalkList) + " next=[";
    for (int i = 0; i < 6; ++i) {
        if (i) line += ";";
        int16_t raw = rd<int16_t>(F.occluders + i * 0x12, 0x10);
        int32_t next = raw & 0x7FFF;
        if (next & 0x4000) next -= 0x8000;
        line += num(next);
    }
    line += "] active=[";
    for (int i = 0; i < F.numActive && i < 6; ++i) {
        unsigned char* active = F.activeOccluders + i * 0xAC;
        if (i) line += ";";
        line += num(rd<int16_t>(active, 0x78)) + "/" +
                num(rd<int8_t>(active, 0x7A));
    }
    out(line + "]");
}
void dumpBirds() {
    Fixture& F = g_fix[g_side];
    std::string line = "birds num=" + num(F.numBirds) + " [";
    for (int i = 0; i < 6; ++i) {
        unsigned char* bird = F.birds + i * 0x44;
        if (i) line += ";";
        line += unum(bird[0x3F]) + ":" +
                vnum(reinterpret_cast<const float*>(bird)) + "/" +
                vnum(reinterpret_cast<const float*>(bird + 0x0C)) +
                "/" +
                vnum(reinterpret_cast<const float*>(bird + 0x18)) +
                "/ori=" + fnum(rd<float>(bird, 0x24)) +
                "/start=" + unum(rd<uint32_t>(bird, 0x28)) +
                "/flap=" + unum(rd<uint32_t>(bird, 0x2C)) +
                "/scale=" + fnum(rd<float>(bird, 0x30)) +
                "/range=" + fnum(rd<float>(bird, 0x34)) +
                "/act=" + unum(bird[0x38]) + "/rgb=" +
                unum(bird[0x39]) + "," + unum(bird[0x3A]) + "," +
                unum(bird[0x3B]) + "/wing=" + unum(bird[0x3C]) +
                "," + unum(bird[0x3D]) + "," + unum(bird[0x3E]) +
                "/circle=" + unum(bird[0x40]);
    }
    out(line + "]");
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

constexpr uint32_t kM_wanted = 1u << 0;
constexpr uint32_t kM_splash = 1u << 1;
constexpr uint32_t kM_calc = 1u << 2;
constexpr uint32_t kM_shot = 1u << 3;
constexpr uint32_t kM_scanner = 1u << 4;
constexpr uint32_t kM_checkpoint = 1u << 5;
constexpr uint32_t kM_occlusion = 1u << 6;
constexpr uint32_t kM_birds = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN6CStats16SetNewRecordStatEtf", nullptr,
     reinterpret_cast<void*>(&rec_StatRecord), kM_wanted},
    {"_ZN6CStats12SetStatValueEtf", nullptr,
     reinterpret_cast<void*>(&rec_StatValue), kM_wanted},
    {"_ZN6CStats13IncrementStatEtf", nullptr,
     reinterpret_cast<void*>(&rec_StatIncrement), kM_wanted},
    {"_ZN9CGangWars22GangWarFightingGoingOnEv", nullptr,
     reinterpret_cast<void*>(&rec_GangWar), kM_wanted},
    {"_ZN10CGameLogic43SetPlayerWantedLevelForForbiddenTerritoriesEb",
     nullptr, reinterpret_cast<void*>(&rec_Forbidden), kM_wanted},
    {"_Z17FindPlayerVehicleib", nullptr,
     reinterpret_cast<void*>(&rec_FindVehicle), kM_wanted},
    {"_ZNK8CVehicle23IsLawEnforcementVehicleEv", nullptr,
     reinterpret_cast<void*>(&rec_LawVehicle), kM_wanted},
    {"_Z15FindPlayerCoorsi", nullptr,
     reinterpret_cast<void*>(&rec_FindCoors),
     kM_wanted | kM_checkpoint},
    {"_ZNK4CPed7IsAliveEv", nullptr,
     reinterpret_cast<void*>(&rec_PedAlive), kM_wanted},
    {"_ZN27CAEPoliceScannerAudioEntity13AddAudioEventEi10eCrimeTypeRK7CVector",
     nullptr, reinterpret_cast<void*>(&rec_ScannerAdd), kM_wanted},
    {"_ZN11FxPrtMult_cC1Efffffff", "_ZN11FxPrtMult_cC2Efffffff",
     reinterpret_cast<void*>(&rec_FxPrtMultCtor), kM_splash},
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
     nullptr, reinterpret_cast<void*>(&rec_FxAddParticle),
     kM_splash},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_splash | kM_calc | kM_birds},
    {"_ZN7CVector9NormaliseEv", nullptr,
     reinterpret_cast<void*>(&rec_Normalise),
     kM_splash | kM_birds},
    {"_ZN8CGeneral10LimitAngleEf", nullptr,
     reinterpret_cast<void*>(&rec_LimitAngle), kM_splash},
    {"_ZN8CGeneral21GetAngleBetweenPointsEffff", nullptr,
     reinterpret_cast<void*>(&rec_AngleBetween), kM_splash},
    {"_ZNK16CPedIntelligence11GetTaskSwimEv", nullptr,
     reinterpret_cast<void*>(&rec_TaskSwim),
     kM_splash | kM_scanner},
    {"_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij",
     nullptr, reinterpret_cast<void*>(&rec_PedAudioAdd),
     kM_splash},
    {"_ZN12CAudioEngine17ReportWaterSplashEP9CPhysicalfh", nullptr,
     reinterpret_cast<void*>(&rec_ReportSplash), kM_splash},
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_ApplyMoveForce), kM_calc},
    {"_ZNK4CPed8IsPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_IsPlayer), kM_calc},
    {"_ZN4CPed14IsPointerValidEv", nullptr,
     reinterpret_cast<void*>(&rec_PedValid), kM_shot},
    {"_ZN4CPed14IsPedInControlEv", nullptr,
     reinterpret_cast<void*>(&rec_PedControl), kM_shot},
    {"_ZN4CPed17GetLocalDirectionERK9CVector2D", nullptr,
     reinterpret_cast<void*>(&rec_LocalDirection), kM_shot},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed),
     kM_shot | kM_scanner},
    {"_ZN12CFireManager9StartFireEP7CEntityS1_fhja", nullptr,
     reinterpret_cast<void*>(&rec_StartFire), kM_shot},
    {"_ZN12CFireManager24ExtinguishPointWithWaterE7CVectorff",
     nullptr, reinterpret_cast<void*>(&rec_Extinguish), kM_shot},
    {"_ZN6CWorld15SprayPaintWorldERK7CVectorS1_fb",
     "_ZN6CWorld15SprayPaintWorldER7CVectorS1_fb",
     reinterpret_cast<void*>(&rec_SprayPaint), kM_shot},
    {"_ZN6CWorld13SetCarsOnFireEffffP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_SetCarsOnFire), kM_shot},
    {"_ZN6CWorld14SetWorldOnFireEffffP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_SetWorldOnFire), kM_shot},
    {"_ZN12CAudioEngine24ReportFrontendAudioEventEiff", nullptr,
     reinterpret_cast<void*>(&rec_FrontendAudio), kM_shot},
    {"_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi",
     nullptr, reinterpret_cast<void*>(&rec_GenerateDamage),
     kM_shot},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", nullptr,
     reinterpret_cast<void*>(&rec_GetWeaponInfo), kM_shot},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_RandomRange), kM_scanner},
    {"_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
     nullptr, reinterpret_cast<void*>(&rec_FindZone), kM_scanner},
    {"_Z16FindPlayerWantedi", nullptr,
     reinterpret_cast<void*>(&rec_FindWanted), kM_scanner},
    {"_ZNK16CPedIntelligence14GetTaskJetPackEv", nullptr,
     reinterpret_cast<void*>(&rec_TaskJetPack), kM_scanner},
    {"_ZN8CVehicle13GetRemapIndexEv", nullptr,
     reinterpret_cast<void*>(&rec_RemapIndex), kM_scanner},
    {"_ZN10C3dMarkers11PlaceMarkerEytR7CVectorfhhhhtfsfffb",
     nullptr, reinterpret_cast<void*>(&rec_PlaceMarker),
     kM_checkpoint},
    {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb", nullptr,
     reinterpret_cast<void*>(&rec_CalcScreen), kM_checkpoint},
    {"_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff", nullptr,
     reinterpret_cast<void*>(&rec_Sprite), kM_checkpoint},
    {"_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_", nullptr,
     reinterpret_cast<void*>(&rec_WaterNoWaves), kM_checkpoint},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderState), kM_checkpoint},
    {"_ZN9COccluder18ProcessOneOccluderEP15CActiveOccluder",
     nullptr, reinterpret_cast<void*>(&rec_ProcessOne),
     kM_occlusion},
    {"_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
     nullptr, reinterpret_cast<void*>(&rec_LineOfSight), kM_birds},
};

using WantedFn = void (*)(void*);
using SplashFn = void (*)(void*, void*, Vec3, Vec3, Vec3, uint8_t);
using CalcFn = int32_t (*)(void*, void*);
using ShotFn = void (*)();
using ScannerFn = void (*)(void*, int32_t, int32_t, const Vec3*);
using CheckpointFn = void (*)(void*);
using OcclusionFn = void (*)();
using BirdsFn = void (*)(Vec3, Vec3, int32_t, int32_t, uint8_t);
struct Fns {
    WantedFn wanted[2];
    SplashFn splash[2];
    CalcFn calc[2];
    ShotFn shot[2];
    ScannerFn scanner[2];
    CheckpointFn checkpoint[2];
    OcclusionFn occlusion[2];
    BirdsFn birds[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN7CWanted6UpdateEv", f.wanted[0], f.wanted[1]) ||
        !c.pair("_ZN9cBuoyancy18AddSplashParticlesEP9CPhysical7CVectorS2_S2_h",
                f.splash[0], f.splash[1]) ||
        !c.pair("_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed",
                f.calc[0], f.calc[1]) ||
        !c.pair("_ZN9CShotInfo6UpdateEv", f.shot[0], f.shot[1]) ||
        !c.pair("_ZN27CAEPoliceScannerAudioEntity13AddAudioEventEi10eCrimeTypeRK7CVector",
                f.scanner[0], f.scanner[1]) ||
        !c.pair("_ZN11CCheckpoint6RenderEv", f.checkpoint[0],
                f.checkpoint[1]) ||
        !c.pair("_ZN10COcclusion22ProcessBeforeRenderingEv",
                f.occlusion[0], f.occlusion[1]) ||
        !c.pair("_ZN6CBirds19CreateNumberOfBirdsE7CVectorS0_iib",
                f.birds[0], f.birds[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.wanted[side]);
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
                    (std::string("w86 slot GOT ") +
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
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_wanted | kM_shot | kM_scanner},
            {"_ZN6CCheat15m_aCheatsActiveE",
             "_ZN6CCheat14m_aCheatsActiveE", (void*)F.cheats,
             kM_wanted},
            {"_ZN7CDarkel6StatusE", nullptr, (void*)&F.darkel,
             kM_wanted},
            {"_ZN8CWeather13WeatherRegionE", nullptr,
             (void*)&F.weatherRegion, kM_wanted},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_wanted | kM_occlusion},
            {"_ZN6CPools11ms_pPedPoolE",
             "_ZN6CPools14ms_pPedPoolE", (void*)&F.pedPoolPtr,
             kM_wanted},
            {"_ZN6CPools15ms_pVehiclePoolE",
             "_ZN6CPools18ms_pVehiclePoolE", (void*)&F.vehPoolPtr,
             kM_wanted},
            {"_ZN7CWanted19nMaximumWantedLevelE",
             "_ZN7CWanted20nMaximumWantedLevelE",
             (void*)&F.maxWanted, kM_wanted},
            {"g_fx", nullptr, (void*)F.fxStorage, kM_splash},
            {"AudioEngine", nullptr, (void*)F.audioEngine,
             kM_splash | kM_shot},
            {"gaShotInfo", nullptr, (void*)F.shots, kM_shot},
            {"_ZN6CTimer12ms_fTimeStepE", nullptr,
             (void*)&F.timeStep, kM_shot},
            {"_ZN6CTimer14m_FrameCounterE", nullptr,
             (void*)&F.frameCounter, kM_shot},
            {"gFireManager", nullptr, (void*)F.fireManager,
             kM_shot},
            {"TheCamera", nullptr, (void*)F.camera,
             kM_scanner | kM_occlusion},
            {"_ZN27CAEPoliceScannerAudioEntity28s_NextNewScannerDialogueTimeE",
             nullptr, (void*)&F.scanNextTime, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity18s_bScannerDisabledE",
             nullptr, (void*)&F.scanDisabled, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity23s_nScannerPlaybackStateE",
             nullptr, (void*)&F.scanState, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity16s_pPSControllingE",
             nullptr, (void*)&F.scanControlling, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity18s_ScannerSlotFirstE",
             nullptr, (void*)F.scanFirst, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity19s_ScannerSlotSecondE",
             nullptr, (void*)F.scanSecond, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity11s_SlotStateE",
             nullptr, (void*)F.scanSlotState, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity15s_pCurrentSlotsE",
             nullptr, (void*)&F.scanCurrent, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity20s_nPlaybackStartTimeE",
             nullptr, (void*)&F.scanStartTime, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity20s_nAbortPlaybackTimeE",
             nullptr, (void*)&F.scanAbortTime, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity17s_nSectionPlayingE",
             nullptr, (void*)&F.scanSection, kM_scanner},
            {"_ZN10C3dMarkers18ms_directionArrowsE", nullptr,
             (void*)F.arrows, kM_checkpoint},
            {"gpFinishFlagTex", nullptr, (void*)&F.finishTexPtr,
             kM_checkpoint},
            {"_ZN10COcclusion10aOccludersE", nullptr,
             (void*)F.occluders, kM_occlusion},
            {"_ZN10COcclusion18aInteriorOccludersE", nullptr,
             (void*)F.interiorOccluders, kM_occlusion},
            {"_ZN10COcclusion16aActiveOccludersE", nullptr,
             (void*)F.activeOccluders, kM_occlusion},
            {"_ZN10COcclusion25NumInteriorOccludersOnMapE", nullptr,
             (void*)&F.numInterior, kM_occlusion},
            {"_ZN10COcclusion18NumActiveOccludersE", nullptr,
             (void*)&F.numActive, kM_occlusion},
            {"_ZN10COcclusion11FarAwayListE", nullptr,
             (void*)&F.farList, kM_occlusion},
            {"_ZN10COcclusion10NearbyListE", nullptr,
             (void*)&F.nearList, kM_occlusion},
            {"_ZN10COcclusion17ListWalkThroughFAE", nullptr,
             (void*)&F.walkList, kM_occlusion},
            {"_ZN10COcclusion25PreviousListWalkThroughFAE", nullptr,
             (void*)&F.prevWalkList, kM_occlusion},
            {"_ZN6CBirds6aBirdsE", nullptr, (void*)F.birds,
             kM_birds},
            {"_ZN6CBirds13NumberOfBirdsE", nullptr,
             (void*)&F.numBirds, kM_birds},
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
                    (std::string("w86 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w86 GOT patch sink+global sisa-kecil");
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

} // namespace wave86

// ------------------------------------------------------------- cases
DT_TEST(wave86, w86_wanted_update, "_ZN7CWanted6UpdateEv") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_wanted)) return;
    script(c, {"counting=1", "chase=0"}, {"SetNewRecordStat"},
           "w86 wanted chase mulai", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.wanted, 0x2C, 5);
               wr<int32_t>(F.wanted, 0x00, 2500);
               wr<uint32_t>(F.wanted, 0x08, 10000);
               f.wanted[side](F.wanted);
               dumpWanted();
           });
    script(c, {"chase=8", "chaseCounter=9500"}, {"SetStatValue"},
           "w86 wanted chase tick", [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 9500;
               wr<int32_t>(F.wanted, 0x2C, 6);
               wr<uint32_t>(F.wanted, 0x20, 7);
               wr<uint32_t>(F.wanted, 0x24, 8000);
               F.wanted[0x28] = 1;
               wr<uint32_t>(F.wanted, 0x08, 9500);
               f.wanted[side](F.wanted);
               dumpWanted();
           });
    script(c, {"CStats::SetNewRecordStat(51,37.00000)",
               "CStats::SetStatValue(52,37.00000)", "counting=0"},
           {}, "w86 wanted chase berhenti", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.wanted, 0x2C, 2);
               wr<uint32_t>(F.wanted, 0x20, 37);
               F.wanted[0x28] = 1;
               wr<uint32_t>(F.wanted, 0x08, 10000);
               wr<uint32_t>(F.wanted, 0x10, 0);
               wr<int32_t>(F.wanted, 0x04, 500);
               wr<int32_t>(F.wanted, 0x30, 3);
               F.timerMs = 30000;
               wr<uint32_t>(F.wanted, 0x08, 30000);
               f.wanted[side](F.wanted);
               dumpWanted();
           });
    script(c, {"FindPlayerVehicle(-1,0)->null",
               "CStats::IncrementStat(131,0.00000)",
               "SetPlayerWantedLevelForForbiddenTerritories(1)",
               "n=203", "crimes=[2/1/0;0/1/0", "cops=2"},
           {"AddAudioEvent"}, "w86 wanted decrease+crime",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.wanted, 0x2C, 2);
               wr<int32_t>(F.wanted, 0x00, 200);
               wr<uint32_t>(F.wanted, 0x08, 8000);
               F.weatherRegion = 0;
               g_pre.vehQ.set({0});
               g_pre.gangQ.set({0, 0});
               // Cop jauh di pool ped, kendaraan pool kosong.
               F.pedPoolFlags[0] = 0;
               unsigned char* cop = F.pedStorage;
               wr<int32_t>(cop, 0x720, 6);
               wr<float>(cop, 0x08, 100.0f);
               g_pre.aliveQ.set({1});
               seedCrime(0, 2, 9400, {1.0f, 2.0f, 3.0f}, 0, 0);
               seedCrime(1, 3, 0, {0.0f, 0.0f, 0.0f}, 1, 0);
               F.wanted[0x18] = 9;
               wr<void*>(F.wanted, 0x2B8, F.pedStorage);
               wr<void*>(F.wanted, 0x2C8,
                         F.pedStorage + 0x9C8);
               f.wanted[side](F.wanted);
               dumpWanted();
           });
    script(c, {"lastDec=10000", "maxCops=0", "storedBackOff=1"},
           {"FindPlayerVehicle"}, "w86 wanted decrease terblokir",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.wanted, 0x2C, 3);
               wr<int32_t>(F.wanted, 0x00, 600);
               wr<uint32_t>(F.wanted, 0x08, 8000);
               F.weatherRegion = 1;
               F.wanted[0x1E] = 1; // PoliceBackOff
               f.wanted[side](F.wanted);
               dumpWanted();
           });
    script(c, {"CPed::IsAlive(PEDSTORAGE)->1", "n=200",
               "lastDec=8000"},
           {"SetPlayerWantedLevelForForbiddenTerritories"},
           "w86 wanted presence menahan", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.wanted, 0x2C, 2);
               wr<int32_t>(F.wanted, 0x00, 200);
               wr<uint32_t>(F.wanted, 0x08, 8000);
               F.weatherRegion = 4;
               g_pre.vehQ.set({0});
               F.pedPoolFlags[0] = 0;
               unsigned char* cop = F.pedStorage;
               wr<int32_t>(cop, 0x720, 6);
               wr<float>(cop, 0x08, 5.0f);
               g_pre.aliveQ.set({1});
               f.wanted[side](F.wanted);
               dumpWanted();
           });
    script(c, {"CAEPoliceScannerAudioEntity::AddAudioEvent("
               "WANTED+0x308,164,12,(4.00000,5.00000,6.00000))",
               "level=3"},
           {}, "w86 wanted crime scanner", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.wanted, 0x2C, 1);
               wr<int32_t>(F.wanted, 0x00, 60);
               wr<uint32_t>(F.wanted, 0x08, 8000);
               F.weatherRegion = 1;
               g_pre.vehQ.set({0});
               g_pre.gangQ.set({0, 0});
               seedCrime(0, 12, 9400, {4.0f, 5.0f, 6.0f}, 0, 0);
               f.wanted[side](F.wanted);
               dumpWanted();
           });
}

DT_TEST(wave86, w86_splash,
        "_ZN9cBuoyancy18AddSplashParticlesEP9CPhysical7CVectorS2_S2_h") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_splash)) return;
    script(c, {}, {"FxSystem_c::AddParticle", "ReportWaterSplash"},
           "w86 splash lambat diam", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.physical, 0x68, 0.03f);
               wr<uint8_t>(F.physical, 0x5A, 2);
               f.splash[side](F.other, F.physical,
                              {0.0f, 0.0f, 0.0f},
                              {1.0f, 0.0f, 0.0f},
                              {1.0f, 0.0f, 0.0f}, 0);
               out("splash-done");
           });
    script(c, {"FxSystem_c::AddParticle(FX+0x70",
               "CAudioEngine::ReportWaterSplash(AUDIOENGINE,"
               "PHYSICAL,-100.00000,0)"},
           {"GetTaskSwim"}, "w86 splash kendaraan halve",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.physical, 0x68, 0.3f);
               wr<float>(F.physical, 0x6C, 0.4f);
               wr<uint8_t>(F.physical, 0x5A, 2);
               g_pre.randQ.set({0, 1073741824, 2147483647});
               f.splash[side](F.other, F.physical,
                              {0.0f, 0.0f, 0.0f},
                              {1.0f, 0.0f, 0.0f},
                              {0.0f, 1.0f, 0.0f}, 1);
               out("splash-done");
           });
    script(c, {"FxSystem_c::AddParticle(FX+0x68",
               "CAEPedAudioEntity::AddAudioEvent(PHYSICAL+0x198,"
               "76,0.00000,1.00000,null,0,0,0)"},
           {}, "w86 splash ped wake", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.physical, 0x68, 0.08f);
               wr<uint8_t>(F.physical, 0x5A, 3);
               g_pre.randQ.set({0});
               g_pre.swimQ.set({0});
               f.splash[side](F.other, F.physical,
                              {0.0f, 0.0f, 0.0f},
                              {0.0f, 0.0f, 0.0f},
                              {1.0f, 0.0f, 0.0f}, 0);
               out("splash-done");
           });
    script(c, {"CPedIntelligence::GetTaskSwim(INTEL)->OTHER",
               "ReportWaterSplash"},
           {"FX+0x68", "CAEPedAudioEntity"},
           "w86 splash ped swim skip", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.physical, 0x6C, 0.08f);
               wr<uint8_t>(F.physical, 0x5A, 3);
               g_pre.randQ.set({0});
               g_pre.swimQ.set({1});
               f.splash[side](F.other, F.physical,
                              {0.0f, 0.0f, 0.0f},
                              {0.0f, 0.0f, 0.0f},
                              {0.0f, 1.0f, 0.0f}, 0);
               out("splash-done");
           });
}

DT_TEST(wave86, w86_calc_forces,
        "_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_calc)) return;
    auto seedEvent = [](Fixture& F, int8_t weapon, int8_t dirn) {
        wr<float>(F.event, 0x10, 1.0f);
        wr<float>(F.event, 0x14, 2.0f);
        wr<float>(F.event, 0x18, 3.0f);
        wr<float>(F.event, 0x1C, 0.0f);
        wr<float>(F.event, 0x20, 1.0f);
        wr<float>(F.event, 0x24, 0.0f);
        wr<float>(F.event, 0x28, 10.0f);
        F.event[0x40] = (uint8_t)dirn;
        F.event[0x42] = (uint8_t)weapon;
    };
    auto dumpCalc = [](Fixture& F, int32_t ret) {
        out("calc ret=" + num(ret) + " pedVel=" +
            vnum(reinterpret_cast<const float*>(F.ped + 0x68)) +
            " ref=" + tagPtr(rd<void*>(F.ped, 0x180)) +
            " flags=" + unum(rd<uint64_t>(F.ped, 0x584)));
    };
    script(c, {"CPhysical::ApplyMoveForce(PED,",
               "CPed::IsPlayer(PED)->1", "calc ret=24"},
           {}, "w86 calc weapon49", [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 49, 2);
               wr<int32_t>(F.vehicle, 0x734, 0);
               wr<int32_t>(F.vehicle, 0x738, 10);
               g_pre.randQ.set({1073741824});
               g_pre.isPlayerQ.set({1});
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
    script(c, {"calc ret=191"}, {"ApplyMoveForce"},
           "w86 calc weapon0", [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 0, 0);
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
    script(c, {"calc ret=120"}, {"ApplyMoveForce"},
           "w86 calc weapon53", [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 53, 0);
               wr<float>(F.vehicle, 0x68, 5.0f);
               wr<float>(F.vehicle, 0x6C, 10.0f);
               wr<float>(F.vehicle, 0x70, 15.0f);
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
    script(c, {"calc ret=106", "flags=0"}, {"IsPlayer"},
           "w86 calc weapon54 bikeflag", [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 54, 2);
               wr<int32_t>(F.vehicle, 0x734, 9);
               F.vehicle[0xA08] = 1;
               g_pre.randQ.set({0});
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
    script(c, {"calc ret=106"}, {}, "w86 calc dirn0 lambat",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 50, 0);
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
    script(c, {"calc ret=25"}, {}, "w86 calc dirn1 cepat",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 51, 1);
               wr<float>(F.vehicle, 0x68, 1.0f);
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
    script(c, {"calc ret=23"}, {}, "w86 calc dirn3 lambat",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 52, 3);
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
    script(c, {"calc ret=15"}, {"ApplyMoveForce"},
           "w86 calc dirn asing", [&](int side) {
               Fixture& F = g_fix[side];
               seedEvent(F, 50, 9);
               wr<float>(F.vehicle, 0x68, 1.0f);
               dumpCalc(F, f.calc[side](F.event, F.ped));
           });
}

DT_TEST(wave86, w86_shot_update, "_ZN9CShotInfo6UpdateEv") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_shot)) return;
    script(c, {"CPed::IsPointerValid(OWNERPED)->0", "owner=null"},
           {"GetWeaponInfo"}, "w86 shot owner invalid",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedShot(0, 37, {0.0f, 0.0f, 0.0f},
                        {1.0f, 0.0f, 0.0f}, 1.0f, F.ownerPed,
                        20000.0f);
               F.shots[0x2C] = 0;
               g_pre.validQ.set({0});
               f.shot[side]();
               dumpShot(0);
           });
    script(c, {"CWorld::SetCarsOnFire(1.00000,2.00000,3.00000,"
               "4.00000,OWNERPED)",
               "CWorld::SetWorldOnFire(1.00000,2.00000,3.00000,"
               "0.10000,OWNERPED)"},
           {"StartFire"}, "w86 shot flamethrower",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedShot(0, 37, {0.0f, 2.0f, 3.0f},
                        {1.0f, 0.0f, 0.0f}, 1.0f, F.ownerPed,
                        20000.0f);
               g_pre.validQ.set({1});
               g_pre.weaponInfoQ.set({0});
               f.shot[side]();
               dumpShot(0);
           });
    script(c, {"CWeapon::GenerateDamageEvent(NEARPEDA,OWNERPED,"
               "41,7,3,2)",
               "CWorld::SprayPaintWorld(",
               "ReportFrontendAudioEvent(AUDIOENGINE,43"},
           {"StartFire"}, "w86 shot spraycan",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedShot(0, 41, {0.0f, 0.0f, 0.0f},
                        {1.0f, 0.0f, 0.0f}, 2.0f, F.ownerPed,
                        20000.0f);
               wr<void*>(F.intelligence, 85 * 8, F.nearPedA);
               g_pre.validQ.set({1, 1});
               g_pre.controlQ.set({1});
               g_pre.localDirQ.set({2});
               g_pre.weaponInfoQ.set({0});
               g_pre.sprayQ.set({2});
               g_pre.findPedQ.set({0});
               // Owner adalah player ped untuk frontend.
               wr<void*>(F.shots, 0x20, F.playerPed);
               wr<uint8_t>(F.playerPed, 0x5A, 3);
               wr<void*>(F.playerPed, 0x538, F.intelligence);
               wr<void*>(F.playerPed, 0x18, F.ownerMat);
               f.shot[side]();
               dumpShot(0);
           });
    script(c, {"CFireManager::ExtinguishPointWithWater(FIREMGR,",
               "sprayDone=1"},
           {"SprayPaintWorld"}, "w86 shot extinguisher",
           [&](int side) {
               seedShot(0, 42, {0.0f, 0.0f, 0.0f},
                        {0.0f, 1.0f, 0.0f}, 1.5f, nullptr,
                        20000.0f);
               g_pre.weaponInfoQ.set({0});
               g_pre.extinguishQ.set({1});
               f.shot[side]();
               dumpShot(0);
           });
    script(c, {"active=0", "radius=2.07500"},
           {}, "w86 shot expiry decay radius", [&](int side) {
               Fixture& F = g_fix[side];
               seedShot(0, 37, {0.0f, 0.0f, 0.0f},
                        {1.0f, 0.0f, 0.0f}, 2.0f, nullptr,
                        5000.0f);
               wr<int32_t>(F.weaponInfos, 0x18, 0x90000);
               g_pre.weaponInfoQ.set({0});
               f.shot[side]();
               dumpShot(0);
           });
    script(c, {"CFireManager::StartFire(FIREMGR,NEARPEDA,"
               "OWNERPED,0.80000,1,7000,100)"},
           {"GenerateDamageEvent"}, "w86 shot fire near ped",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedShot(0, 37, {0.0f, 0.0f, 0.0f},
                        {0.0f, 0.0f, 0.0f}, 2.0f, F.ownerPed,
                        20000.0f);
               wr<void*>(F.intelligence, 85 * 8, F.nearPedA);
               wr<void*>(F.intelligence, 84 * 8, F.nearPedB);
               F.nearPedB[0x585] = 1; // skip
               g_pre.validQ.set({1, 1, 1});
               g_pre.controlQ.set({1});
               g_pre.weaponInfoQ.set({0});
               f.shot[side]();
               dumpShot(0);
           });
}

DT_TEST(wave86, w86_scanner_add,
        "_ZN27CAEPoliceScannerAudioEntity13AddAudioEventEi10eCrimeTypeRK7CVector") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_scanner)) return;
    auto seedPlayer = []() {
        g_pre.findWantedQ.set({0, 1});
        g_pre.findPedQ.set({0});
    };
    script(c, {"scanner state=0"}, {"GetRandomNumberInRange"},
           "w86 scanner event gate", [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{0.0f, 0.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 163, 2, &pos);
               dumpScanner();
           });
    script(c, {"scanner state=0"}, {"FindSmallestZone"},
           "w86 scanner crime gate", [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{0.0f, 0.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 164, 23, &pos);
               dumpScanner();
           });
    script(c, {"FindSmallestZoneForPosition((0.00000,0.00000,"
               "0.00000),1)->null"},
           {"FindPlayerWanted"}, "w86 scanner zona null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randomQ.set({1});
               g_pre.zoneQ.set({0});
               Vec3 pos{0.0f, 0.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 164, 2, &pos);
               dumpScanner();
           });
    script(c, {"scanner state=0"}, {"FindPlayerWanted"},
           "w86 scanner zona asing", [&](int side) {
               Fixture& F = g_fix[side];
               std::memcpy(F.zone + 0x08, "ZZZZZ\0\0\0", 8);
               g_pre.randomQ.set({0});
               g_pre.zoneQ.set({1});
               Vec3 pos{0.0f, 0.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 164, 2, &pos);
               dumpScanner();
           });
    script(c, {"state=2", "controlling=WANTED+0x308",
               "current=SCANFIRST", "start=12000", "abort=15000"},
           {}, "w86 scanner sukses kendaraan", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlayer();
               g_pre.randomQ.set({2});
               g_pre.zoneQ.set({1});
               F.playerPed[0x585] = 1;
               wr<void*>(F.playerPed, 0x708, F.vehicle);
               F.vehicle[0x248] = 0; // type 0
               F.vehicle[0x574] = 1; // colour
               g_pre.remapQ.set({-1});
               Vec3 pos{60.0f, 60.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 164, 2, &pos);
               dumpScanner();
           });
    script(c, {"second=[150/7;-1/-1;-1/-1;-1/-1;150/2]"},
           {}, "w86 scanner swim", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlayer();
               g_pre.randomQ.set({0});
               g_pre.zoneQ.set({1});
               wr<void*>(F.playerPed, 0x538, F.intelligence);
               g_pre.swimQ.set({1});
               Vec3 pos{0.0f, 0.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 164, 3, &pos);
               dumpScanner();
           });
    script(c, {"state=5"}, {"controlling=WANTED"},
           "w86 scanner busy", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlayer();
               g_pre.randomQ.set({0});
               g_pre.zoneQ.set({1});
               wr<void*>(F.playerPed, 0x538, F.intelligence);
               g_pre.swimQ.set({0});
               g_pre.jetQ.set({0});
               F.scanState = 5;
               Vec3 pos{0.0f, 0.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 164, 2, &pos);
               dumpScanner();
           });
    script(c, {"state=0", "controlling=null"}, {},
           "w86 scanner disabled next-time", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlayer();
               g_pre.randomQ.set({0});
               g_pre.zoneQ.set({1});
               wr<void*>(F.playerPed, 0x538, F.intelligence);
               g_pre.swimQ.set({0});
               g_pre.jetQ.set({1});
               F.scanNextTime = 20000;
               Vec3 pos{0.0f, 0.0f, 0.0f};
               f.scanner[side](F.wanted + 0x308, 164, 2, &pos);
               dumpScanner();
           });
}

DT_TEST(wave86, w86_checkpoint, "_ZN11CCheckpoint6RenderEv") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_checkpoint)) return;
    script(c, {"C3dMarkers::PlaceMarker(77,2,(1.00000,2.00000,"
               "5.00000),3.00000,rgba=(10,20,30,200),1000,"
               "0.25000,1,n=(0.00000,0.00000,0.00000),0)",
               "checkpoint pos=(1.00000,2.00000,5.00000)"},
           {}, "w86 checkpoint type0 clamp arrow",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 0);
               F.arrows[0x00] = 1;
               g_pre.waterQ.set({1});
               g_pre.waterLevelVal = 5.0f;
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {"RwRenderStateSet(1,RASTER)",
               "CSprite::RenderOneXLUSprite(100.00000,50.00000,"
               "2.00000,4.00000,2.00000,rgb=(10,20,30),255,"
               "0.50000,200,0,0,0.00000,0.00000)",
               "RwRenderStateSet(1,0)"},
           {}, "w86 checkpoint type1 sprite", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 1);
               g_pre.waterQ.set({0});
               g_pre.calcScreenQ.set({1});
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {"PlaceMarker(77,2,"}, {"RenderOneXLUSprite"},
           "w86 checkpoint type2 kering", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 2);
               g_pre.waterQ.set({1});
               g_pre.waterLevelVal = 1.0f;
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {"FindPlayerCoors(-1)->(100.00000,0.00000,0.00000)",
               "PlaceMarker(77,4,"},
           {}, "w86 checkpoint type3 jauh", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 3);
               g_pre.coorsPreset = {100.0f, 0.0f, 0.0f};
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {}, {"PlaceMarker"}, "w86 checkpoint type3 dekat",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 3);
               g_pre.coorsPreset = {2.0f, 2.0f, 3.0f};
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {"rgba=(10,20,30,184)", "rgba=(10,20,30,168)",
               "rgba=(10,20,30,152)", "rgba=(10,20,30,200)"},
           {}, "w86 checkpoint type6 alpha wrap",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 6);
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {"PlaceMarker(77,4,(1.00000,2.00000,3.00000),"
               "2.00000,rgba=(10,20,30,200),1000,0.25000,5,"
               "n=(0.00000,1.00000,0.00000),0)"},
           {}, "w86 checkpoint type4", [&](int side) {
               Fixture& F = g_fix[side];
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {}, {"PlaceMarker", "GetWaterLevelNoWaves"},
           "w86 checkpoint type asing", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 257);
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
    script(c, {"PlaceMarker(77,2,"}, {},
           "w86 checkpoint arrow penuh", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.checkpoint, 0x00, 0);
               for (int i = 0; i < 5; ++i)
                   F.arrows[i * 0x30] = 1;
               g_pre.waterQ.set({0});
               f.checkpoint[side](F.checkpoint);
               dumpCheckpoint();
           });
}

DT_TEST(wave86, w86_occlusion,
        "_ZN10COcclusion22ProcessBeforeRenderingEv") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_occlusion)) return;
    script(c, {"COccluder::ProcessOneOccluder#1(INTOCCLUDERS,"
               "ACTIVEOCCLUDERS,dist=10)->1",
               "numActive=1"},
           {}, "w86 occlusion interior cull", [&](int side) {
               Fixture& F = g_fix[side];
               F.currArea = 1;
               F.numInterior = 3;
               g_pre.processQ.set({1, 0, 1});
               g_pre.distQ.set({10, 99, 5});
               f.occlusion[side]();
               dumpOcclusion();
           });
    script(c, {"numActive=4", "far=3", "near=2"},
           {}, "w86 occlusion main-map pindah", [&](int side) {
               Fixture& F = g_fix[side];
               F.currArea = 0;
               seedOccluder(F.occluders, 0, 40, 0, 0, 1);
               seedOccluder(F.occluders, 1, 4000, 0, 0, 2);
               seedOccluder(F.occluders, 2, 80, 0, 0, -1);
               seedOccluder(F.occluders, 3, 4000, 0, 0, -1);
               F.farList = 0;
               F.nearList = 3;
               g_pre.processQ.set({1, 1, 1, 1});
               g_pre.distQ.set({30, 20, 10, 40});
               f.occlusion[side]();
               dumpOcclusion();
           });
    script(c, {"walk=-1", "prevWalk=1"},
           {}, "w86 occlusion resume walk", [&](int side) {
               Fixture& F = g_fix[side];
               F.currArea = 0;
               seedOccluder(F.occluders, 0, 4000, 0, 0, 1);
               seedOccluder(F.occluders, 1, 4000, 0, 0, -1);
               F.farList = 0;
               F.walkList = 1;
               F.prevWalkList = 0;
               f.occlusion[side]();
               dumpOcclusion();
           });
    script(c, {"ProcessOneOccluder#28", "numActive=28"},
           {"ProcessOneOccluder#29"}, "w86 occlusion cap28",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.currArea = 1;
               F.numInterior = 30;
               std::vector<long long> results;
               std::vector<long long> dists;
               for (int i = 0; i < 28; ++i) {
                   results.push_back(1);
                   dists.push_back(100 - i);
               }
               g_pre.processQ.set(results);
               g_pre.distQ.set(dists);
               f.occlusion[side]();
               dumpOcclusion();
           });
}

DT_TEST(wave86, w86_create_birds,
        "_ZN6CBirds19CreateNumberOfBirdsE7CVectorS0_iib") {
    using namespace wave86;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_birds)) return;
    script(c, {"birds num=2", "range=45.00000"},
           {}, "w86 birds seagull", [&](int side) {
               g_pre.randQ.set({10, 100, 200, 1073741824,
                                20, 50, 60, 0});
               f.birds[side]({0.0f, 0.0f, 10.0f},
                             {10.0f, 0.0f, 10.0f}, 2, 0, 0);
               dumpBirds();
           });
    script(c, {"birds num=1", "range=80.00000", "flap=1000000",
               "circle=1"},
           {}, "w86 birds vulture", [&](int side) {
               g_pre.randQ.set({5, 1073741824, 4, 8});
               f.birds[side]({0.0f, 0.0f, 10.0f},
                             {0.0f, 10.0f, 10.0f}, 1, 1, 0);
               dumpBirds();
           });
    script(c, {"birds num=1", "range=40.00000"},
           {}, "w86 birds pigeon", [&](int side) {
               g_pre.randQ.set({7, 65, 66, 0});
               f.birds[side]({0.0f, 0.0f, 10.0f},
                             {10.0f, 10.0f, 10.0f}, 1, 2, 0);
               dumpBirds();
           });
    script(c, {"birds num=1", "scale=9.00000"},
           {}, "w86 birds type asing", [&](int side) {
               g_pre.randQ.set({3});
               f.birds[side]({1.0f, 2.0f, 3.0f},
                             {2.0f, 2.0f, 3.0f}, 1, 9, 0);
               dumpBirds();
           });
    script(c, {"GetIsLineOfSightClear", "birds num=0"},
           {}, "w86 birds LOS terblokir", [&](int side) {
               g_pre.losQ.set({0});
               f.birds[side]({1.0f, 2.0f, 3.0f},
                             {2.0f, 2.0f, 3.0f}, 1, 0, 1);
               dumpBirds();
           });
    script(c, {"birds num=0"}, {"rand()->"},
           "w86 birds number nol", [&](int side) {
               f.birds[side]({0.0f, 0.0f, 0.0f},
                             {1.0f, 0.0f, 0.0f}, 0, 0, 0);
               dumpBirds();
           });
    script(c, {"birds num=6"}, {"rand()->"},
           "w86 birds slot penuh", [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 6; ++i)
                   F.birds[i * 0x44 + 0x3F] = 1;
               F.numBirds = 6;
               f.birds[side]({0.0f, 0.0f, 0.0f},
                             {1.0f, 0.0f, 0.0f}, 2, 0, 0);
               dumpBirds();
           });
}
