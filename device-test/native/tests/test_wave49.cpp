// Differential A/B wave 49: upgrade parsial gelombang 19 --
// cluster CAudioEngine TU Audio/AudioEngine.cpp (24 dari 25
// simbol sisa TU itu; Shutdown ditolak, lihat bawah).
// HEAD 85220cb, verified 12.636/18.265.
//
// Asal parsial: proposals/worldaudio/07-audio-engine.md
// memberi parsial/tidak-bisa ke semua simbol ini (Service/
// Reset/Preload*/StopCutsceneTrack busy-wait + manager
// hidup, InitialisePostLoading alloc + busy-wait bank,
// delegasi Report*/StartRadio/DisplayRadioStationName ke
// sub-entitas/manager hidup, ServiceLoadingTune/StopAmbience
// Track/ResetSoundEffects/StartLoadingTune state manager).
// Alasan-alasan itu gugur dengan perekam GOT pola
// wave37-48: 60 sink diganti perekam preset/queue lewat
// slot GOT di kedua DSO (slot rev "rev_<mangled>", fallback
// nama polos, keduanya dipatch bila dua-duanya ada; semua
// slot bernama sama dipatch): sub-entitas embedded
// (Frontend/Script/Collision/GlobalWeapon/Weapon/Door
// AddAudioEvent/Service/Reset/Report*/Initialise),
// manager global (Hardware Service/GetTrackPlayTime/
// GetChannelPlayTimes/IsSoundBankLoaded/fader, SoundManager
// Service/Reset/PauseManually, Radio Service/Reset/IsRadioOn/
// IsVehicleRadioActive/StartRadio x2/StopRadio/
// GetCurrentRadioStationID/DisplayRadioStationName,
// Cutscene Service/IsCutsceneTrackActive/
// GetCutsceneTrackStatus/PreloadCutsceneTrack/
// PreloadBeatTrack/StopCutsceneTrack, Ambience Service/
// Reset/IsAmbienceTrackActive/StopAmbienceTrack/
// StopSpecialMissionAmbienceTrack), statik Weather/
// PedSpeech/PoliceScanner, FindPlayerPed,
// StaticGetPlayerVehicleAudioSettingsForRadio,
// OS_ThreadSleep (perekam, tidak tidur sungguhan),
// OS_TimeMS (preset), CPhysical ctor (model memset 0x5A),
// operator new (arena fabrikasi per urutan alokasi, ukuran
// dilog). Predikat busy-wait (IsRadioOn/IsAmbienceTrack
// Active/IsCutsceneTrackActive/IsSoundBankLoaded) memakai
// queue preset per skrip sehingga loop WaitUntilInactive
// dan loop bank-loaded benar-benar berputar 0/1/2 kali
// teramati, bukan hanya gate-off. 10 global data juga
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi (AEAudioHardware/AESoundManager/AERadioTrackManager/
// AECutsceneTrackManager/AEAmbienceTrackManager/AudioEngine
// global, CTimer::m_UserPause/m_CodePause,
// CCutsceneMgr::ms_running, vtable
// CAEGlobalWeaponAudioEntity): badan fungsi membaca/
// menulis storage fabrikasi itu dan perekam menerima
// pointer-nya sebagai tag, jadi tidak ada seeding global
// asli 0x9AE0/0x2F50 dan tidak ada state hidup yang
// disentuh. Engine fabrikasi 0x2F50 per sisi (layout
// TERAMATI AudioEngine.h: frontend +0xB8, script +0x300,
// collision +0x5A8, weapon ptr +0x2D48, pedless +0x2D50,
// door +0x2EB0). Panggilan self (StopAmbienceTrack dari
// Reset/Preload*, AudioEngine::Service global dari
// InitialisePostLoading) TIDAK dipatch: badan aslinya
// jalan di kedua sisi di atas sink perekam yang sama,
// jadi log-nya ikut terbanding. Perilaku di seberang sink
// (bank/stream/OpenAL/thread/dialogue sungguhan) bukan
// badan fungsi-fungsi ini dan tidak diklaim; semantik
// perekam/queue dinyatakan eksplisit di atas dan
// model-check per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak dari cluster ini: Shutdown 0x49B180 (sisa TU
// yang sama) -- source rev AudioEngine.cpp asm-label
// referensi datanya salah prefix panjang
// (_ZN13CAEAudioEntity20m_pAudioEventVolumesE dan
// _ZTV13CAEAudioEntity; yang benar 14, TERAMATI
// AEAudioEntity.h), jadi di libdtrev referensi itu
// mengikat stub lokal tanpa nama dynsym: slot GOT-nya
// tidak bisa dialihkan/ditag dengan pola ini tanpa infra
// symtab baru, dan memaskernya akan mengklaim verified
// melebihi bukti linkage-nya. Perbaiki prefix di source
// dulu (kerja integrator, bukan adapter), sesudah itu
// Shutdown trivial dengan pola yang sama. Juga ditolak:
// Initialise 0x5586F4 (TU overlay lain + file EVENTVOL +
// pow/log10 + referensi volumes 13 yang sama) dan
// ~CAudioEngine D2 0x49BB2C (TU header + tiga vtable
// salah prefix 13/21/23 + CAETwinLoopSoundEntityD2
// prefix 23, yang benar 22).
//
// Alasan termurah sesudah wave48: 24 simbol satu TU,
// total badan 3.248 byte, fixture fabrikasi + perekam
// GOT tanpa file/JNI/konteks GL/infra baru. Pembanding
// lebih kecil byte-nya semuanya di daftar hindari:
// Vehicle.cpp callback 11 (1.144 byte) dan
// ClumpModelInfo.cpp 12 (1.372) callback, jpeg/cdstream/
// CustomBuilding/CarPlate/Grass/BreakObject/FileLoader/
// skeleton/OAL/RQES2/fluff/InteriorShop. Pembanding
// non-hindari berikutnya lebih mahal: Game.cpp 15
// (4.896 byte, Init/Shutdown global), Events.cpp 12
// (6.624), InteriorGroup_c 15 (7.628), VehicleModelInfo
// 34 (7.576), Building.cpp 9 (4 D0 deleting-dtor),
// CRope/CRopes 8 (Update 5.588 byte fisika), CCollision
// 13, CAEPedSpeechAudioEntity 11, Interior_c 10,
// CPlayerInfo 13, Fire/ProjectileInfo/Coronas/
// InteriorOffice 7 (di bawah batas cluster sendirian),
// dan daftar hindari wave39-48 tetap: CCheat, NVEvent,
// RwIm2D/CFont, jpeg, deflate, png_image, mpg123, OpenAL,
// NvAPK, RQ, CdStream, EmuRenderTarget, OAL,
// InteriorShop/BreakObject/clouds/fluff, Rs*, baintogl,
// ImplShader, RQES2, CGlass/C3dMarkers/CMirrors,
// im3dpipe, callback, CustomBuilding, RwRenderState,
// OpenGLLights, CShadowCamera, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, GrassRenderer,
// CarPlateMgr, CFileLoader, CAEAudioHardware (sebagai
// cluster; di sini hanya sink perekam), p2core,
// ProcObjects, MP3BankLoader, AEStream, ColStore/
// IplStore, Shopping, Building D0, CRope, CCollision,
// CAEPedSpeech, Interior_c, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice.
//
// Klaim file ini: 24 simbol, 24 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.862 baris; sesudah file ini
// 1.838 baris), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w49_service        Service 0x49A900
//   w49_loading_tune   ServiceLoadingTune 0x49AB14
//   w49_init_post      InitialisePostLoading 0x49AC38
//   w49_reset          Reset 0x49AE1C
//   w49_stop_ambience  StopAmbienceTrack 0x49B03C
//   w49_reset_sfx      ResetSoundEffects 0x49B0C0
//   w49_report_collision ReportCollision 0x49B358
//   w49_report_glass   ReportGlassCollisionEvent 0x49B378
//   w49_water_phys     ReportWaterSplash(phys) 0x49B384
//   w49_water_vec      ReportWaterSplash(vec) 0x49B38C
//   w49_report_weapon  ReportWeaponEvent 0x49B394
//   w49_report_door    ReportDoorMovement 0x49B39C
//   w49_start_radio_aa StartRadio(a,a) 0x49B3B4
//   w49_start_radio_set StartRadio(settings) 0x49B418
//   w49_display_station DisplayRadioStationName 0x49B52C
//   w49_preload_cut    PreloadCutsceneTrack 0x49B548
//   w49_stop_cut       StopCutsceneTrack 0x49B6D0
//   w49_preload_beat   PreloadBeatTrack 0x49B7EC
//   w49_mission_vec    ReportMissionAudioEvent(vec)
//                      0x49BA84
//   w49_mission_object ReportMissionAudioEvent(object)
//                      0x49BA8C
//   w49_mission_ped    ReportMissionAudioEvent(ped)
//                      0x49BA9C
//   w49_mission_vehicle ReportMissionAudioEvent(vehicle)
//                      0x49BAAC
//   w49_mission_phys   ReportMissionAudioEvent(phys,f,f)
//                      0x49BABC
//   w49_start_loading  StartLoadingTune 0x49BAE8
//
// Cakupan cabang:
// - Service: pause user/code (event 0x24 dilewati, tiga
//   fader 1.0), cutscene running (non-stream 0.0), normal
//   (non-stream 1.0); trackTime -4 playing on/off
//   (stopping di-set), -6 stopping on/off x vehicle-radio
//   on/off (restart radio settings), nilai lain; player
//   null/non-null x weapon null/non-null (ambient gun
//   fire); urutan penuh frontend/hardware/manager/script/
//   ped-speech/sound/police.
// - ServiceLoadingTune: current<factor (naik 0.005 dan
//   cap fmin ke factor), current>factor, sama.
// - InitialisePostLoading: Service global sungguhan di
//   atas sink, collision init, alloc weapon 0xC8 +
//   physical 0x198 (field/vptr/weapon Initialise), bank
//   loaded lulus pertama, gagal bank ke-2 lalu lulus
//   (sleep 20000 + hardware Service), gagal bank
//   terakhir lalu lulus; OS_TimeMS quirk dibuang.
// - Reset: radio on (wait 2 putaran), ambience aktif
//   (StopAmbienceTrack self wait 1 putaran +
//   StopSpecialMission), cutscene aktif (wait 1 putaran),
//   semua inactive; weapon null/non-null; urutan reset
//   penuh + PauseManually(1) + field engine di-reset.
// - StopAmbienceTrack: wait=0, wait=1 loop 2 putaran,
//   wait=1 sudah inactive.
// - ResetSoundEffects: urutan penuh, weapon ptr utuh.
// - Report*: argumen diteruskan persis (surface/normal
//   null+non-null/float/event 0xA3 door/weapon ptr null
//   tanpa null-check quirk), this embedded yang benar.
// - StartRadio: status cutscene 0/non-nol x playing
//   on/off (settings), argumen (station,a,0.0,0).
// - PreloadCutscene/Beat: StopCurrentTrack empat cabang
//   (radio on + station disimpan + wait, ambience,
//   cutscene aktif + wait, semua inactive) lalu preload
//   (track,a) / (track,0).
// - StopCutsceneTrack: restart=1 station>=0 vehicle
//   on/off, station<0 vehicle on/off (settings), wait
//   loop; restart=0 playing on/off (stopping quirk).
// - DisplayRadioStationName/StartLoadingTune: delegasi
//   persis (event 0x32 + sound Service).
//
// Kalau slot GOT sink/global mana pun tidak ada di salah
// satu DSO (panggilan/akses langsung / nama slot rev beda
// dari dua kandidat), setup gagal eksplisit: klaim tidak
// diturunkan ke bukti state-akhir saja dan simbol tetap
// reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-60 sink + 10 global di kedua
// DSO, nama slot rev-nya, dan apakah operator new /
// vtable GlobalWeapon terikat lewat GOT bernama belum
// terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat device-test/tools/
// gen_includes.py. Case yang lulus menaikkan tepat simbol
// daftarnya; tidak ada yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <type_traits>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave49 {

// ---------------------------------------------------- outcome + fake
bool g_inClaim = false;
bool g_inRecorder = false;
// Guard perekam (fix cluster A crash-massal batch34): dipasang
// SEBELUM string log dibangun dan dilepas sesudah lokal string
// hancur, agar alokasi/dealokasi perekam sendiri passthrough ke
// allocator asli, bukan arena/nullptr/rekursi delete. Adapter +
// kode rev satu DSO: slot GOT allocator yang sama dipakai badan
// rev dan std::string/vector adapter.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
// Implementasi asli allocator per DSO: nilai slot GOT lama saat
// patch (GotPatch.old di setup), bukan dlsym RTLD_NEXT (urutan
// interposisi tidak deterministik di sini). Passthrough memakai
// old sisi rev bila ada: kode adapter hidup di DSO rev, jadi
// pasangan alloc/delete adapter harus memakai allocator yang
// sama walau g_side sedang menunjuk sisi orig; alokasi badan
// orig hanya terjadi di dalam claim (log+arena preset).
void* g_realOperatorNew[2] = {};
void* realFn(void* perSide[2]) {
    return perSide[1] ? perSide[1] : perSide[0];
}
void captureReal(const std::string& name, int side, void* old) {
    if (!old) return;
    struct Ent {
        const char* plain;
        const char* rev;
        void** slot;
    };
    const Ent ents[] = {{"_Znwm", "rev__Znwm", g_realOperatorNew}};
    for (const Ent& e : ents) {
        // Nama polos menang atas rev_: slot polos DSO rev
        // dipakai adapter sendiri.
        if (name == e.plain)
            e.slot[side] = old;
        else if (name == e.rev && !e.slot[side])
            e.slot[side] = old;
    }
}
std::vector<std::string> g_out;
void out(const std::string& s) {
    bool saved = g_inRecorder;
    g_inRecorder = true;
    g_out.push_back(s);
    g_inRecorder = saved;
}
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
struct Vec3 {
    float x, y, z;
};
std::string vecLog(const Vec3& v) {
    return "(" + fbits(v.x) + "," + fbits(v.y) + "," +
           fbits(v.z) + ")";
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off,
                sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

// Layout TERAMATI (lihat header file).
constexpr size_t kEngSize = 0x2F50;
constexpr size_t kFrontend = 0xB8;
constexpr size_t kScript = 0x300;
constexpr size_t kCollision = 0x5A8;
constexpr size_t kWeaponPtr = 0x2D48;
constexpr size_t kPedless = 0x2D50;
constexpr size_t kDoor = 0x2EB0;

struct Fixture {
    alignas(16) unsigned char eng[kEngSize];
    alignas(16) unsigned char geng[kEngSize];
    alignas(16) unsigned char hw[0x100];
    alignas(16) unsigned char soundMgr[0x100];
    alignas(16) unsigned char radio[0x100];
    alignas(16) unsigned char cut[0x100];
    alignas(16) unsigned char amb[0x100];
    alignas(16) unsigned char weapon[0xC8];
    alignas(16) unsigned char phys[0x198];
    alignas(16) unsigned char settings[0x40];
    alignas(16) unsigned char ent[4][0x40];
    alignas(16) unsigned char ped[0x40];
    alignas(16) unsigned char alloc[2][0x200];
    alignas(16) unsigned char vtWeapon[0x40];
    Vec3 vec[2];
    uint8_t userPause = 0;
    uint8_t codePause = 0;
    uint8_t cutRunning = 0;
};
Fixture g_fix[2];
int g_side = 0;

unsigned char* engP(int side) { return g_fix[side].eng; }
unsigned char* gengP(int side) { return g_fix[side].geng; }

std::string tagPtr(const void* p) {
    if (!p) return "null";
    int side = g_side;
    Fixture& F = g_fix[side];
    const unsigned char* q =
        static_cast<const unsigned char*>(p);
    auto inRange = [&](const unsigned char* base, size_t n) {
        return q >= base && q < base + n;
    };
    auto engTag = [&](const unsigned char* base,
                      const char* name) -> std::string {
        size_t off = q - base;
        const struct {
            size_t off;
            const char* suffix;
        } subs[] = {{0, ""},
                    {kFrontend, ".FRONTEND"},
                    {kScript, ".SCRIPT"},
                    {kCollision, ".COLLISION"},
                    {kPedless, ".PEDLESS"},
                    {kDoor, ".DOOR"}};
        for (auto& s : subs)
            if (off == s.off) return name + std::string(s.suffix);
        return name + ("+" + hexOff((long long)off));
    };
    if (inRange(F.eng, kEngSize)) return engTag(F.eng, "ENG");
    if (inRange(F.geng, kEngSize))
        return engTag(F.geng, "GENG");
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
        size_t stride;
    };
    const Range ranges[] = {
        {F.hw, sizeof F.hw, "HW", sizeof F.hw},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR",
         sizeof F.soundMgr},
        {F.radio, sizeof F.radio, "RADIO", sizeof F.radio},
        {F.cut, sizeof F.cut, "CUTSCENE", sizeof F.cut},
        {F.amb, sizeof F.amb, "AMBIENCE", sizeof F.amb},
        {F.weapon, sizeof F.weapon, "WEAPON",
         sizeof F.weapon},
        {F.phys, sizeof F.phys, "PHYS", sizeof F.phys},
        {F.settings, sizeof F.settings, "SETTINGS",
         sizeof F.settings},
        {F.ent[0], sizeof F.ent, "E", 0x40},
        {F.ped, sizeof F.ped, "PED", sizeof F.ped},
        {F.alloc[0], sizeof F.alloc, "ALLOC", 0x200},
        {F.vtWeapon, sizeof F.vtWeapon, "VT_WEAPON",
         sizeof F.vtWeapon},
    };
    for (const Range& r : ranges) {
        if (!inRange(r.base, r.n)) continue;
        size_t off = q - r.base;
        size_t idx = off / r.stride;
        size_t sub = off % r.stride;
        std::string t = r.name;
        if (r.stride != r.n) t += num((long long)idx);
        if (sub) t += "+" + hexOff((long long)sub);
        return t;
    }
    if (q == reinterpret_cast<unsigned char*>(&F.vec[0]))
        return "VEC0";
    if (q == reinterpret_cast<unsigned char*>(&F.vec[1]))
        return "VEC1";
    return "BADPTR";
}

