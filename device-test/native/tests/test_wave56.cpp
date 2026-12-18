// Differential A/B wave 56: upgrade parsial gelombang 26 --
// cluster CCam kecil (8 simbol, 4.448 byte:
// Process_Cam_TwoPlayer_TestLOSs/
// IsTimeToExitThisDWCineyCamMode/Get_TwoPlayer_AimVector/
// GetCoreDataForDWCineyCamMode/
// Process_SpecialFixedForSyphon/Finalise_DW_CineyCams/
// Process_AttachedCam/ProcessDWBustedCam1).
// HEAD ce3d424 (wave55), verified 12.636/18.265.
//
// Asal parsial: proposals/coremath/g03-ccam.md memberi
// kedelapan simbol ini kelas P (LOS dunia kosong, fake
// Players/entity/modelinfo, weapon skill/info bersama,
// AvoidTheGeometry, RwCamera/hand-shaker DW, water level,
// clump/hierarchy animasi + LOS busted). Alasan itu gugur
// dengan perekam GOT pola wave37-55: 20 sink diganti
// perekam preset/queue lewat slot GOT di kedua DSO (slot
// rev "rev_<mangled>", fallback nama polos, keduanya
// dipatch bila dua-duanya ada; semua slot bernama sama
// dipatch), dan 22 global data (TheCamera, CWorld::Players,
// CWorld::pIgnoreEntity, gCurCamColVars, gbExitCam,
// gMovieCamMin/MaxDist, gDWCineyCamEndTime,
// CTimer m_snTimeInMilliseconds/m_FrameCounter,
// DWCineyCamLastPos/Up/Right/Fwd/Fov/NearClip,
// gLastFrameProcessedDWCineyCam, Scene, gHandShaker,
// CModelInfo::ms_modelInfoPtrs, CDraw::ms_fAspectRatio,
// CTimeCycle::m_CurrentColours) dialihkan lewat slot
// GOT-nya ke storage fabrikasi per sisi. Setup per case
// hanya mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Tidak ada
// dunia/player/audio/render hidup: semua yang disentuh
// badan adalah log perekam + storage fabrikasi (CCam
// 0x228, TheCamera 0xDB0, target/ped 0xA00, vehicle,
// Players, modelinfo/colmodel, Scene/RwCamera,
// hand-shaker, colours, weaponinfo, clump/hierarchy/
// matrices, sphere/colpoint). Panggilan self yang menjadi
// sink (GetVectorsReadyForRW, CacheLastSettingsDWCineyCam)
// dipatch sebagai perekam dan TIDAK diklaim file ini.
// CVector::Normalise/CrossProduct/Multiply3x3 dan
// atan2/sin/cos/tan/sqrt TIDAK dipatch: implementasi tiap
// sisi (inline atau call) / libm bersama jalan apa adanya,
// hasilnya teramati lewat state. Semantik perekam yang
// memutasi dinyatakan eksplisit: AvoidTheGeometry menulis
// Source preset (atau membiarkan, mode per skrip),
// GetVectorsReadyForRW menulis Up=(0,0,1) saja,
// CacheLastSettings menulis DWCineyCamLast* dari
// Front/Up/Source/FOV cam + Right=Cross(Front,Up) +
// near-clip preset, CHandShaker::Process menulis faktor
// roll + matriks preset (identitas/permutasi) ke
// gHandShaker, CColSphere::Set menulis radius/centre/
// surface/piece/lighting ke sphere fabrikasi,
// ProcessLineOfSight menulis colPoint + entity preset,
// GetWaterLevel menulis level preset, SetRotateZOnly
// menulis marker sudut di pad matriks +0x0C, rand
// mengembalikan queue preset. Perekam lain hanya
// mengembalikan preset (skill/weaponinfo/find-target/
// bound-centre/hierarchy/index/matrix-array/LOS) atau
// mencatat saja. Perilaku di seberang sink (LOS dunia,
// geometri kamera, weapon, water, animasi sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op/gagal seeding tidak lulus diam-diam.
// Statik fungsi ProcessDWBustedCam1 (bKickOffBustedText/
// offsetPosAt2) tidak bisa di-seed: urutan panggilan per
// sisi identik sehingga evolusinya paralel, dan
// gTimeDWBustedCamStarted diasumsikan BSS 0 kedua sisi
// (tidak pernah ditulis badan ini; beda nilai awal akan
// terbaca sebagai beda state, bukan lulus diam-diam).
//
// Ditolak: seluruh daftar hindari wave39-55 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl, RQES2, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested
// Init, loader Init_overlay, sisa CObject/CCarCtrl/
// CCamera besar, LoadPathSplines. Pembanding termurah
// dinilai ulang dari ledger (subset 8 simbol terkecil per
// class, di luar daftar hindari): subset byte lebih kecil
// CWeapon 8/1.880, CShadows 8/3.428, CPhysical 8/3.500
// dan CAEVehicleAudioEntity 8/4.288 ditolak biaya
// adapter-nya (efek senjata/global, render shadow, pool
// entity, pad/kamera/surface/cuaca/radio/FxSystem per
// simbol -- bukan satu fixture), sedangkan cluster CCam
// ini 8/4.448 satu fixture kamera (subset 8 terkecil CCam
// terhitung ulang dari ledger; wave55 menyebut pembanding
// CCam 8/4.856, subset ini lebih kecil dari angka itu).
// Sisa CCam yang TIDAK diambil: Process_* mode besar,
// LookBehind/LookRight/RotCamIfInFrontCar,
// Process_Cam_TwoPlayer*/Separate_Cars, DW wrapper
// Heli/CamMan/Birdy/PlaneSpotter/PlaneCam1-3, FlyBy --
// gelombang berikutnya. Simbol CCam kelas L proposal
// sudah diklaim gelombang sebelumnya, tidak diambil ulang.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.776 nama unik di luar 7 nama
// mangled duplikat / 1.821 baris; sesudah file ini 1.768
// nama / 1.813 baris), dipanggil literal di body case-nya
// pada cabang pembentuk badannya:
//   w56_test_los
//     CCam::Process_Cam_TwoPlayer_TestLOSs 0x4B4210
//   w56_is_time_exit
//     CCam::IsTimeToExitThisDWCineyCamMode 0x4C0B74
//   w56_aim_vector
//     CCam::Get_TwoPlayer_AimVector 0x4B4864
//   w56_get_core_data
//     CCam::GetCoreDataForDWCineyCamMode 0x4C02E4
//   w56_syphon
//     CCam::Process_SpecialFixedForSyphon 0x4A7EDC
//   w56_finalise_dw
//     CCam::Finalise_DW_CineyCams 0x4C06EC
//   w56_attached_cam
//     CCam::Process_AttachedCam 0x4ABD34
//   w56_busted_cam
//     CCam::ProcessDWBustedCam1 0x4B3074
//
// Cakupan cabang:
// - TestLOSs: LOS bersih dua pemain true, hit pemain 0
//   berhenti satu panggilan, hit pemain 1 false,
//   gCurCamColVars=5, posisi transform vs m_pMat, bools
//   LOS eksak.
// - IsTimeExit: mode di luar 20..28, gbExitCam slot,
//   dist di bawah min/di atas max/tepat min/tepat max,
//   slot 0 vs 8 (min/max beda), waktu lewat end,
//   checkLos false tanpa LOS, LOS blocked/bersih dengan
//   pIgnoreEntity=target selama panggilan lalu null.
// - AimVector: target ditemukan (out dari Source),
//   tidak ditemukan (Front/X/Y/aspect/FOV, FOV 0),
//   kendaraan driver orang lain -> ped 1, driver sendiri
//   tetap ped 0, indeks senjata negatif, range=2x
//   weaponinfo teramati perekam.
// - GetCoreData: cabang m_pMat (kolom right/forward/up
//   beda semua, targetPos dari matriks) vs heading
//   (heading 0 eksak, heading miring), velocity/speed
//   3-4-5, angular 6-8-10, model index memilih
//   modelinfo/colmodel radius, sphere surface/piece/
//   lighting eksak.
// - Syphon: Source/fudge/Front/FOV eksak sumbu, Avoid
//   menulis vs membiarkan Source, target null/bukan ped/
//   tanpa other-entity tanpa weapon, weaponinfo null/
//   flag bit1/flag ped bit2/tipe 0, heading atan2 nol
//   eksak + miring, m_pMat SetRotateZOnly+UpdateRwMatrix
//   vs transform heading+UpdateRwMatrix sederhana,
//   rwObject null.
// - Finalise: Front sumbu eksak roll 0, Front vertikal
//   perbaikan 0,0001, Front nol quirk Normalise, roll
//   miring, shakeScale 0 vs faktor/matrik permutasi
//   hand-shaker, near-clip 0,4, Cache DW globals,
//   gLastFrameProcessed dari frame counter.
// - Attached: offset matriks identitas vs permutasi,
//   looking-at-vector, Front vertikal quirk right,
//   water false/true di bawah/di atas level, blur
//   underwater skala 1 dan skala limit, FOV 70,
//   pIgnoreEntity dinolkan, target via m_pMat.
// - Busted: rand di atas/bawah ambang firstFrame,
//   target null/bukan ped, ped null, LOS firstFrame
//   gagal return false tanpa clear flag, LOS non-first
//   gagal Source dipulihkan tetap true, t clamp 1 dan
//   t setengah, head dari matrices indeks preset,
//   flag target bit 0x80 dibersihkan, bools LOS dua
//   cabang eksak.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan/akses langsung / nama
// slot rev beda dari dua kandidat), setup case
// terkait gagal eksplisit: klaim tidak diturunkan ke
// bukti state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT ke-20 sink
// + 22 global di kedua DSO dan nama slot rev-nya
// belum terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat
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
#include <unistd.h>
#include <vector>

