// Differential A/B wave 54: upgrade parsial gelombang 24 --
// cluster CCarCtrl dispatch kecil (8 simbol, 1.460 byte:
// GetAIPlaneToDoDogFightAgainstPlayer/
// SteerAIPlaneTowardsTargetCoors/SteerAIPlaneToFollowEntity/
// SteerAICarWithPhysicsTryingToBlockTarget/
// JoinCarWithRoadAccordingToMission/
// SlowCarOnRailsDownForTrafficAndLights/
// TestWhetherToFirePlaneGuns/GetAIPlaneToAttackPlayer).
// HEAD 649b34e (wave53), verified 12.636/18.265.
//
// Asal parsial: proposals/platform/01-ccarctrl.md memberi
// kedelapan simbol ini kelas B (dispatch ke FlyAIPlane/
// HeadingForTarget/JoinCarWithRoadSystem(+GotoCoors)/
// traffic-lights+FindMaximumSpeed/FireFixedMachineGuns,
// target/player global, graf node + sektor di seberang
// sink). Alasan itu gugur dengan perekam GOT pola
// wave37-53: 19 sink diganti perekam preset/queue lewat
// slot GOT di kedua DSO (slot rev "rev_<mangled>",
// fallback nama polos, keduanya dipatch bila dua-duanya
// ada; semua slot bernama sama dipatch), dan 2 global
// data CTimer (m_FrameCounter/ms_fTimeStep) dialihkan
// lewat slot GOT-nya ke storage fabrikasi per sisi.
// Setup per case hanya mematch sink/global mask case
// itu, jadi slot yang hilang hanya menggagalkan case
// terkait. Tidak ada path/sektor/player/render hidup:
// semua yang disentuh badan adalah log perekam +
// storage fabrikasi (kendaraan 0xC68, kendaraan player
// 0xC68, target/ped, 2 matriks). Panggilan self se-TU
// yang menjadi sink (FlyAIPlaneInCertainDirection,
// TriggerDogFightMoves, TestWhetherToFirePlaneGuns di
// case AttackPlayer, GetAIPlaneToDoDogFight,
// JoinCarWithRoadSystem/GotoCoors,
// FindMaximumSpeedForThisCarInTraffic,
// SteerAICarWithPhysicsHeadingForTarget) dipatch
// sebagai perekam dan TIDAK diklaim file ini kecuali
// TestWhetherToFirePlaneGuns yang diklaim case-nya
// sendiri yang memanggilnya literal (di case itu sink
// TestWhether tidak dipatch). CVector::Normalise +
// sinf/cosf heading TIDAK dipatch: implementasi tiap
// sisi (inline atau call) jalan apa adanya, cabang
// dot>0,8 teramati lewat perekam FireFixedMachineGuns.
// Semantik perekam yang memutasi dinyatakan eksplisit:
// HeadingForTarget menulis preset steer/gas/brake/
// handBrake ke out-pointer yang diterimanya (nilai
// awal out ikut dilog, jadi pemetaan pointer terbukti);
// perekam lain hanya mengembalikan preset queue
// (FindPlayerCoors/GetATanOfXY/FindPlayerVehicle/
// FindPlayerPed/FindPlayerEntity/GetVehicleAppearance/
// ShouldCarStopForLight/Bridge/CarHasReasonToStop/
// FindMaximumSpeed/JoinGotoCoors) atau mencatat saja
// (ModifySpeed tidak menulis field kecepatan -- badan
// sesudahnya selesai, state kedua sisi sama).
// Perilaku di seberang sink (terbang/steer/path/
// traffic-light/tembak sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-53 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl, RQES2, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback Vehicle/Clump/
// VehicleModelInfo, CustomBuilding, RwRenderState,
// OpenGLLights, CShadowCamera/RealTimeShadow/
// specialfx, TextureDatabaseRuntime, PlantMgr/
// PostEffects/WaterLevel, Grass, CarPlate, CFileLoader,
// CAEAudioHardware, p2core, ProcObjects, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0, CRope,
// CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested
// Init file-parse, loader Init_overlay mahal, sisa
// CObject besar (sebagian hanya sink perekam bernama
// di sini: tidak ada yang dari daftar itu selain
// nama kelas target/vehicle pada argumen).
// Pembanding termurah berikutnya dinilai ulang dari
// ledger (subset 8 simbol terkecil per class/TU, di
// luar daftar hindari): Vehicle.cpp callback 696 byte
// dan CEventHandler Compute*Response 1.612 byte
// (Events) keduanya daftar hindari; CCamera 8 simbol
// non-D0 terkecil 1.856 byte dengan sink audio/mirror/
// RwCamera lebih banyak; CCarCtrl cluster ini 8/1.460
// satu fixture kendaraan/target/player. Sisa CCarCtrl
// yang TIDAK diambil: GetAIPlaneToFlyInDirection
// 4 byte thunk/skeleton, lalu RemoveDistantCars
// (pool+delete+roadblock spawn), SwitchBetweenPhysics
// AndGhost (ColStore daftar hindari), PickNextNode
// AccordingStrategy/FindPathDirection (graf node
// ThePaths), GenerateRandomCars/GetNewVehicle/
// PossiblyFireHSMissile/FireHeliRockets (spawn/
// projectile stub) dan badan besar sisanya --
// gelombang berikutnya. Simbol CCarCtrl kelas A
// proposal sudah diklaim gelombang sebelumnya, tidak
// diambil ulang.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.792 baris; sesudah file ini
// 1.784 baris), dipanggil literal di body case-nya
// pada cabang pembentuk badannya:
//   w54_dogfight_player
//     CCarCtrl::GetAIPlaneToDoDogFightAgainstPlayer
//     0x3BBAC8
//   w54_steer_plane_coors
//     CCarCtrl::SteerAIPlaneTowardsTargetCoors 0x3B9B74
//   w54_steer_plane_follow
//     CCarCtrl::SteerAIPlaneToFollowEntity 0x3BA834
//   w54_block_target
//     CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget
//     0x3B7BB8
//   w54_join_mission
//     CCarCtrl::JoinCarWithRoadAccordingToMission
//     0x3B016C
//   w54_slow_rails
//     CCarCtrl::SlowCarOnRailsDownForTrafficAndLights
//     0x3B1090
//   w54_fire_guns
//     CCarCtrl::TestWhetherToFirePlaneGuns 0x3BDC08
//   w54_attack_player
//     CCarCtrl::GetAIPlaneToAttackPlayer 0x3BA72C
//
// Cakupan cabang:
// - DogFightAgainstPlayer: playerVeh ada (target=PVEH,
//   FindPlayerPed absen), playerVeh null (target=PED).
// - SteerPlaneCoors: posisi transform + matriks, delta
//   target persis ke GetATanOfXY, BF4=preset, Fly.
// - SteerPlaneFollow: target null (tanpa sink, BF4
//   sentinel utuh), target transform, target+veh
//   matriks.
// - BlockTarget: target+vel dijumlah per sumbu,
//   exception null, argumen target entity diabaikan
//   (TARGET vs null hasil sama), out-pointer preset.
// - JoinMission: semua 49 mode terdaftar per grup
//   (system/player-coors/target-coors/target-entity)
//   + mode default + target-entity null + isBoat
//   true/false; marker mode per panggilan di log.
// - SlowRails: stagger frame+seed, light true
//   (bridge absen short-circuit), bridge true, bebas
//   FindMaximumSpeed; ModifySpeed deselerasi (lantai
//   target + pengurangan), speed<0,1 -> 0, speed==0
//   return, akselerasi (cap target + kenaikan),
//   target==speed tanpa ModifySpeed. Timestep 2,0
//   (perkalian koefisien eksak biner, tanpa beda FMA).
// - FireGuns: target null, dist>150, dist==0, dist
//   tepat 150 tembak, dot<=0,8 tidak, dot>0,8 tembak
//   (forward matriks), forward heading tembak/tidak.
// - AttackPlayer: playerVeh null, appearance 4 ->
//   Trigger, appearance bukan 4, entity null tetap
//   TestWhether; urutan sink lengkap terlog.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan/akses langsung / nama
// slot rev beda dari dua kandidat), setup case
// terkait gagal eksplisit: klaim tidak diturunkan ke
// bukti state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT ke-19 sink
// + 2 global di kedua DSO dan nama slot rev-nya
// belum terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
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