void seedEngine(unsigned char* e, int8_t station,
                int32_t handle) {
    std::memset(e, 0xA5, kEngSize);
    wr<uint8_t>(e, 0, 0);      // playing mission complete
    wr<uint8_t>(e, 1, 0);      // stopping mission complete
    wr<int8_t>(e, 2, station); // station before cutscene
    wr<int32_t>(e, 4, handle); // stream client handle
    wr<void*>(e, kWeaponPtr, nullptr);
}
void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    seedEngine(F.eng, -3, 5);
    seedEngine(F.geng, -4, 6);
    std::memset(F.hw, 0x5A, sizeof F.hw);
    std::memset(F.soundMgr, 0x5A, sizeof F.soundMgr);
    std::memset(F.radio, 0x5A, sizeof F.radio);
    std::memset(F.cut, 0x5A, sizeof F.cut);
    std::memset(F.amb, 0x5A, sizeof F.amb);
    std::memset(F.weapon, 0xA5, sizeof F.weapon);
    std::memset(F.phys, 0xA5, sizeof F.phys);
    std::memset(F.settings, 0x5A, sizeof F.settings);
    std::memset(F.ent, 0x5A, sizeof F.ent);
    std::memset(F.ped, 0x5A, sizeof F.ped);
    std::memset(F.alloc, 0xA5, sizeof F.alloc);
    std::memset(F.vtWeapon, 0x5A, sizeof F.vtWeapon);
    F.vec[0] = {1.0f, 2.0f, 3.0f};
    F.vec[1] = {-4.0f, 5.5f, 6.0f};
    F.userPause = 0;
    F.codePause = 0;
    F.cutRunning = 0;
}
std::string engState(const char* name, unsigned char* e) {
    return std::string(name) + "{play=" + num(e[0]) +
           ",stop=" + num(e[1]) +
           ",station=" + num(rd<int8_t>(e, 2)) +
           ",handle=" + num(rd<int32_t>(e, 4)) +
           ",weapon=" + tagPtr(rd<void*>(e, kWeaponPtr)) + "}";
}
std::string stateLog(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::string mid;
    for (int i = 0; i < 32; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x",
                      F.alloc[0][0x98 + i]);
        mid += buf;
    }
    return "state(" + engState("eng", F.eng) + "," +
           engState("geng", F.geng) + ",alloc0{vptr=" +
           tagPtr(rd<void*>(F.alloc[0], 0)) +
           ",f20=" + tagPtr(rd<void*>(F.alloc[0], 0x20)) +
           ",u90=" + num(rd<uint16_t>(F.alloc[0], 0x90)) +
           ",u92=" + num(F.alloc[0][0x92]) + ",mid=" + mid +
           ",phys=" + tagPtr(rd<void*>(F.alloc[0], 0xB8)) +
           ",c0=" + num(F.alloc[0][0xC0]) + "},weapon{vptr=" +
           tagPtr(rd<void*>(F.weapon, 0)) +
           ",phys=" + tagPtr(rd<void*>(F.weapon, 0xB8)) +
           "})";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<int> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<int> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    // Nilai berikutnya; queue tak di-set = default tanpa
    // marker, queue habis = default + marker EMPTY di log.
    int next(int def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) {
            mark = ":EMPTY";
            return def;
        }
        return v[i++];
    }
};
struct Preset {
    Queue radioOn, ambActive, cutActive, vehRadio, cutStatus,
        stationId, trackTime, bankLoaded, player, settingsQ;
    std::vector<float> effectsFader;
    size_t effectsIdx = 0;
    int allocIdx = 0;
    uint32_t timeMs = 424242;
};
Preset g_pre;
void resetRun() {
    g_inClaim = false;
    g_inRecorder = false;
    g_out.clear();
    g_pre = Preset{};
}

