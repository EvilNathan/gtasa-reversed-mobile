// Differential A/B wave 94: upgrade parsial gelombang 64 --
// penutup kantong CEventHandler wave92-93: 5
// Compute*Response terakhir terkecil sebelum lompatan
// ke ComputeVehicleCollisionResponse 1204
// (5 simbol, 4544 byte:
// ComputePedEnteredVehicleResponse 716,
// ComputeSpecialResponse 792,
// ComputeVehicleOnFireResponse 808,
// ComputeVehicleDamageResponse 1104,
// ComputeShotFiredResponse 1124).
// HEAD 01ed435 (wave93), verified 12.636/18.265.
// Ukuran: 716+792+808+1104+1124 = 4544.
//
// Audit ulang (dihitung dari ledger + regex DT_TEST
// gen_includes.py, klaim berkualifikasi alamat dihitung
// per baris, + status-overrides.csv saat file ini
// ditulis): sisa belum-terklaim 1.502 baris / 1.478 nama
// unik, semuanya `reversed`; sesudah file ini 1.497 /
// 1.473. Kelima simbol ini adalah baris CEventHandler
// belum-terklaim terkecil yang tersisa (16 baris;
// berikutnya ComputeVehicleCollisionResponse 1204).
// Di proposals/fclass/events.md +
// library2/08-events-sisa.md dua di antaranya parsial
// tier B (Special, VehicleOnFire) dan tiga tier C
// "tidak" (PedEnteredVehicle, VehicleDamage,
// ShotFired), semuanya dengan alasan generik pra-
// GOT-recorder yang sama seperti wave92-93 ("respons
// yang intinya ped/vehicle/world/anim hidup" /
// "sebagian cabang saja terisolasi; cabang lain
// menyentuh intel/group/wanted/IK/audio/player
// global"). Alasan itu gugur oleh infra wave37-93 untuk
// kelimanya: badan hanya membaca field
// event/handler/ped/vehicle/entered/attacker fabrikasi,
// bercabang atas guard/taskType/flag/preset sink, dan
// memanggil sink ctor/player/mission/driver/intel yang
// semuanya panggilan PLT biasa. Hal yang dulu tampak
// menghalangi dinilai ulang eksplisit: (1) std::rand
// (PedEnteredVehicle, dan dir knock-off di
// VehicleOnFire) adalah panggilan PLT `rand` biasa --
// slot GOT kedua DSO diganti perekam preset, jadi
// delay 300+rand%300 dan dir deterministik dibandingkan
// persis; (2) FindPlayerPed (Special, VehicleDamage)
// diganti perekam preset yang mengembalikan ped player
// fabrikasi/null, dan PosOf membaca pos/mat fabrikasi
// player itu; (3) task inline tanpa ctor out-of-line
// (attractor Run/Sprint di Special, CarDriveMission
// FleeScene/KillPed, LeaveAnyCar di VehicleOnFire)
// menulis vtable+field ke arena -- global _ZTV*
// dialihkan lewat slot GOT ke buffer fabrikasi per sisi
// dan isi arena dibandingkan field demi field; (4)
// cabang bike VehicleOnFire memanggil sibling
// ComputeKnockOffBikeResponse internal yang TIDAK
// dipatch dan jalan asli di kedua sisi dengan sink
// perekam yang sama (preseden HighAnger wave92; di
// orig badannya terpisah 1744 byte dan TIDAK diklaim
// di sini) -- event knock-off stack yang dibuatnya
// dimodelkan perekam ctor-nya (menulis vehicle +0x48,
// dir +0x40, knockType +0x42, field +0x30=7,
// dragging +0x38 preset ke buffer stack; layout itu
// yang dibaca badan sibling sendiri), virtual
// GetEventType slot +0x10 dan GetSourceEntity slot
// +0x58 diganti vtable fabrikasi, slot lain menunjuk
// perekam BadVirtual. Sink wajib diganti perekam
// preset lewat slot GOT di kedua DSO (kandidat nama
// mangled ledger + awalan "rev_" untuk sisi rev; ctor
// C1/C2 dicoba dua-duanya kecuali attractor yang
// memakai C1 dan C2 sebagai dua sink berbeda; semua
// slot yang ditemukan dipatch) dan global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi
// per sisi. Setup per case hanya mematch sink/global
// mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Klaim hanya simbol yang
// dipanggil literal pada cabang pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-93 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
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
// gate/skeleton kecil wave61-93, dtor 4/8-byte + D0/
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
// ComputeVehicleCollisionResponse 1204,
// ComputeBuildingCollisionResponse 1308,
// ComputeGunAimedAtResponse 1376,
// ComputePlayerCollisionWithPedResponse 1508,
// ComputeKnockOffBikeResponse 1744 sebagai klaim
// sendiri -- pola yang sama, kandidat gelombang
// berikutnya sebelum CCredits 24804).
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CTask::operator new perekam mengembalikan slot arena
// fabrikasi berurutan (ukuran dicatat, isi tidak
// ditulis perekam; badan menulis vtable/field inline
// ke arena dan itu dibandingkan), FindPlayerPed
// mengembalikan player fabrikasi/null preset,
// GetTaskDuck mengembalikan task fabrikasi/null preset,
// GetPedsGroup mengembalikan group fabrikasi/null
// preset, ctor knock-off penuh menulis field event
// stack seperti di atas, dan rand perekam
// mengembalikan preset tanpa menyentuh state libc.
// Perekam lain (ctor task, IsPlayer, IsTypeMelee,
// IsDriver, IsPlayerOnAMission, InterestingEvents::Add,
// SetPedSafePosition/SetPedOutCar/CalcForcesAndAnims,
// AddTask sequence, EventGroup::Add) hanya mencatat
// argumen persis (pointer ditag nama fabrikasinya
// termasuk interior ped/driver weapon + intel+0xC8,
// vektor dibaca nilainya) dan mengembalikan preset.
// Tidak ada ped/vehicle/event/task/player/group hidup:
// semua yang disentuh badan adalah log perekam +
// storage fabrikasi (handler m_pPed +0x00/
// m_pTaskEventResponse +0x40, event vtable +0x00/
// taskType +0x0E/target +0x18/+0x20/door +0x28, ped
// intel +0x538/flags +0x584/wanted +0x589/health
// +0x6AC/vehicle +0x708/type +0x720/weapon slot
// +0x8DC/weapon +0x730/createdBy +0x548/heading
// +0x6C4/pos +0x14/mat +0x18/collision +0x28, vehicle
// driver +0x5A0..+0x5B8/health +0x4C0/type +0x734/
// +0x738/speed +0xB4/vel +0x68, intel sequence idx
// +0x164). Perilaku di seberang sink (isi ctor task,
// anim, player/group sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: cabang group sibling
// knock-off (GetPedsGroup preset null; bukan badan
// VehicleOnFire), cabang eventType 8/9 sibling itu
// (event VehicleOnFire bukan keduanya), PosOf player
// null (menderef tanpa guard), dan event null
// (kelima badan menderef event tanpa guard).
//
// Klaim file ini: 5 simbol, 5 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.502 baris /
// 1.478 nama unik; sesudah file ini 1.497 baris /
// 1.473 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w94_ev_entered    ComputePedEnteredVehicleResponse
//                     0x456598
//   w94_ev_special    ComputeSpecialResponse 0x4590D4
//   w94_ev_onfire     ComputeVehicleOnFireResponse
//                     0x4588B4
//   w94_ev_vehdamage  ComputeVehicleDamageResponse
//                     0x458C84
//   w94_ev_shotfired  ComputeShotFiredResponse 0x455AD0
//
// Cakupan cabang:
// - Entered: vehicle/entered null, flag inVehicle mati,
//   tipe kendaraan 15 smart-flee tanpa interesting,
//   200/asing, 0x451 player/bukan, 0x2D8 destroy,
//   0x3E8 kill misi/melee dua arah + leave-flee rand,
//   0x3EB player+misi leave-flee / scream, 0x2C0
//   leave-car rand, 0x2D1 leave-flee, 0x2D2 wander
//   rand, door diteruskan.
// - Special: 200/0x451/asing, attractor 0x102 C1 /
//   0x105 Run / 0x106 Sprint (vtable+field arena),
//   0x2C0 vehicle null/ada, 0x2D1 leave-flee pos player,
//   0x2D2 wander, 0x2D6 drive-mission null-vehicle
//   quirk, 0x38E smart-flee-point pos player, 0x38F
//   smart-flee global dist, 0x3E8 kill, 0x44D arrest,
//   player null pada kill/smart-flee.
// - OnFire: vehicle null, health<=0+flag die, flag
//   mati jatuh ke switch, leave-any inline (vtable+
//   field), sequence 0x2D1/0x2D2, 0x2D6 driver/bukan/
//   myVehicle null, 0x38D flee, 0x38F smart-flee
//   myVehicle/null, asing, dan cabang bike knock-off
//   sibling asli: occupant cocok/tidak, safe-pos
//   true (fall+group null+dragging) / false (collision
//   off), health>0 fall / health<=0 die anim fallback
//   dir rand, tipe bike 9 dan 2.
// - VehDamage: myVehicle null/beda, asing, attacker
//   null per cabang, attacker ped vs kendaraan (driver
//   +0x5A0), 0x3E8 kill/drive/smart-flee, 0x407
//   road-rage, 0x451 criminal player/bukan/attackerPed
//   null, 0x2D9 source=player+misi flee-scene /
//   source lain kill-mission / tanpa misi, 0x2D1
//   leave-flee pos ped, 0x2D6 driver/bukan, 0x2D7
//   sequence idx -1/5.
// - ShotFired: firedBy null, 200/asing, 0x398 turn,
//   0x403 stealth, 0x1AB duck, 0x19F duck intel
//   ada/absen, 0x3E8 tipe sama return / kill misi /
//   flee-any wanted+cop / drive-mission / smart-flee,
//   0x451 tipe sama/player return / criminal /
//   smart-flee melee, 0x38F smart-flee away, 0x2D6
//   driver/bukan/vehicle null.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di
// luar kandidat, termasuk `rand`, _ZTV* inline, dan
// g_InterestingEvents), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti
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

