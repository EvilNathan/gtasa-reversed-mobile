// Differential A/B wave 95: upgrade parsial gelombang 65 --
// lima Compute*Response CEventHandler terkecil berikutnya
// sesudah kantong wave92-94 (5 simbol, 7140 byte:
// ComputeVehicleCollisionResponse 1204,
// ComputeBuildingCollisionResponse 1308,
// ComputeGunAimedAtResponse 1376,
// ComputePlayerCollisionWithPedResponse 1508,
// ComputeKnockOffBikeResponse 1744 sebagai klaim sendiri).
// HEAD 8de5516 (wave94), verified 12.636/18.265.
// Ukuran: 1204+1308+1376+1508+1744 = 7140.
//
// Audit ulang (dihitung dari ledger + regex DT_TEST
// gen_includes.py, klaim berkualifikasi alamat dihitung
// per baris, + status-overrides.csv saat file ini
// ditulis): sisa belum-terklaim 1.497 baris / 1.473 nama
// unik, semuanya `reversed`; sesudah file ini 1.492 /
// 1.468. Kelima simbol ini adalah baris CEventHandler
// belum-terklaim terkecil yang tersisa (berikutnya
// ComputeDraggedOutCarResponse 1956,
// ComputePedCollisionWithPlayerResponse 2020,
// ComputeVehiclePotentialCollisionResponse 2028,
// ComputePedThreatResponse 2184,
// ComputeDamageResponse 2504 -- pola yang sama,
// kandidat gelombang berikutnya sebelum CCredits
// 24804). Di proposals/fclass/events.md +
// library2/08-events-sisa.md kelimanya tier C "tidak"
// dengan alasan generik pra-GOT-recorder yang sama
// seperti wave92-94 ("respons yang intinya
// ped/vehicle/world/anim hidup"). Alasan itu gugur oleh
// infra wave37-94 untuk kelimanya: badan hanya membaca
// field event/handler/ped/vehicle/building/aggressor/
// other fabrikasi, bercabang atas guard/flag/taskType/
// preset sink, dan memanggil sink ctor/geometry/intel/
// group/IK/damage yang semuanya panggilan PLT biasa.
// Hal yang dulu tampak menghalangi dinilai ulang
// eksplisit: (1) geometry analyser (hit-side, jump-
// obstacle, target-ped, evasive-dir) adalah sink PLT
// biasa -- slot GOT kedua DSO diganti perekam preset;
// ComputeEvasiveStepMoveDir perekam mengembalikan
// Vec3 preset tak-nol (0.5,-0.25,0) dan arah itu yang
// diharapkan diteruskan ke EvasiveStep ctor -- bila
// satu sisi membuang return-nya, log A/B berbeda dan
// itu bukti divergensi, bukan ditutupi preset nol;
// (2) TestForClimb menulis out-param climbPos/heading/
// surface -- perekam memodelkan penulisan itu dengan
// preset eksplisit dan mode climb (0/1 dari selisih z
// terhadap global ms_fMinForStretchGrab) dibandingkan
// persis di argumen Climb ctor; (3) FindTaskByType
// perekam mengembalikan task fabrikasi per tipe
// (kill/seek/enterWait, target di +0x18 fabrikasi);
// (4) virtual GetTaskType task active/simplest
// (GunAimedAt isFlee, slot +0x28) diganti vtable
// fabrikasi, slot lain menunjuk perekam BadVirtual;
// (5) task inline tanpa ctor out-of-line (Say di
// PlayerCollision, HandsUp/Cower di GunAimedAt)
// menulis vtable+field ke arena -- global _ZTV*
// dialihkan lewat slot GOT ke buffer fabrikasi per
// sisi dan isi arena dibandingkan field demi field;
// (6) KnockOffBike sebagai klaim sendiri kini
// mencakup cabang yang di wave94 sengaja dihindari:
// eventType 8 (CEventDamage stack + AffectsPed +
// PedDamageResponseCalculator, global timer
// dialihkan), eventType 9, dan cabang group penuh
// (IsLeader/GetLeader/GetEventOfType/sequence
// re-enter, serta leader: CEvent::operator new +
// EditableResponse inline vtable LeaderExited +
// GroupEvent + GroupIntelligence::AddEvent) --
// semuanya sink PLT/global GOT, event stack
// dimodelkan perekam ctor-nya seperti wave94.
// Sink wajib diganti perekam preset lewat slot GOT di
// kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; ctor C1/C2 dicoba dua-duanya
// kecuali attractor yang memakai C1 dan C2 sebagai
// dua sink berbeda; semua slot yang ditemukan
// dipatch) dan global data dialihkan lewat slot
// GOT-nya ke storage fabrikasi per sisi. Setup per
// case hanya mematch sink/global mask case itu, jadi
// slot yang hilang hanya menggagalkan case terkait.
// Klaim hanya simbol yang dipanggil literal pada
// cabang pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-94 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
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
// gate/skeleton kecil wave61-94, dtor 4/8-byte + D0/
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
// DraggedOutCar 1956, PedCollisionWithPlayer 2020,
// VehiclePotentialCollision 2028, PedThreat 2184,
// Damage 2504 -- pola yang sama, kandidat gelombang
// berikutnya sebelum CCredits 24804).
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CTask::operator new perekam mengembalikan slot arena
// fabrikasi berurutan (ukuran dicatat, isi tidak
// ditulis perekam; badan menulis vtable/field inline
// ke arena dan itu dibandingkan), CEvent::operator
// new mengembalikan buffer fabrikasi entC,
// ComputeEvasiveStepMoveDir mengembalikan Vec3 preset
// tak-nol, TestForClimb menulis climbPos/heading/
// surface preset dan mengembalikan entitas fabrikasi/
// null, FindTaskByType/GetTaskDuck/GetPedsGroup/
// GetLeader/GetEventOfType mengembalikan fabrikasi/
// null preset, ctor knock-off penuh menulis field
// event stack (vehicle +0x48, dir +0x40, flag +0x41=0,
// knockType +0x42, field +0x30=7, dragging +0x38
// preset), dan rand perekam mengembalikan preset
// tanpa menyentuh state libc. Perekam lain (ctor
// task, IsPlayer, IsTypeMelee, IsDriver, IsGoToTask,
// geometry, IsHeadOn/CanTreat, IsLooking/LookAt,
// Annoy, IsFriendlyWith, IsInPlayersGroup,
// IsPedGoingForCarDoor, InterestingEvents::Add,
// SetPedSafePosition/SetPedOutCar/CalcForcesAndAnims,
// damage/calculator ctor+compute+dtor, AddTask
// sequence, EventGroup::Add, GroupIntelligence::
// AddEvent, IsLeader) hanya mencatat argumen persis
// (pointer ditag nama fabrikasinya termasuk interior
// ped/driver weapon + intel+0xC8 + grp+0x2b0, vektor
// dibaca nilainya, nama LookAt dibaca string-nya) dan
// mengembalikan preset. Tidak ada ped/vehicle/event/
// task/player/group/building hidup: semua yang
// disentuh badan adalah log perekam + storage
// fabrikasi (handler m_pPed +0x00/m_pTaskEventResponse
// +0x40/secondarySay +0x50/secondaryPartial +0x58,
// event vtable +0x00/taskType +0x0E/field per event,
// ped intel +0x538/flags +0x584/+0x588/wanted +0x589/
// health +0x6AC/vehicle +0x708/type +0x720/weapon slot
// +0x8DC/weapon +0x730/createdBy +0x548/fall-holder
// +0x728/pos+mat, vehicle driver +0x5A0..+0x5B8/
// vel +0x68/speed +0xB4). Perilaku di seberang sink
// (isi ctor task, geometry sungguhan, anim, damage
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak
// lulus diam-diam. Cabang yang sengaja tidak
// dibandingkan: event null (kelima badan menderef
// event tanpa guard) dan PosOf/ForwardOf atas entitas
// null.
//
// Klaim file ini: 5 simbol, 5 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.497 baris /
// 1.473 nama unik; sesudah file ini 1.492 baris /
// 1.468 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w95_ev_vehcoll    ComputeVehicleCollisionResponse
//                     0x451B7C
//   w95_ev_buildcoll  ComputeBuildingCollisionResponse
//                     0x453930
//   w95_ev_gunaimed   ComputeGunAimedAtResponse
//                     0x456F84
//   w95_ev_playercoll ComputePlayerCollisionWithPed-
//                     Response 0x4532C0
//   w95_ev_knockoff   ComputeKnockOffBikeResponse
//                     0x4568B4
//
// Cakupan cabang:
// - VehColl: vehicle null, forceReaction evasive-dir
//   preset diteruskan, velSq>=0.25 non-player/player
//   impulse clamp global/bawah clamp, go-to jump
//   obstacle cocok/bukan, walk-round-car moveState
//   event/group=4/going-door, player+primary go-to,
//   player annoy driver null/ada weapon shake/tidak,
//   flag in-air, fallthrough velSq kecil/nol, flag
//   pushed-along dibersihkan/diset.
// - BuildColl: active/building null, moveState 0,
//   treat-as-object go-to/bukan, standing+normal-z
//   global, hit-head, walk-round attempt target
//   kill/seek, head-on rand walk-round-simplest,
//   jump obstacle move>2/move<=2, kill target
//   null/can-target/walk-round, seek target climb
//   mode 0/1/global climbing mati/test null, look-at
//   is-looking dua arah, enterWait car/driver/null,
//   tanpa target walk-round-simplest.
// - GunAimed: player/aggressor null, active/simplest
//   flee-type smart-flee global, 200/asing, attractor
//   0x102/0x105/0x106, cower/hands-up inline vtable,
//   duck ada/absen, 0x1AB, react, stealth, criminal,
//   kill melee dua arah, flee-any, drive driver/
//   wanted-cop/flee, 0x38D, 0x38F wanted-cop/flee,
//   override taskType->kill oleh aggressor player
//   (friendly/in-vehicle/melee membatalkannya).
// - PlayerColl: other null, fall-over holder dua
//   arah, say inline vtable+field, look-at, annoy,
//   hit-response move/otherMove, depan/menghadap/
//   keduanya/tidak, hit tanpa say.
// - KnockOff: type 8 damage affects/tidak + timer
//   global, type 9 dir 0/1/2 normal, type lain rand
//   dir, myVehicle null, occupant cocok/tidak,
//   safe-pos true/false collision off, knockType
//   0x36 in-air/die, health<=0 die anim fallback dir
//   0/1/3, knockType 0, fall+group null, group
//   non-leader re-enter sequence (leader in-vehicle/
//   tidak, event group ada, leader null, flag
//   dragging), leader group-event inline, dragging
//   dragged-out-car event group.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di
// luar kandidat, termasuk `rand`, _ZTV* inline,
// g_ikChainMan, g_InterestingEvents, dan timer),
// setup case terkait gagal eksplisit: klaim tidak
// diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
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