// ---------------------------------------------------------- perekam
#define REC_VOID(fn, label)                                            \
    void fn(void* self) {                                              \
        RecGuard recGuard;                                             \
        out(std::string(label) + "(" + tagPtr(self) + ")");            \
    }
#define REC_THIS_I(fn, label)                                          \
    void fn(void* self, int32_t a) {                                   \
        RecGuard recGuard;                                             \
        out(std::string(label) + "(" + tagPtr(self) + "," +            \
            num(a) + ")");                                             \
    }
#define REC_THIS_F(fn, label)                                          \
    void fn(void* self, float a) {                                     \
        RecGuard recGuard;                                             \
        out(std::string(label) + "(" + tagPtr(self) + "," +            \
            fbits(a) + ")");                                           \
    }
#define REC_PRED(fn, label, queue, def)                                \
    int32_t fn(void* self) {                                           \
        RecGuard recGuard;                                             \
        std::string mark;                                              \
        int32_t v = g_pre.queue.next(def, mark);                       \
        out(std::string(label) + "(" + tagPtr(self) + ")->" +          \
            num(v) + mark);                                            \
        return v;                                                      \
    }

REC_VOID(recFrontendReset, "Frontend::Reset")
REC_VOID(recScriptService, "Script::Service")
REC_VOID(recScriptReset, "Script::Reset")
REC_VOID(recCollisionService, "Collision::Service")
REC_VOID(recCollisionReset, "Collision::Reset")
REC_VOID(recCollisionInitPost, "Collision::InitialisePostLoading")
REC_VOID(recGlobalWeaponAmbient,
         "GlobalWeapon::ServiceAmbientGunFire")
REC_VOID(recWeaponInitialise, "Weapon::Initialise")
REC_VOID(recWeaponReset, "Weapon::Reset")
REC_VOID(recHwService, "HW::Service")
REC_VOID(recSoundService, "SoundMgr::Service")
REC_VOID(recSoundReset, "SoundMgr::Reset")
REC_VOID(recRadioReset, "Radio::Reset")
REC_VOID(recRadioDisplay, "Radio::DisplayRadioStationName")
REC_VOID(recCutStop, "Cutscene::StopCutsceneTrack")
REC_VOID(recAmbReset, "Ambience::Reset")
REC_VOID(recAmbStop, "Ambience::StopAmbienceTrack")
REC_VOID(recAmbStopSpecial,
         "Ambience::StopSpecialMissionAmbienceTrack")
REC_THIS_I(recSoundPause, "SoundMgr::PauseManually")
REC_THIS_I(recRadioService, "Radio::Service")
REC_THIS_I(recCutService, "Cutscene::Service")
REC_THIS_I(recAmbService, "Ambience::Service")
REC_THIS_F(recHwSetMusic, "HW::SetMusicFader")
REC_THIS_F(recHwSetEffects, "HW::SetEffectsFader")
REC_THIS_F(recHwSetNonStream, "HW::SetNonStreamFader")
REC_PRED(recRadioIsOn, "Radio::IsRadioOn", radioOn, 0)
REC_PRED(recRadioVehActive, "Radio::IsVehicleRadioActive",
         vehRadio, 0)
REC_PRED(recCutIsActive, "Cutscene::IsCutsceneTrackActive",
         cutActive, 0)
REC_PRED(recAmbIsActive, "Ambience::IsAmbienceTrackActive",
         ambActive, 0)
REC_PRED(recCutStatus, "Cutscene::GetCutsceneTrackStatus",
         cutStatus, 0)
REC_PRED(recRadioStationId, "Radio::GetCurrentRadioStationID",
         stationId, 7)
REC_PRED(recHwTrackTime, "HW::GetTrackPlayTime", trackTime,
         12345)

void recWeatherReset() { RecGuard recGuard; out("Weather::StaticReset()"); }
void recPedSpeechService() { RecGuard recGuard; out("PedSpeech::Service()"); }
void recPedSpeechReset() { RecGuard recGuard; out("PedSpeech::Reset()"); }
void recPoliceService() { RecGuard recGuard; out("PoliceScanner::Service()"); }
void recPoliceReset() { RecGuard recGuard; out("PoliceScanner::Reset()"); }