namespace wave54 {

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

// Offset field (Entity.h/Placeable.h/Matrix.h + CarCtrl.cpp).
enum {
    kTransform = 0x08, kHeading = 0x14, kPMat = 0x18,
    kRandomSeed = 0x30, kDrivingMode = 0x4EA,
    kSpeedMult = 0x4F8, kTargetSpeed = 0x4FC,
    kTargetCoors = 0x51C, kTargetEntity = 0x550,
    kVehicleType = 0x738, kPlaneAngle = 0xBF4, kMatPos = 0x30,
};

struct Fixture {
    alignas(16) unsigned char veh[0xC68];
    alignas(16) unsigned char pveh[0xC68];
    alignas(16) unsigned char target[0x198];
    alignas(16) unsigned char ped[0x198];
    alignas(16) unsigned char mat[0x50];
    alignas(16) unsigned char tmat[0x50];
    uint32_t frameCounter = 0;
    float timeStep = 2.0f;
};
Fixture g_fix[2];
int g_side = 0;
float g_steer = 0, g_gas = 0, g_brake = 0;
bool g_hand = false;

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
        {F.veh, sizeof F.veh, "VEH"},
        {F.pveh, sizeof F.pveh, "PVEH"},
        {F.target, sizeof F.target, "TARGET"},
        {F.ped, sizeof F.ped, "PED"},
        {F.mat, sizeof F.mat, "MAT"},
        {F.tmat, sizeof F.tmat, "TMAT"},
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
struct FQueue {
    std::vector<float> v;
    size_t i = 0;
    float next(float def, std::string& mark) {
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue playerVehMode;    // 0 null, 1 PVEH
    Queue playerEntMode;    // 0 null, 1 TARGET, 2 PED
    Queue appearance, light, bridge, reason, gotoRet;
    FQueue atanRet, maxSpeed;
    std::vector<Vec3> coorsQ;
    size_t coorsI = 0;
    float steerOut = 0, gasOut = 0, brakeOut = 0;
    int handOut = 0;
    Vec3 nextCoors(std::string& mark) {
        if (coorsI >= coorsQ.size()) { mark = ":EMPTY"; return {0, 0, 0}; }
        return coorsQ[coorsI++];
    }
};
Preset g_pre;
void resetRun() { g_out.clear(); g_pre = Preset{}; }

using VoidThisFn = void (*)(void*);
using BlockFn = void (*)(void*, void*, float, float, float, float,
                         float*, float*, float*, bool*);
using FireFn = void (*)(void*, void*);
struct Fns {
    VoidThisFn dogfightPlayer[2], steerCoors[2], steerFollow[2];
    VoidThisFn joinMission[2], slowRails[2], attack[2];
    BlockFn block[2];
    FireFn fire[2];
};
Fns* g_fns = nullptr;

// ---------------------------------------------------------- perekam
void* rec_FindPlayerVehicle(int32_t i, uint32_t b) {
    std::string mark;
    int mode = g_pre.playerVehMode.next(0, mark);
    void* ret = mode ? (void*)g_fix[g_side].pveh : nullptr;
    out("FindPlayerVehicle(" + num(i) + "," + num(b & 0xff) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void* rec_FindPlayerPed(int32_t i) {
    void* ret = g_fix[g_side].ped;
    out("FindPlayerPed(" + num(i) + ")->" + tagPtr(ret));
    return ret;
}
void* rec_FindPlayerEntity(int32_t i) {
    std::string mark;
    int mode = g_pre.playerEntMode.next(0, mark);
    void* ret = mode == 1 ? (void*)g_fix[g_side].target
                : mode == 2 ? (void*)g_fix[g_side].ped : nullptr;
    out("FindPlayerEntity(" + num(i) + ")->" + tagPtr(ret) + mark);
    return ret;
}
Vec3 rec_FindPlayerCoors(int32_t i) {
    std::string mark;
    Vec3 ret = g_pre.nextCoors(mark);
    out("FindPlayerCoors(" + num(i) + ")->" + vecStr(ret) + mark);
    return ret;
}
float rec_CGeneral_GetATanOfXY(float x, float y) {
    std::string mark;
    float ret = g_pre.atanRet.next(0.0f, mark);
    out("GetATanOfXY(" + fbits(x) + "," + fbits(y) + ")->" +
        fbits(ret) + mark);
    return ret;
}
#define REC1P(fn, label) \
    void fn(void* a) { out(std::string(label) + "(" + tagPtr(a) + ")"); }
REC1P(rec_FlyAIPlane, "FlyAIPlaneInCertainDirection")
REC1P(rec_GetAIPlaneToDoDogFight, "GetAIPlaneToDoDogFight")
REC1P(rec_JoinSystem, "JoinCarWithRoadSystem")
REC1P(rec_FireFixedMachineGuns, "FireFixedMachineGuns")
void rec_TriggerDogFightMoves(void* a, void* b) {
    out("TriggerDogFightMoves(" + tagPtr(a) + "," + tagPtr(b) + ")");
}
void rec_TestWhetherToFirePlaneGuns(void* a, void* b) {
    out("TestWhetherToFirePlaneGuns(" + tagPtr(a) + "," + tagPtr(b) + ")");
}
int32_t rec_CVehicle_GetVehicleAppearance(const void* a) {
    std::string mark;
    int v = g_pre.appearance.next(0, mark);
    out("GetVehicleAppearance(" + tagPtr(a) + ")->" + num(v) + mark);
    return v;
}
void rec_HeadingForTarget(void* veh, void* exc, float tx, float ty,
                          float* steer, float* gas, float* brake,
                          bool* hand) {
    out("HeadingForTarget(" + tagPtr(veh) + "," + tagPtr(exc) + "," +
        fbits(tx) + "," + fbits(ty) + ",in=(" + fbits(*steer) + "," +
        fbits(*gas) + "," + fbits(*brake) + "," + num(*hand ? 1 : 0) +
        "))->out=(" + fbits(g_pre.steerOut) + "," + fbits(g_pre.gasOut) +
        "," + fbits(g_pre.brakeOut) + "," + num(g_pre.handOut) + ")");
    *steer = g_pre.steerOut;
    *gas = g_pre.gasOut;
    *brake = g_pre.brakeOut;
    *hand = g_pre.handOut != 0;
}
uint8_t rec_JoinGoto(void* veh, const Vec3* coors, uint32_t a, uint32_t b) {
    std::string mark;
    int ret = g_pre.gotoRet.next(0, mark);
    std::string src = tagPtr(coors);
    if (src == "BADPTR") src = "temp";  // CVector temporary di stack
    out("JoinCarWithRoadSystemGotoCoors(" + tagPtr(veh) + "," +
        vecStr(*coors) + "," + num(a & 0xff) + "," + num(b & 0xff) +
        ",src=" + src + ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
bool rec_ShouldCarStopForLight(void* veh, uint32_t b) {
    std::string mark;
    int v = g_pre.light.next(0, mark);
    out("ShouldCarStopForLight(" + tagPtr(veh) + "," + num(b & 0xff) +
        ")->" + num(v) + mark);
    return v != 0;
}
bool rec_ShouldCarStopForBridge(void* veh) {
    std::string mark;
    int v = g_pre.bridge.next(0, mark);
    out("ShouldCarStopForBridge(" + tagPtr(veh) + ")->" + num(v) + mark);
    return v != 0;
}
bool rec_CarHasReasonToStop(void* veh) {
    std::string mark;
    int v = g_pre.reason.next(0, mark);
    out("CarHasReasonToStop(" + tagPtr(veh) + ")->" + num(v) + mark);
    return v != 0;
}
float rec_FindMaximumSpeed(void* veh) {
    std::string mark;
    float v = g_pre.maxSpeed.next(0.0f, mark);
    out("FindMaximumSpeedForThisCarInTraffic(" + tagPtr(veh) + ")->" +
        fbits(v) + mark);
    return v;
}
void rec_ModifySpeed(void* autopilot, float speed) {
    out("ModifySpeed(" + tagPtr(autopilot) + "," + fbits(speed) + ")");
}

void seedMat(unsigned char* m, float tx, float ty, float tz,
             float fwdx, float fwdy, float fwdz) {
    std::memset(m, 0, 0x50);
    wr<float>(m, 0x00, 1.0f);   // xx
    wr<float>(m, 0x10, fwdx);   // xy (forward)
    wr<float>(m, 0x14, fwdy);   // yy
    wr<float>(m, 0x18, fwdz);   // zy
    wr<float>(m, 0x28, 1.0f);   // zz
    wr<float>(m, kMatPos, tx);
    wr<float>(m, kMatPos + 4, ty);
    wr<float>(m, kMatPos + 8, tz);
}
void seedEntity(unsigned char* e, float x, float y, float z) {
    wr<float>(e, kTransform, x);
    wr<float>(e, kTransform + 4, y);
    wr<float>(e, kTransform + 8, z);
    wr<float>(e, kHeading, 0.0f);
    wr<void*>(e, kPMat, nullptr);
}
void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.frameCounter = 0;
    F.timeStep = 2.0f;
    seedEntity(F.veh, 10.0f, 20.0f, 30.0f);
    wr<uint16_t>(F.veh, kRandomSeed, 0);
    wr<int8_t>(F.veh, kDrivingMode, 0);
    wr<float>(F.veh, kSpeedMult, 10.0f);
    wr<float>(F.veh, kTargetSpeed, 10.0f);
    wr<float>(F.veh, kTargetCoors, 100.0f);
    wr<float>(F.veh, kTargetCoors + 4, 200.0f);
    wr<float>(F.veh, kTargetCoors + 8, 300.0f);
    wr<void*>(F.veh, kTargetEntity, nullptr);
    wr<int32_t>(F.veh, kVehicleType, 0);
    wr<float>(F.veh, kPlaneAngle, -9.0f);
    seedEntity(F.pveh, 40.0f, 50.0f, 60.0f);
    seedEntity(F.target, 70.0f, 80.0f, 90.0f);
    seedEntity(F.ped, -10.0f, -20.0f, -30.0f);
    seedMat(F.mat, 10.0f, 20.0f, 30.0f, 0.0f, 1.0f, 0.0f);
    seedMat(F.tmat, 70.0f, 80.0f, 90.0f, 0.0f, 1.0f, 0.0f);
    g_steer = 1.5f; g_gas = 2.5f; g_brake = 3.5f; g_hand = true;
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

constexpr uint32_t kM_dogfight = 1u << 0;
constexpr uint32_t kM_steerCoors = 1u << 1;
constexpr uint32_t kM_steerFollow = 1u << 2;
constexpr uint32_t kM_block = 1u << 3;
constexpr uint32_t kM_join = 1u << 4;
constexpr uint32_t kM_slow = 1u << 5;
constexpr uint32_t kM_fire = 1u << 6;
constexpr uint32_t kM_attack = 1u << 7;

struct Sink { const char* mangled; void* fn; uint32_t mask; };
const Sink kSinks[] = {
    {"_Z17FindPlayerVehicleib", reinterpret_cast<void*>(&rec_FindPlayerVehicle), kM_dogfight | kM_attack},
    {"_Z13FindPlayerPedi", reinterpret_cast<void*>(&rec_FindPlayerPed), kM_dogfight},
    {"_ZN8CCarCtrl22GetAIPlaneToDoDogFightEP11CAutomobile", reinterpret_cast<void*>(&rec_GetAIPlaneToDoDogFight), kM_dogfight},
    {"_ZN8CGeneral11GetATanOfXYEff", reinterpret_cast<void*>(&rec_CGeneral_GetATanOfXY), kM_steerCoors | kM_steerFollow | kM_attack},
    {"_ZN8CCarCtrl28FlyAIPlaneInCertainDirectionEP6CPlane", reinterpret_cast<void*>(&rec_FlyAIPlane), kM_steerCoors | kM_steerFollow | kM_attack},
    {"_ZN8CCarCtrl37SteerAICarWithPhysicsHeadingForTargetEP8CVehicleP9CPhysicalffPfS4_S4_Pb", reinterpret_cast<void*>(&rec_HeadingForTarget), kM_block},
    {"_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle", reinterpret_cast<void*>(&rec_JoinSystem), kM_join},
    {"_ZN8CCarCtrl30JoinCarWithRoadSystemGotoCoorsEP8CVehicleRK7CVectorbb", reinterpret_cast<void*>(&rec_JoinGoto), kM_join},
    {"_Z15FindPlayerCoorsi", reinterpret_cast<void*>(&rec_FindPlayerCoors), kM_join | kM_attack},
    {"_ZN14CTrafficLights21ShouldCarStopForLightEP8CVehicleb", reinterpret_cast<void*>(&rec_ShouldCarStopForLight), kM_slow},
    {"_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle", reinterpret_cast<void*>(&rec_ShouldCarStopForBridge), kM_slow},
    {"_ZN6CCarAI18CarHasReasonToStopEP8CVehicle", reinterpret_cast<void*>(&rec_CarHasReasonToStop), kM_slow},
    {"_ZN8CCarCtrl35FindMaximumSpeedForThisCarInTrafficEP8CVehicle", reinterpret_cast<void*>(&rec_FindMaximumSpeed), kM_slow},
    {"_ZN10CAutoPilot11ModifySpeedEf", reinterpret_cast<void*>(&rec_ModifySpeed), kM_slow},
    {"_ZN8CVehicle20FireFixedMachineGunsEv", reinterpret_cast<void*>(&rec_FireFixedMachineGuns), kM_fire},
    {"_Z16FindPlayerEntityi", reinterpret_cast<void*>(&rec_FindPlayerEntity), kM_attack},
    {"_ZNK8CVehicle20GetVehicleAppearanceEv", reinterpret_cast<void*>(&rec_CVehicle_GetVehicleAppearance), kM_attack},
    {"_ZN8CCarCtrl20TriggerDogFightMovesEP8CVehicleS1_", reinterpret_cast<void*>(&rec_TriggerDogFightMoves), kM_attack},
    {"_ZN8CCarCtrl26TestWhetherToFirePlaneGunsEP8CVehicleP7CEntity", reinterpret_cast<void*>(&rec_TestWhetherToFirePlaneGuns), kM_attack},
};

struct DataSlot {
    const char* mangled;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"_ZN6CTimer14m_FrameCounterE", {&g_fix[0].frameCounter, &g_fix[1].frameCounter}, kM_slow},
    {"_ZN6CTimer12ms_fTimeStepE", {&g_fix[0].timeStep, &g_fix[1].timeStep}, kM_slow},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN8CCarCtrl35GetAIPlaneToDoDogFightAgainstPlayerEP11CAutomobile", f.dogfightPlayer[0], f.dogfightPlayer[1]) ||
        !c.pair("_ZN8CCarCtrl30SteerAIPlaneTowardsTargetCoorsEP11CAutomobile", f.steerCoors[0], f.steerCoors[1]) ||
        !c.pair("_ZN8CCarCtrl26SteerAIPlaneToFollowEntityEP11CAutomobile", f.steerFollow[0], f.steerFollow[1]) ||
        !c.pair("_ZN8CCarCtrl40SteerAICarWithPhysicsTryingToBlockTargetEP8CVehicleP7CEntityffffPfS4_S4_Pb", f.block[0], f.block[1]) ||
        !c.pair("_ZN8CCarCtrl33JoinCarWithRoadAccordingToMissionEP8CVehicle", f.joinMission[0], f.joinMission[1]) ||
        !c.pair("_ZN8CCarCtrl37SlowCarOnRailsDownForTrafficAndLightsEP8CVehicle", f.slowRails[0], f.slowRails[1]) ||
        !c.pair("_ZN8CCarCtrl26TestWhetherToFirePlaneGunsEP8CVehicleP7CEntity", f.fire[0], f.fire[1]) ||
        !c.pair("_ZN8CCarCtrl24GetAIPlaneToAttackPlayerEP11CAutomobile", f.attack[0], f.attack[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.dogfightPlayer[side]);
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
            c.check(found, (std::string("w54 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.mangled).c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + d.mangled, d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            c.check(found, (std::string("w54 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.mangled).c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w54 GOT patch sink+global ccarctrl");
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
    unsigned char copy[0xC68];
    std::memcpy(copy, F.veh, sizeof copy);
    wr<void*>(copy, kPMat, nullptr);
    wr<void*>(copy, kTargetEntity, nullptr);
    std::string s = "state(angle=" + fbits(rd<float>(F.veh, kPlaneAngle)) +
        ",targetEnt=" + tagPtr(rd<void*>(F.veh, kTargetEntity)) +
        ",mode=" + num(rd<int8_t>(F.veh, kDrivingMode)) +
        ",type=" + num(rd<int32_t>(F.veh, kVehicleType)) +
        ",speedMult=" + fbits(rd<float>(F.veh, kSpeedMult)) +
        ",targetSpeed=" + fbits(rd<float>(F.veh, kTargetSpeed)) +
        ",targetCoors=" + vecStr({rd<float>(F.veh, kTargetCoors),
                                  rd<float>(F.veh, kTargetCoors + 4),
                                  rd<float>(F.veh, kTargetCoors + 8)}) +
        ",vehPos=" + vecStr({rd<float>(F.veh, kTransform),
                             rd<float>(F.veh, kTransform + 4),
                             rd<float>(F.veh, kTransform + 8)}) +
        ",matPos=" + vecStr({rd<float>(F.mat, kMatPos),
                             rd<float>(F.mat, kMatPos + 4),
                             rd<float>(F.mat, kMatPos + 8)}) +
        ",frame=" + num(F.frameCounter) +
        ",step=" + fbits(F.timeStep) +
        ",out=(" + fbits(g_steer) + "," + fbits(g_gas) + "," +
        fbits(g_brake) + "," + num(g_hand ? 1 : 0) + ")" +
        ",vehHash=" + hashBytes(copy, sizeof copy) + ")";
    return s;
}

} // namespace wave54

// ------------------------------------------------------------- cases
DT_TEST(wave54, w54_dogfight_player, "_ZN8CCarCtrl35GetAIPlaneToDoDogFightAgainstPlayerEP11CAutomobile") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_dogfight)) return;
    auto run = [&](int side) {
        f.dogfightPlayer[side](g_fix[side].veh);
        out(stateLine(side));
    };
    script(c, {"FindPlayerVehicle(-1,0)->PVEH",
               "GetAIPlaneToDoDogFight(VEH)", "targetEnt=PVEH"},
           {"FindPlayerPed"},
           "w54 dogfight playerVeh ada", [&](int side) {
               g_pre.playerVehMode.set({1});
               run(side);
           });
    script(c, {"FindPlayerVehicle(-1,0)->null",
               "FindPlayerPed(-1)->PED",
               "GetAIPlaneToDoDogFight(VEH)", "targetEnt=PED"},
           {},
           "w54 dogfight playerVeh null", [&](int side) {
               g_pre.playerVehMode.set({0});
               run(side);
           });
}

DT_TEST(wave54, w54_steer_plane_coors, "_ZN8CCarCtrl30SteerAIPlaneTowardsTargetCoorsEP11CAutomobile") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_steerCoors)) return;
    auto run = [&](int side) {
        f.steerCoors[side](g_fix[side].veh);
        out(stateLine(side));
    };
    script(c, {"GetATanOfXY(" + fbits(90.0f) + "," + fbits(180.0f) +
                   ")->" + fbits(0.5f),
               "FlyAIPlaneInCertainDirection(VEH)",
               "angle=" + fbits(0.5f)},
           {},
           "w54 steer plane coors transform", [&](int side) {
               g_pre.atanRet.v = {0.5f};
               run(side);
           });
    script(c, {"GetATanOfXY(" + fbits(-110.0f) + "," + fbits(-220.0f) +
                   ")->" + fbits(-1.25f),
               "angle=" + fbits(-1.25f)},
           {},
           "w54 steer plane coors matriks", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.veh, kPMat, F.mat);
               wr<float>(F.mat, kMatPos, 210.0f);
               wr<float>(F.mat, kMatPos + 4, 420.0f);
               g_pre.atanRet.v = {-1.25f};
               run(side);
           });
}

