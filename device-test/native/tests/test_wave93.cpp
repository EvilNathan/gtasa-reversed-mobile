// Differential A/B wave 93: upgrade parsial gelombang 63 --
// kelanjutan kantong CEventHandler yang dibuka wave92:
// 7 Compute*Response berikutnya terkecil
// (7 simbol, 2596 byte:
// ComputePotentialWalkIntoFireResponse 288,
// ComputeShotFiredWhizzedByResponse 288,
// ComputeReviveResponse 296,
// ComputeSeenPanickedPedResponse 304,
// ComputeGotKnockedOverByCarResponse 432,
// ComputePotentialPedCollideResponse 444,
// ComputeDeadPedResponse 544).
// HEAD f4c4f5e (wave92), verified 12.636/18.265.
// Ukuran: 288+288+296+304+432+444+544 = 2596.
//
// Audit ulang (dihitung dari ledger + regex DT_TEST
// gen_includes.py, klaim berkualifikasi alamat dihitung per
// baris, + status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.509 baris / 1.485 nama unik,
// semuanya `reversed`; sesudah file ini 1.502 / 1.478.
// Ketujuh simbol ini adalah baris CEventHandler
// belum-terklaim terkecil yang tersisa (23 baris; berikutnya
// ComputePedEnteredVehicleResponse 716) dan parsial tier B
// di proposals/fclass/events.md +
// library2/08-events-sisa.md dengan alasan generik pra-
// GOT-recorder yang sama seperti wave92 ("sebagian cabang
// saja terisolasi; cabang lain menyentuh intel/group/
// wanted/IK/audio/player global"). Alasan itu gugur oleh
// infra wave37-92 untuk ketujuhnya: badan hanya membaca
// field event/handler/ped/vehicle/intel fabrikasi,
// bercabang atas guard/taskType/flag/preset sink, dan
// memanggil sink ctor/audio/IK/intel/camera yang semuanya
// panggilan PLT biasa. Tiga hal yang dulu tampak menghalangi
// dinilai ulang eksplisit: (1) std::rand di
// ComputeShotFiredWhizzedByResponse adalah panggilan PLT
// `rand` biasa -- slot GOT-nya di kedua DSO diganti perekam
// preset, jadi durasi duck deterministik dan dibandingkan
// persis, bukan dibiarkan pada state libc masing-masing
// DSO; (2) MakeSay inline di ComputeReviveResponse menulis
// vtable CTaskSimpleSay+0x10 dan field task ke arena --
// global _ZTV14CTaskSimpleSay dialihkan lewat slot GOT ke
// buffer fabrikasi per sisi dan isi arena say dibandingkan
// field demi field; (3) cabang player
// ComputeDeadPedResponse membaca TheCamera (indeks cam
// +0x5F, mode +0x186) -- global TheCamera dialihkan ke
// storage kamera fabrikasi per sisi. Virtual yang dipakai
// badan hanya GetSourceEntity (slot vtable +0x58) dan
// GetTaskType simplest (slot +0x28); keduanya diganti
// vtable fabrikasi, slot lain menunjuk perekam BadVirtual
// agar panggilan virtual tak terduga terlihat di log.
// Sink wajib diganti perekam preset lewat slot GOT di kedua
// DSO (kandidat nama mangled ledger + awalan "rev_" untuk
// sisi rev; ctor C1/C2 dicoba dua-duanya; semua slot yang
// ditemukan dipatch) dan global data dialihkan lewat slot
// GOT-nya ke storage fabrikasi per sisi. Setup per case
// hanya mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Klaim hanya
// simbol yang dipanggil literal pada cabang pembentuk
// badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-92 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
// klaim, deflate/trees, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, baintogl/basprigl,
// RQES2Texture/Shader, C3dMarkers sebagai klaim, im3dpipe
// sebagai klaim, CustomBuilding, RwRenderState sebagai
// klaim, OpenGLLights, CShadowCamera/RealTimeShadow/
// specialfx sebagai klaim, TextureDatabaseRuntime/Entry,
// PlantMgr sebagai klaim, Grass, CarPlate, CAEAudioHardware
// sebagai klaim, p2core, ProcObjects, MP3Bank, AEStream
// sebagai klaim, ColStore/IplStore, Shopping, CRope/
// CRopes, CCollision, CAEPedSpeech, CPlayerInfo, Fire/
// Projectile/Coronas sebagai klaim, Main/Entity/Renderer/
// World sebagai klaim, HandObject/PedModelInfo/ClumpLoad/
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CPhysical/CAEVehicleAudioEntity
// mahal, CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, gate/skeleton kecil wave61-92,
// dtor 4/8-byte + D0/gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/skeleton
// ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/png_image/mpg123/
// OpenAL/OAL state mesin, NvAPK/NVEvent JNI/EGL hidup,
// CStreaming/CFileLoader loader gate/cache, Interior_c/
// Group, CPostEffects/CWaterLevel/CGlass/CMirrors/CShadows
// render hidup, callback traversal Clump/Ped/Models).
// Penolakan "Events" sebagai keluarga tetap gugur hanya
// per simbol dengan alasan di atas; sisa CEventHandler
// yang lebih besar dinilai per simbol (berikutnya
// ComputePedEnteredVehicleResponse 716,
// ComputeSpecialResponse 792,
// ComputeVehicleOnFireResponse 808,
// ComputeVehicleDamageResponse 1104,
// ComputeShotFiredResponse 1124 -- pola yang sama,
// kandidat gelombang berikutnya sebelum CCredits 24804).
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CTask::operator new perekam mengembalikan slot arena
// fabrikasi berurutan (ukuran dicatat, isi tidak ditulis
// perekam; badan Revive menulis field say ke arena dan itu
// dibandingkan), GetTaskDuck/GetTaskFighting/
// FindActiveTaskByType mengembalikan task fabrikasi/null
// preset, GetWanderTaskByPedType mengembalikan task wander
// fabrikasi, slot vtable event fabrikasi +0x58
// (GetSourceEntity) dan simplest +0x28 (GetTaskType) adalah
// perekam preset, dan rand perekam mengembalikan preset
// tanpa menyentuh state libc. Perekam lain (ctor task,
// IsGoToTask, IsPlayer, IsTypeMelee, SetPedState,
// RestartNonPartialAnims, CTaskSimple ctor, SetTask,
// RestartTask, IK IsLooking/LookAt, GetWeaponFirstPersonOn,
// GetMoveStateFromGoToTask) hanya mencatat argumen persis
// (pointer ditag nama fabrikasinya termasuk interior
// ped/driver weapon + taskMgr intel+8, string LookAt/
// PartnerShove dibaca isinya, vektor dibaca nilainya) dan
// mengembalikan preset. Tidak ada ped/vehicle/event/task/
// IK/camera hidup: semua yang disentuh badan adalah log
// perekam + storage fabrikasi (handler m_pPed +0x00/
// m_pTaskEventResponse +0x40/m_pTaskSecondarySay +0x50,
// event vtable +0x00/taskType +0x0E/vec +0x14/target
// +0x18/+0x20/moveState +0x28/radius +0x24, ped intel
// +0x538/health +0x6AC/flags +0x28/+0x584/+0x58C/+0x64/
// createdBy +0x548/weapon slot +0x8DC/weapon +0x730/pos
// +0x14/mat +0x18, vehicle driver +0x5A0, intel taskMgr
// +0x08/primary +0x20/+0x28/handler +0x78/+0x80, camera
// indeks +0x5F/mode cam+0x186 stride 0x228). Perilaku di
// seberang sink (isi ctor task, anim, IK, camera sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: tidak ada selain perilaku di
// seberang sink -- guard null, taskType 200/asing, preset
// sink dua nilai, dan global dua nilai semuanya
// dibandingkan; event null tidak dibandingkan karena
// badan menderef event tanpa guard (Revive tidak membaca
// event sama sekali, jadi event sentinel diteruskan).
//
// Klaim file ini: 7 simbol, 7 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.509 baris / 1.485 nama unik;
// sesudah file ini 1.502 baris / 1.478 nama), dipanggil
// literal di body case-nya pada cabang pembentuk badannya:
//   w93_ev_fire       ComputePotentialWalkIntoFireResponse
//                     0x4596C4
//   w93_ev_whizz      ComputeShotFiredWhizzedByResponse
//                     0x4597E4
//   w93_ev_revive     ComputeReviveResponse 0x455F34
//   w93_ev_panicked   ComputeSeenPanickedPedResponse
//                     0x459950
//   w93_ev_knocked    ComputeGotKnockedOverByCarResponse
//                     0x4593EC
//   w93_ev_collide    ComputePotentialPedCollideResponse
//                     0x4563DC
//   w93_ev_deadped    ComputeDeadPedResponse 0x455000
//
// Cakupan cabang:
// - Fire: simplest null, IsGoTo false, taskType 200/
//   0x202 walk-round (moveState/radius/vektor api+
//   simplest)/0x38C flee-point/0x38E smart-flee-point
//   (global dist/time dua nilai)/asing.
// - Whizz: source null, taskType 200/asing, duck simplest
//   (tipe virtual 0x19F + umur >=0, RestartTask), duck
//   intel (GetTaskDuck dua kali), duck intel umur negatif
//   jatuh ke ctor, rand preset 0/0x8000 -> durasi
//   3000/4000.
// - Revive: health/flag mask persis dari pola semua-nyala,
//   SetPedState 1, restart anims, GetUp ctor, say inline
//   (vtable fabrikasi + field sayId -65357/durasi -1),
//   wander+SetTask saat primary intel kosong, skip saat
//   +0x20/+0x28 terisi.
// - Panicked: panicked null, handler passive/active
//   kosong, source null, taskType 0x1AB duck/0x38D flee/
//   0x38F smart-flee (global flee+smart dua nilai)/asing.
// - Knocked: vehicle null, taskType 200, 0x38F flee
//   driver/vehicle, 0x3E8 driver null + kill via misi/
//   melee ped mati/melee driver nyala + flee melee dua
//   arah, 0x451 driver null/IsPlayer true/false
//   KillCriminal, asing.
// - Collide: other null, taskType 200, 0x4B0/0x1F4
//   PartnerShove, else moveState goto/2, gang null/ada +
//   leaderState <4/>=4, moveState <=2 tanpa leader.
// - DeadPed: dead null; player: jarak >=0.75 (mat+
//   transform), fighting, IsLooking, mode kamera dalam
//   mask 7 / luar mask 9 / >0x33, first-person weapon,
//   LookAt penuh, indeks cam 0/1; non-player taskType
//   200/0x1AB/0x258 investigate/0x38F smart-flee/asing.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat, termasuk `rand` dan _ZTV14CTaskSimpleSay),
// setup case terkait gagal eksplisit: klaim tidak
// diturunkan ke bukti state-akhir saja dan simbol tetap
// reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO dan
// nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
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