namespace wave94 {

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
    alignas(16) unsigned char grp[0x40];
    alignas(16) unsigned char interesting[0x40];
    alignas(16) unsigned char mat[0x40];
    alignas(16) unsigned char matB[0x40];
    alignas(16) unsigned char matC[0x40];
    alignas(16) unsigned char sentinel[0x40];
    alignas(16) unsigned char vtblRun[0x40];
    alignas(16) unsigned char vtblSprint[0x40];
    alignas(16) unsigned char vtblFleeScene[0x40];
    alignas(16) unsigned char vtblKillMission[0x40];
    alignas(16) unsigned char vtblLeaveAny[0x40];
    alignas(16) unsigned char arena[8][0xA0];
    alignas(16) unsigned char modelInfo[0x100];
    alignas(16) unsigned char mobileSettings[0xC0];
    alignas(16) unsigned char taskSequences[0x250];
    void* eventVtable[16];
    float smartDist;
    int32_t smartTime;
    int32_t smartPeriod;
    float smartThr;
    int32_t fleeTime;
    int32_t fleePeriod;
    float fleeThr;
    int32_t fleeAnyShoot;
    int32_t fleeAnyRecover;
    float fleeAnySteal;
    float headingFrac;
    float headingTol;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t isPlayer = 0;
    int32_t meleePed = 0;
    int32_t meleeOther = 0;
    int32_t player = 1; // FindPlayerPed -> entA
    int32_t source = 1; // GetSourceEntity: 1 entA, 2 entB, 0 null
    int32_t eventType = 79;
    int32_t randVal = 0;
    int32_t isDriver = 0;
    int32_t mission = 0;
    int32_t duck = 0; // GetTaskDuck -> entC
    int32_t safePos = 1;
    int32_t fallAnim = 9;
    int32_t group = 0;    // GetPedsGroup -> grp
    int32_t dragging = 0; // knock-off +0x38 -> entB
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
    if (p == F.entA) return "entA";
    if (p == F.entB) return "entB";
    if (p == F.entC) return "entC";
    if (p == F.intel) return "intel";
    if (p == F.intel + 0xC8) return "intel+0xc8";
    if (p == F.grp) return "grp";
    if (p == F.interesting) return "interesting";
    if (p == F.mat) return "mat";
    if (p == F.matB) return "matB";
    if (p == F.matC) return "matC";
    if (p == F.sentinel) return "sentinel";
    if (p == F.vtblRun + 0x10) return "vtblRun+16";
    if (p == F.vtblSprint + 0x10) return "vtblSprint+16";
    if (p == F.vtblFleeScene + 0x10) return "vtblFleeScene+16";
    if (p == F.vtblKillMission + 0x10) return "vtblKillMission+16";
    if (p == F.vtblLeaveAny + 0x10) return "vtblLeaveAny+16";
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
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
int32_t rec_EventType(void* obj) {
    out("GetEventType(" + tagPtr(obj) + ")->" + num(g_pre.eventType));
    return g_pre.eventType;
}
void* rec_SourceEntity(void* obj) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.source == 1 ? (void*)F.entA
              : g_pre.source == 2 ? (void*)F.entB
                                  : nullptr;
    out("GetSourceEntity(" + tagPtr(obj) + ")->" + tagPtr(r));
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
    out("NewTask(" + num((long long)size) + ")->" + tagPtr(slot));
    return slot;
}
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
int32_t rec_IsPlayer(void* ped) {
    out("IsPlayer(" + tagPtr(ped) + ")->" + num(g_pre.isPlayer));
    return g_pre.isPlayer;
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
void* rec_FindPlayerPed(int32_t idx) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.player ? (void*)F.entA : nullptr;
    out("FindPlayerPed(" + num(idx) + ")->" + tagPtr(r));
    return r;
}
void* rec_LeaveCarCtor(void* t, void* v, int32_t door, int32_t a,
                       bool b, bool c) {
    out("LeaveCarCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        num(door) + "," + num(a) + "," + num(b ? 1 : 0) + "," +
        num(c ? 1 : 0) + ")");
    return t;
}
void* rec_LeaveCarAndFleeCtor(void* t, void* v, const Vec3* pos,
                              int32_t door, int32_t a, bool b) {
    out("LeaveCarAndFleeCtor(" + tagPtr(t) + "," + tagPtr(v) +
        "," + (pos ? vnum(*pos) : std::string("null")) + "," +
        num(door) + "," + num(a) + "," + num(b ? 1 : 0) + ")");
    return t;
}
void* rec_LeaveCarAndWanderCtor(void* t, void* v, int32_t door,
                                int32_t a, bool b) {
    out("LeaveCarAndWanderCtor(" + tagPtr(t) + "," + tagPtr(v) +
        "," + num(door) + "," + num(a) + "," + num(b ? 1 : 0) +
        ")");
    return t;
}
void* rec_DestroyCarCtor(void* t, void* v, uint32_t a, uint32_t b,
                         uint32_t c) {
    out("DestroyCarCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        num(a) + "," + num(b) + "," + num(c) + ")");
    return t;
}
void* rec_ScreamCtor(void* t, void* v, int32_t door) {
    out("ScreamInCarCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        num(door) + ")");
    return t;
}
void rec_InterestingAdd(void* self, int32_t type, void* ent) {
    out("InterestingAdd(" + tagPtr(self) + "," + num(type) + "," +
        tagPtr(ent) + ")");
}
int32_t rec_IsMission() {
    out("IsPlayerOnAMission()->" + num(g_pre.mission));
    return g_pre.mission;
}
int32_t rec_Rand() {
    out("rand()->" + num(g_pre.randVal));
    return g_pre.randVal;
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
void* rec_DriveMissionCtor(void* t, void* v, void* target,
                           int32_t style, int32_t a, float speed) {
    out("DriveMissionCtor(" + tagPtr(t) + "," + tagPtr(v) + "," +
        tagPtr(target) + "," + num(style) + "," + num(a) + "," +
        fnum(speed) + ")");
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
void* rec_ArrestCtor(void* t, void* ped) {
    out("ArrestPedCtor(" + tagPtr(t) + "," + tagPtr(ped) + ")");
    return t;
}
void* rec_TurnFaceCtor(void* t, void* ent, float a, float b) {
    out("TurnToFaceCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        fnum(a) + "," + fnum(b) + ")");
    return t;
}
void* rec_StealthCtor(void* t, void* ped) {
    out("StealthKillCtor(" + tagPtr(t) + "," + tagPtr(ped) + ")");
    return t;
}
void* rec_RoadRageCtor(void* t, void* ped) {
    out("RoadRageCtor(" + tagPtr(t) + "," + tagPtr(ped) + ")");
    return t;
}
void* rec_UseSequenceCtor(void* t, int32_t idx) {
    out("UseSequenceCtor(" + tagPtr(t) + "," + num(idx) + ")");
    return t;
}
int32_t rec_IsDriver(void* v, void* ped) {
    out("IsDriver(" + tagPtr(v) + "," + tagPtr(ped) + ")->" +
        num(g_pre.isDriver));
    return g_pre.isDriver;
}
void* rec_SequenceCtor(void* t) {
    out("SequenceCtor(" + tagPtr(t) + ")");
    return t;
}
void rec_SeqAdd(void* seq, void* task) {
    out("SeqAdd(" + tagPtr(seq) + "," + tagPtr(task) + ")");
}
void* rec_TaskComplexCtor(void* t) {
    out("TaskComplexCtor(" + tagPtr(t) + ")");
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
    // Model layout event stack yang dibaca sibling sendiri.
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
void* rec_GetPedsGroup(void* ped) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.group ? (void*)F.grp : nullptr;
    out("GetPedsGroup(" + tagPtr(ped) + ")->" + tagPtr(r));
    return r;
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
        "," + num(b ? 1 : 0) + ")->other");
    return event;
}
void rec_DraggedDtor(void* buf) {
    out("DraggedOutCarDtor(" + tagPtr(buf) + ")");
}

void resetState(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    for (int i = 0; i < 16; ++i)
        F.eventVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
    F.eventVtable[2] =
        reinterpret_cast<void*>(&rec_EventType); // +0x10
    F.eventVtable[11] =
        reinterpret_cast<void*>(&rec_SourceEntity); // +0x58
    wr<void*>(F.handler, 0x00, F.ped);
    wr<void*>(F.handler, 0x40, F.sentinel);
    wr<void*>(F.event, 0x00, F.eventVtable);
    wr<void*>(F.ped, 0x538, F.intel);
    wr<float>(F.vehicle, 0xB4, 12.5f);
    // PosOf membaca mat+0x30 bila m_pMat (+0x18) ada.
    wr<void*>(F.vehicle, 0x18, F.mat);
    wr<float>(F.mat, 0x30, 1.0f);
    wr<float>(F.mat, 0x34, 2.0f);
    wr<float>(F.mat, 0x38, 3.0f);
    wr<void*>(F.entA, 0x18, F.matB);
    wr<float>(F.matB, 0x30, 4.0f);
    wr<float>(F.matB, 0x34, 5.0f);
    wr<float>(F.matB, 0x38, 6.0f);
    wr<void*>(F.ped, 0x18, F.matC);
    wr<float>(F.matC, 0x30, 7.0f);
    wr<float>(F.matC, 0x34, 8.0f);
    wr<float>(F.matC, 0x38, 9.0f);
    // ForwardOf(ped) membaca mat+0x10.
    wr<float>(F.matC, 0x10, 0.0f);
    wr<float>(F.matC, 0x14, 1.0f);
    wr<float>(F.matC, 0x18, 0.0f);
    F.smartDist = 61.5f;
    F.smartTime = 4321;
    F.smartPeriod = 777;
    F.smartThr = 2.25f;
    F.fleeTime = 3333;
    F.fleePeriod = 444;
    F.fleeThr = 1.25f;
    F.fleeAnyShoot = 111;
    F.fleeAnyRecover = 222;
    F.fleeAnySteal = 3.5f;
    F.headingFrac = 0.25f;
    F.headingTol = 0.75f;
    wr<void*>(F.vehicle, 0x4A8, F.modelInfo);
    wr<void*>(F.taskSequences, 5 * 0x70 + 0x20, F.entC);
}
void seedBase(int side) { resetState(side); }

void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state resp=" + tagPtr(rd<void*>(F.handler, 0x40)));
}
void dumpArena(int idx) {
    Fixture& F = g_fix[g_side];
    out("arena" + num(idx) + "fields vtbl=" +
        tagPtr(rd<void*>(F.arena[idx], 0x00)) +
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

constexpr uint32_t kM_entered = 1u << 0;
constexpr uint32_t kM_special = 1u << 1;
constexpr uint32_t kM_onfire = 1u << 2;
constexpr uint32_t kM_vehdmg = 1u << 3;
constexpr uint32_t kM_shot = 1u << 4;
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
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_SmartFleeCtor), kM_all},
    {"_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif",
     "_ZN22CTaskComplexFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_FleeCtor), kM_onfire},
    {"_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif",
     "_ZN24CTaskComplexFleeAnyMeansC2EP7CEntitybfiiifif",
     reinterpret_cast<void*>(&rec_FleeAnyCtor), kM_shot},
    {"_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     "_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji",
     reinterpret_cast<void*>(&rec_KillCtor),
     kM_entered | kM_special | kM_vehdmg | kM_shot},
    {"_ZN24CTaskComplexKillCriminalC1EP4CPedb",
     "_ZN24CTaskComplexKillCriminalC2EP4CPedb",
     reinterpret_cast<void*>(&rec_KillCriminalCtor),
     kM_entered | kM_vehdmg | kM_shot},
    {"_ZN15CTaskSimpleDuckC1Ehts",
     "_ZN15CTaskSimpleDuckC2Ehts",
     reinterpret_cast<void*>(&rec_DuckCtor), kM_shot},
    {"_ZNK16CPedIntelligence11GetTaskDuckEb", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskDuck), kM_shot},
    {"_ZNK4CPed8IsPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_IsPlayer),
     kM_entered | kM_vehdmg | kM_shot},
    {"_ZNK7CWeapon11IsTypeMeleeEv", nullptr,
     reinterpret_cast<void*>(&rec_IsTypeMelee),
     kM_entered | kM_vehdmg | kM_shot},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed),
     kM_special | kM_vehdmg},
    {"_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb",
     "_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb",
     reinterpret_cast<void*>(&rec_LeaveCarCtor),
     kM_entered | kM_special},
    {"_ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib",
     "_ZN27CTaskComplexLeaveCarAndFleeC2EP8CVehicleRK7CVectoriib",
     reinterpret_cast<void*>(&rec_LeaveCarAndFleeCtor),
     kM_entered | kM_special | kM_vehdmg},
    {"_ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib",
     "_ZN29CTaskComplexLeaveCarAndWanderC2EP8CVehicleiib",
     reinterpret_cast<void*>(&rec_LeaveCarAndWanderCtor),
     kM_entered | kM_special},
    {"_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj",
     "_ZN22CTaskComplexDestroyCarC2EP8CVehiclejjj",
     reinterpret_cast<void*>(&rec_DestroyCarCtor), kM_entered},
    {"_ZN32CTaskComplexScreamInCarThenLeaveC1EP8CVehiclei",
     "_ZN32CTaskComplexScreamInCarThenLeaveC2EP8CVehiclei",
     reinterpret_cast<void*>(&rec_ScreamCtor), kM_entered},
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_InterestingAdd),
     kM_entered | kM_onfire},
    {"_ZN11CTheScripts18IsPlayerOnAMissionEv", nullptr,
     reinterpret_cast<void*>(&rec_IsMission),
     kM_entered | kM_vehdmg},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_entered | kM_onfire},
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb",
     nullptr, reinterpret_cast<void*>(&rec_AttractorC1),
     kM_special},
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb",
     nullptr, reinterpret_cast<void*>(&rec_AttractorC2),
     kM_special},
    {"_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif",
     "_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif",
     reinterpret_cast<void*>(&rec_DriveMissionCtor),
     kM_special | kM_onfire | kM_vehdmg | kM_shot},
    {"_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi",
     "_ZN26CTaskComplexSmartFleePointC2ERK7CVectorbfi",
     reinterpret_cast<void*>(&rec_SmartFleePointCtor),
     kM_special},
    {"_ZN21CTaskComplexArrestPedC1EP4CPed",
     "_ZN21CTaskComplexArrestPedC2EP4CPed",
     reinterpret_cast<void*>(&rec_ArrestCtor), kM_special},
    {"_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff",
     "_ZN35CTaskComplexTurnToFaceEntityOrCoordC2EP7CEntityff",
     reinterpret_cast<void*>(&rec_TurnFaceCtor), kM_shot},
    {"_ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed",
     "_ZN32CTaskComplexKillPedOnFootStealthC2EP4CPed",
     reinterpret_cast<void*>(&rec_StealthCtor), kM_shot},
    {"_ZN20CTaskComplexRoadRageC1EP4CPed",
     "_ZN20CTaskComplexRoadRageC2EP4CPed",
     reinterpret_cast<void*>(&rec_RoadRageCtor), kM_vehdmg},
    {"_ZN23CTaskComplexUseSequenceC1Ei",
     "_ZN23CTaskComplexUseSequenceC2Ei",
     reinterpret_cast<void*>(&rec_UseSequenceCtor), kM_vehdmg},
    {"_ZNK8CVehicle8IsDriverEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_IsDriver),
     kM_entered | kM_onfire | kM_vehdmg | kM_shot},
    {"_ZN20CTaskComplexSequenceC1Ev",
     "_ZN20CTaskComplexSequenceC2Ev",
     reinterpret_cast<void*>(&rec_SequenceCtor), kM_onfire},
    {"_ZN20CTaskComplexSequence7AddTaskEP5CTask", nullptr,
     reinterpret_cast<void*>(&rec_SeqAdd), kM_onfire},
    {"_ZN12CTaskComplexC2Ev", "_ZN12CTaskComplexC1Ev",
     reinterpret_cast<void*>(&rec_TaskComplexCtor), kM_onfire},
    {"_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     "_ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     reinterpret_cast<void*>(&rec_DieCtor), kM_onfire},
    {"_ZN18CEventKnockOffBikeC1Ev",
     "_ZN18CEventKnockOffBikeC2Ev",
     reinterpret_cast<void*>(&rec_KnockOffDefaultCtor),
     kM_onfire},
    {"_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
     "_ZN18CEventKnockOffBikeC2EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
     reinterpret_cast<void*>(&rec_KnockOffFullCtor), kM_onfire},
    {"_ZN18CEventKnockOffBikeD1Ev",
     "_ZN18CEventKnockOffBikeD2Ev",
     reinterpret_cast<void*>(&rec_KnockOffDtor), kM_onfire},
    {"_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed",
     nullptr, reinterpret_cast<void*>(&rec_SetSafePos),
     kM_onfire},
    {"_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_SetOutCar), kM_onfire},
    {"_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed",
     nullptr, reinterpret_cast<void*>(&rec_CalcForces),
     kM_onfire},
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_GetPedsGroup), kM_onfire},
    {"_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi",
     "_ZN24CTaskComplexFallAndGetUpC2E11AnimationId12AssocGroupIdi",
     reinterpret_cast<void*>(&rec_FallAndGetUpCtor), kM_onfire},
    {"_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb",
     "_ZN19CEventDraggedOutCarC2EPK8CVehiclePK4CPedb",
     reinterpret_cast<void*>(&rec_DraggedCtor), kM_onfire},
    {"_ZN11CEventGroup3AddER6CEventb", nullptr,
     reinterpret_cast<void*>(&rec_EventGroupAdd), kM_onfire},
    {"_ZN19CEventDraggedOutCarD1Ev",
     "_ZN19CEventDraggedOutCarD2Ev",
     reinterpret_cast<void*>(&rec_DraggedDtor), kM_onfire},
};