DT_TEST(wave54, w54_steer_plane_follow, "_ZN8CCarCtrl26SteerAIPlaneToFollowEntityEP11CAutomobile") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_steerFollow)) return;
    auto run = [&](int side) {
        f.steerFollow[side](g_fix[side].veh);
        out(stateLine(side));
    };
    script(c, {"angle=" + fbits(-9.0f), "targetEnt=null"},
           {"GetATanOfXY", "FlyAIPlane"},
           "w54 steer plane follow target null", [&](int side) {
               run(side);
           });
    script(c, {"GetATanOfXY(" + fbits(60.0f) + "," + fbits(60.0f) +
                   ")->" + fbits(0.75f),
               "FlyAIPlaneInCertainDirection(VEH)"},
           {},
           "w54 steer plane follow transform", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.veh, kTargetEntity, F.target);
               g_pre.atanRet.v = {0.75f};
               run(side);
           });
    script(c, {"GetATanOfXY(" + fbits(-20.0f) + "," + fbits(40.0f) +
                   ")->" + fbits(-0.5f)},
           {},
           "w54 steer plane follow matriks", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.veh, kTargetEntity, F.target);
               wr<void*>(F.veh, kPMat, F.mat);       // pos (10,20,30)
               wr<void*>(F.target, kPMat, F.tmat);
               wr<float>(F.tmat, kMatPos, -10.0f);
               wr<float>(F.tmat, kMatPos + 4, 60.0f);
               g_pre.atanRet.v = {-0.5f};
               run(side);
           });
}