namespace wave93 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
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
    std::snprintf(buf, sizeof buf, "%.6f", (double)v);
    return buf;
}
struct Vec3 {
    float x, y, z;
};
std::string vnum(Vec3 v) {
    return "(" + fnum(v.x) + "," + fnum(v.y) + "," + fnum(v.z) +
           ")";
}
std::string cstr(const char* p) {
    return p ? std::string(p) : std::string("null");
}
std::string hexnum(unsigned long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}

struct Fixture {
    alignas(16) unsigned char handler[0x60];
    alignas(16) unsigned char ped[0xA00];
    alignas(16) unsigned char driver[0x900];
    alignas(16) unsigned char vehicle[0x600];
    alignas(16) unsigned char event[0x40];
    alignas(16) unsigned char simplest[0x40];
    alignas(16) unsigned char entA[0x800];
    alignas(16) unsigned char entB[0x40];
    alignas(16) unsigned char entC[0x40];
    alignas(16) unsigned char intel[0x90];
    alignas(16) unsigned char ik[0x40];
    alignas(16) unsigned char camera[0x800];
    alignas(16) unsigned char sayVtbl[0x40];
    alignas(16) unsigned char mat[0x40];
    alignas(16) unsigned char sentinel[0x40];
    alignas(16) unsigned char arena[8][0xA0];
    void* eventVtable[16];
    void* simplestVtable[16];
    void* currentVtable[16];
    float fleePointDist;
    int32_t fleePointTime;
    float smartPointDist;
    int32_t smartPointTime;
    float fleeDist;
    int32_t fleeTime;
    int32_t fleePeriod;
    float fleeThr;
    float smartDist;
    int32_t smartTime;
    int32_t smartPeriod;
    float smartThr;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t isGoTo = 1;
    int32_t source = 1;        // 0 null, 1 entA, 2 entB
    int32_t currentSource = 2; // 0 null, 1 entA, 2 entB
    int32_t simplestType = 0x19F;
    int32_t duck = 0;          // GetTaskDuck -> entC
    int32_t randVal = 0;
    int32_t isPlayer = 0;
    int32_t meleePed = 0;
    int32_t meleeDriver = 0;
    int32_t gang = 0;          // FindActiveTaskByType(0x4B7) -> entC
    int32_t task907 = 1;       // FindActiveTaskByType(0x38B) -> entB
    int32_t leaderState = 3;
    int32_t fighting = 0;      // GetTaskFighting -> entC
    int32_t isLooking = 0;
    int32_t firstPerson = 0;
    int32_t arenaIdx = 0;
};
Preset g_pre;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.handler) return "handler";
    if (p == F.ped) return "ped";
    if (p == F.driver) return "driver";
    if (p == F.vehicle) return "vehicle";
    if (p == F.event) return "event";
    if (p == F.simplest) return "simplest";
    if (p == F.entA) return "entA";
    if (p == F.entB) return "entB";
    if (p == F.entC) return "entC";
    if (p == F.intel) return "intel";
    if (p == F.intel + 8) return "taskMgr";
    if (p == F.ik) return "ik";
    if (p == F.camera) return "camera";
    if (p == F.sayVtbl) return "sayVtbl";
    if (p == F.sayVtbl + 0x10) return "sayVtbl+16";
    if (p == F.mat) return "mat";
    if (p == F.sentinel) return "sentinel";
    for (int i = 0; i < 8; ++i)
        if (p == F.arena[i]) return "arena" + num(i);
    const unsigned char* q = static_cast<const unsigned char*>(p);
    if (q > F.ped && q < F.ped + sizeof F.ped)
        return "ped+" + hexnum((unsigned long long)(q - F.ped));
    if (q > F.driver && q < F.driver + sizeof F.driver)
        return "driver+" +
               hexnum((unsigned long long)(q - F.driver));
    if (q > F.camera && q < F.camera + sizeof F.camera)
        return "camera+" +
               hexnum((unsigned long long)(q - F.camera));
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
void* rec_SourceEntity(void* obj) {
    Fixture& F = g_fix[g_side];
    int32_t which =
        (obj == F.entC) ? g_pre.currentSource : g_pre.source;
    void* r = which == 1 ? (void*)F.entA
              : which == 2 ? (void*)F.entB
                           : nullptr;
    out("GetSourceEntity(" + tagPtr(obj) + ")->" + tagPtr(r));
    return r;
}
int32_t rec_SimplestType(void* obj) {
    out("SimplestGetTaskType(" + tagPtr(obj) + ")->" +
        num(g_pre.simplestType));
    return g_pre.simplestType;
}
int32_t rec_BadVirtual(void* obj) {
    out("BadVirtual(" + tagPtr(obj) + ")");
    return 0;
}
void* rec_TaskNew(uint64_t size) {
    Fixture& F = g_fix[g_side];
    int32_t idx = g_pre.arenaIdx < 8 ? g_pre.arenaIdx++ : 7;
    void* slot = F.arena[idx];
    out("NewTask(" + num((long long)size) + ")->" + tagPtr(slot));
    return slot;
}
int32_t rec_IsGoToTask(void* task) {
    out("IsGoToTask(" + tagPtr(task) + ")->" + num(g_pre.isGoTo));
    return g_pre.isGoTo;
}
void* rec_WalkRoundFireCtor(void* t, int32_t move, const Vec3* fire,
                            float radius, const Vec3* simple) {
    out("WalkRoundFireCtor(" + tagPtr(t) + "," + num(move) + "," +
        (fire ? vnum(*fire) : std::string("null")) + "," +
        fnum(radius) + "," +
        (simple ? vnum(*simple) : std::string("null")) + ")");
    return t;
}
void* rec_FleePointCtor(void* t, const Vec3* pos, bool away,
                        float dist, int32_t time) {
    out("FleePointCtor(" + tagPtr(t) + "," +
        (pos ? vnum(*pos) : std::string("null")) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        ")");
    return t;
}
void* rec_SmartFleePointCtor(void* t, const Vec3* pos, bool away,
                             float dist, int32_t time) {
    out("SmartFleePointCtor(" + tagPtr(t) + "," +
        (pos ? vnum(*pos) : std::string("null")) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        ")");
    return t;
}
void* rec_GetTaskDuck(void* intel, bool b) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.duck ? (void*)F.entC : nullptr;
    out("GetTaskDuck(" + tagPtr(intel) + "," + num(b ? 1 : 0) +
        ")->" + tagPtr(r));
    return r;
}
void rec_RestartTask(void* task, void* ped) {
    out("DuckRestartTask(" + tagPtr(task) + "," + tagPtr(ped) +
        ")");
}
int32_t rec_Rand() {
    out("rand()->" + num(g_pre.randVal));
    return g_pre.randVal;
}
void* rec_DuckCtor(void* t, uint8_t a, uint16_t b, int16_t c) {
    out("DuckCtor(" + tagPtr(t) + "," + num(a) + "," + num(b) +
        "," + num(c) + ")");
    return t;
}
void rec_SetPedState(void* ped, int32_t state) {
    out("SetPedState(" + tagPtr(ped) + "," + num(state) + ")");
}
void rec_RestartAnims(void* ped) {
    out("RestartNonPartialAnims(" + tagPtr(ped) + ")");
}
void* rec_GetUpCtor(void* t) {
    out("GetUpAndStandStillCtor(" + tagPtr(t) + ")");
    return t;
}
void* rec_TaskSimpleCtor(void* t) {
    out("TaskSimpleCtor(" + tagPtr(t) + ")");
    return t;
}
void* rec_GetWander(void* ped) {
    Fixture& F = g_fix[g_side];
    out("GetWanderTaskByPedType(" + tagPtr(ped) + ")->entB");
    return F.entB;
}
void rec_SetTask(void* mgr, void* task, int32_t idx, bool b) {
    out("SetTask(" + tagPtr(mgr) + "," + tagPtr(task) + "," +
        num(idx) + "," + num(b ? 1 : 0) + ")");
}
void* rec_FleeEntityCtor(void* t, void* ent, bool away, float dist,
                         int32_t time, int32_t period, float thr) {
    out("FleeEntityCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        "," + num(period) + "," + fnum(thr) + ")");
    return t;
}
void* rec_SmartFleeCtor(void* t, void* ent, bool away, float dist,
                        int32_t time, int32_t period, float thr) {
    out("SmartFleeCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        "," + num(period) + "," + fnum(thr) + ")");
    return t;
}
int32_t rec_IsPlayer(void* ped) {
    out("IsPlayer(" + tagPtr(ped) + ")->" + num(g_pre.isPlayer));
    return g_pre.isPlayer;
}
int32_t rec_IsTypeMelee(void* weapon) {
    Fixture& F = g_fix[g_side];
    const unsigned char* q =
        static_cast<const unsigned char*>(weapon);
    int32_t r = (q >= F.driver && q < F.driver + sizeof F.driver)
                    ? g_pre.meleeDriver
                    : g_pre.meleePed;
    out("IsTypeMelee(" + tagPtr(weapon) + ")->" + num(r));
    return r;
}
void* rec_KillCtor(void* t, void* ped, int32_t a, uint32_t b,
                   uint32_t c, uint32_t d, int32_t e) {
    out("KillPedOnFootCtor(" + tagPtr(t) + "," + tagPtr(ped) +
        "," + num(a) + "," + num(b) + "," + num(c) + "," + num(d) +
        "," + num(e) + ")");
    return t;
}
void* rec_KillCriminalCtor(void* t, void* ped, bool b) {
    out("KillCriminalCtor(" + tagPtr(t) + "," + tagPtr(ped) +
        "," + num(b ? 1 : 0) + ")");
    return t;
}
void* rec_PartnerShoveCtor(void* t, char* name, void* ped,
                           uint8_t a, float b, int32_t c, Vec3 v) {
    out("PartnerShoveCtor(" + tagPtr(t) + ",\"" + cstr(name) +
        "\"," + tagPtr(ped) + "," + num(a) + "," + fnum(b) + "," +
        num(c) + "," + vnum(v) + ")");
    return t;
}
void* rec_FindActiveTask(void* mgr, int32_t type) {
    Fixture& F = g_fix[g_side];
    // Dua panggilan collide dibedakan: 0x4B7 gang task entC,
    // 0x38B task dekat entB (field +0x2C radius di-seed test).
    void* r = type == 0x38B
                  ? (g_pre.task907 ? (void*)F.entB : nullptr)
                  : (g_pre.gang ? (void*)F.entC : nullptr);
    out("FindActiveTaskByType(" + tagPtr(mgr) + "," + num(type) +
        ")->" + tagPtr(r));
    return r;
}
int32_t rec_LeaderState(void* intel) {
    out("GetMoveStateFromGoToTask(" + tagPtr(intel) + ")->" +
        num(g_pre.leaderState));
    return g_pre.leaderState;
}
void* rec_AvoidCtor(void* t, void* ped, const Vec3* vec,
                    int32_t move) {
    out("AvoidOtherPedCtor(" + tagPtr(t) + "," + tagPtr(ped) +
        "," + (vec ? vnum(*vec) : std::string("null")) + "," +
        num(move) + ")");
    return t;
}
void* rec_GetTaskFighting(void* intel) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.fighting ? (void*)F.entC : nullptr;
    out("GetTaskFighting(" + tagPtr(intel) + ")->" + tagPtr(r));
    return r;
}
int32_t rec_IsLooking(void* ik, void* ped) {
    out("IsLooking(" + tagPtr(ik) + "," + tagPtr(ped) + ")->" +
        num(g_pre.isLooking));
    return g_pre.isLooking;
}
int32_t rec_FirstPerson(void* cam) {
    out("GetWeaponFirstPersonOn(" + tagPtr(cam) + ")->" +
        num(g_pre.firstPerson));
    return g_pre.firstPerson;
}
void rec_LookAt(void* self, char* name, void* ped, void* ent,
                int32_t dur, int32_t bone, void* pos, uint8_t a,
                float b, int32_t c, int32_t d, uint8_t e) {
    out("LookAt(" + tagPtr(self) + ",\"" + cstr(name) + "\"," +
        tagPtr(ped) + "," + tagPtr(ent) + "," + num(dur) + "," +
        num(bone) + "," + tagPtr(pos) + "," + num(a) + "," +
        fnum(b) + "," + num(c) + "," + num(d) + "," + num(e) +
        ")");
}
void* rec_InvestigateCtor(void* t, void* ped) {
    out("InvestigateDeadPedCtor(" + tagPtr(t) + "," +
        tagPtr(ped) + ")");
    return t;
}