namespace wave95 {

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
    alignas(16) unsigned char taskKill[0x40];
    alignas(16) unsigned char taskSeek[0x40];
    alignas(16) unsigned char taskWait[0x40];
    alignas(16) unsigned char fallA[0x40];
    alignas(16) unsigned char fallB[0x40];
    alignas(16) unsigned char vtblRun[0x40];
    alignas(16) unsigned char vtblSprint[0x40];
    alignas(16) unsigned char vtblFleeScene[0x40];
    alignas(16) unsigned char vtblKillMission[0x40];
    alignas(16) unsigned char vtblSay[0x40];
    alignas(16) unsigned char vtblHandsUp[0x40];
    alignas(16) unsigned char vtblCower[0x40];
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
    float vehCollMaxImpulse;
    float vehCollDamageSpeed;
    float pedBrushKnockdown;
    float buildingNormalZ;
    uint8_t gangClimbing;
    float climbMinStretch;
    uint32_t timerMs;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t isPlayerPed = 0;
    int32_t isPlayerOther = 0;
    int32_t meleePed = 0;
    int32_t meleeOther = 0;
    int32_t eventType = 8;
    int32_t randVal = 0;
    int32_t isDriver = 0;
    int32_t duck = 0;
    int32_t safePos = 1;
    int32_t fallAnim = 9;
    int32_t group = 0;
    int32_t dragging = 0;
    int32_t arenaIdx = 0;
    int32_t goTo = 0;
    int32_t headOn = 0;
    int32_t canTreat = 0;
    int32_t canJump = 0;
    int32_t canTarget = 0;
    int32_t inPlayersGroup = 0;
    int32_t isLooking = 0;
    int32_t climbEnt = 0;
    float climbZ = 9.5f;
    int32_t friendly = 0;
    int32_t activeType = 0x111;
    int32_t simplestType = 0x222;
    int32_t findKill = 0;
    int32_t findSeek = 0;
    int32_t findWait = 0;
    int32_t hitSide = 2;
    int32_t leader = 0;
    int32_t getLeader = 0; // 1 entA, 2 ped, 0 null
    int32_t groupEvent = 0;
    int32_t affectsPed = 1;
    int32_t goingDoor = 0;
    int32_t activeTaskOther = 0;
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
    if (p == F.entA) return "entA";
    if (p == F.entB) return "entB";
    if (p == F.entC) return "entC";
    if (p == F.intel) return "intel";
    if (p == F.intel + 0x8) return "intel+0x8";
    if (p == F.intel + 0xC8) return "intel+0xc8";
    if (p == F.grp) return "grp";
    if (p == F.grp + 0x10) return "grp+0x10";
    if (p == F.grp + 0x60) return "grp+0x60";
    if (p == F.interesting) return "interesting";
    if (p == F.ik) return "ik";
    if (p == F.mat) return "mat";
    if (p == F.matB) return "matB";
    if (p == F.matC) return "matC";
    if (p == F.sentinel) return "sentinel";
    if (p == F.taskA) return "taskA";
    if (p == F.taskB) return "taskB";
    if (p == F.taskKill) return "taskKill";
    if (p == F.taskSeek) return "taskSeek";
    if (p == F.taskWait) return "taskWait";
    if (p == F.fallA) return "fallA";
    if (p == F.fallB) return "fallB";
    if (p == F.vtblRun + 0x10) return "vtblRun+16";
    if (p == F.vtblSprint + 0x10) return "vtblSprint+16";
    if (p == F.vtblFleeScene + 0x10) return "vtblFleeScene+16";
    if (p == F.vtblKillMission + 0x10) return "vtblKillMission+16";
    if (p == F.vtblSay + 0x10) return "vtblSay+16";
    if (p == F.vtblHandsUp + 0x10) return "vtblHandsUp+16";
    if (p == F.vtblCower + 0x10) return "vtblCower+16";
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
    out("rand()->" + num(g_pre.randVal));
    return g_pre.randVal;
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

// VehicleCollision sinks.
Vec3 rec_EvasiveDir(void* ped, void* vehicle) {
    Vec3 r{0.5f, -0.25f, 0.0f};
    out("ComputeEvasiveStepMoveDir(" + tagPtr(ped) + "," +
        tagPtr(vehicle) + ")->" + vnum(r));
    return r;
}
void* rec_EvasiveStepCtor(void* t, void* ent, const Vec3* dir) {
    out("EvasiveStepCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        (dir ? vnum(*dir) : std::string("null")) + ")");
    return t;
}
void* rec_HitPedWithCarCtor(void* t, void* v, float impulse) {
    out("HitPedWithCarCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        fnum(impulse) + ")");
    return t;
}
void* rec_JumpCtor(void* t, int32_t a) {
    out("JumpCtor(" + tagPtr(t) + "," + num(a) + ")");
    return t;
}
int32_t rec_CanJump2(void* ped, void* ent) {
    out("CanPedJumpObstacle2(" + tagPtr(ped) + "," + tagPtr(ent) +
        ")->" + num(g_pre.canJump));
    return g_pre.canJump;
}
int32_t rec_GoingDoor(void* intel) {
    out("IsPedGoingForCarDoor(" + tagPtr(intel) + ")->" +
        num(g_pre.goingDoor));
    return g_pre.goingDoor;
}
void* rec_WalkRoundCarCtor(void* t, int32_t move, const Vec3* pos,
                           void* v, bool going, int32_t a) {
    out("WalkRoundCarCtor(" + tagPtr(t) + "," + num(move) + "," +
        (pos ? vnum(*pos) : std::string("null")) + "," +
        tagPtr(v) + "," + num(going ? 1 : 0) + "," + num(a) +
        ")");
    return t;
}
void* rec_ShakeFistCtor(void* t) {
    out("ShakeFistCtor(" + tagPtr(t) + ")");
    return t;
}

// BuildingCollision sinks.
void* rec_FindTaskByType(void* intel, int32_t type) {
    Fixture& F = g_fix[g_side];
    void* r = nullptr;
    if (type == 0x3E8 && g_pre.findKill) r = F.taskKill;
    if (type == 0x38B && g_pre.findSeek) r = F.taskSeek;
    if (type == 0x2CE && g_pre.findWait) r = F.taskWait;
    out("FindTaskByType(" + tagPtr(intel) + "," + num(type) +
        ")->" + tagPtr(r));
    return r;
}
int32_t rec_IsHeadOn(void* event, void* ped) {
    out("IsHeadOnCollision(" + tagPtr(event) + "," + tagPtr(ped) +
        ")->" + num(g_pre.headOn));
    return g_pre.headOn;
}
int32_t rec_CanTreat(void* building) {
    out("CanTreatBuildingAsObject(" + tagPtr(building) + ")->" +
        num(g_pre.canTreat));
    return g_pre.canTreat;
}
void* rec_WalkRoundObjectCtor(void* t, int32_t move,
                              const Vec3* pos, void* ent) {
    out("WalkRoundObjectCtor(" + tagPtr(t) + "," + num(move) +
        "," + (pos ? vnum(*pos) : std::string("null")) + "," +
        tagPtr(ent) + ")");
    return t;
}
int32_t rec_CanJump4(void* ped, void* ent, const Vec3* normal,
                     const Vec3* pos) {
    out("CanPedJumpObstacle4(" + tagPtr(ped) + "," + tagPtr(ent) +
        "," + (normal ? vnum(*normal) : std::string("null")) +
        "," + (pos ? vnum(*pos) : std::string("null")) + ")->" +
        num(g_pre.canJump));
    return g_pre.canJump;
}
void* rec_HitHeadCtor(void* t) {
    out("HitHeadCtor(" + tagPtr(t) + ")");
    return t;
}
void* rec_WalkRoundBuildingA(void* t, int32_t move, void* around,
                             const Vec3* a, const Vec3* pos,
                             const Vec3* normal, bool headOn) {
    out("WalkRoundBuildingAttemptA(" + tagPtr(t) + "," +
        num(move) + "," + tagPtr(around) + "," +
        (a ? vnum(*a) : std::string("null")) + "," +
        (pos ? vnum(*pos) : std::string("null")) + "," +
        (normal ? vnum(*normal) : std::string("null")) + "," +
        num(headOn ? 1 : 0) + ")");
    return t;
}
void* rec_WalkRoundBuildingB(void* t, int32_t move,
                             const Vec3* a, const Vec3* pos,
                             const Vec3* normal, bool headOn) {
    out("WalkRoundBuildingAttemptB(" + tagPtr(t) + "," +
        num(move) + "," + (a ? vnum(*a) : std::string("null")) +
        "," + (pos ? vnum(*pos) : std::string("null")) + "," +
        (normal ? vnum(*normal) : std::string("null")) + "," +
        num(headOn ? 1 : 0) + ")");
    return t;
}
void* rec_MoveBackJumpCtor(void* t) {
    out("MoveBackAndJumpCtor(" + tagPtr(t) + ")");
    return t;
}
int32_t rec_CanTargetPed(void* ped, void* target, bool b) {
    out("CanPedTargetPed(" + tagPtr(ped) + "," + tagPtr(target) +
        "," + num(b ? 1 : 0) + ")->" + num(g_pre.canTarget));
    return g_pre.canTarget;
}
int32_t rec_IsInPlayersGroup(void* ped) {
    out("IsInPlayersGroup(" + tagPtr(ped) + ")->" +
        num(g_pre.inPlayersGroup));
    return g_pre.inPlayersGroup;
}
void* rec_TestForClimb(void* ped, Vec3* pos, float* heading,
                       uint8_t* surface, bool b) {
    Fixture& F = g_fix[g_side];
    if (pos) *pos = Vec3{20.0f, 21.0f, g_pre.climbZ};
    if (heading) *heading = 1.5f;
    if (surface) *surface = 3;
    void* r = g_pre.climbEnt ? (void*)F.entB : nullptr;
    out("TestForClimb(" + tagPtr(ped) + "," + num(b ? 1 : 0) +
        ")->" + tagPtr(r) + " pos=" +
        (pos ? vnum(*pos) : std::string("null")) + " heading=" +
        (heading ? fnum(*heading) : std::string("null")) +
        " surface=" + (surface ? num(*surface) : "null"));
    return r;
}
void* rec_ClimbCtor(void* t, void* ent, const Vec3* pos,
                    float heading, uint8_t surface, int8_t mode,
                    bool b) {
    out("ClimbCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        (pos ? vnum(*pos) : std::string("null")) + "," +
        fnum(heading) + "," + num(surface) + "," + num(mode) +
        "," + num(b ? 1 : 0) + ")");
    return t;
}

// GunAimedAt sinks.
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
void* rec_ReactGunCtor(void* t, void* ped) {
    out("ReactToGunAimedAtCtor(" + tagPtr(t) + "," + tagPtr(ped) +
        ")");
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
int32_t rec_IsFriendly(void* intel, void* ped) {
    out("IsFriendlyWith(" + tagPtr(intel) + "," + tagPtr(ped) +
        ")->" + num(g_pre.friendly));
    return g_pre.friendly;
}

// PlayerCollision sinks.
void* rec_TaskSimpleCtor(void* t) {
    out("TaskSimpleCtor(" + tagPtr(t) + ")");
    return t;
}
int32_t rec_HitSide(void* other, void* ped) {
    out("ComputeEntityHitSide(" + tagPtr(other) + "," +
        tagPtr(ped) + ")->" + num(g_pre.hitSide));
    return g_pre.hitSide;
}
void* rec_FallAndGetUpIiCtor(void* t, int32_t a, int32_t b) {
    out("FallAndGetUpIiCtor(" + tagPtr(t) + "," + num(a) + "," +
        num(b) + ")");
    return t;
}
void* rec_HitResponseCtor(void* t, int32_t a) {
    out("HitResponseCtor(" + tagPtr(t) + "," + num(a) + ")");
    return t;
}

// KnockOffBike sinks.
void* rec_DieCtor(void* t, int32_t weapon, int32_t group,
                  int32_t anim, float a, float b, bool c, bool d,
                  int32_t e, bool f) {
    out("DieCtor(" + tagPtr(t) + "," + num(weapon) + "," +
        num(group) + "," + num(anim) + "," + fnum(a) + "," +
        fnum(b) + "," + num(c ? 1 : 0) + "," + num(d ? 1 : 0) +
        "," + num(e) + "," + num(f ? 1 : 0) + ")");
    return t;
}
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
    // Model layout event stack yang dibaca badan sendiri.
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
void* rec_FallAndGetUpCtor(void* t, int32_t anim, int32_t group,
                           int32_t a) {
    out("FallAndGetUpCtor(" + tagPtr(t) + "," + num(anim) + "," +
        num(group) + "," + num(a) + ")");
    return t;
}
void* rec_DraggedCtor(void* buf, void* v, void* dragging, bool b) {
    out("DraggedOutCarCtor(" + tagPtr(buf) + "," + tagPtr(v) +
        "," + tagPtr(dragging) + "," + num(b ? 1 : 0) + ")");
    return buf;
}
void* rec_EventGroupAdd(void* group, void* event, bool b) {
    out("EventGroupAdd(" + tagPtr(group) + "," + tagPtr(event) +
        "," + num(b ? 1 : 0) + ")->" + tagPtr(event));
    return event;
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
void* rec_SequenceCtor(void* t) {
    out("SequenceCtor(" + tagPtr(t) + ")");
    return t;
}
void rec_SeqAdd(void* seq, void* task) {
    out("SeqAdd(" + tagPtr(seq) + "," + tagPtr(task) + ")");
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
void* rec_EnterPassengerCtor(void* t, void* v, int32_t a, bool b) {
    out("EnterCarAsPassengerCtor(" + tagPtr(t) + "," + tagPtr(v) +
        "," + num(a) + "," + num(b ? 1 : 0) + ")");
    return t;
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


int32_t rec_GetWeaponSlot(void* ped, int32_t weapon) {
    int32_t r = weapon == 1 ? 1 : weapon == 5 ? 2 : 0;
    out("GetWeaponSlot(" + tagPtr(ped) + "," + num(weapon) + ")->" +
        num(r));
    return r;
}
int32_t rec_ComputeTaskCategory(void* task) {
    out("ComputeTaskCategory(" + tagPtr(task) + ")->7");
    return 7;
}
void* rec_GetTaskSecondary(void* tm, int32_t idx) {
    Fixture& F = g_fix[g_side];
    out("GetTaskSecondary(" + tagPtr(tm) + "," + num(idx) + ")->entC");
    return F.entC;
}
void* rec_GetActiveTask(void* tm) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.activeTaskOther ? (void*)F.taskA : nullptr;
    out("GetActiveTask(" + tagPtr(tm) + ")->" + tagPtr(r));
    return r;
}
void* rec_KnockOffAssign(void* dst, void* src) {
    wr<void*>(dst, 0x48, rd<void*>(src, 0x48));
    wr<uint8_t>(dst, 0x40, rd<uint8_t>(src, 0x40));
    wr<uint8_t>(dst, 0x41, rd<uint8_t>(src, 0x41));
    wr<uint8_t>(dst, 0x42, rd<uint8_t>(src, 0x42));
    wr<int32_t>(dst, 0x30, rd<int32_t>(src, 0x30));
    wr<void*>(dst, 0x38, rd<void*>(src, 0x38));
    out("KnockOffAssign(" + tagPtr(dst) + "," + tagPtr(src) + ")");
    return dst;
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
    F.taskVtable[5] =
        reinterpret_cast<void*>(&rec_TaskType); // +0x28
    wr<void*>(F.handler, 0x00, F.ped);
    wr<void*>(F.handler, 0x40, F.sentinel);
    wr<void*>(F.handler, 0x50, F.sentinel);
    wr<void*>(F.handler, 0x58, F.sentinel);
    wr<void*>(F.event, 0x00, F.eventVtable);
    wr<void*>(F.sentinel, 0x00, F.taskVtable);
    wr<void*>(F.taskA, 0x00, F.taskVtable);
    wr<void*>(F.taskB, 0x00, F.taskVtable);
    wr<void*>(F.ped, 0x538, F.intel);
    wr<void*>(F.driver, 0x538, F.intel);
    wr<void*>(F.ped, 0x540, F.entA);
    wr<float>(F.vehicle, 0xB4, 12.5f);
    // PosOf membaca mat+0x30 bila m_pMat (+0x18) ada;
    // ForwardOf membaca mat+0x10.
    wr<void*>(F.vehicle, 0x18, F.mat);
    wr<float>(F.mat, 0x30, 1.0f);
    wr<float>(F.mat, 0x34, 2.0f);
    wr<float>(F.mat, 0x38, 3.0f);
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
    wr<float>(F.matC, 0x00, 1.0f);
    wr<float>(F.matC, 0x10, 0.0f);
    wr<float>(F.matC, 0x14, 1.0f);
    wr<float>(F.matC, 0x18, 0.0f);
    wr<void*>(F.ped, 0x728, F.fallA);
    wr<void*>(F.driver, 0x728, F.fallB);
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
    F.vehCollMaxImpulse = 2.5f;
    F.vehCollDamageSpeed = 0.25f;
    F.pedBrushKnockdown = 1.5f;
    F.buildingNormalZ = 0.5f;
    F.gangClimbing = 1;
    F.climbMinStretch = 1.0f;
    F.timerMs = 123456;
}
void seedBase(int side) { resetState(side); }

void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state resp=" + tagPtr(rd<void*>(F.handler, 0x40)) +
        " say=" + tagPtr(rd<void*>(F.handler, 0x50)) +
        " partial=" + tagPtr(rd<void*>(F.handler, 0x58)) +
        " flags=" + hexnum(rd<uint32_t>(F.ped, 0x584)) +
        " flags2=" + hexnum(rd<uint32_t>(F.ped, 0x588)) +
        " coll=" + hexnum(rd<uint32_t>(F.ped, 0x28)));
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

constexpr uint32_t kM_veh = 1u << 0;
constexpr uint32_t kM_build = 1u << 1;
constexpr uint32_t kM_gun = 1u << 2;
constexpr uint32_t kM_player = 1u << 3;
constexpr uint32_t kM_knock = 1u << 4;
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
     reinterpret_cast<void*>(&rec_IsPlayer), kM_veh | kM_gun},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_build | kM_knock},
    {"_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     nullptr, reinterpret_cast<void*>(&rec_LookAt),
     kM_veh | kM_build | kM_player},
    {"_ZN10CPlayerPed14AnnoyPlayerPedEb", nullptr,
     reinterpret_cast<void*>(&rec_Annoy), kM_veh | kM_player},
    {"_ZN5CTask10IsGoToTaskEPKS_", nullptr,
     reinterpret_cast<void*>(&rec_IsGoTo), kM_veh | kM_build},
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_GetPedsGroup),
     kM_veh | kM_knock},
    // VehicleCollision
    {"_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle",
     nullptr, reinterpret_cast<void*>(&rec_EvasiveDir), kM_veh},
    {"_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector",
     "_ZN23CTaskComplexEvasiveStepC2EP7CEntityRK7CVector",
     reinterpret_cast<void*>(&rec_EvasiveStepCtor), kM_veh},
    {"_ZN25CTaskComplexHitPedWithCarC1EP8CVehiclef",
     "_ZN25CTaskComplexHitPedWithCarC2EP8CVehiclef",
     reinterpret_cast<void*>(&rec_HitPedWithCarCtor), kM_veh},
    {"_ZN16CTaskComplexJumpC1Ei", "_ZN16CTaskComplexJumpC2Ei",
     reinterpret_cast<void*>(&rec_JumpCtor), kM_veh | kM_build},
    {"_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity",
     nullptr, reinterpret_cast<void*>(&rec_CanJump2), kM_veh},
    {"_ZN16CPedIntelligence20IsPedGoingForCarDoorEv", nullptr,
     reinterpret_cast<void*>(&rec_GoingDoor), kM_veh},
    {"_ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi",
     "_ZN24CTaskComplexWalkRoundCarC2EiRK7CVectorPK8CVehiclebi",
     reinterpret_cast<void*>(&rec_WalkRoundCarCtor), kM_veh},
    {"_ZN20CTaskSimpleShakeFistC1Ev",
     "_ZN20CTaskSimpleShakeFistC2Ev",
     reinterpret_cast<void*>(&rec_ShakeFistCtor), kM_veh},
    // BuildingCollision
    {"_ZNK16CPedIntelligence14FindTaskByTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_FindTaskByType), kM_build},
    {"_ZNK23CEventBuildingCollision17IsHeadOnCollisionERK4CPed",
     nullptr, reinterpret_cast<void*>(&rec_IsHeadOn), kM_build},
    {"_ZN23CEventBuildingCollision24CanTreatBuildingAsObjectERK9CBuilding",
     nullptr, reinterpret_cast<void*>(&rec_CanTreat), kM_build},
    {"_ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity",
     "_ZN27CTaskComplexWalkRoundObjectC2EiRK7CVectorP7CEntity",
     reinterpret_cast<void*>(&rec_WalkRoundObjectCtor), kM_build},
    {"_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_",
     nullptr, reinterpret_cast<void*>(&rec_CanJump4), kM_build},
    {"_ZN18CTaskSimpleHitHeadC1Ev", "_ZN18CTaskSimpleHitHeadC2Ev",
     reinterpret_cast<void*>(&rec_HitHeadCtor), kM_build},
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiP7CEntityRK7CVectorS4_S4_b",
     "_ZN36CTaskComplexWalkRoundBuildingAttemptC2EiP7CEntityRK7CVectorS4_S4_b",
     reinterpret_cast<void*>(&rec_WalkRoundBuildingA), kM_build},
    {"_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiRK7CVectorS2_S2_b",
     "_ZN36CTaskComplexWalkRoundBuildingAttemptC2EiRK7CVectorS2_S2_b",
     reinterpret_cast<void*>(&rec_WalkRoundBuildingB), kM_build},
    {"_ZN27CTaskComplexMoveBackAndJumpC1Ev",
     "_ZN27CTaskComplexMoveBackAndJumpC2Ev",
     reinterpret_cast<void*>(&rec_MoveBackJumpCtor), kM_build},
    {"_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b",
     nullptr, reinterpret_cast<void*>(&rec_CanTargetPed), kM_build},
    {"_ZN10CPedGroups16IsInPlayersGroupEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsInPlayersGroup), kM_build},
    {"_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb",
     nullptr, reinterpret_cast<void*>(&rec_TestForClimb), kM_build},
    {"_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab",
     "_ZN16CTaskSimpleClimbC2EP7CEntityRK7CVectorfhab",
     reinterpret_cast<void*>(&rec_ClimbCtor), kM_build},
    {"_ZN16IKChainManager_c9IsLookingEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsLooking), kM_build},
    // GunAimedAt
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_SmartFleeCtor), kM_gun},
    {"_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif",
     "_ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_FleeCtor), kM_gun},
    {"_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif",
     "_ZN24CTaskComplexFleeAnyMeansC2EP7CEntitybfiiifif",
     reinterpret_cast<void*>(&rec_FleeAnyCtor), kM_gun},
    {"_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     "_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji",
     reinterpret_cast<void*>(&rec_KillCtor), kM_gun},
    {"_ZN24CTaskComplexKillCriminalC1EP4CPedb",
     "_ZN24CTaskComplexKillCriminalC2EP4CPedb",
     reinterpret_cast<void*>(&rec_KillCriminalCtor), kM_gun},
    {"_ZN15CTaskSimpleDuckC1Ehts", "_ZN15CTaskSimpleDuckC2Ehts",
     reinterpret_cast<void*>(&rec_DuckCtor), kM_gun},
    {"_ZNK16CPedIntelligence11GetTaskDuckEb", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskDuck), kM_gun},
    {"_ZNK7CWeapon11IsTypeMeleeEv", nullptr,
     reinterpret_cast<void*>(&rec_IsTypeMelee), kM_gun},
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb",
     nullptr, reinterpret_cast<void*>(&rec_AttractorC1), kM_gun},
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb",
     nullptr, reinterpret_cast<void*>(&rec_AttractorC2), kM_gun},
    {"_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb",
     "_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfiPKcb",
     reinterpret_cast<void*>(&rec_RunAnimCtor), kM_gun},
    {"_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb",
     "_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffiiPKcb",
     reinterpret_cast<void*>(&rec_RunTimedAnimCtor), kM_gun},
    {"_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed",
     "_ZN29CTaskComplexReactToGunAimedAtC2EP4CPed",
     reinterpret_cast<void*>(&rec_ReactGunCtor), kM_gun},
    {"_ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed",
     "_ZN32CTaskComplexKillPedOnFootStealthC2EP4CPed",
     reinterpret_cast<void*>(&rec_StealthCtor), kM_gun},
    {"_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif",
     "_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif",
     reinterpret_cast<void*>(&rec_DriveMissionCtor), kM_gun},
    {"_ZNK8CVehicle8IsDriverEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsDriver), kM_gun},
    {"_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsFriendly), kM_gun},
    // PlayerCollisionWithPed
    {"_ZN11CTaskSimpleC2Ev", "_ZN11CTaskSimpleC1Ev",
     reinterpret_cast<void*>(&rec_TaskSimpleCtor), kM_player},
    {"_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity",
     nullptr, reinterpret_cast<void*>(&rec_HitSide), kM_player},
    {"_ZN24CTaskComplexFallAndGetUpC1Eii",
     "_ZN24CTaskComplexFallAndGetUpC2Eii",
     reinterpret_cast<void*>(&rec_FallAndGetUpIiCtor), kM_player},
    {"_ZN23CTaskComplexHitResponseC1Ei",
     "_ZN23CTaskComplexHitResponseC2Ei",
     reinterpret_cast<void*>(&rec_HitResponseCtor), kM_player},
    // KnockOffBike
    {"_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     "_ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     reinterpret_cast<void*>(&rec_DieCtor), kM_knock},
    {"_ZN18CEventKnockOffBikeC1Ev", "_ZN18CEventKnockOffBikeC2Ev",
     reinterpret_cast<void*>(&rec_KnockOffDefaultCtor), kM_knock},
    {"_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
     "_ZN18CEventKnockOffBikeC2EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
     reinterpret_cast<void*>(&rec_KnockOffFullCtor), kM_knock},
    {"_ZN18CEventKnockOffBikeD1Ev", "_ZN18CEventKnockOffBikeD2Ev",
     reinterpret_cast<void*>(&rec_KnockOffDtor), kM_knock},
    {"_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_SetSafePos), kM_knock},
    {"_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_SetOutCar), kM_knock},
    {"_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_CalcForces), kM_knock},
    {"_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi",
     "_ZN24CTaskComplexFallAndGetUpC2E11AnimationId12AssocGroupIdi",
     reinterpret_cast<void*>(&rec_FallAndGetUpCtor), kM_knock},
    {"_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb",
     "_ZN19CEventDraggedOutCarC2EPK8CVehiclePK4CPedb",
     reinterpret_cast<void*>(&rec_DraggedCtor), kM_knock},
    {"_ZN11CEventGroup3AddER6CEventb", nullptr,
     reinterpret_cast<void*>(&rec_EventGroupAdd), kM_knock},
    {"_ZN19CEventDraggedOutCarD1Ev", "_ZN19CEventDraggedOutCarD2Ev",
     reinterpret_cast<void*>(&rec_DraggedDtor), kM_knock},
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_InterestingAdd), kM_knock},
    {"_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
     "_ZN12CEventDamageC2EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
     reinterpret_cast<void*>(&rec_DamageCtor), kM_knock},
    {"_ZN12CEventDamageD1Ev", "_ZN12CEventDamageD2Ev",
     reinterpret_cast<void*>(&rec_DamageDtor), kM_knock},
    {"_ZNK12CEventDamage10AffectsPedEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_AffectsPed), kM_knock},
    {"_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb",
     "_ZN28CPedDamageResponseCalculatorC2EPK7CEntityf11eWeaponType14ePedPieceTypesb",
     reinterpret_cast<void*>(&rec_CalcCtor), kM_knock},
    {"_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
     nullptr, reinterpret_cast<void*>(&rec_CalcCompute), kM_knock},
    {"_ZN28CPedDamageResponseCalculatorD1Ev",
     "_ZN28CPedDamageResponseCalculatorD2Ev",
     reinterpret_cast<void*>(&rec_CalcDtor), kM_knock},
    {"_ZN24CTaskComplexInAirAndLandC1Ebb",
     "_ZN24CTaskComplexInAirAndLandC2Ebb",
     reinterpret_cast<void*>(&rec_InAirCtor), kM_knock},
    {"_ZN20CTaskComplexSequenceC1Ev", "_ZN20CTaskComplexSequenceC2Ev",
     reinterpret_cast<void*>(&rec_SequenceCtor), kM_knock},
    {"_ZN20CTaskComplexSequence7AddTaskEP5CTask", nullptr,
     reinterpret_cast<void*>(&rec_SeqAdd), kM_knock},
    {"_ZNK19CPedGroupMembership8IsLeaderEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsLeader), kM_knock},
    {"_ZNK19CPedGroupMembership9GetLeaderEv", nullptr,
     reinterpret_cast<void*>(&rec_GetLeader), kM_knock},
    {"_ZNK11CEventGroup14GetEventOfTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_GetEventOfType), kM_knock},
    {"_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib",
     "_ZN31CTaskComplexEnterCarAsPassengerC2EP8CVehicleib",
     reinterpret_cast<void*>(&rec_EnterPassengerCtor), kM_knock},
    {"_ZN6CEventnwEm", nullptr,
     reinterpret_cast<void*>(&rec_EventNew), kM_knock},
    {"_ZN22CEventEditableResponseC2Ev",
     "_ZN22CEventEditableResponseC1Ev",
     reinterpret_cast<void*>(&rec_EditableCtor), kM_knock},
    {"_ZN16CEventGroupEventC1EP4CPedP6CEvent",
     "_ZN16CEventGroupEventC2EP4CPedP6CEvent",
     reinterpret_cast<void*>(&rec_GroupEventCtor), kM_knock},
    {"_ZN21CPedGroupIntelligence8AddEventER6CEvent", nullptr,
     reinterpret_cast<void*>(&rec_GroupIntelAdd), kM_knock},
    {"_ZN16CEventGroupEventD1Ev", "_ZN16CEventGroupEventD2Ev",
     reinterpret_cast<void*>(&rec_GroupEventDtor), kM_knock},
    {"_ZN4CPed13GetWeaponSlotE11eWeaponType", nullptr,
     reinterpret_cast<void*>(&rec_GetWeaponSlot), kM_veh},
    {"_ZN15CTaskCategories19ComputeTaskCategoryEPK5CTask", nullptr,
     reinterpret_cast<void*>(&rec_ComputeTaskCategory), kM_build},
    {"_ZNK12CTaskManager16GetTaskSecondaryEi", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskSecondary), kM_build},
    {"_ZNK12CTaskManager13GetActiveTaskEv", nullptr,
     reinterpret_cast<void*>(&rec_GetActiveTask), kM_player},
    {"_ZN18CEventKnockOffBikeaSERKS_", nullptr,
     reinterpret_cast<void*>(&rec_KnockOffAssign), kM_knock},
};

using RespFn = void (*)(void*, void*, void*, void*);
struct Fns {
    RespFn resp[5][2];
};
const char* const kClaimNames[5] = {
    "_ZN13CEventHandler31ComputeVehicleCollisionResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler32ComputeBuildingCollisionResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler25ComputeGunAimedAtResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler37ComputePlayerCollisionWithPedResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler27ComputeKnockOffBikeResponseEP6CEventP5CTaskS3_",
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
                    (std::string("w95 slot GOT ") +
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
             kM_veh | kM_build | kM_player},
            {"_ZN22CEventVehicleCollision20ms_fMaxPlayerImpulseE",
             nullptr, (void*)&F.vehCollMaxImpulse, kM_veh},
            {"_ZN22CEventVehicleCollision24ms_fDamageThresholdSpeedE",
             nullptr, (void*)&F.vehCollDamageSpeed, kM_veh},
            {"_ZN25CEventPedCollisionWithPed21ms_fPedBrushKnockdownE",
             nullptr, (void*)&F.pedBrushKnockdown, kM_player},
            {"_ZN34CBuildingPotentialCollisionScanner20ms_fNormalZThresholdE",
             nullptr, (void*)&F.buildingNormalZ, kM_build},
            {"_ZN24CTaskComplexGangFollower15ms_nUseClimbingE",
             nullptr, (void*)&F.gangClimbing, kM_build},
            {"_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE",
             nullptr, (void*)&F.climbMinStretch, kM_build},
            {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE",
             nullptr, (void*)&F.smartDist, kM_gun},
            {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE",
             nullptr, (void*)&F.smartTime, kM_gun},
            {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.smartPeriod, kM_gun},
            {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.smartThr, kM_gun},
            {"_ZN22CTaskComplexFleeEntity16ms_fSafeDistanceE",
             nullptr, (void*)&F.fleeDist, kM_gun},
            {"_ZN22CTaskComplexFleeEntity12ms_iFleeTimeE", nullptr,
             (void*)&F.fleeTime, kM_gun},
            {"_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.fleePeriod, kM_gun},
            {"_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.fleeThr, kM_gun},
            {"_ZN24CTaskComplexFleeAnyMeans13ms_iShootTimeE",
             nullptr, (void*)&F.fleeAnyShoot, kM_gun},
            {"_ZN24CTaskComplexFleeAnyMeans20ms_iShootRecoverTimeE",
             nullptr, (void*)&F.fleeAnyRecover, kM_gun},
            {"_ZN24CTaskComplexFleeAnyMeans16ms_fStealCarDistE",
             nullptr, (void*)&F.fleeAnySteal, kM_gun},
            {"_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun",
             nullptr, (void*)F.vtblRun, kM_gun},
            {"_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint",
             nullptr, (void*)F.vtblSprint, kM_gun},
            {"_ZTV36CTaskComplexCarDriveMissionFleeScene", nullptr,
             (void*)F.vtblFleeScene, kM_gun},
            {"_ZTV18CTaskSimpleHandsUp", nullptr,
             (void*)F.vtblHandsUp, kM_gun},
            {"_ZTV16CTaskSimpleCower", nullptr, (void*)F.vtblCower,
             kM_gun},
            {"_ZTV14CTaskSimpleSay", nullptr, (void*)F.vtblSay,
             kM_player},
            {"g_InterestingEvents", "_Z19g_InterestingEvents",
             (void*)F.interesting, kM_knock},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_veh | kM_knock},
            {"_ZTV29CEventLeaderExitedCarAsDriver", nullptr,
             (void*)F.vtblLeaderExited, kM_knock},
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
                    (std::string("w95 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w95 GOT patch sink+global events-compute");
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

} // namespace wave95

// ------------------------------------------------------------- cases
DT_TEST(wave95, w95_ev_vehcoll,
        "_ZN13CEventHandler31ComputeVehicleCollisionResponseEP6CEventP5CTaskS3_") {
    using namespace wave95;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_veh)) return;
    script(c,
           {"state resp=sentinel", "state resp=arena0",
            "ComputeEvasiveStepMoveDir(ped,vehicle)->"
            "(0.500000,-0.250000,0.000000)",
            "EvasiveStepCtor(arena0,vehicle,"
            "(0.500000,-0.250000,0.000000))",
            "HitPedWithCarCtor(arena0,vehicle,9.000000)",
            "HitPedWithCarCtor(arena0,vehicle,2.500000)",
            "HitPedWithCarCtor(arena0,vehicle,1.500000)",
            "IsPlayer(ped)->0", "IsPlayer(ped)->1",
            "flags2=0x923", "flags2=0x8000923",
            "GetTaskType(arena0)->0", "NewTask(48)->arena0",
            "NewTask(56)->arena0"},
           {"WalkRoundCarCtor", "BadVirtual"},
           "w95 vehcoll guard+force+fast clamp", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<float>(F.event, 0x14, 9.0f);
                   wr<uint32_t>(F.ped, 0x588, 0x08000923u);
               };
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint8_t>(F.event, 0x10, 1);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<float>(F.vehicle, 0x68, 1.0f);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayerPed = 1;
               wr<float>(F.vehicle, 0x68, 1.0f);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayerPed = 1;
               wr<float>(F.event, 0x14, 1.5f);
               wr<float>(F.vehicle, 0x68, 0.5f);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
           });
    script(c,
           {"JumpCtor(arena0,0)",
            "CanPedJumpObstacle2(ped,vehicle)->1",
            "CanPedJumpObstacle2(ped,vehicle)->0",
            "WalkRoundCarCtor(arena0,6,"
            "(11.000000,12.000000,13.000000),vehicle,1,2)",
            "WalkRoundCarCtor(arena0,3,"
            "(11.000000,12.000000,13.000000),vehicle,0,2)",
            "NewTask(112)->arena0", "NewTask(32)->arena0",
            "GetTaskType(arena0)->0",
            "GetTaskType(sentinel)->0",
            "GetPedsGroup(ped)->null", "GetPedsGroup(ped)->grp",
            "IsPedGoingForCarDoor(intel)->1",
            "IsPedGoingForCarDoor(intel)->0",
            "IsGoToTask(taskB)->1", "IsGoToTask(taskB)->0",
            "HitPedWithCarCtor(arena0,vehicle,9.000000)",
            "state resp=sentinel", "state resp=arena0"},
           {"EvasiveStepCtor", "BadVirtual"},
           "w95 vehcoll goto jump+walkround+fallthrough",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<float>(F.event, 0x14, 9.0f);
                   wr<float>(F.vehicle, 0x68, 0.1f);
                   wr<int8_t>(F.event, 0x38, 3);
                   wr<int8_t>(F.event, 0x39, 2);
                   wr<float>(F.taskB, 0x14, 11.0f);
                   wr<float>(F.taskB, 0x18, 12.0f);
                   wr<float>(F.taskB, 0x1C, 13.0f);
               };
               resetState(side);
               seedOk();
               g_pre.goTo = 1;
               g_pre.canJump = 1;
               wr<void*>(F.ped, 0x6D8, F.vehicle);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.goTo = 1;
               g_pre.canJump = 1;
               wr<void*>(F.ped, 0x6D8, F.entB);
               g_pre.goingDoor = 1;
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.goTo = 1;
               g_pre.group = 1;
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               // Player dengan primary task tetap masuk go-to.
               resetState(side);
               seedOk();
               g_pre.isPlayerPed = 1;
               g_pre.goTo = 1;
               wr<void*>(F.intel, 0x20, F.entC);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<float>(F.vehicle, 0x68, 0.0f);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
           });
    script(c,
           {"LookAt(ik,CompVehicleCollResp,ped,vehicle,800,-1,"
            "null,1,0.250000,500,3,0)",
            "LookAt(ik,CompVehicleCollResp,ped,vehicle,1300,-1,"
            "null,1,0.250000,500,3,0)",
            "AnnoyPlayerPed(ped,0)", "ShakeFistCtor(arena0)",
            "GetWeaponSlot(ped,1)->1", "GetWeaponSlot(ped,5)->2",
            "GetWeaponSlot(ped,7)->0", "GetTaskType(sentinel)->0",
            "partial=arena0", "partial=sentinel",
            "HitPedWithCarCtor(arena0,vehicle,9.000000)",
            "state resp=sentinel", "state resp=arena0"},
           {"WalkRoundCarCtor", "BadVirtual"},
           "w95 vehcoll player annoy+shake+inair", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<float>(F.event, 0x14, 9.0f);
                   wr<float>(F.vehicle, 0x68, 0.1f);
                   g_pre.isPlayerPed = 1;
               };
               resetState(side);
               seedOk();
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.vehicle, 0x5A0, F.driver);
               wr<int8_t>(F.ped, 0x8DC, 0);
               wr<int32_t>(F.ped, 0x730, 1);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.vehicle, 0x5A0, F.driver);
               wr<int32_t>(F.ped, 0x730, 5);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.vehicle, 0x5A0, F.driver);
               wr<int32_t>(F.ped, 0x730, 7);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint32_t>(F.ped, 0x584, 1u << 9);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint32_t>(F.ped, 0x584, 1u << 9);
               wr<float>(F.vehicle, 0x68, 0.0f);
               f.resp[0][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
           });
}