namespace wave56 {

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
struct Vec3 { float x, y, z; };
std::string vecStr(Vec3 v) {
    return "(" + fbits(v.x) + "," + fbits(v.y) + "," + fbits(v.z) + ")";
}
Vec3 vecAt(const void* p, size_t off) {
    return {rd<float>(p, off), rd<float>(p, off + 4),
            rd<float>(p, off + 8)};
}
void wrVec(void* p, size_t off, Vec3 v) {
    wr<float>(p, off, v.x);
    wr<float>(p, off + 4, v.y);
    wr<float>(p, off + 8, v.z);
}

// Offset field (Camera.h/Placeable.h/Entity.h/Cam.cpp).
enum {
    kTransform = 0x08, kHeading = 0x14, kPMat = 0x18,
    kRwObject = 0x20, kFlags64 = 0x28, kModelIdx = 0x32,
    kType = 0x5A, kVel = 0x68, kAngVel = 0x74,
    kSyphonOff = 0x24, kFOV = 0x8C, kXTarget = 0xE0,
    kYTarget = 0xE4, kFudge = 0x120, kFixedSource = 0x138,
    kFixedUpOff = 0x144, kFront = 0x168, kSource = 0x174,
    kUp = 0x18C, kCamTarget = 0x1F8,
    kLookingAtVec = 0x32, kBlurBlue = 0x88, kBlurGreen = 0x8C,
    kBlurRed = 0x90, kBlurType = 0x94, kMotionBlur = 0xA4,
    kAttachedOffset = 0x914, kAttachedLookAt = 0x920,
    kAttachedAngle = 0x92C, kPTarget = 0x938,
    kPAttached = 0x940, kDriver = 0x5A0, kPedVehicle = 0x708,
    kWeaponIdx = 0x8DC, kOtherEntity = 0x8E0,
    kPedFlag587 = 0x587, kHeadCurrent = 0x6C4,
    kHeadTarget = 0x6C8,
};

struct Fixture {
    alignas(16) unsigned char cam[0x228];
    alignas(16) unsigned char thecam[0xDB0];
    alignas(16) unsigned char target[0xA00];
    alignas(16) unsigned char other[0x100];
    alignas(16) unsigned char attached[0x100];
    alignas(16) unsigned char attachedMat[0x50];
    alignas(16) unsigned char targetMat[0x50];
    alignas(16) unsigned char ped0[0xA00];
    alignas(16) unsigned char ped1[0xA00];
    alignas(16) unsigned char vehicle[0x600];
    alignas(16) unsigned char players[2 * 0x1D8];
    void* modelPtrs[8];
    alignas(16) unsigned char modelInfo[0x40];
    alignas(16) unsigned char colModel[0x40];
    alignas(16) unsigned char scene[0x10];
    alignas(16) unsigned char rwcam[0x100];
    alignas(16) unsigned char handshaker[0xA0];
    alignas(16) unsigned char colours[0x80];
    alignas(16) unsigned char weaponInfo[0x40];
    alignas(16) unsigned char clump[0x40];
    alignas(16) unsigned char hierarchy[0x40];
    alignas(16) unsigned char matrices[0x400];
    alignas(16) unsigned char rwObject[0x40];
    alignas(16) unsigned char rwFrame[0x60];
    alignas(16) unsigned char sphere[0x40];
    alignas(16) unsigned char colPoint[0x40];
    unsigned char outVec[12];
    unsigned char vecOut[8][12];
    void* entityOut = nullptr;
    void* vehicleOut = nullptr;
    float speedOut = 0;
    float angSpeedOut = 0;
    void* ignoreVar = nullptr;
    uint8_t curColVars = 0;
    float aspect = 0;
    uint32_t timerMs = 0;
    uint32_t frameCounter = 0;
    int32_t dwEndTime = 0;
    int32_t lastFrameDW = 0;
    uint8_t exitCam[16];
    float minDist[9];
    float maxDist[9];
    float dwLastPos[3];
    float dwLastUp[3];
    float dwLastRight[3];
    float dwLastFwd[3];
    float dwLastFov = 0;
    float dwLastNear = 0;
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
        {F.cam, sizeof F.cam, "CAM"},
        {F.thecam, sizeof F.thecam, "THECAM"},
        {F.target, sizeof F.target, "TARGET"},
        {F.other, sizeof F.other, "OTHER"},
        {F.attached, sizeof F.attached, "ATTACHED"},
        {F.attachedMat, sizeof F.attachedMat, "ATTACHEDMAT"},
        {F.targetMat, sizeof F.targetMat, "TARGETMAT"},
        {F.ped0, sizeof F.ped0, "PED0"},
        {F.ped1, sizeof F.ped1, "PED1"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.players, sizeof F.players, "PLAYERS"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.colModel, sizeof F.colModel, "COLMODEL"},
        {F.scene, sizeof F.scene, "SCENE"},
        {F.rwcam, sizeof F.rwcam, "RWCAM"},
        {F.handshaker, sizeof F.handshaker, "HANDSHAKER"},
        {F.colours, sizeof F.colours, "COLOURS"},
        {F.weaponInfo, sizeof F.weaponInfo, "WEAPONINFO"},
        {F.clump, sizeof F.clump, "CLUMP"},
        {F.hierarchy, sizeof F.hierarchy, "HIERARCHY"},
        {F.matrices, sizeof F.matrices, "MATRICES"},
        {F.rwObject, sizeof F.rwObject, "RWOBJECT"},
        {F.rwFrame, sizeof F.rwFrame, "RWFRAME"},
        {F.sphere, sizeof F.sphere, "SPHERE"},
        {F.colPoint, sizeof F.colPoint, "COLPOINT"},
        {F.outVec, sizeof F.outVec, "OUTVEC"},
        {reinterpret_cast<const unsigned char*>(F.vecOut),
         sizeof F.vecOut, "VECOUT"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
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
    Queue los, losClear, waterRet, randQ;
    int skill = 3;
    int weaponInfoMode = 1;  // 0 null, 1 WEAPONINFO
    int findMode = 0;        // 0 null, 1 TARGET, 2 OTHER
    int losEntityMode = 1;   // 0 null, 1 TARGET, 2 OTHER
    int avoidMode = 1;       // 0 biarkan, 1 tulis avoidOut
    Vec3 avoidOut{0.0f, 0.0f, 10.0f};
    Vec3 boundCentre{7.0f, 8.0f, 9.0f};
    float waterLevel = 40.0f;
    int hierarchyIndex = 5;
    float shakeFactor = 0.5f;
    int shakeMatMode = 0;  // 0 identitas, 1 permutasi yzx
    float cacheNear = 0.25f;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

using TestLosFn = bool (*)(void*, Vec3);
using IsTimeFn = bool (*)(void*, int32_t, Vec3*, Vec3*, float, bool);
using AimFn = void* (*)(void*, Vec3&);
using GetCoreFn = void (*)(void*, void**, void**, Vec3*, Vec3*, Vec3*,
                           Vec3*, Vec3*, Vec3*, float*, Vec3*, float*,
                           void*);
using SyphonFn = void (*)(void*, const Vec3&, float, float, float);
using FinaliseFn = void (*)(void*, Vec3*, Vec3*, float, float, float,
                            float);
using AttachedFn = void (*)(void*);
using BustedFn = bool (*)(void*, void*, bool);
struct Fns {
    TestLosFn testLos[2];
    IsTimeFn isTime[2];
    AimFn aim[2];
    GetCoreFn getCore[2];
    SyphonFn syphon[2];
    FinaliseFn finalise[2];
    AttachedFn attached[2];
    BustedFn busted[2];
};
Fns* g_fns = nullptr;

void seedMat(unsigned char* m, float tx, float ty, float tz) {
    std::memset(m, 0, 0x50);
    wr<float>(m, 0x00, 1.0f);  // xx
    wr<float>(m, 0x14, 1.0f);  // yy
    wr<float>(m, 0x28, 1.0f);  // zz
    wr<float>(m, 0x30, tx);
    wr<float>(m, 0x34, ty);
    wr<float>(m, 0x38, tz);
}

// ---------------------------------------------------------- perekam
bool rec_ProcessLineOfSight(const Vec3& start, const Vec3& end,
                            void* colPoint, void** entity, bool a,
                            bool b, bool c, bool d, bool e, bool f,
                            bool g, bool h) {
    std::string mark;
    int ret = g_pre.los.next(0, mark);
    out("ProcessLineOfSight(start=" + vecStr(start) +
        ",end=" + vecStr(end) + ",entIn=" + tagPtr(*entity) + ",bools=" + num(a) + num(b) +
        num(c) + num(d) + num(e) + num(f) + num(g) + num(h) +
        ",ignore=" + tagPtr(g_fix[g_side].ignoreVar) + ")->" +
        num(ret) + mark);
    wrVec(colPoint, 0x00, start);
    *entity = g_pre.losEntityMode == 1
                  ? (void*)g_fix[g_side].target
                  : (g_pre.losEntityMode == 2
                         ? (void*)g_fix[g_side].other
                         : nullptr);
    return ret != 0;
}
bool rec_GetIsLineOfSightClear(const Vec3& start, const Vec3& end,
                               bool a, bool b, bool c, bool d, bool e,
                               bool f, bool g) {
    std::string mark;
    int ret = g_pre.losClear.next(1, mark);
    out("GetIsLineOfSightClear(start=" + vecStr(start) +
        ",end=" + vecStr(end) + ",bools=" + num(a) + num(b) +
        num(c) + num(d) + num(e) + num(f) + num(g) + ")->" +
        num(ret) + mark);
    return ret != 0;
}
int32_t rec_GetWeaponSkill(void* ped) {
    out("GetWeaponSkill(" + tagPtr(ped) + ")->" + num(g_pre.skill));
    return g_pre.skill;
}
void* rec_GetWeaponInfo(int32_t weapon, int32_t skill) {
    void* ret = g_pre.weaponInfoMode
                    ? (void*)g_fix[g_side].weaponInfo
                    : nullptr;
    out("GetWeaponInfo(" + num(weapon) + "," + num(skill) + ")->" +
        tagPtr(ret));
    return ret;
}
void* rec_FindNearest(void* weapon, float x, float y, float range,
                      Vec3 pos, float* d, float* e) {
    void* ret = g_pre.findMode == 1
                    ? (void*)g_fix[g_side].target
                    : (g_pre.findMode == 2
                           ? (void*)g_fix[g_side].other
                           : nullptr);
    out("FindNearestTarget(weapon=" + tagPtr(weapon) + ",x=" +
        fbits(x) + ",y=" + fbits(y) + ",range=" + fbits(range) +
        ",pos=" + vecStr(pos) + ",d=" + tagPtr(d) +
        ",e=" + tagPtr(e) + ")->" + tagPtr(ret));
    return ret;
}
Vec3 rec_GetBoundCentre(const void* entity) {
    out("GetBoundCentre(" + tagPtr(entity) + ")->" +
        vecStr(g_pre.boundCentre));
    return g_pre.boundCentre;
}
void rec_ColSphereSet(void* sphere, float radius, const Vec3& centre,
                      uint8_t surface, uint8_t piece,
                      uint8_t lighting) {
    out("ColSphereSet(" + tagPtr(sphere) + ",radius=" +
        fbits(radius) + ",centre=" + vecStr(centre) +
        ",surface=" + num(surface) + ",piece=" + num(piece) +
        ",lighting=" + num(lighting) + ")");
    wr<float>(sphere, 0x00, radius);
    wrVec(sphere, 0x04, centre);
    wr<uint8_t>(sphere, 0x10, surface);
    wr<uint8_t>(sphere, 0x11, piece);
    wr<uint8_t>(sphere, 0x12, lighting);
}
void rec_AvoidTheGeometry(void* camera, const Vec3& sourceCopy,
                          const Vec3& fudge, Vec3& source, float fov) {
    out("AvoidTheGeometry(" + tagPtr(camera) + ",copy=" +
        vecStr(sourceCopy) + ",fudge=" + vecStr(fudge) +
        ",sourceRef=" + tagPtr(&source) + ",fov=" + fbits(fov) +
        ",mode=" + num(g_pre.avoidMode) + ")");
    if (g_pre.avoidMode) source = g_pre.avoidOut;
}
void rec_GetVectorsReadyForRW(void* cam) {
    out("GetVectorsReadyForRW(" + tagPtr(cam) + ",front=" +
        vecStr(vecAt(cam, kFront)) + ")");
    wrVec(cam, kUp, {0.0f, 0.0f, 1.0f});
}
void rec_SetRotateZOnly(void* matrix, float angle) {
    out("SetRotateZOnly(" + tagPtr(matrix) + "," + fbits(angle) +
        ")");
    wr<float>(matrix, 0x0C, angle);
}
void rec_SimpleUpdateRwMatrix(const void* transform, void* rwMatrix) {
    out("SimpleTransformUpdateRwMatrix(" + tagPtr(transform) + "," +
        tagPtr(rwMatrix) + ")");
}
void rec_MatrixUpdateRwMatrix(const void* matrix, void* rwMatrix) {
    out("MatrixUpdateRwMatrix(" + tagPtr(matrix) + "," +
        tagPtr(rwMatrix) + ")");
}
void* rec_RwCameraSetNearClipPlane(void* cam, float nearClip) {
    out("RwCameraSetNearClipPlane(" + tagPtr(cam) + "," +
        fbits(nearClip) + ")");
    return cam;
}
void rec_CacheLastSettings(void* cam) {
    Fixture& F = g_fix[g_side];
    Vec3 front = vecAt(cam, kFront);
    Vec3 up = vecAt(cam, kUp);
    Vec3 source = vecAt(cam, kSource);
    float fov = rd<float>(cam, kFOV);
    out("CacheLastSettings(" + tagPtr(cam) + ",front=" +
        vecStr(front) + ",up=" + vecStr(up) + ",source=" +
        vecStr(source) + ",fov=" + fbits(fov) + ",sceneCam=" +
        tagPtr(rd<void*>(F.scene, 0x08)) + ")");
    Vec3 right{front.y * up.z - front.z * up.y,
               front.z * up.x - front.x * up.z,
               front.x * up.y - front.y * up.x};
    std::memcpy(F.dwLastUp, &up, 12);
    std::memcpy(F.dwLastRight, &right, 12);
    std::memcpy(F.dwLastFwd, &front, 12);
    F.dwLastFov = fov;
    F.dwLastNear = g_pre.cacheNear;
    std::memcpy(F.dwLastPos, &source, 12);
}
void rec_HandShakerProcess(void* shaker, float scale) {
    out("HandShakerProcess(" + tagPtr(shaker) + "," + fbits(scale) +
        ",factor=" + fbits(g_pre.shakeFactor) + ",matMode=" +
        num(g_pre.shakeMatMode) + ")");
    wr<float>(shaker, 0x08, g_pre.shakeFactor);
    unsigned char* m = static_cast<unsigned char*>(shaker) + 0x40;
    std::memset(m, 0, 0x40);
    if (g_pre.shakeMatMode == 0) {
        wr<float>(m, 0x00, 1.0f);
        wr<float>(m, 0x14, 1.0f);
        wr<float>(m, 0x28, 1.0f);
    } else {
        // Multiply3x3 hasil (y,z,x): baris xy, yz, zx = 1.
        wr<float>(m, 0x10, 1.0f);
        wr<float>(m, 0x18, 1.0f);
        wr<float>(m, 0x08, 1.0f);
    }
}
bool rec_GetWaterLevel(float x, float y, float z, float* level,
                       bool a, void* normal) {
    std::string mark;
    int ret = g_pre.waterRet.next(0, mark);
    out("GetWaterLevel(" + fbits(x) + "," + fbits(y) + "," +
        fbits(z) + ",a=" + num(a) +
        ",normal=" + tagPtr(normal) + ")->" + num(ret) + mark +
        ",level=" + fbits(g_pre.waterLevel));
    *level = g_pre.waterLevel;
    return ret != 0;
}
int32_t rec_rand() {
    std::string mark;
    int ret = g_pre.randQ.next(0, mark);
    out("rand()->" + num(ret) + mark);
    return ret;
}
void* rec_GetAnimHierarchy(void* clump) {
    out("GetAnimHierarchyFromSkinClump(" + tagPtr(clump) + ")->" +
        tagPtr(g_fix[g_side].hierarchy));
    return g_fix[g_side].hierarchy;
}
int32_t rec_RpHAnimIDGetIndex(void* hierarchy, int32_t id) {
    out("RpHAnimIDGetIndex(" + tagPtr(hierarchy) + "," + num(id) +
        ")->" + num(g_pre.hierarchyIndex));
    return g_pre.hierarchyIndex;
}
void* rec_RpHAnimGetMatrixArray(void* hierarchy) {
    out("RpHAnimHierarchyGetMatrixArray(" + tagPtr(hierarchy) +
        ")->" + tagPtr(g_fix[g_side].matrices));
    return g_fix[g_side].matrices;
}

void seedEntity(unsigned char* e, Vec3 pos, uint8_t type) {
    wrVec(e, kTransform, pos);
    wr<float>(e, kHeading, 0.25f);
    wr<void*>(e, kPMat, nullptr);
    wr<void*>(e, kRwObject, nullptr);
    wr<uint8_t>(e, kType, type);
}
void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    // CCam.
    wr<float>(F.cam, kSyphonOff, 0.5f);
    wr<float>(F.cam, kFOV, 70.0f);
    wr<float>(F.cam, kXTarget, 0.25f);
    wr<float>(F.cam, kYTarget, -0.5f);
    wrVec(F.cam, kFudge, {-1.0f, -2.0f, -3.0f});
    wrVec(F.cam, kFixedSource, {0.0f, 0.0f, 0.0f});
    wrVec(F.cam, kFixedUpOff, {0.0f, 0.0f, 0.0f});
    wrVec(F.cam, kFront, {1.0f, 0.0f, 0.0f});
    wrVec(F.cam, kSource, {10.0f, 20.0f, 30.0f});
    wrVec(F.cam, kUp, {0.0f, 0.0f, 1.0f});
    wr<void*>(F.cam, kCamTarget, F.target);
    wr<void*>(F.cam, 0x210, nullptr);
    wr<void*>(F.cam, 0x218, nullptr);
    // TheCamera.
    const size_t thePtrs[] = {0x7F0, 0x7F8, 0x930, kPTarget,
                              kPAttached, 0x948, 0x950, 0x958,
                              0x960, 0xC78, 0xC80};
    for (size_t off : thePtrs) wr<void*>(F.thecam, off, nullptr);
    for (int i = 0; i < 3; ++i)
        wr<void*>(F.thecam, 0x178 + i * 0x228 + kCamTarget, nullptr);
    wr<uint8_t>(F.thecam, kLookingAtVec, 0);
    wr<int32_t>(F.thecam, kBlurBlue, -11);
    wr<int32_t>(F.thecam, kBlurGreen, -22);
    wr<int32_t>(F.thecam, kBlurRed, -33);
    wr<int32_t>(F.thecam, kBlurType, 7);
    wr<int32_t>(F.thecam, kMotionBlur, 9);
    wrVec(F.thecam, kAttachedOffset, {1.0f, 2.0f, 3.0f});
    wrVec(F.thecam, kAttachedLookAt, {0.0f, 0.0f, 10.0f});
    wr<float>(F.thecam, kAttachedAngle, 0.0f);
    wr<void*>(F.thecam, kPTarget, F.target);
    wr<void*>(F.thecam, kPAttached, F.attached);
    // Target / other / attached.
    seedEntity(F.target, {10.0f, 20.0f, 30.0f}, 3);
    wr<uint64_t>(F.target, kFlags64, 0x123456789ABCDEF0ull);
    wr<int16_t>(F.target, kModelIdx, 3);
    wrVec(F.target, kVel, {3.0f, 4.0f, 0.0f});
    wrVec(F.target, kAngVel, {0.0f, 6.0f, 8.0f});
    wr<uint8_t>(F.target, kPedFlag587, 0);
    wr<float>(F.target, kHeadCurrent, -9.0f);
    wr<float>(F.target, kHeadTarget, -9.0f);
    wr<int8_t>(F.target, kWeaponIdx, 2);
    wr<int32_t>(F.target, 2 * 0x20 + 0x730, 31);
    wr<void*>(F.target, kOtherEntity, nullptr);
    seedEntity(F.other, {10.0f, 30.0f, 30.0f}, 3);
    seedEntity(F.attached, {999.0f, 999.0f, 999.0f}, 2);
    seedMat(F.attachedMat, 10.0f, 20.0f, 30.0f);
    wr<void*>(F.attached, kPMat, F.attachedMat);
    seedMat(F.targetMat, 40.0f, 50.0f, 60.0f);
    // Pemain + kendaraan.
    seedEntity(F.ped0, {1.0f, 2.0f, 3.0f}, 3);
    wr<void*>(F.ped0, kPedVehicle, nullptr);
    wr<void*>(F.ped0, kOtherEntity, nullptr);
    wr<int8_t>(F.ped0, kWeaponIdx, 2);
    wr<int32_t>(F.ped0, 2 * 0x20 + 0x730, 31);
    wr<int32_t>(F.ped0, -1 * 0x20 + 0x730, 41);
    wr<void*>(F.ped0, kRwObject, F.clump);
    seedEntity(F.ped1, {4.0f, 6.0f, 3.0f}, 3);
    wr<void*>(F.ped1, kPedVehicle, nullptr);
    wr<void*>(F.ped1, kOtherEntity, nullptr);
    wr<int8_t>(F.ped1, kWeaponIdx, 1);
    wr<int32_t>(F.ped1, 1 * 0x20 + 0x730, 17);
    seedEntity(F.vehicle, {7.0f, 8.0f, 9.0f}, 2);
    wr<void*>(F.vehicle, kDriver, nullptr);
    std::memset(F.players, 0, sizeof F.players);
    wr<void*>(F.players, 0x00, F.ped0);
    wr<void*>(F.players, 0x1D8, F.ped1);
    // Modelinfo / colmodel.
    for (int i = 0; i < 8; ++i) F.modelPtrs[i] = F.other;
    F.modelPtrs[3] = F.modelInfo;
    std::memset(F.modelInfo, 0, sizeof F.modelInfo);
    wr<void*>(F.modelInfo, 0x30, F.colModel);
    std::memset(F.colModel, 0, sizeof F.colModel);
    wr<float>(F.colModel, 0x24, 2.5f);
    wr<void*>(F.other, 0x30, F.colModel);
    // Scene / hand-shaker / colours / weaponinfo.
    wr<void*>(F.scene, 0x00, nullptr);
    wr<void*>(F.scene, 0x08, F.rwcam);
    wr<float>(F.rwcam, 0xA8, 0.25f);
    std::memset(F.handshaker, 0, sizeof F.handshaker);
    wr<float>(F.handshaker, 0x08, 9.0f);
    seedMat(F.handshaker + 0x40, 0.0f, 0.0f, 0.0f);
    std::memset(F.colours, 0, sizeof F.colours);
    wr<float>(F.colours, 0x68, 3.0f);
    wr<float>(F.colours, 0x6C, 4.0f);
    wr<float>(F.colours, 0x70, 0.0f);
    std::memset(F.weaponInfo, 0, sizeof F.weaponInfo);
    wr<int32_t>(F.weaponInfo, 0x00, 5);
    wr<float>(F.weaponInfo, 0x08, 12.5f);
    wr<uint8_t>(F.weaponInfo, 0x18, 0);
    // Animasi / RW object.
    std::memset(F.matrices, 0, sizeof F.matrices);
    wrVec(F.matrices, 0x30, {1.0f, 1.0f, 1.0f});
    wrVec(F.matrices, 5 * 0x40 + 0x30, {13.0f, 24.0f, 35.0f});
    wr<void*>(F.rwObject, 0x08, F.rwFrame);
    std::memset(F.sphere, 0x3C, sizeof F.sphere);
    std::memset(F.colPoint, 0x3C, sizeof F.colPoint);
    // Output + global fabrikasi.
    wrVec(F.outVec, 0, {-7.0f, -8.0f, -9.0f});
    for (int i = 0; i < 8; ++i)
        wrVec(F.vecOut[i], 0, {-7.0f, -8.0f, -9.0f});
    F.entityOut = F.other;
    F.vehicleOut = F.other;
    F.speedOut = -7.0f;
    F.angSpeedOut = -7.0f;
    F.ignoreVar = F.other;
    F.curColVars = 9;
    F.aspect = 2.0f;
    F.timerMs = 2000;
    F.frameCounter = 77;
    F.dwEndTime = 3000;
    F.lastFrameDW = -5;
    std::memset(F.exitCam, 0, sizeof F.exitCam);
    for (int i = 0; i < 9; ++i) {
        F.minDist[i] = 5.0f + (float)i;
        F.maxDist[i] = 50.0f + 10.0f * (float)i;
    }
    const float lastPos[3] = {21.0f, 22.0f, 23.0f};
    const float lastUp[3] = {24.0f, 25.0f, 26.0f};
    const float lastRight[3] = {27.0f, 28.0f, 29.0f};
    const float lastFwd[3] = {30.0f, 31.0f, 32.0f};
    std::memcpy(F.dwLastPos, lastPos, 12);
    std::memcpy(F.dwLastUp, lastUp, 12);
    std::memcpy(F.dwLastRight, lastRight, 12);
    std::memcpy(F.dwLastFwd, lastFwd, 12);
    F.dwLastFov = 55.0f;
    F.dwLastNear = 0.125f;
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

constexpr uint32_t kM_testLos = 1u << 0;
constexpr uint32_t kM_isTime = 1u << 1;
constexpr uint32_t kM_aim = 1u << 2;
constexpr uint32_t kM_getCore = 1u << 3;
constexpr uint32_t kM_syphon = 1u << 4;
constexpr uint32_t kM_finalise = 1u << 5;
constexpr uint32_t kM_attached = 1u << 6;
constexpr uint32_t kM_busted = 1u << 7;

struct Sink { const char* mangled; void* fn; uint32_t mask; };
const Sink kSinks[] = {
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb", reinterpret_cast<void*>(&rec_ProcessLineOfSight), kM_testLos | kM_isTime},
    {"_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb", reinterpret_cast<void*>(&rec_GetIsLineOfSightClear), kM_busted},
    {"_ZN4CPed14GetWeaponSkillEv", reinterpret_cast<void*>(&rec_GetWeaponSkill), kM_syphon | kM_aim},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", reinterpret_cast<void*>(&rec_GetWeaponInfo), kM_syphon | kM_aim},
    {"_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_", reinterpret_cast<void*>(&rec_FindNearest), kM_aim},
    {"_ZNK7CEntity14GetBoundCentreEv", reinterpret_cast<void*>(&rec_GetBoundCentre), kM_getCore},
    {"_ZN10CColSphere3SetEfRK7CVectorhhh", reinterpret_cast<void*>(&rec_ColSphereSet), kM_getCore},
    {"_ZN7CCamera16AvoidTheGeometryERK7CVectorS2_RS0_f", reinterpret_cast<void*>(&rec_AvoidTheGeometry), kM_syphon},
    {"_ZN4CCam20GetVectorsReadyForRWEv", reinterpret_cast<void*>(&rec_GetVectorsReadyForRW), kM_syphon},
    {"_ZN7CMatrix14SetRotateZOnlyEf", reinterpret_cast<void*>(&rec_SetRotateZOnly), kM_syphon},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", reinterpret_cast<void*>(&rec_SimpleUpdateRwMatrix), kM_syphon},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", reinterpret_cast<void*>(&rec_MatrixUpdateRwMatrix), kM_syphon},
    {"_Z24RwCameraSetNearClipPlaneP8RwCameraf", reinterpret_cast<void*>(&rec_RwCameraSetNearClipPlane), kM_finalise},
    {"_ZN4CCam27CacheLastSettingsDWCineyCamEv", reinterpret_cast<void*>(&rec_CacheLastSettings), kM_finalise},
    {"_ZN11CHandShaker7ProcessEf", reinterpret_cast<void*>(&rec_HandShakerProcess), kM_finalise},
    {"_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector", reinterpret_cast<void*>(&rec_GetWaterLevel), kM_attached},
    {"rand", reinterpret_cast<void*>(&rec_rand), kM_busted},
    {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump", reinterpret_cast<void*>(&rec_GetAnimHierarchy), kM_busted},
    {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi", reinterpret_cast<void*>(&rec_RpHAnimIDGetIndex), kM_busted},
    {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy", reinterpret_cast<void*>(&rec_RpHAnimGetMatrixArray), kM_busted},
};

struct DataSlot {
    const char* mangled;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"TheCamera", {g_fix[0].thecam, g_fix[1].thecam}, kM_syphon | kM_attached | kM_busted},
    {"_ZN6CWorld7PlayersE", {g_fix[0].players, g_fix[1].players}, kM_testLos | kM_aim},
    {"_ZN6CWorld13pIgnoreEntityE", {&g_fix[0].ignoreVar, &g_fix[1].ignoreVar}, kM_isTime | kM_attached},
    {"gCurCamColVars", {&g_fix[0].curColVars, &g_fix[1].curColVars}, kM_testLos},
    {"gbExitCam", {g_fix[0].exitCam, g_fix[1].exitCam}, kM_isTime},
    {"gMovieCamMinDist", {g_fix[0].minDist, g_fix[1].minDist}, kM_isTime},
    {"gMovieCamMaxDist", {g_fix[0].maxDist, g_fix[1].maxDist}, kM_isTime},
    {"gDWCineyCamEndTime", {&g_fix[0].dwEndTime, &g_fix[1].dwEndTime}, kM_isTime},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", {&g_fix[0].timerMs, &g_fix[1].timerMs}, kM_isTime | kM_busted},
    {"DWCineyCamLastPos", {g_fix[0].dwLastPos, g_fix[1].dwLastPos}, kM_getCore | kM_finalise},
    {"DWCineyCamLastUp", {g_fix[0].dwLastUp, g_fix[1].dwLastUp}, kM_finalise},
    {"DWCineyCamLastRight", {g_fix[0].dwLastRight, g_fix[1].dwLastRight}, kM_finalise},
    {"DWCineyCamLastFwd", {g_fix[0].dwLastFwd, g_fix[1].dwLastFwd}, kM_finalise},
    {"DWCineyCamLastFov", {&g_fix[0].dwLastFov, &g_fix[1].dwLastFov}, kM_finalise},
    {"DWCineyCamLastNearClip", {&g_fix[0].dwLastNear, &g_fix[1].dwLastNear}, kM_finalise},
    {"gLastFrameProcessedDWCineyCam", {&g_fix[0].lastFrameDW, &g_fix[1].lastFrameDW}, kM_finalise},
    {"_ZN6CTimer14m_FrameCounterE", {&g_fix[0].frameCounter, &g_fix[1].frameCounter}, kM_finalise},
    {"Scene", {g_fix[0].scene, g_fix[1].scene}, kM_finalise},
    {"gHandShaker", {g_fix[0].handshaker, g_fix[1].handshaker}, kM_finalise},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", {g_fix[0].modelPtrs, g_fix[1].modelPtrs}, kM_getCore},
    {"_ZN5CDraw15ms_fAspectRatioE", {&g_fix[0].aspect, &g_fix[1].aspect}, kM_aim},
    {"_ZN10CTimeCycle16m_CurrentColoursE", {g_fix[0].colours, g_fix[1].colours}, kM_attached},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN4CCam30Process_Cam_TwoPlayer_TestLOSsE7CVector", f.testLos[0], f.testLos[1]) ||
        !c.pair("_ZN4CCam30IsTimeToExitThisDWCineyCamModeEiP7CVectorS1_fb", f.isTime[0], f.isTime[1]) ||
        !c.pair("_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector", f.aim[0], f.aim[1]) ||
        !c.pair("_ZN4CCam28GetCoreDataForDWCineyCamModeEPP7CEntityPP8CVehicleP7CVectorS7_S7_S7_S7_S7_PfS7_S8_P10CColSphere", f.getCore[0], f.getCore[1]) ||
        !c.pair("_ZN4CCam29Process_SpecialFixedForSyphonERK7CVectorfff", f.syphon[0], f.syphon[1]) ||
        !c.pair("_ZN4CCam21Finalise_DW_CineyCamsEP7CVectorS1_ffff", f.finalise[0], f.finalise[1]) ||
        !c.pair("_ZN4CCam19Process_AttachedCamEv", f.attached[0], f.attached[1]) ||
        !c.pair("_ZN4CCam19ProcessDWBustedCam1EP4CPedb", f.busted[0], f.busted[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.testLos[side]);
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
            c.check(found, (std::string("w56 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.mangled).c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + d.mangled, d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            c.check(found, (std::string("w56 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.mangled).c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w56 GOT patch sink+global ccam");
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
    Fixture copy;
    std::memcpy(&copy, &F, sizeof copy);
    auto zeroPtr = [&](void* base, size_t off) {
        wr<void*>(base, off, nullptr);
    };
    zeroPtr(copy.cam, kCamTarget);
    zeroPtr(copy.cam, 0x210);
    zeroPtr(copy.cam, 0x218);
    const size_t thePtrs[] = {0x7F0, 0x7F8, 0x930, kPTarget,
                              kPAttached, 0x948, 0x950, 0x958,
                              0x960, 0xC78, 0xC80};
    for (size_t off : thePtrs) zeroPtr(copy.thecam, off);
    for (int i = 0; i < 3; ++i)
        zeroPtr(copy.thecam, 0x178 + i * 0x228 + kCamTarget);
    unsigned char* ents[] = {copy.target, copy.other, copy.attached,
                             copy.ped0, copy.ped1, copy.vehicle};
    for (unsigned char* e : ents) {
        zeroPtr(e, kPMat);
        zeroPtr(e, kRwObject);
    }
    zeroPtr(copy.target, kOtherEntity);
    zeroPtr(copy.ped0, kPedVehicle);
    zeroPtr(copy.ped0, kOtherEntity);
    zeroPtr(copy.ped1, kPedVehicle);
    zeroPtr(copy.ped1, kOtherEntity);
    zeroPtr(copy.vehicle, kDriver);
    zeroPtr(copy.players, 0x00);
    zeroPtr(copy.players, 0x1D8);
    for (int i = 0; i < 8; ++i) copy.modelPtrs[i] = nullptr;
    zeroPtr(copy.modelInfo, 0x30);
    zeroPtr(copy.other, 0x30);
    zeroPtr(copy.scene, 0x00);
    zeroPtr(copy.scene, 0x08);
    zeroPtr(copy.rwObject, 0x08);
    zeroPtr(copy.attachedMat, 0x40);
    zeroPtr(copy.targetMat, 0x40);
    zeroPtr(copy.handshaker, 0x80);
    copy.entityOut = nullptr;
    copy.vehicleOut = nullptr;
    copy.ignoreVar = nullptr;
    std::string s = "state(front=" + vecStr(vecAt(F.cam, kFront)) +
        ",source=" + vecStr(vecAt(F.cam, kSource)) +
        ",up=" + vecStr(vecAt(F.cam, kUp)) +
        ",fov=" + fbits(rd<float>(F.cam, kFOV)) +
        ",fudge=" + vecStr(vecAt(F.cam, kFudge)) +
        ",camTarget=" + tagPtr(rd<void*>(F.cam, kCamTarget)) +
        ",blur=" + num(rd<int32_t>(F.thecam, kBlurBlue)) + "/" +
        num(rd<int32_t>(F.thecam, kBlurGreen)) + "/" +
        num(rd<int32_t>(F.thecam, kBlurRed)) + "/" +
        num(rd<int32_t>(F.thecam, kBlurType)) + "/" +
        num(rd<int32_t>(F.thecam, kMotionBlur)) +
        ",pTarget=" + tagPtr(rd<void*>(F.thecam, kPTarget)) +
        ",ignore=" + tagPtr(F.ignoreVar) +
        ",curCol=" + num(F.curColVars) +
        ",out=" + vecStr(vecAt(F.outVec, 0)) +
        ",entityOut=" + tagPtr(F.entityOut) +
        ",vehicleOut=" + tagPtr(F.vehicleOut) +
        ",speed=" + fbits(F.speedOut) + "/" + fbits(F.angSpeedOut) +
        ",vec0=" + vecStr(vecAt(F.vecOut[0], 0)) +
        ",vec1=" + vecStr(vecAt(F.vecOut[1], 0)) +
        ",vec2=" + vecStr(vecAt(F.vecOut[2], 0)) +
        ",vec3=" + vecStr(vecAt(F.vecOut[3], 0)) +
        ",vec4=" + vecStr(vecAt(F.vecOut[4], 0)) +
        ",vec5=" + vecStr(vecAt(F.vecOut[5], 0)) +
        ",vec6=" + vecStr(vecAt(F.vecOut[6], 0)) +
        ",dwPos=" + vecStr({F.dwLastPos[0], F.dwLastPos[1],
                            F.dwLastPos[2]}) +
        ",dwFov=" + fbits(F.dwLastFov) +
        ",dwNear=" + fbits(F.dwLastNear) +
        ",lastFrame=" + num(F.lastFrameDW) +
        ",timer=" + num(F.timerMs) +
        ",head=" + fbits(rd<float>(F.target, kHeadCurrent)) + "/" +
        fbits(rd<float>(F.target, kHeadTarget)) + "/" +
        fbits(rd<float>(F.target, kHeading)) +
        ",flags=" + hexOff((long long)rd<uint64_t>(F.target,
                                                   kFlags64)) +
        ",hash=" + hashBytes(&copy, sizeof copy) + ")";
    return s;
}

} // namespace wave56

// ------------------------------------------------------------- cases
DT_TEST(wave56, w56_test_los, "_ZN4CCam30Process_Cam_TwoPlayer_TestLOSsE7CVector") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_testLos)) return;
    auto run = [&](int side) {
        bool ret = f.testLos[side](g_fix[side].cam,
                                   Vec3{10.0f, 20.0f, 30.0f});
        out("ret=" + num(ret ? 1 : 0));
        out(stateLine(side));
    };
    script(c, {"ProcessLineOfSight(start=" +
                   vecStr({10.0f, 20.0f, 30.0f}) + ",end=" +
                   vecStr({1.0f, 2.0f, 3.0f}) +
                   ",entIn=null,bools=10000110,"
                   "ignore=OTHER)->0",
               "end=" + vecStr({4.0f, 6.0f, 3.0f}),
               "ret=1", "curCol=5"},
           {}, "w56 testlos bersih dua pemain", [&](int side) {
               g_pre.los.set({0, 0});
               run(side);
           });
    script(c, {"ret=0", "curCol=5"},
           {"end=" + vecStr({4.0f, 6.0f, 3.0f})},
           "w56 testlos hit pemain nol berhenti", [&](int side) {
               g_pre.los.set({1});
               run(side);
           });
    script(c, {"end=" + vecStr({4.0f, 6.0f, 3.0f}), "ret=0"},
           {}, "w56 testlos hit pemain satu", [&](int side) {
               g_pre.los.set({0, 1});
               g_pre.losEntityMode = 2;
               run(side);
           });
    script(c, {"end=" + vecStr({40.0f, 50.0f, 60.0f}), "ret=1"},
           {}, "w56 testlos posisi matriks pemain nol",
           [&](int side) {
               wr<void*>(g_fix[side].ped0, kPMat,
                         g_fix[side].targetMat);
               g_pre.los.set({0, 0});
               run(side);
           });
}

DT_TEST(wave56, w56_is_time_exit, "_ZN4CCam30IsTimeToExitThisDWCineyCamModeEiP7CVectorS1_fb") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_isTime)) return;
    auto run = [&](int side, int32_t mode, Vec3 source, Vec3 target,
                   bool checkLos) {
        bool ret = f.isTime[side](g_fix[side].cam, mode, &source,
                                  &target, 1.5f, checkLos);
        out("ret=" + num(ret ? 1 : 0));
        out(stateLine(side));
    };
    const Vec3 src{0.0f, 0.0f, 0.0f};
    script(c, {"ret=1", "ignore=OTHER"}, {"ProcessLineOfSight"},
           "w56 istime mode di bawah rentang", [&](int side) {
               run(side, 19, src, {3.0f, 4.0f, 0.0f}, true);
           });
    script(c, {"ret=1"}, {"ProcessLineOfSight"},
           "w56 istime mode di atas rentang", [&](int side) {
               run(side, 29, src, {3.0f, 4.0f, 0.0f}, true);
           });
    script(c, {"ret=0", "ignore=OTHER"}, {"ProcessLineOfSight"},
           "w56 istime dist tepat min tanpa los", [&](int side) {
               run(side, 20, src, {3.0f, 4.0f, 0.0f}, false);
           });
    script(c, {"ret=0"}, {"ProcessLineOfSight"},
           "w56 istime dist tepat max", [&](int side) {
               run(side, 20, src, {30.0f, 40.0f, 0.0f}, false);
           });
    script(c, {"ret=1"}, {"ProcessLineOfSight"},
           "w56 istime slot delapan min lebih besar",
           [&](int side) {
               run(side, 28, src, {3.0f, 4.0f, 0.0f}, false);
           });
    script(c, {"ret=1"}, {"ProcessLineOfSight"},
           "w56 istime dist di atas max", [&](int side) {
               run(side, 20, src, {60.0f, 0.0f, 0.0f}, false);
           });
    script(c, {"ret=1", "timer=4000"}, {"ProcessLineOfSight"},
           "w56 istime waktu lewat end", [&](int side) {
               g_fix[side].timerMs = 4000;
               run(side, 20, src, {3.0f, 4.0f, 0.0f}, false);
           });
    script(c, {"ret=1"}, {"ProcessLineOfSight"},
           "w56 istime gbexit slot", [&](int side) {
               g_fix[side].exitCam[0] = 1;
               run(side, 20, src, {3.0f, 4.0f, 0.0f}, true);
           });
    script(c, {"ProcessLineOfSight(start=" +
                   vecStr({3.0f, 4.0f, 0.0f}) + ",end=" +
                   vecStr({0.0f, 0.0f, 0.0f}) +
                   ",entIn=null,bools=11000000,"
                   "ignore=TARGET)->1",
               "ret=1", "ignore=null"},
           {}, "w56 istime los blocked", [&](int side) {
               g_pre.los.set({1});
               run(side, 20, src, {3.0f, 4.0f, 0.0f}, true);
           });
    script(c, {"bools=11000000,ignore=TARGET)->0", "ret=0",
               "ignore=null"},
           {}, "w56 istime los bersih", [&](int side) {
               g_pre.los.set({0});
               run(side, 20, src, {3.0f, 4.0f, 0.0f}, true);
           });
}