DT_TEST(wave54, w54_block_target, "_ZN8CCarCtrl40SteerAICarWithPhysicsTryingToBlockTargetEP8CVehicleP7CEntityffffPfS4_S4_Pb") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_block)) return;
    auto run = [&](int side, void* tgt) {
        f.block[side](g_fix[side].veh, tgt, 100.5f, -50.25f, 0.5f, 0.25f,
                      &g_steer, &g_gas, &g_brake, &g_hand);
        out(stateLine(side));
    };
    script(c, {"HeadingForTarget(VEH,null," + fbits(101.0f) + "," +
                   fbits(-50.0f) + ",in=(" + fbits(1.5f) + "," +
                   fbits(2.5f) + "," + fbits(3.5f) + ",1))->out=(" +
                   fbits(-0.25f) + "," + fbits(0.5f) + "," +
                   fbits(0.75f) + ",0)",
               "out=(" + fbits(-0.25f) + "," + fbits(0.5f) + "," +
                   fbits(0.75f) + ",0)"},
           {},
           "w54 block target entity diabaikan", [&](int side) {
               g_pre.steerOut = -0.25f; g_pre.gasOut = 0.5f;
               g_pre.brakeOut = 0.75f; g_pre.handOut = 0;
               run(side, g_fix[side].target);
           });
    script(c, {"HeadingForTarget(VEH,null," + fbits(101.0f) + "," +
                   fbits(-50.0f) + ","},
           {},
           "w54 block target null hasil sama", [&](int side) {
               g_pre.steerOut = -0.25f; g_pre.gasOut = 0.5f;
               g_pre.brakeOut = 0.75f; g_pre.handOut = 0;
               run(side, nullptr);
           });
    script(c, {"HeadingForTarget(VEH,null," + fbits(-0.5f) + "," +
                   fbits(0.25f) + ","},
           {},
           "w54 block vel negatif", [&](int side) {
               g_pre.steerOut = 0.125f; g_pre.gasOut = 0.0f;
               g_pre.brakeOut = 1.0f; g_pre.handOut = 1;
               f.block[side](g_fix[side].veh, g_fix[side].target,
                             10.0f, 20.0f, -10.5f, -19.75f,
                             &g_steer, &g_gas, &g_brake, &g_hand);
               out(stateLine(side));
           });
}