DT_TEST(wave95, w95_ev_buildcoll,
        "_ZN13CEventHandler32ComputeBuildingCollisionResponseEP6CEventP5CTaskS3_") {
    using namespace wave95;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_build)) return;
    script(c,
           {"state resp=sentinel", "state resp=arena0",
            "FindTaskByType(intel,1000)->null",
            "FindTaskByType(intel,907)->null",
            "FindTaskByType(intel,718)->null",
            "ComputeTaskCategory(taskA)->7",
            "GetTaskType(taskA)->273", "rand()->0",
            "state resp=null",
            "IsHeadOnCollision(event,ped)->0",
            "CanTreatBuildingAsObject(entB)->1",
            "CanTreatBuildingAsObject(entB)->0",
            "WalkRoundObjectCtor(arena0,3,"
            "(11.000000,12.000000,13.000000),entB)",
            "IsGoToTask(taskB)->1", "IsGoToTask(taskB)->0",
            "NewTask(104)->arena0"},
           {"HitHeadCtor", "BadVirtual"},
           "w95 buildcoll guard+treat+standing", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.entB);
                   wr<int16_t>(F.event, 0x10, 3);
                   wr<float>(F.event, 0x20, 0.0f);
                   wr<float>(F.event, 0x24, 1.0f);
                   wr<float>(F.event, 0x28, 0.0f);
                   wr<float>(F.event, 0x2C, 21.0f);
                   wr<float>(F.event, 0x30, 22.0f);
                   wr<float>(F.event, 0x34, 23.0f);
                   wr<float>(F.taskB, 0x14, 11.0f);
                   wr<float>(F.taskB, 0x18, 12.0f);
                   wr<float>(F.taskB, 0x1C, 13.0f);
               };
               resetState(side);
               seedOk();
               f.resp[1][side](F.handler, F.event, nullptr, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x10, 1);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.canTreat = 1;
               g_pre.goTo = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.canTreat = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint32_t>(F.ped, 0x584, 1u);
               wr<float>(F.event, 0x28, 0.75f);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
           });
    script(c,
           {"HitHeadCtor(arena0)",
            "WalkRoundBuildingAttemptA(arena0,3,driver,"
            "(0.000000,0.000000,0.000000),"
            "(21.000000,22.000000,23.000000),"
            "(0.000000,1.000000,0.000000),0)",
            "WalkRoundBuildingAttemptA(arena0,3,entA,"
            "(0.000000,0.000000,0.000000),"
            "(21.000000,22.000000,23.000000),"
            "(0.000000,1.000000,0.000000),0)",
            "WalkRoundBuildingAttemptB(arena0,3,"
            "(11.000000,12.000000,13.000000),"
            "(21.000000,22.000000,23.000000),"
            "(0.000000,1.000000,0.000000),1)",
            "MoveBackAndJumpCtor(arena0)", "JumpCtor(arena0,0)",
            "rand()->1", "rand()->0", "rand()->1000",
            "FindTaskByType(intel,907)->taskSeek",
            "ComputeTaskCategory(taskA)->7",
            "NewTask(104)->arena0", "NewTask(32)->arena0",
            "NewTask(24)->arena0",
            "CanPedTargetPed(ped,driver,1)->1",
            "CanPedTargetPed(ped,driver,1)->0",
            "FindTaskByType(intel,1000)->taskKill",
            "state resp=sentinel", "state resp=arena0"},
           {"ClimbCtor", "BadVirtual"},
           "w95 buildcoll headon+rand+jump+killtarget",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.entB);
                   wr<int16_t>(F.event, 0x10, 3);
                   wr<float>(F.event, 0x24, 1.0f);
                   wr<float>(F.event, 0x2C, 21.0f);
                   wr<float>(F.event, 0x30, 22.0f);
                   wr<float>(F.event, 0x34, 23.0f);
                   wr<float>(F.taskB, 0x14, 11.0f);
                   wr<float>(F.taskB, 0x18, 12.0f);
                   wr<float>(F.taskB, 0x1C, 13.0f);
                   wr<void*>(F.taskKill, 0x18, F.driver);
                   wr<void*>(F.taskSeek, 0x18, F.entA);
               };
               resetState(side);
               seedOk();
               g_pre.headOn = 1;
               wr<int16_t>(F.event, 0x10, 5);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.findKill = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.findSeek = 1;
               g_pre.goTo = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.headOn = 1;
               g_pre.goTo = 1;
               g_pre.randVal = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.headOn = 1;
               g_pre.goTo = 1;
               g_pre.randVal = 1000;
               g_pre.canJump = 1;
               wr<int16_t>(F.event, 0x10, 5);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.headOn = 1;
               g_pre.goTo = 1;
               wr<int16_t>(F.event, 0x10, 2);
               g_pre.randVal = 1000;
               g_pre.canJump = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.headOn = 1;
               g_pre.goTo = 1;
               g_pre.findKill = 1;
               wr<void*>(F.taskKill, 0x18, nullptr);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.headOn = 1;
               g_pre.goTo = 1;
               g_pre.findKill = 1;
               g_pre.canTarget = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.headOn = 1;
               g_pre.goTo = 1;
               g_pre.findKill = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
           });
    script(c,
           {"ClimbCtor(arena0,entB,"
            "(20.000000,21.000000,9.500000),1.500000,3,3,1)",
            "ClimbCtor(arena0,entB,"
            "(20.000000,21.000000,11.000000),1.500000,3,0,1)",
            "TestForClimb(ped,1)->entB",
            "TestForClimb(ped,1)->null",
            "IsInPlayersGroup(ped)->1",
            "IsInPlayersGroup(ped)->0",
            "IsLooking(ik,ped)->0", "IsLooking(ik,ped)->1",
            "LookAt(ik,CompBldgCollResp,ped,driver,3000,5,"
            "null,1,0.250000,500,3,0)",
            "WalkRoundBuildingAttemptA(arena0,3,driver,"
            "(0.000000,0.000000,0.000000),"
            "(21.000000,22.000000,23.000000),"
            "(0.000000,1.000000,0.000000),1)",
            "WalkRoundBuildingAttemptB(arena0,3,"
            "(11.000000,12.000000,13.000000),"
            "(21.000000,22.000000,23.000000),"
            "(0.000000,1.000000,0.000000),1)",
            "GetTaskSecondary(intel+0x8,2)->entC",
            "rand()->1000", "NewTask(72)->arena0",
            "NewTask(104)->arena0",
            "state resp=sentinel", "state resp=arena0"},
           {"HitHeadCtor", "BadVirtual"},
           "w95 buildcoll seek+climb+look+enterwait",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.entB);
                   wr<int16_t>(F.event, 0x10, 3);
                   wr<float>(F.event, 0x24, 1.0f);
                   wr<float>(F.event, 0x2C, 21.0f);
                   wr<float>(F.event, 0x30, 22.0f);
                   wr<float>(F.event, 0x34, 23.0f);
                   wr<float>(F.taskB, 0x14, 11.0f);
                   wr<float>(F.taskB, 0x18, 12.0f);
                   wr<float>(F.taskB, 0x1C, 13.0f);
                   wr<void*>(F.taskSeek, 0x18, F.driver);
                   wr<uint8_t>(F.driver, 0x5A, 3);
                   g_pre.randVal = 1000;
                   g_pre.headOn = 1;
                   g_pre.goTo = 1;
                   g_pre.findSeek = 1;
               };
               resetState(side);
               seedOk();
               g_pre.inPlayersGroup = 1;
               g_pre.climbEnt = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.inPlayersGroup = 1;
               g_pre.climbEnt = 1;
               g_pre.climbZ = 11.0f;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.inPlayersGroup = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isLooking = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               F.gangClimbing = 0;
               g_pre.inPlayersGroup = 1;
               g_pre.climbEnt = 1;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               // enterWait: target = driver kendaraan di +0x18.
               resetState(side);
               seedOk();
               g_pre.findSeek = 0;
               g_pre.findWait = 1;
               wr<void*>(F.taskWait, 0x18, F.vehicle);
               wr<void*>(F.vehicle, 0x5A0, F.driver);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.findSeek = 0;
               g_pre.findWait = 1;
               wr<void*>(F.taskWait, 0x18, F.vehicle);
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.findSeek = 0;
               f.resp[1][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
           });
}