DT_TEST(wave56, w56_aim_vector, "_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_aim)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        Vec3 outVec = vecAt(F.outVec, 0);
        void* ret = f.aim[side](F.cam, outVec);
        wrVec(F.outVec, 0, outVec);
        out("ret=" + tagPtr(ret));
        out(stateLine(side));
    };
    const float inv5 = 1.0f / 5.0f;
    script(c, {"GetWeaponSkill(PED0)->3", "GetWeaponInfo(31,3)",
               "FindNearestTarget(weapon=PED0+0x770,x=" +
                   fbits(0.25f) + ",y=" + fbits(-0.5f) +
                   ",range=" + fbits(25.0f) + ",pos=" +
                   vecStr({1.0f, 2.0f, 3.0f}) +
                   ",d=null,e=null)->TARGET",
               "ret=TARGET",
               "out=" + vecStr({3.0f * inv5, 4.0f * inv5, 0.0f})},
           {}, "w56 aim target ditemukan", [&](int side) {
               wrVec(g_fix[side].target, kTransform,
                     {13.0f, 24.0f, 30.0f});
               g_pre.findMode = 1;
               run(side);
           });
    script(c, {"FindNearestTarget(weapon=PED0+0x770,", "ret=null"},
           {}, "w56 aim tanpa target fov tujuh puluh",
           [&](int side) {
               g_pre.findMode = 0;
               run(side);
           });
    script(c, {"out=" + vecStr({1.0f, 0.0f, 0.0f}), "ret=null"},
           {}, "w56 aim tanpa target fov nol", [&](int side) {
               wr<float>(g_fix[side].cam, kFOV, 0.0f);
               wr<float>(g_fix[side].cam, kXTarget, 8.0f);
               wr<float>(g_fix[side].cam, kYTarget, -8.0f);
               g_pre.findMode = 0;
               run(side);
           });
    script(c, {"GetWeaponSkill(PED1)->3", "GetWeaponInfo(17,3)",
               "weapon=PED1+0x750", "pos=" +
                   vecStr({4.0f, 6.0f, 3.0f})},
           {}, "w56 aim driver orang lain ped satu",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.ped0, kPedVehicle, F.vehicle);
               wr<void*>(F.vehicle, kDriver, F.ped1);
               g_pre.findMode = 0;
               run(side);
           });
    script(c, {"GetWeaponSkill(PED0)->3", "weapon=PED0+0x770"},
           {}, "w56 aim driver sendiri tetap ped nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.ped0, kPedVehicle, F.vehicle);
               wr<void*>(F.vehicle, kDriver, F.ped0);
               g_pre.findMode = 2;
               run(side);
           });
    script(c, {"GetWeaponInfo(41,2)", "weapon=PED0+0x710",
               "ret=OTHER"},
           {}, "w56 aim indeks senjata negatif", [&](int side) {
               wr<int8_t>(g_fix[side].ped0, kWeaponIdx, -1);
               g_pre.skill = 2;
               g_pre.findMode = 2;
               wrVec(g_fix[side].other, kTransform,
                     {10.0f, 20.0f, 40.0f});
               run(side);
           });
}