DT_TEST(wave54, w54_join_mission, "_ZN8CCarCtrl33JoinCarWithRoadAccordingToMissionEP8CVehicle") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_join)) return;
    auto runModes = [&](int side, const std::vector<int>& modes) {
        Fixture& F = g_fix[side];
        for (int mode : modes) {
            wr<int8_t>(F.veh, kDrivingMode, (int8_t)mode);
            out("mode=" + num(mode));
            f.joinMission[side](F.veh);
        }
        out(stateLine(side));
    };
    script(c, {"mode=0\nJoinCarWithRoadSystem(VEH)",
               "mode=50\nJoinCarWithRoadSystem(VEH)"},
           {"GotoCoors", "FindPlayerCoors"},
           "w54 join grup system", [&](int side) {
               runModes(side, {0, 1, 7, 10, 11, 34, 45, 46, 49, 50});
           });
    script(c, {"mode=2\nFindPlayerCoors(-1)->" + vecStr({1.0f, 2.0f, 3.0f}),
               "JoinCarWithRoadSystemGotoCoors(VEH," +
                   vecStr({12.0f, 2.0f, 3.0f}) + ",0,1,src=temp)->7"},
           {"JoinCarWithRoadSystem(VEH)"},
           "w54 join grup player boat", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.veh, kVehicleType, 5);
               for (int i = 0; i < 12; ++i)
                   g_pre.coorsQ.push_back({1.0f + (float)i, 2.0f, 3.0f});
               g_pre.gotoRet.set({7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7});
               runModes(side, {2, 3, 4, 5, 6, 21, 24, 25, 26, 43, 44, 64});
           });
    script(c, {"mode=8\nJoinCarWithRoadSystemGotoCoors(VEH," +
                   vecStr({100.0f, 200.0f, 300.0f}) +
                   ",0,0,src=VEH+0x51c)->3",
               "mode=33\nJoinCarWithRoadSystemGotoCoors"},
           {"FindPlayerCoors", "JoinCarWithRoadSystem(VEH)"},
           "w54 join grup target coors", [&](int side) {
               g_pre.gotoRet.set({3, 3, 3, 3, 3, 3});
               runModes(side, {8, 9, 12, 13, 14, 33});
           });
    script(c, {"JoinCarWithRoadSystemGotoCoors(VEH," +
                   vecStr({70.0f, 80.0f, 90.0f}) + ",0,1,src=temp)->5"},
           {"FindPlayerCoors"},
           "w54 join grup target entity boat", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.veh, kVehicleType, 5);
               wr<void*>(F.veh, kTargetEntity, F.target);
               g_pre.gotoRet.set({5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
                                  5, 5, 5, 5, 5, 5, 5, 5, 5, 5});
               runModes(side, {15, 16, 17, 18, 19, 27, 28, 29, 30, 31,
                               32, 52, 53, 54, 55, 60, 61, 65, 66, 67, 68});
           });
    script(c, {"mode=15", "mode=68", "targetEnt=null"},
           {"GotoCoors", "JoinCarWithRoadSystem(VEH)", "FindPlayerCoors"},
           "w54 join grup entity null", [&](int side) {
               runModes(side, {15, 68});
           });
    script(c, {"mode=-1", "mode=100"},
           {"GotoCoors", "JoinCarWithRoadSystem(VEH)", "FindPlayerCoors"},
           "w54 join mode default", [&](int side) {
               runModes(side, {-1, 20, 22, 23, 35, 47, 48, 51, 56,
                               62, 63, 69, 100});
           });
}