DT_TEST(wave95, w95_ev_gunaimed,
        "_ZN13CEventHandler25ComputeGunAimedAtResponseEP6CEventP5CTaskS3_") {
    using namespace wave95;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_gun)) return;
    script(c,
           {"state resp=sentinel", "state resp=null",
            "state resp=arena0",
            "GetTaskType(taskA)->911", "GetTaskType(taskA)->910",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "AttractorCtorC1(arena0,0)", "AttractorCtorC2(arena0,0)",
            "arena0fields vtbl=vtblRun+16 f10=0 f14=0 f18=6",
            "arena0fields vtbl=vtblSprint+16 f10=0 f14=0 f18=7",
            "RunAnimCtor(arena0,0,143,4.000000,412,Cower,0)",
            "arena0fields vtbl=vtblCower+16",
            "RunTimedAnimCtor(arena0,0,142,4.000000,-4.000000,"
            "5000,413,HandsUp,0)",
            "arena0fields vtbl=vtblHandsUp+16",
            "GetTaskDuck(intel,1)->entC",
            "GetTaskDuck(intel,1)->null",
            "DuckCtor(arena0,0,3000,-1)",
            "DuckCtor(arena0,0,65535,-1)",
            "ReactToGunAimedAtCtor(arena0,driver)",
            "StealthKillCtor(arena0,driver)",
            "KillCriminalCtor(arena0,driver,0)",
            "NewTask(32)->arena0", "NewTask(48)->arena0",
            "NewTask(64)->arena0", "NewTask(80)->arena0",
            "NewTask(56)->arena0", "NewTask(96)->arena0"},
           {"KillPedOnFootCtor", "BadVirtual"},
           "w95 gun guard+fleetask+dispatch dasar", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int8_t>(F.ped, 0x8DC, 0);
                   wr<int8_t>(F.driver, 0x8DC, 1);
               };
               resetState(side);
               seedOk();
               g_pre.isPlayerPed = 1;
               wr<int16_t>(F.event, 0x0E, 0x258);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.activeType = 0x38F;
               wr<int16_t>(F.event, 0x0E, 0x258);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.activeType = 0x38E;
               wr<int16_t>(F.event, 0x0E, 0x258);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               const int16_t types[] = {200,   0x123, 0x102, 0x105,
                                        0x106, 0x19C, 0x19D, 0x1AB,
                                        0x258, 0x404, 0x451};
               for (int16_t t : types) {
                   resetState(side);
                   seedOk();
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[2][side](F.handler, F.event, F.taskA,
                                   F.taskB);
                   dumpState();
                   if (t == 0x105 || t == 0x106 || t == 0x19C ||
                       t == 0x19D)
                       dumpArena(0);
               }
               resetState(side);
               seedOk();
               g_pre.duck = 1;
               wr<int16_t>(F.event, 0x0E, 0x19F);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x19F);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
           });
    script(c,
           {"KillPedOnFootCtor(arena0,driver,-1,0,0,0,1)",
            "FleeCtor(arena0,driver,0,44.500000,3333,444,"
            "1.250000)",
            "FleeAnyCtor(arena0,driver,1,61.500000,4321,111,222,"
            "3.500000,777,2.250000)",
            "DriveMissionCtor(arena0,vehicle,null,1,2,40.000000)",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "arena0fields vtbl=vtblFleeScene+16",
            "IsDriver(vehicle,ped)->1", "IsDriver(vehicle,ped)->0",
            "IsTypeMelee(ped+0x730)->1",
            "IsTypeMelee(driver+0x750)->0",
            "IsPlayer(driver)->1", "IsPlayer(driver)->0",
            "IsFriendlyWith(intel,driver)->0",
            "IsFriendlyWith(intel,driver)->1",
            "state resp=null", "state resp=arena0"},
           {"DuckCtor", "BadVirtual"},
           "w95 gun kill+flee+drive+override", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int8_t>(F.ped, 0x8DC, 0);
                   wr<int8_t>(F.driver, 0x8DC, 1);
               };
               resetState(side);
               seedOk();
               wr<uint8_t>(F.ped, 0x548, 2);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x39E);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isDriver = 1;
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<uint8_t>(F.ped, 0x591, 0x08);
               wr<int32_t>(F.driver, 0x720, 6);
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x38D);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint8_t>(F.ped, 0x591, 0x08);
               wr<int32_t>(F.driver, 0x720, 6);
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               // Override: aggressor player + tidak friendly.
               resetState(side);
               seedOk();
               g_pre.isPlayerOther = 1;
               wr<uint8_t>(F.ped, 0x548, 1);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayerOther = 1;
               g_pre.friendly = 1;
               wr<uint8_t>(F.ped, 0x548, 1);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayerOther = 1;
               wr<uint8_t>(F.ped, 0x548, 1);
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayerOther = 1;
               g_pre.meleePed = 1;
               wr<uint8_t>(F.ped, 0x548, 1);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[2][side](F.handler, F.event, F.taskA, F.taskB);
               dumpState();
           });
}