DT_TEST(wave56, w56_get_core_data, "_ZN4CCam28GetCoreDataForDWCineyCamModeEPP7CEntityPP8CVehicleP7CVectorS7_S7_S7_S7_S7_PfS7_S8_P10CColSphere") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_getCore)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        Vec3 vecs[7];
        for (int i = 0; i < 7; ++i) vecs[i] = vecAt(F.vecOut[i], 0);
        f.getCore[side](F.cam, &F.entityOut, &F.vehicleOut, &vecs[0],
                        &vecs[1], &vecs[2], &vecs[3], &vecs[4],
                        &vecs[5], &F.speedOut, &vecs[6],
                        &F.angSpeedOut, F.sphere);
        for (int i = 0; i < 7; ++i) wrVec(F.vecOut[i], 0, vecs[i]);
        out(stateLine(side));
    };
    script(c, {"GetBoundCentre(TARGET)->" +
                   vecStr({7.0f, 8.0f, 9.0f}),
               "ColSphereSet(SPHERE,radius=" + fbits(2.5f) +
                   ",centre=" + vecStr({7.0f, 8.0f, 9.0f}) +
                   ",surface=0,piece=0,lighting=255)",
               "entityOut=TARGET", "vehicleOut=TARGET",
               "vec0=" + vecStr({40.0f, 50.0f, 60.0f}),
               "vec1=" + vecStr({21.0f, 22.0f, 23.0f}),
               "vec2=" + vecStr({7.0f, 8.0f, 9.0f}),
               "vec3=" + vecStr({1.0f, 2.0f, 3.0f}),
               "vec4=" + vecStr({4.0f, 5.0f, 6.0f}),
               "vec5=" + vecStr({3.0f, 4.0f, 0.0f}),
               "vec6=" + vecStr({0.0f, 6.0f, 8.0f}),
               "speed=" + fbits(5.0f) + "/" + fbits(10.0f)},
           {}, "w56 getcore cabang matriks", [&](int side) {
               Fixture& F = g_fix[side];
               unsigned char* m = F.targetMat;
               wr<float>(m, 0x00, 1.0f);
               wr<float>(m, 0x04, 2.0f);
               wr<float>(m, 0x08, 3.0f);
               wr<float>(m, 0x10, 4.0f);
               wr<float>(m, 0x14, 5.0f);
               wr<float>(m, 0x18, 6.0f);
               wr<float>(m, 0x20, 7.0f);
               wr<float>(m, 0x24, 8.0f);
               wr<float>(m, 0x28, 9.0f);
               wr<void*>(F.target, kPMat, m);
               run(side);
           });
    script(c, {"vec0=" + vecStr({10.0f, 20.0f, 30.0f}),
               "vec2=" + vecStr({0.0f, 0.0f, 1.0f}),
               "vec3=" + vecStr({1.0f, 0.0f, 0.0f}),
               "vec4=" + vecStr({0.0f, 1.0f, 0.0f})},
           {}, "w56 getcore cabang heading nol", [&](int side) {
               wr<float>(g_fix[side].target, kHeading, 0.0f);
               run(side);
           });
    script(c, {"ColSphereSet(SPHERE,radius=" + fbits(4.5f) + ","},
           {}, "w56 getcore heading miring model empat",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.target, kHeading, 0.5f);
               wr<int16_t>(F.target, kModelIdx, 4);
               F.modelPtrs[4] = F.modelInfo;
               wr<float>(F.colModel, 0x24, 4.5f);
               g_pre.boundCentre = {-1.0f, -2.0f, -3.0f};
               run(side);
           });
}

