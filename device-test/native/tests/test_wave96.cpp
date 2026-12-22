// Differential A/B wave 96: upgrade parsial gelombang 66 --
// lima Compute*Response CEventHandler berikutnya sesudah
// kantong wave92-95 (5 simbol, 10692 byte:
// ComputeDraggedOutCarResponse 1956,
// ComputePedCollisionWithPlayerResponse 2020,
// ComputeVehiclePotentialCollisionResponse 2028,
// ComputePedThreatResponse 2184,
// ComputeDamageResponse 2504 sebagai klaim sendiri).
// HEAD 34328c9 (wave95), verified 12.636/18.265.
// Ukuran: 1956+2020+2028+2184+2504 = 10692.
//
// Audit ulang (dihitung dari ledger + regex DT_TEST
// gen_includes.py, klaim berkualifikasi alamat dihitung
// per baris, + status-overrides.csv saat file ini
// ditulis): sisa belum-terklaim 1.492 baris / 1.468 nama
// unik, semuanya `reversed`; sesudah file ini 1.487 /
// 1.463. Kelima simbol ini adalah baris CEventHandler
// belum-terklaim terkecil yang tersisa (berikutnya
// ComputePedCollisionWithPedResponse 2732 -- pola yang
// sama, kandidat gelombang berikutnya; di luar keluarga
// ini yang lebih kecil dari 2732 hanya kantong
// blanket-avoid CProjectileInfo::AddProjectile 2520,
// CCam::Process_FollowPedWithMouse 2596, dan
// Interior_c::FurnishBedroom 2668, sebelum CCredits
// 24804). Di proposals/fclass/events.md +
// library2/08-events-sisa.md kelimanya tier C "tidak"
// dengan alasan generik pra-GOT-recorder yang sama
// seperti wave92-95 ("respons yang intinya
// ped/vehicle/world/anim hidup"). Alasan itu gugur oleh
// infra wave37-95 untuk kelimanya: badan hanya membaca
// field event/handler/ped/other/jacker/vehicle/history
// fabrikasi, bercabang atas guard/flag/taskType/preset
// sink, dan memanggil sink ctor/geometry/intel/IK/
// damage yang semuanya panggilan PLT biasa.
// Hal yang dulu tampak menghalangi dinilai ulang
// eksplisit: (1) geometry bbox-corners/planes/move-dir
// (VehiclePotential) dan route-round (PedCollision-
// WithPlayer) adalah sink PLT biasa -- slot GOT kedua
// DSO diganti perekam preset; ComputeMoveDirToAvoid-
// Entity perekam menulis dir tak-nol (0.5,-0.25,0) dan
// arah itu yang diharapkan diteruskan ke EvasiveStep/
// Dive ctor, ComputeRouteRoundEntityBoundingBox
// perekam menulis marker ke buffer route stack dan
// marker itu dibandingkan di argumen FollowPointRoute
// ctor -- bila satu sisi membuang hasil sink, log A/B
// berbeda dan itu bukti divergensi, bukan ditutupi
// preset nol; (2) helper internal satu TU yang dipanggil
// badan ini (IsKillTaskAppropriate di DraggedOutCar/
// PedThreat, ComputePersonalityResponseToDamage +
// ComputeKnockOffBikeResponse + RegisterKill +
// GetCurrentEvent di Damage) SENGAJA TIDAK dipatch dan
// TIDAK diklaim di file ini: kedua sisi menjalankan
// badan aslinya (orig lewat PLT ke dirinya, rev lewat
// panggilan internal/rev_) di atas storage fabrikasi
// yang sama, dan semua sink di seberang helper itu
// (melee, ctor task/event, group, Darkel, stats,
// FindPlayerVehicle, global Players/PlayerInFocus/
// timer/interesting/vtable inline) diganti perekam/
// storage fabrikasi lewat slot GOT kedua DSO, jadi log
// sink + state akhir tetap oracle persis untuk badan
// yang diklaim termasuk jalur helpernya, tanpa
// menaikkan helper itu sendiri; (3) task inline tanpa
// ctor out-of-line (Say di PedCollisionWithPlayer,
// Pause di DraggedOutCar, HandsUp/Cower di PedThreat/
// VehiclePotential, attractor Run/Sprint dan
// DiveFromAttached di PedThreat/Damage-personality)
// menulis vtable+field ke arena -- global _ZTV*
// dialihkan lewat slot GOT ke buffer fabrikasi per
// sisi dan isi arena dibandingkan field demi field;
// (4) virtual GetTaskType task active/phys (PedColli-
// sionWithPlayer 0x3E9, Damage stealth 0x403/choking
// 0x1A0) dan GetEventType event history/knock-off
// diganti vtable fabrikasi, slot lain menunjuk perekam
// BadVirtual; (5) rand perekam adalah urutan preset
// eksplisit per skenario (bukan satu nilai: cabang
// steal-back/horn/ped-collision membaca rand dua kali
// dengan ambang berbeda) tanpa menyentuh state libc.
// Sink wajib diganti perekam preset lewat slot GOT di
// kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; ctor C1/C2 dicoba dua-duanya
// kecuali attractor dan EvasiveDiveAndGetUp yang
// memakai C1 dan C2 sebagai dua sink berbeda; semua
// slot yang ditemukan dipatch) dan global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi
// per sisi. Setup per case hanya mematch sink/global
// mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Klaim hanya simbol yang
// dipanggil literal pada cabang pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-95 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
// klaim, deflate/trees, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, baintogl/basprigl,
// RQES2Texture/Shader, C3dMarkers sebagai klaim,
// im3dpipe sebagai klaim, CustomBuilding,
// RwRenderState sebagai klaim, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx sebagai
// klaim, TextureDatabaseRuntime/Entry, PlantMgr
// sebagai klaim, Grass, CarPlate, CAEAudioHardware
// sebagai klaim, p2core, ProcObjects, MP3Bank,
// AEStream sebagai klaim, ColStore/IplStore, Shopping,
// CRope/CRopes, CCollision, CAEPedSpeech, CPlayerInfo,
// Fire/Projectile/Coronas sebagai klaim, Main/Entity/
// Renderer/World sebagai klaim, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested
// Init/Fx Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/
// Models/Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CPhysical/CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init, CPad::
// UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// gate/skeleton kecil wave61-95, dtor 4/8-byte + D0/
// gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/
// skeleton ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/
// png_image/mpg123/OpenAL/OAL state mesin, NvAPK/
// NVEvent JNI/EGL hidup, CStreaming/CFileLoader loader
// gate/cache, Interior_c/Group, CPostEffects/
// CWaterLevel/CGlass/CMirrors/CShadows render hidup,
// callback traversal Clump/Ped/Models). Penolakan
// "Events" sebagai keluarga tetap gugur hanya per
// simbol dengan alasan di atas; sisa CEventHandler
// yang lebih besar dinilai per simbol (berikutnya
// PedCollisionWithPed 2732 -- pola yang sama, kandidat
// gelombang berikutnya; helper internal Personality/
// KnockOff/RegisterKill/IsKillTaskAppropriate tidak
// diklaim ulang di sini).
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CTask::operator new perekam mengembalikan slot arena
// fabrikasi berurutan (ukuran dicatat, isi tidak
// ditulis perekam; badan menulis vtable/field inline
// ke arena dan itu dibandingkan), CEvent::operator
// new mengembalikan buffer fabrikasi entC,
// ComputeMoveDirToAvoidEntity menulis dir preset
// tak-nol, ComputeRouteRoundEntityBoundingBox menulis
// marker route preset, ComputeHeadShot menulis bool
// preset, ComputeDeathAnim/ComputeDamageAnim menulis
// anim id preset ke event+0x34 yang kemudian dibaca
// badan untuk Die/BeHit, GetTaskDuck/GetTaskUseGun/
// FindPlayerVehicle/GetPedsGroup/GetLeader/
// GetEventOfType mengembalikan fabrikasi/null preset,
// ctor knock-off penuh menulis field event stack
// (vehicle +0x48, dir +0x40, flag +0x41=0, knockType
// +0x42, field +0x30=7, dragging +0x38 preset), dan
// rand perekam mengembalikan urutan preset tanpa
// menyentuh state libc. Perekam lain (ctor task/event,
// IsPlayer, IsTypeMelee, IsDriver, IsGoToTask, Say,
// geometry bbox, IsLooking/LookAt, Annoy, angle
// GetRadianAngleBetweenPoints mengembalikan preset
// 0.75 dan LimitRadianAngle mengembalikan setengah
// argumennya agar penerusan terbukti, ProcessDamage,
// IsSameEventForAI, AddTaskPhysResponse, Darkel/
// stats, choking/be-hit, InterestingEvents::Add,
// SetPedSafePosition/SetPedOutCar/CalcForcesAndAnims,
// damage/calculator ctor+compute+dtor, AddTask
// sequence, EventGroup::Add, GroupIntelligence::
// AddEvent, IsLeader) hanya mencatat argumen persis
// (pointer ditag nama fabrikasinya termasuk interior
// ped/driver weapon + intel+0xC8 + grp+0x2b0 + event
// stack, vektor dibaca nilainya, nama LookAt dibaca
// string-nya) dan mengembalikan preset. Tidak ada
// ped/vehicle/event/task/player/group hidup: semua
// yang disentuh badan adalah log perekam + storage
// fabrikasi (handler m_pPed +0x00/history +0x08..
// phys +0x38/resp +0x40/aim +0x48/secondarySay +0x50/
// secondaryPartial +0x58, event taskType +0x0E/field
// per event, ped intel +0x538/createdBy +0x548/flags
// +0x584/+0x588/wanted +0x589/health +0x6AC/vehicle
// +0x708/type +0x720/weapon slot +0x8DC/weapon +0x730/
// pos+mat, vehicle occupant +0x5A0..+0x5B8/vel +0x68/
// speed +0xB4/animGroup +0x734/type +0x738, Players
// info +0x17C/+0x184). Perilaku di seberang sink (isi
// ctor task, geometry sungguhan, anim, damage
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak
// lulus diam-diam. Cabang yang sengaja tidak
// dibandingkan: event null (kelima badan menderef
// event tanpa guard), PosOf/ForwardOf atas entitas
// null, dan cabang horn VehiclePotential yang di badan
// rev tak terjangkau karena resp selalu terisi
// (sink-nya tetap dipatch agar sisi orig yang
// mencapainya tidak menjalankan ctor asli).
//
// Klaim file ini: 5 simbol, 5 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.492 baris /
// 1.468 nama unik; sesudah file ini 1.487 baris /
// 1.463 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w96_ev_dragged    ComputeDraggedOutCarResponse
//                     0x453E4C
//   w96_ev_pedcollpl  ComputePedCollisionWithPlayer-
//                     Response 0x452ADC
//   w96_ev_vehpot     ComputeVehiclePotentialCollision-
//                     Response 0x455220
//   w96_ev_threat     ComputePedThreatResponse
//                     0x45781C
//   w96_ev_damage     ComputeDamageResponse
//                     0x4545F0
//
// Cakupan cabang:
// - Dragged: player/vehicle null, coach smart-flee,
//   200 leave driver/passenger/tanpa leave, 0x19E
//   enter driver/passenger + sequence leave, 0x201
//   steal-back pause/heading+shake, kill, say, steal/
//   enter-passenger, 0x451 jacker null/player/kill-
//   criminal, 0x2D8 destroy, 0x3E8 kill-appropriate
//   drag+enter vs smart-flee jauh, default.
// - PedCollPlayer: other null, active 0x3E9 player/
//   rand look/say/tanpa, facing evasive, route-round
//   go-to marker diteruskan, move kecil evasive,
//   tidak depan/menghadap hanya Say.
// - VehPot: vehicle null/in-vehicle, player dekat
//   annoy+look+shake melee/looking/jauh, kecepatan
//   kecil berhenti sesudah geometry, hands-up/evasive/
//   dive menurut rand+kecepatan, dir preset diteruskan.
// - Threat: other null, 200, attractor 0x102/0x105/
//   0x106 vtable inline, cower/hands-up inline, duck
//   ada/absen/0x1AB, seek-aiming, stealth, kill-
//   criminal player/bukan, flee-any/smart/wanted-cop,
//   leave-car, use-sequence idx ada/absen, investigate,
//   kill-or-flee kill/flee-any/drive/smart, gun-control/
//   gang-driveby aim, default.
// - Damage: personality gate history sama/beda/phys/
//   player/inflictor null, interesting weapon 0x31,
//   on-bike personality vs knock-off internal, kematian
//   headshot/register-kill player/vehicle/bukan,
//   death-anim preset diteruskan, stealth Die, weapon
//   range choking update/ctor/be-hit/fall/personality,
//   fall-by-car 500/1000 + got-knocked group, switch
//   personality attractor/stealth/kill-criminal/
//   kill-or-flee/drive/dive-attached/duck.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di
// luar kandidat, termasuk `rand`, _ZTV* inline,
// g_ikChainMan, g_InterestingEvents, timer, dan
// CWorld Players/PlayerInFocus), setup case terkait
// gagal eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT sink wajib +
// global di kedua DSO dan nama slot rev-nya belum
// terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat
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