using RespFn = void (*)(void*, void*, void*, void*);
struct Fns {
    RespFn resp[5][2];
};
const char* const kClaimNames[5] = {
    "_ZN13CEventHandler32ComputePedEnteredVehicleResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler22ComputeSpecialResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler28ComputeVehicleOnFireResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler28ComputeVehicleDamageResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler24ComputeShotFiredResponseEP6CEventP5CTaskS3_",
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
                    (std::string("w94 slot GOT ") +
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
            {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE",
             nullptr, (void*)&F.smartDist, kM_all},
            {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE",
             nullptr, (void*)&F.smartTime, kM_all},
            {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.smartPeriod, kM_all},
            {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.smartThr, kM_all},
            {"_ZN22CTaskComplexFleeEntity12ms_iFleeTimeE", nullptr,
             (void*)&F.fleeTime, kM_onfire},
            {"_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.fleePeriod, kM_onfire},
            {"_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.fleeThr, kM_onfire},
            {"_ZN24CTaskComplexFleeAnyMeans13ms_iShootTimeE",
             nullptr, (void*)&F.fleeAnyShoot, kM_shot},
            {"_ZN24CTaskComplexFleeAnyMeans20ms_iShootRecoverTimeE",
             nullptr, (void*)&F.fleeAnyRecover, kM_shot},
            {"_ZN24CTaskComplexFleeAnyMeans16ms_fStealCarDistE",
             nullptr, (void*)&F.fleeAnySteal, kM_shot},
            {"g_InterestingEvents", "_Z19g_InterestingEvents",
             (void*)F.interesting, kM_entered | kM_onfire},
            {"_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun",
             nullptr, (void*)F.vtblRun, kM_special},
            {"_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint",
             nullptr, (void*)F.vtblSprint, kM_special},
            {"_ZTV36CTaskComplexCarDriveMissionFleeScene", nullptr,
             (void*)F.vtblFleeScene,
             kM_special | kM_onfire | kM_vehdmg | kM_shot},
            {"_ZTV34CTaskComplexCarDriveMissionKillPed", nullptr,
             (void*)F.vtblKillMission, kM_vehdmg},
            {"_ZTV23CTaskComplexLeaveAnyCar", nullptr,
             (void*)F.vtblLeaveAny, kM_onfire},
            {"_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE",
             nullptr, (void*)&F.headingFrac, kM_shot},
            {"_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE",
             nullptr, (void*)&F.headingTol, kM_shot},
            {"_ZN14MobileSettings8settingsE", nullptr,
             (void*)F.mobileSettings, kM_vehdmg},
            {"_ZN14CTaskSequences15ms_taskSequenceE", nullptr,
             (void*)F.taskSequences, kM_vehdmg},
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
                    (std::string("w94 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w94 GOT patch sink+global events-compute");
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

} // namespace wave94

// ------------------------------------------------------------- cases
DT_TEST(wave94, w94_ev_entered,
        "_ZN13CEventHandler32ComputePedEnteredVehicleResponseEP6CEventP5CTaskS3_") {
    using namespace wave94;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_entered)) return;
    script(c,
           {"state resp=sentinel", "state resp=null",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "InterestingAdd(interesting,20,vehicle)",
            "IsDriver(vehicle,ped)->0",
            "IsPlayer(driver)->1", "IsPlayer(driver)->0",
            "KillCriminalCtor(arena0,driver,0)",
            "DestroyCarCtor(arena0,vehicle,0,0,0)",
            "NewTask(80)->arena0", "NewTask(56)->arena0"},
           {"LeaveCarCtor", "BadVirtual"},
           "w94 entered guard+tipe15+200+criminal+destroy",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<void*>(F.event, 0x20, F.vehicle);
                   wr<int32_t>(F.event, 0x28, 3);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<uint32_t>(F.ped, 0x584, 1u << 8);
               };
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x20, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint32_t>(F.ped, 0x584, 0);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint8_t>(F.modelInfo, 0xDE, 15);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               const int16_t types[] = {200, 0x123};
               for (int16_t t : types) {
                   resetState(side);
                   seedOk();
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[0][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
               resetState(side);
               seedOk();
               g_pre.isPlayer = 1;
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x3EB);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"KillPedOnFootCtor(arena0,driver,-1,0,0,0,1)",
            "IsTypeMelee(ped+0x730)->1",
            "IsTypeMelee(driver+0x750)->0",
            "IsTypeMelee(driver+0x750)->1",
            "LeaveCarAndFleeCtor(arena0,vehicle,"
            "(1.000000,2.000000,3.000000),3,300,0)",
            "LeaveCarAndFleeCtor(arena0,vehicle,"
            "(1.000000,2.000000,3.000000),3,301,0)",
            "ScreamInCarCtor(arena0,vehicle,3)",
            "LeaveCarCtor(arena0,vehicle,3,300,0,1)",
            "LeaveCarAndWanderCtor(arena0,vehicle,3,300,0)",
            "rand()->0", "rand()->299", "rand()->150",
            "IsPlayerOnAMission()->1",
            "IsPlayerOnAMission()->0", "state resp=arena0"},
           {"DestroyCarCtor", "BadVirtual"},
           "w94 entered kill+scream+leave rand", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<void*>(F.event, 0x20, F.vehicle);
                   wr<int32_t>(F.event, 0x28, 3);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<uint32_t>(F.ped, 0x584, 1u << 8);
                   wr<int8_t>(F.ped, 0x8DC, 0);
                   wr<int8_t>(F.driver, 0x8DC, 1);
               };
               resetState(side);
               seedOk();
               wr<uint8_t>(F.ped, 0x548, 2);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               g_pre.meleeOther = 0;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               g_pre.meleeOther = 1;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayer = 1;
               g_pre.mission = 1;
               g_pre.randVal = 299;
               wr<int16_t>(F.event, 0x0E, 0x2C4);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayer = 1;
               g_pre.mission = 0;
               wr<int16_t>(F.event, 0x0E, 0x2C4);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2C4);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.randVal = 150;
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2C2);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2C3);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave94, w94_ev_special,
        "_ZN13CEventHandler22ComputeSpecialResponseEP6CEventP5CTaskS3_") {
    using namespace wave94;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_special)) return;
    script(c,
           {"state resp=null", "state resp=sentinel",
            "AttractorCtorC1(arena0,0)", "AttractorCtorC2(arena0,0)",
            "arena0fields vtbl=vtblRun+16 f18=6 f1c=0 b20=0",
            "arena0fields vtbl=vtblSprint+16 f18=7 f1c=0 b20=0",
            "LeaveCarCtor(arena0,vehicle,0,0,1,0)",
            "NewTask(32)->arena0", "NewTask(80)->arena0"},
           {"KillPedOnFootCtor", "BadVirtual"},
           "w94 special 200+attractor+leavecar", [&](int side) {
               Fixture& F = g_fix[side];
               const int16_t types[] = {200, 0x451, 0x123, 0x102,
                                        0x105, 0x106};
               for (int16_t t : types) {
                   resetState(side);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[1][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
                   if (t == 0x105 || t == 0x106) dumpArena(0);
               }
               resetState(side);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"FindPlayerPed(-1)->entA", "FindPlayerPed(-1)->null",
            "LeaveCarAndFleeCtor(arena0,vehicle,"
            "(4.000000,5.000000,6.000000),0,0,0)",
            "LeaveCarAndWanderCtor(arena0,vehicle,0,0,1)",
            "DriveMissionCtor(arena0,null,null,1,2,40.000000)",
            "arena0fields vtbl=vtblFleeScene+16 f18=0 f1c=0 b20=0",
            "SmartFleePointCtor(arena0,"
            "(4.000000,5.000000,6.000000),0,1000.000000,100000)",
            "SmartFleeCtor(arena0,entA,0,61.500000,4321,777,"
            "2.250000)",
            "SmartFleeCtor(arena0,null,0,61.500000,4321,777,"
            "2.250000)",
            "KillPedOnFootCtor(arena0,entA,-1,0,0,0,1)",
            "KillPedOnFootCtor(arena0,null,-1,0,0,0,1)",
            "ArrestPedCtor(arena0,entA)", "state resp=sentinel",
            "state resp=arena0"},
           {"AttractorCtorC1", "BadVirtual"},
           "w94 special flee+drive+kill+arrest", [&](int side) {
               Fixture& F = g_fix[side];
               const int16_t types[] = {0x2C2, 0x2C3};
               for (int16_t t : types) {
                   resetState(side);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[1][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
                   resetState(side);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[1][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
               const int16_t types2[] = {0x2D6, 0x38E, 0x38F, 0x3E8,
                                         0x44D};
               for (int16_t t : types2) {
                   resetState(side);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[1][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
                   if (t == 0x2D6) dumpArena(0);
               }
               const int16_t types3[] = {0x38F, 0x3E8};
               for (int16_t t : types3) {
                   resetState(side);
                   g_pre.player = 0;
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[1][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
           });
}

DT_TEST(wave94, w94_ev_onfire,
        "_ZN13CEventHandler28ComputeVehicleOnFireResponseEP6CEventP5CTaskS3_") {
    using namespace wave94;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_onfire)) return;
    script(c,
           {"state resp=sentinel", "state resp=arena0",
            "DieCtor(arena0,0,0,15,4.000000,0.000000,0,0,0,0)",
            "TaskComplexCtor(arena0)",
            "arena0fields vtbl=vtblLeaveAny+16 f18=0 f1c=256 b20=0",
            "arena1fields vtbl=vtblLeaveAny+16 f18=0 f1c=256 b20=0",
            "SequenceCtor(arena0)", "SeqAdd(arena0,arena1)",
            "SeqAdd(arena0,arena2)",
            "SmartFleeCtor(arena2,vehicle,0,15.000000,4321,777,"
            "2.250000)",
            "NewTask(56)->arena0", "NewTask(32)->arena0",
            "NewTask(112)->arena0"},
           {"KnockOffFullCtor", "BadVirtual"},
           "w94 onfire guard+die+leaveany+sequence",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&](float health, bool inVeh) {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<float>(F.vehicle, 0x634, health);
                   wr<uint32_t>(F.ped, 0x584,
                                inVeh ? (1u << 8) : 0u);
               };
               resetState(side);
               seedOk(5.0f, true);
               wr<void*>(F.event, 0x18, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk(0.0f, true);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk(-1.0f, false);
               wr<int16_t>(F.event, 0x0E, 0x2C0);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk(5.0f, true);
               wr<int16_t>(F.event, 0x0E, 0x2C2);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(1);
               resetState(side);
               seedOk(5.0f, true);
               wr<int16_t>(F.event, 0x0E, 0x2C3);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(1);
               resetState(side);
               seedOk(5.0f, true);
               wr<int16_t>(F.event, 0x0E, 0x123);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"IsDriver(vehicle,ped)->1", "IsDriver(vehicle,ped)->0",
            "DriveMissionCtor(arena0,vehicle,null,1,2,40.000000)",
            "arena0fields vtbl=vtblFleeScene+16 f18=0 f1c=0 b20=0",
            "SmartFleeCtor(arena0,vehicle,0,61.500000,4321,777,"
            "2.250000)",
            "SmartFleeCtor(arena0,null,0,61.500000,4321,777,"
            "2.250000)",
            "FleeCtor(arena0,vehicle,0,15.000000,3333,444,"
            "1.250000)",
            "SmartFleeCtor(arena0,vehicle,0,15.000000,4321,777,"
            "2.250000)",
            "state resp=arena0"},
           {"DieCtor", "BadVirtual"},
           "w94 onfire drive+flee dispatch", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<float>(F.vehicle, 0x634, 5.0f);
                   wr<uint32_t>(F.ped, 0x584, 1u << 8);
               };
               resetState(side);
               seedOk();
               g_pre.isDriver = 1;
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.ped, 0x708, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x38D);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.ped, 0x708, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"GetEventType(event)->79", "rand()->0",
            "rand()->24576", "KnockOffDefaultCtor(other)",
            "KnockOffFullCtor(other,vehicle,"
            "(3.000000,6.000000,-3.000000),"
            "(-0.000000,-1.000000,0.000000),50.000000,0.000000,"
            "51,0,0,null,0,0)",
            "KnockOffFullCtor(other,vehicle,"
            "(3.000000,6.000000,-3.000000),"
            "(-1.000000,0.000000,0.000000),50.000000,0.000000,"
            "51,3,0,null,0,0)",
            "InterestingAdd(interesting,16,ped)",
            "SetPedSafePosition(other,ped)->1",
            "SetPedSafePosition(other,ped)->0",
            "SetPedOutCar(other,ped)",
            "CalcForcesAndAnims(other,ped)->9",
            "CalcForcesAndAnims(other,ped)->0",
            "FallAndGetUpCtor(arena0,9,0,7)",
            "GetPedsGroup(ped)->null",
            "DieCtor(arena0,51,0,194,4.000000,0.000000,0,0,0,0)",
            "DraggedOutCarCtor(other,vehicle,entB,0)",
            "EventGroupAdd(intel+0xc8,other,1)->other",
            "DraggedOutCarDtor(other)", "KnockOffDtor(other)",
            "pedstate flags=0x100 coll=0x1",
            "pedstate flags=0x101 coll=0x1",
            "pedstate flags=0x101 coll=0x0",
            "state resp=sentinel", "state resp=arena0"},
           {"SequenceCtor", "BadVirtual"},
           "w94 onfire knockoff sibling bike", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedBike = [&](int32_t type734, int32_t type738) {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<float>(F.vehicle, 0x634, 0.0f);
                   wr<int32_t>(F.vehicle, 0x734, type734);
                   wr<int32_t>(F.vehicle, 0x738, type738);
                   wr<uint32_t>(F.ped, 0x584, (1u << 8) | 1u);
                   wr<uint32_t>(F.ped, 0x28, 1u);
                   wr<float>(F.vehicle, 0x68, 4.0f);
                   wr<float>(F.vehicle, 0x6C, 8.0f);
                   wr<float>(F.vehicle, 0x70, -4.0f);
                   wr<float>(F.ped, 0x6AC, 50.0f);
                   wr<int16_t>(F.event, 0x0E, 0x2C0);
               };
               auto dumpPed = [&]() {
                   out("pedstate flags=" +
                       hexnum(rd<uint32_t>(F.ped, 0x584)) +
                       " coll=" + hexnum(rd<uint32_t>(F.ped, 0x28)));
               };
               // Occupant mismatch: sibling goto done.
               resetState(side);
               seedBike(9, 0);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpPed();
               // Fall + dragging, bike type 9.
               resetState(side);
               seedBike(9, 0);
               wr<void*>(F.vehicle, 0x5A0, F.ped);
               g_pre.dragging = 1;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpPed();
               // Safe-pos false, bike type via +0x738 == 2.
               resetState(side);
               seedBike(0, 2);
               wr<void*>(F.vehicle, 0x5A8, F.ped);
               g_pre.safePos = 0;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpPed();
               // Health <= 0: die, anim fallback dir 3.
               resetState(side);
               seedBike(9, 0);
               wr<void*>(F.vehicle, 0x5B0, F.ped);
               wr<float>(F.ped, 0x6AC, -5.0f);
               g_pre.randVal = 24576;
               g_pre.fallAnim = 0;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpPed();
           });
}

