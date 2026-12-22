// Differential A/B wave 97: upgrade parsial gelombang 67 --
// kantong Events non-Handler yang terlewat blanket-avoid
// wave92-96 plus penutup CEventHandler: 6 simbol, 7100 byte
// (CEventKnockOffBike::SetPedOutCar 196,
// CEventEditableResponse::ComputeResponseTaskOfType 212,
// CEventGunAimedAt::AddGunAimedAtEventToVehicleOccupants
// 336, CEventDamage::ComputeDeathAnim 1216,
// CEventDamage::ComputeDamageAnim 2408,
// CEventHandler::ComputePedCollisionWithPedResponse 2732).
// HEAD f4a624f (wave96), verified 12.636/18.265 (69,18%).
// Ukuran: 196+212+336+1216+2408+2732 = 7100.
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim berkualifikasi alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.487 baris / 1.463 nama unik, semuanya
// `reversed`; sesudah file ini 1.481 / 1.457. Wave96
// menunjuk ComputePedCollisionWithPedResponse 2732
// sebagai kandidat berikutnya, tetapi audit ulang
// menemukan lima baris Events yang lebih kecil dan
// belum diklaim yang tidak masuk kantong CEventHandler
// wave92-96 (SetPedOutCar, ComputeResponseTaskOfType,
// AddGunAimedAtEventToVehicleOccupants, ComputeDeathAnim,
// ComputeDamageAnim). Di proposals/fclass/events.md +
// library2/08-events-sisa.md kelimanya tier C "tidak"
// (ComputeResponseTaskOfType parsial) dengan alasan
// generik pra-GOT-recorder yang sama seperti wave92-96
// ("respons yang intinya ped/vehicle/world/anim hidup" /
// "sebagian cabang saja terisolasi"). Alasan itu gugur
// oleh infra wave37-96 untuk keenamnya: badan hanya
// membaca field event/handler/ped/other/vehicle/intel
// fabrikasi, bercabang atas guard/flag/weapon/hitzone/
// preset sink, dan memanggil sink ctor/geometry/decision/
// anim-query yang semuanya panggilan PLT biasa.
// Hal yang dulu tampak menghalangi dinilai ulang
// eksplisit: (1) ComputeDeathAnim/ComputeDamageAnim
// tampak butuh anim hidup, padahal badan hanya memilih
// anim id/group/blend + fall-down + force dari field
// fabrikasi dan preset sink (GetBonePosition perekam
// menulis bone preset, RpAnimBlendClumpGetFirst-
// Association/GetTaskFighting/GetTaskUseGun/GetActive-
// Task/GetSimplestActiveTask/GetCurrentEvent/
// GetWeaponInfo mengembalikan fabrikasi/null preset,
// CStats preset, ApplyMoveForce perekam mencatat vektor
// force persis); global combo-data/cheats/timer
// dialihkan lewat slot GOT ke storage fabrikasi per
// sisi, jadi isi tabel combo yang dibaca badan adalah
// seed yang sama kedua sisi dan dibandingkan lewat
// anim group/id hasil; (2) ComputeResponseTaskOfType
// tampak butuh decision-maker hidup: MakeDecision dan
// ComputeEventSourceType adalah sink PLT perekam preset
// (perekam menulis decided task/facial int16 eksplisit),
// GetEventType virtual diganti vtable fabrikasi, dan
// lazy-singleton DecisionMakerTypes dialihkan lewat
// slot GOT global m_pPedDecisionTypes ke storage per
// sisi -- cabang singleton absen menjalankan operator
// new + ctor yang keduanya perekam preset, cabang hadir
// membuktikan keduanya absen; (3) AddGunAimedAtEventTo-
// VehicleOccupants mengkonstruksi CEventGunAimedAt stack
// lewat ctor/dtor internal satu TU yang SENGAJA TIDAK
// dipatch dan TIDAK diklaim: kedua sisi menjalankan
// badan aslinya di atas storage fabrikasi yang sama,
// sink di seberangnya (RegisterReference/
// CleanUpOldReference/EventGroup::Add) diganti perekam
// lewat slot GOT kedua DSO, dan perekam Add membaca
// field event stack (aggressor/taskType/witnessed/
// facial/accumulated) persis -- vptr stack tidak
// dibandingkan karena memang beda DSO, field-nya yang
// dibandingkan; quirk re-read passenger count dibuktikan
// perekam Add yang menyusutkan count sesudah panggilan
// pertama (semantik mutasi dinyatakan di bawah);
// (4) SetPedOutCar mengkonstruksi task stack: ctor/
// ProcessPed/RemoveCarSitAnim/dtor sink PLT perekam,
// dan byte task +0x1C/+0x1F yang ditulis badan di antara
// ctor dan ProcessPed dibaca perekam ProcessPed/dtor,
// jadi tulisan badan terbukti, bukan hanya urutan sink;
// (5) Say inline di PedCollisionWithPed menulis vtable+
// field ke arena -- global _ZTV14CTaskSimpleSay
// dialihkan lewat slot GOT ke buffer fabrikasi per sisi
// dan isi arena dibandingkan field demi field; geometry
// route-round/hit-side adalah sink PLT perekam preset
// (marker route diteruskan ke FollowPointRoute ctor,
// hit-side preset diteruskan ke FallAndGetUp/
// HitResponse ctor); (6) rand perekam adalah urutan
// preset eksplisit per skenario tanpa menyentuh state
// libc. Sink wajib diganti perekam preset lewat slot
// GOT di kedua DSO (kandidat nama mangled ledger +
// awalan "rev_" untuk sisi rev; ctor C1/C2 dicoba
// dua-duanya; semua slot yang ditemukan dipatch) dan
// global data dialihkan lewat slot GOT-nya ke storage
// fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Klaim hanya simbol yang
// dipanggil literal pada cabang pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-96 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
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
// gate/skeleton kecil wave61-96, dtor 4/8-byte + D0/
// gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/
// skeleton ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/
// png_image/mpg123/OpenAL/OAL state mesin, NvAPK/
// NVEvent JNI/EGL hidup, CStreaming/CFileLoader loader
// gate/cache, Interior_c/Group, CPostEffects/
// CWaterLevel/CGlass/CMirrors/CShadows render hidup,
// callback traversal Clump/Ped/Models). Tiga kantong
// blanket-avoid yang lebih kecil dari 2732 dinilai ulang
// dan tetap ditolak gelombang ini: CProjectileInfo::
// AddProjectile 2520 (pembuatan CProjectile/world/FX/
// blip di seberang sink adalah inti badannya, bukan
// sekadar ctor task; pool projectile + register world
// tidak cukup diganti perekam tanpa menelan perilaku
// yang diklaim), CCam::Process_FollowPedWithMouse 2596
// (input pad/mouse + LOS + matriks RW entity hidup),
// Interior_c::FurnishBedroom 2668 (Interior_c/Group
// blanket-avoid, furnishing menulis pohon interior).
// Penolakan "Events" sebagai keluarga tetap gugur hanya
// per simbol dengan alasan di atas; sesudah file ini
// sisa Events belum-terklaim hanya dtor 4-byte trap +
// NVEvent/AppEventHandler/RsEventHandler di luar
// keluarga ini. Kandidat berikutnya sesudah kantong
// ini: CCredits::RenderCredits 24804 (satu-satunya
// baris besar di luar daftar hindari sebelum lompatan
// CPlayerInfo::Process 7420/CCarCtrl::
// GenerateOneRandomCar 7656/NVEventJNIInit 8912/
// CCamera::CamControl 13048 yang semuanya blanket-
// avoid), atau nilai ulang kantong blanket-avoid lain
// per simbol.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CTask::operator new perekam mengembalikan slot arena
// fabrikasi berurutan (ukuran dicatat, isi tidak ditulis
// perekam; badan menulis vtable/field inline ke arena
// dan itu dibandingkan), operator new global perekam
// mengembalikan arena decision fabrikasi,
// GetBonePosition menulis bone preset (1,2,boneZ),
// ComputeRouteRoundEntityBoundingBox menulis marker
// route preset, MakeDecision menulis decided task/facial
// int16 preset, EventGroup::Add perekam menyusutkan
// passenger count vehicle ke preset sesudah panggilan
// pertama bila preset shrink aktif (membuktikan re-read
// count badan), dan rand perekam mengembalikan urutan
// preset tanpa menyentuh state libc. Perekam lain (ctor
// task, IsPlayer, GetPedsGroup/GetLeader, IsGoToTask,
// LookAt, hit-side mengembalikan preset 3, task/intel
// query mengembalikan fabrikasi/null preset, stats
// mengembalikan preset 3.0, ApplyMoveForce, weapon-info
// mengembalikan buffer fabrikasi, Register/CleanUp
// reference, CarSetPedOut ctor/process/dtor,
// RemoveCarSitAnim, decision ctor, source-type preset)
// hanya mencatat argumen persis (pointer ditag nama
// fabrikasinya termasuk interior intel+0xc8 + grp+0x10 +
// event stack, vektor dibaca nilainya, nama LookAt
// dibaca string-nya) dan mengembalikan preset. Tidak
// ada ped/vehicle/event/task/player/decision hidup:
// semua yang disentuh badan adalah log perekam +
// storage fabrikasi (handler m_pPed +0x00/resp +0x40/
// say +0x50, event inflictor +0x18/weapon +0x24/
// hitzone +0x28/hitdir +0x2C/falldown +0x2D/anim
// +0x30..+0x3C/response +0x40, knock-off vehicle +0x48/
// exit-door +0x43, ped intel +0x538/playerData +0x540/
// flags +0x584/+0x588/health +0x6AC/vehicle +0x708/
// stats-ptr +0x728, vehicle occupant +0x5A0..+0x5B8/
// count +0x5EC/type +0x734). Perilaku di seberang sink
// (isi ctor task, geometry sungguhan, decision sungguhan,
// anim sungguhan) bukan badan fungsi-fungsi ini dan
// tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak lulus
// diam-diam. Cabang yang sengaja tidak dibandingkan:
// event/ped/vehicle null yang dideref badan tanpa guard
// (SetPedOutCar vehicle, Death/Damage ped, PedCollPed
// event), dan PosOf/ForwardOf atas entitas null.
//
// Klaim file ini: 6 simbol, 6 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.487 baris /
// 1.463 nama unik; sesudah file ini 1.481 baris /
// 1.457 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w97_ev_setoutcar  CEventKnockOffBike::SetPedOutCar
//                     0x448AE8
//   w97_ev_resptype   CEventEditableResponse::
//                     ComputeResponseTaskOfType 0x442318
//   w97_ev_gunoccup   CEventGunAimedAt::AddGunAimedAt-
//                     EventToVehicleOccupants 0x4497BC
//   w97_ev_deathanim  CEventDamage::ComputeDeathAnim
//                     0x445504
//   w97_ev_dmganim    CEventDamage::ComputeDamageAnim
//                     0x4459C4
//   w97_ev_pedcollped CEventHandler::ComputePedCollision-
//                     WithPedResponse 0x452030
//
// Cakupan cabang:
// - SetOutCar: driver cocok, tipe 9, slot penumpang
//   0x5A8/0x5B0/0x5B8, tak cocok; byte task badan.
// - RespType: decided sama/beda, in-vehicle, singleton
//   hadir (tanpa alloc/ctor) vs absen (alloc+ctor+
//   publish), source/event-type preset diteruskan.
// - GunOccup: count 0/driver null, penumpang null di
//   tengah, driver, aggressor null, re-read count
//   menyusut, field event stack persis.
// - DeathAnim: in-vehicle, abort tak-bisa/bisa, weapon
//   53, flag +0x65, bone rendah simplest 207/205/lain
//   + assoc ada/absen, combo fight, melee tiga grup
//   force + instant-kill + hitdir>3 + playerData/stats,
//   explosive, gun, vehicle 49/50 matriks hitdir/
//   hitzone, 54, weapon>54, cheat x20, force nol/
//   inflictor null.
// - DmgAnim: vehicle weapon-info tiga varian, bone
//   rendah fall, hitzone 3 use-gun/heavy/flags/health/
//   weapon-54-objek/fight, fall-down combo, fight
//   combo, use-gun 220, gun 22-33 player/non-player/
//   timer, player-timer, weapon-anim hitdir/health,
//   current-event + rand ulang hitzone 3-8, abort
//   akhir, fall-down force tail.
// - PedCollPed: other null, grup sama leader other/ped
//   flag, grup player say, grup move!=1, grup beda rand
//   look/say/tanpa + evasive, grup sama non-leader,
//   move2/other<=1, move2/other2, move>=4 fall/hit,
//   move<=1/other>=2 facing, other<=1/move>=2 facing,
//   default diam.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di
// luar kandidat, termasuk `rand`, _ZTV* inline/stack,
// g_ikChainMan, combo-data, cheats, timer, dan
// m_pPedDecisionTypes), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti state-akhir
// saja dan simbol tetap reversed.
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