void resetState(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    for (int i = 0; i < 16; ++i) {
        F.eventVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
        F.simplestVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
        F.currentVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
    }
    F.eventVtable[11] =
        reinterpret_cast<void*>(&rec_SourceEntity); // +0x58
    F.currentVtable[11] =
        reinterpret_cast<void*>(&rec_SourceEntity); // +0x58
    F.simplestVtable[5] =
        reinterpret_cast<void*>(&rec_SimplestType); // +0x28
    wr<void*>(F.handler, 0x00, F.ped);
    wr<void*>(F.handler, 0x40, F.sentinel);
    wr<void*>(F.handler, 0x50, F.sentinel);
    wr<void*>(F.event, 0x00, F.eventVtable);
    wr<void*>(F.simplest, 0x00, F.simplestVtable);
    wr<void*>(F.entC, 0x00, F.currentVtable);
    wr<void*>(F.ped, 0x538, F.intel);
    wr<void*>(F.entA, 0x538, F.intel);
    F.fleePointDist = 31.5f;
    F.fleePointTime = 1111;
    F.smartPointDist = 62.5f;
    F.smartPointTime = 2222;
    F.fleeDist = 41.5f;
    F.fleeTime = 3333;
    F.fleePeriod = 444;
    F.fleeThr = 1.25f;
    F.smartDist = 61.5f;
    F.smartTime = 4321;
    F.smartPeriod = 777;
    F.smartThr = 2.25f;
}
void seedBase(int side) { resetState(side); }