void recFrontendAdd(void* self, int32_t event, float a,
                    float b) {
    RecGuard recGuard;
    out("Frontend::AddAudioEvent(" + tagPtr(self) + "," +
        num(event) + "," + fbits(a) + "," + fbits(b) + ")");
}
void recScriptMissionVec(void* self, int32_t event, Vec3* pos) {
    RecGuard recGuard;
    out("Script::ReportMissionAudioEvent(" + tagPtr(self) +
        "," + num(event) + "," + tagPtr(pos) + "=" +
        vecLog(*pos) + ")");
}
void recScriptMissionPhys(void* self, int32_t event, void* phys,
                          float a, float b) {
    RecGuard recGuard;
    out("Script::ReportMissionAudioEvent(" + tagPtr(self) +
        "," + num(event) + "," + tagPtr(phys) + "," + fbits(a) +
        "," + fbits(b) + ")");
}
void recCollisionReport(void* self, void* a, void* b,
                        int32_t surfA, int32_t surfB, Vec3* pos,
                        Vec3* normal, float vol, float factor,
                        int32_t x, int32_t y) {
    RecGuard recGuard;
    out("Collision::ReportCollision(" + tagPtr(self) + "," +
        tagPtr(a) + "," + tagPtr(b) + "," + num(surfA) + "," +
        num(surfB) + "," + tagPtr(pos) + "=" + vecLog(*pos) +
        "," +
        (normal ? tagPtr(normal) + "=" + vecLog(*normal)
                : std::string("null")) +
        "," + fbits(vol) + "," + fbits(factor) + "," + num(x) +
        "," + num(y) + ")");
}
void recCollisionGlass(void* self, int32_t event, Vec3* pos,
                       uint32_t a) {
    RecGuard recGuard;
    out("Collision::ReportGlassCollisionEvent(" + tagPtr(self) +
        "," + num(event) + "," + tagPtr(pos) + "=" +
        vecLog(*pos) + "," + num(a) + ")");
}
void recCollisionWaterPhys(void* self, void* phys, float vol,
                           int32_t a) {
    RecGuard recGuard;
    out("Collision::ReportWaterSplash(" + tagPtr(self) + "," +
        tagPtr(phys) + "," + fbits(vol) + "," + num(a) + ")");
}
void recCollisionWaterVec(void* self, Vec3 pos, float vol) {
    RecGuard recGuard;
    out("Collision::ReportWaterSplash(" + tagPtr(self) + "," +
        vecLog(pos) + "," + fbits(vol) + ")");
}
void recGlobalWeaponAdd(void* self, int32_t event,
                        int32_t weapon, void* phys) {
    RecGuard recGuard;
    out("GlobalWeapon::AddAudioEvent(" + tagPtr(self) + "," +
        num(event) + "," + num(weapon) + "," + tagPtr(phys) +
        ")");
}
void recDoorAdd(void* self, int32_t event, void* phys) {
    RecGuard recGuard;
    out("Door::AddAudioEvent(" + tagPtr(self) + "," + num(event) +
        "," + tagPtr(phys) + ")");
}
void recHwChannelTimes(void* self, int32_t channel, void* times) {
    RecGuard recGuard;
    out("HW::GetChannelPlayTimes(" + tagPtr(self) + "," +
        num(channel) + "," + tagPtr(times) + ")");
}
int32_t recHwBankLoaded(void* self, int32_t bank, int32_t slot) {
    RecGuard recGuard;
    std::string mark;
    int32_t v = g_pre.bankLoaded.next(1, mark);
    out("HW::IsSoundBankLoaded(" + tagPtr(self) + "," + num(bank) +
        "," + num(slot) + ")->" + num(v) + mark);
    return v;
}
float recHwGetEffects(void* self) {
    RecGuard recGuard;
    float v = 0.25f;
    std::string mark;
    if (!g_pre.effectsFader.empty()) {
        if (g_pre.effectsIdx < g_pre.effectsFader.size())
            v = g_pre.effectsFader[g_pre.effectsIdx++];
        else
            mark = ":EMPTY";
    }
    out("HW::GetEffectsFader(" + tagPtr(self) + ")->" + fbits(v) +
        mark);
    return v;
}
void recRadioStartAA(void* self, int32_t station, int32_t a,
                     float b, int32_t c) {
    RecGuard recGuard;
    out("Radio::StartRadio(" + tagPtr(self) + "," + num(station) +
        "," + num(a) + "," + fbits(b) + "," + num(c) + ")");
}
void recRadioStartSet(void* self, void* settings) {
    RecGuard recGuard;
    out("Radio::StartRadio(" + tagPtr(self) + "," +
        tagPtr(settings) + ")");
}
void recRadioStop(void* self, void* settings, int32_t a) {
    RecGuard recGuard;
    out("Radio::StopRadio(" + tagPtr(self) + "," +
        tagPtr(settings) + "," + num(a) + ")");
}
void recCutPreloadCut(void* self, int32_t track, int32_t a) {
    RecGuard recGuard;
    out("Cutscene::PreloadCutsceneTrack(" + tagPtr(self) + "," +
        num(track) + "," + num(a) + ")");
}
void recCutPreloadBeat(void* self, int32_t track, int32_t a) {
    RecGuard recGuard;
    out("Cutscene::PreloadBeatTrack(" + tagPtr(self) + "," +
        num(track) + "," + num(a) + ")");
}
void* recFindPlayer(int32_t idx) {
    RecGuard recGuard;
    std::string mark;
    int32_t v = g_pre.player.next(0, mark);
    void* ret = v >= 0 ? (void*)g_fix[g_side].ped : nullptr;
    out("FindPlayerPed(" + num(idx) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* recStaticSettings() {
    RecGuard recGuard;
    std::string mark;
    int32_t v = g_pre.settingsQ.next(1, mark);
    void* ret = v ? (void*)g_fix[g_side].settings : nullptr;
    out("StaticGetSettings()->" + tagPtr(ret) + mark);
    return ret;
}
void recThreadSleep(int32_t ms) {
    RecGuard recGuard;
    out("OS_ThreadSleep(" + num(ms) + ")");
}
uint32_t recTimeMs() {
    RecGuard recGuard;
    out("OS_TimeMS()->" + num(g_pre.timeMs));
    return g_pre.timeMs;
}
void recPhysicalCtor(void* self) {
    RecGuard recGuard;
    std::memset(self, 0x5A, 0x198);
    out("CPhysical::CPhysical(" + tagPtr(self) + ")");
}
void* recOperatorNew(size_t size) {
    if (!g_inClaim || g_inRecorder) {
        // Di luar claim / di dalam perekam: passthrough asli
        // (alokasi adapter/perekam sendiri sesudah setup).
        if (void* real = realFn(g_realOperatorNew))
            return reinterpret_cast<void* (*)(size_t)>(real)(size);
        return nullptr;  // setup gagal eksplisit, old belum ada
    }
    RecGuard recGuard;
    int idx = g_pre.allocIdx++;
    void* ret = idx < 2 ? (void*)g_fix[g_side].alloc[idx]
                        : nullptr;
    out("operator new(" + num((long long)size) + ")->" +
        tagPtr(ret));
    return ret;
}

// ------------------------------------------------------- GOT perekam
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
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
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(
                    base + rel->r_offset));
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
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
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
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};

using VoidThis = void (*)(void*);
using TuneFn = void (*)(void*, float);
using ByteFn = void (*)(void*, int32_t);
using ReportCollisionFn = void (*)(void*, void*, void*, int32_t,
                                   int32_t, Vec3*, Vec3*, float,
                                   float, int32_t, int32_t);
using ReportGlassFn = void (*)(void*, int32_t, Vec3*);
using WaterPhysFn = void (*)(void*, void*, float, int32_t);
using WaterVecFn = void (*)(void*, Vec3, float);
using ReportWeaponFn = void (*)(void*, int32_t, int32_t, void*);
using ReportDoorFn = void (*)(void*, void*);
using StartRadioAAFn = void (*)(void*, int32_t, int32_t);
using StartRadioSetFn = void (*)(void*, void*);
using PreloadCutFn = void (*)(void*, int32_t, int32_t);
using PreloadBeatFn = void (*)(void*, int32_t);
using MissionVecFn = void (*)(void*, int32_t, Vec3*);
using MissionPhysFn = void (*)(void*, int32_t, void*);
using MissionPhysFFFn = void (*)(void*, int32_t, void*, float,
                                 float);

struct Fns {
    VoidThis service[2], initPost[2], reset[2], resetSfx[2],
        display[2], startLoading[2];
    TuneFn tune[2];
    ByteFn stopAmb[2], stopCut[2];
    ReportCollisionFn reportCollision[2];
    ReportGlassFn reportGlass[2];
    WaterPhysFn waterPhys[2];
    WaterVecFn waterVec[2];
    ReportWeaponFn reportWeapon[2];
    ReportDoorFn reportDoor[2];
    StartRadioAAFn startRadioAA[2];
    StartRadioSetFn startRadioSet[2];
    PreloadCutFn preloadCut[2];
    PreloadBeatFn preloadBeat[2];
    MissionVecFn missionVec[2];
    MissionPhysFn missionObject[2], missionPed[2],
        missionVehicle[2];
    MissionPhysFFFn missionPhys[2];
};