namespace wave96 {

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
std::string hexnum(unsigned long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}

struct Fixture {
    alignas(16) unsigned char handler[0x60];
    alignas(16) unsigned char ped[0xA00];
    alignas(16) unsigned char driver[0x900];
    alignas(16) unsigned char vehicle[0x800];
    alignas(16) unsigned char event[0x60];
    alignas(16) unsigned char currEvent[0x60];
    alignas(16) unsigned char entA[0x900];
    alignas(16) unsigned char entB[0x900];
    alignas(16) unsigned char entC[0x40];
    alignas(16) unsigned char intel[0x1D0];
    alignas(16) unsigned char grp[0x400];
    alignas(16) unsigned char interesting[0x40];
    alignas(16) unsigned char ik[0x40];
    alignas(16) unsigned char mat[0x40];
    alignas(16) unsigned char matB[0x40];
    alignas(16) unsigned char matC[0x40];
    alignas(16) unsigned char sentinel[0x40];
    alignas(16) unsigned char taskA[0x40];
    alignas(16) unsigned char taskB[0x40];
    alignas(16) unsigned char players[0x1D8];
    alignas(16) unsigned char modelInfo[0x100];
    alignas(16) unsigned char colModel[0x40];
    void* modelInfoPtrs[4];
    alignas(16) unsigned char taskSequences[0x250];
    alignas(16) unsigned char weaponInfo[0x40];
    alignas(16) unsigned char fx[0x40];
    alignas(16) unsigned char groups[0x400];
    alignas(16) unsigned char vtblRun[0x40];
    alignas(16) unsigned char vtblSprint[0x40];
    alignas(16) unsigned char vtblFleeScene[0x40];
    alignas(16) unsigned char vtblKillMission[0x40];
    alignas(16) unsigned char vtblSay[0x40];
    alignas(16) unsigned char vtblPause[0x40];
    alignas(16) unsigned char vtblHandsUp[0x40];
    alignas(16) unsigned char vtblCower[0x40];
    alignas(16) unsigned char vtblDive[0x40];
    alignas(16) unsigned char vtblLeaderExited[0x40];
    alignas(16) unsigned char arena[8][0xA0];
    void* eventVtable[16];
    void* taskVtable[16];
    float smartDist;
    int32_t smartTime;
    int32_t smartPeriod;
    float smartThr;
    float fleeDist;
    int32_t fleeTime;
    int32_t fleePeriod;
    float fleeThr;
    int32_t fleeAnyShoot;
    int32_t fleeAnyRecover;
    float fleeAnySteal;
    float headingTol;
    float headingRate;
    float followRadius;
    float followSlow;
    uint32_t timerMs;
    uint8_t playerInFocus;
    float gangStop;
    float threatMult;
    float minScared;
    float minAvoid;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t isPlayerPed = 0;
    int32_t isPlayerOther = 0;
    int32_t meleePed = 0;
    int32_t meleeOther = 0;
    int32_t eventType = 9;
    int32_t randSeq[4] = {0, 0, 0, 0};
    int32_t randIdx = 0;
    int32_t isDriver = 0;
    int32_t duck = 0;
    int32_t safePos = 1;
    int32_t fallAnim = 9;
    int32_t group = 0;
    int32_t dragging = 0;
    int32_t arenaIdx = 0;
    int32_t goTo = 0;
    int32_t isLooking = 0;
    int32_t activeType = 0x111;
    int32_t simplestType = 0x222;
    int32_t leader = 0;
    int32_t getLeader = 0; // 1 entA, 2 ped, 0 null
    int32_t groupEvent = 0;
    int32_t affectsPed = 1;
    int32_t sameEvent = 0;
    int32_t headShot = 0;
    int32_t deathAnim = 77;
    int32_t damageAnim = 66;
    int32_t useGun = 0;
    int32_t findVeh = 0; // 1 driver, 0 null
    int32_t findGang = 0;
    int32_t find900 = 0;
    int32_t findSeek = 0;
    int32_t find243 = 0;
    int32_t find917 = 0;
    int32_t findActive = 0;
    int32_t activeOther = 0;
    int32_t countMembers = 5;
    int32_t weaponInfoType = 1;
    float weaponInfoRange = 50.0f;
    int32_t isAlive = 1;
    int32_t assocFlag = 0;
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
    if (p == F.currEvent) return "currEvent";
    if (p == F.entA) return "entA";
    if (p == F.entB) return "entB";
    if (p == F.entC) return "entC";
    if (p == F.intel) return "intel";
    if (p == F.intel + 0xC8) return "intel+0xc8";
    if (p == F.intel + 0x8) return "intel+0x8";
    if (p == F.entB + 0x8) return "entB+0x8";
    if (p == F.grp + 0x10) return "grp+0x10";
    if (p == F.grp + 0x60) return "grp+0x60";
    if (p == F.modelInfo) return "modelInfo";
    if (p == F.colModel) return "colModel";
    if (p == F.fx) return "fx";
    if (p == F.groups + 0x10) return "groups+0x10";
    if (p == F.weaponInfo) return "weaponInfo";
    if (p == F.grp) return "grp";
    if (p == F.grp + 0x2B0) return "grp+0x2b0";
    if (p == F.interesting) return "interesting";
    if (p == F.ik) return "ik";
    if (p == F.mat) return "mat";
    if (p == F.matB) return "matB";
    if (p == F.matC) return "matC";
    if (p == F.sentinel) return "sentinel";
    if (p == F.taskA) return "taskA";
    if (p == F.taskB) return "taskB";
    if (p == F.players) return "players";
    if (p == F.vtblRun + 0x10) return "vtblRun+16";
    if (p == F.vtblSprint + 0x10) return "vtblSprint+16";
    if (p == F.vtblFleeScene + 0x10) return "vtblFleeScene+16";
    if (p == F.vtblKillMission + 0x10)
        return "vtblKillMission+16";
    if (p == F.vtblSay + 0x10) return "vtblSay+16";
    if (p == F.vtblPause + 0x10) return "vtblPause+16";
    if (p == F.vtblHandsUp + 0x10) return "vtblHandsUp+16";
    if (p == F.vtblCower + 0x10) return "vtblCower+16";
    if (p == F.vtblDive + 0x10) return "vtblDive+16";
    if (p == F.vtblLeaderExited + 0x10)
        return "vtblLeaderExited+16";
    for (int i = 0; i < 8; ++i)
        if (p == F.arena[i]) return "arena" + num(i);
    const unsigned char* q = static_cast<const unsigned char*>(p);
    if (q > F.ped && q < F.ped + sizeof F.ped)
        return "ped+" + hexnum((unsigned long long)(q - F.ped));
    if (q > F.driver && q < F.driver + sizeof F.driver)
        return "driver+" +
               hexnum((unsigned long long)(q - F.driver));
    if (q > F.entA && q < F.entA + sizeof F.entA)
        return "entA+" + hexnum((unsigned long long)(q - F.entA));
    if (q > F.taskB && q < F.taskB + sizeof F.taskB)
        return "taskB+" + hexnum((unsigned long long)(q - F.taskB));
    if (q > F.event && q < F.event + sizeof F.event)
        return "event+" + hexnum((unsigned long long)(q - F.event));
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
int32_t rec_EventType(void* obj) {
    out("GetEventType(" + tagPtr(obj) + ")->" + num(g_pre.eventType));
    return g_pre.eventType;
}
int32_t rec_TaskType(void* obj) {
    Fixture& F = g_fix[g_side];
    int32_t r = obj == F.taskA ? g_pre.activeType
                : obj == F.taskB ? g_pre.simplestType
                                 : 0;
    out("GetTaskType(" + tagPtr(obj) + ")->" + num(r));
    return r;
}
void* rec_SourceEntity(void* obj) {
    Fixture& F = g_fix[g_side];
    out("GetSourceEntity(" + tagPtr(obj) + ")->driver");
    return F.driver;
}
int32_t rec_BadVirtual(void* obj) {
    out("BadVirtual(" + tagPtr(obj) + ")");
    return 0;
}
void* rec_TaskNew(uint64_t size) {
    Fixture& F = g_fix[g_side];
    int32_t idx = g_pre.arenaIdx < 8 ? g_pre.arenaIdx++ : 7;
    void* slot = F.arena[idx];
    wr<void*>(slot, 0, F.taskVtable);
    out("NewTask(" + num((long long)size) + ")->" + tagPtr(slot));
    return slot;
}
void* rec_EventNew(uint64_t size) {
    Fixture& F = g_fix[g_side];
    out("NewEvent(" + num((long long)size) + ")->entC");
    return F.entC;
}
int32_t rec_IsPlayer(void* ped) {
    Fixture& F = g_fix[g_side];
    int32_t r = ped == F.ped ? g_pre.isPlayerPed
                             : g_pre.isPlayerOther;
    out("IsPlayer(" + tagPtr(ped) + ")->" + num(r));
    return r;
}
int32_t rec_IsTypeMelee(void* weapon) {
    Fixture& F = g_fix[g_side];
    const unsigned char* q =
        static_cast<const unsigned char*>(weapon);
    int32_t r = (q >= F.ped && q < F.ped + sizeof F.ped)
                    ? g_pre.meleePed
                    : g_pre.meleeOther;
    out("IsTypeMelee(" + tagPtr(weapon) + ")->" + num(r));
    return r;
}
int32_t rec_Rand() {
    int32_t r = g_pre.randIdx < 4 ? g_pre.randSeq[g_pre.randIdx++]
                                  : g_pre.randSeq[3];
    out("rand()->" + num(r));
    return r;
}
int32_t rec_IsDriver(void* v, void* ped) {
    out("IsDriver(" + tagPtr(v) + "," + tagPtr(ped) + ")->" +
        num(g_pre.isDriver));
    return g_pre.isDriver;
}
void* rec_GetPedsGroup(void* ped) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.group ? (void*)F.grp : nullptr;
    out("GetPedsGroup(" + tagPtr(ped) + ")->" + tagPtr(r));
    return r;
}
void rec_InterestingAdd(void* self, int32_t type, void* ent) {
    out("InterestingAdd(" + tagPtr(self) + "," + num(type) + "," +
        tagPtr(ent) + ")");
}
void rec_LookAt(void* self, char* name, void* ped, void* ent,
                int32_t dur, int32_t bone, void* vec, uint8_t a,
                float b, int32_t c, int32_t d, uint8_t e) {
    out("LookAt(" + tagPtr(self) + "," +
        std::string(name ? name : "null") + "," + tagPtr(ped) +
        "," + tagPtr(ent) + "," + num(dur) + "," + num(bone) +
        "," + tagPtr(vec) + "," + num(a) + "," + fnum(b) + "," +
        num(c) + "," + num(d) + "," + num(e) + ")");
}
int32_t rec_IsLooking(void* self, void* ped) {
    out("IsLooking(" + tagPtr(self) + "," + tagPtr(ped) + ")->" +
        num(g_pre.isLooking));
    return g_pre.isLooking;
}
void rec_Annoy(void* ped, bool b) {
    out("AnnoyPlayerPed(" + tagPtr(ped) + "," + num(b ? 1 : 0) +
        ")");
}
int32_t rec_IsGoTo(void* task) {
    out("IsGoToTask(" + tagPtr(task) + ")->" + num(g_pre.goTo));
    return g_pre.goTo;
}
void rec_PedSay(void* ped, uint16_t a, uint32_t b, float c,
                uint8_t d, uint8_t e, uint8_t f) {
    out("PedSay(" + tagPtr(ped) + "," + num(a) + "," + num(b) +
        "," + fnum(c) + "," + num(d) + "," + num(e) + "," +
        num(f) + ")");
}

// Task ctor bersama.
void* rec_SmartFleeCtor(void* t, void* ent, bool away, float dist,
                        int32_t time, int32_t period, float thr) {
    out("SmartFleeCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        "," + num(period) + "," + fnum(thr) + ")");
    return t;
}
void* rec_FleeCtor(void* t, void* ent, bool away, float dist,
                   int32_t time, int32_t period, float thr) {
    out("FleeCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        "," + num(period) + "," + fnum(thr) + ")");
    return t;
}
void* rec_FleeAnyCtor(void* t, void* ent, bool away, float dist,
                      int32_t time, int32_t shoot, int32_t recover,
                      float steal, int32_t period, float thr) {
    out("FleeAnyCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        "," + num(shoot) + "," + num(recover) + "," + fnum(steal) +
        "," + num(period) + "," + fnum(thr) + ")");
    return t;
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
void* rec_DuckCtor(void* t, uint8_t a, uint16_t b, int16_t c) {
    out("DuckCtor(" + tagPtr(t) + "," + num(a) + "," + num(b) +
        "," + num(c) + ")");
    return t;
}
void* rec_GetTaskDuck(void* intel, bool b) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.duck ? (void*)F.entC : nullptr;
    out("GetTaskDuck(" + tagPtr(intel) + "," + num(b ? 1 : 0) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_AttractorC1(void* t, bool b) {
    out("AttractorCtorC1(" + tagPtr(t) + "," + num(b ? 1 : 0) +
        ")");
    return t;
}
void* rec_AttractorC2(void* t, bool b) {
    out("AttractorCtorC2(" + tagPtr(t) + "," + num(b ? 1 : 0) +
        ")");
    return t;
}
void* rec_RunAnimCtor(void* t, int32_t group, int32_t anim,
                      float a, int32_t b, const char* name,
                      bool c) {
    out("RunAnimCtor(" + tagPtr(t) + "," + num(group) + "," +
        num(anim) + "," + fnum(a) + "," + num(b) + "," +
        std::string(name ? name : "null") + "," +
        num(c ? 1 : 0) + ")");
    return t;
}
void* rec_RunTimedAnimCtor(void* t, int32_t group, int32_t anim,
                           float a, float b, int32_t c, int32_t d,
                           const char* name, bool e) {
    out("RunTimedAnimCtor(" + tagPtr(t) + "," + num(group) + "," +
        num(anim) + "," + fnum(a) + "," + fnum(b) + "," + num(c) +
        "," + num(d) + "," + std::string(name ? name : "null") +
        "," + num(e ? 1 : 0) + ")");
    return t;
}
void* rec_StealthCtor(void* t, void* ped) {
    out("StealthKillCtor(" + tagPtr(t) + "," + tagPtr(ped) + ")");
    return t;
}
void* rec_DriveMissionCtor(void* t, void* v, void* target,
                           int32_t style, int32_t a, float speed) {
    out("DriveMissionCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        tagPtr(target) + "," + num(style) + "," + num(a) + "," +
        fnum(speed) + ")");
    return t;
}
void* rec_TaskSimpleCtor(void* t) {
    out("TaskSimpleCtor(" + tagPtr(t) + ")");
    return t;
}
void* rec_SequenceCtor(void* t) {
    out("SequenceCtor(" + tagPtr(t) + ")");
    return t;
}
void rec_SeqAdd(void* seq, void* task) {
    out("SeqAdd(" + tagPtr(seq) + "," + tagPtr(task) + ")");
}
void* rec_ShakeFistCtor(void* t) {
    out("ShakeFistCtor(" + tagPtr(t) + ")");
    return t;
}
void* rec_EvasiveStepCtor(void* t, void* ent, const Vec3* dir) {
    out("EvasiveStepCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        (dir ? vnum(*dir) : std::string("null")) + ")");
    return t;
}
void* rec_DiveCtor(void* t, void* v, int32_t a, const Vec3* dir,
                   bool b) {
    out("EvasiveDiveCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        num(a) + "," + (dir ? vnum(*dir) : std::string("null")) +
        "," + num(b ? 1 : 0) + ")");
    return t;
}
void* rec_EnterPassengerCtor(void* t, void* v, int32_t a, bool b) {
    out("EnterCarAsPassengerCtor(" + tagPtr(t) + "," + tagPtr(v) +
        "," + num(a) + "," + num(b ? 1 : 0) + ")");
    return t;
}
void* rec_DieCtor(void* t, int32_t weapon, int32_t group,
                  int32_t anim, float a, float b, bool c, bool d,
                  int32_t e, bool f) {
    out("DieCtor(" + tagPtr(t) + "," + num(weapon) + "," +
        num(group) + "," + num(anim) + "," + fnum(a) + "," +
        fnum(b) + "," + num(c ? 1 : 0) + "," + num(d ? 1 : 0) +
        "," + num(e) + "," + num(f ? 1 : 0) + ")");
    return t;
}
void* rec_FallAndGetUpCtor(void* t, int32_t anim, int32_t group,
                           int32_t a) {
    out("FallAndGetUpCtor(" + tagPtr(t) + "," + num(anim) + "," +
        num(group) + "," + num(a) + ")");
    return t;
}

// DraggedOutCar sinks.
void* rec_LeaveCarCtor(void* t, void* v, int32_t door, int32_t a,
                       bool b, bool c) {
    out("LeaveCarCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        num(door) + "," + num(a) + "," + num(b ? 1 : 0) + "," +
        num(c ? 1 : 0) + ")");
    return t;
}
float rec_GetAngle(float x1, float y1, float x2, float y2) {
    out("GetRadianAngleBetweenPoints(" + fnum(x1) + "," + fnum(y1) +
        "," + fnum(x2) + "," + fnum(y2) + ")->0.750000");
    return 0.75f;
}
float rec_LimitAngle(float a) {
    out("LimitRadianAngle(" + fnum(a) + ")->" + fnum(a * 0.5f));
    return a * 0.5f;
}
void* rec_AchieveHeadingCtor(void* t, float heading, float tol,
                             float rate) {
    out("AchieveHeadingCtor(" + tagPtr(t) + "," + fnum(heading) +
        "," + fnum(tol) + "," + fnum(rate) + ")");
    return t;
}
void* rec_StealCarCtor(void* t, void* v) {
    out("StealCarCtor(" + tagPtr(t) + "," + tagPtr(v) + ")");
    return t;
}
void* rec_DragPedCtor(void* t, void* ped, int32_t a) {
    out("DragPedFromCarCtor(" + tagPtr(t) + "," + tagPtr(ped) +
        "," + num(a) + ")");
    return t;
}
void* rec_EnterDriverCtor(void* t, void* v) {
    out("EnterCarAsDriverCtor(" + tagPtr(t) + "," + tagPtr(v) +
        ")");
    return t;
}
void* rec_DestroyCarCtor(void* t, void* v, uint32_t a, uint32_t b,
                         uint32_t c) {
    out("DestroyCarCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        num(a) + "," + num(b) + "," + num(c) + ")");
    return t;
}

// PedCollisionWithPlayer sinks.
void rec_RouteRound(void* ped, void* other, const Vec3* vec,
                    void* route, int32_t a) {
    // Marker route yang wajib diteruskan ke FollowPointRoute.
    wr<int32_t>(route, 0, 0x1234);
    wr<int32_t>(route, 4, 5);
    out("ComputeRouteRoundEntityBoundingBox(" + tagPtr(ped) + "," +
        tagPtr(other) + "," +
        (vec ? vnum(*vec) : std::string("null")) + "," + num(a) +
        ")");
}
void* rec_FollowRouteCtor(void* t, int32_t a, const void* route,
                          int32_t b, float radius, float slow,
                          bool c, bool d, bool e) {
    out("FollowPointRouteCtor(" + tagPtr(t) + "," + num(a) +
        ",route[" + num(rd<int32_t>(route, 0)) + "," +
        num(rd<int32_t>(route, 4)) + "]," + num(b) + "," +
        fnum(radius) + "," + fnum(slow) + "," + num(c ? 1 : 0) +
        "," + num(d ? 1 : 0) + "," + num(e ? 1 : 0) + ")");
    return t;
}

// VehiclePotentialCollision sinks.
void rec_BBoxCorners(float z, void* ent, Vec3* corners) {
    if (corners) {
        corners[0] = Vec3{0.0f, 0.0f, 0.0f};
        corners[1] = Vec3{10.0f, 10.0f, 10.0f};
        corners[2] = Vec3{12.0f, 14.0f, 16.0f};
        corners[3] = Vec3{2.0f, 4.0f, 6.0f};
        for (int i = 4; i < 8; ++i) corners[i] = Vec3{0, 0, 0};
    }
    out("ComputeEntityBoundingBoxCorners(" + fnum(z) + "," +
        tagPtr(ent) + ")");
}
void rec_BBoxPlanes(float z, void* ent, Vec3* planes, float* dots) {
    if (planes) planes[0] = Vec3{4.0f, 5.0f, 6.0f};
    if (dots) dots[0] = 7.0f;
    out("ComputeEntityBoundingBoxPlanes(" + fnum(z) + "," +
        tagPtr(ent) + ")");
}
void rec_MoveDirAvoid(void* ped, void* ent, Vec3* dir) {
    if (dir) *dir = Vec3{0.5f, -0.25f, 0.0f};
    out("ComputeMoveDirToAvoidEntity(" + tagPtr(ped) + "," +
        tagPtr(ent) + ")->(0.500000,-0.250000,0.000000)");
}

// PedThreat sinks.
void* rec_SeekAimingCtor(void* t, void* ent, float a, float b) {
    out("SeekEntityAimingCtor(" + tagPtr(t) + "," + tagPtr(ent) +
        "," + fnum(a) + "," + fnum(b) + ")");
    return t;
}
void* rec_UseSequenceCtor(void* t, int32_t idx) {
    out("UseSequenceCtor(" + tagPtr(t) + "," + num(idx) + ")");
    return t;
}
void* rec_InvestigateCtor(void* t, const Vec3* pos, void* ent) {
    out("InvestigateDisturbanceCtor(" + tagPtr(t) + "," +
        (pos ? vnum(*pos) : std::string("null")) + "," +
        tagPtr(ent) + ")");
    return t;
}
void* rec_GunControlCtor(void* t, void* ent, const Vec3* a,
                         const Vec3* b, int32_t c, int32_t d,
                         int32_t e) {
    out("GunControlCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        (a ? vnum(*a) : std::string("null")) + "," +
        (b ? vnum(*b) : std::string("null")) + "," + num(c) +
        "," + num(d) + "," + num(e) + ")");
    return t;
}
void* rec_GangDriveByCtor(void* t, void* ent, const Vec3* a,
                          float b, int32_t c, int32_t d, bool e) {
    out("GangDriveByCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        (a ? vnum(*a) : std::string("null")) + "," + fnum(b) +
        "," + num(c) + "," + num(d) + "," + num(e ? 1 : 0) + ")");
    return t;
}

// Damage sinks (+ helper internal Personality/KnockOff/RegisterKill).
void rec_ProcessDamage(void* event, void* ped) {
    out("ProcessDamage(" + tagPtr(event) + "," + tagPtr(ped) + ")");
}
int32_t rec_IsSameEvent(void* event, void* curr) {
    out("IsSameEventForAI(" + tagPtr(event) + "," + tagPtr(curr) +
        ")->" + num(g_pre.sameEvent));
    return g_pre.sameEvent;
}
void rec_AddTaskPhys(void* intel, void* task, bool b) {
    out("AddTaskPhysResponse(" + tagPtr(intel) + "," +
        tagPtr(task) + "," + num(b ? 1 : 0) + ")");
}
void rec_ComputeHeadShot(void* event, bool* headShot) {
    if (headShot) *headShot = g_pre.headShot != 0;
    out("ComputeHeadShot(" + tagPtr(event) + ")->" +
        num(g_pre.headShot));
}
void rec_ComputeDeathAnim(void* event, void* ped, bool b) {
    wr<int32_t>(event, 0x34, g_pre.deathAnim);
    out("ComputeDeathAnim(" + tagPtr(event) + "," + tagPtr(ped) +
        "," + num(b ? 1 : 0) + ")->anim" + num(g_pre.deathAnim));
}
void rec_ComputeDamageAnim(void* event, void* ped, bool b) {
    wr<int32_t>(event, 0x34, g_pre.damageAnim);
    out("ComputeDamageAnim(" + tagPtr(event) + "," + tagPtr(ped) +
        "," + num(b ? 1 : 0) + ")->anim" + num(g_pre.damageAnim));
}
void rec_DarkelByPlayer(void* ped, int32_t weapon, bool headShot,
                        int32_t type) {
    out("RegisterKillByPlayer(" + tagPtr(ped) + "," + num(weapon) +
        "," + num(headShot ? 1 : 0) + "," + num(type) + ")");
}
void rec_DarkelNotByPlayer(void* ped, int32_t weapon) {
    out("RegisterKillNotByPlayer(" + tagPtr(ped) + "," +
        num(weapon) + ")");
}
void rec_GroupsRegisterKill() { out("PedGroupsRegisterKillByPlayer()"); }
void rec_IncrementStat(uint16_t id, float v) {
    out("IncrementStat(" + num(id) + "," + fnum(v) + ")");
}
void* rec_FindPlayerVehicle(int32_t a, bool b) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.findVeh ? (void*)F.driver : nullptr;
    out("FindPlayerVehicle(" + num(a) + "," + num(b ? 1 : 0) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_GetTaskUseGun(void* intel) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.useGun ? (void*)F.entC : nullptr;
    out("GetTaskUseGun(" + tagPtr(intel) + ")->" + tagPtr(r));
    return r;
}
void rec_ChokingUpdate(void* task, void* ped, void* other,
                       uint8_t b) {
    out("UpdateChoke(" + tagPtr(task) + "," + tagPtr(ped) + "," +
        tagPtr(other) + "," + num(b) + ")");
}
void* rec_ChokingCtor(void* t, void* ped, uint8_t b) {
    out("ChokingCtor(" + tagPtr(t) + "," + tagPtr(ped) + "," +
        num(b) + ")");
    return t;
}
void* rec_BeHitCtor(void* t, void* ped, int32_t piece, int32_t a,
                    int32_t b) {
    out("BeHitCtor(" + tagPtr(t) + "," + tagPtr(ped) + "," +
        num(piece) + "," + num(a) + "," + num(b) + ")");
    return t;
}
void* rec_GotKnockedCtor(void* buf, void* v) {
    out("GotKnockedOverByCarCtor(" + tagPtr(buf) + "," +
        tagPtr(v) + ")");
    return buf;
}
void rec_GotKnockedDtor(void* buf) {
    out("GotKnockedOverByCarDtor(" + tagPtr(buf) + ")");
}
void* rec_EventGroupAdd(void* group, void* event, bool b) {
    out("EventGroupAdd(" + tagPtr(group) + "," + tagPtr(event) +
        "," + num(b ? 1 : 0) + ")->" + tagPtr(event));
    return event;
}
// KnockOff internal (dipakai Damage on-bike; pola wave95).
void* rec_KnockOffDefaultCtor(void* buf) {
    out("KnockOffDefaultCtor(" + tagPtr(buf) + ")");
    return buf;
}
void* rec_KnockOffFullCtor(void* buf, void* v, const Vec3* vel,
                           const Vec3* normal, float a, float b,
                           int32_t knockType, int32_t dir,
                           int32_t c, void* dragging, bool d,
                           bool e) {
    Fixture& F = g_fix[g_side];
    wr<void*>(buf, 0x48, v);
    wr<uint8_t>(buf, 0x40, (uint8_t)dir);
    wr<uint8_t>(buf, 0x41, 0);
    wr<uint8_t>(buf, 0x42, (uint8_t)knockType);
    wr<int32_t>(buf, 0x30, 7);
    wr<void*>(buf, 0x38, g_pre.dragging ? (void*)F.entB : nullptr);
    out("KnockOffFullCtor(" + tagPtr(buf) + "," + tagPtr(v) + "," +
        (vel ? vnum(*vel) : std::string("null")) + "," +
        (normal ? vnum(*normal) : std::string("null")) + "," +
        fnum(a) + "," + fnum(b) + "," + num(knockType) + "," +
        num(dir) + "," + num(c) + "," + tagPtr(dragging) + "," +
        num(d ? 1 : 0) + "," + num(e ? 1 : 0) + ")");
    return buf;
}
void rec_KnockOffDtor(void* buf) {
    out("KnockOffDtor(" + tagPtr(buf) + ")");
}
int32_t rec_SetSafePos(void* buf, void* ped) {
    out("SetPedSafePosition(" + tagPtr(buf) + "," + tagPtr(ped) +
        ")->" + num(g_pre.safePos));
    return g_pre.safePos;
}
void rec_SetOutCar(void* buf, void* ped) {
    out("SetPedOutCar(" + tagPtr(buf) + "," + tagPtr(ped) + ")");
}
int32_t rec_CalcForces(void* buf, void* ped) {
    out("CalcForcesAndAnims(" + tagPtr(buf) + "," + tagPtr(ped) +
        ")->" + num(g_pre.fallAnim));
    return g_pre.fallAnim;
}
void* rec_DraggedCtor(void* buf, void* v, void* dragging, bool b) {
    out("DraggedOutCarCtor(" + tagPtr(buf) + "," + tagPtr(v) +
        "," + tagPtr(dragging) + "," + num(b ? 1 : 0) + ")");
    return buf;
}
void rec_DraggedDtor(void* buf) {
    out("DraggedOutCarDtor(" + tagPtr(buf) + ")");
}
void* rec_DamageCtor(void* buf, void* ent, uint32_t timer,
                     int32_t weapon, int32_t piece, uint8_t a,
                     bool b, bool c) {
    out("DamageCtor(" + tagPtr(buf) + "," + tagPtr(ent) + "," +
        num(timer) + "," + num(weapon) + "," + num(piece) + "," +
        num(a) + "," + num(b ? 1 : 0) + "," + num(c ? 1 : 0) +
        ")");
    return buf;
}
void rec_DamageDtor(void* buf) {
    out("DamageDtor(" + tagPtr(buf) + ")");
}
int32_t rec_AffectsPed(void* buf, void* ped) {
    out("AffectsPed(" + tagPtr(buf) + "," + tagPtr(ped) + ")->" +
        num(g_pre.affectsPed));
    return g_pre.affectsPed;
}
void* rec_CalcCtor(void* buf, void* ent, float dmg,
                   int32_t weapon, int32_t piece, bool b) {
    out("DamageCalcCtor(" + tagPtr(buf) + "," + tagPtr(ent) +
        "," + fnum(dmg) + "," + num(weapon) + "," + num(piece) +
        "," + num(b ? 1 : 0) + ")");
    return buf;
}
void rec_CalcCompute(void* buf, void* ped, void* resp, bool b) {
    out("DamageCalcCompute(" + tagPtr(buf) + "," + tagPtr(ped) +
        "," + tagPtr(resp) + "," + num(b ? 1 : 0) + ")");
}
void rec_CalcDtor(void* buf) {
    out("DamageCalcDtor(" + tagPtr(buf) + ")");
}
void* rec_InAirCtor(void* t, bool a, bool b) {
    out("InAirAndLandCtor(" + tagPtr(t) + "," + num(a ? 1 : 0) +
        "," + num(b ? 1 : 0) + ")");
    return t;
}
int32_t rec_IsLeader(void* grp, void* ped) {
    out("IsLeader(" + tagPtr(grp) + "," + tagPtr(ped) + ")->" +
        num(g_pre.leader));
    return g_pre.leader;
}
void* rec_GetLeader(void* grp) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.getLeader == 1 ? (void*)F.entA
              : g_pre.getLeader == 2 ? (void*)F.ped
                                     : nullptr;
    out("GetLeader(" + tagPtr(grp) + ")->" + tagPtr(r));
    return r;
}
void* rec_GetEventOfType(void* group, int32_t type) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.groupEvent ? (void*)F.entC : nullptr;
    out("GetEventOfType(" + tagPtr(group) + "," + num(type) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_EditableCtor(void* buf) {
    out("EditableResponseCtor(" + tagPtr(buf) + ")");
    return buf;
}
void* rec_GroupEventCtor(void* buf, void* ped, void* event) {
    out("GroupEventCtor(" + tagPtr(buf) + "," + tagPtr(ped) +
        "," + tagPtr(event) + ")");
    return buf;
}
void rec_GroupIntelAdd(void* intel, void* event) {
    out("GroupIntelligenceAddEvent(" + tagPtr(intel) + "," +
        tagPtr(event) + ")");
}
void rec_GroupEventDtor(void* buf) {
    out("GroupEventDtor(" + tagPtr(buf) + ")");
}

void* rec_FindTaskByType(void* intel, int32_t type) {
    Fixture& F = g_fix[g_side];
    void* r = nullptr;
    if (type == 0x4B7 && g_pre.findGang) r = F.taskA;
    else if (type == 0x384 && g_pre.find900) r = F.entA;
    else if (type == 0x38B && g_pre.findSeek) r = F.taskB;
    else if (type == 0xF3 && g_pre.find243) r = F.entC;
    out("FindTaskByType(" + tagPtr(intel) + "," + num(type) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_FindActiveTaskByType(void* tm, int32_t type) {
    Fixture& F = g_fix[g_side];
    void* r = nullptr;
    if (type == 0x395 && g_pre.find917) r = F.entA;
    else if (g_pre.findActive) r = F.entC;
    out("FindActiveTaskByType(" + tagPtr(tm) + "," + num(type) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_GetActiveTask(void* tm) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.activeOther ? (void*)F.taskA : nullptr;
    out("GetActiveTask(" + tagPtr(tm) + ")->" + tagPtr(r));
    return r;
}
int32_t rec_CountMembers(void* grp) {
    out("CountMembers(" + tagPtr(grp) + ")->" +
        num(g_pre.countMembers));
    return g_pre.countMembers;
}
void rec_Normalise(Vec3* v) {
    float m = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (m > 0) { v->x /= m; v->y /= m; v->z /= m; }
    out("Normalise()->" + vnum(*v));
}
void rec_SetRotateZOnly(void* mat, float a) {
    out("SetRotateZOnly(" + tagPtr(mat) + "," + fnum(a) + ")");
}
void* rec_GetWeaponInfo(int32_t weapon, int8_t skill) {
    Fixture& F = g_fix[g_side];
    wr<int32_t>(F.weaponInfo, 0, g_pre.weaponInfoType);
    wr<float>(F.weaponInfo, 4, g_pre.weaponInfoRange);
    out("GetWeaponInfo(" + num(weapon) + "," + num(skill) +
        ")->weaponInfo");
    return F.weaponInfo;
}
void* rec_DriveWanderCtor(void* t, void* v, int32_t a, float b) {
    out("CarDriveWanderCtor(" + tagPtr(t) + "," + tagPtr(v) +
        "," + num(a) + "," + fnum(b) + ")");
    return t;
}
int32_t rec_IsAlive(void* ped) {
    out("IsAlive(" + tagPtr(ped) + ")->" + num(g_pre.isAlive));
    return g_pre.isAlive;
}
void rec_AddBlood(void* fx, const Vec3* pos, const Vec3* dir,
                  int32_t count, float f) {
    out("AddBlood(" + tagPtr(fx) + "," +
        (pos ? vnum(*pos) : std::string("null")) + "," +
        (dir ? vnum(*dir) : std::string("null")) + "," +
        num(count) + "," + fnum(f) + ")");
}
void* rec_SimpleStealthKillCtor(void* t, bool b, void* ped,
                                int32_t group) {
    out("SimpleStealthKillCtor(" + tagPtr(t) + "," +
        num(b ? 1 : 0) + "," + tagPtr(ped) + "," + num(group) +
        ")");
    return t;
}
void rec_SetPedState(void* ped, int32_t state) {
    out("SetPedState(" + tagPtr(ped) + "," + num(state) + ")");
}
void* rec_FirstAssociation(void* clump, uint32_t flags) {
    Fixture& F = g_fix[g_side];
    out("RpAnimBlendClumpGetFirstAssociation(" + tagPtr(clump) +
        "," + num(flags) + ")->entC");
    return F.entC;
}
void* rec_GetAssociation(void* clump, uint32_t anim) {
    Fixture& F = g_fix[g_side];
    out("RpAnimBlendClumpGetAssociation(" + tagPtr(clump) + "," +
        num(anim) + ")->entC");
    return F.entC;
}
void* rec_AddAnimation(void* clump, int32_t group, int32_t anim) {
    Fixture& F = g_fix[g_side];
    out("AddAnimation(" + tagPtr(clump) + "," + num(group) + "," +
        num(anim) + ")->entC");
    return F.entC;
}
void* rec_BlendAnimation(void* clump, int32_t group, int32_t anim,
                         float f) {
    Fixture& F = g_fix[g_side];
    out("BlendAnimation(" + tagPtr(clump) + "," + num(group) +
        "," + num(anim) + "," + fnum(f) + ")->entC");
    return F.entC;
}
void rec_SetCurrentTime(void* assoc, float f) {
    out("SetCurrentTime(" + tagPtr(assoc) + "," + fnum(f) + ")");
}
int32_t rec_CalcFall(void* ped, int32_t* a, bool* b) {
    if (a) *a = 3;
    if (b) *b = true;
    out("CalcFall(" + tagPtr(ped) + ")->1");
    return 1;
}
void* rec_GetAnimAssociation(int32_t group, int32_t anim) {
    Fixture& F = g_fix[g_side];
    wr<uint8_t>(F.entC, 0xF, g_pre.assocFlag ? 4 : 0);
    out("GetAnimAssociation(" + num(group) + "," + num(anim) +
        ")->entC");
    return F.entC;
}
void resetState(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    for (int i = 0; i < 16; ++i) {
        F.eventVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
        F.taskVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
    }
    F.eventVtable[2] =
        reinterpret_cast<void*>(&rec_EventType); // +0x10
    F.eventVtable[11] =
        reinterpret_cast<void*>(&rec_SourceEntity); // +0x58
    F.taskVtable[5] =
        reinterpret_cast<void*>(&rec_TaskType); // +0x28
    wr<void*>(F.handler, 0x00, F.ped);
    wr<void*>(F.handler, 0x38, F.sentinel);
    wr<void*>(F.handler, 0x40, F.sentinel);
    wr<void*>(F.handler, 0x48, F.sentinel);
    wr<void*>(F.handler, 0x50, F.sentinel);
    wr<void*>(F.handler, 0x58, F.sentinel);
    wr<void*>(F.event, 0x00, F.eventVtable);
    wr<void*>(F.currEvent, 0x00, F.eventVtable);
    wr<void*>(F.taskA, 0x00, F.taskVtable);
    wr<void*>(F.taskB, 0x00, F.taskVtable);
    wr<void*>(F.sentinel, 0x00, F.taskVtable);
    wr<void*>(F.driver, 0x538, F.entB);
    wr<void*>(F.ped, 0x540, F.entA);
    wr<void*>(F.vehicle, 0x4A8, F.modelInfo);
    F.modelInfoPtrs[0] = F.modelInfo;
    wr<void*>(F.modelInfo, 0x30, F.colModel);
    wr<float>(F.colModel, 0xC, 1.0f);
    wr<void*>(F.ped, 0x538, F.intel);
    wr<float>(F.ped, 0x6AC, 50.0f);
    wr<float>(F.vehicle, 0xB4, 12.5f);
    // PosOf membaca mat+0x30 bila m_pMat (+0x18) ada;
    // ForwardOf membaca mat+0x10.
    wr<void*>(F.vehicle, 0x18, F.mat);
    wr<float>(F.mat, 0x30, 1.0f);
    wr<float>(F.mat, 0x34, 2.0f);
    wr<float>(F.mat, 0x38, 3.0f);
    wr<float>(F.mat, 0x00, 1.0f);
    wr<float>(F.mat, 0x14, 1.0f);
    wr<void*>(F.driver, 0x18, F.matB);
    wr<float>(F.matB, 0x30, 4.0f);
    wr<float>(F.matB, 0x34, 5.0f);
    wr<float>(F.matB, 0x38, 6.0f);
    wr<float>(F.matB, 0x10, 0.0f);
    wr<float>(F.matB, 0x14, -1.0f);
    wr<float>(F.matB, 0x18, 0.0f);
    wr<void*>(F.ped, 0x18, F.matC);
    wr<float>(F.matC, 0x30, 7.0f);
    wr<float>(F.matC, 0x34, 8.0f);
    wr<float>(F.matC, 0x38, 9.0f);
    wr<float>(F.matC, 0x10, 0.0f);
    wr<float>(F.matC, 0x14, 1.0f);
    wr<float>(F.matC, 0x18, 0.0f);
    wr<float>(F.matC, 0x00, 1.0f);
    F.smartDist = 61.5f;
    F.smartTime = 4321;
    F.smartPeriod = 777;
    F.smartThr = 2.25f;
    F.fleeDist = 44.5f;
    F.fleeTime = 3333;
    F.fleePeriod = 444;
    F.fleeThr = 1.25f;
    F.fleeAnyShoot = 111;
    F.fleeAnyRecover = 222;
    F.fleeAnySteal = 3.5f;
    F.headingTol = 0.125f;
    F.headingRate = 0.0625f;
    F.followRadius = 1.75f;
    F.followSlow = 0.875f;
    F.timerMs = 123456;
    F.playerInFocus = 0;
    F.gangStop = 2.0f;
    F.threatMult = 0.1f;
    F.minScared = 0.5f;
    F.minAvoid = 0.1f;
    wr<int32_t>(F.players, 0x17C, 100);
    wr<float>(F.players, 0x184, 20.0f);
}
void seedBase(int side) { resetState(side); }

void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state resp=" + tagPtr(rd<void*>(F.handler, 0x40)) +
        " phys=" + tagPtr(rd<void*>(F.handler, 0x38)) +
        " aim=" + tagPtr(rd<void*>(F.handler, 0x48)) +
        " say=" + tagPtr(rd<void*>(F.handler, 0x50)) +
        " partial=" + tagPtr(rd<void*>(F.handler, 0x58)) +
        " flags=" + hexnum(rd<uint32_t>(F.ped, 0x584)) +
        " info=" + num(rd<int32_t>(F.players, 0x17C)) + "/" +
        fnum(rd<float>(F.players, 0x184)));
}
void dumpArena(int idx) {
    Fixture& F = g_fix[g_side];
    out("arena" + num(idx) + "fields vtbl=" +
        tagPtr(rd<void*>(F.arena[idx], 0x00)) +
        " f10=" + num(rd<int32_t>(F.arena[idx], 0x10)) +
        " f14=" + num(rd<int32_t>(F.arena[idx], 0x14)) +
        " f18=" + num(rd<int32_t>(F.arena[idx], 0x18)) +
        " f1c=" + num(rd<int32_t>(F.arena[idx], 0x1C)) +
        " b20=" + num(rd<uint8_t>(F.arena[idx], 0x20)));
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

constexpr uint32_t kM_drag = 1u << 0;
constexpr uint32_t kM_pedcoll = 1u << 1;
constexpr uint32_t kM_vehpot = 1u << 2;
constexpr uint32_t kM_threat = 1u << 3;
constexpr uint32_t kM_damage = 1u << 4;
constexpr uint32_t kM_all = 0x1Fu;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN5CTasknwEm", nullptr,
     reinterpret_cast<void*>(&rec_TaskNew), kM_all},
    {"_ZNK4CPed8IsPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_IsPlayer),
     kM_drag | kM_pedcoll | kM_vehpot | kM_threat | kM_damage},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_drag | kM_pedcoll | kM_vehpot | kM_damage},
    {"_ZNK7CWeapon11IsTypeMeleeEv", nullptr,
     reinterpret_cast<void*>(&rec_IsTypeMelee),
     kM_drag | kM_threat | kM_damage},
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_SmartFleeCtor),
     kM_drag | kM_threat | kM_damage},
    {"_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif",
     "_ZN24CTaskComplexFleeAnyMeansC2EP7CEntitybfiiifif",
     reinterpret_cast<void*>(&rec_FleeAnyCtor),
     kM_threat | kM_damage},
    {"_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     "_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji",
     reinterpret_cast<void*>(&rec_KillCtor),
     kM_drag | kM_threat | kM_damage},
    {"_ZN24CTaskComplexKillCriminalC1EP4CPedb",
     "_ZN24CTaskComplexKillCriminalC2EP4CPedb",
     reinterpret_cast<void*>(&rec_KillCriminalCtor),
     kM_drag | kM_threat | kM_damage},
    {"_ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed",
     "_ZN32CTaskComplexKillPedOnFootStealthC2EP4CPed",
     reinterpret_cast<void*>(&rec_StealthCtor),
     kM_threat | kM_damage},
    {"_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif",
     "_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif",
     reinterpret_cast<void*>(&rec_DriveMissionCtor),
     kM_threat | kM_damage},
    {"_ZNK8CVehicle8IsDriverEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsDriver),
     kM_threat | kM_damage},
    {"_ZN20CTaskComplexSequenceC1Ev",
     "_ZN20CTaskComplexSequenceC2Ev",
     reinterpret_cast<void*>(&rec_SequenceCtor),
     kM_drag | kM_vehpot | kM_threat | kM_damage},
    {"_ZN20CTaskComplexSequence7AddTaskEP5CTask", nullptr,
     reinterpret_cast<void*>(&rec_SeqAdd),
     kM_drag | kM_vehpot | kM_threat | kM_damage},
    {"_ZN11CTaskSimpleC2Ev", "_ZN11CTaskSimpleC1Ev",
     reinterpret_cast<void*>(&rec_TaskSimpleCtor),
     kM_drag | kM_pedcoll},
    {"_ZN20CTaskSimpleShakeFistC1Ev",
     "_ZN20CTaskSimpleShakeFistC2Ev",
     reinterpret_cast<void*>(&rec_ShakeFistCtor),
     kM_drag | kM_vehpot},
    {"_ZN4CPed3SayEtjfhhh", nullptr,
     reinterpret_cast<void*>(&rec_PedSay),
     kM_drag | kM_pedcoll | kM_damage},
    {"_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     nullptr, reinterpret_cast<void*>(&rec_LookAt),
     kM_pedcoll | kM_vehpot},
    {"_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector",
     "_ZN23CTaskComplexEvasiveStepC2EP7CEntityRK7CVector",
     reinterpret_cast<void*>(&rec_EvasiveStepCtor),
     kM_pedcoll | kM_vehpot},
    {"_ZN15CTaskSimpleDuckC1Ehts", "_ZN15CTaskSimpleDuckC2Ehts",
     reinterpret_cast<void*>(&rec_DuckCtor),
     kM_threat | kM_damage},
    {"_ZNK16CPedIntelligence11GetTaskDuckEb", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskDuck),
     kM_threat | kM_damage},
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb",
     nullptr, reinterpret_cast<void*>(&rec_AttractorC1),
     kM_threat | kM_damage},
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb",
     nullptr, reinterpret_cast<void*>(&rec_AttractorC2),
     kM_threat | kM_damage},
    {"_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb",
     "_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfiPKcb",
     reinterpret_cast<void*>(&rec_RunAnimCtor), kM_threat},
    {"_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb",
     "_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffiiPKcb",
     reinterpret_cast<void*>(&rec_RunTimedAnimCtor),
     kM_vehpot | kM_threat},
    {"_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb",
     "_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb",
     reinterpret_cast<void*>(&rec_LeaveCarCtor),
     kM_drag | kM_threat},
    {"_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib",
     "_ZN31CTaskComplexEnterCarAsPassengerC2EP8CVehicleib",
     reinterpret_cast<void*>(&rec_EnterPassengerCtor),
     kM_drag | kM_damage},
    {"_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     "_ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     reinterpret_cast<void*>(&rec_DieCtor), kM_damage},
    {"_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi",
     "_ZN24CTaskComplexFallAndGetUpC2E11AnimationId12AssocGroupIdi",
     reinterpret_cast<void*>(&rec_FallAndGetUpCtor), kM_damage},
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_InterestingAdd), kM_damage},
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_GetPedsGroup), kM_damage},
    // DraggedOutCar
    {"_ZN8CGeneral27GetRadianAngleBetweenPointsEffff", nullptr,
     reinterpret_cast<void*>(&rec_GetAngle), kM_drag | kM_vehpot},
    {"_ZN8CGeneral16LimitRadianAngleEf", nullptr,
     reinterpret_cast<void*>(&rec_LimitAngle),
     kM_drag | kM_vehpot},
    {"_ZN25CTaskSimpleAchieveHeadingC1Efff",
     "_ZN25CTaskSimpleAchieveHeadingC2Efff",
     reinterpret_cast<void*>(&rec_AchieveHeadingCtor),
     kM_drag | kM_vehpot},
    {"_ZN20CTaskComplexStealCarC1EP8CVehicle",
     "_ZN20CTaskComplexStealCarC2EP8CVehicle",
     reinterpret_cast<void*>(&rec_StealCarCtor), kM_drag},
    {"_ZN26CTaskComplexDragPedFromCarC1EP4CPedi",
     "_ZN26CTaskComplexDragPedFromCarC2EP4CPedi",
     reinterpret_cast<void*>(&rec_DragPedCtor), kM_drag},
    {"_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle",
     "_ZN28CTaskComplexEnterCarAsDriverC2EP8CVehicle",
     reinterpret_cast<void*>(&rec_EnterDriverCtor), kM_drag},
    {"_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj",
     "_ZN22CTaskComplexDestroyCarC2EP8CVehiclejjj",
     reinterpret_cast<void*>(&rec_DestroyCarCtor), kM_drag},
    // PedCollisionWithPlayer
    {"_ZN5CTask10IsGoToTaskEPKS_", nullptr,
     reinterpret_cast<void*>(&rec_IsGoTo), kM_pedcoll},
    {"_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei",
     nullptr, reinterpret_cast<void*>(&rec_RouteRound),
     kM_pedcoll},
    {"_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb",
     "_ZN28CTaskComplexFollowPointRouteC2EiRK11CPointRouteiffbbb",
     reinterpret_cast<void*>(&rec_FollowRouteCtor), kM_pedcoll},
    // VehiclePotentialCollision
    {"_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector",
     nullptr, reinterpret_cast<void*>(&rec_BBoxCorners),
     kM_vehpot},
    {"_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf",
     nullptr, reinterpret_cast<void*>(&rec_BBoxPlanes), kM_vehpot},
    {"_ZN20CPedGeometryAnalyser27ComputeMoveDirToAvoidEntityERK4CPedR7CEntityR7CVector",
     nullptr, reinterpret_cast<void*>(&rec_MoveDirAvoid),
     kM_vehpot},
    {"_ZN16IKChainManager_c9IsLookingEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsLooking), kM_vehpot},
    {"_ZN10CPlayerPed14AnnoyPlayerPedEb", nullptr,
     reinterpret_cast<void*>(&rec_Annoy), kM_vehpot},
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb",
     nullptr, reinterpret_cast<void*>(&rec_DiveCtor), kM_vehpot},
    {"_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif",
     "_ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_FleeCtor),
     kM_vehpot | kM_threat | kM_damage},
    // PedThreat
    {"_ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff",
     "_ZN28CTaskComplexSeekEntityAimingC2EP7CEntityff",
     reinterpret_cast<void*>(&rec_SeekAimingCtor), kM_threat},
    {"_ZN23CTaskComplexUseSequenceC1Ei",
     "_ZN23CTaskComplexUseSequenceC2Ei",
     reinterpret_cast<void*>(&rec_UseSequenceCtor), kM_threat},
    {"_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity",
     "_ZN34CTaskComplexInvestigateDisturbanceC2ERK7CVectorP7CEntity",
     reinterpret_cast<void*>(&rec_InvestigateCtor), kM_threat},
    {"_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi",
     "_ZN21CTaskSimpleGunControlC2EP7CEntityPK7CVectorS4_asi",
     reinterpret_cast<void*>(&rec_GunControlCtor), kM_threat},
    {"_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab",
     "_ZN22CTaskSimpleGangDriveByC2EP7CEntityPK7CVectorfaab",
     reinterpret_cast<void*>(&rec_GangDriveByCtor), kM_threat},
    // Damage (+ Personality/KnockOff/RegisterKill internal)
    {"_ZNK12CEventDamage13ProcessDamageEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_ProcessDamage), kM_damage},
    {"_ZN12CEventDamage16IsSameEventForAIEPS_", nullptr,
     reinterpret_cast<void*>(&rec_IsSameEvent), kM_damage},
    {"_ZN16CPedIntelligence19AddTaskPhysResponseEP5CTaskb",
     nullptr, reinterpret_cast<void*>(&rec_AddTaskPhys),
     kM_damage},
    {"_ZNK12CEventDamage15ComputeHeadShotERb", nullptr,
     reinterpret_cast<void*>(&rec_ComputeHeadShot), kM_damage},
    {"_ZN12CEventDamage16ComputeDeathAnimEP4CPedb", nullptr,
     reinterpret_cast<void*>(&rec_ComputeDeathAnim), kM_damage},
    {"_ZN12CEventDamage17ComputeDamageAnimEP4CPedb", nullptr,
     reinterpret_cast<void*>(&rec_ComputeDamageAnim), kM_damage},
    {"_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi",
     nullptr, reinterpret_cast<void*>(&rec_DarkelByPlayer),
     kM_damage},
    {"_ZN7CDarkel23RegisterKillNotByPlayerEPK4CPed11eWeaponType",
     nullptr, reinterpret_cast<void*>(&rec_DarkelNotByPlayer),
     kM_damage},
    {"_ZN10CPedGroups20RegisterKillByPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_GroupsRegisterKill), kM_damage},
    {"_ZN6CStats13IncrementStatEtf", nullptr,
     reinterpret_cast<void*>(&rec_IncrementStat), kM_damage},
    {"_Z17FindPlayerVehicleib", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerVehicle), kM_damage},
    {"_ZNK16CPedIntelligence13GetTaskUseGunEv", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskUseGun), kM_damage},
    {"_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h", nullptr,
     reinterpret_cast<void*>(&rec_ChokingUpdate), kM_damage},
    {"_ZN18CTaskSimpleChokingC1EP4CPedh",
     "_ZN18CTaskSimpleChokingC2EP4CPedh",
     reinterpret_cast<void*>(&rec_ChokingCtor), kM_damage},
    {"_ZN16CTaskSimpleBeHitC1EP4CPed14ePedPieceTypesii",
     "_ZN16CTaskSimpleBeHitC2EP4CPed14ePedPieceTypesii",
     reinterpret_cast<void*>(&rec_BeHitCtor), kM_damage},
    {"_ZN25CEventGotKnockedOverByCarC1EP8CVehicle",
     "_ZN25CEventGotKnockedOverByCarC2EP8CVehicle",
     reinterpret_cast<void*>(&rec_GotKnockedCtor), kM_damage},
    {"_ZN25CEventGotKnockedOverByCarD1Ev",
     "_ZN25CEventGotKnockedOverByCarD2Ev",
     reinterpret_cast<void*>(&rec_GotKnockedDtor), kM_damage},
    {"_ZN11CEventGroup3AddER6CEventb", nullptr,
     reinterpret_cast<void*>(&rec_EventGroupAdd), kM_damage},
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb",
     nullptr, reinterpret_cast<void*>(&rec_DiveCtor), kM_damage},
    {"_ZN18CEventKnockOffBikeC1Ev", "_ZN18CEventKnockOffBikeC2Ev",
     reinterpret_cast<void*>(&rec_KnockOffDefaultCtor), kM_damage},
    {"_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
     "_ZN18CEventKnockOffBikeC2EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
     reinterpret_cast<void*>(&rec_KnockOffFullCtor), kM_damage},
    {"_ZN18CEventKnockOffBikeD1Ev", "_ZN18CEventKnockOffBikeD2Ev",
     reinterpret_cast<void*>(&rec_KnockOffDtor), kM_damage},
    {"_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_SetSafePos), kM_damage},
    {"_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_SetOutCar), kM_damage},
    {"_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_CalcForces), kM_damage},
    {"_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb",
     "_ZN19CEventDraggedOutCarC2EPK8CVehiclePK4CPedb",
     reinterpret_cast<void*>(&rec_DraggedCtor), kM_damage},
    {"_ZN19CEventDraggedOutCarD1Ev",
     "_ZN19CEventDraggedOutCarD2Ev",
     reinterpret_cast<void*>(&rec_DraggedDtor), kM_damage},
    {"_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
     "_ZN12CEventDamageC2EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
     reinterpret_cast<void*>(&rec_DamageCtor), kM_damage},
    {"_ZN12CEventDamageD1Ev", "_ZN12CEventDamageD2Ev",
     reinterpret_cast<void*>(&rec_DamageDtor), kM_damage},
    {"_ZNK12CEventDamage10AffectsPedEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_AffectsPed), kM_damage},
    {"_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb",
     "_ZN28CPedDamageResponseCalculatorC2EPK7CEntityf11eWeaponType14ePedPieceTypesb",
     reinterpret_cast<void*>(&rec_CalcCtor), kM_damage},
    {"_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
     nullptr, reinterpret_cast<void*>(&rec_CalcCompute),
     kM_damage},
    {"_ZN28CPedDamageResponseCalculatorD1Ev",
     "_ZN28CPedDamageResponseCalculatorD2Ev",
     reinterpret_cast<void*>(&rec_CalcDtor), kM_damage},
    {"_ZN24CTaskComplexInAirAndLandC1Ebb",
     "_ZN24CTaskComplexInAirAndLandC2Ebb",
     reinterpret_cast<void*>(&rec_InAirCtor), kM_damage},
    {"_ZNK19CPedGroupMembership8IsLeaderEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsLeader), kM_damage},
    {"_ZNK19CPedGroupMembership9GetLeaderEv", nullptr,
     reinterpret_cast<void*>(&rec_GetLeader), kM_damage},
    {"_ZNK11CEventGroup14GetEventOfTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_GetEventOfType), kM_damage},
    {"_ZN6CEventnwEm", nullptr,
     reinterpret_cast<void*>(&rec_EventNew), kM_damage},
    {"_ZN22CEventEditableResponseC2Ev",
     "_ZN22CEventEditableResponseC1Ev",
     reinterpret_cast<void*>(&rec_EditableCtor), kM_damage},
    {"_ZN16CEventGroupEventC1EP4CPedP6CEvent",
     "_ZN16CEventGroupEventC2EP4CPedP6CEvent",
     reinterpret_cast<void*>(&rec_GroupEventCtor), kM_damage},
    {"_ZN21CPedGroupIntelligence8AddEventER6CEvent", nullptr,
     reinterpret_cast<void*>(&rec_GroupIntelAdd), kM_damage},
    {"_ZN16CEventGroupEventD1Ev", "_ZN16CEventGroupEventD2Ev",
     reinterpret_cast<void*>(&rec_GroupEventDtor), kM_damage},
    {"_ZNK16CPedIntelligence14FindTaskByTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_FindTaskByType), kM_pedcoll},
    {"_ZNK12CTaskManager20FindActiveTaskByTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_FindActiveTaskByType),
     kM_pedcoll | kM_threat | kM_damage},
    {"_ZNK12CTaskManager13GetActiveTaskEv", nullptr,
     reinterpret_cast<void*>(&rec_GetActiveTask),
     kM_pedcoll | kM_damage},
    {"_ZNK19CPedGroupMembership12CountMembersEv", nullptr,
     reinterpret_cast<void*>(&rec_CountMembers), kM_pedcoll},
    {"_ZN7CVector9NormaliseEv", nullptr,
     reinterpret_cast<void*>(&rec_Normalise), kM_pedcoll},
    {"_ZN7CMatrix14SetRotateZOnlyEf", nullptr,
     reinterpret_cast<void*>(&rec_SetRotateZOnly), kM_vehpot},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", nullptr,
     reinterpret_cast<void*>(&rec_GetWeaponInfo), kM_threat},
    {"_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif",
     "_ZN26CTaskComplexCarDriveWanderC2EP8CVehicleif",
     reinterpret_cast<void*>(&rec_DriveWanderCtor), kM_threat},
    {"_ZNK4CPed7IsAliveEv", nullptr,
     reinterpret_cast<void*>(&rec_IsAlive), kM_damage},
    {"_ZN4Fx_c8AddBloodER7CVectorS1_if", nullptr,
     reinterpret_cast<void*>(&rec_AddBlood), kM_damage},
    {"_ZN22CTaskSimpleStealthKillC1EbP4CPed12AssocGroupId",
     "_ZN22CTaskSimpleStealthKillC2EbP4CPed12AssocGroupId",
     reinterpret_cast<void*>(&rec_SimpleStealthKillCtor),
     kM_damage},
    {"_ZN4CPed11SetPedStateE9ePedState", nullptr,
     reinterpret_cast<void*>(&rec_SetPedState), kM_damage},
    {"_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj", nullptr,
     reinterpret_cast<void*>(&rec_FirstAssociation), kM_damage},
    {"_Z30RpAnimBlendClumpGetAssociationP7RpClumpj", nullptr,
     reinterpret_cast<void*>(&rec_GetAssociation), kM_damage},
    {"_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId",
     nullptr, reinterpret_cast<void*>(&rec_AddAnimation),
     kM_damage},
    {"_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf",
     nullptr, reinterpret_cast<void*>(&rec_BlendAnimation),
     kM_damage},
    {"_ZN21CAnimBlendAssociation14SetCurrentTimeEf", nullptr,
     reinterpret_cast<void*>(&rec_SetCurrentTime), kM_damage},
    {"_ZN23CTaskComplexFallToDeath8CalcFallEP4CPedRiRb", nullptr,
     reinterpret_cast<void*>(&rec_CalcFall), kM_damage},
    {"_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId",
     nullptr, reinterpret_cast<void*>(&rec_GetAnimAssociation),
     kM_damage},
};

using RespFn = void (*)(void*, void*, void*, void*, void*);
struct Fns {
    RespFn resp[5][2];
};
const char* const kClaimNames[5] = {
    "_ZN13CEventHandler28ComputeDraggedOutCarResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler37ComputePedCollisionWithPlayerResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler40ComputeVehiclePotentialCollisionResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler24ComputePedThreatResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler21ComputeDamageResponseEP6CEventP5CTaskS3_S3_",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 5; ++i)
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
                    (std::string("w96 slot GOT ") +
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
            {"g_ikChainMan", "_Z12g_ikChainMan", (void*)F.ik,
             kM_pedcoll | kM_vehpot},
            {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE",
             nullptr, (void*)&F.smartDist,
             kM_drag | kM_threat | kM_damage},
            {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE",
             nullptr, (void*)&F.smartTime,
             kM_drag | kM_threat | kM_damage},
            {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.smartPeriod,
             kM_drag | kM_threat | kM_damage},
            {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.smartThr,
             kM_drag | kM_threat | kM_damage},
            {"_ZN22CTaskComplexFleeEntity16ms_fSafeDistanceE",
             nullptr, (void*)&F.fleeDist,
             kM_vehpot | kM_threat | kM_damage},
            {"_ZN22CTaskComplexFleeEntity12ms_iFleeTimeE", nullptr,
             (void*)&F.fleeTime, kM_threat | kM_damage},
            {"_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.fleePeriod,
             kM_vehpot | kM_threat | kM_damage},
            {"_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.fleeThr,
             kM_vehpot | kM_threat | kM_damage},
            {"_ZN24CTaskComplexFleeAnyMeans13ms_iShootTimeE",
             nullptr, (void*)&F.fleeAnyShoot,
             kM_threat | kM_damage},
            {"_ZN24CTaskComplexFleeAnyMeans20ms_iShootRecoverTimeE",
             nullptr, (void*)&F.fleeAnyRecover,
             kM_threat | kM_damage},
            {"_ZN24CTaskComplexFleeAnyMeans16ms_fStealCarDistE",
             nullptr, (void*)&F.fleeAnySteal,
             kM_threat | kM_damage},
            {"_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE",
             nullptr, (void*)&F.headingTol, kM_drag | kM_vehpot},
            {"_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE",
             nullptr, (void*)&F.headingRate, kM_drag | kM_vehpot},
            {"_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE",
             nullptr, (void*)&F.followRadius, kM_pedcoll},
            {"_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE",
             nullptr, (void*)&F.followSlow, kM_pedcoll},
            {"_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun",
             nullptr, (void*)F.vtblRun, kM_threat | kM_damage},
            {"_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint",
             nullptr, (void*)F.vtblSprint, kM_threat | kM_damage},
            {"_ZTV36CTaskComplexCarDriveMissionFleeScene", nullptr,
             (void*)F.vtblFleeScene, kM_threat | kM_damage},
            {"_ZTV34CTaskComplexCarDriveMissionKillPed", nullptr,
             (void*)F.vtblKillMission, kM_threat | kM_damage},
            {"_ZTV18CTaskSimpleHandsUp", nullptr,
             (void*)F.vtblHandsUp, kM_vehpot | kM_threat},
            {"_ZTV16CTaskSimpleCower", nullptr, (void*)F.vtblCower,
             kM_threat},
            {"_ZTV14CTaskSimpleSay", nullptr, (void*)F.vtblSay,
             kM_pedcoll},
            {"_ZTV16CTaskSimplePause", nullptr, (void*)F.vtblPause,
             kM_drag},
            {"_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp",
             nullptr, (void*)F.vtblDive, kM_damage},
            {"g_InterestingEvents", "_Z19g_InterestingEvents",
             (void*)F.interesting, kM_damage},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_damage | kM_pedcoll},
            {"_ZTV29CEventLeaderExitedCarAsDriver", nullptr,
             (void*)F.vtblLeaderExited, kM_damage},
            {"_ZN6CWorld7PlayersE", nullptr, (void*)F.players,
             kM_damage},
            {"_ZN6CWorld13PlayerInFocusE", nullptr,
             (void*)&F.playerInFocus, kM_damage},
            {"_ZN10CPedGroups9ms_groupsE", nullptr,
             (void*)F.groups, kM_pedcoll},
            {"_ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE",
             nullptr, (void*)&F.gangStop, kM_pedcoll},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
             (void*)F.modelInfoPtrs, kM_vehpot},
            {"_ZN33CVehiclePotentialCollisionScanner27ms_fVehicleThreatMultiplierE",
             nullptr, (void*)&F.threatMult, kM_vehpot},
            {"_ZN33CVehiclePotentialCollisionScanner23ms_fMinAvoidScaredSpeedE",
             nullptr, (void*)&F.minScared, kM_vehpot},
            {"_ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE",
             nullptr, (void*)&F.minAvoid, kM_vehpot},
            {"_ZN14CTaskSequences15ms_taskSequenceE", nullptr,
             (void*)F.taskSequences, kM_threat},
            {"g_fx", "_Z4g_fx", (void*)F.fx, kM_damage},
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
                    (std::string("w96 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w96 GOT patch sink+global events-compute");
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

} // namespace wave96

// ------------------------------------------------------------- cases
DT_TEST(wave96, w96_ev_dragged,
        "_ZN13CEventHandler28ComputeDraggedOutCarResponseEP6CEventP5CTaskS3_") {
    using namespace wave96;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_drag)) return;
    script(c,
           {"IsPlayer(ped)->1", "IsPlayer(ped)->0",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "LeaveCarCtor(arena0,vehicle,0,0,0,1)",
            "EnterCarAsDriverCtor(arena1,vehicle)",
            "EnterCarAsPassengerCtor(arena1,vehicle,0,0)",
            "SequenceCtor(arena2)", "SeqAdd(arena2,arena0)",
            "SeqAdd(arena2,arena1)", "SeqAdd(arena2,null)",
            "state resp=sentinel", "state resp=arena2",
            "state resp=null"},
           {"StealCarCtor", "BadVirtual"},
           "w96 dragged guard+coach+200+2bc", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&](int32_t tt) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<void*>(F.event, 0x20, F.vehicle);
                   wr<int16_t>(F.event, 0x0E, (int16_t)tt);
               };
               resetState(side); seedOk(200);
               g_pre.isPlayerPed = 1;
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(200);
               wr<void*>(F.event, 0x20, nullptr);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(200);
               wr<uint8_t>(F.modelInfo, 0xDE, 15);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(200);
               wr<void*>(F.vehicle, 0x5A0, F.ped);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(200);
               wr<void*>(F.vehicle, 0x5A8, F.ped);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(200);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x2BC);
               wr<uint8_t>(F.event, 0x28, 1);
               wr<void*>(F.vehicle, 0x5A0, F.ped);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x2BC);
               wr<void*>(F.vehicle, 0x5A8, F.ped);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"rand()->100", "rand()->32769", "rand()->600",
            "TaskSimpleCtor(arena1)", "arena1fields vtbl=vtblPause+16",
            "f1c=1000",
            "GetRadianAngleBetweenPoints(4.000000,5.000000,"
            "7.000000,8.000000)->0.750000",
            "LimitRadianAngle(0.750000)->0.375000",
            "AchieveHeadingCtor(arena1,0.375000,0.062500,0.125000)",
            "ShakeFistCtor(arena2)",
            "PedSay(ped,120,0,1.000000,0,0,0)",
            "StealCarCtor(arena2,vehicle)",
            "DragPedFromCarCtor(arena3,driver,0)",
            "EnterCarAsPassengerCtor(arena4,vehicle,0,0)",
            "SequenceCtor(arena0)", "state resp=arena0"},
           {"DestroyCarCtor", "BadVirtual"},
           "w96 dragged stealback 2be pause+heading", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<void*>(F.event, 0x20, F.vehicle);
                   wr<int16_t>(F.event, 0x0E, 0x2BE);
               };
               resetState(side); seedOk();
               wr<uint8_t>(F.event, 0x28, 1);
               g_pre.randSeq[0] = 100;
               g_pre.randSeq[1] = 32769;
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpArena(1);
               dumpState();
               resetState(side); seedOk();
               g_pre.randSeq[0] = 600;
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"StealCarCtor(arena0,vehicle)",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "KillPedOnFootCtor(arena2,driver,-1,0,0,0,1)",
            "EnterCarAsPassengerCtor(arena3,vehicle,0,0)",
            "PedSay(ped,120,0,1.000000,0,0,0)",
            "KillCriminalCtor(arena0,driver,0)",
            "DestroyCarCtor(arena0,vehicle,0,0,0)",
            "IsPlayer(driver)->1", "IsPlayer(driver)->0",
            "IsTypeMelee(ped+0x730)->1",
            "IsTypeMelee(driver+0x730)->0",
            "state resp=sentinel", "state resp=arena0",
            "state resp=null"},
           {"BadVirtual"},
           "w96 dragged 38f+3e8+451+3eb+default", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&](int32_t tt) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<void*>(F.event, 0x20, F.vehicle);
                   wr<int16_t>(F.event, 0x0E, (int16_t)tt);
               };
               resetState(side); seedOk(0x38F);
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x38F);
               wr<void*>(F.event, 0x18, nullptr);
               wr<void*>(F.vehicle, 0x5A0, F.driver);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x38F);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x3E8);
               wr<uint8_t>(F.ped, 0x548, 2);
               g_pre.randSeq[0] = 100;
               g_pre.randSeq[1] = 0;
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x3E8);
               g_pre.meleePed = 1;
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x451);
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x451);
               g_pre.isPlayerOther = 1;
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x451);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(0x3EB);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk(999);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave96, w96_ev_pedcollpl,
        "_ZN13CEventHandler37ComputePedCollisionWithPlayerResponseEP6CEventP5CTaskS3_") {
    using namespace wave96;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pedcoll)) return;
    script(c,
           {"PedSay(ped,28,0,1.000000,0,0,0)",
            "FindTaskByType(intel,1207)->null",
            "FindActiveTaskByType(intel+0x8,917)->null",
            "FindTaskByType(intel,900)->null",
            "FindTaskByType(intel,907)->null",
            "FindTaskByType(intel,243)->null",
            "GetTaskType(taskA)->913",
            "IsPlayer(driver)->1", "IsPlayer(driver)->0",
            "GetActiveTask(entB+0x8)->taskA",
            "rand()->100000000", "rand()->1000000000",
            "TaskSimpleCtor(arena0)",
            "arena0fields vtbl=vtblSay+16", "f10=-65508",
            "LookAt(ik,CompPedCollPlayerResp,ped,driver,2000,5,"
            "null,1,0.250000,500,3,0)",
            "Normalise()->(1.000000,0.000000,0.000000)",
            "EvasiveStepCtor(arena1,driver,"
            "(1.000000,0.000000,0.000000))",
            "state resp=sentinel", "state resp=arena1",
            "state resp=null", "say=arena0"},
           {"FollowPointRouteCtor", "BadVirtual"},
           "w96 pedcollpl active 391 say/look/rand", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<float>(F.matB, 0x30, 7.0f);
                   wr<float>(F.matB, 0x34, 11.0f);
                   g_pre.activeType = 0x391;
               };
               resetState(side); seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.isPlayerOther = 1;
               wr<void*>(F.taskA, 0x20, F.driver);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpArena(0);
               dumpState();
               resetState(side); seedOk();
               g_pre.activeOther = 1;
               g_pre.randSeq[0] = 100000000;
               g_pre.randSeq[1] = 100000000;
               wr<void*>(F.taskA, 0x20, F.driver);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.activeOther = 1;
               g_pre.randSeq[0] = 100000000;
               g_pre.randSeq[1] = 1000000000;
               wr<void*>(F.taskA, 0x20, F.driver);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.activeOther = 1;
               g_pre.randSeq[0] = 1000000000;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
    script(c,
           {"PedSay(ped,28,0,1.000000,0,0,0)",
            "IsGoToTask(taskB)->1",
            "ComputeRouteRoundEntityBoundingBox(ped,driver,"
            "(11.000000,12.000000,13.000000),0)",
            "FollowPointRouteCtor(arena1,4,route[4660,5],0,"
            "1.750000,0.875000,0,1,1)",
            "LookAt(ik,CompPedCollPlayerResp,ped,driver,2000,5,"
            "null,1,0.250000,500,3,0)",
            "CountMembers(groups+0x10)->5",
            "FindTaskByType(intel,1207)->taskA",
            "state resp=sentinel", "state resp=arena1",
            "state resp=null", "say=arena0"},
           {"rand()", "BadVirtual", "EvasiveStepCtor"},
           "w96 pedcollpl route+gang+neither", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<float>(F.matB, 0x30, 7.0f);
                   wr<float>(F.matB, 0x34, 11.0f);
                   wr<float>(F.taskB, 0x14, 11.0f);
                   wr<float>(F.taskB, 0x18, 12.0f);
                   wr<float>(F.taskB, 0x1C, 13.0f);
               };
               resetState(side); seedOk();
               wr<int16_t>(F.event, 0x38, 4);
               g_pre.goTo = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<int16_t>(F.event, 0x38, 1);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<float>(F.matB, 0x34, 5.0f);
               wr<int16_t>(F.event, 0x38, 4);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               // Gang dist-update: gang+seek+917+flag, otherMove 4.
               resetState(side); seedOk();
               wr<int16_t>(F.event, 0x38, 4);
               wr<int32_t>(F.driver, 0x550, 4);
               g_pre.findGang = 1;
               g_pre.findSeek = 1;
               g_pre.find917 = 1;
               g_pre.find243 = 1;
               wr<void*>(F.taskA, 0x20, F.driver);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
}