void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state resp=" + tagPtr(rd<void*>(F.handler, 0x40)) +
        " say=" + tagPtr(rd<void*>(F.handler, 0x50)) +
        " health=" + fnum(rd<float>(F.ped, 0x6AC)));
}
// ------------------------------------------------------------ GOT patch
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

constexpr uint32_t kM_fire = 1u << 0;
constexpr uint32_t kM_whizz = 1u << 1;
constexpr uint32_t kM_revive = 1u << 2;
constexpr uint32_t kM_panicked = 1u << 3;
constexpr uint32_t kM_knocked = 1u << 4;
constexpr uint32_t kM_collide = 1u << 5;
constexpr uint32_t kM_dead = 1u << 6;
constexpr uint32_t kM_all = 0x7Fu;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN5CTasknwEm", nullptr,
     reinterpret_cast<void*>(&rec_TaskNew), kM_all},
    {"_ZN5CTask10IsGoToTaskEPKS_", nullptr,
     reinterpret_cast<void*>(&rec_IsGoToTask),
     kM_fire | kM_collide},
    {"_ZN25CTaskComplexWalkRoundFireC1EiRK7CVectorfS2_",
     "_ZN25CTaskComplexWalkRoundFireC2EiRK7CVectorfS2_",
     reinterpret_cast<void*>(&rec_WalkRoundFireCtor), kM_fire},
    {"_ZN21CTaskComplexFleePointC1ERK7CVectorbfi",
     "_ZN21CTaskComplexFleePointC2ERK7CVectorbfi",
     reinterpret_cast<void*>(&rec_FleePointCtor), kM_fire},
    {"_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi",
     "_ZN26CTaskComplexSmartFleePointC2ERK7CVectorbfi",
     reinterpret_cast<void*>(&rec_SmartFleePointCtor), kM_fire},
    {"_ZNK16CPedIntelligence11GetTaskDuckEb", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskDuck), kM_whizz},
    {"_ZN15CTaskSimpleDuck11RestartTaskEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_RestartTask), kM_whizz},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_whizz},
    {"_ZN15CTaskSimpleDuckC1Ehts",
     "_ZN15CTaskSimpleDuckC2Ehts",
     reinterpret_cast<void*>(&rec_DuckCtor),
     kM_whizz | kM_panicked | kM_dead},
    {"_ZN4CPed11SetPedStateE9ePedState", nullptr,
     reinterpret_cast<void*>(&rec_SetPedState), kM_revive},
    {"_ZN4CPed22RestartNonPartialAnimsEv", nullptr,
     reinterpret_cast<void*>(&rec_RestartAnims), kM_revive},
    {"_ZN30CTaskComplexGetUpAndStandStillC1Ev",
     "_ZN30CTaskComplexGetUpAndStandStillC2Ev",
     reinterpret_cast<void*>(&rec_GetUpCtor), kM_revive},
    {"_ZN11CTaskSimpleC2Ev", "_ZN11CTaskSimpleC1Ev",
     reinterpret_cast<void*>(&rec_TaskSimpleCtor), kM_revive},
    {"_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed",
     nullptr, reinterpret_cast<void*>(&rec_GetWander), kM_revive},
    {"_ZN12CTaskManager7SetTaskEP5CTaskib", nullptr,
     reinterpret_cast<void*>(&rec_SetTask), kM_revive},
    {"_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif",
     "_ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_FleeEntityCtor), kM_panicked},
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_SmartFleeCtor),
     kM_panicked | kM_knocked | kM_dead},
    {"_ZNK4CPed8IsPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_IsPlayer),
     kM_knocked | kM_dead},
    {"_ZNK7CWeapon11IsTypeMeleeEv", nullptr,
     reinterpret_cast<void*>(&rec_IsTypeMelee), kM_knocked},
    {"_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     "_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji",
     reinterpret_cast<void*>(&rec_KillCtor), kM_knocked},
    {"_ZN24CTaskComplexKillCriminalC1EP4CPedb",
     "_ZN24CTaskComplexKillCriminalC2EP4CPedb",
     reinterpret_cast<void*>(&rec_KillCriminalCtor), kM_knocked},
    {"_ZN24CTaskComplexPartnerShoveC1EPcP4CPedhfi7CVector",
     "_ZN24CTaskComplexPartnerShoveC2EPcP4CPedhfi7CVector",
     reinterpret_cast<void*>(&rec_PartnerShoveCtor), kM_collide},
    {"_ZNK12CTaskManager20FindActiveTaskByTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_FindActiveTask), kM_collide},
    {"_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv",
     nullptr, reinterpret_cast<void*>(&rec_LeaderState),
     kM_collide},
    {"_ZN39CTaskComplexAvoidOtherPedWhileWanderingC1EP4CPedRK7CVectori",
     "_ZN39CTaskComplexAvoidOtherPedWhileWanderingC2EP4CPedRK7CVectori",
     reinterpret_cast<void*>(&rec_AvoidCtor), kM_collide},
    {"_ZNK16CPedIntelligence15GetTaskFightingEv", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskFighting), kM_dead},
    {"_ZN16IKChainManager_c9IsLookingEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsLooking), kM_dead},
    {"_ZN4CCam22GetWeaponFirstPersonOnEv", nullptr,
     reinterpret_cast<void*>(&rec_FirstPerson), kM_dead},
    {"_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     nullptr, reinterpret_cast<void*>(&rec_LookAt), kM_dead},
    {"_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed",
     "_ZN30CTaskComplexInvestigateDeadPedC2EP4CPed",
     reinterpret_cast<void*>(&rec_InvestigateCtor), kM_dead},
};

using RespFn = void (*)(void*, void*, void*, void*);
struct Fns {
    RespFn resp[7][2];
};
const char* const kClaimNames[7] = {
    "_ZN13CEventHandler36ComputePotentialWalkIntoFireResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler33ComputeShotFiredWhizzedByResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler21ComputeReviveResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler30ComputeSeenPanickedPedResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler34ComputeGotKnockedOverByCarResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler34ComputePotentialPedCollideResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler22ComputeDeadPedResponseEP6CEventP5CTaskS3_",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 7; ++i)
        if (!c.pair(kClaimNames[i], f.resp[i][0], f.resp[i][1]))
            return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.resp[0][side]);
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
                    (std::string("w93 slot GOT ") +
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
            {"_ZN21CTaskComplexFleePoint16ms_fSafeDistanceE",
             nullptr, (void*)&F.fleePointDist, kM_fire},
            {"_ZN21CTaskComplexFleePoint12ms_iFleeTimeE", nullptr,
             (void*)&F.fleePointTime, kM_fire},
            {"_ZN26CTaskComplexSmartFleePoint16ms_fSafeDistanceE",
             nullptr, (void*)&F.smartPointDist, kM_fire},
            {"_ZN26CTaskComplexSmartFleePoint12ms_iFleeTimeE",
             nullptr, (void*)&F.smartPointTime, kM_fire},
            {"_ZTV14CTaskSimpleSay", nullptr, (void*)F.sayVtbl,
             kM_revive},
            {"_ZN22CTaskComplexFleeEntity12ms_iFleeTimeE", nullptr,
             (void*)&F.fleeTime, kM_panicked},
            {"_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.fleePeriod, kM_panicked},
            {"_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.fleeThr, kM_panicked},
            {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE",
             nullptr, (void*)&F.smartDist,
             kM_knocked | kM_dead},
            {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE",
             nullptr, (void*)&F.smartTime,
             kM_panicked | kM_knocked | kM_dead},
            {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.smartPeriod,
             kM_panicked | kM_knocked | kM_dead},
            {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.smartThr,
             kM_panicked | kM_knocked | kM_dead},
            {"g_ikChainMan", "_Z12g_ikChainMan", (void*)F.ik,
             kM_dead},
            {"TheCamera", "_Z9TheCamera", (void*)F.camera,
             kM_dead},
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
                    (std::string("w93 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w93 GOT patch sink+global events-compute");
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

} // namespace wave93

// ------------------------------------------------------------- cases
DT_TEST(wave93, w93_ev_fire,
        "_ZN13CEventHandler36ComputePotentialWalkIntoFireResponseEP6CEventP5CTaskS3_") {
    using namespace wave93;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_fire)) return;
    script(c,
           {"IsGoToTask(simplest)->0", "IsGoToTask(simplest)->1",
            "state resp=sentinel", "state resp=null"},
           {"WalkRoundFireCtor", "FleePointCtor", "BadVirtual"},
           "w93 fire guard goto+200+asing", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 0x202);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               g_pre.isGoTo = 0;
               wr<int16_t>(F.event, 0x0E, 0x202);
               f.resp[0][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[0][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 0x123);
               f.resp[0][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
           });
    script(c,
           {"WalkRoundFireCtor(arena0,6,(1.000000,2.000000,3.000000),"
            "4.500000,(-1.000000,0.500000,2.000000))",
            "NewTask(72)->arena0", "NewTask(80)->arena0",
            "FleePointCtor(arena0,(1.000000,2.000000,3.000000),0,"
            "31.500000,1111)",
            "SmartFleePointCtor(arena0,(1.000000,2.000000,3.000000),"
            "0,62.500000,2222)",
            "FleePointCtor(arena0,(1.000000,2.000000,3.000000),0,"
            "9.500000,333)",
            "SmartFleePointCtor(arena0,(1.000000,2.000000,3.000000),"
            "0,8.500000,444)",
            "state resp=arena0"},
           {"DuckCtor", "BadVirtual"},
           "w93 fire ctor dispatch+global", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedVec = [&]() {
                   wr<float>(F.event, 0x14, 1.0f);
                   wr<float>(F.event, 0x18, 2.0f);
                   wr<float>(F.event, 0x1C, 3.0f);
                   wr<float>(F.event, 0x24, 4.5f);
                   wr<int32_t>(F.event, 0x28, 6);
                   wr<float>(F.simplest, 0x14, -1.0f);
                   wr<float>(F.simplest, 0x18, 0.5f);
                   wr<float>(F.simplest, 0x1C, 2.0f);
               };
               const int16_t types[] = {0x202, 0x38C, 0x38E};
               for (int16_t t : types) {
                   resetState(side);
                   seedVec();
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[0][side](F.handler, F.event, nullptr,
                                   F.simplest);
                   dumpState();
               }
               resetState(side);
               seedVec();
               F.fleePointDist = 9.5f;
               F.fleePointTime = 333;
               wr<int16_t>(F.event, 0x0E, 0x38C);
               f.resp[0][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               seedVec();
               F.smartPointDist = 8.5f;
               F.smartPointTime = 444;
               wr<int16_t>(F.event, 0x0E, 0x38E);
               f.resp[0][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
           });
}

DT_TEST(wave93, w93_ev_whizz,
        "_ZN13CEventHandler33ComputeShotFiredWhizzedByResponseEP6CEventP5CTaskS3_") {
    using namespace wave93;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_whizz)) return;
    script(c,
           {"GetSourceEntity(event)->null",
            "GetSourceEntity(event)->entA", "state resp=sentinel",
            "state resp=null"},
           {"DuckCtor", "GetTaskDuck", "BadVirtual"},
           "w93 whizz source+200+asing", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               g_pre.source = 0;
               wr<int16_t>(F.event, 0x0E, 0x137);
               f.resp[1][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[1][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 0x123);
               f.resp[1][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
           });
    script(c,
           {"SimplestGetTaskType(simplest)->415",
            "DuckRestartTask(simplest,ped)",
            "DuckRestartTask(entC,ped)",
            "GetTaskDuck(intel,1)->entC",
            "GetTaskDuck(intel,1)->null", "rand()->0",
            "rand()->32768", "NewTask(56)->arena0",
            "DuckCtor(arena0,1,3000,1000)",
            "DuckCtor(arena0,1,4000,1000)", "state resp=null",
            "state resp=arena0"},
           {"FleePointCtor", "BadVirtual"},
           "w93 whizz duck simplest+intel+rand", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 0x137);
               wr<int16_t>(F.simplest, 0x16, 5);
               f.resp[1][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               g_pre.duck = 1;
               wr<int16_t>(F.event, 0x0E, 0x137);
               wr<int16_t>(F.simplest, 0x16, -1);
               wr<int16_t>(F.entC, 0x16, 0);
               f.resp[1][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               g_pre.duck = 1;
               g_pre.randVal = 0;
               wr<int16_t>(F.event, 0x0E, 0x137);
               wr<int16_t>(F.entC, 0x16, -2);
               f.resp[1][side](F.handler, F.event, nullptr,
                               nullptr);
               dumpState();
               resetState(side);
               g_pre.duck = 0;
               g_pre.randVal = 32768;
               wr<int16_t>(F.event, 0x0E, 0x137);
               f.resp[1][side](F.handler, F.event, nullptr,
                               nullptr);
               dumpState();
           });
}

DT_TEST(wave93, w93_ev_revive,
        "_ZN13CEventHandler21ComputeReviveResponseEP6CEventP5CTaskS3_") {
    using namespace wave93;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_revive)) return;
    script(c,
           {"SetPedState(ped,1)", "RestartNonPartialAnims(ped)",
            "NewTask(24)->arena0", "NewTask(40)->arena1",
            "GetUpAndStandStillCtor(arena0)",
            "TaskSimpleCtor(arena1)",
            "GetWanderTaskByPedType(ped)->entB",
            "SetTask(taskMgr,entB,4,0)",
            "state resp=arena0 say=arena1 health=100.000000",
            "sayfields vtbl=sayVtbl+16 id=179 dur=-1 t0=0 "
            "t1=0 act=0",
            "pedflags w28=0xa1 w584=0x7fffffefffffffff "
            "w58c=0xfffffffffffffeff w64=0xdfffffff"},
           {"DuckCtor", "BadVirtual"},
           "w93 revive state+say+wander", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedPed = [&]() {
                   wr<float>(F.ped, 0x6AC, 3.5f);
                   wr<uint64_t>(F.ped, 0x28, 0xA0u);
                   wr<uint64_t>(F.ped, 0x584,
                                0xFFFFFFFFFFFFFFFFULL);
                   wr<uint64_t>(F.ped, 0x58C,
                                0xFFFFFFFFFFFFFFFFULL);
                   wr<uint32_t>(F.ped, 0x64, 0xFFFFFFFFu);
               };
               auto dumpAll = [&]() {
                   dumpState();
                   out("sayfields vtbl=" +
                       tagPtr(rd<void*>(F.arena[1], 0x00)) +
                       " id=" + num(rd<int32_t>(F.arena[1], 0x10)) +
                       " dur=" + num(rd<int32_t>(F.arena[1], 0x14)) +
                       " t0=" + num(rd<int32_t>(F.arena[1], 0x18)) +
                       " t1=" + num(rd<int32_t>(F.arena[1], 0x1C)) +
                       " act=" +
                       num(rd<uint16_t>(F.arena[1], 0x20)));
                   out("pedflags w28=" +
                       hexnum(rd<uint64_t>(F.ped, 0x28)) +
                       " w584=" + hexnum(rd<uint64_t>(F.ped, 0x584)) +
                       " w58c=" + hexnum(rd<uint64_t>(F.ped, 0x58C)) +
                       " w64=" + hexnum(rd<uint32_t>(F.ped, 0x64)));
               };
               resetState(side);
               seedPed();
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpAll();
               resetState(side);
               seedPed();
               wr<void*>(F.intel, 0x20, F.entB);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpAll();
               resetState(side);
               seedPed();
               wr<void*>(F.intel, 0x28, F.entB);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpAll();
           });
}