// Patch ke-60 slot sink + 10 slot data global kedua DSO;
// anchor = Service per sisi (setup, klaimnya di case
// w49_service).
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_ZN12CAudioEngine7ServiceEv", f.service[0],
                f.service[1]) ||
        !c.pair("_ZN12CAudioEngine18ServiceLoadingTuneEf",
                f.tune[0], f.tune[1]) ||
        !c.pair("_ZN12CAudioEngine21InitialisePostLoadingEv",
                f.initPost[0], f.initPost[1]) ||
        !c.pair("_ZN12CAudioEngine5ResetEv", f.reset[0],
                f.reset[1]) ||
        !c.pair("_ZN12CAudioEngine17StopAmbienceTrackEh",
                f.stopAmb[0], f.stopAmb[1]) ||
        !c.pair("_ZN12CAudioEngine17ResetSoundEffectsEv",
                f.resetSfx[0], f.resetSfx[1]) ||
        !c.pair("_ZN12CAudioEngine15ReportCollisionEP7CEntity"
                "S1_hhR7CVectorPS2_ffhh",
                f.reportCollision[0], f.reportCollision[1]) ||
        !c.pair("_ZN12CAudioEngine25ReportGlassCollisionEvent"
                "EiR7CVector",
                f.reportGlass[0], f.reportGlass[1]) ||
        !c.pair("_ZN12CAudioEngine17ReportWaterSplash"
                "EP9CPhysicalfh",
                f.waterPhys[0], f.waterPhys[1]) ||
        !c.pair("_ZN12CAudioEngine17ReportWaterSplash"
                "E7CVectorf",
                f.waterVec[0], f.waterVec[1]) ||
        !c.pair("_ZN12CAudioEngine17ReportWeaponEvent"
                "Ei11eWeaponTypeP9CPhysical",
                f.reportWeapon[0], f.reportWeapon[1]) ||
        !c.pair("_ZN12CAudioEngine18ReportDoorMovement"
                "EP9CPhysical",
                f.reportDoor[0], f.reportDoor[1]) ||
        !c.pair("_ZN12CAudioEngine10StartRadioEaa",
                f.startRadioAA[0], f.startRadioAA[1]) ||
        !c.pair("_ZN12CAudioEngine10StartRadio"
                "EP21tVehicleAudioSettings",
                f.startRadioSet[0], f.startRadioSet[1]) ||
        !c.pair("_ZN12CAudioEngine23DisplayRadioStationNameEv",
                f.display[0], f.display[1]) ||
        !c.pair("_ZN12CAudioEngine20PreloadCutsceneTrackEsh",
                f.preloadCut[0], f.preloadCut[1]) ||
        !c.pair("_ZN12CAudioEngine17StopCutsceneTrackEh",
                f.stopCut[0], f.stopCut[1]) ||
        !c.pair("_ZN12CAudioEngine16PreloadBeatTrackEs",
                f.preloadBeat[0], f.preloadBeat[1]) ||
        !c.pair("_ZN12CAudioEngine23ReportMissionAudioEvent"
                "EtR7CVector",
                f.missionVec[0], f.missionVec[1]) ||
        !c.pair("_ZN12CAudioEngine23ReportMissionAudioEvent"
                "EtP7CObject",
                f.missionObject[0], f.missionObject[1]) ||
        !c.pair("_ZN12CAudioEngine23ReportMissionAudioEvent"
                "EtP4CPed",
                f.missionPed[0], f.missionPed[1]) ||
        !c.pair("_ZN12CAudioEngine23ReportMissionAudioEvent"
                "EtP8CVehicle",
                f.missionVehicle[0], f.missionVehicle[1]) ||
        !c.pair("_ZN12CAudioEngine23ReportMissionAudioEvent"
                "EtP9CPhysicalff",
                f.missionPhys[0], f.missionPhys[1]) ||
        !c.pair("_ZN12CAudioEngine16StartLoadingTuneEv",
                f.startLoading[0], f.startLoading[1]))
        return false;
    struct Sink {
        const char* mangled;
        void* fn;
    };
    const Sink sinks[] = {
        {"_ZN22CAEFrontendAudioEntity13AddAudioEventEiff",
         reinterpret_cast<void*>(&recFrontendAdd)},
        {"_ZN22CAEFrontendAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recFrontendReset)},
        {"_ZN20CAEScriptAudioEntity7ServiceEv",
         reinterpret_cast<void*>(&recScriptService)},
        {"_ZN20CAEScriptAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recScriptReset)},
        {"_ZN20CAEScriptAudioEntity23ReportMissionAudioEvent"
         "EtR7CVector",
         reinterpret_cast<void*>(&recScriptMissionVec)},
        {"_ZN20CAEScriptAudioEntity23ReportMissionAudioEvent"
         "EtP9CPhysicalff",
         reinterpret_cast<void*>(&recScriptMissionPhys)},
        {"_ZN23CAECollisionAudioEntity7ServiceEv",
         reinterpret_cast<void*>(&recCollisionService)},
        {"_ZN23CAECollisionAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recCollisionReset)},
        {"_ZN23CAECollisionAudioEntity21InitialisePostLoadingEv",
         reinterpret_cast<void*>(&recCollisionInitPost)},
        {"_ZN23CAECollisionAudioEntity15ReportCollision"
         "EP7CEntityS1_hhR7CVectorPS2_ffhh",
         reinterpret_cast<void*>(&recCollisionReport)},
        {"_ZN23CAECollisionAudioEntity25ReportGlassCollision"
         "EventEiR7CVectorj",
         reinterpret_cast<void*>(&recCollisionGlass)},
        {"_ZN23CAECollisionAudioEntity17ReportWaterSplash"
         "EP9CPhysicalfh",
         reinterpret_cast<void*>(&recCollisionWaterPhys)},
        {"_ZN23CAECollisionAudioEntity17ReportWaterSplash"
         "E7CVectorf",
         reinterpret_cast<void*>(&recCollisionWaterVec)},
        {"_ZN26CAEGlobalWeaponAudioEntity13AddAudioEvent"
         "Ei11eWeaponTypeP9CPhysical",
         reinterpret_cast<void*>(&recGlobalWeaponAdd)},
        {"_ZN26CAEGlobalWeaponAudioEntity21ServiceAmbient"
         "GunFireEv",
         reinterpret_cast<void*>(&recGlobalWeaponAmbient)},
        {"_ZN20CAEWeaponAudioEntity10InitialiseEv",
         reinterpret_cast<void*>(&recWeaponInitialise)},
        {"_ZN20CAEWeaponAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recWeaponReset)},
        {"_ZN18CAEDoorAudioEntity13AddAudioEventEiP9CPhysical",
         reinterpret_cast<void*>(&recDoorAdd)},
        {"_ZN21CAEWeatherAudioEntity11StaticResetEv",
         reinterpret_cast<void*>(&recWeatherReset)},
        {"_ZN23CAEPedSpeechAudioEntity7ServiceEv",
         reinterpret_cast<void*>(&recPedSpeechService)},
        {"_ZN23CAEPedSpeechAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recPedSpeechReset)},
        {"_ZN27CAEPoliceScannerAudioEntity7ServiceEv",
         reinterpret_cast<void*>(&recPoliceService)},
        {"_ZN27CAEPoliceScannerAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recPoliceReset)},
        {"_ZN16CAEAudioHardware7ServiceEv",
         reinterpret_cast<void*>(&recHwService)},
        {"_ZN16CAEAudioHardware16GetTrackPlayTimeEv",
         reinterpret_cast<void*>(&recHwTrackTime)},
        {"_ZN16CAEAudioHardware19GetChannelPlayTimesEsPs",
         reinterpret_cast<void*>(&recHwChannelTimes)},
        {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
         reinterpret_cast<void*>(&recHwBankLoaded)},
        {"_ZN16CAEAudioHardware28GetEffectsFaderScaling"
         "FactorEv",
         reinterpret_cast<void*>(&recHwGetEffects)},
        {"_ZN16CAEAudioHardware26SetMusicFaderScalingFactorEf",
         reinterpret_cast<void*>(&recHwSetMusic)},
        {"_ZN16CAEAudioHardware28SetEffectsFaderScaling"
         "FactorEf",
         reinterpret_cast<void*>(&recHwSetEffects)},
        {"_ZN16CAEAudioHardware30SetNonStreamFaderScaling"
         "FactorEf",
         reinterpret_cast<void*>(&recHwSetNonStream)},
        {"_ZN15CAESoundManager7ServiceEv",
         reinterpret_cast<void*>(&recSoundService)},
        {"_ZN15CAESoundManager5ResetEv",
         reinterpret_cast<void*>(&recSoundReset)},
        {"_ZN15CAESoundManager13PauseManuallyEh",
         reinterpret_cast<void*>(&recSoundPause)},
        {"_ZN20CAERadioTrackManager7ServiceEi",
         reinterpret_cast<void*>(&recRadioService)},
        {"_ZN20CAERadioTrackManager5ResetEv",
         reinterpret_cast<void*>(&recRadioReset)},
        {"_ZN20CAERadioTrackManager9IsRadioOnEv",
         reinterpret_cast<void*>(&recRadioIsOn)},
        {"_ZN20CAERadioTrackManager20IsVehicleRadioActiveEv",
         reinterpret_cast<void*>(&recRadioVehActive)},
        {"_ZN20CAERadioTrackManager10StartRadioEaafh",
         reinterpret_cast<void*>(&recRadioStartAA)},
        {"_ZN20CAERadioTrackManager10StartRadio"
         "EP21tVehicleAudioSettings",
         reinterpret_cast<void*>(&recRadioStartSet)},
        {"_ZN20CAERadioTrackManager9StopRadio"
         "EP21tVehicleAudioSettingsh",
         reinterpret_cast<void*>(&recRadioStop)},
        {"_ZN20CAERadioTrackManager24GetCurrentRadioStation"
         "IDEv",
         reinterpret_cast<void*>(&recRadioStationId)},
        {"_ZN20CAERadioTrackManager23DisplayRadioStationNameEv",
         reinterpret_cast<void*>(&recRadioDisplay)},
        {"_ZN23CAECutsceneTrackManager7ServiceEi",
         reinterpret_cast<void*>(&recCutService)},
        {"_ZN23CAECutsceneTrackManager21IsCutsceneTrack"
         "ActiveEv",
         reinterpret_cast<void*>(&recCutIsActive)},
        {"_ZN23CAECutsceneTrackManager22GetCutsceneTrack"
         "StatusEv",
         reinterpret_cast<void*>(&recCutStatus)},
        {"_ZN23CAECutsceneTrackManager20PreloadCutscene"
         "TrackEsh",
         reinterpret_cast<void*>(&recCutPreloadCut)},
        {"_ZN23CAECutsceneTrackManager16PreloadBeatTrackEsh",
         reinterpret_cast<void*>(&recCutPreloadBeat)},
        {"_ZN23CAECutsceneTrackManager17StopCutsceneTrackEv",
         reinterpret_cast<void*>(&recCutStop)},
        {"_ZN23CAEAmbienceTrackManager7ServiceEi",
         reinterpret_cast<void*>(&recAmbService)},
        {"_ZN23CAEAmbienceTrackManager5ResetEv",
         reinterpret_cast<void*>(&recAmbReset)},
        {"_ZN23CAEAmbienceTrackManager21IsAmbienceTrack"
         "ActiveEv",
         reinterpret_cast<void*>(&recAmbIsActive)},
        {"_ZN23CAEAmbienceTrackManager17StopAmbienceTrackEv",
         reinterpret_cast<void*>(&recAmbStop)},
        {"_ZN23CAEAmbienceTrackManager31StopSpecialMission"
         "AmbienceTrackEv",
         reinterpret_cast<void*>(&recAmbStopSpecial)},
        {"_Z13FindPlayerPedi",
         reinterpret_cast<void*>(&recFindPlayer)},
        {"_ZN21CAEVehicleAudioEntity43StaticGetPlayerVehicle"
         "AudioSettingsForRadioEv",
         reinterpret_cast<void*>(&recStaticSettings)},
        {"_Z14OS_ThreadSleepi",
         reinterpret_cast<void*>(&recThreadSleep)},
        {"_Z9OS_TimeMSv", reinterpret_cast<void*>(&recTimeMs)},
        {"_ZN9CPhysicalC2Ev",
         reinterpret_cast<void*>(&recPhysicalCtor)},
        {"_Znwm", reinterpret_cast<void*>(&recOperatorNew)},
    };
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.service[side]);
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
            captureReal(name, side, s.patches.back().old);
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            bool found = false;
            if (side)
                patchSlots(side,
                           std::string("rev_") + sink.mangled,
                           sink.fn, found);
            patchSlots(side, sink.mangled, sink.fn, found);
            c.check(found,
                    (std::string("w49 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.mangled)
                        .c_str());
            if (!found) ok = false;
        }
    }
    // Slot data global -> storage fabrikasi per sisi.
    struct DataSlot {
        const char* mangled;
        void* value[2];
    };
    const DataSlot data[] = {
        {"AEAudioHardware", {g_fix[0].hw, g_fix[1].hw}},
        {"AESoundManager",
         {g_fix[0].soundMgr, g_fix[1].soundMgr}},
        {"AERadioTrackManager", {g_fix[0].radio, g_fix[1].radio}},
        {"AECutsceneTrackManager", {g_fix[0].cut, g_fix[1].cut}},
        {"AEAmbienceTrackManager", {g_fix[0].amb, g_fix[1].amb}},
        {"AudioEngine", {g_fix[0].geng, g_fix[1].geng}},
        {"_ZN6CTimer11m_UserPauseE",
         {&g_fix[0].userPause, &g_fix[1].userPause}},
        {"_ZN6CTimer11m_CodePauseE",
         {&g_fix[0].codePause, &g_fix[1].codePause}},
        {"_ZN12CCutsceneMgr10ms_runningE",
         {&g_fix[0].cutRunning, &g_fix[1].cutRunning}},
        {"_ZTV26CAEGlobalWeaponAudioEntity",
         {g_fix[0].vtWeapon, g_fix[1].vtWeapon}},
    };
    for (int side = 0; side < 2; ++side) {
        for (const DataSlot& d : data) {
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + d.mangled,
                           d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            c.check(found,
                    (std::string("w49 slot GOT data ") +
                     (side ? "rev " : "orig ") + d.mangled)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w49 GOT patch sink+global audio-engine");
    return ok;
}

// Batas claim: hanya panggilan badan klaim yang g_inClaim=true.
// Seeding preset + state adapter di script() berjalan di luar
// claim, sehingga alokasi adapter passthrough allocator asli,
// bukan arena preset/nullptr.
template <typename Fn, typename... Args>
auto claim(Fn fn, Args... args) -> decltype(fn(args...)) {
    bool saved = g_inClaim;
    g_inClaim = true;
    if constexpr (std::is_void_v<decltype(fn(args...))>) {
        fn(args...);
        g_inClaim = saved;
    } else {
        auto ret = fn(args...);
        g_inClaim = saved;
        return ret;
    }
}

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const char* what, F&& fn) {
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
        std::string msg = std::string(what) + " log beda @" +
                          num((long long)i) + " orig=" +
                          (i < logs[0].size() ? logs[0][i]
                                              : "<habis>") +
                          " rev=" +
                          (i < logs[1].size() ? logs[1][i]
                                              : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, what);
}

} // namespace wave49

// ------------------------------------------------------------- cases
DT_TEST(wave49, w49_service, "_ZN12CAudioEngine7ServiceEv") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side) {
        claim(f.service[side], engP(side));
        out(stateLog(side));
    };
    script(c,
           {"Frontend::AddAudioEvent(ENG.FRONTEND,31,0x0,"
            "0x3f800000)",
            "Frontend::AddAudioEvent(ENG.FRONTEND,36,0x0,"
            "0x3f800000)",
            "HW::GetTrackPlayTime(HW)->12345",
            "HW::GetChannelPlayTimes(HW,5,null)",
            "Cutscene::Service(CUTSCENE,12345)",
            "Ambience::Service(AMBIENCE,12345)",
            "Radio::Service(RADIO,12345)",
            "FindPlayerPed(0)->PED",
            "GlobalWeapon::ServiceAmbientGunFire(WEAPON)",
            "Collision::Service(ENG.COLLISION)",
            "HW::SetNonStreamFader(HW,0x3f800000)",
            "Script::Service(ENG.SCRIPT)",
            "PedSpeech::Service()", "SoundMgr::Service(SOUNDMGR)",
            "PoliceScanner::Service()"},
           "w49 service normal", [&](int side) {
               wr<void*>(engP(side), kWeaponPtr,
                         g_fix[side].weapon);
               run(side);
           });
    script(c,
           {"HW::SetMusicFader(HW,0x3f800000)",
            "HW::SetEffectsFader(HW,0x3f800000)",
            "HW::SetNonStreamFader(HW,0x3f800000)",
            "eng{play=1,stop=1"},
           "w49 service pause user track -4", [&](int side) {
               g_fix[side].userPause = 1;
               engP(side)[0] = 1;
               g_pre.trackTime.set({-4});
               run(side);
           });
    script(c,
           {"Radio::IsVehicleRadioActive(RADIO)->1",
            "StaticGetSettings()->SETTINGS",
            "Radio::StartRadio(RADIO,SETTINGS)",
            "eng{play=0,stop=0"},
           "w49 service pause code track -6 restart",
           [&](int side) {
               g_fix[side].codePause = 1;
               engP(side)[1] = 1;
               g_pre.trackTime.set({-6});
               g_pre.vehRadio.set({1});
               run(side);
           });
    script(c,
           {"HW::SetNonStreamFader(HW,0x0)",
            "FindPlayerPed(0)->null", "eng{play=0,stop=0"},
           "w49 service cutscene player null", [&](int side) {
               g_fix[side].cutRunning = 1;
               g_pre.trackTime.set({-6});
               g_pre.player.set({-1});
               wr<void*>(engP(side), kWeaponPtr,
                         g_fix[side].weapon);
               run(side);
           });
    script(c, {"eng{play=0,stop=0"}, "w49 service track -4 idle",
           [&](int side) {
               g_pre.trackTime.set({-4});
               run(side); // weapon null: tanpa ambient
           });
    script(c, {"eng{play=1,stop=1"},
           "w49 service track -6 vehicle radio mati",
           [&](int side) {
               engP(side)[0] = 1;
               engP(side)[1] = 1;
               g_pre.trackTime.set({-6});
               g_pre.vehRadio.set({0});
               run(side);
           });
}

DT_TEST(wave49, w49_loading_tune,
        "_ZN12CAudioEngine18ServiceLoadingTuneEf") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side, float factor) {
        claim(f.tune[side], engP(side), factor);
        out(stateLog(side));
    };
    script(c, {"HW::GetEffectsFader(HW)->0x3f000000",
               "SoundMgr::Service(SOUNDMGR)"},
           "w49 tune naik", [&](int side) {
               g_pre.effectsFader = {0.5f};
               run(side, 0.75f);
           });
    script(c, {"HW::SetEffectsFader(HW,0x3f400000)"},
           "w49 tune cap fmin", [&](int side) {
               g_pre.effectsFader = {0.749f};
               run(side, 0.75f);
           });
    script(c, {"HW::SetEffectsFader(HW,0x3f666666)"},
           "w49 tune current lebih besar", [&](int side) {
               g_pre.effectsFader = {0.9f};
               run(side, 0.75f);
           });
    script(c, {"HW::SetEffectsFader(HW,0x3f400000)"},
           "w49 tune sama", [&](int side) {
               g_pre.effectsFader = {0.75f};
               run(side, 0.75f);
           });
}

DT_TEST(wave49, w49_init_post,
        "_ZN12CAudioEngine21InitialisePostLoadingEv") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side) {
        claim(f.initPost[side], engP(side));
        out(stateLog(side));
    };
    script(c,
           {"Frontend::AddAudioEvent(ENG.FRONTEND,51,0x0,"
            "0x3f800000)",
            "Frontend::AddAudioEvent(GENG.FRONTEND,31,0x0,"
            "0x3f800000)",
            "Collision::InitialisePostLoading(ENG.COLLISION)",
            "operator new(200)->ALLOC0",
            "operator new(408)->ALLOC1",
            "CPhysical::CPhysical(ALLOC1)",
            "Weapon::Initialise(ALLOC0)", "OS_TimeMS()->424242",
            "HW::IsSoundBankLoaded(HW,39,2)->1",
            "HW::IsSoundBankLoaded(HW,13,18)->1",
            "alloc0{vptr=VT_WEAPON+0x10,f20=null,u90=0,u92=0",
            "phys=ALLOC1,c0=0}", "weapon=ALLOC0"},
           "w49 init-post bank lulus", [&](int side) {
               g_pre.bankLoaded.set(
                   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1});
               run(side);
           });
    script(c,
           {"HW::IsSoundBankLoaded(HW,27,3)->0",
            "OS_ThreadSleep(20000)", "HW::Service(HW)",
            "HW::IsSoundBankLoaded(HW,13,18)->1"},
           "w49 init-post bank gagal awal", [&](int side) {
               g_pre.bankLoaded.set({1, 0, 1, 1, 1, 1, 1, 1, 1,
                                     1, 1, 1, 1, 1});
               run(side);
           });
    script(c,
           {"HW::IsSoundBankLoaded(HW,13,18)->0",
            "OS_ThreadSleep(20000)"},
           "w49 init-post bank gagal akhir", [&](int side) {
               g_pre.bankLoaded.set(
                   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1,
                    1, 1, 1, 1, 1, 1, 1, 1, 1});
               run(side);
           });
}

