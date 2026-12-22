// Differential A/B wave 92: upgrade parsial gelombang 62 --
// audit ulang sisa belum-terklaim menemukan kantong jujur
// yang terlewat blanket-avoid "Events": cluster 8
// CEventHandler::Compute*Response terkecil
// (8 simbol, 1612 byte: ComputePedToFleeResponse 140,
// ComputeAttractorResponse 148,
// ComputeCopCarBeingStolenResponse 168,
// ComputeSexyVehicleResponse 176,
// ComputeVehiclePotentialPassiveCollisionResponse 192,
// ComputeLowAngerAtPlayerResponse 256,
// ComputeHighAngerAtPlayerResponse 256,
// ComputeWaterCannonResponse 276).
// HEAD 72b2b4e (wave91), verified 12.636/18.265.
// Ukuran: 140+148+168+176+192+256+256+276 = 1612.
//
// Audit ulang (dihitung dari ledger + regex DT_TEST
// gen_includes.py + status-overrides.csv saat file ini
// ditulis): sisa belum-terklaim 1.517 baris / 1.493 nama
// unik, semuanya `reversed`. Pool di luar keluarga hindari
// memang habis seperti kata worker wave91 (berikutnya
// CCredits::RenderCredits 24804, lalu CPlayerInfo::Process
// 7420 / CCarCtrl::GenerateOneRandomCar 7656 /
// NVEventJNIInit 8912 / CCamera::CamControl 13048), TETAPI
// blanket-avoid per keluarga menyembunyikan kantong kecil
// substantif: CEventHandler masih punya 31 baris
// belum-terklaim (29.316 byte) dan 8 terkecilnya adalah
// parsial tier B di proposals/fclass/events.md +
// library2/08-events-sisa.md dengan alasan generik yang
// sama persis untuk semua baris ("sebagian cabang saja
// terisolasi; cabang lain menyentuh intel/group/wanted/
// IK/audio/player global yang tak bisa disamakan jujur").
// Alasan itu adalah alasan parsial pra-GOT-recorder dan
// gugur oleh infra wave37-91: kedelapan badan ini hanya
// membaca field event/handler/ped/simplest fabrikasi,
// bercabang atas guard/taskType/flag, mengalokasi task
// lewat CTask::operator new, dan memanggil sink ctor/
// audio/IK/group/wanted/player yang semuanya panggilan
// PLT biasa (bukan tail-branch, bukan virtual selain
// CEvent::GetEventType slot vtable +0x10 yang memang
// diganti vtable fabrikasi). Jadi sink wajib diganti
// perekam preset lewat slot GOT di kedua DSO (kandidat
// nama mangled ledger + awalan "rev_" untuk sisi rev;
// ctor C1/C2 dicoba dua-duanya; semua slot yang ditemukan
// dipatch) dan global data dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi. Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Klaim tetap
// hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya; ComputeHighAngerAtPlayerResponse
// diklaim dari case-nya sendiri (di rev ia memanggil
// ComputeLowAngerAtPlayerResponse internal yang TIDAK
// dipatch dan jalan asli dengan sink perekam yang sama,
// di orig badannya duplikat 256 byte -- log sink + state
// yang dibandingkan, bukan jalur internalnya).
//
// Yang lebih kecil dari cluster ini ditolak per kategori
// hasil audit (489 baris <140 byte): dtor 4/8-byte dan
// D0/gate Shutdown (120 baris dtor di seluruh sisa),
// __cxx_global_array_dtor/_GLOBAL__sub_I/fragmen
// e843419/Java_ JNI (64 baris pola itu), CCheat kendaraan
// 8-byte tail-branch tanpa slot GOT + dispatcher cheat
// 2-4 panggilan sink tanpa cabang/state substantif
// (Fat/Muscle/Skinny/Parachute/NotWanted/EndPause),
// Rs*/skeleton ret, RQ/emu/ES2/OpenGL GL hidup,
// jpeg/png_image/mpg123/OpenAL/OAL state mesin, NvAPK/
// NVEvent JNI/EGL hidup, CStreaming/CFileLoader loader
// gate/cache, Interior_c/Group, CPostEffects/CWaterLevel/
// CGlass/CMirrors/CShadows render hidup, callback
// traversal Clump/Ped/Models, dan sisa daftar hindari
// wave39-91 (CCheat, NVEvent, RwIm2D/CFont sebagai klaim,
// deflate/trees, NvAPKInit/Size/Close, RQ draw/texture-
// target-shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, baintogl/basprigl, RQES2Texture/Shader,
// C3dMarkers sebagai klaim, im3dpipe sebagai klaim,
// CustomBuilding, RwRenderState sebagai klaim,
// OpenGLLights, CShadowCamera/RealTimeShadow/specialfx
// sebagai klaim, TextureDatabaseRuntime/Entry, PlantMgr
// sebagai klaim, Grass, CarPlate, CAEAudioHardware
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
// nvGetSystemCapabilities, gate/skeleton kecil wave61-91).
// Penolakan "Events" sebagai keluarga adalah satu-satunya
// penolakan lama yang dinyatakan gugur di sini, dan hanya
// untuk 8 simbol ini dengan alasan baru di atas; sisa
// CEventHandler yang lebih besar tetap dinilai per simbol
// (berikutnya ComputePotentialWalkIntoFireResponse 288,
// ComputeShotFiredWhizzedByResponse 288,
// ComputeReviveResponse 296,
// ComputeSeenPanickedPedResponse 304,
// ComputeGotKnockedOverByCarResponse 432,
// ComputePotentialPedCollideResponse 444,
// ComputeDeadPedResponse 544 -- semuanya pola yang sama,
// kandidat gelombang berikutnya sebelum CCredits 24804).
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CTask::operator new perekam mengembalikan slot arena
// fabrikasi berurutan (ukuran dicatat, isi tidak ditulis
// perekam; badan tidak menulis field task sesudah ctor
// pada kedelapan fungsi ini), GetPedAttractorManager
// mengembalikan mgr fabrikasi, FindPlayerPed
// mengembalikan ped player fabrikasi/null preset,
// CPedGroups::GetPedsGroup mengembalikan group
// fabrikasi/null preset, dan slot vtable event fabrikasi
// +0x10 (GetEventType) adalah perekam preset -- slot
// vtable lain menunjuk perekam BadVirtual agar panggilan
// virtual tak terduga terlihat di log, bukan crash diam.
// Perekam lain (Say, ctor task, InterestingEvents::Add,
// IK LookAt, HasEmptySlot, IsPlayer, SetWantedLevelNoDrop,
// IsGoToTask, IsPedGoingForCarDoor, ComputePedHitSide,
// ApplyMoveForce) hanya mencatat argumen persis (pointer
// ditag nama fabrikasinya, string LookAt dibaca isinya,
// vektor dibaca nilainya) dan mengembalikan preset.
// Tidak ada ped/vehicle/event/task/audio/IK/group/wanted
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (handler m_pPed +0x00/
// m_pTaskEventResponse +0x40, event vtable +0x00/
// taskType +0x0E/target +0x10/effect-vehicle +0x18/
// entity-moveState +0x20/vel +0x1C, ped intel +0x538/
// flags +0x584/vehicle +0x708/moveSpeed +0x68/+0x6C,
// criminal playerData +0x540, simplest moveState +0x10/
// vec +0x14). Perilaku di seberang sink (isi ctor task,
// audio, IK, wanted, group sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: tidak ada selain perilaku
// di seberang sink -- guard null, taskType 200/asing,
// flag kendaraan, dan preset sink dua nilai semuanya
// dibandingkan; event null tidak dibandingkan karena
// kedelapan badan menderef event tanpa guard (bukan
// cabang sah pemanggilnya).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.517 baris / 1.493 nama unik;
// sesudah file ini 1.509 baris / 1.485 nama), dipanggil
// literal di body case-nya pada cabang pembentuk badannya:
//   w92_ev_flee       ComputePedToFleeResponse 0x4562BC
//   w92_ev_attractor  ComputeAttractorResponse 0x456348
//   w92_ev_copcar     ComputeCopCarBeingStolenResponse
//                     0x458BDC
//   w92_ev_sexyveh    ComputeSexyVehicleResponse 0x45615C
//   w92_ev_passive    ComputeVehiclePotentialPassive-
//                     CollisionResponse 0x455A0C
//   w92_ev_lowanger   ComputeLowAngerAtPlayerResponse
//                     0x458358
//   w92_ev_highanger  ComputeHighAngerAtPlayerResponse
//                     0x458458
//   w92_ev_water      ComputeWaterCannonResponse 0x4585C8
//
// Cakupan cabang:
// - Flee: target null, target ada (Say 0x45 + task 0x50 +
//   ctor SmartFlee konstanta + global checkPeriod/
//   threshold dua nilai).
// - Attractor: entity null + tipe 27 return, entity null
//   + tipe lain, taskType 200/asing/0xE9, HasEmptySlot
//   false/true, effect/entity null pada jalur ctor.
// - CopCar: criminal/vehicle null, kendaraan ped beda,
//   flag inVehicle mati, IsPlayer false/true, playerData
//   ada/null (wanted fabrikasi/null diteruskan).
// - SexyVeh: vehicle null/ada (InterestingEvents::Add 8 +
//   StandStill 5000 + IK LookAt argumen penuh).
// - Passive: vehicle null, simplest null, IsGoTo false,
//   moveState simplest 0 + flag mati/nyala, group
//   null/ada (moveState dipaksa 4), goingForDoor
//   false/true, vektor simplest diteruskan.
// - Low/HighAnger: taskType 200/0x1AB duck/0x3E8 kill/
//   0x38F flee/asing, FindPlayerPed player/null.
// - Water: Say 0x158, hitSide -1/0/2, ApplyMoveForce
//   z=2*timeStep dua nilai, update kecepatan tanpa clamp,
//   clamp >0.2, dan vel nol.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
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

namespace wave92 {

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

struct Fixture {
    alignas(16) unsigned char handler[0x60];
    alignas(16) unsigned char ped[0x800];
    alignas(16) unsigned char event[0x40];
    alignas(16) unsigned char simplest[0x40];
    alignas(16) unsigned char entA[0x800]; // criminal: +0x540
    alignas(16) unsigned char entB[0x40];
    alignas(16) unsigned char entC[0x40];
    alignas(16) unsigned char player[0x800];
    alignas(16) unsigned char playerData[0x40];
    alignas(16) unsigned char wanted[0x40];
    alignas(16) unsigned char intel[0x40];
    alignas(16) unsigned char group[0x40];
    alignas(16) unsigned char mgr[0x40];
    alignas(16) unsigned char interesting[0x40];
    alignas(16) unsigned char ik[0x40];
    alignas(16) unsigned char sentinel[0x40];
    alignas(16) unsigned char arena[8][0x80];
    void* eventVtable[16];
    float safeDist;
    int32_t fleeTime;
    int32_t checkPeriod;
    float threshold;
    float timeStep;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t eventType = 27;
    int32_t hasEmpty = 1;
    int32_t isPlayer = 0;
    int32_t isGoTo = 1;
    int32_t goingDoor = 0;
    int32_t hitSide = 2;
    int32_t findPlayer = 1;
    int32_t group = 0;
    int32_t arenaIdx = 0;
};
Preset g_pre;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.handler) return "handler";
    if (p == F.ped) return "ped";
    if (p == F.event) return "event";
    if (p == F.simplest) return "simplest";
    if (p == F.entA) return "entA";
    if (p == F.entB) return "entB";
    if (p == F.entC) return "entC";
    if (p == F.player) return "player";
    if (p == F.playerData) return "playerData";
    if (p == F.wanted) return "wanted";
    if (p == F.intel) return "intel";
    if (p == F.group) return "group";
    if (p == F.mgr) return "mgr";
    if (p == F.interesting) return "interesting";
    if (p == F.ik) return "ik";
    if (p == F.sentinel) return "sentinel";
    for (int i = 0; i < 8; ++i)
        if (p == F.arena[i]) return "arena" + num(i);
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
int32_t rec_EventType(void* ev) {
    out("EventType(" + tagPtr(ev) + ")->" + num(g_pre.eventType));
    return g_pre.eventType;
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
void rec_Say(void* ped, uint16_t id, uint32_t a, float b, uint8_t c,
             uint8_t d, uint8_t e) {
    out("Say(" + tagPtr(ped) + "," + num(id) + "," + num(a) + "," +
        fnum(b) + "," + num(c) + "," + num(d) + "," + num(e) + ")");
}
void* rec_SmartFleeCtor(void* t, void* ent, bool away, float dist,
                        int32_t time, int32_t period, float thr) {
    out("SmartFleeCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        "," + num(period) + "," + fnum(thr) + ")");
    return t;
}
void rec_InterestingAdd(void* self, int32_t type, void* ent) {
    out("InterestingAdd(" + tagPtr(self) + "," + num(type) + "," +
        tagPtr(ent) + ")");
}
void* rec_StandStillCtor(void* t, int32_t dur, bool a, bool b,
                         float c) {
    out("StandStillCtor(" + tagPtr(t) + "," + num(dur) + "," +
        num(a ? 1 : 0) + "," + num(b ? 1 : 0) + "," + fnum(c) +
        ")");
    return t;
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
void* rec_GetMgr() {
    Fixture& F = g_fix[g_side];
    out("GetPedAttractorManager()->mgr");
    return F.mgr;
}
int32_t rec_HasEmptySlot(void* mgr, void* effect, void* ent) {
    out("HasEmptySlot(" + tagPtr(mgr) + "," + tagPtr(effect) +
        "," + tagPtr(ent) + ")->" + num(g_pre.hasEmpty));
    return g_pre.hasEmpty;
}
void* rec_UseEffectCtor(void* t, void* effect, void* ent) {
    out("UseEffectCtor(" + tagPtr(t) + "," + tagPtr(effect) + "," +
        tagPtr(ent) + ")");
    return t;
}
void* rec_LeaveCarCtor(void* t, void* veh, int32_t a, int32_t b,
                       bool c, bool d) {
    out("LeaveCarCtor(" + tagPtr(t) + "," + tagPtr(veh) + "," +
        num(a) + "," + num(b) + "," + num(c ? 1 : 0) + "," +
        num(d ? 1 : 0) + ")");
    return t;
}
int32_t rec_IsPlayer(void* ped) {
    out("IsPlayer(" + tagPtr(ped) + ")->" + num(g_pre.isPlayer));
    return g_pre.isPlayer;
}
void rec_SetWanted(void* wanted, int32_t level) {
    out("SetWantedLevelNoDrop(" + tagPtr(wanted) + "," +
        num(level) + ")");
}
void* rec_FindPlayerPed(int32_t idx) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.findPlayer ? (void*)F.player : nullptr;
    out("FindPlayerPed(" + num(idx) + ")->" + tagPtr(r));
    return r;
}
void* rec_DuckCtor(void* t, uint8_t a, uint16_t b, int16_t c) {
    out("DuckCtor(" + tagPtr(t) + "," + num(a) + "," + num(b) +
        "," + num(c) + ")");
    return t;
}
void* rec_KillCtor(void* t, void* ped, int32_t a, uint32_t b,
                   uint32_t c, uint32_t d, int32_t e) {
    out("KillPedOnFootCtor(" + tagPtr(t) + "," + tagPtr(ped) +
        "," + num(a) + "," + num(b) + "," + num(c) + "," + num(d) +
        "," + num(e) + ")");
    return t;
}
int32_t rec_IsGoToTask(void* task) {
    out("IsGoToTask(" + tagPtr(task) + ")->" + num(g_pre.isGoTo));
    return g_pre.isGoTo;
}
void* rec_GetPedsGroup(void* ped) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.group ? (void*)F.group : nullptr;
    out("GetPedsGroup(" + tagPtr(ped) + ")->" + tagPtr(r));
    return r;
}
int32_t rec_GoingForCarDoor(void* intel) {
    out("IsPedGoingForCarDoor(" + tagPtr(intel) + ")->" +
        num(g_pre.goingDoor));
    return g_pre.goingDoor;
}
void* rec_WalkRoundCarCtor(void* t, int32_t move, const Vec3* vec,
                           void* veh, bool going, int32_t a) {
    out("WalkRoundCarCtor(" + tagPtr(t) + "," + num(move) + "," +
        (vec ? vnum(*vec) : std::string("null")) + "," +
        tagPtr(veh) + "," + num(going ? 1 : 0) + "," + num(a) +
        ")");
    return t;
}
int32_t rec_ComputePedHitSide(void* ped, const Vec3* vel) {
    out("ComputePedHitSide(" + tagPtr(ped) + "," +
        (vel ? vnum(*vel) : std::string("null")) + ")->" +
        num(g_pre.hitSide));
    return g_pre.hitSide;
}
void* rec_FallCtor(void* t, int32_t side, int32_t a) {
    out("FallAndGetUpCtor(" + tagPtr(t) + "," + num(side) + "," +
        num(a) + ")");
    return t;
}
void rec_ApplyMoveForce(void* ped, Vec3 force) {
    out("ApplyMoveForce(" + tagPtr(ped) + "," + vnum(force) + ")");
}

void resetState(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    for (int i = 0; i < 16; ++i)
        F.eventVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
    F.eventVtable[2] = reinterpret_cast<void*>(&rec_EventType);
    wr<void*>(F.handler, 0x00, F.ped);
    wr<void*>(F.handler, 0x40, F.sentinel);
    wr<void*>(F.event, 0x00, F.eventVtable);
    wr<void*>(F.ped, 0x538, F.intel);
    F.safeDist = 61.5f;
    F.fleeTime = 4321;
    F.checkPeriod = 777;
    F.threshold = 2.25f;
    F.timeStep = 0.375f;
}
void seedBase(int side) { resetState(side); }

void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state resp=" + tagPtr(rd<void*>(F.handler, 0x40)) +
        " vel=(" + fnum(rd<float>(F.ped, 0x68)) + "," +
        fnum(rd<float>(F.ped, 0x6C)) + ") flags=" +
        num(rd<uint32_t>(F.ped, 0x584)));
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