DT_TEST(wave54, w54_slow_rails, "_ZN8CCarCtrl37SlowCarOnRailsDownForTrafficAndLightsEP8CVehicle") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_slow)) return;
    auto run = [&](int side) {
        f.slowRails[side](g_fix[side].veh);
        out(stateLine(side));
    };
    // Stagger: (frame 1 + seed 0) & 3 != 0, target = field 0x4FC.
    script(c, {"ModifySpeed(VEH+0x4c0," +
                   fbits(10.0f - 0.7f * 2.0f) + ")",
               "targetSpeed=" + fbits(0.0f)},
           {"ShouldCarStop", "FindMaximumSpeed", "CarHasReason"},
           "w54 slow stagger deselerasi", [&](int side) {
               Fixture& F = g_fix[side];
               F.frameCounter = 1;
               wr<float>(F.veh, kTargetSpeed, 0.0f);
               run(side);
           });
    script(c, {"ModifySpeed(VEH+0x4c0," + fbits(9.0f) + ")"},
           {"ShouldCarStop"},
           "w54 slow stagger lantai target", [&](int side) {
               Fixture& F = g_fix[side];
               F.frameCounter = 2;
               wr<uint16_t>(F.veh, kRandomSeed, 1);  // (2+1)&3=3
               wr<float>(F.veh, kTargetSpeed, 9.0f);
               run(side);
           });
    script(c, {"ModifySpeed(VEH+0x4c0," + fbits(0.0f) + ")"},
           {},
           "w54 slow speed di bawah 0,1", [&](int side) {
               Fixture& F = g_fix[side];
               F.frameCounter = 1;
               wr<float>(F.veh, kSpeedMult, 0.05f);
               wr<float>(F.veh, kTargetSpeed, 0.0f);
               run(side);
           });
    script(c, {"state("}, {"ModifySpeed"},
           "w54 slow speed nol return", [&](int side) {
               Fixture& F = g_fix[side];
               F.frameCounter = 1;
               wr<float>(F.veh, kSpeedMult, 0.0f);
               wr<float>(F.veh, kTargetSpeed, -1.0f);
               run(side);
           });
    script(c, {"ModifySpeed(VEH+0x4c0," +
                   fbits(10.0f + 0.05f * 2.0f) + ")"},
           {},
           "w54 slow stagger akselerasi", [&](int side) {
               Fixture& F = g_fix[side];
               F.frameCounter = 3;
               wr<float>(F.veh, kTargetSpeed, 20.0f);
               run(side);
           });
    script(c, {"ModifySpeed(VEH+0x4c0," + fbits(10.05f) + ")"},
           {},
           "w54 slow akselerasi cap target", [&](int side) {
               Fixture& F = g_fix[side];
               F.frameCounter = 1;
               wr<float>(F.veh, kTargetSpeed, 10.05f);
               run(side);
           });
    script(c, {"state("}, {"ModifySpeed", "ShouldCarStop"},
           "w54 slow target sama speed", [&](int side) {
               g_fix[side].frameCounter = 1;
               run(side);  // targetSpeed == speedMult == 10
           });
    // Recompute: frame 4 + seed 0 -> stagger 0.
    script(c, {"ShouldCarStopForLight(VEH,0)->1",
               "CarHasReasonToStop(VEH)->1",
               "targetSpeed=" + fbits(0.0f),
               "ModifySpeed(VEH+0x4c0," +
                   fbits(10.0f - 0.7f * 2.0f) + ")"},
           {"ShouldCarStopForBridge", "FindMaximumSpeed"},
           "w54 slow lampu merah", [&](int side) {
               g_fix[side].frameCounter = 4;
               g_pre.light.set({1});
               g_pre.reason.set({1});
               run(side);
           });
    script(c, {"ShouldCarStopForLight(VEH,0)->0",
               "ShouldCarStopForBridge(VEH)->1",
               "CarHasReasonToStop(VEH)->0",
               "targetSpeed=" + fbits(0.0f)},
           {"FindMaximumSpeed"},
           "w54 slow jembatan", [&](int side) {
               g_fix[side].frameCounter = 8;
               g_pre.light.set({0});
               g_pre.bridge.set({1});
               g_pre.reason.set({0});
               run(side);
           });
    script(c, {"ShouldCarStopForLight(VEH,0)->0",
               "ShouldCarStopForBridge(VEH)->0",
               "FindMaximumSpeedForThisCarInTraffic(VEH)->" +
                   fbits(20.0f),
               "targetSpeed=" + fbits(20.0f),
               "ModifySpeed(VEH+0x4c0," +
                   fbits(10.0f + 0.05f * 2.0f) + ")"},
           {"CarHasReason"},
           "w54 slow bebas max speed", [&](int side) {
               g_fix[side].frameCounter = 12;
               g_pre.light.set({0});
               g_pre.bridge.set({0});
               g_pre.maxSpeed.v = {20.0f};
               run(side);
           });
}