DT_TEST(wave56, w56_syphon, "_ZN4CCam29Process_SpecialFixedForSyphonERK7CVectorfff") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_syphon)) return;
    auto run = [&](int side) {
        Vec3 target{10.0f, 0.0f, 0.0f};
        f.syphon[side](g_fix[side].cam, target, 1.0f, 2.0f, 3.0f);
        out(stateLine(side));
    };
    script(c, {"AvoidTheGeometry(THECAM,copy=" +
                   vecStr({0.0f, 0.0f, 0.0f}) + ",fudge=" +
                   vecStr({10.0f, 0.0f, 0.5f}) +
                   ",sourceRef=CAM+0x174,fov=" + fbits(70.0f) +
                   ",mode=1)",
               "GetVectorsReadyForRW(CAM,front=" +
                   vecStr({10.0f, 0.0f, 0.5f}) + ")",
               "front=" + vecStr({1.0f, 0.0f, 0.0f}),
               "source=" + vecStr({0.0f, 0.0f, 10.0f}),
               "up=" + vecStr({0.0f, 0.0f, 1.0f}),
               "fov=" + fbits(70.0f), "camTarget=null"},
           {"GetWeaponSkill"},
           "w56 syphon tanpa target avoid menulis", [&](int side) {
               wr<void*>(g_fix[side].cam, kCamTarget, nullptr);
               wr<float>(g_fix[side].cam, kFOV, 33.0f);
               run(side);
           });
    script(c, {"source=" + vecStr({0.0f, 0.0f, 0.0f}), "mode=0"},
           {"GetWeaponSkill"},
           "w56 syphon avoid membiarkan target bukan ped",
           [&](int side) {
               wr<uint8_t>(g_fix[side].target, kType, 2);
               wr<void*>(g_fix[side].target, kOtherEntity,
                         g_fix[side].other);
               g_pre.avoidMode = 0;
               run(side);
           });
    script(c, {"camTarget=TARGET"}, {"GetWeaponSkill"},
           "w56 syphon ped tanpa other entity", [&](int side) {
               run(side);
           });
    script(c, {"GetWeaponSkill(TARGET)->3", "GetWeaponInfo(31,3)",
               "head=" + fbits(0.0f) + "/" + fbits(0.0f) + "/" +
                   fbits(0.0f)},
           {"SetRotateZOnly", "UpdateRwMatrix"},
           "w56 syphon heading nol transform", [&](int side) {
               wr<void*>(g_fix[side].target, kOtherEntity,
                         g_fix[side].other);
               run(side);
           });
    script(c, {"GetWeaponInfo(31,3)->null",
               "head=" + fbits(-9.0f)},
           {"SetRotateZOnly"},
           "w56 syphon weaponinfo null", [&](int side) {
               wr<void*>(g_fix[side].target, kOtherEntity,
                         g_fix[side].other);
               g_pre.weaponInfoMode = 0;
               run(side);
           });
    script(c, {"head=" + fbits(-9.0f)}, {"SetRotateZOnly"},
           "w56 syphon flag weaponinfo menahan", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.target, kOtherEntity, F.other);
               wr<uint8_t>(F.weaponInfo, 0x18, 0x02);
               run(side);
           });
    script(c, {"head=" + fbits(0.0f) + "/" + fbits(0.0f) + "/"},
           {}, "w56 syphon flag ped membuka heading",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.target, kOtherEntity, F.other);
               wr<uint8_t>(F.weaponInfo, 0x18, 0x02);
               wr<uint8_t>(F.target, kPedFlag587, 0x04);
               run(side);
           });
    script(c, {"head=" + fbits(-9.0f)}, {"SetRotateZOnly"},
           "w56 syphon tipe weaponinfo nol", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.target, kOtherEntity, F.other);
               wr<int32_t>(F.weaponInfo, 0x00, 0);
               run(side);
           });
    script(c, {"SetRotateZOnly(TARGETMAT," + fbits(0.0f) + ")",
               "MatrixUpdateRwMatrix(TARGETMAT,RWFRAME+0x20)",
               "head=" + fbits(0.0f) + "/" + fbits(0.0f) + "/" +
                   fbits(0.25f)},
           {"SimpleTransformUpdateRwMatrix"},
           "w56 syphon matriks rotate update rw", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.target, kOtherEntity, F.other);
               wr<void*>(F.target, kPMat, F.targetMat);
               wr<void*>(F.target, kRwObject, F.rwObject);
               run(side);
           });
    script(c, {"SimpleTransformUpdateRwMatrix(TARGET+0x8,"
               "RWFRAME+0x20)",
               "head=" + fbits(0.0f) + "/" + fbits(0.0f) + "/" +
                   fbits(0.0f)},
           {"SetRotateZOnly", "MatrixUpdateRwMatrix"},
           "w56 syphon transform update rw", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.target, kOtherEntity, F.other);
               wr<void*>(F.target, kRwObject, F.rwObject);
               run(side);
           });
    script(c, {"GetWeaponSkill(TARGET)->2"}, {},
           "w56 syphon heading miring up offset", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.target, kOtherEntity, F.other);
               wrVec(F.other, kTransform, {20.0f, 20.0f, 30.0f});
               wrVec(F.cam, kFixedUpOff, {1.0f, 0.0f, 0.0f});
               g_pre.skill = 2;
               run(side);
           });
}