namespace wave97 {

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
    alignas(16) unsigned char other[0xA00];
    alignas(16) unsigned char entB[0x900];
    alignas(16) unsigned char vehicle[0x800];
    alignas(16) unsigned char event[0x60];
    alignas(16) unsigned char currEvent[0x60];
    alignas(16) unsigned char intel[0x1D0];
    alignas(16) unsigned char intelB[0x1D0];
    alignas(16) unsigned char grp[0x400];
    alignas(16) unsigned char grp2[0x400];
    alignas(16) unsigned char ik[0x40];
    alignas(16) unsigned char matPed[0x40];
    alignas(16) unsigned char matOther[0x40];
    alignas(16) unsigned char sentinel[0x40];
    alignas(16) unsigned char taskA[0x40];
    alignas(16) unsigned char fight[0x40];
    alignas(16) unsigned char useGun[0x40];
    alignas(16) unsigned char playerData[0x60];
    alignas(16) unsigned char weaponInfo[0x40];
    alignas(16) unsigned char combo[0x300];
    alignas(16) unsigned char cheats[0x60];
    alignas(16) unsigned char decision[0x40];
    alignas(16) unsigned char decisionArena[0x40];
    alignas(16) unsigned char pedStats[0x40];
    alignas(16) unsigned char otherStats[0x40];
    alignas(16) unsigned char vtblSay[0x40];
    alignas(16) unsigned char vtblGun[0x40];
    alignas(16) unsigned char arena[8][0xA0];
    void* eventVtable[16];
    void* taskVtable[16];
    void* decisionPtr;
    float brush;
    float gangStop;
    float followRadius;
    float followSlow;
    uint32_t timerMs;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t isPlayerPed = 0;
    int32_t isPlayerOther = 0;
    int32_t eventType = 9;
    int32_t currType = 9;
    int32_t randSeq[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int32_t randIdx = 0;
    int32_t arenaIdx = 0;
    int32_t goTo = 0;
    int32_t taskType = 0x111;
    int32_t abortable = 1;
    int32_t active = 0;
    int32_t simplest = 0;
    int32_t fightTask = 0;
    int32_t useGunTask = 0;
    int32_t current = 0;
    int32_t assoc = 0;
    float boneZ = 1.0f;
    int32_t groupPed = 0;   // 0 null, 1 grp, 2 grp2
    int32_t groupOther = 0; // 0 null, 1 grp, 2 grp2
    int32_t leaderGrp = 0;  // 0 null, 1 ped, 2 other
    int32_t leaderGrp2 = 0;
    int32_t sourceType = 7;
    int32_t decidedTask = 0x123;
    int32_t decidedFacial = -5;
    int32_t shrinkCount = -1;
    int32_t addCalls = 0;
    int32_t moveState = 0;
    int32_t findGang = 0;
    int32_t find917 = 0;
    int32_t find900 = 0;
    int32_t findSeek = 0;
};
Preset g_pre;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.handler) return "handler";
    if (p == F.ped) return "ped";
    if (p == F.other) return "other";
    if (p == F.entB) return "entB";
    if (p == F.vehicle) return "vehicle";
    if (p == F.event) return "event";
    if (p == F.currEvent) return "currEvent";
    if (p == F.intel) return "intel";
    if (p == F.intel + 0xC8) return "intel+0xc8";
    if (p == F.intel + 0x8) return "intel+0x8";
    if (p == F.intelB) return "intelB";
    if (p == F.intelB + 0xC8) return "intelB+0xc8";
    if (p == F.intelB + 0x8) return "intelB+0x8";
    if (p == F.grp) return "grp";
    if (p == F.grp + 0x10) return "grp+0x10";
    if (p == F.grp2) return "grp2";
    if (p == F.grp2 + 0x10) return "grp2+0x10";
    if (p == F.ik) return "ik";
    if (p == F.matPed) return "matPed";
    if (p == F.matOther) return "matOther";
    if (p == F.sentinel) return "sentinel";
    if (p == F.taskA) return "taskA";
    if (p == F.fight) return "fight";
    if (p == F.useGun) return "useGun";
    if (p == F.playerData) return "playerData";
    if (p == F.weaponInfo) return "weaponInfo";
    if (p == F.decision) return "decision";
    if (p == F.decisionArena) return "decisionArena";
    if (p == F.vtblSay + 0x10) return "vtblSay+16";
    if (p == F.vtblGun + 0x10) return "vtblGun+16";
    for (int i = 0; i < 8; ++i)
        if (p == F.arena[i]) return "arena" + num(i);
    const unsigned char* q = static_cast<const unsigned char*>(p);
    if (q > F.ped && q < F.ped + sizeof F.ped)
        return "ped+" + hexnum((unsigned long long)(q - F.ped));
    if (q > F.other && q < F.other + sizeof F.other)
        return "other+" + hexnum((unsigned long long)(q - F.other));
    if (q > F.event && q < F.event + sizeof F.event)
        return "event+" + hexnum((unsigned long long)(q - F.event));
    if (q > F.intel && q < F.intel + sizeof F.intel)
        return "intel+" + hexnum((unsigned long long)(q - F.intel));
    if (q > F.intelB && q < F.intelB + sizeof F.intelB)
        return "intelB+" +
               hexnum((unsigned long long)(q - F.intelB));
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
int32_t rec_EventType(void* obj) {
    Fixture& F = g_fix[g_side];
    int32_t r = obj == F.currEvent ? g_pre.currType : g_pre.eventType;
    out("GetEventType(" + tagPtr(obj) + ")->" + num(r));
    return r;
}
int32_t rec_TaskType(void* obj) {
    out("GetTaskType(" + tagPtr(obj) + ")->" + num(g_pre.taskType));
    return g_pre.taskType;
}
int32_t rec_MakeAbortable(void* obj, void* ped, bool b, void* ev) {
    out("MakeAbortable(" + tagPtr(obj) + "," + tagPtr(ped) + "," +
        num(b ? 1 : 0) + "," + tagPtr(ev) + ")->" +
        num(g_pre.abortable));
    return g_pre.abortable;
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
void* rec_GlobalNew(uint64_t size) {
    Fixture& F = g_fix[g_side];
    out("GlobalNew(" + num((long long)size) + ")->decisionArena");
    return F.decisionArena;
}
int32_t rec_IsPlayer(void* ped) {
    Fixture& F = g_fix[g_side];
    int32_t r = ped == F.ped ? g_pre.isPlayerPed
                             : g_pre.isPlayerOther;
    out("IsPlayer(" + tagPtr(ped) + ")->" + num(r));
    return r;
}
int32_t rec_Rand() {
    int32_t r = g_pre.randIdx < 8 ? g_pre.randSeq[g_pre.randIdx++]
                                  : g_pre.randSeq[7];
    out("rand()->" + num(r));
    return r;
}
void* rec_TaskSimpleCtor(void* t) {
    out("TaskSimpleCtor(" + tagPtr(t) + ")");
    return t;
}
int32_t rec_IsGoTo(void* task) {
    out("IsGoToTask(" + tagPtr(task) + ")->" + num(g_pre.goTo));
    return g_pre.goTo;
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
void* rec_GetPedsGroup(void* ped) {
    Fixture& F = g_fix[g_side];
    int32_t which = ped == F.ped ? g_pre.groupPed : g_pre.groupOther;
    void* r = which == 1 ? (void*)F.grp
              : which == 2 ? (void*)F.grp2
                           : nullptr;
    out("GetPedsGroup(" + tagPtr(ped) + ")->" + tagPtr(r));
    return r;
}
void* rec_GetLeader(void* membership) {
    Fixture& F = g_fix[g_side];
    const unsigned char* q =
        static_cast<const unsigned char*>(membership);
    int32_t which = (q >= F.grp2 && q < F.grp2 + sizeof F.grp2)
                        ? g_pre.leaderGrp2
                        : g_pre.leaderGrp;
    void* r = which == 1 ? (void*)F.ped
              : which == 2 ? (void*)F.other
                           : nullptr;
    out("GetLeader(" + tagPtr(membership) + ")->" + tagPtr(r));
    return r;
}
void* rec_HitSide(void* ped, void* ent) {
    out("ComputeEntityHitSide(" + tagPtr(ped) + "," + tagPtr(ent) +
        ")->3");
    return reinterpret_cast<void*>(static_cast<uintptr_t>(3));
}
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
void* rec_EvasiveStepCtor(void* t, void* ent, const Vec3* dir) {
    out("EvasiveStepCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        (dir ? vnum(*dir) : std::string("null")) + ")");
    return t;
}
void* rec_FallAndGetUpCtor(void* t, int32_t a, int32_t b) {
    out("FallAndGetUpCtor(" + tagPtr(t) + "," + num(a) + "," +
        num(b) + ")");
    return t;
}
void* rec_HitResponseCtor(void* t, int32_t a) {
    out("HitResponseCtor(" + tagPtr(t) + "," + num(a) + ")");
    return t;
}

void* rec_FindTaskByType(void* intel, int32_t type) {
    Fixture& F = g_fix[g_side];
    void* r = type == 1207 && g_pre.findGang ? (void*)F.taskA
              : type == 900 && g_pre.find900 ? (void*)F.fight
              : type == 907 && g_pre.findSeek ? (void*)F.useGun
                                              : nullptr;
    out("FindTaskByType(" + tagPtr(intel) + "," + num(type) + ")->" +
        tagPtr(r));
    return r;
}
void* rec_FindActiveTaskByType(void* mgr, int32_t type) {
    Fixture& F = g_fix[g_side];
    void* r = type == 917 && g_pre.find917 ? (void*)F.entB : nullptr;
    out("FindActiveTaskByType(" + tagPtr(mgr) + "," + num(type) +
        ")->" + tagPtr(r));
    return r;
}
int32_t rec_GetMoveState(void* intel) {
    out("GetMoveStateFromGoToTask(" + tagPtr(intel) + ")->" +
        num(g_pre.moveState));
    return g_pre.moveState;
}
void rec_Normalise(Vec3* v) {
    out("Normalise(" + (v ? vnum(*v) : std::string("null")) + ")");
}

// SetPedOutCar sinks. Byte task +0x1C/+0x1F ditulis badan
// di antara ctor dan ProcessPed; perekam membacanya.
void* rec_CarSetPedOutCtor(void* t, void* v, int32_t door, bool b) {
    out("CarSetPedOutCtor(stack," + tagPtr(v) + "," + num(door) +
        "," + num(b ? 1 : 0) + ")");
    return t;
}
void* rec_CarSetPedOutProcess(void* t, void* ped) {
    out("CarSetPedOutProcessPed(stack b1c=" +
        num(rd<uint8_t>(t, 0x1C)) + " b1f=" +
        num(rd<uint8_t>(t, 0x1F)) + "," + tagPtr(ped) + ")");
    return t;
}
void rec_CarSetPedOutDtor(void* t) {
    out("CarSetPedOutDtor(stack b1c=" + num(rd<uint8_t>(t, 0x1C)) +
        " b1f=" + num(rd<uint8_t>(t, 0x1F)) + ")");
}
void* rec_RemoveCarSitAnim(void* ped) {
    out("RemoveCarSitAnim(" + tagPtr(ped) + ")");
    return nullptr;
}

// ComputeResponseTaskOfType sinks.
int32_t rec_SourceType(void* ev, void* ped) {
    out("ComputeEventSourceType(" + tagPtr(ev) + "," + tagPtr(ped) +
        ")->" + num(g_pre.sourceType));
    return g_pre.sourceType;
}
void rec_DecisionCtor(void* self) {
    out("DecisionMakerTypesCtor(" + tagPtr(self) + ")");
}
int16_t rec_MakeDecision(void* self, void* ped, int32_t evType,
                         int32_t srcType, bool inVeh, int32_t a,
                         int32_t b, int32_t c, int32_t d, bool e,
                         int16_t* taskType, int16_t* facial) {
    // Perekam menulis decided task/facial preset eksplisit.
    *taskType = static_cast<int16_t>(g_pre.decidedTask);
    *facial = static_cast<int16_t>(g_pre.decidedFacial);
    out("MakeDecision(" + tagPtr(self) + "," + tagPtr(ped) + "," +
        num(evType) + "," + num(srcType) + "," + num(inVeh ? 1 : 0) +
        "," + num(a) + "," + num(b) + "," + num(c) + "," + num(d) +
        "," + num(e ? 1 : 0) + ")->task" + num(g_pre.decidedTask) +
        "/facial" + num(g_pre.decidedFacial));
    return static_cast<int16_t>(g_pre.decidedTask);
}

// AddGunAimedAtEventToVehicleOccupants sinks. Event stack
// field-nya dibaca persis; vptr tidak dibandingkan.
void* rec_RegisterRef(void* ent, void** slot) {
    out("RegisterReference(" + tagPtr(ent) + ",slot->" +
        tagPtr(slot ? *slot : nullptr) + ")");
    return nullptr;
}
void* rec_CleanUpRef(void* ent, void** slot) {
    out("CleanUpOldReference(" + tagPtr(ent) + ",slot->" +
        tagPtr(slot ? *slot : nullptr) + ")");
    return nullptr;
}
void* rec_EventGroupAdd(void* group, void* ev, bool persistent) {
    Fixture& F = g_fix[g_side];
    out("EventGroupAdd(" + tagPtr(group) + ",aggressor=" +
        tagPtr(rd<void*>(ev, 0x18)) +
        " taskType=" + num(rd<int16_t>(ev, 0x0E)) +
        " witnessed=" + num(rd<uint8_t>(ev, 0x0D)) +
        " facial=" + num(rd<int16_t>(ev, 0x10)) +
        " accum=" + num(rd<int32_t>(ev, 0x08)) + "," +
        num(persistent ? 1 : 0) + ")");
    // Mutasi dinyatakan: sesudah panggilan pertama count
    // penumpang menyusut ke preset (bukti re-read badan).
    if (g_pre.shrinkCount >= 0 && g_pre.addCalls == 0)
        wr<uint8_t>(F.vehicle, 0x5EC,
                    static_cast<uint8_t>(g_pre.shrinkCount));
    ++g_pre.addCalls;
    return nullptr;
}

// ComputeDeathAnim/ComputeDamageAnim sinks.
void* rec_GetActiveTask(void* mgr) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.active ? (void*)F.taskA : nullptr;
    out("GetActiveTask(" + tagPtr(mgr) + ")->" + tagPtr(r));
    return r;
}
void* rec_GetSimplestTask(void* mgr) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.simplest ? (void*)F.taskA : nullptr;
    out("GetSimplestActiveTask(" + tagPtr(mgr) + ")->" + tagPtr(r));
    return r;
}
void* rec_GetTaskFighting(void* intel) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.fightTask ? (void*)F.fight : nullptr;
    out("GetTaskFighting(" + tagPtr(intel) + ")->" + tagPtr(r));
    return r;
}
void* rec_GetTaskUseGun(void* intel) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.useGunTask ? (void*)F.useGun : nullptr;
    out("GetTaskUseGun(" + tagPtr(intel) + ")->" + tagPtr(r));
    return r;
}
void* rec_GetBonePosition(void* ped, Vec3* bone, uint32_t id,
                          bool b) {
    // Perekam menulis bone preset eksplisit.
    if (bone) *bone = Vec3{1.0f, 2.0f, g_pre.boneZ};
    out("GetBonePosition(" + tagPtr(ped) + "," + num(id) + "," +
        num(b ? 1 : 0) + ")->(1.000000,2.000000," +
        fnum(g_pre.boneZ) + ")");
    return nullptr;
}
void* rec_RpAnimAssoc(void* clump, uint32_t id) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.assoc ? (void*)F.sentinel : nullptr;
    out("RpAnimBlendClumpGetFirstAssociation(" + tagPtr(clump) +
        "," + hexnum(id) + ")->" + tagPtr(r));
    return r;
}
float rec_StatsModifier(int32_t id) {
    out("GetFatAndMuscleModifier(" + num(id) + ")->3.000000");
    return 3.0f;
}
void* rec_ApplyMoveForce(void* ped, Vec3 force) {
    out("ApplyMoveForce(" + tagPtr(ped) + "," + vnum(force) + ")");
    return nullptr;
}
void* rec_GetWeaponInfo(int32_t weapon, int8_t skill) {
    Fixture& F = g_fix[g_side];
    out("GetWeaponInfo(" + num(weapon) + "," + num(skill) +
        ")->weaponInfo");
    return F.weaponInfo;
}
void* rec_GetCurrentEvent(void* history) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.current ? (void*)F.currEvent : nullptr;
    out("GetCurrentEvent(" + tagPtr(history) + ")->" + tagPtr(r));
    return r;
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
    F.taskVtable[7] =
        reinterpret_cast<void*>(&rec_MakeAbortable); // +0x38
    wr<void*>(F.handler, 0x00, F.ped);
    wr<void*>(F.handler, 0x38, F.sentinel);
    wr<void*>(F.handler, 0x40, F.sentinel);
    wr<void*>(F.handler, 0x48, F.sentinel);
    wr<void*>(F.handler, 0x50, F.sentinel);
    wr<void*>(F.handler, 0x58, F.sentinel);
    wr<void*>(F.event, 0x00, F.eventVtable);
    wr<void*>(F.currEvent, 0x00, F.eventVtable);
    wr<void*>(F.taskA, 0x00, F.taskVtable);
    // Event damage default: nilai yang harus ditimpa /
    // tidak ditimpa badan terlihat di dump.
    wr<int32_t>(F.event, 0x30, 9);
    wr<int32_t>(F.event, 0x34, 99);
    wr<float>(F.event, 0x38, 7.0f);
    wr<float>(F.event, 0x3C, 3.0f);
    wr<void*>(F.ped, 0x538, F.intel);
    wr<void*>(F.ped, 0x18, F.matPed);
    wr<void*>(F.ped, 0x20, F.entB);
    wr<void*>(F.ped, 0x728, F.pedStats);
    wr<float>(F.ped, 0x6AC, 50.0f);
    wr<uint8_t>(F.ped, 0x5A, 3);
    wr<void*>(F.other, 0x538, F.intelB);
    wr<void*>(F.other, 0x18, F.matOther);
    wr<void*>(F.other, 0x728, F.otherStats);
    wr<uint8_t>(F.other, 0x5A, 3);
    wr<void*>(F.entB, 0x538, F.intel);
    wr<uint8_t>(F.entB, 0x5A, 3);
    // Posisi/forward: ped (7,8,0) fwd (0,1), other (4,5,0)
    // fwd (0,-1); mat+0x30 posisi, mat+0x10 forward.
    wr<float>(F.matPed, 0x30, 7.0f);
    wr<float>(F.matPed, 0x34, 8.0f);
    wr<float>(F.matPed, 0x38, 0.0f);
    wr<float>(F.matPed, 0x10, 0.0f);
    wr<float>(F.matPed, 0x14, 1.0f);
    wr<float>(F.matOther, 0x30, 4.0f);
    wr<float>(F.matOther, 0x34, 5.0f);
    wr<float>(F.matOther, 0x38, 0.0f);
    wr<float>(F.matOther, 0x10, 0.0f);
    wr<float>(F.matOther, 0x14, -1.0f);
    // Combo data: idx0 group 44, idx1 (a=5) group 55;
    // flag +0x84 di-seed per skenario.
    wr<int32_t>(F.combo, 0, 44);
    wr<int32_t>(F.combo, 0x88, 55);
    wr<int32_t>(F.combo, 0x110, 66);
    F.decisionPtr = F.decision;
    F.brush = 1.5f;
    F.gangStop = 2.0f;
    F.followRadius = 1.75f;
    F.followSlow = 0.875f;
    F.timerMs = 123456;
}
void seedBase(int side) { resetState(side); }