DT_TEST(wave54, w54_fire_guns, "_ZN8CCarCtrl26TestWhetherToFirePlaneGunsEP8CVehicleP7CEntity") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_fire)) return;
    auto run = [&](int side, void* tgt) {
        f.fire[side](g_fix[side].veh, tgt);
        out(stateLine(side));
    };
    auto setTarget = [&](int side, float x, float y, float z) {
        Fixture& F = g_fix[side];
        wr<float>(F.target, kTransform, x);
        wr<float>(F.target, kTransform + 4, y);
        wr<float>(F.target, kTransform + 8, z);
    };
    script(c, {"state("}, {"FireFixedMachineGuns"},
           "w54 fire target null", [&](int side) { run(side, nullptr); });
    script(c, {"state("}, {"FireFixedMachineGuns"},
           "w54 fire dist di atas 150", [&](int side) {
               setTarget(side, 161.0f, 20.0f, 30.0f);  // rel (151,0,0)
               wr<void*>(g_fix[side].veh, kPMat, g_fix[side].mat);
               seedMat(g_fix[side].mat, 10.0f, 20.0f, 30.0f,
                       1.0f, 0.0f, 0.0f);
               run(side, g_fix[side].target);
           });
    script(c, {"state("}, {"FireFixedMachineGuns"},
           "w54 fire dist nol", [&](int side) {
               setTarget(side, 10.0f, 20.0f, 30.0f);
               run(side, g_fix[side].target);
           });
    script(c, {"FireFixedMachineGuns(VEH)"}, {},
           "w54 fire dist tepat 150 dot 1", [&](int side) {
               Fixture& F = g_fix[side];
               setTarget(side, 160.0f, 20.0f, 30.0f);  // rel (150,0,0)
               wr<void*>(F.veh, kPMat, F.mat);
               seedMat(F.mat, 10.0f, 20.0f, 30.0f, 1.0f, 0.0f, 0.0f);
               run(side, F.target);
           });
    script(c, {"state("}, {"FireFixedMachineGuns"},
           "w54 fire dot di bawah 0,8", [&](int side) {
               Fixture& F = g_fix[side];
               setTarget(side, 13.0f, 24.0f, 30.0f);  // rel (3,4,0) dot 0,6
               wr<void*>(F.veh, kPMat, F.mat);
               seedMat(F.mat, 10.0f, 20.0f, 30.0f, 1.0f, 0.0f, 0.0f);
               run(side, F.target);
           });
    script(c, {"FireFixedMachineGuns(VEH)"}, {},
           "w54 fire dot di atas 0,8", [&](int side) {
               Fixture& F = g_fix[side];
               setTarget(side, 22.0f, 25.0f, 30.0f);  // rel (12,5,0) dot 12/13
               wr<void*>(F.veh, kPMat, F.mat);
               seedMat(F.mat, 10.0f, 20.0f, 30.0f, 1.0f, 0.0f, 0.0f);
               run(side, F.target);
           });
    script(c, {"FireFixedMachineGuns(VEH)"}, {},
           "w54 fire forward heading depan", [&](int side) {
               // m_pMat null, heading 0 -> forward (0,1,0).
               setTarget(side, 10.0f, 70.0f, 30.0f);
               run(side, g_fix[side].target);
           });
    script(c, {"state("}, {"FireFixedMachineGuns"},
           "w54 fire forward heading belakang", [&](int side) {
               setTarget(side, 10.0f, -30.0f, 30.0f);
               run(side, g_fix[side].target);
           });
}