DT_TEST(wave95, w95_ev_playercoll,
        "_ZN13CEventHandler37ComputePlayerCollisionWithPedResponseEP6CEventP5CTaskS3_") {
    using namespace wave95;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_player)) return;
    script(c,
           {"state resp=sentinel", "state resp=null",
            "state resp=arena0", "state resp=arena1",
            "say=sentinel", "say=arena0", "say=arena1",
            "GetActiveTask(intel+0x8)->null",
            "GetActiveTask(intel+0x8)->taskA",
            "GetTaskType(taskA)->913",
            "TaskSimpleCtor(arena0)",
            "arena0fields vtbl=vtblSay+16 f10=-65508 f14=0",
            "LookAt(ik,CompPlayerCollPedResp,ped,driver,2000,5,"
            "null,1,0.250000,500,3,0)",
            "LookAt(ik,CompPlayerCollPedResp,ped,driver,1000,5,"
            "null,1,0.250000,500,3,0)",
            "AnnoyPlayerPed(ped,0)",
            "ComputeEntityHitSide(driver,ped)->2",
            "FallAndGetUpIiCtor(arena0,2,0)",
            "HitResponseCtor(arena1,2)",
            "HitResponseCtor(arena0,2)",
            "NewTask(40)->arena0", "NewTask(32)->arena0",
            "NewTask(32)->arena1"},
           {"JumpCtor", "BadVirtual"},
           "w95 playercoll branches", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedGeom = [&](bool inFront, bool facing) {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<float>(F.matC, 0x30, 0.0f);
                   wr<float>(F.matC, 0x34, 0.0f);
                   wr<float>(F.matC, 0x38, 0.0f);
                   wr<float>(F.matB, 0x30, 0.0f);
                   wr<float>(F.matB, 0x34, inFront ? 5.0f : -5.0f);
                   wr<float>(F.matB, 0x38, 0.0f);
                   float ofwdY = (inFront == facing) ? -1.0f : 1.0f;
                   wr<float>(F.matB, 0x10, 0.0f);
                   wr<float>(F.matB, 0x14, ofwdY);
                   wr<float>(F.matB, 0x18, 0.0f);
               };
               auto run = [&](bool inFront, bool facing, int16_t move,
                              int16_t otherMove) {
                   resetState(side);
                   seedGeom(inFront, facing);
                   wr<int16_t>(F.event, 0x38, move);
                   wr<int16_t>(F.event, 0x3A, otherMove);
               };
               resetState(side);
               seedGeom(true, true);
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(true, true, 1, 4);
               g_pre.activeTaskOther = 1;
               g_pre.activeType = 0x391;
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               run(true, true, 4, 4);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(false, true, 4, 4);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(false, false, 4, 4);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(true, true, 7, 6);
               wr<float>(F.fallA, 0x2C, 2.0f);
               wr<float>(F.fallB, 0x2C, 3.0f);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(true, true, 7, 4);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(true, true, 6, 7);
               wr<float>(F.fallA, 0x2C, 1.0f);
               wr<float>(F.fallB, 0x2C, 1.0f);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(true, true, 1, 6);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(true, true, 7, 1);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               run(true, true, 1, 1);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave95, w95_ev_knockoff,
        "_ZN13CEventHandler27ComputeKnockOffBikeResponseEP6CEventP5CTaskS3_") {
    using namespace wave95;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_knock)) return;
    script(c,
           {"GetEventType(event)->8",
            "DamageCtor(other,vehicle,123456,54,3,2,1,0)",
            "AffectsPed(other,ped)->1", "AffectsPed(other,ped)->0",
            "DamageCalcCtor(other,vehicle,12.500000,54,3,1)",
            "DamageCalcCompute(other,ped,other,1)",
            "DamageCalcDtor(other)", "DamageDtor(other)",
            "InterestingAdd(interesting,16,vehicle)",
            "KnockOffDefaultCtor(other)", "KnockOffDtor(other)",
            "SetPedSafePosition(event,ped)->1",
            "SetPedSafePosition(event,ped)->0",
            "SetPedOutCar(event,ped)",
            "CalcForcesAndAnims(event,ped)->9",
            "InAirAndLandCtor(arena0,0,0)",
            "DieCtor(arena0,53,0,9,4.000000,0.000000,0,0,0,0)",
            "DieCtor(arena0,51,0,106,4.000000,0.000000,0,0,0,0)",
            "DieCtor(arena0,51,0,25,4.000000,0.000000,0,0,0,0)",
            "DieCtor(arena0,51,0,27,4.000000,0.000000,0,0,0,0)",
            "flags=0x300", "flags=0x101", "flags=0x100",
            "coll=0x0", "coll=0x1",
            "state resp=sentinel", "state resp=arena0"},
           {"KnockOffFullCtor", "BadVirtual"},
           "w95 knockoff type8 damage+fall+die", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<void*>(F.event, 0x48, F.vehicle);
                   wr<float>(F.event, 0x2C, 12.5f);
                   wr<uint32_t>(F.ped, 0x584, (1u << 8) | 1u);
                   wr<uint32_t>(F.ped, 0x28, 1u);
                   wr<float>(F.ped, 0x6AC, 50.0f);
                   g_pre.eventType = 8;
               };
               // Occupant mismatch sesudah damage.
               resetState(side);
               seedOk();
               wr<uint8_t>(F.event, 0x42, 0x35);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.affectsPed = 0;
               wr<void*>(F.vehicle, 0x5A0, F.ped);
               wr<uint8_t>(F.event, 0x42, 0x35);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.vehicle, 0x5A8, F.ped);
               wr<uint8_t>(F.event, 0x42, 0x35);
               wr<float>(F.ped, 0x6AC, -5.0f);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.vehicle, 0x5B0, F.ped);
               g_pre.safePos = 0;
               wr<uint8_t>(F.event, 0x42, 0x33);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               const uint8_t dirs[] = {0, 1, 3};
               for (uint8_t d : dirs) {
                   resetState(side);
                   seedOk();
                   wr<void*>(F.vehicle, 0x5B8, F.ped);
                   wr<uint8_t>(F.event, 0x42, 0x33);
                   wr<uint8_t>(F.event, 0x40, d);
                   wr<float>(F.ped, 0x6AC, 0.0f);
                   g_pre.fallAnim = 191;
                   f.resp[4][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
               resetState(side);
               seedOk();
               wr<void*>(F.vehicle, 0x5A0, F.ped);
               wr<uint8_t>(F.event, 0x42, 0);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"GetEventType(event)->9", "GetEventType(event)->79",
            "rand()->24576", "KnockOffDefaultCtor(other)",
            "KnockOffFullCtor(other,vehicle,"
            "(3.000000,6.000000,-3.000000),"
            "(-0.000000,-1.000000,0.000000),50.000000,0.000000,"
            "51,0,0,null,0,0)",
            "KnockOffFullCtor(other,vehicle,"
            "(3.000000,6.000000,-3.000000),"
            "(1.000000,0.000000,0.000000),50.000000,0.000000,"
            "51,1,0,null,0,0)",
            "KnockOffAssign(other,other)",
            "InterestingAdd(interesting,16,vehicle)",
            "KnockOffFullCtor(other,vehicle,"
            "(3.000000,6.000000,-3.000000),"
            "(0.000000,1.000000,0.000000),50.000000,0.000000,"
            "51,2,0,null,0,0)",
            "FallAndGetUpCtor(arena0,9,0,7)",
            "GetPedsGroup(ped)->null",
            "DraggedOutCarCtor(other,vehicle,entB,0)",
            "EventGroupAdd(intel+0xc8,other,1)->other",
            "DraggedOutCarDtor(other)", "KnockOffDtor(other)",
            "flags=0x100", "state resp=sentinel",
            "state resp=arena0"},
           {"DamageCtor", "BadVirtual"},
           "w95 knockoff type9+rand+dragging", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<float>(F.vehicle, 0x68, 4.0f);
                   wr<float>(F.vehicle, 0x6C, 8.0f);
                   wr<float>(F.vehicle, 0x70, -4.0f);
                   wr<uint32_t>(F.ped, 0x584, (1u << 8) | 1u);
                   wr<float>(F.ped, 0x6AC, 50.0f);
                   wr<void*>(F.vehicle, 0x5A0, F.ped);
               };
               const uint8_t dirs[] = {0, 1, 2};
               for (uint8_t d : dirs) {
                   resetState(side);
                   seedOk();
                   g_pre.eventType = 9;
                   wr<int32_t>(F.event, 0x24, 0x33);
                   wr<uint8_t>(F.event, 0x2C, d);
                   if (d == 1) g_pre.dragging = 1;
                   f.resp[4][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
               resetState(side);
               seedOk();
               g_pre.eventType = 79;
               g_pre.randVal = 24576;
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.eventType = 9;
               wr<int32_t>(F.event, 0x24, 0x33);
               wr<void*>(F.vehicle, 0x5A0, nullptr);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"GetPedsGroup(ped)->grp", "IsLeader(grp+0x10,ped)->0",
            "IsLeader(grp+0x10,ped)->1", "GetLeader(grp+0x10)->entA",
            "GetLeader(grp+0x10)->null",
            "GetEventOfType(intel+0xc8,8)->null",
            "GetEventOfType(intel+0xc8,8)->entC",
            "SequenceCtor(arena1)", "SeqAdd(arena1,arena0)",
            "SeqAdd(arena1,arena2)",
            "EnterCarAsPassengerCtor(arena2,vehicle,0,1)",
            "NewEvent(24)->entC", "EditableResponseCtor(entC)",
            "GroupEventCtor(other,ped,entC)",
            "GroupIntelligenceAddEvent(grp+0x60,other)",
            "GroupEventDtor(other)",
            "entCvtbl=vtblLeaderExited+16",
            "FallAndGetUpCtor(arena0,9,0,7)",
            "state resp=arena0", "state resp=arena1"},
           {"DamageCtor", "BadVirtual"},
           "w95 knockoff group reenter+leader", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<void*>(F.event, 0x48, F.vehicle);
                   wr<uint32_t>(F.ped, 0x584, (1u << 8) | 1u);
                   wr<float>(F.ped, 0x6AC, 50.0f);
                   wr<void*>(F.vehicle, 0x5A0, F.ped);
                   wr<uint8_t>(F.event, 0x42, 0x33);
                   wr<int32_t>(F.event, 0x30, 7);
                   wr<void*>(F.entA, 0x538, F.intel);
                   g_pre.eventType = 8;
                   g_pre.group = 1;
               };
               auto dumpEntC = [&]() {
                   out("entCvtbl=" + tagPtr(rd<void*>(F.entC, 0)));
               };
               resetState(side);
               seedOk();
               g_pre.getLeader = 1;
               wr<uint32_t>(F.entA, 0x584, 1u << 8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.getLeader = 1;
               wr<uint32_t>(F.entA, 0x584, 1u << 8);
               g_pre.groupEvent = 1;
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.getLeader = 1;
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.getLeader = 1;
               wr<uint32_t>(F.entA, 0x584, 1u << 8);
               wr<uint8_t>(F.event, 0x41, 1);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.leader = 1;
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpEntC();
           });
}