DT_TEST(wave56, w56_finalise_dw, "_ZN4CCam21Finalise_DW_CineyCamsEP7CVectorS1_ffff") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_finalise)) return;
    auto run = [&](int side, Vec3 source, Vec3 target, float roll,
                   float fov, float shake) {
        f.finalise[side](g_fix[side].cam, &source, &target, roll, fov,
                         shake, 9.0f);
        out(stateLine(side));
    };
    script(c, {"RwCameraSetNearClipPlane(RWCAM," + fbits(0.4f) + ")",
               "CacheLastSettings(CAM,front=" +
                   vecStr({1.0f, 0.0f, 0.0f}) + ",up=" +
                   vecStr({0.0f, 0.0f, 1.0f}) + ",source=" +
                   vecStr({0.0f, 0.0f, 0.0f}) + ",fov=" +
                   fbits(55.0f) + ",sceneCam=RWCAM)",
               "HandShakerProcess(HANDSHAKER," + fbits(0.0f) + ",",
               "front=" + vecStr({1.0f, 0.0f, 0.0f}),
               "up=" + vecStr({0.0f, 0.0f, 1.0f}),
               "fov=" + fbits(55.0f),
               "dwPos=" + vecStr({0.0f, 0.0f, 0.0f}),
               "dwFov=" + fbits(55.0f),
               "dwNear=" + fbits(0.25f), "lastFrame=77"},
           {}, "w56 finalise sumbu roll nol shake nol",
           [&](int side) {
               run(side, {0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f},
                   0.0f, 55.0f, 0.0f);
           });
    script(c, {"front=(" + fbits(0.0001f) + "," + fbits(0.0001f) +
                   ","},
           {}, "w56 finalise front vertikal perbaikan",
           [&](int side) {
               run(side, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 10.0f},
                   0.0f, 60.0f, 0.0f);
           });
    script(c, {"front=" + vecStr({1.0f, 0.0f, 0.0f}),
               "source=" + vecStr({5.0f, 5.0f, 5.0f})},
           {}, "w56 finalise front nol quirk", [&](int side) {
               run(side, {5.0f, 5.0f, 5.0f}, {5.0f, 5.0f, 5.0f},
                   0.0f, 60.0f, 0.0f);
           });
    script(c, {"HandShakerProcess(HANDSHAKER," + fbits(2.0f) +
                   ",factor=" + fbits(0.5f) + ",matMode=1)",
               "dwPos=" + vecStr({0.0f, 0.0f, 0.0f})},
           {}, "w56 finalise shake permutasi faktor",
           [&](int side) {
               g_pre.shakeMatMode = 1;
               run(side, {0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f},
                   0.0f, 55.0f, 2.0f);
           });
    script(c, {"fov=" + fbits(42.5f), "lastFrame=77"}, {},
           "w56 finalise roll miring", [&](int side) {
               run(side, {1.0f, 2.0f, 3.0f}, {11.0f, 2.0f, 3.0f},
                   0.5f, 42.5f, 0.0f);
           });
}