void dumpHandler() {
    Fixture& F = g_fix[g_side];
    out("state resp=" + tagPtr(rd<void*>(F.handler, 0x40)) +
        " say=" + tagPtr(rd<void*>(F.handler, 0x50)) +
        " pedFlags58c=" + hexnum(rd<uint32_t>(F.ped, 0x58C)) +
        " otherFlags58c=" + hexnum(rd<uint32_t>(F.other, 0x58C)));
}
void dumpArena(int idx) {
    Fixture& F = g_fix[g_side];
    out("arena" + num(idx) + "fields vtbl=" +
        tagPtr(rd<void*>(F.arena[idx], 0x00)) +
        " f10=" + num(rd<int32_t>(F.arena[idx], 0x10)) +
        " f14=" + num(rd<int32_t>(F.arena[idx], 0x14)) +
        " f18=" + num(rd<int32_t>(F.arena[idx], 0x18)) +
        " f1c=" + num(rd<int32_t>(F.arena[idx], 0x1C)));
}
void dumpDamageEvent() {
    Fixture& F = g_fix[g_side];
    out("dmg group=" + num(rd<int32_t>(F.event, 0x30)) +
        " anim=" + num(rd<int32_t>(F.event, 0x34)) +
        " blend=" + fnum(rd<float>(F.event, 0x38)) +
        " play=" + fnum(rd<float>(F.event, 0x3C)) +
        " fallByte=" + hexnum(rd<uint8_t>(F.event, 0x2D)) +
        " pedFlags584=" + hexnum(rd<uint64_t>(F.ped, 0x584)) +
        " pd34=" + num(rd<uint32_t>(F.playerData, 0x34)));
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

constexpr uint32_t kM_out = 1u << 0;
constexpr uint32_t kM_resp = 1u << 1;
constexpr uint32_t kM_gun = 1u << 2;
constexpr uint32_t kM_death = 1u << 3;
constexpr uint32_t kM_dmg = 1u << 4;
constexpr uint32_t kM_coll = 1u << 5;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib",
     "_ZN23CTaskSimpleCarSetPedOutC2EP8CVehicleib",
     reinterpret_cast<void*>(&rec_CarSetPedOutCtor), kM_out},
    {"_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_CarSetPedOutProcess), kM_out},
    {"_ZN23CTaskSimpleCarSetPedOutD1Ev",
     "_ZN23CTaskSimpleCarSetPedOutD2Ev",
     reinterpret_cast<void*>(&rec_CarSetPedOutDtor), kM_out},
    {"_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_RemoveCarSitAnim), kM_out},
    {"_ZN12CEventSource22ComputeEventSourceTypeERK6CEventRK4CPed",
     nullptr, reinterpret_cast<void*>(&rec_SourceType), kM_resp},
    {"_ZN19CDecisionMakerTypesC2Ev",
     "_ZN19CDecisionMakerTypesC1Ev",
     reinterpret_cast<void*>(&rec_DecisionCtor), kM_resp},
    {"_ZNK19CDecisionMakerTypes12MakeDecisionERK4CPediibiiiibRsS3_",
     nullptr, reinterpret_cast<void*>(&rec_MakeDecision), kM_resp},
    {"_Znwm", nullptr, reinterpret_cast<void*>(&rec_GlobalNew),
     kM_resp},
    {"_ZN7CEntity17RegisterReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_RegisterRef), kM_gun},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_CleanUpRef), kM_gun},
    {"_ZN11CEventGroup3AddER6CEventb", nullptr,
     reinterpret_cast<void*>(&rec_EventGroupAdd), kM_gun},
    {"_ZNK12CTaskManager13GetActiveTaskEv", nullptr,
     reinterpret_cast<void*>(&rec_GetActiveTask),
     kM_death | kM_dmg},
    {"_ZNK12CTaskManager21GetSimplestActiveTaskEv", nullptr,
     reinterpret_cast<void*>(&rec_GetSimplestTask),
     kM_death | kM_dmg | kM_coll},
    {"_ZNK16CPedIntelligence15GetTaskFightingEv", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskFighting),
     kM_death | kM_dmg},
    {"_ZNK16CPedIntelligence13GetTaskUseGunEv", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskUseGun), kM_dmg},
    {"_ZN4CPed15GetBonePositionER5RwV3djb", nullptr,
     reinterpret_cast<void*>(&rec_GetBonePosition),
     kM_death | kM_dmg},
    {"_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj", nullptr,
     reinterpret_cast<void*>(&rec_RpAnimAssoc), kM_death | kM_dmg},
    {"_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities",
     nullptr, reinterpret_cast<void*>(&rec_StatsModifier),
     kM_death | kM_dmg},
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_ApplyMoveForce),
     kM_death | kM_dmg},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", nullptr,
     reinterpret_cast<void*>(&rec_GetWeaponInfo), kM_dmg},
    {"_ZNK20CEventHandlerHistory15GetCurrentEventEv", nullptr,
     reinterpret_cast<void*>(&rec_GetCurrentEvent), kM_dmg},
    {"_ZNK4CPed8IsPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_IsPlayer), kM_dmg | kM_coll},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_dmg | kM_coll},
    {"_ZN5CTasknwEm", nullptr,
     reinterpret_cast<void*>(&rec_TaskNew), kM_coll},
    {"_ZN11CTaskSimpleC2Ev", "_ZN11CTaskSimpleC1Ev",
     reinterpret_cast<void*>(&rec_TaskSimpleCtor), kM_coll},
    {"_ZN5CTask10IsGoToTaskEPKS_", nullptr,
     reinterpret_cast<void*>(&rec_IsGoTo), kM_coll},
    {"_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     nullptr, reinterpret_cast<void*>(&rec_LookAt), kM_coll},
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_GetPedsGroup), kM_coll},
    {"_ZNK19CPedGroupMembership9GetLeaderEv", nullptr,
     reinterpret_cast<void*>(&rec_GetLeader), kM_coll},
    {"_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity",
     nullptr, reinterpret_cast<void*>(&rec_HitSide), kM_coll},
    {"_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei",
     nullptr, reinterpret_cast<void*>(&rec_RouteRound), kM_coll},
    {"_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb",
     "_ZN28CTaskComplexFollowPointRouteC2EiRK11CPointRouteiffbbb",
     reinterpret_cast<void*>(&rec_FollowRouteCtor), kM_coll},
    {"_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector",
     "_ZN23CTaskComplexEvasiveStepC2EP7CEntityRK7CVector",
     reinterpret_cast<void*>(&rec_EvasiveStepCtor), kM_coll},
    {"_ZN24CTaskComplexFallAndGetUpC1Eii",
     "_ZN24CTaskComplexFallAndGetUpC2Eii",
     reinterpret_cast<void*>(&rec_FallAndGetUpCtor), kM_coll},
    {"_ZN23CTaskComplexHitResponseC1Ei",
     "_ZN23CTaskComplexHitResponseC2Ei",
     reinterpret_cast<void*>(&rec_HitResponseCtor), kM_coll},
    {"_ZNK16CPedIntelligence14FindTaskByTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_FindTaskByType), kM_coll},
    {"_ZNK12CTaskManager20FindActiveTaskByTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_FindActiveTaskByType), kM_coll},
    {"_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv", nullptr,
     reinterpret_cast<void*>(&rec_GetMoveState), kM_coll},
    {"_ZN7CVector9NormaliseEv", nullptr,
     reinterpret_cast<void*>(&rec_Normalise), kM_coll},
};

struct Fns {
    void* fn[6][2];
};
const char* const kClaimNames[6] = {
    "_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed",
    "_ZNK22CEventEditableResponse25ComputeResponseTaskOfTypeEP4CPedi",
    "_ZN16CEventGunAimedAt36AddGunAimedAtEventToVehicleOccupantsERK8CVehicleP4CPed",
    "_ZN12CEventDamage16ComputeDeathAnimEP4CPedb",
    "_ZN12CEventDamage17ComputeDamageAnimEP4CPedb",
    "_ZN13CEventHandler34ComputePedCollisionWithPedResponseEP6CEventP5CTaskS3_",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 6; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = f.fn[0][side];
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
                    (std::string("w97 slot GOT ") +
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
             kM_coll},
            {"_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE",
             nullptr, (void*)&F.followRadius, kM_coll},
            {"_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE",
             nullptr, (void*)&F.followSlow, kM_coll},
            {"_ZTV14CTaskSimpleSay", nullptr, (void*)F.vtblSay,
             kM_coll},
            {"_ZTV16CEventGunAimedAt", nullptr, (void*)F.vtblGun,
             kM_gun},
            {"_ZN16CTaskSimpleFight12m_aComboDataE", nullptr,
             (void*)F.combo, kM_death | kM_dmg},
            {"_ZN6CCheat15m_aCheatsActiveE", nullptr,
             (void*)F.cheats, kM_death},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_dmg | kM_coll},
            {"_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE",
             nullptr, (void*)&F.decisionPtr, kM_resp},
            {"_ZN25CEventPedCollisionWithPed21ms_fPedBrushKnockdownE",
             nullptr, (void*)&F.brush, kM_coll},
            {"_ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE",
             nullptr, (void*)&F.gangStop, kM_coll},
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
                    (std::string("w97 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w97 GOT patch sink+global events-sisa");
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

} // namespace wave97

// ------------------------------------------------------------- cases
DT_TEST(wave97, w97_ev_setoutcar,
        "_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed") {
    using namespace wave97;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_out)) return;
    using Fn = void (*)(void*, void*);
    script(c,
           {"CarSetPedOutCtor(stack,vehicle,10,1)",
            "CarSetPedOutCtor(stack,vehicle,11,1)",
            "CarSetPedOutCtor(stack,vehicle,8,1)",
            "CarSetPedOutCtor(stack,vehicle,9,1)",
            "CarSetPedOutProcessPed(stack b1c=0 b1f=1,ped)",
            "RemoveCarSitAnim(ped)",
            "CarSetPedOutDtor(stack b1c=0 b1f=1)",
            "exitDoor=10", "exitDoor=11", "exitDoor=8",
            "exitDoor=9"},
           {"BadVirtual"},
           "w97 setoutcar driver+tipe9+penumpang+takcocok",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto run = [&](int32_t vehType, int32_t slot) {
                   resetState(side);
                   wr<void*>(F.event, 0x48, F.vehicle);
                   wr<int32_t>(F.vehicle, 0x734, vehType);
                   if (slot >= 0)
                       wr<void*>(F.vehicle, 0x5A0 + slot * 8, F.ped);
                   reinterpret_cast<Fn>(f.fn[0][side])(F.event,
                                                       F.ped);
                   out("exitDoor=" +
                       num(rd<int8_t>(F.event, 0x43)));
               };
               run(0, 0);  // driver cocok -> 10
               run(9, -1); // tipe 9 -> 11
               run(0, 1);  // 0x5A8 -> 8
               run(0, 2);  // 0x5B0 -> 11
               run(0, 3);  // 0x5B8 -> 9
               run(0, -1); // tak cocok -> 10
               run(9, 0);  // driver cocok menang atas tipe 9
           });
}