DT_TEST(wave49, w49_reset, "_ZN12CAudioEngine5ResetEv") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side) {
        claim(f.reset[side], engP(side));
        out(stateLog(side));
    };
    script(c,
           {"SoundMgr::Service(SOUNDMGR)",
            "Radio::IsRadioOn(RADIO)->1",
            "Radio::StopRadio(RADIO,null,1)",
            "Radio::Service(RADIO,12345)", "OS_ThreadSleep(2000)",
            "Collision::Reset(ENG.COLLISION)",
            "Radio::Reset(RADIO)", "Ambience::Reset(AMBIENCE)",
            "Frontend::AddAudioEvent(ENG.FRONTEND,36,0x0,"
            "0x3f800000)",
            "Frontend::AddAudioEvent(ENG.FRONTEND,35,0x0,"
            "0x3f800000)",
            "Frontend::Reset(ENG.FRONTEND)",
            "Script::Reset(ENG.SCRIPT)", "Weapon::Reset(WEAPON)",
            "Weather::StaticReset()", "PedSpeech::Reset()",
            "PoliceScanner::Reset()", "SoundMgr::Reset(SOUNDMGR)",
            "SoundMgr::PauseManually(SOUNDMGR,1)",
            "eng{play=0,stop=0,station=-1,handle=5,"
            "weapon=WEAPON}"},
           "w49 reset radio wait", [&](int side) {
               engP(side)[0] = 1;
               engP(side)[1] = 1;
               wr<void*>(engP(side), kWeaponPtr,
                         g_fix[side].weapon);
               g_pre.radioOn.set({1, 1, 1, 0});
               run(side);
           });
    script(c,
           {"Ambience::StopAmbienceTrack(AMBIENCE)",
            "Ambience::Service(AMBIENCE,12345)",
            "Ambience::StopSpecialMissionAmbienceTrack"
            "(AMBIENCE)"},
           "w49 reset ambience", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({1, 1, 0});
               run(side);
           });
    script(c,
           {"Cutscene::StopCutsceneTrack(CUTSCENE)",
            "Cutscene::Service(CUTSCENE,12345)"},
           "w49 reset cutscene", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({1, 1, 0});
               run(side);
           });
    script(c, {"eng{play=0,stop=0,station=-1,handle=5,"
               "weapon=null}"},
           "w49 reset semua inactive weapon null",
           [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({0});
               run(side);
           });
}