DT_TEST(wave56, w56_attached_cam, "_ZN4CCam19Process_AttachedCamEv") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_attached)) return;
    auto run = [&](int side) {
        f.attached[side](g_fix[side].cam);
        out(stateLine(side));
    };
    script(c, {"GetWaterLevel(" + fbits(11.0f) + "," + fbits(22.0f) +
                   "," + fbits(33.0f) + ",a=1,"
                   "normal=null)->0",
               "source=" + vecStr({11.0f, 22.0f, 33.0f}),
               "front=" + vecStr({1.0f, 0.0f, 0.0f}),
               "up=" + vecStr({0.0f, 0.0f, 1.0f}),
               "fov=" + fbits(70.0f), "ignore=null",
               "blur=-11/-22/-33/7/9"},
           {}, "w56 attached sumbu tanpa water", [&](int side) {
               wrVec(g_fix[side].target, kTransform,
                     {21.0f, 22.0f, 33.0f});
               wr<float>(g_fix[side].cam, kFOV, 33.0f);
               g_pre.waterRet.set({0});
               run(side);
           });
    script(c, {"source=" + vecStr({10.0f, 20.0f, 30.0f}),
               "front=" + vecStr({0.0f, 0.0f, 1.0f}),
               "up=" + vecStr({0.0f, -1.0f, 0.0f})},
           {}, "w56 attached looking at vertikal quirk",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.thecam, kLookingAtVec, 1);
               wrVec(F.thecam, kAttachedOffset, {0.0f, 0.0f, 0.0f});
               g_pre.waterRet.set({0});
               run(side);
           });
    script(c, {"blur=0/4/3/2/20", "level=" + fbits(40.0f)},
           {}, "w56 attached underwater skala satu", [&](int side) {
               wrVec(g_fix[side].target, kTransform,
                     {21.0f, 22.0f, 33.0f});
               g_pre.waterRet.set({1});
               g_pre.waterLevel = 40.0f;
               run(side);
           });
    script(c, {"blur=-11/-22/-33/7/9", "level=" + fbits(20.0f)},
           {}, "w56 attached water di bawah source", [&](int side) {
               wrVec(g_fix[side].target, kTransform,
                     {21.0f, 22.0f, 33.0f});
               g_pre.waterRet.set({1});
               g_pre.waterLevel = 20.0f;
               run(side);
           });
    script(c, {"blur=0/8/6/2/20"}, {},
           "w56 attached underwater skala limit", [&](int side) {
               Fixture& F = g_fix[side];
               wrVec(F.target, kTransform, {21.0f, 22.0f, 33.0f});
               wr<float>(F.colours, 0x68, 30.0f);
               wr<float>(F.colours, 0x6C, 40.0f);
               g_pre.waterRet.set({1});
               g_pre.waterLevel = 40.0f;
               run(side);
           });
    script(c, {"source=" + vecStr({12.0f, 23.0f, 31.0f}),
               "front=" + vecStr({1.0f, 0.0f, 0.0f})},
           {}, "w56 attached matriks permutasi sudut miring",
           [&](int side) {
               Fixture& F = g_fix[side];
               unsigned char* m = F.attachedMat;
               std::memset(m, 0, 0x40);
               wr<float>(m, 0x10, 1.0f);
               wr<float>(m, 0x18, 1.0f);
               wr<float>(m, 0x08, 1.0f);
               wr<float>(m, 0x30, 10.0f);
               wr<float>(m, 0x34, 20.0f);
               wr<float>(m, 0x38, 30.0f);
               wrVec(F.target, kTransform, {22.0f, 23.0f, 31.0f});
               wr<float>(F.thecam, kAttachedAngle, 90.0f);
               g_pre.waterRet.set({0});
               run(side);
           });
    script(c, {"front=" + vecStr({1.0f, 0.0f, 0.0f})}, {},
           "w56 attached target via matriks", [&](int side) {
               Fixture& F = g_fix[side];
               seedMat(F.targetMat, 21.0f, 22.0f, 33.0f);
               wr<void*>(F.target, kPMat, F.targetMat);
               g_pre.waterRet.set({0});
               run(side);
           });
}