constexpr uint32_t kM_flee = 1u << 0;
constexpr uint32_t kM_attractor = 1u << 1;
constexpr uint32_t kM_cop = 1u << 2;
constexpr uint32_t kM_sexy = 1u << 3;
constexpr uint32_t kM_passive = 1u << 4;
constexpr uint32_t kM_low = 1u << 5;
constexpr uint32_t kM_high = 1u << 6;
constexpr uint32_t kM_water = 1u << 7;
constexpr uint32_t kM_anger = kM_low | kM_high;
constexpr uint32_t kM_all = 0xFFu;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN5CTasknwEm", nullptr,
     reinterpret_cast<void*>(&rec_TaskNew), kM_all},
    {"_ZN4CPed3SayEtjfhhh", nullptr,
     reinterpret_cast<void*>(&rec_Say), kM_flee | kM_water},
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_SmartFleeCtor),
     kM_flee | kM_anger},
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_InterestingAdd), kM_sexy},
    {"_ZN21CTaskSimpleStandStillC1Eibbf",
     "_ZN21CTaskSimpleStandStillC2Eibbf",
     reinterpret_cast<void*>(&rec_StandStillCtor), kM_sexy},
    {"_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     nullptr, reinterpret_cast<void*>(&rec_LookAt), kM_sexy},
    {"_Z22GetPedAttractorManagerv", nullptr,
     reinterpret_cast<void*>(&rec_GetMgr), kM_attractor},
    {"_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity",
     nullptr, reinterpret_cast<void*>(&rec_HasEmptySlot),
     kM_attractor},
    {"_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity",
     "_ZN21CTaskComplexUseEffectC2EP9C2dEffectP7CEntity",
     reinterpret_cast<void*>(&rec_UseEffectCtor), kM_attractor},
    {"_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb",
     "_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb",
     reinterpret_cast<void*>(&rec_LeaveCarCtor), kM_cop},
    {"_ZNK4CPed8IsPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_IsPlayer), kM_cop},
    {"_ZN7CWanted20SetWantedLevelNoDropEi", nullptr,
     reinterpret_cast<void*>(&rec_SetWanted), kM_cop},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_anger},
    {"_ZN15CTaskSimpleDuckC1Ehts",
     "_ZN15CTaskSimpleDuckC2Ehts",
     reinterpret_cast<void*>(&rec_DuckCtor), kM_anger},
    {"_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     "_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji",
     reinterpret_cast<void*>(&rec_KillCtor), kM_anger},
    {"_ZN5CTask10IsGoToTaskEPKS_", nullptr,
     reinterpret_cast<void*>(&rec_IsGoToTask), kM_passive},
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", nullptr,
     reinterpret_cast<void*>(&rec_GetPedsGroup), kM_passive},
    {"_ZN16CPedIntelligence20IsPedGoingForCarDoorEv", nullptr,
     reinterpret_cast<void*>(&rec_GoingForCarDoor), kM_passive},
    {"_ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi",
     "_ZN24CTaskComplexWalkRoundCarC2EiRK7CVectorPK8CVehiclebi",
     reinterpret_cast<void*>(&rec_WalkRoundCarCtor), kM_passive},
    {"_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector",
     nullptr, reinterpret_cast<void*>(&rec_ComputePedHitSide),
     kM_water},
    {"_ZN24CTaskComplexFallAndGetUpC1Eii",
     "_ZN24CTaskComplexFallAndGetUpC2Eii",
     reinterpret_cast<void*>(&rec_FallCtor), kM_water},
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_ApplyMoveForce), kM_water},
};