DT_TEST(wave94, w94_ev_vehdamage,
        "_ZN13CEventHandler28ComputeVehicleDamageResponseEP6CEventP5CTaskS3_") {
    using namespace wave94;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_vehdmg)) return;
    script(c,
           {"state resp=sentinel", "state resp=arena0",
            "KillPedOnFootCtor(arena0,driver,-1,0,0,0,1)",
            "IsTypeMelee(ped+0x730)->1",
            "IsTypeMelee(driver+0x750)->0",
            "IsDriver(vehicle,ped)->1", "IsDriver(vehicle,ped)->0",
            "DriveMissionCtor(arena0,vehicle,null,1,2,40.000000)",
            "arena0fields vtbl=vtblFleeScene+16 f18=0 f1c=0 b20=0",
            "SmartFleeCtor(arena0,vehicle,0,61.500000,4321,777,"
            "2.250000)"},
           {"RoadRageCtor", "BadVirtual"},
           "w94 vehdmg guard+kill dispatch", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<void*>(F.event, 0x20, F.driver);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<uint8_t>(F.driver, 0x5A, 3);
                   wr<int8_t>(F.ped, 0x8DC, 0);
                   wr<int8_t>(F.driver, 0x8DC, 1);
               };
               resetState(side);
               seedOk();
               wr<void*>(F.ped, 0x708, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.ped, 0x708, F.entB);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x123);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x20, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint8_t>(F.ped, 0x548, 2);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               g_pre.isDriver = 1;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               // Attacker kendaraan: attackerPed = driver +0x5A0.
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x20, F.entB);
               wr<uint8_t>(F.entB, 0x5A, 2);
               wr<void*>(F.entB, 0x5A0, F.driver);
               wr<uint8_t>(F.ped, 0x548, 2);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"RoadRageCtor(arena0,driver)", "RoadRageCtor(arena0,null)",
            "KillCriminalCtor(arena0,driver,0)",
            "IsPlayer(driver)->1", "IsPlayer(driver)->0",
            "GetSourceEntity(event)->entA",
            "GetSourceEntity(event)->entB",
            "FindPlayerPed(-1)->entA",
            "IsPlayerOnAMission()->1", "IsPlayerOnAMission()->0",
            "DriveMissionCtor(arena0,vehicle,null,1,2,40.000000)",
            "DriveMissionCtor(arena0,vehicle,driver,54,3,40.000000)",
            "arena0fields vtbl=vtblFleeScene+16 f18=0 f1c=0 b20=0",
            "arena0fields vtbl=vtblKillMission+16 f18=0 f1c=0 b20=0",
            "LeaveCarAndFleeCtor(arena0,vehicle,"
            "(1.000000,2.000000,3.000000),0,0,0)",
            "SmartFleeCtor(arena0,vehicle,0,61.500000,4321,777,"
            "2.250000)",
            "UseSequenceCtor(arena0,5)", "state resp=sentinel",
            "state resp=arena0"},
           {"KillPedOnFootCtor", "BadVirtual"},
           "w94 vehdmg rage+criminal+drive+sequence",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.vehicle);
                   wr<void*>(F.event, 0x20, F.driver);
                   wr<void*>(F.ped, 0x708, F.vehicle);
                   wr<uint8_t>(F.driver, 0x5A, 3);
               };
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x20, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x407);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x407);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x20, F.entB);
               wr<uint8_t>(F.entB, 0x5A, 2);
               wr<int16_t>(F.event, 0x0E, 0x407);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x20, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayer = 1;
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x20, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x2D9);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.mission = 1;
               wr<uint8_t>(F.ped, 0x548, 1);
               wr<int32_t>(F.event, 0x28, 0x31);
               wr<int16_t>(F.event, 0x0E, 0x2D9);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               g_pre.source = 2;
               g_pre.mission = 1;
               wr<int16_t>(F.event, 0x0E, 0x2D9);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2D9);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2C2);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isDriver = 1;
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int8_t>(F.intel, 0x17C, -1);
               wr<int16_t>(F.event, 0x0E, 0xF4);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int8_t>(F.intel, 0x17C, 5);
               wr<int16_t>(F.event, 0x0E, 0xF4);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave94, w94_ev_shotfired,
        "_ZN13CEventHandler24ComputeShotFiredResponseEP6CEventP5CTaskS3_") {
    using namespace wave94;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_shot)) return;
    script(c,
           {"state resp=sentinel", "state resp=null",
            "state resp=arena0",
            "TurnToFaceCtor(arena0,driver,0.250000,0.750000)",
            "StealthKillCtor(arena0,driver)",
            "DuckCtor(arena0,0,65535,-1)",
            "DuckCtor(arena0,0,3000,-1)",
            "GetTaskDuck(intel,1)->entC",
            "GetTaskDuck(intel,1)->null", "NewTask(56)->arena0",
            "NewTask(96)->arena0"},
           {"KillPedOnFootCtor", "BadVirtual"},
           "w94 shot guard+turn+stealth+duck", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
               };
               resetState(side);
               wr<void*>(F.event, 0x18, nullptr);
               wr<int16_t>(F.event, 0x0E, 0x398);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               const int16_t types[] = {200, 0x123, 0x398, 0x404,
                                        0x1AB};
               for (int16_t t : types) {
                   resetState(side);
                   seedOk();
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[4][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
               resetState(side);
               seedOk();
               g_pre.duck = 1;
               wr<int16_t>(F.event, 0x0E, 0x19F);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x19F);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"KillPedOnFootCtor(arena0,driver,-1,0,0,0,1)",
            "DriveMissionCtor(arena0,vehicle,null,1,2,40.000000)",
            "arena0fields vtbl=vtblFleeScene+16 f18=0 f1c=0 b20=0",
            "SmartFleeCtor(arena0,driver,0,61.500000,4321,777,"
            "2.250000)",
            "SmartFleeCtor(arena0,driver,1,61.500000,4321,777,"
            "2.250000)",
            "SmartFleeCtor(arena0,null,0,61.500000,4321,777,"
            "2.250000)",
            "KillCriminalCtor(arena0,driver,0)",
            "IsPlayer(driver)->1", "IsPlayer(driver)->0",
            "IsTypeMelee(ped+0x730)->1",
            "IsTypeMelee(driver+0x750)->0",
            "IsDriver(vehicle,ped)->1", "IsDriver(vehicle,ped)->0",
            "state resp=sentinel", "state resp=arena0"},
           {"DuckCtor", "BadVirtual"},
           "w94 shot kill+fleeany+criminal+drive", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.driver);
                   wr<int32_t>(F.ped, 0x720, 7);
                   wr<int32_t>(F.driver, 0x720, 8);
                   wr<uint8_t>(F.driver, 0x5A, 3);
                   wr<int8_t>(F.ped, 0x8DC, 0);
                   wr<int8_t>(F.driver, 0x8DC, 1);
               };
               resetState(side);
               seedOk();
               wr<int32_t>(F.driver, 0x720, 7);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint8_t>(F.ped, 0x548, 2);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               wr<uint8_t>(F.ped, 0x589, 0x10);
               wr<int32_t>(F.driver, 0x720, 6);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               g_pre.isDriver = 1;
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               wr<uint32_t>(F.ped, 0x584, 1u << 8);
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int32_t>(F.driver, 0x720, 7);
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayer = 1;
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.meleePed = 1;
               wr<int16_t>(F.event, 0x0E, 0x451);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x38F);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isDriver = 1;
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               dumpArena(0);
               resetState(side);
               seedOk();
               wr<void*>(F.ped, 0x708, F.vehicle);
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<int16_t>(F.event, 0x0E, 0x2D6);
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}