DT_TEST(wave93, w93_ev_panicked,
        "_ZN13CEventHandler30ComputeSeenPanickedPedResponseEP6CEventP5CTaskS3_") {
    using namespace wave93;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_panicked)) return;
    script(c,
           {"GetSourceEntity(event)->null",
            "GetSourceEntity(event)->entA",
            "GetSourceEntity(entC)->null",
            "GetSourceEntity(entC)->entB", "state resp=sentinel"},
           {"DuckCtor", "FleeEntityCtor", "BadVirtual"},
           "w93 panicked guard rantai", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               g_pre.source = 0;
               wr<int16_t>(F.event, 0x0E, 0x1AB);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 0x1AB);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               wr<void*>(F.intel, 0x78, F.entC);
               g_pre.currentSource = 0;
               wr<int16_t>(F.event, 0x0E, 0x1AB);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               wr<void*>(F.intel, 0x80, F.entC);
               wr<int16_t>(F.event, 0x0E, 0x123);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"DuckCtor(arena0,0,65535,-1)", "NewTask(56)->arena0",
            "NewTask(80)->arena0",
            "FleeEntityCtor(arena0,entB,1,45.000000,3333,444,"
            "1.250000)",
            "SmartFleeCtor(arena0,entB,1,45.000000,4321,777,"
            "2.250000)",
            "FleeEntityCtor(arena0,entB,1,45.000000,111,22,"
            "3.500000)",
            "SmartFleeCtor(arena0,entB,1,45.000000,222,33,"
            "4.500000)",
            "state resp=arena0"},
           {"KillPedOnFootCtor", "BadVirtual"},
           "w93 panicked ctor dispatch+global", [&](int side) {
               Fixture& F = g_fix[side];
               const int16_t types[] = {0x1AB, 0x38D, 0x38F};
               for (int16_t t : types) {
                   resetState(side);
                   wr<void*>(F.intel, 0x80, F.entC);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[3][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
               resetState(side);
               wr<void*>(F.intel, 0x78, F.entC);
               F.fleeTime = 111;
               F.fleePeriod = 22;
               F.fleeThr = 3.5f;
               wr<int16_t>(F.event, 0x0E, 0x38D);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               wr<void*>(F.intel, 0x80, F.entC);
               F.smartTime = 222;
               F.smartPeriod = 33;
               F.smartThr = 4.5f;
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave93, w93_ev_knocked,
        "_ZN13CEventHandler34ComputeGotKnockedOverByCarResponseEP6CEventP5CTaskS3_") {
    using namespace wave93;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_knocked)) return;
    script(c,
           {"state resp=sentinel", "state resp=null",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "SmartFleeCtor(arena0,vehicle,0,61.500000,4321,777,"
            "2.250000)",
            "NewTask(80)->arena0"},
           {"KillPedOnFootCtor", "BadVirtual"},
           "w93 knocked guard+200+flee", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedVeh = [&](bool withDriver) {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<void*>(F.vehicle, 0x5A0,
                             withDriver ? (void*)F.driver : nullptr);
               };
               resetState(side);
               wr<void*>(F.event, 0x18, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(false);
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               wr<int16_t>(F.event, 0x0E, 0x123);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"IsTypeMelee(ped+0x730)->0",
            "IsTypeMelee(ped+0x730)->1",
            "IsTypeMelee(driver+0x750)->0",
            "IsTypeMelee(driver+0x750)->1",
            "KillPedOnFootCtor(arena0,driver,-1,0,0,0,1)",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "IsPlayer(driver)->0", "IsPlayer(driver)->1",
            "KillCriminalCtor(arena0,driver,0)",
            "NewTask(56)->arena0", "state resp=sentinel",
            "state resp=null", "state resp=arena0"},
           {"DuckCtor", "BadVirtual"},
           "w93 knocked kill melee+criminal", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedVeh = [&](bool withDriver) {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<void*>(F.vehicle, 0x5A0,
                             withDriver ? (void*)F.driver : nullptr);
                   wr<int8_t>(F.ped, 0x8DC, 0);
                   wr<int8_t>(F.driver, 0x8DC, 1);
               };
               resetState(side);
               seedVeh(false);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               wr<uint8_t>(F.ped, 0x548, 2);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               g_pre.meleePed = 0;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               g_pre.meleePed = 1;
               g_pre.meleeDriver = 1;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               g_pre.meleePed = 1;
               g_pre.meleeDriver = 0;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(false);
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               g_pre.isPlayer = 1;
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedVeh(true);
               g_pre.isPlayer = 0;
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave93, w93_ev_collide,
        "_ZN13CEventHandler34ComputePotentialPedCollideResponseEP6CEventP5CTaskS3_") {
    using namespace wave93;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_collide)) return;
    // Badan orig batch66 (disasm 0x4563DC): tt 0x4B9 shove
    // NewTask 136, tt 0x395 avoid NewTask 112, tt 200 null,
    // asing diam; IsGoToTask tanpa syarat (simplest null pun).
    script(c,
           {"IsGoToTask(simplest)->1", "IsGoToTask(null)->1",
            "state resp=sentinel", "state resp=null",
            "PartnerShoveCtor(arena0,\"CompPotPedCollResp\",entA,1,"
            "0.500000,1,(0.000000,0.000000,0.000000))",
            "NewTask(136)->arena0", "state resp=arena0"},
           {"AvoidOtherPedCtor", "BadVirtual"},
           "w93 collide guard+200+shove+asing", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               wr<void*>(F.event, 0x20, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x4B9);
               f.resp[5][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<void*>(F.event, 0x20, F.entA);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[5][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<void*>(F.event, 0x20, F.entA);
               wr<int16_t>(F.event, 0x0E, 0x4B9);
               f.resp[5][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<void*>(F.event, 0x20, F.entA);
               wr<int16_t>(F.event, 0x0E, 0x123);
               f.resp[5][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<void*>(F.event, 0x20, F.entA);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[5][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"IsGoToTask(simplest)->1", "IsGoToTask(simplest)->0",
            "FindActiveTaskByType(taskMgr,1207)->null",
            "FindActiveTaskByType(taskMgr,1207)->entC",
            "FindActiveTaskByType(taskMgr,907)->entB",
            "FindActiveTaskByType(taskMgr,907)->null",
            "GetMoveStateFromGoToTask(intel)->3",
            "GetMoveStateFromGoToTask(intel)->6",
            "NewTask(112)->arena0",
            "AvoidOtherPedCtor(arena0,entA,(1.000000,2.000000,"
            "3.000000),5)",
            "AvoidOtherPedCtor(arena0,entA,(1.000000,2.000000,"
            "3.000000),4)",
            "AvoidOtherPedCtor(arena0,entA,(1.000000,2.000000,"
            "3.000000),2)",
            "arena0b6c=0", "arena0b6c=4", "state resp=arena0"},
           {"PartnerShoveCtor", "BadVirtual"},
           "w93 collide avoid gang+leader", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x20, F.entA);
                   wr<int16_t>(F.event, 0x0E, 0x395);
                   wr<float>(F.event, 0x14, 1.0f);
                   wr<float>(F.event, 0x18, 2.0f);
                   wr<float>(F.event, 0x1C, 3.0f);
                   wr<int32_t>(F.event, 0x28, 5);
               };
               auto seedGang = [&]() {
                   // gang entC, leader driver, intel leader sama
                   // dengan intel ped (tag intel), radius 907.
                   wr<void*>(F.entC, 0x20, F.driver);
                   wr<void*>(F.driver, 0x538, F.intel);
                   wr<float>(F.entB, 0x2C, 10.0f);
                   g_pre.gang = 1;
               };
               auto run = [&]() {
                   f.resp[5][side](F.handler, F.event, nullptr,
                                   F.simplest);
                   dumpState();
                   out("arena0b6c=" +
                       num(F.arena[0][0x6C]));
               };
               // Tanpa gang: moveState event utuh, b6c 0.
               resetState(side);
               seedOk();
               run();
               // Gang + leader dekat (dist 0 < 2*r^2): clamp 4.
               resetState(side);
               seedOk();
               seedGang();
               g_pre.leaderState = 3;
               run();
               // LeaderState 6 > 5: tanpa clamp.
               resetState(side);
               seedOk();
               seedGang();
               g_pre.leaderState = 6;
               run();
               // Leader player (+0x540 ada, state +0x550=3)
               // tapi jauh (x=10, r=0.1): tanpa clamp, tanpa
               // GetMoveStateFromGoToTask.
               resetState(side);
               seedOk();
               seedGang();
               wr<void*>(F.driver, 0x540, F.vehicle);
               wr<int32_t>(F.driver, 0x550, 3);
               wr<float>(F.driver, 0x8, 10.0f);
               wr<float>(F.entB, 0x2C, 0.1f);
               run();
               // Task 907 null: tanpa clamp.
               resetState(side);
               seedOk();
               seedGang();
               g_pre.task907 = 0;
               run();
               // Leader null: tanpa cek leader/907.
               resetState(side);
               seedOk();
               seedGang();
               wr<void*>(F.entC, 0x20, nullptr);
               run();
               // Bukan goTo: moveState default 4, gang tetap
               // dicari, cek leader dilewati (moveState < 5).
               resetState(side);
               seedOk();
               seedGang();
               g_pre.isGoTo = 0;
               run();
               // moveState 2 < 5: cek leader dilewati.
               resetState(side);
               seedOk();
               seedGang();
               wr<int32_t>(F.event, 0x28, 2);
               run();
           });
}