DT_TEST(wave54, w54_attack_player, "_ZN8CCarCtrl24GetAIPlaneToAttackPlayerEP11CAutomobile") {
    using namespace wave54;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_attack)) return;
    auto run = [&](int side) {
        f.attack[side](g_fix[side].veh);
        out(stateLine(side));
    };
    script(c, {"FindPlayerCoors(-1)->" + vecStr({110.0f, 220.0f, 30.0f}),
               "GetATanOfXY(" + fbits(100.0f) + "," + fbits(200.0f) +
                   ")->" + fbits(0.25f),
               "FlyAIPlaneInCertainDirection(VEH)",
               "FindPlayerVehicle(-1,0)->null",
               "FindPlayerEntity(-1)->TARGET",
               "TestWhetherToFirePlaneGuns(VEH,TARGET)",
               "angle=" + fbits(0.25f)},
           {"TriggerDogFightMoves", "GetVehicleAppearance"},
           "w54 attack playerVeh null", [&](int side) {
               g_pre.coorsQ = {{110.0f, 220.0f, 30.0f}};
               g_pre.atanRet.v = {0.25f};
               g_pre.playerVehMode.set({0});
               g_pre.playerEntMode.set({1});
               run(side);
           });
    script(c, {"GetVehicleAppearance(PVEH)->4",
               "TriggerDogFightMoves(VEH,PVEH)",
               "TestWhetherToFirePlaneGuns(VEH,PED)"},
           {},
           "w54 attack appearance 4 trigger", [&](int side) {
               g_pre.coorsQ = {{-90.0f, -180.0f, 30.0f}};
               g_pre.atanRet.v = {-2.0f};
               g_pre.playerVehMode.set({1});
               g_pre.appearance.set({4});
               g_pre.playerEntMode.set({2});
               run(side);
           });
    script(c, {"GetVehicleAppearance(PVEH)->3",
               "TestWhetherToFirePlaneGuns(VEH,null)"},
           {"TriggerDogFightMoves"},
           "w54 attack appearance bukan 4 entity null", [&](int side) {
               g_pre.coorsQ = {{10.0f, 20.0f, 30.0f}};
               g_pre.atanRet.v = {0.0f};
               g_pre.playerVehMode.set({1});
               g_pre.appearance.set({3});
               g_pre.playerEntMode.set({0});
               run(side);
           });
}