DT_TEST(wave97, w97_ev_resptype,
        "_ZNK22CEventEditableResponse25ComputeResponseTaskOfTypeEP4CPedi") {
    using namespace wave97;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_resp)) return;
    using Fn = int32_t (*)(void*, void*, int32_t);
    script(c,
           {"GetEventType(event)->31",
            "ComputeEventSourceType(event,ped)->7",
            "MakeDecision(decision,ped,31,7,0,-1,-1,-1,291,0)"
            "->task291/facial-5",
            "MakeDecision(decision,ped,31,7,0,-1,-1,-1,292,0)"
            "->task291/facial-5",
            "MakeDecision(decision,ped,31,7,1,-1,-1,-1,291,0)"
            "->task291/facial-5",
            "GlobalNew(61952)->decisionArena",
            "DecisionMakerTypesCtor(decisionArena)",
            "MakeDecision(decisionArena,ped,31,7,0,-1,-1,-1,291,0)"
            "->task291/facial-5",
            "respType=1", "respType=0",
            "decisionPtr=decision", "decisionPtr=decisionArena"},
           {"BadVirtual"},
           "w97 resptype sama+beda+invehicle+lazy-singleton",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto run = [&](bool inVeh, bool lazy,
                              int32_t query) {
                   resetState(side);
                   g_pre.eventType = 31;
                   if (inVeh)
                       wr<uint32_t>(F.ped, 0x584, 1u << 8);
                   if (lazy) F.decisionPtr = nullptr;
                   int32_t r = reinterpret_cast<Fn>(f.fn[1][side])(
                       F.event, F.ped, query);
                   out("respType=" + num(r ? 1 : 0));
                   out("decisionPtr=" + tagPtr(F.decisionPtr));
               };
               run(false, false, 0x123); // decided sama
               run(false, false, 0x124); // decided beda
               run(true, false, 0x123);  // in-vehicle
               run(false, true, 0x123);  // lazy alloc+ctor
           });
}