DT_TEST(wave93, w93_ev_deadped,
        "_ZN13CEventHandler22ComputeDeadPedResponseEP6CEventP5CTaskS3_") {
    using namespace wave93;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_dead)) return;
    script(c,
           {"IsPlayer(ped)->0", "state resp=sentinel",
            "state resp=null", "DuckCtor(arena0,0,65535,-1)",
            "NewTask(56)->arena0", "NewTask(80)->arena0",
            "InvestigateDeadPedCtor(arena0,entA)",
            "SmartFleeCtor(arena0,entA,1,61.500000,4321,777,"
            "2.250000)",
            "state resp=arena0"},
           {"LookAt", "BadVirtual"},
           "w93 deadped guard+nonplayer dispatch", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               wr<void*>(F.event, 0x18, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x1AB);
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               const int16_t types[] = {200, 0x1AB, 0x258, 0x38F,
                                        0x123};
               for (int16_t t : types) {
                   resetState(side);
                   wr<void*>(F.event, 0x18, F.entA);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[6][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
           });
    script(c,
           {"IsPlayer(ped)->1", "GetTaskFighting(intel)->null",
            "GetTaskFighting(intel)->entC",
            "IsLooking(ik,ped)->0", "IsLooking(ik,ped)->1",
            "GetWeaponFirstPersonOn(camera+0x178)->0",
            "GetWeaponFirstPersonOn(camera+0x178)->1",
            "GetWeaponFirstPersonOn(camera+0x3a0)->0",
            "LookAt(ik,\"CompDeadPedResp\",ped,entA,500,5,null,1,"
            "0.250000,500,3,0)",
            "state resp=sentinel"},
           {"DuckCtor", "BadVirtual"},
           "w93 deadped player jarak+camera+lookat",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedPlayer = [&]() {
                   g_pre.isPlayer = 1;
                   wr<void*>(F.event, 0x18, F.entA);
                   wr<int16_t>(F.event, 0x0E, 0x1AB);
                   // Posisi CPlaceable di +0x8/+0xC (batch66:
                   // seed lama +0x14 adalah heading, membuat
                   // jarak orig 0 dan firstFail menyesatkan).
                   wr<float>(F.ped, 0x8, 0.0f);
                   wr<float>(F.ped, 0xC, 0.0f);
                   wr<float>(F.entA, 0x8, 0.5f);
                   wr<float>(F.entA, 0xC, 0.0f);
                   wr<uint16_t>(F.camera, 0x186, 9);
               };
               resetState(side);
               seedPlayer();
               wr<float>(F.entA, 0x8, 1.0f);
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedPlayer();
               wr<void*>(F.entA, 0x18, F.mat);
               wr<float>(F.mat, 0x30, 2.0f);
               wr<float>(F.mat, 0x34, 0.0f);
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedPlayer();
               g_pre.fighting = 1;
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedPlayer();
               g_pre.isLooking = 1;
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedPlayer();
               wr<uint16_t>(F.camera, 0x186, 7);
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedPlayer();
               g_pre.firstPerson = 1;
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedPlayer();
               wr<uint16_t>(F.camera, 0x186, 0x40);
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedPlayer();
               wr<uint8_t>(F.camera, 0x5F, 1);
               wr<uint16_t>(F.camera, 0x228 + 0x186, 9);
               f.resp[6][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}