DT_TEST(wave96, w96_ev_vehpot,
        "_ZN13CEventHandler40ComputeVehiclePotentialCollisionResponseEP6CEventP5CTaskS3_") {
    using namespace wave96;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_vehpot)) return;
    script(c,
           {"ComputeEntityBoundingBoxCorners(9.000000,vehicle)",
            "ComputeEntityBoundingBoxPlanes(9.000000,vehicle)",
            "ComputeMoveDirToAvoidEntity(ped,vehicle)->"
            "(0.500000,-0.250000,0.000000)",
            "IsPlayer(ped)->1", "IsLooking(ik,ped)->0",
            "IsLooking(ik,ped)->1", "AnnoyPlayerPed(ped,0)",
            "LookAt(ik,CompVhclPotCollResp,ped,vehicle,1500,-1,"
            "null,1,0.250000,500,3,0)",
            "ShakeFistCtor(arena0)", "partial=arena0",
            "partial=sentinel", "state resp=sentinel"},
           {"rand()", "BadVirtual", "IsTypeMelee"},
           "w96 vehpot guard+player annoy/shake", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<float>(F.matC, 0x34, 4.0f);
                   wr<float>(F.vehicle, 0x6C, 0.01f);
                   g_pre.isPlayerPed = 1;
               };
               resetState(side); seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<int32_t>(F.ped, 0x730, 0);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<int32_t>(F.ped, 0x730, 1);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.isLooking = 1;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<float>(F.matC, 0x34, 8.0f);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"IsPlayer(ped)->0", "rand()->10000000",
            "rand()->100000000",
            "EvasiveDiveCtor(arena0,vehicle,0,"
            "(0.500000,-0.250000,0.000000),1)",
            "EvasiveStepCtor(arena0,vehicle,"
            "(0.500000,-0.250000,0.000000))",
            "ShakeFistCtor(arena0)",
            "RunTimedAnimCtor(arena0,0,142,4.000000,-4.000000,"
            "3000,413,HandsUp,0)",
            "arena0fields vtbl=vtblHandsUp+16",
            "SetRotateZOnly(matC,0.375000)",
            "state resp=arena0", "state resp=null"},
           {"AnnoyPlayerPed", "BadVirtual"},
           "w96 vehpot threat dive/evasive/shake/handsup",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<float>(F.matC, 0x34, 6.0f);
                   wr<float>(F.vehicle, 0x6C, 1.0f);
                   wr<int32_t>(F.vehicle, 0x6A4, 1);
               };
               resetState(side); seedOk();
               g_pre.randSeq[0] = 10000000;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.randSeq[0] = 100000000;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<int32_t>(F.vehicle, 0x6A4, 0);
               g_pre.randSeq[0] = 100000000;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<float>(F.matC, 0x14, -1.0f);
               g_pre.randSeq[0] = 10000000;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<float>(F.matC, 0x14, -1.0f);
               wr<float>(F.matC, 0x30, 1.0f);
               g_pre.randSeq[0] = 10000000;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpArena(0);
               dumpState();
               resetState(side); seedOk();
               wr<float>(F.matC, 0x14, -1.0f);
               g_pre.randSeq[0] = 100000000;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"rand()->0", "rand()->32768", "rand()->3277",
            "rand()->9830", "rand()->16384",
            "FleeCtor(arena0,vehicle,0,44.500000,1000,444,"
            "1.250000)",
            "SequenceCtor(arena0)",
            "AchieveHeadingCtor(arena1,0.375000,0.062500,0.125000)",
            "ShakeFistCtor(arena2)",
            "AchieveHeadingCtor(arena0,0.375000,0.062500,0.125000)",
            "LookAt(ik,CompVhclPotCollResp,ped,vehicle,1300,-1,"
            "null,1,0.250000,500,3,0)",
            "state resp=arena0", "state resp=sentinel"},
           {"AnnoyPlayerPed", "BadVirtual"},
           "w96 vehpot horn flee/seq/heading/look",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<float>(F.vehicle, 0x6C, 1.0f);
                   wr<uint8_t>(F.vehicle, 0x5A, 2);
                   wr<uint8_t>(F.ped, 0x548, 1);
                   wr<int32_t>(F.vehicle, 0x6A4, 1);
               };
               resetState(side); seedOk();
               g_pre.randSeq[0] = 0;
               g_pre.randSeq[1] = 32768;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.randSeq[0] = 3277;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.randSeq[0] = 9830;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.randSeq[0] = 16384;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.randSeq[0] = 32768;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<int32_t>(F.ped, 0x720, 6);
               g_pre.randSeq[0] = 0;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave96, w96_ev_threat,
        "_ZN13CEventHandler24ComputePedThreatResponseEP6CEventP5CTaskS3_") {
    using namespace wave96;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_threat)) return;
    script(c,
           {"AttractorCtorC2(arena0,0)", "AttractorCtorC1(arena0,0)",
            "arena0fields vtbl=vtblRun+16", "f18=6",
            "arena0fields vtbl=vtblSprint+16", "f18=7",
            "RunAnimCtor(arena0,0,143,4.000000,412,Cower,0)",
            "arena0fields vtbl=vtblCower+16",
            "RunTimedAnimCtor(arena0,0,142,4.000000,-4.000000,"
            "5000,413,HandsUp,0)",
            "arena0fields vtbl=vtblHandsUp+16",
            "GetTaskDuck(intel,1)->entC",
            "GetTaskDuck(intel,1)->null",
            "DuckCtor(arena0,0,5000,-1)",
            "DuckCtor(arena0,0,65535,-1)",
            "state resp=sentinel", "state resp=null",
            "state resp=arena0"},
           {"KillPedOnFootCtor", "BadVirtual"},
           "w96 threat attractor/cower/handsup/duck", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedTt = [&](int32_t tt) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int16_t>(F.event, 0x0E, (int16_t)tt);
               };
               resetState(side); seedTt(200);
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(200);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x102);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x105);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpArena(0); dumpState();
               resetState(side); seedTt(0x106);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpArena(0); dumpState();
               resetState(side); seedTt(0x19C);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpArena(0); dumpState();
               resetState(side); seedTt(0x19D);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpArena(0); dumpState();
               resetState(side); seedTt(0x19F);
               g_pre.duck = 1;
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x19F);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x1AB);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"SeekEntityAimingCtor(arena0,driver,10.000000,"
            "5.000000)",
            "StealthKillCtor(arena0,driver)",
            "IsPlayer(driver)->1", "IsPlayer(driver)->0",
            "KillCriminalCtor(arena0,driver,1)",
            "FleeAnyCtor(arena0,driver,1,61.500000,4321,111,222,"
            "3.500000,777,2.250000)",
            "FleeCtor(arena0,driver,0,44.500000,3333,444,"
            "1.250000)",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "GetEventType(event)->37",
            "LeaveCarCtor(arena0,vehicle,0,0,0,1)",
            "UseSequenceCtor(arena0,3)",
            "state resp=sentinel", "state resp=arena0",
            "state resp=null"},
           {"GunControlCtor", "BadVirtual"},
           "w96 threat seek/stealth/criminal/flee/leave/seq",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedTt = [&](int32_t tt) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int16_t>(F.event, 0x0E, (int16_t)tt);
               };
               resetState(side); seedTt(0x3A5);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x404);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x451);
               g_pre.isPlayerOther = 1;
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x451);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x39F);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x38D);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x38F);
               wr<uint8_t>(F.ped, 0x591, 0x08);
               wr<int32_t>(F.driver, 0x720, 6);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x38F);
               g_pre.eventType = 37;
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x2C0);
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               wr<void*>(F.ped, 0x708, F.vehicle);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x2C0);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0xF4);
               wr<int8_t>(F.intel, 0x17C, 3);
               wr<void*>(F.taskSequences, 3 * 0x70 + 0x20, F.entC);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0xF4);
               wr<int8_t>(F.intel, 0x17C, -1);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"KillPedOnFootCtor(arena0,driver,-1,0,0,0,1)",
            "IsTypeMelee(ped+0x730)->1",
            "IsTypeMelee(driver+0x730)->0",
            "FleeAnyCtor(arena0,driver,1,61.500000,4321,111,222,"
            "3.500000,777,2.250000)",
            "IsDriver(vehicle,ped)->1",
            "DriveMissionCtor(arena0,vehicle,null,1,2,40.000000)",
            "arena0fields vtbl=vtblFleeScene+16",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "GunControlCtor(arena0,driver,null,null,0,1,10000)",
            "FindActiveTaskByType(intel+0x8,709)->entC",
            "GetWeaponInfo(0,1)->weaponInfo",
            "GangDriveByCtor(arena0,driver,null,50.000000,90,8,0)",
            "SequenceCtor(arena0)",
            "KillPedOnFootCtor(arena1,driver,-1,0,0,0,1)",
            "CarDriveWanderCtor(arena2,vehicle,0,10.000000)",
            "aim=arena0", "state resp=sentinel",
            "state resp=arena0"},
           {"AttractorCtor", "BadVirtual"},
           "w96 threat killorflee+guncontrol+driveby+406",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedTt = [&](int32_t tt) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int16_t>(F.event, 0x0E, (int16_t)tt);
               };
               resetState(side); seedTt(0x3E8);
               wr<uint8_t>(F.ped, 0x548, 2);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x3E8);
               g_pre.meleePed = 1;
               wr<uint8_t>(F.ped, 0x591, 0x08);
               wr<int32_t>(F.driver, 0x720, 6);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x3E8);
               g_pre.meleePed = 1;
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               wr<void*>(F.ped, 0x708, F.vehicle);
               g_pre.isDriver = 1;
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpArena(0); dumpState();
               resetState(side); seedTt(0x3E8);
               g_pre.meleePed = 1;
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x3FC);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x3FE);
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               wr<void*>(F.ped, 0x708, F.vehicle);
               g_pre.findActive = 1;
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(0x406);
               wr<void*>(F.ped, 0x708, F.vehicle);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
               resetState(side); seedTt(999);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave96, w96_ev_damage,
        "_ZN13CEventHandler21ComputeDamageResponseEP6CEventP5CTaskS3_S3_") {
    using namespace wave96;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_damage)) return;
    script(c,
           {"IsAlive(ped)->1",
            "FindActiveTaskByType(intel+0x8,1006)->null",
            "FindActiveTaskByType(intel+0x8,1006)->entC",
            "GetEventType(currEvent)->9",
            "IsSameEventForAI(event,currEvent)->1",
            "IsSameEventForAI(event,currEvent)->0",
            "IsPlayer(ped)->0", "IsPlayer(ped)->1",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "PedSay(ped,178,0,1.000000,0,0,0)",
            "ProcessDamage(event,ped)",
            "InterestingAdd(interesting,15,ped)",
            "state resp=sentinel", "state resp=arena0"},
           {"DieCtor", "BadVirtual"},
           "w96 damage personality gate+interesting", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<uint8_t>(F.driver, 0x5A, 3);
                   wr<int32_t>(F.event, 0x24, 0x10);
                   wr<int16_t>(F.event, 0x0E, 0x38F);
               };
               resetState(side); seedOk();
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<void*>(F.handler, 0x18, F.currEvent);
               g_pre.sameEvent = 1;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<void*>(F.handler, 0x18, F.currEvent);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.findActive = 1;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               g_pre.isPlayerPed = 1;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               wr<int32_t>(F.event, 0x24, 0x31);
               wr<uint8_t>(F.event, 0x0D, 1);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
    script(c,
           {"ProcessDamage(event,ped)",
            "FleeAnyCtor(arena0,driver,1,61.500000,4321,111,222,"
            "3.500000,777,2.250000)",
            "PedSay(ped,178,0,1.000000,0,0,0)",
            "KnockOffDefaultCtor(other)",
            "GetEventType(event)->8",
            "DamageCtor(other,vehicle,123456,54,3,2,1,0)",
            "AffectsPed(other,ped)->1",
            "DamageCalcCtor(other,vehicle,2.500000,54,3,1)",
            "DamageCalcCompute(other,ped,other,1)",
            "InterestingAdd(interesting,16,vehicle)",
            "SetPedSafePosition(event,ped)->1",
            "SetPedOutCar(event,ped)",
            "CalcForcesAndAnims(event,ped)->9",
            "InAirAndLandCtor(arena0,0,0)",
            "KnockOffDtor(other)",
            "state resp=arena0"},
           {"DieCtor", "BadVirtual"},
           "w96 damage onbike personality vs knockoff", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedBike = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<uint8_t>(F.driver, 0x5A, 3);
                   wr<int32_t>(F.event, 0x24, 0x10);
                   wr<uint8_t>(F.event, 0x0D, 1);
                   wr<uint32_t>(F.ped, 0x584, 1u << 8);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<int32_t>(F.vehicle, 0x734, 9);
               };
               resetState(side); seedBike();
               wr<int16_t>(F.event, 0x0E, 0x39F);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedBike();
               wr<uint8_t>(F.event, 0x2D, 2);
               wr<void*>(F.event, 0x48, F.vehicle);
               wr<float>(F.event, 0x2C, 2.5f);
               wr<uint8_t>(F.event, 0x42, 0x35);
               wr<void*>(F.vehicle, 0x5A0, F.ped);
               g_pre.eventType = 8;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
    script(c,
           {"ProcessDamage(event,ped)",
            "IsPlayer(ped)->0",
            "DieCtor(arena0,16,3,55,4.000000,0.500000,1,0,0,0)",
            "DieCtor(arena0,16,3,77,4.000000,0.500000,0,0,0,0)",
            "InterestingAdd(interesting,28,ped)",
            "GetTaskType(taskB)->273",
            "AddTaskPhysResponse(intel,null,0)",
            "ComputeHeadShot(event)->1",
            "ComputeHeadShot(event)->0",
            "RegisterKillByPlayer(ped,16,1,6)",
            "PedGroupsRegisterKillByPlayer()",
            "info=110/25.000000",
            "FindPlayerVehicle(-1,0)->driver",
            "IncrementStat(121,1.000000)",
            "RegisterKillNotByPlayer(ped,16)",
            "ComputeDeathAnim(event,ped,0)->anim77",
            "GetTaskType(taskA)->1027",
            "state resp=arena0"},
           {"BeHitCtor", "BadVirtual"},
           "w96 damage death registerkill+die", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedDeath = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int32_t>(F.event, 0x24, 0x10);
                   wr<uint8_t>(F.event, 0x0D, 1);
                   wr<int32_t>(F.event, 0x30, 3);
                   wr<int32_t>(F.event, 0x34, 55);
                   wr<float>(F.event, 0x38, 4.0f);
                   wr<float>(F.event, 0x3C, 0.5f);
                   wr<float>(F.ped, 0x6AC, 0.5f);
                   wr<void*>(F.intel, 0x8, F.taskB);
                   g_pre.simplestType = 0x111;
               };
               resetState(side); seedDeath();
               wr<uint8_t>(F.driver, 0x5A, 3);
               wr<int32_t>(F.driver, 0x720, 6);
               g_pre.isPlayerOther = 1;
               g_pre.headShot = 1;
               g_pre.activeType = 0x403;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedDeath();
               wr<uint8_t>(F.driver, 0x5A, 2);
               g_pre.findVeh = 1;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedDeath();
               wr<uint8_t>(F.driver, 0x5A, 3);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedDeath();
               wr<uint8_t>(F.driver, 0x5A, 3);
               wr<int32_t>(F.event, 0x34, 191);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
    script(c,
           {"ProcessDamage(event,ped)",
            "GetAnimAssociation(3,66)->entC",
            "BeHitCtor(arena0,driver,2,1,9)",
            "phys=arena0",
            "GetSourceEntity(event)->driver",
            "SmartFleeCtor(arena1,driver,0,61.500000,4321,777,"
            "2.250000)",
            "GetTaskUseGun(entB)->null",
            "GetTaskType(taskB)->263",
            "UpdateChoke(taskB,ped,driver,0)",
            "ChokingCtor(arena0,driver,1)",
            "FallAndGetUpCtor(arena0,66,3,1000)",
            "GetActiveTask(entB+0x8)->taskA",
            "GetTaskType(taskA)->1027",
            "SimpleStealthKillCtor(arena0,0,driver,7)",
            "SetPedState(ped,56)",
            "state resp=arena1", "state resp=null"},
           {"DieCtor", "BadVirtual"},
           "w96 damage behit/choke/fall/stealthkill", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&](int32_t weapon) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<uint8_t>(F.driver, 0x5A, 3);
                   wr<int32_t>(F.event, 0x24, weapon);
                   wr<uint8_t>(F.event, 0x0D, 1);
                   wr<int32_t>(F.event, 0x28, 2);
                   wr<uint8_t>(F.event, 0x2C, 1);
                   wr<int32_t>(F.event, 0x30, 3);
                   wr<int32_t>(F.event, 0x34, 66);
                   wr<float>(F.event, 0x40, 9.0f);
                   wr<int16_t>(F.event, 0x0E, 0x38F);
               };
               resetState(side); seedOk(0x10);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk(29);
               wr<void*>(F.intel, 0x8, F.taskB);
               g_pre.simplestType = 0x107;
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk(17);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk(0x10);
               wr<uint8_t>(F.event, 0x2D, 2);
               wr<uint8_t>(F.ped, 0x8DD, 40);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk(0x10);
               g_pre.activeOther = 1;
               g_pre.activeType = 0x403;
               wr<int32_t>(F.taskA, 0x20, 7);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
    script(c,
           {"ProcessDamage(event,ped)",
            "InterestingAdd(interesting,15,ped)",
            "FallAndGetUpCtor(arena0,44,3,500)",
            "FallAndGetUpCtor(arena0,44,3,1000)",
            "GotKnockedOverByCarCtor(other,vehicle)",
            "EventGroupAdd(intel+0xc8,other,0)->other",
            "GotKnockedOverByCarDtor(other)",
            "GotKnockedOverByCarCtor(other,driver)",
            "phys=arena0"},
           {"BeHitCtor", "BadVirtual"},
           "w96 damage fallbycar 500/1000+group", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int32_t>(F.event, 0x24, 49);
                   wr<uint8_t>(F.event, 0x0D, 1);
                   wr<int32_t>(F.event, 0x30, 3);
                   wr<int32_t>(F.event, 0x34, 44);
               };
               resetState(side); seedOk();
               wr<uint8_t>(F.driver, 0x5A, 3);
               wr<uint32_t>(F.driver, 0x584, 1u << 8);
               wr<void*>(F.driver, 0x708, F.vehicle);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<uint8_t>(F.driver, 0x5A, 3);
               wr<uint32_t>(F.driver, 0x584, 1u << 8);
               wr<void*>(F.driver, 0x708, F.vehicle);
               wr<void*>(F.ped, 0x540, nullptr);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedOk();
               wr<uint8_t>(F.driver, 0x5A, 2);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
    script(c,
           {"AttractorCtorC2(arena0,0)",
            "StealthKillCtor(arena0,driver)",
            "IsPlayer(driver)->1",
            "KillCriminalCtor(arena0,driver,0)",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "KillPedOnFootCtor(arena0,driver,-1,0,0,0,1)",
            "DriveMissionCtor(arena0,vehicle,driver,54,3,40.000000)",
            "arena0fields vtbl=vtblKillMission+16",
            "EvasiveDiveCtor(arena0,null,0,"
            "(0.000000,0.000000,0.000000),1)",
            "arena0fields vtbl=vtblDive+16",
            "DuckCtor(arena0,0,65535,-1)",
            "GetTaskDuck(intel,1)->entC",
            "GetTaskDuck(intel,1)->null",
            "rand()->1000", "DuckCtor(arena0,0,2045,-1)",
            "PedSay(ped,178,0,1.000000,0,0,0)",
            "state resp=null", "state resp=arena0",
            "state resp=sentinel"},
           {"ProcessDamage", "BadVirtual"},
           "w96 damage personality switch", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedTt = [&](int32_t tt) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<uint8_t>(F.driver, 0x5A, 3);
                   wr<int32_t>(F.event, 0x24, 0x10);
                   wr<int16_t>(F.event, 0x0E, (int16_t)tt);
               };
               resetState(side); seedTt(0x102);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x404);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x451);
               g_pre.isPlayerOther = 1;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x451);
               wr<uint8_t>(F.ped, 0x548, 2);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x451);
               g_pre.meleePed = 1;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x3E8);
               wr<uint8_t>(F.ped, 0x548, 2);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x2D9);
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               wr<void*>(F.ped, 0x708, F.vehicle);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpArena(0); dumpState();
               resetState(side); seedTt(0x201);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpArena(0); dumpState();
               resetState(side); seedTt(0x1AB);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x19F);
               g_pre.duck = 1;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x19F);
               g_pre.randSeq[0] = 1000;
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
               resetState(side); seedTt(0x38F);
               f.resp[4][side](F.handler, F.event, F.taskA, F.taskB, nullptr);
               dumpState();
           });
}