DT_TEST(wave97, w97_ev_gunoccup,
        "_ZN16CEventGunAimedAt36AddGunAimedAtEventToVehicleOccupantsERK8CVehicleP4CPed") {
    using namespace wave97;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_gun)) return;
    using Fn = void (*)(void*, void*);
    script(c,
           {"EventGroupAdd(intel+0xc8,aggressor=other taskType=200",
            "EventGroupAdd(intelB+0xc8,aggressor=other taskType=200",
            "EventGroupAdd(intel+0xc8,aggressor=null taskType=200",
            "RegisterReference(other,slot->other)",
            "CleanUpOldReference(other,slot->other)",
            "witnessed=1", "facial=-1", "accum=0"},
           {"BadVirtual", "RegisterReference(null"},
           "w97 gunoccup count+null-tengah+driver+reread",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedVeh = [&](uint8_t count) {
                   wr<uint8_t>(F.vehicle, 0x5EC, count);
                   wr<void*>(F.vehicle, 0x5A8, F.ped);
                   wr<void*>(F.vehicle, 0x5B0, nullptr);
                   wr<void*>(F.vehicle, 0x5B8, F.other);
                   wr<void*>(F.vehicle, 0x5A0, F.entB);
               };
               // count 0, driver null: diam.
               resetState(side);
               seedVeh(0);
               wr<void*>(F.vehicle, 0x5A0, nullptr);
               reinterpret_cast<Fn>(f.fn[2][side])(F.vehicle,
                                                   F.other);
               // 3 penumpang (tengah null) + driver.
               resetState(side);
               seedVeh(3);
               reinterpret_cast<Fn>(f.fn[2][side])(F.vehicle,
                                                   F.other);
               // Aggressor null: tanpa register/cleanup.
               resetState(side);
               seedVeh(1);
               wr<void*>(F.vehicle, 0x5A0, nullptr);
               reinterpret_cast<Fn>(f.fn[2][side])(F.vehicle,
                                                   nullptr);
               // Re-read count: menyusut 3->1 sesudah Add
               // pertama, penumpang ketiga tidak dicapai,
               // driver tetap ditambah.
               resetState(side);
               seedVeh(3);
               g_pre.shrinkCount = 1;
               reinterpret_cast<Fn>(f.fn[2][side])(F.vehicle,
                                                   F.other);
           });
}
DT_TEST(wave97, w97_ev_deathanim,
        "_ZN12CEventDamage16ComputeDeathAnimEP4CPedb") {
    using namespace wave97;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_death)) return;
    using Fn = void (*)(void*, void*, bool);
    script(c,
           {"dmg group=0 anim=191", "dmg group=0 anim=140",
            "dmg group=0 anim=39", "dmg group=0 anim=36",
            "dmg group=55 anim=220", "blend=16.000000",
            "dmg group=0 anim=19", "dmg group=0 anim=24",
            "dmg group=0 anim=15", "dmg group=0 anim=22",
            "dmg group=0 anim=17",
            "ApplyMoveForce(ped,(1.767767,1.767767,5.000000))",
            "ApplyMoveForce(ped,(5.303301,5.303301,5.000000))",
            "ApplyMoveForce(ped,(8.838835,8.838835,5.000000))",
            "ApplyMoveForce(ped,(35.355339,35.355339,5.000000))",
            "GetFatAndMuscleModifier(4)->3.000000",
            "MakeAbortable(taskA,ped,1,event)->0",
            "MakeAbortable(taskA,ped,1,event)->1"},
           {"BadVirtual"},
           "w97 deathanim guard+abort+bone+combo+weapon-matrix",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seed = [&](int32_t weapon, int32_t zone,
                               int32_t dir, bool inflictor) {
                   resetState(side);
                   wr<int32_t>(F.event, 0x24, weapon);
                   wr<int32_t>(F.event, 0x28, zone);
                   wr<uint8_t>(F.event, 0x2C,
                               static_cast<uint8_t>(dir));
                   if (inflictor)
                       wr<void*>(F.event, 0x18, F.other);
               };
               auto run = [&](bool abort) {
                   reinterpret_cast<Fn>(f.fn[3][side])(F.event,
                                                       F.ped, abort);
                   dumpDamageEvent();
               };
               // In-vehicle byte +0x585 bit0 -> 191.
               seed(24, 3, 0, true);
               wr<uint8_t>(F.ped, 0x585, 1);
               run(false);
               // Abort aktif tak bisa -> 191; bisa -> lanjut.
               seed(53, 3, 0, true);
               g_pre.active = 1;
               g_pre.abortable = 0;
               run(true);
               seed(53, 3, 0, true);
               g_pre.active = 1;
               run(true);
               // Abort diminta tapi tak ada task aktif.
               seed(53, 3, 0, true);
               run(true);
               // Flag +0x65 tanpa standing -> 140.
               seed(24, 3, 0, true);
               wr<uint8_t>(F.ped, 0x65, 1);
               run(false);
               // Bone rendah, simplest 207, assoc ada/absen.
               seed(24, 3, 0, true);
               g_pre.boneZ = -1.0f;
               g_pre.simplest = 1;
               g_pre.taskType = 207;
               g_pre.assoc = 1;
               run(false);
               seed(24, 3, 0, true);
               g_pre.boneZ = -1.0f;
               g_pre.simplest = 1;
               g_pre.taskType = 205;
               run(false);
               // Bone rendah tapi tipe lain -> jatuh ke weapon.
               seed(54, 3, 0, true);
               g_pre.boneZ = -1.0f;
               g_pre.simplest = 1;
               g_pre.taskType = 100;
               run(false);
               // Combo fight a=5,b=1 flag 0x20 -> group55
               // anim220 blend16 force1.
               seed(24, 3, 0, true);
               g_pre.fightTask = 1;
               wr<int8_t>(F.fight, 0x38, 5);
               wr<int8_t>(F.fight, 0x39, 1);
               wr<uint16_t>(F.combo, 0x88 + 0x84, 0x20);
               run(false);
               // Melee grup force 0.5/1.5/0 + instant-kill +
               // hitdir>3 (anim tetap 15).
               seed(0, 3, 0, true);
               run(false);
               seed(2, 3, 1, true);
               run(false);
               seed(4, 3, 2, true);
               run(false);
               seed(0, 3, 0, true);
               wr<uint8_t>(F.event, 0x49, 1); // instantKill
               run(false);
               seed(0, 3, 7, true);
               run(false);
               // Melee playerData bit -> force x5; tanpa bit
               // -> stats x3.
               seed(0, 3, 0, true);
               wr<void*>(F.other, 0x540, F.playerData);
               wr<uint8_t>(F.playerData, 0x48, 2);
               run(false);
               seed(0, 3, 0, true);
               wr<void*>(F.other, 0x540, F.playerData);
               run(false);
               // Explosive / gun15 / gunAnim / vehicle /
               // 54 / weapon>54 / default.
               seed(16, 3, 3, true);
               run(false);
               seed(22, 3, 0, true);
               run(false);
               seed(30, 3, 0, true);
               run(false);
               seed(25, 3, 0, true);
               wr<uint8_t>(F.event, 0x49, 1);
               run(false);
               seed(49, 5, 0, true);
               run(false);
               seed(49, 6, 2, true);
               run(false);
               seed(50, 3, 1, true);
               run(false);
               seed(50, 3, 3, true);
               run(false);
               seed(54, 3, 0, true);
               run(false);
               seed(60, 3, 0, true);
               run(false);
               seed(20, 3, 0, true);
               run(false);
               // Cheat x20 weapon mask; inflictor null force
               // tak diterapkan.
               seed(0, 3, 0, true);
               wr<uint8_t>(F.cheats, 0x4B, 1);
               run(false);
               seed(0, 3, 0, false);
               run(false);
           });
}
DT_TEST(wave97, w97_ev_dmganim,
        "_ZN12CEventDamage17ComputeDamageAnimEP4CPedb") {
    using namespace wave97;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_dmg)) return;
    using Fn = void (*)(void*, void*, bool);
    script(c,
           {"GetWeaponInfo(24,1)->weaponInfo",
            "dmg group=9 anim=191", "dmg group=9 anim=24",
            "dmg group=9 anim=25", "dmg group=55 anim=220",
            "dmg group=44 anim=220", "dmg group=44 anim=219",
            "dmg group=0 anim=28", "dmg group=9 anim=173",
            "dmg group=9 anim=182", "dmg group=9 anim=40",
            "dmg group=9 anim=37", "dmg group=9 anim=183",
            "dmg group=9 anim=171", "dmg group=0 anim=192",
            "ApplyMoveForce(ped,(3.535534,3.535534,5.000000))",
            "ApplyMoveForce(ped,(7.071068,7.071068,5.000000))",
            "pd34=125956", "pd34=125956",
            "GetCurrentEvent(intel+0x70)->currEvent",
            "rand()->32768"},
           {"BadVirtual"},
           "w97 dmganim vehicle+bone+hitzone3+gun+timer+rand",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seed = [&](int32_t weapon, int32_t zone,
                               int32_t dir, bool inflictor) {
                   resetState(side);
                   wr<int32_t>(F.event, 0x24, weapon);
                   wr<int32_t>(F.event, 0x28, zone);
                   wr<uint8_t>(F.event, 0x2C,
                               static_cast<uint8_t>(dir));
                   if (inflictor)
                       wr<void*>(F.event, 0x18, F.other);
               };
               auto run = [&](bool abort) {
                   reinterpret_cast<Fn>(f.fn[4][side])(F.event,
                                                       F.ped, abort);
                   dumpDamageEvent();
               };
               // Vehicle: weapon-info tiga varian -> 191.
               seed(24, 3, 0, true);
               wr<uint64_t>(F.ped, 0x584, 0x100);
               wr<void*>(F.ped, 0x708, F.vehicle);
               run(false);
               seed(0, 3, 0, true);
               wr<uint64_t>(F.ped, 0x584, 0x100);
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<int16_t>(F.weaponInfo, 0x22, 0x40);
               run(false);
               seed(0, 3, 0, true);
               wr<uint64_t>(F.ped, 0x584, 0x100);
               wr<void*>(F.ped, 0x708, F.vehicle);
               run(false);
               // Bone rendah fall 207 assoc -> anim24.
               seed(24, 3, 0, true);
               g_pre.boneZ = -1.0f;
               g_pre.simplest = 1;
               g_pre.taskType = 207;
               g_pre.assoc = 1;
               run(false);
               // Hitzone3 use-gun dir1 -> force5 anim25.
               seed(20, 3, 1, true);
               g_pre.useGunTask = 1;
               wr<uint8_t>(F.useGun, 0x18, 5);
               run(false);
               // Hitzone3 heavy weapon24 -> force5 anim24.
               seed(24, 3, 0, true);
               run(false);
               // Hitzone3 health rendah weapon5 -> force5.
               seed(5, 3, 0, true);
               wr<float>(F.ped, 0x6AC, 10.0f);
               run(false);
               // StatMod playerData bit (x2) vs stats (x2):
               // force10, log stats membedakan.
               seed(5, 3, 0, true);
               wr<float>(F.ped, 0x6AC, 10.0f);
               wr<void*>(F.other, 0x540, F.playerData);
               wr<uint8_t>(F.playerData, 0x48, 2);
               run(false);
               seed(5, 3, 0, true);
               wr<float>(F.ped, 0x6AC, 10.0f);
               wr<void*>(F.other, 0x540, F.playerData);
               run(false);
               // Weapon54 inflictor objek -> fall anim24.
               seed(54, 3, 0, true);
               wr<uint8_t>(F.other, 0x5A, 4);
               run(false);
               // Fight b=4 + field550>=5 -> fall anim24.
               seed(20, 3, 0, true);
               g_pre.fightTask = 1;
               wr<int8_t>(F.fight, 0x39, 4);
               wr<int32_t>(F.ped, 0x550, 5);
               run(false);
               // Fall-down lalu combo -> notFall group55.
               seed(5, 3, 0, true);
               wr<float>(F.ped, 0x6AC, 10.0f);
               g_pre.fightTask = 1;
               wr<int8_t>(F.fight, 0x38, 5);
               wr<int8_t>(F.fight, 0x39, 1);
               wr<uint16_t>(F.combo, 0x88 + 0x84, 0x20);
               run(false);
               // Fight combo langsung group44 anim219;
               // use-gun group44 anim220.
               seed(20, 4, 0, true);
               g_pre.fightTask = 1;
               wr<int8_t>(F.fight, 0x38, 4);
               wr<int8_t>(F.fight, 0x39, 0);
               wr<uint16_t>(F.combo, 0x84, 0x10);
               run(false);
               seed(20, 4, 0, true);
               g_pre.useGunTask = 1;
               wr<uint8_t>(F.useGun, 0x18, 5);
               run(false);
               // Gun22 non-player field550>1 / flags / tanpa.
               seed(22, 4, 0, true);
               wr<int32_t>(F.ped, 0x550, 2);
               run(false);
               seed(22, 4, 0, true);
               wr<uint64_t>(F.ped, 0x584, 0x4000000ULL);
               run(false);
               seed(22, 5, 1, true);
               run(false);
               // Gun31 player timer jalan / kedaluwarsa.
               seed(31, 4, 0, true);
               g_pre.isPlayerPed = 1;
               wr<int32_t>(F.ped, 0x550, 2);
               wr<void*>(F.ped, 0x540, F.playerData);
               run(false);
               seed(31, 4, 0, true);
               g_pre.isPlayerPed = 1;
               wr<int32_t>(F.ped, 0x550, 2);
               wr<void*>(F.ped, 0x540, F.playerData);
               wr<uint32_t>(F.playerData, 0x34, 999999);
               run(false);
               // Player-timer weapon40 -> weaponAnim zone8;
               // timer kedaluwarsa -> 191.
               seed(40, 8, 3, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               run(false);
               seed(40, 8, 3, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               wr<uint32_t>(F.playerData, 0x34, 999999);
               run(false);
               // Weapon-anim jauh: dir2/health/dir1.
               seed(10, 4, 2, true);
               run(false);
               seed(20, 4, 2, true);
               run(false);
               seed(10, 4, 0, true);
               wr<float>(F.event, 0x40, 15.0f);
               wr<float>(F.event, 0x44, 10.0f);
               run(false);
               seed(10, 4, 1, true);
               run(false);
               // Current-event sama -> rand ulang zone4/5;
               // zone6/7/3/9 tanpa current.
               seed(40, 4, 0, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               g_pre.current = 1;
               wr<int32_t>(F.currEvent, 0x34, 184);
               g_pre.randSeq[0] = 0;
               run(false);
               seed(40, 5, 0, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               g_pre.current = 1;
               wr<int32_t>(F.currEvent, 0x34, 172);
               g_pre.randSeq[0] = 32768;
               g_pre.randSeq[1] = 0;
               run(false);
               seed(40, 6, 2, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               run(false);
               seed(40, 7, 1, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               run(false);
               seed(40, 3, 3, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               run(false);
               seed(40, 9, 1, true);
               g_pre.isPlayerPed = 1;
               wr<void*>(F.ped, 0x540, F.playerData);
               run(false);
               // Abort akhir tak bisa -> anim192; bisa -> tetap.
               seed(10, 4, 1, true);
               g_pre.active = 1;
               g_pre.abortable = 0;
               run(true);
               seed(10, 4, 1, true);
               g_pre.active = 1;
               run(true);
           });
}
DT_TEST(wave97, w97_ev_pedcollped,
        "_ZN13CEventHandler34ComputePedCollisionWithPedResponseEP6CEventP5CTaskS3_") {
    using namespace wave97;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_coll)) return;
    using Fn = void (*)(void*, void*, void*, void*);
    script(c,
           {"GetSimplestActiveTask(intelB+0x8)->null",
            "GetPedsGroup(ped)->grp", "GetPedsGroup(ped)->null",
            "GetPedsGroup(other)->grp",
            "GetPedsGroup(other)->grp2",
            "GetPedsGroup(other)->null",
            "GetLeader(grp+0x10)->other",
            "GetLeader(grp+0x10)->ped",
            "GetLeader(grp+0x10)->null",
            "GetLeader(grp2+0x10)->null",
            "otherFlags58c=0x80000000", "pedFlags58c=0x80000000",
            "IsPlayer(other)->1", "IsPlayer(other)->0",
            "GetMoveStateFromGoToTask(intel)->0",
            "GetMoveStateFromGoToTask(intel)->1",
            "FindTaskByType(intel,1207)->null",
            "FindTaskByType(intel,1207)->taskA",
            "FindActiveTaskByType(intel+0x8,917)->null",
            "FindActiveTaskByType(intel+0x8,917)->entB",
            "FindTaskByType(intel,900)->null",
            "FindTaskByType(intel,900)->fight",
            "FindTaskByType(intel,907)->null",
            "FindTaskByType(intel,907)->useGun",
            "Normalise((0.000000,-1.000000,0.000000))",
            "EvasiveStepCtor(arena0,other,(0.000000,-1.000000,"
            "0.000000))",
            "EvasiveStepCtor(arena1,other,(0.000000,-1.000000,"
            "0.000000))",
            "LookAt(ik,CompPedCollPedResp,ped,other,2000,5,null,"
            "1,0.250000,500,3,0)",
            "arena0fields vtbl=vtblSay+16 f10=-65508 f14=0",
            "ComputeRouteRoundEntityBoundingBox(ped,other,"
            "(1.000000,2.000000,3.000000),0)",
            "FollowPointRouteCtor(arena0,4,route[4660,5],0,"
            "1.750000,0.875000,0,1,1)",
            "IsGoToTask(taskA)->1", "IsGoToTask(taskA)->0",
            "ComputeEntityHitSide(other,ped)->3",
            "FallAndGetUpCtor(arena0,3,0)",
            "HitResponseCtor(arena1,3)",
            "NewTask(40)->arena0", "NewTask(80)->arena0",
            "NewTask(48)->arena0", "NewTask(48)->arena1",
            "NewTask(32)->arena1", "TaskSimpleCtor(arena0)",
            "TaskSimpleCtor(arena1)",
            "rand()->0", "rand()->1000000000",
            "rand()->1500000000",
            "state resp=sentinel say=sentinel",
            "state resp=null say=sentinel",
            "state resp=null say=arena0",
            "state resp=arena0 say=sentinel",
            "state resp=arena0 say=arena1",
            "state resp=arena1 say=arena0"},
           {"BadVirtual"},
           "w97 pedcollped grup+gang+move-matrix+fall+route",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seed = [&](int32_t move, int32_t otherMove) {
                   resetState(side);
                   wr<void*>(F.event, 0x18, F.other);
                   wr<int16_t>(F.event, 0x38,
                               static_cast<int16_t>(move));
                   wr<int16_t>(F.event, 0x3A,
                               static_cast<int16_t>(otherMove));
                   wr<float>(F.taskA, 0x14, 1.0f);
                   wr<float>(F.taskA, 0x18, 2.0f);
                   wr<float>(F.taskA, 0x1C, 3.0f);
                   wr<void*>(F.taskA, 0x20, F.entB);
               };
               auto geom = [&](float ox, float oy, float ofx,
                               float ofy) {
                   wr<float>(F.matOther, 0x30, ox);
                   wr<float>(F.matOther, 0x34, oy);
                   wr<float>(F.matOther, 0x10, ofx);
                   wr<float>(F.matOther, 0x14, ofy);
               };
               auto run = [&]() {
                   reinterpret_cast<Fn>(f.fn[5][side])(
                       F.handler, F.event, nullptr, F.taskA);
                   dumpHandler();
               };
               // Other null: diam total.
               seed(2, 2);
               wr<void*>(F.event, 0x18, nullptr);
               run();
               // Grup sama, other leader: flag other, gang
               // check kosong, evasive.
               seed(1, 1);
               g_pre.groupPed = 1;
               g_pre.groupOther = 1;
               g_pre.leaderGrp = 2;
               run();
               // Grup sama, ped leader, moveState!=1: flag
               // ped, resp null.
               seed(1, 1);
               g_pre.groupPed = 1;
               g_pre.groupOther = 1;
               g_pre.leaderGrp = 1;
               run();
               // Grup sama ped leader moveState1 + gang
               // dist-update penuh: resp null.
               seed(1, 1);
               g_pre.groupPed = 1;
               g_pre.groupOther = 1;
               g_pre.leaderGrp = 1;
               g_pre.moveState = 1;
               g_pre.findGang = 1;
               g_pre.find917 = 1;
               g_pre.find900 = 1;
               g_pre.findSeek = 1;
               run();
               // Grup, other player: say saja resp null.
               seed(0, 0);
               g_pre.groupPed = 1;
               g_pre.isPlayerOther = 1;
               run();
               dumpArena(0);
               // Grup otherGrp null: move!=1 resp null;
               // move1 evasive.
               seed(0, 0);
               g_pre.groupPed = 1;
               run();
               seed(1, 0);
               g_pre.groupPed = 1;
               run();
               // Grup beda rand penuh: look / say / tanpa /
               // gate pertama.
               seed(1, 0);
               g_pre.groupPed = 1;
               g_pre.groupOther = 2;
               run();
               seed(1, 0);
               g_pre.groupPed = 1;
               g_pre.groupOther = 2;
               g_pre.randSeq[1] = 1000000000;
               run();
               seed(1, 0);
               g_pre.groupPed = 1;
               g_pre.groupOther = 2;
               g_pre.randSeq[1] = 1500000000;
               run();
               seed(1, 0);
               g_pre.groupPed = 1;
               g_pre.groupOther = 2;
               g_pre.randSeq[0] = 1000000000;
               run();
               // Move4 other<=1: tak depan look+say;
               // depan route goto; depan tanpa goto say.
               seed(4, 1);
               run();
               seed(4, 0);
               geom(7.0f, 10.0f, 0.0f, -1.0f);
               g_pre.goTo = 1;
               run();
               seed(4, 1);
               geom(7.0f, 10.0f, 0.0f, -1.0f);
               run();
               // Move4 other4: route+look+say; dotOther>0
               // diam; tak depan facing look+say.
               seed(4, 4);
               geom(7.0f, 10.0f, 0.0f, -1.0f);
               g_pre.goTo = 1;
               run();
               seed(4, 4);
               run();
               seed(4, 4);
               geom(7.0f, 6.0f, 0.0f, 1.0f);
               run();
               // Move6/7 other6/7: fall / say+look+hit /
               // tak depan facing say+look / dua dot buruk
               // diam.
               seed(6, 7);
               geom(7.0f, 10.0f, 0.0f, -1.0f);
               wr<float>(F.pedStats, 0x2C, 2.0f);
               wr<float>(F.otherStats, 0x2C, 3.0f);
               run();
               seed(6, 6);
               geom(7.0f, 10.0f, 0.0f, -1.0f);
               wr<float>(F.pedStats, 0x2C, 1.0f);
               run();
               seed(7, 6);
               geom(7.0f, 6.0f, 0.0f, 1.0f);
               run();
               seed(6, 7);
               run();
               // Move<=1 other4/6/7 facing: fall / other4
               // say+look / hit.
               seed(1, 6);
               geom(7.0f, 6.0f, 0.0f, 1.0f);
               wr<float>(F.pedStats, 0x2C, 2.0f);
               wr<float>(F.otherStats, 0x2C, 3.0f);
               run();
               seed(1, 4);
               geom(7.0f, 6.0f, 0.0f, 1.0f);
               run();
               seed(0, 7);
               geom(7.0f, 6.0f, 0.0f, 1.0f);
               wr<float>(F.pedStats, 0x2C, 1.0f);
               run();
               // Other<=1 move6 facing: say+look+hit.
               seed(6, 0);
               geom(7.0f, 6.0f, 0.0f, 1.0f);
               run();
               // Default diam resp null.
               seed(0, 0);
               run();
           });
}