DT_TEST(wave49, w49_stop_ambience,
        "_ZN12CAudioEngine17StopAmbienceTrackEh") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side, int wait) {
        claim(f.stopAmb[side], engP(side), wait);
        out(stateLog(side));
    };
    script(c, {"Ambience::StopAmbienceTrack(AMBIENCE)"},
           "w49 stop-ambience wait0",
           [&](int side) { run(side, 0); });
    script(c,
           {"Ambience::IsAmbienceTrackActive(AMBIENCE)->1",
            "Ambience::Service(AMBIENCE,12345)",
            "HW::GetTrackPlayTime(HW)->12345", "HW::Service(HW)",
            "OS_ThreadSleep(2000)",
            "Ambience::IsAmbienceTrackActive(AMBIENCE)->0"},
           "w49 stop-ambience wait loop", [&](int side) {
               g_pre.ambActive.set({1, 1, 0});
               run(side, 1);
           });
    script(c, {"Ambience::IsAmbienceTrackActive(AMBIENCE)->0"},
           "w49 stop-ambience wait inactive", [&](int side) {
               g_pre.ambActive.set({0});
               run(side, 1);
           });
}

DT_TEST(wave49, w49_reset_sfx,
        "_ZN12CAudioEngine17ResetSoundEffectsEv") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"SoundMgr::Service(SOUNDMGR)",
            "Collision::Reset(ENG.COLLISION)",
            "Frontend::AddAudioEvent(ENG.FRONTEND,36,0x0,"
            "0x3f800000)",
            "Frontend::Reset(ENG.FRONTEND)",
            "Script::Reset(ENG.SCRIPT)", "Weather::StaticReset()",
            "PedSpeech::Reset()", "SoundMgr::Reset(SOUNDMGR)",
            "SoundMgr::PauseManually(SOUNDMGR,1)",
            "weapon=WEAPON"},
           "w49 reset-sfx", [&](int side) {
               wr<void*>(engP(side), kWeaponPtr,
                         g_fix[side].weapon);
               claim(f.resetSfx[side], engP(side));
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_report_collision,
        "_ZN12CAudioEngine15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Collision::ReportCollision(ENG.COLLISION,E0,E1,3,7,"
            "VEC0=(0x3f800000,0x40000000,0x40400000),"
            "VEC1=(0xc0800000,0x40b00000,0x40c00000),"
            "0x40200000,0xbfa00000,1,0)"},
           "w49 report-collision normal", [&](int side) {
               claim(f.reportCollision[side], 
                   engP(side), g_fix[side].ent[0],
                   g_fix[side].ent[1], 3, 7, &g_fix[side].vec[0],
                   &g_fix[side].vec[1], 2.5f, -1.25f, 1, 0);
               out(stateLog(side));
           });
    script(c, {"Collision::ReportCollision(ENG.COLLISION,null,"
               "E2,0,255,VEC1="},
           "w49 report-collision null", [&](int side) {
               claim(f.reportCollision[side], 
                   engP(side), nullptr, g_fix[side].ent[2], 0,
                   255, &g_fix[side].vec[1], nullptr, 0.0f, 1.0f,
                   0, 1);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_report_glass,
        "_ZN12CAudioEngine25ReportGlassCollisionEventEiR7CVector") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Collision::ReportGlassCollisionEvent"
            "(ENG.COLLISION,42,VEC0=(0x3f800000,0x40000000,"
            "0x40400000),0)"},
           "w49 report-glass", [&](int side) {
               claim(f.reportGlass[side], engP(side), 42,
                                   &g_fix[side].vec[0]);
               out(stateLog(side));
           });
    script(c, {"ReportGlassCollisionEvent(ENG.COLLISION,-5,VEC1="},
           "w49 report-glass negatif", [&](int side) {
               claim(f.reportGlass[side], engP(side), -5,
                                   &g_fix[side].vec[1]);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_water_phys,
        "_ZN12CAudioEngine17ReportWaterSplashEP9CPhysicalfh") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Collision::ReportWaterSplash(ENG.COLLISION,PHYS,"
            "0x40200000,1)"},
           "w49 water-phys", [&](int side) {
               claim(f.waterPhys[side], engP(side), g_fix[side].phys,
                                 2.5f, 1);
               out(stateLog(side));
           });
    script(c, {"ReportWaterSplash(ENG.COLLISION,null,0x0,0)"},
           "w49 water-phys null", [&](int side) {
               claim(f.waterPhys[side], engP(side), nullptr, 0.0f, 0);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_water_vec,
        "_ZN12CAudioEngine17ReportWaterSplashE7CVectorf") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Collision::ReportWaterSplash(ENG.COLLISION,"
            "(0x3f800000,0x40000000,0x40400000),0x40500000)"},
           "w49 water-vec", [&](int side) {
               claim(f.waterVec[side], engP(side), g_fix[side].vec[0],
                                3.25f);
               out(stateLog(side));
           });
    script(c, {"ReportWaterSplash(ENG.COLLISION,(0xc0800000,"},
           "w49 water-vec kedua", [&](int side) {
               claim(f.waterVec[side], engP(side), g_fix[side].vec[1],
                                -1.25f);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_report_weapon,
        "_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c, {"GlobalWeapon::AddAudioEvent(WEAPON,17,9,PHYS)"},
           "w49 report-weapon", [&](int side) {
               wr<void*>(engP(side), kWeaponPtr,
                         g_fix[side].weapon);
               claim(f.reportWeapon[side], engP(side), 17, 9,
                                    g_fix[side].phys);
               out(stateLog(side));
           });
    script(c, {"GlobalWeapon::AddAudioEvent(null,3,0,null)"},
           "w49 report-weapon ptr null quirk", [&](int side) {
               claim(f.reportWeapon[side], engP(side), 3, 0, nullptr);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_report_door,
        "_ZN12CAudioEngine18ReportDoorMovementEP9CPhysical") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c, {"Door::AddAudioEvent(ENG.DOOR,163,PHYS)"},
           "w49 report-door", [&](int side) {
               claim(f.reportDoor[side], engP(side), g_fix[side].phys);
               out(stateLog(side));
           });
    script(c, {"Door::AddAudioEvent(ENG.DOOR,163,null)"},
           "w49 report-door null", [&](int side) {
               claim(f.reportDoor[side], engP(side), nullptr);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_start_radio_aa,
        "_ZN12CAudioEngine10StartRadioEaa") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Cutscene::GetCutsceneTrackStatus(CUTSCENE)->0",
            "Radio::StartRadio(RADIO,5,-2,0x0,0)"},
           "w49 start-radio-aa jalan", [&](int side) {
               g_pre.cutStatus.set({0});
               claim(f.startRadioAA[side], engP(side), 5, -2);
               out(stateLog(side));
           });
    script(c, {"Cutscene::GetCutsceneTrackStatus(CUTSCENE)->3"},
           "w49 start-radio-aa gate", [&](int side) {
               g_pre.cutStatus.set({3});
               claim(f.startRadioAA[side], engP(side), 5, -2);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_start_radio_set,
        "_ZN12CAudioEngine10StartRadioEP21tVehicleAudioSettings") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side) {
        claim(f.startRadioSet[side], engP(side), g_fix[side].settings);
        out(stateLog(side));
    };
    script(c, {"Radio::StartRadio(RADIO,SETTINGS)"},
           "w49 start-radio-set status nol", [&](int side) {
               g_pre.cutStatus.set({0});
               run(side);
           });
    script(c, {"Radio::StartRadio(RADIO,SETTINGS)"},
           "w49 start-radio-set playing", [&](int side) {
               engP(side)[0] = 1;
               g_pre.cutStatus.set({2});
               run(side);
           });
    script(c, {"Cutscene::GetCutsceneTrackStatus(CUTSCENE)->2"},
           "w49 start-radio-set gate", [&](int side) {
               g_pre.cutStatus.set({2});
               run(side);
           });
}