DT_TEST(wave56, w56_busted_cam, "_ZN4CCam19ProcessDWBustedCam1EP4CPedb") {
    using namespace wave56;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_busted)) return;
    auto run = [&](int side, bool firstFrame, bool nullPed) {
        Fixture& F = g_fix[side];
        bool ret = f.busted[side](F.cam, nullPed ? nullptr : F.ped0,
                                  firstFrame);
        out("ret=" + num(ret ? 1 : 0));
        out(stateLine(side));
    };
    script(c, {"rand()->1500000000", "ret=0"},
           {"GetAnimHierarchy"},
           "w56 busted rand di atas ambang", [&](int side) {
               g_pre.randQ.set({1500000000});
               run(side, true, false);
           });
    script(c, {"rand()->1000000000",
               "GetAnimHierarchyFromSkinClump(CLUMP)->HIERARCHY",
               "RpHAnimIDGetIndex(HIERARCHY,5)->5",
               "RpHAnimHierarchyGetMatrixArray(HIERARCHY)->MATRICES",
               "GetIsLineOfSightClear(start=" +
                   vecStr({10.0f, 20.0f, 29.5f}) + ",end=" +
                   vecStr({13.0f, 24.0f, 34.44f}) +
                   ",bools=1101001)->1",
               "source=" + vecStr({10.0f, 20.0f, 29.5f}),
               "fov=" + fbits(100.0f), "ret=1",
               "flags=0x123456789abcde70"},
           {}, "w56 busted firstframe lolos t clamp",
           [&](int side) {
               g_pre.randQ.set({1000000000});
               g_pre.losClear.set({1});
               run(side, true, false);
           });
    script(c, {"bools=1001000)->0",
               "source=" + vecStr({1.0f, 1.0f, 1.0f}), "ret=1"},
           {"rand()"},
           "w56 busted nonfirst los gagal source pulih",
           [&](int side) {
               wrVec(g_fix[side].cam, kSource, {1.0f, 1.0f, 1.0f});
               g_pre.losClear.set({0});
               run(side, false, false);
           });
    script(c, {"bools=1101001)->0", "ret=0",
               "flags=0x123456789abcdef0"},
           {}, "w56 busted firstframe los gagal", [&](int side) {
               g_pre.randQ.set({1000000000});
               g_pre.losClear.set({0});
               run(side, true, false);
           });
    script(c, {"ret=0", "pTarget=null"}, {"GetAnimHierarchy"},
           "w56 busted target null", [&](int side) {
               wr<void*>(g_fix[side].thecam, kPTarget, nullptr);
               run(side, false, false);
           });
    script(c, {"ret=0"}, {"GetAnimHierarchy"},
           "w56 busted target bukan ped", [&](int side) {
               wr<uint8_t>(g_fix[side].target, kType, 2);
               run(side, false, false);
           });
    script(c, {"ret=0"}, {"GetAnimHierarchy"},
           "w56 busted ped null", [&](int side) {
               run(side, false, true);
           });
    script(c, {"end=" + vecStr({13.0f, 24.0f, 34.69f}),
               "timer=500", "ret=1"},
           {}, "w56 busted t setengah", [&](int side) {
               g_fix[side].timerMs = 500;
               g_pre.losClear.set({1});
               run(side, false, false);
           });
}