using RespFn = void (*)(void*, void*, void*, void*);
struct Fns {
    RespFn resp[8][2];
};
const char* const kClaimNames[8] = {
    "_ZN13CEventHandler24ComputePedToFleeResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler24ComputeAttractorResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler32ComputeCopCarBeingStolenResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler26ComputeSexyVehicleResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler47ComputeVehiclePotentialPassiveCollisionResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler31ComputeLowAngerAtPlayerResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler32ComputeHighAngerAtPlayerResponseEP6CEventP5CTaskS3_",
    "_ZN13CEventHandler26ComputeWaterCannonResponseEP6CEventP5CTaskS3_",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 8; ++i)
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
                    (std::string("w92 slot GOT ") +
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
            {"g_InterestingEvents", "_Z19g_InterestingEvents",
             (void*)F.interesting, kM_sexy},
            {"g_ikChainMan", "_Z12g_ikChainMan", (void*)F.ik,
             kM_sexy},
            {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE",
             nullptr, (void*)&F.safeDist, kM_anger},
            {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE",
             nullptr, (void*)&F.fleeTime, kM_anger},
            {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
             nullptr, (void*)&F.checkPeriod, kM_flee | kM_anger},
            {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
             nullptr, (void*)&F.threshold, kM_flee | kM_anger},
            {"_ZN6CTimer12ms_fTimeStepE", nullptr,
             (void*)&F.timeStep, kM_water},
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
                    (std::string("w92 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w92 GOT patch sink+global events-compute");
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

} // namespace wave92

// ------------------------------------------------------------- cases
DT_TEST(wave92, w92_ev_flee,
        "_ZN13CEventHandler24ComputePedToFleeResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_flee)) return;
    script(c,
           {"Say(ped,69,0,1.000000,0,0,0)", "NewTask(80)->arena0",
            "SmartFleeCtor(arena0,entA,1,100.000000,-1,777,2.250000)",
            "SmartFleeCtor(arena0,entB,1,100.000000,-1,111,9.500000)",
            "state resp=sentinel", "state resp=arena0"},
           {"LookAt", "DuckCtor", "BadVirtual"},
           "w92 flee guard+ctor+global", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               wr<void*>(F.event, 0x10, nullptr);
               f.resp[0][side](F.handler, F.event, F.simplest,
                               F.simplest);
               dumpState();
               resetState(side);
               wr<void*>(F.event, 0x10, F.entA);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               F.checkPeriod = 111;
               F.threshold = 9.5f;
               wr<void*>(F.event, 0x10, F.entB);
               f.resp[0][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave92, w92_ev_attractor,
        "_ZN13CEventHandler24ComputeAttractorResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_attractor)) return;
    script(c,
           {"EventType(event)->27", "EventType(event)->9",
            "state resp=sentinel", "state resp=null"},
           {"UseEffectCtor", "Say", "BadVirtual"},
           "w92 attractor guard tipe+task200", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               wr<void*>(F.event, 0x20, nullptr);
               wr<void*>(F.event, 0x18, F.entB);
               wr<int16_t>(F.event, 0x0E, 0xE9);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               g_pre.eventType = 9;
               wr<void*>(F.event, 0x20, nullptr);
               wr<void*>(F.event, 0x18, F.entB);
               wr<int16_t>(F.event, 0x0E, 200);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               wr<void*>(F.event, 0x20, F.entA);
               wr<void*>(F.event, 0x18, F.entB);
               wr<int16_t>(F.event, 0x0E, 7);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
    script(c,
           {"GetPedAttractorManager()->mgr",
            "HasEmptySlot(mgr,entB,entA)->0",
            "HasEmptySlot(mgr,entB,entA)->1",
            "UseEffectCtor(arena0,entB,entA)",
            "UseEffectCtor(arena0,null,null)", "NewTask(64)->arena0",
            "state resp=null", "state resp=arena0"},
           {"Say", "BadVirtual"},
           "w92 attractor taskType E9 slot", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               g_pre.hasEmpty = 0;
               wr<void*>(F.event, 0x20, F.entA);
               wr<void*>(F.event, 0x18, F.entB);
               wr<int16_t>(F.event, 0x0E, 0xE9);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               g_pre.hasEmpty = 1;
               wr<void*>(F.event, 0x20, F.entA);
               wr<void*>(F.event, 0x18, F.entB);
               wr<int16_t>(F.event, 0x0E, 0xE9);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               g_pre.eventType = 9;
               g_pre.hasEmpty = 1;
               wr<void*>(F.event, 0x20, nullptr);
               wr<void*>(F.event, 0x18, nullptr);
               wr<int16_t>(F.event, 0x0E, 0xE9);
               f.resp[1][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave92, w92_ev_copcar,
        "_ZN13CEventHandler32ComputeCopCarBeingStolenResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_cop)) return;
    script(c,
           {"LeaveCarCtor(arena0,entB,0,0,1,0)", "NewTask(80)->arena0",
            "IsPlayer(entA)->0", "IsPlayer(entA)->1",
            "SetWantedLevelNoDrop(wanted,1)",
            "SetWantedLevelNoDrop(null,1)", "state resp=sentinel",
            "state resp=arena0"},
           {"Say", "BadVirtual"},
           "w92 copcar guard+flag+wanted", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x10, F.entA);
                   wr<void*>(F.event, 0x18, F.entB);
                   wr<void*>(F.ped, 0x708, F.entB);
                   wr<uint32_t>(F.ped, 0x584, 0x100u);
               };
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x10, nullptr);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<void*>(F.ped, 0x708, F.entC);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint32_t>(F.ped, 0x584, 0u);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayer = 0;
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayer = 1;
               wr<void*>(F.entA, 0x540, F.playerData);
               wr<void*>(F.playerData, 0x00, F.wanted);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isPlayer = 1;
               wr<void*>(F.entA, 0x540, nullptr);
               f.resp[2][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave92, w92_ev_sexyveh,
        "_ZN13CEventHandler26ComputeSexyVehicleResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_sexy)) return;
    script(c,
           {"InterestingAdd(interesting,8,entA)",
            "NewTask(40)->arena0",
            "StandStillCtor(arena0,5000,0,0,8.000000)",
            "LookAt(ik,\"CompSexyVhclResp\",ped,entA,5000,-1,null,1,"
            "0.250000,500,3,0)",
            "state resp=sentinel", "state resp=arena0"},
           {"Say", "BadVirtual"},
           "w92 sexyveh guard+add+lookat", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               wr<void*>(F.event, 0x10, nullptr);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               wr<void*>(F.event, 0x10, F.entA);
               f.resp[3][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave92, w92_ev_passive,
        "_ZN13CEventHandler47ComputeVehiclePotentialPassiveCollisionResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_passive)) return;
    // Badan orig batch66 (disasm 0x455A0C): vehicle/simplest
    // null return; bInVehicle return sebelum IsGoToTask;
    // moveState event 1 return; group ada -> moveState 6;
    // NewTask 112. Model lama (guard simplest+0x10, group->4,
    // NewTask 72) gugur oleh A/B batch65 @6.
    script(c,
           {"IsGoToTask(simplest)->0", "IsGoToTask(simplest)->1",
            "GetPedsGroup(ped)->null", "GetPedsGroup(ped)->group",
            "IsPedGoingForCarDoor(intel)->0",
            "IsPedGoingForCarDoor(intel)->1", "NewTask(112)->arena0",
            "WalkRoundCarCtor(arena0,2,(1.000000,2.000000,3.000000),"
            "entA,0,0)",
            "WalkRoundCarCtor(arena0,6,(1.000000,2.000000,3.000000),"
            "entA,1,0)",
            "WalkRoundCarCtor(arena0,5,(-1.500000,0.250000,4.000000),"
            "entA,1,0)",
            "state resp=sentinel", "state resp=arena0"},
           {"Say", "BadVirtual"},
           "w92 passive guard+group+door", [&](int side) {
               Fixture& F = g_fix[side];
               auto seedOk = [&]() {
                   wr<void*>(F.event, 0x18, F.entA);
                   wr<int32_t>(F.event, 0x20, 2);
                   wr<float>(F.simplest, 0x14, 1.0f);
                   wr<float>(F.simplest, 0x18, 2.0f);
                   wr<float>(F.simplest, 0x1C, 3.0f);
               };
               resetState(side);
               seedOk();
               wr<void*>(F.event, 0x18, nullptr);
               f.resp[4][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               seedOk();
               f.resp[4][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               seedOk();
               wr<uint32_t>(F.ped, 0x584, 0x100u); // bInVehicle
               f.resp[4][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.isGoTo = 0;
               f.resp[4][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               seedOk();
               wr<int32_t>(F.event, 0x20, 1); // moveState 1
               f.resp[4][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               seedOk();
               g_pre.group = 0;
               g_pre.goingDoor = 0;
               f.resp[4][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               seedOk();
               wr<int32_t>(F.event, 0x20, 9);
               g_pre.group = 1;
               g_pre.goingDoor = 1;
               f.resp[4][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
               resetState(side);
               seedOk();
               wr<int32_t>(F.event, 0x20, 5);
               wr<float>(F.simplest, 0x14, -1.5f);
               wr<float>(F.simplest, 0x18, 0.25f);
               wr<float>(F.simplest, 0x1C, 4.0f);
               g_pre.group = 0;
               g_pre.goingDoor = 1;
               f.resp[4][side](F.handler, F.event, nullptr,
                               F.simplest);
               dumpState();
           });
}

DT_TEST(wave92, w92_ev_lowanger,
        "_ZN13CEventHandler31ComputeLowAngerAtPlayerResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_low)) return;
    script(c,
           {"DuckCtor(arena0,0,65535,-1)", "NewTask(56)->arena0",
            "FindPlayerPed(-1)->player", "FindPlayerPed(-1)->null",
            "KillPedOnFootCtor(arena0,player,-1,0,0,0,1)",
            "KillPedOnFootCtor(arena0,null,-1,0,0,0,1)",
            "SmartFleeCtor(arena0,player,0,61.500000,4321,777,"
            "2.250000)",
            "state resp=null", "state resp=sentinel",
            "state resp=arena0"},
           {"Say", "BadVirtual"},
           "w92 lowanger taskType dispatch", [&](int side) {
               Fixture& F = g_fix[side];
               const int16_t types[] = {200, 0x1AB, 0x3E8, 0x38F,
                                        0x123};
               for (int16_t t : types) {
                   resetState(side);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[5][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
               resetState(side);
               g_pre.findPlayer = 0;
               wr<int16_t>(F.event, 0x0E, 0x3E8);
               f.resp[5][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}

DT_TEST(wave92, w92_ev_highanger,
        "_ZN13CEventHandler32ComputeHighAngerAtPlayerResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_high)) return;
    script(c,
           {"DuckCtor(arena0,0,65535,-1)", "NewTask(56)->arena0",
            "FindPlayerPed(-1)->player",
            "KillPedOnFootCtor(arena0,player,-1,0,0,0,1)",
            "SmartFleeCtor(arena0,player,0,61.500000,4321,777,"
            "2.250000)",
            "state resp=null", "state resp=sentinel",
            "state resp=arena0"},
           {"Say", "BadVirtual"},
           "w92 highanger taskType dispatch", [&](int side) {
               Fixture& F = g_fix[side];
               const int16_t types[] = {200, 0x1AB, 0x3E8, 0x38F,
                                        0x123};
               for (int16_t t : types) {
                   resetState(side);
                   wr<int16_t>(F.event, 0x0E, t);
                   f.resp[6][side](F.handler, F.event, nullptr,
                                   nullptr);
                   dumpState();
               }
           });
}

DT_TEST(wave92, w92_ev_water,
        "_ZN13CEventHandler26ComputeWaterCannonResponseEP6CEventP5CTaskS3_") {
    using namespace wave92;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_water)) return;
    script(c,
           {"Say(ped,344,0,1.000000,0,0,0)", "NewTask(40)->arena0",
            "ComputePedHitSide(ped,(0.000000,0.000000,0.000000))->2",
            "ComputePedHitSide(ped,(2.000000,-1.000000,5.000000))->-1",
            "ComputePedHitSide(ped,(0.100000,0.000000,0.000000))->0",
            "FallAndGetUpCtor(arena0,2,0)",
            "FallAndGetUpCtor(arena0,-1,0)",
            "FallAndGetUpCtor(arena0,0,0)",
            "ApplyMoveForce(ped,(0.000000,0.000000,0.750000))",
            "ApplyMoveForce(ped,(0.000000,0.000000,2.500000))",
            "vel=(0.000000,0.000000)", "vel=(0.191156,-0.058817)",
            "vel=(0.030000,0.000000)", "state resp=arena0"},
           {"DuckCtor", "BadVirtual"},
           "w92 water say+hitside+force+clamp", [&](int side) {
               Fixture& F = g_fix[side];
               resetState(side);
               g_pre.hitSide = 2;
               f.resp[7][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               g_pre.hitSide = -1;
               wr<float>(F.event, 0x1C, 2.0f);
               wr<float>(F.event, 0x20, -1.0f);
               wr<float>(F.event, 0x24, 5.0f);
               wr<float>(F.ped, 0x68, 0.1f);
               wr<float>(F.ped, 0x6C, 0.2f);
               f.resp[7][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
               resetState(side);
               g_pre.hitSide = 0;
               F.timeStep = 1.25f;
               wr<float>(F.event, 0x1C, 0.1f);
               f.resp[7][side](F.handler, F.event, nullptr, nullptr);
               dumpState();
           });
}