DT_TEST(wave49, w49_display_station,
        "_ZN12CAudioEngine23DisplayRadioStationNameEv") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c, {"Radio::DisplayRadioStationName(RADIO)"},
           "w49 display-station", [&](int side) {
               claim(f.display[side], engP(side));
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_preload_cut,
        "_ZN12CAudioEngine20PreloadCutsceneTrackEsh") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side) {
        claim(f.preloadCut[side], engP(side), 123, 1);
        out(stateLog(side));
    };
    script(c,
           {"Radio::IsRadioOn(RADIO)->1",
            "Radio::GetCurrentRadioStationID(RADIO)->9",
            "StaticGetSettings()->SETTINGS",
            "Radio::StopRadio(RADIO,SETTINGS,1)",
            "Frontend::AddAudioEvent(ENG.FRONTEND,35,0x0,"
            "0x3f800000)",
            "Radio::Service(RADIO,12345)", "OS_ThreadSleep(2000)",
            "Cutscene::PreloadCutsceneTrack(CUTSCENE,123,1)",
            "station=9"},
           "w49 preload-cut radio", [&](int side) {
               g_pre.radioOn.set({1, 1, 0});
               g_pre.stationId.set({9});
               run(side);
           });
    script(c,
           {"Ambience::StopAmbienceTrack(AMBIENCE)",
            "Cutscene::PreloadCutsceneTrack(CUTSCENE,123,1)"},
           "w49 preload-cut ambience", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({1, 0});
               run(side);
           });
    script(c,
           {"Cutscene::StopCutsceneTrack(CUTSCENE)",
            "Cutscene::Service(CUTSCENE,12345)",
            "Cutscene::PreloadCutsceneTrack(CUTSCENE,123,1)"},
           "w49 preload-cut cutscene aktif", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({1, 1, 0});
               run(side);
           });
    script(c, {"Cutscene::PreloadCutsceneTrack(CUTSCENE,123,1)",
               "station=-3"},
           "w49 preload-cut semua inactive", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({0, 0});
               run(side);
           });
}

DT_TEST(wave49, w49_stop_cut,
        "_ZN12CAudioEngine17StopCutsceneTrackEh") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side, int restart) {
        claim(f.stopCut[side], engP(side), restart);
        out(stateLog(side));
    };
    script(c,
           {"Cutscene::StopCutsceneTrack(CUTSCENE)",
            "Cutscene::Service(CUTSCENE,12345)",
            "OS_ThreadSleep(2000)",
            "Radio::IsVehicleRadioActive(RADIO)->1",
            "Radio::StartRadio(RADIO,5,0,0x0,0)",
            "eng{play=0,stop=0,station=-1"},
           "w49 stop-cut restart station vehicle",
           [&](int side) {
               engP(side)[0] = 1;
               wr<int8_t>(engP(side), 2, 5);
               g_pre.cutActive.set({1, 0});
               g_pre.vehRadio.set({1});
               run(side, 1);
           });
    script(c, {"eng{play=0,stop=0,station=-1"},
           "w49 stop-cut restart station tanpa vehicle",
           [&](int side) {
               engP(side)[0] = 1;
               wr<int8_t>(engP(side), 2, 5);
               g_pre.cutActive.set({0});
               g_pre.vehRadio.set({0});
               run(side, 1);
           });
    script(c,
           {"StaticGetSettings()->SETTINGS",
            "Radio::StartRadio(RADIO,SETTINGS)",
            "eng{play=0,stop=0,station=-1"},
           "w49 stop-cut restart settings", [&](int side) {
               engP(side)[0] = 1;
               wr<int8_t>(engP(side), 2, -1);
               g_pre.cutActive.set({0});
               g_pre.vehRadio.set({1});
               run(side, 1);
           });
    script(c, {"eng{play=0,stop=0,station=-1"},
           "w49 stop-cut restart diam", [&](int side) {
               engP(side)[0] = 1;
               wr<int8_t>(engP(side), 2, -1);
               g_pre.cutActive.set({0});
               g_pre.vehRadio.set({0});
               run(side, 1);
           });
    script(c, {"eng{play=0,stop=1,station=5"},
           "w49 stop-cut tanpa restart playing", [&](int side) {
               engP(side)[0] = 1;
               wr<int8_t>(engP(side), 2, 5);
               run(side, 0);
           });
    script(c, {"eng{play=0,stop=0,station=5"},
           "w49 stop-cut tanpa restart idle", [&](int side) {
               wr<int8_t>(engP(side), 2, 5);
               run(side, 0);
           });
}

DT_TEST(wave49, w49_preload_beat,
        "_ZN12CAudioEngine16PreloadBeatTrackEs") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](int side) {
        claim(f.preloadBeat[side], engP(side), -7);
        out(stateLog(side));
    };
    script(c,
           {"Radio::StopRadio(RADIO,SETTINGS,1)",
            "Cutscene::PreloadBeatTrack(CUTSCENE,-7,0)",
            "station=4"},
           "w49 preload-beat radio", [&](int side) {
               g_pre.radioOn.set({1, 0});
               g_pre.stationId.set({4});
               run(side);
           });
    script(c,
           {"Ambience::StopAmbienceTrack(AMBIENCE)",
            "Cutscene::PreloadBeatTrack(CUTSCENE,-7,0)"},
           "w49 preload-beat ambience", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({1, 0});
               run(side);
           });
    script(c,
           {"Cutscene::StopCutsceneTrack(CUTSCENE)",
            "Cutscene::PreloadBeatTrack(CUTSCENE,-7,0)"},
           "w49 preload-beat cutscene aktif", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({1, 0});
               run(side);
           });
    script(c, {"Cutscene::PreloadBeatTrack(CUTSCENE,-7,0)",
               "station=-3"},
           "w49 preload-beat semua inactive", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({0, 0});
               run(side);
           });
}

DT_TEST(wave49, w49_mission_vec,
        "_ZN12CAudioEngine23ReportMissionAudioEventEtR7CVector") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Script::ReportMissionAudioEvent(ENG.SCRIPT,1000,"
            "VEC0=(0x3f800000,0x40000000,0x40400000))"},
           "w49 mission-vec", [&](int side) {
               claim(f.missionVec[side], engP(side), 1000,
                                  &g_fix[side].vec[0]);
               out(stateLog(side));
           });
    script(c, {"ReportMissionAudioEvent(ENG.SCRIPT,65535,VEC1="},
           "w49 mission-vec max", [&](int side) {
               claim(f.missionVec[side], engP(side), 65535,
                                  &g_fix[side].vec[1]);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_mission_object,
        "_ZN12CAudioEngine23ReportMissionAudioEventEtP7CObject") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Script::ReportMissionAudioEvent(ENG.SCRIPT,1001,"
            "E0,0x0,0x3f800000)"},
           "w49 mission-object", [&](int side) {
               claim(f.missionObject[side], engP(side), 1001,
                                     g_fix[side].ent[0]);
               out(stateLog(side));
           });
    script(c, {"ReportMissionAudioEvent(ENG.SCRIPT,0,null,0x0,"},
           "w49 mission-object null", [&](int side) {
               claim(f.missionObject[side], engP(side), 0, nullptr);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_mission_ped,
        "_ZN12CAudioEngine23ReportMissionAudioEventEtP4CPed") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Script::ReportMissionAudioEvent(ENG.SCRIPT,1002,"
            "PED,0x0,0x3f800000)"},
           "w49 mission-ped", [&](int side) {
               claim(f.missionPed[side], engP(side), 1002,
                                  g_fix[side].ped);
               out(stateLog(side));
           });
    script(c, {"ReportMissionAudioEvent(ENG.SCRIPT,7,null,0x0,"},
           "w49 mission-ped null", [&](int side) {
               claim(f.missionPed[side], engP(side), 7, nullptr);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_mission_vehicle,
        "_ZN12CAudioEngine23ReportMissionAudioEventEtP8CVehicle") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Script::ReportMissionAudioEvent(ENG.SCRIPT,1003,"
            "E1,0x0,0x3f800000)"},
           "w49 mission-vehicle", [&](int side) {
               claim(f.missionVehicle[side], engP(side), 1003,
                                      g_fix[side].ent[1]);
               out(stateLog(side));
           });
    script(c, {"ReportMissionAudioEvent(ENG.SCRIPT,8,null,0x0,"},
           "w49 mission-vehicle null", [&](int side) {
               claim(f.missionVehicle[side], engP(side), 8, nullptr);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_mission_phys,
        "_ZN12CAudioEngine23ReportMissionAudioEventEtP9CPhysicalff") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Script::ReportMissionAudioEvent(ENG.SCRIPT,1004,"
            "PHYS,0x40200000,0xbfa00000)"},
           "w49 mission-phys", [&](int side) {
               claim(f.missionPhys[side], engP(side), 1004,
                                   g_fix[side].phys, 2.5f,
                                   -1.25f);
               out(stateLog(side));
           });
    script(c,
           {"ReportMissionAudioEvent(ENG.SCRIPT,9,null,0x0,"
            "0x3f800000)"},
           "w49 mission-phys null", [&](int side) {
               claim(f.missionPhys[side], engP(side), 9, nullptr, 0.0f,
                                   1.0f);
               out(stateLog(side));
           });
}

DT_TEST(wave49, w49_start_loading,
        "_ZN12CAudioEngine16StartLoadingTuneEv") {
    using namespace wave49;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"Frontend::AddAudioEvent(ENG.FRONTEND,50,0x0,"
            "0x3f800000)",
            "SoundMgr::Service(SOUNDMGR)"},
           "w49 start-loading", [&](int side) {
               claim(f.startLoading[side], engP(side));
               out(stateLog(side));
           });
}
