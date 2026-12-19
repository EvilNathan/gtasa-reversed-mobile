// Differential A/B wave 50: upgrade parsial gelombang 20 --
// gabungan dua cluster kecil termurah berikutnya:
// (a) sisa CAudioEngine/CAESoundManager (5 simbol: Shutdown,
//     ~CAudioEngine D2, Initialise, CAESoundManager::
//     Initialise, SetPostLoadingTimer) yang sesudah fix
//     prefix mangling wave49 (CAEAudioEntity 13->14,
//     TwinLoop 23->22, Script vtable 21->20, Frontend
//     vtable 23->22) kini bisa diadapter, dan
// (b) CDummyObject (4 simbol: ctor C1/C2 dari CObject,
//     CreateObject, UpdateFromObject).
// HEAD 9b648cf (wave49), verified 12.636/18.265.
//
// Asal parsial: proposals/worldaudio/07-audio-engine.md
// (Shutdown/Initialise/D2 parsial/tidak-bisa: manager
// hidup, file EVENTVOL, vtable salah prefix) dan
// proposals/saveloadetc/04-entity-cobject-a.md (jalur
// CDummyObject menyentuh pool/modelInfo/RW/script).
// Alasan-alasan itu gugur dengan perekam GOT pola
// wave37-49: 45 sink diganti perekam preset/queue lewat
// slot GOT di kedua DSO (slot rev "rev_<mangled>",
// fallback nama polos, keduanya dipatch bila dua-duanya
// ada; semua slot bernama sama dipatch), dan 30 global
// data dialihkan lewat slot GOT-nya ke storage fabrikasi
// per sisi (5 manager + AudioEngine global, isPostLoading/
// PostLoadingTimer, m_pAudioEventVolumes, m_sfLogLookup,
// statik kendaraan/scanner CAEVehicleAudioEntity/
// CAEPoliceScannerAudioEntity, 5 vtable, ScriptsForBrains,
// CIplStore::ms_pPool, CTimer::m_snTimeInMilliseconds).
// Jadi tidak ada file EVENTVOL sungguhan (OpenFile/
// ReadBytes/CloseFile perekam preset yang menulis pola
// byte ke buffer fabrikasi), tidak ada manager/pool/
// script hidup, dan tidak ada seeding global asli.
// Panggilan self (StopAmbienceTrack dari Shutdown,
// SetEffectsFaderScalingFactor dari Initialise) TIDAK
// dipatch: badan aslinya jalan di kedua sisi di atas sink
// perekam yang sama. CAESoundManager::Initialise jalan
// asli di dalam Initialise (direct-bl, lihat koreksi
// batch35 di bawah) dan diklaim terpisah oleh case-nya
// sendiri yang memanggilnya literal. powf/log10f TIDAK
// dipatch: libm yang sama jalan di kedua sisi dan tabel
// m_sfLogLookup dibandingkan hash persisnya. Semantik
// perekam yang memutasi dinyatakan eksplisit: AttachToRw
// Object menulis m_pRwObject, DetachFromRwObject
// mengosongkannya, SetModelIndexNoCreate menulis
// m_nModelIndex, ReadBytes menulis byte pola di awal/
// akhir buffer, operator new[] memberi arena fabrikasi
// per urutan alokasi (ukuran dilog). Perilaku di seberang
// sink bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: CDummyObject D0 0x53B290 (deleting-dtor
// keluarga Building.cpp + operator delete pool; daftar
// hindari Building D0), CDummyObject default-ctor/D1/D2
// (sudah diklaim gelombang sebelumnya), dan seluruh
// daftar hindari wave39-49 tetap: CCheat, NVEvent,
// RwIm2D/CFont, jpeg, deflate, png_image, mpg123, OpenAL,
// NvAPK, RQ, CdStream, EmuRenderTarget, OAL,
// InteriorShop/BreakObject/clouds/fluff, Rs*, baintogl,
// ImplShader, RQES2, CGlass/C3dMarkers/CMirrors,
// im3dpipe, callback Vehicle/ClumpModelInfo,
// CustomBuilding, RwRenderState, OpenGLLights,
// CShadowCamera, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware (sebagai cluster; di sini
// hanya sink perekam), p2core, ProcObjects, MP3Bank,
// AEStream, ColStore/IplStore (sebagai cluster; di sini
// hanya sink IncludeEntity + pool fabrikasi), Shopping,
// Building D0, CRope, CCollision, CAEPedSpeech,
// Interior_c, CPlayerInfo, Fire/Projectile/Coronas/
// InteriorOffice.
//
// Alasan termurah sesudah wave49: sisa audio 5 simbol
// (2.152 byte) sendirian di bawah batas cluster 8, jadi
// digabung CDummyObject 4 simbol (576 byte, C1/C2 alias
// satu badan 0x53B21C dipanggil literal terpisah per
// preseden tasks_wave11) = 9 simbol/2.728 byte, fixture
// fabrikasi + perekam GOT tanpa JNI/konteks GL/infra
// baru. Pembanding satu-TU 8-40 simbol non-hindari
// berikutnya lebih mahal: Game.cpp 15 (4.896 byte,
// orkestrasi Init/Shutdown global), Events.cpp 12
// (6.624), Main.cpp 21 (6.944), InteriorGroup_c 15
// (7.628), VehicleModelInfo 34 (7.576); pembanding lebih
// kecil byte-nya semuanya di daftar hindari (Vehicle
// callback 11, ClumpModelInfo callback 12, jpeg,
// CdStream, CustomBuilding, CarPlate, Grass, BreakObject,
// FileLoader, skeleton, OAL, RQES2, fluff, InteriorShop,
// ProcObjects, MP3Bank, AEStream, ColStore/IplStore,
// Shopping) atau D0 MobileMenu 6 / fragmen e843419.
//
// Klaim file ini: 9 simbol, 9 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.838 baris; sesudah file ini
// 1.829 baris), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w50_set_post_loading SetPostLoadingTimer 0x49ABF8
//   w50_audio_shutdown   CAudioEngine::Shutdown 0x49B180
//   w50_audio_dtor       ~CAudioEngine D2 0x49BB2C
//   w50_audio_initialise CAudioEngine::Initialise 0x5586F4
//   w50_soundmgr_init    CAESoundManager::Initialise
//                        0x558F70
//   w50_dummy_ctor_c1    CDummyObject::CDummyObject
//                        (CObject*) C1 0x53B21C
//   w50_dummy_ctor_c2    CDummyObject::CDummyObject
//                        (CObject*) C2 0x53B21C
//   w50_dummy_create     CDummyObject::CreateObject
//                        0x53B2B4
//   w50_dummy_update     CDummyObject::UpdateFromObject
//                        0x53B32C
//
// Cakupan cabang:
// - SetPostLoadingTimer: ms 0/30000/negatif, OS_TimeMS
//   preset berbeda; isPostLoading + timer akhir persis.
// - Shutdown: radio on (StopRadio), ambience aktif
//   (StopAmbienceTrack self, wait loop 1 putaran),
//   cutscene aktif, semua inactive; weapon null /
//   weapon+physical (deleting-dtor vtable slot 1) /
//   weapon tanpa physical; volumes null/non-null;
//   urutan reset penuh + Terminate + delete/delete[].
// - D2: urutan vptr-reset 7 sub-entitas (tag vtable
//   fabrikasi) + CAESound/TwinLoop dtor asli dua sisi.
// - Initialise: hardware gagal; tabel kanal bebas=0
//   (handle -1, SoundManager gagal), entri [2,0]
//   (handle 2), scan melewati 0x1D (handle -1,
//   SoundManager gagal); SoundManager gagal kanal<11;
//   OpenFile gagal; ReadBytes pendek; sukses tune 2
//   (bank/sound, fader, tabel log hash, statik
//   kendaraan/scanner, slot script/collision hash
//   engine, manager cutscene/ambience hash).
// - CAESoundManager::Initialise: kanal 10 gagal tanpa
//   menyentuh allocated, 11 + AllocateChannels -1
//   gagal, 11 sukses, 350 cap 300; daftar virtually-
//   playing dibersihkan, physically-playing -1,
//   alokasi new[] x3 ukuran+urutan, timer global.
// - CDummyObject ctor: object RwObject non-null
//   (Attach) / null; model/ipl/area diteruskan,
//   IncludeEntity, vptr tag, hash dummy+object.
// - CreateObject: Create sukses (script check, flag
//   collision/visible mati, LOD pindah) / null.
// - UpdateFromObject: ipl 0, ipl aktif pool byte 1
//   (flag disalin, m_pMat), pool byte 0 (m_transform),
//   RwObject null (tanpa UpdateRwMatrix); LOD pindah.
//
// Kalau slot GOT sink/global mana pun tidak ada di salah
// satu DSO (panggilan/akses langsung / nama slot rev beda
// dari dua kandidat), setup gagal eksplisit: klaim tidak
// diturunkan ke bukti state-akhir saja dan simbol tetap
// reversed.
//
// KOREKSI batch35 lapis2 wave50: 6 sink direct-bl orig
// (CAESound::~CAESound, CAETwinLoopSoundEntity::~...,
// CAERadioTrackManager::Initialise,
// CAESoundManager::Initialise,
// CAEPedSpeechAudioEntity::StaticInitialise,
// CAEAudioHardware::AllocateChannels) TIDAK punya slot
// GOT orig, jadi recorder asimetris (orig callee asli,
// rev recorder) ditolak. Dipilih opsi jujur (a):
// keenamnya dikeluarkan dari recorder di KEDUA sisi dan
// callee asli jalan dua sisi di atas fixture yang
// di-seed untuknya: m_pPhysicalEntity CAESound null
// (weapon + sub-entitas engine), TwinLoop inUse=1 +
// pointer sound null, radio fixture ukuran penuh 0x370
// + CStats::GetFullFavoriteRadioStationList perekam
// (sink GOT baru) + antrean random untuk station,
// SoundManager disteer lewat GetNumAvailableChannels
// perekam + tabel kanal HW fabrikasi (AllocateChannels
// asli first-fit), PedSpeech statik asli (random
// 3000..7000 perekam; Reset-nya juga dikeluarkan dari
// recorder karena StaticInitialise/Shutdown memanggilnya
// direct-bl -- kalau tidak, orig Reset asli vs rev
// recorder lagi). Konsekuensi teramati: skrip kanal
// bebas 0 / scan lewat 0x1D kini SoundManager gagal
// (AllocateChannels asli -1) sehingga Initialise ret=0,
// bukan sukses recorder lama. 5 typo panjang nama data
// diperbaiki (CAEAudioUtility 14->15,
// s_pVehicleAudioSettingsForRadio 32->31,
// s_pPlayerAttachedForRadio 24->25, s_bScannerDisabled
// 17->18, s_nScannerPlaybackState 21->23) dan
// findGotSlots menyaring R_AARCH64_JUMP_SLOT/GLOB_DAT.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT 45 sink + 30 global di kedua
// DSO, nama slot rev-nya, dan apakah operator
// new[]/delete/delete[]/vtable terikat lewat GOT bernama
// belum terverifikasi tanpa run. Integrator: regen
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

namespace wave50 {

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
void* g_realOperatorDelete[2] = {};
void* g_realOperatorDeleteArray[2] = {};
void* g_realOperatorNewArray[2] = {};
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
    const Ent ents[] = {{"_ZdlPv", "rev__ZdlPv", g_realOperatorDelete},
        {"_ZdaPv", "rev__ZdaPv", g_realOperatorDeleteArray},
        {"_Znam", "rev__Znam", g_realOperatorNewArray}};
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
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off,
                sizeof v);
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
    std::snprintf(buf, sizeof buf, "0x%llx",
                  (unsigned long long)h);
    return buf;
}

// Layout TERAMATI (lihat header file + AudioEngine.h /
// AESoundManager.h / Entity.h).
constexpr size_t kEngSize = 0x2F50;
constexpr size_t kFrontend = 0xB8;
constexpr size_t kScript = 0x300;
constexpr size_t kCollision = 0x5A8;
constexpr size_t kWeaponPtr = 0x2D48;
constexpr size_t kPedless = 0x2D50;
constexpr size_t kDoor = 0x2EB0;
constexpr size_t kSoundMgrSize = 0x9AE0;

struct Fixture {
    alignas(16) unsigned char eng[kEngSize];
    alignas(16) unsigned char geng[kEngSize];
    alignas(16) unsigned char hw[0x100];
    alignas(16) unsigned char soundMgr[kSoundMgrSize];
    alignas(16) unsigned char radio[0x370]; // ukuran penuh
    alignas(16) unsigned char cut[0x100];
    alignas(16) unsigned char amb[0x100];
    alignas(16) unsigned char weapon[0xC8];
    alignas(16) unsigned char phys[0x198];
    alignas(16) unsigned char settings[0x40];
    alignas(16) unsigned char alloc[4][0xC000];
    alignas(16) unsigned char vtEntity[0x40];
    alignas(16) unsigned char vtScript[0x40];
    alignas(16) unsigned char vtFrontend[0x40];
    alignas(16) unsigned char vtGlobalWeapon[0x40];
    alignas(16) unsigned char vtDummy[0x40];
    alignas(16) unsigned char vtPhys[0x40];
    alignas(16) unsigned char dummy[0x60];
    alignas(16) unsigned char object[0x1F8];
    alignas(16) unsigned char created[0x1F8];
    alignas(16) unsigned char lod[0x60];
    alignas(16) unsigned char rwobj[0x40];
    alignas(16) unsigned char frame[0x80];
    alignas(16) unsigned char mat[0x80];
    alignas(16) unsigned char brains[0x40];
    struct IplPool {
        char* objects;
    } iplPool;
    alignas(16) unsigned char iplObjects[0x400];
    void* volumes = nullptr;
    float sfLog[100];
    int16_t dummySlots[20];
    void* vehSettings = nullptr;
    void* playerAttached = nullptr;
    void* playerDriver = nullptr;
    uint16_t nextDummy = 0;
    uint8_t heliDisabled = 0;
    int32_t scannerTime = 0;
    uint8_t scannerDisabled = 0;
    uint16_t scannerState = 0;
    void* scannerControlling = nullptr;
    void* scannerSlots = nullptr;
    float scannerVolume = 0.0f;
    int32_t listenTimes[14] = {};
    uint8_t isPost = 0;
    int32_t postTimer = 0;
    uint32_t timerMs = 0;
};
Fixture g_fix[2];
int g_side = 0;

unsigned char* engP(int side) { return g_fix[side].eng; }

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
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
        {F.alloc[0], sizeof F.alloc, "ALLOC", 0xC000},
        {F.vtEntity, sizeof F.vtEntity, "VT_ENTITY",
         sizeof F.vtEntity},
        {F.vtScript, sizeof F.vtScript, "VT_SCRIPT",
         sizeof F.vtScript},
        {F.vtFrontend, sizeof F.vtFrontend, "VT_FRONTEND",
         sizeof F.vtFrontend},
        {F.vtGlobalWeapon, sizeof F.vtGlobalWeapon,
         "VT_GWEAPON", sizeof F.vtGlobalWeapon},
        {F.vtDummy, sizeof F.vtDummy, "VT_DUMMY",
         sizeof F.vtDummy},
        {F.vtPhys, sizeof F.vtPhys, "VT_PHYS",
         sizeof F.vtPhys},
        {F.dummy, sizeof F.dummy, "DUMMY", sizeof F.dummy},
        {F.object, sizeof F.object, "OBJECT",
         sizeof F.object},
        {F.created, sizeof F.created, "CREATED",
         sizeof F.created},
        {F.lod, sizeof F.lod, "LOD", sizeof F.lod},
        {F.rwobj, sizeof F.rwobj, "RWOBJ", sizeof F.rwobj},
        {F.frame, sizeof F.frame, "FRAME", sizeof F.frame},
        {F.mat, sizeof F.mat, "MAT", sizeof F.mat},
        {F.brains, sizeof F.brains, "BRAINS",
         sizeof F.brains},
        {F.iplObjects, sizeof F.iplObjects, "IPLOBJ",
         sizeof F.iplObjects},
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
    return "BADPTR";
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(F.eng, 0xA5, kEngSize);
    std::memset(F.geng, 0xA5, kEngSize);
    for (unsigned char* e : {F.eng, F.geng}) {
        wr<uint8_t>(e, 0, 0);
        wr<uint8_t>(e, 1, 0);
        wr<int8_t>(e, 2, -3);
        wr<int32_t>(e, 4, 5);
        wr<void*>(e, kWeaponPtr, nullptr);
    }
    std::memset(F.hw, 0x5A, sizeof F.hw);
    wr<uint16_t>(F.hw, 0x48, 20); // available channels
    for (int i = 0; i < 16; ++i)
        wr<uint16_t>(F.hw, 0x4C + i * 2, 0);
    wr<uint16_t>(F.hw, 0x4C, 2); // first entry used, next free
    std::memset(F.soundMgr, 0x3C, sizeof F.soundMgr);
    wr<uint16_t>(F.soundMgr, 0, 0x7777);
    wr<int16_t>(F.soundMgr, 2, -9);
    for (int i = 0; i < 300; ++i) {
        unsigned char* s = F.soundMgr + 8 + i * 0x80;
        wr<uint16_t>(s, 0x64, (i % 3 == 0) ? 1 : 0);
        wr<uint16_t>(s, 0x6A, (i % 5 == 0) ? 1 : 0);
    }
    std::memset(F.radio, 0x5A, sizeof F.radio);
    std::memset(F.cut, 0x5A, sizeof F.cut);
    std::memset(F.amb, 0x5A, sizeof F.amb);
    std::memset(F.weapon, 0xA5, sizeof F.weapon);
    std::memset(F.phys, 0xA5, sizeof F.phys);
    std::memset(F.settings, 0x5A, sizeof F.settings);
    std::memset(F.alloc, 0xA5, sizeof F.alloc);
    std::memset(F.vtEntity, 0x5A, sizeof F.vtEntity);
    std::memset(F.vtScript, 0x5A, sizeof F.vtScript);
    std::memset(F.vtFrontend, 0x5A, sizeof F.vtFrontend);
    std::memset(F.vtGlobalWeapon, 0x5A,
                sizeof F.vtGlobalWeapon);
    std::memset(F.vtDummy, 0x5A, sizeof F.vtDummy);
    std::memset(F.vtPhys, 0x5A, sizeof F.vtPhys);
    std::memset(F.dummy, 0xA5, sizeof F.dummy);
    std::memset(F.object, 0x5A, sizeof F.object);
    std::memset(F.created, 0x5A, sizeof F.created);
    std::memset(F.lod, 0x5A, sizeof F.lod);
    std::memset(F.rwobj, 0x5A, sizeof F.rwobj);
    std::memset(F.frame, 0x5A, sizeof F.frame);
    std::memset(F.mat, 0x5A, sizeof F.mat);
    std::memset(F.brains, 0x5A, sizeof F.brains);
    std::memset(F.iplObjects, 0, sizeof F.iplObjects);
    F.iplPool.objects =
        reinterpret_cast<char*>(F.iplObjects);
    // CEntity fields (Entity.h): m_pMat 0x18, m_pRwObject
    // 0x20, flags 0x28, model 0x32, ipl 0x4A, area 0x4B,
    // lod 0x50.
    for (unsigned char* e : {F.dummy, F.object, F.created}) {
        wr<void*>(e, 0x18, nullptr);
        wr<void*>(e, 0x20, nullptr);
        wr<uint64_t>(e, 0x28, 0xDEADBEEF00000000ull);
        wr<int16_t>(e, 0x32, 0);
        e[0x4A] = 0;
        e[0x4B] = 0;
        wr<void*>(e, 0x50, nullptr);
    }
    wr<int16_t>(F.object, 0x32, 321);
    F.object[0x4A] = 7;
    F.object[0x4B] = 9;
    wr<void*>(F.rwobj, 8, F.frame);
    F.volumes = nullptr;
    for (float& v : F.sfLog) v = 9.9f;
    for (int16_t& v : F.dummySlots) v = 7;
    F.vehSettings = F.settings;
    F.playerAttached = F.settings;
    F.playerDriver = F.settings;
    F.nextDummy = 0x1234;
    F.heliDisabled = 0x77;
    F.scannerTime = 111;
    F.scannerDisabled = 0x66;
    F.scannerState = 0x5555;
    F.scannerControlling = F.settings;
    F.scannerSlots = F.settings;
    F.scannerVolume = 3.25f;
    for (int i = 0; i < 14; ++i) F.listenTimes[i] = i * 100 + 7;
    // Callee asli direct-bl (header): CAESound
    // m_pPhysicalEntity (+0x10) null di weapon (+0x10) dan
    // sub-entitas engine; TwinLoop inUse=1, sound ptr null.
    wr<void*>(F.weapon, 0x20, nullptr);
    for (unsigned char* e : {F.eng, F.geng}) {
        for (size_t off : {0x2ec0, 0x2d60, 0x5b8, 0x520, 0x480,
                           0x310, 0xc8})
            wr<void*>(e, off + 0x10, nullptr);
        for (size_t off : {0x238, 0x170}) {
            wr<void*>(e, off + 0x20, nullptr); // ScratchSound
            wr<uint16_t>(e, off + 0xA0, 1);   // m_bCurrentlyInUse
            wr<void*>(e, off + 0xB8, nullptr);
            wr<void*>(e, off + 0xC0, nullptr);
        }
    }
    F.isPost = 0;
    F.postTimer = -111;
    F.timerMs = 777000;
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
    Queue radioOn, ambActive, cutActive, hwInit, openRet,
        readRet, randomQ, numChannels, createRet;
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
#define REC_PRED(fn, label, queue, def)                                \
    int32_t fn(void* self) {                                           \
        RecGuard recGuard;                                             \
        std::string mark;                                              \
        int32_t v = g_pre.queue.next(def, mark);                       \
        out(std::string(label) + "(" + tagPtr(self) + ")->" +          \
            num(v) + mark);                                            \
        return v;                                                      \
    }

REC_VOID(recCollisionReset, "Collision::Reset")
REC_VOID(recFrontendReset, "Frontend::Reset")
REC_VOID(recScriptReset, "Script::Reset")
REC_VOID(recRadioReset, "Radio::Reset")
REC_VOID(recSoundReset, "SoundMgr::Reset")
REC_VOID(recSoundTerminate, "SoundMgr::Terminate")
REC_VOID(recHwTerminate, "HW::Terminate")
REC_VOID(recHwService, "HW::Service")
REC_VOID(recCutStop, "Cutscene::StopCutsceneTrack")
REC_VOID(recAmbStop, "Ambience::StopAmbienceTrack")
REC_VOID(recPedlessInit, "Pedless::Initialise")
REC_VOID(recDummyBaseCtor, "CDummy::CDummy")
REC_PRED(recRadioIsOn, "Radio::IsRadioOn", radioOn, 0)
REC_PRED(recAmbIsActive, "Ambience::IsAmbienceTrackActive",
         ambActive, 0)
REC_PRED(recCutIsActive, "Cutscene::IsCutsceneTrackActive",
         cutActive, 0)
REC_PRED(recHwInit, "HW::Initialise", hwInit, 1)
REC_PRED(recNumChannels, "HW::GetNumAvailableChannels",
         numChannels, 11)

void recWeatherReset() { RecGuard recGuard; out("Weather::StaticReset()"); }
int32_t* recFavoriteList() {
    RecGuard recGuard;
    out("CStats::GetFullFavoriteRadioStationList()->LISTEN");
    return g_fix[g_side].listenTimes;
}
void recLoadingPause() { RecGuard recGuard; out("LoadingScreen::Pause()"); }
void recLoadingContinue() { RecGuard recGuard; out("LoadingScreen::Continue()"); }

void recFrontendAdd(void* self, int32_t event, float a,
                    float b) {
    RecGuard recGuard;
    out("Frontend::AddAudioEvent(" + tagPtr(self) + "," +
        num(event) + "," + fbits(a) + "," + fbits(b) + ")");
}
void recRadioStop(void* self, void* settings, int32_t a) {
    RecGuard recGuard;
    out("Radio::StopRadio(" + tagPtr(self) + "," +
        tagPtr(settings) + "," + num(a) + ")");
}
void recAmbService(void* self, int32_t t) {
    RecGuard recGuard;
    out("Ambience::Service(" + tagPtr(self) + "," + num(t) +
        ")");
}
int32_t recHwTrackTime(void* self) {
    RecGuard recGuard;
    out("HW::GetTrackPlayTime(" + tagPtr(self) + ")->12345");
    return 12345;
}
void recHwLoadBank(void* self, int32_t bank, int32_t slot) {
    RecGuard recGuard;
    out("HW::LoadSoundBank(" + tagPtr(self) + "," + num(bank) +
        "," + num(slot) + ")");
}
void recHwLoadSound(void* self, int32_t bank, int32_t id,
                    int32_t slot) {
    RecGuard recGuard;
    out("HW::LoadSound(" + tagPtr(self) + "," + num(bank) +
        "," + num(id) + "," + num(slot) + ")");
}
void recHwSetEffects(void* self, float a) {
    RecGuard recGuard;
    out("HW::SetEffectsFader(" + tagPtr(self) + "," +
        fbits(a) + ")");
}
uint64_t recOpenFile(const char* path, const char* mode) {
    RecGuard recGuard;
    std::string mark;
    int32_t v = g_pre.openRet.next(1, mark);
    uint64_t h = v ? 0x1234 : 0;
    out(std::string("CFileMgr::OpenFile(") + path + "," + mode +
        ")->" + num((long long)h) + mark);
    return h;
}
int32_t recReadBytes(uint64_t file, char* buf, int32_t size) {
    RecGuard recGuard;
    std::string mark;
    int32_t v = g_pre.readRet.next(size, mark);
    if (size > 0) {
        buf[0] = 0x11;
        buf[size - 1] = 0x22;
    }
    out("CFileMgr::ReadBytes(" + num((long long)file) + "," +
        tagPtr(buf) + "," + num(size) + ")->" + num(v) + mark);
    return v;
}
void recCloseFile(uint64_t file) {
    RecGuard recGuard;
    out("CFileMgr::CloseFile(" + num((long long)file) + ")");
}
int32_t recRandom(int32_t lo, int32_t hi) {
    RecGuard recGuard;
    std::string mark;
    int32_t v = g_pre.randomQ.next(0, mark);
    out("GetRandomNumberInRange(" + num(lo) + "," + num(hi) +
        ")->" + num(v) + mark);
    return v;
}
uint32_t recTimeMs() {
    RecGuard recGuard;
    out("OS_TimeMS()->" + num(g_pre.timeMs));
    return g_pre.timeMs;
}
void recThreadSleep(int32_t ms) {
    RecGuard recGuard;
    out("OS_ThreadSleep(" + num(ms) + ")");
}
void* recOperatorNewArray(size_t size) {
    if (!g_inClaim || g_inRecorder) {
        // Di luar claim / di dalam perekam: passthrough asli
        // (alokasi adapter/perekam sendiri sesudah setup).
        if (void* real = realFn(g_realOperatorNewArray))
            return reinterpret_cast<void* (*)(size_t)>(real)(size);
        return nullptr;  // setup gagal eksplisit, old belum ada
    }
    RecGuard recGuard;
    int idx = g_pre.allocIdx++;
    void* ret = idx < 4 ? (void*)g_fix[g_side].alloc[idx]
                        : nullptr;
    out("operator new[](" + num((long long)size) + ")->" +
        tagPtr(ret));
    return ret;
}
void recOperatorDelete(void* p) {
    if (!g_inClaim || g_inRecorder) {
        // Passthrough asli: temporer string perekam/adapter
        // dihancurkan di sini, bukan rekursi delete perekam.
        if (void* real = realFn(g_realOperatorDelete))
            reinterpret_cast<void (*)(void*)>(real)(p);
        return;
    }
    RecGuard recGuard;
    out("operator delete(" + tagPtr(p) + ")");
    // Di dalam claim: bocor, jangan free arena fabrikasi /
    // pointer heap asli yang dialokasi di luar claim.
}
void recOperatorDeleteArray(void* p) {
    if (!g_inClaim || g_inRecorder) {
        if (void* real = realFn(g_realOperatorDeleteArray))
            reinterpret_cast<void (*)(void*)>(real)(p);
        return;
    }
    RecGuard recGuard;
    out("operator delete[](" + tagPtr(p) + ")");
}
void recDeletingDtor(void* self) {
    RecGuard recGuard;
    out("PhysicalDeletingDtor(" + tagPtr(self) + ")");
}
// Perekam pemutasi (semantik dinyatakan di header file).
void recSetModelIndexNoCreate(void* self, uint32_t model) {
    RecGuard recGuard;
    wr<int16_t>(self, 0x32, (int16_t)model);
    out("CEntity::SetModelIndexNoCreate(" + tagPtr(self) +
        "," + num(model) + ")");
}
void recAttach(void* self, void* rw, int32_t a) {
    RecGuard recGuard;
    wr<void*>(self, 0x20, rw);
    out("CEntity::AttachToRwObject(" + tagPtr(self) + "," +
        tagPtr(rw) + "," + num(a) + ")");
}
void recDetachMut(void* self) {
    RecGuard recGuard;
    wr<void*>(self, 0x20, nullptr);
    out("CEntity::DetachFromRwObject(" + tagPtr(self) + ")");
}
void recIncludeEntity(int32_t ipl, void* entity) {
    RecGuard recGuard;
    out("CIplStore::IncludeEntity(" + num(ipl) + "," +
        tagPtr(entity) + ")");
}
void* recObjectCreate(void* dummy) {
    RecGuard recGuard;
    std::string mark;
    int32_t v = g_pre.createRet.next(1, mark);
    void* ret = v ? (void*)g_fix[g_side].created : nullptr;
    out("CObject::Create(" + tagPtr(dummy) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void recCheckScript(void* self, void* entity, int32_t createdBy,
                    void* generator) {
    RecGuard recGuard;
    out("ScriptsForBrains::CheckIfNewEntityNeedsScript(" +
        tagPtr(self) + "," + tagPtr(entity) + "," +
        num(createdBy) + "," + tagPtr(generator) + ")");
}
void recMatrixUpdate(void* self, void* matrix) {
    RecGuard recGuard;
    out("CMatrix::UpdateRwMatrix(" + tagPtr(self) + "," +
        tagPtr(matrix) + ")");
}
void recSimpleUpdate(void* self, void* matrix) {
    RecGuard recGuard;
    out("CSimpleTransform::UpdateRwMatrix(" + tagPtr(self) +
        "," + tagPtr(matrix) + ")");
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
            unsigned type = ELF64_R_TYPE(rel->r_info);
            if (!sym || (type != R_AARCH64_JUMP_SLOT &&
                         type != R_AARCH64_GLOB_DAT))
                continue;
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
using SetPostFn = void (*)(int32_t);
using InitFn = uint8_t (*)(void*);
using DummyCtorFn = void (*)(void*, void*);
using CreateObjectFn = void* (*)(void*);
using UpdateFn = void (*)(void*, void*);

struct Fns {
    SetPostFn setPost[2];
    VoidThis shutdown[2], dtor[2];
    InitFn initialise[2], soundInit[2];
    DummyCtorFn dummyC1[2], dummyC2[2];
    CreateObjectFn createObject[2];
    UpdateFn update[2];
};

// Patch 45 slot sink + 30 slot data global kedua DSO;
// anchor = Shutdown per sisi (setup, klaimnya di case
// w50_audio_shutdown).
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_Z19SetPostLoadingTimeri", f.setPost[0],
                f.setPost[1]) ||
        !c.pair("_ZN12CAudioEngine8ShutdownEv", f.shutdown[0],
                f.shutdown[1]) ||
        !c.pair("_ZN12CAudioEngineD2Ev", f.dtor[0], f.dtor[1]) ||
        !c.pair("_ZN12CAudioEngine10InitialiseEv",
                f.initialise[0], f.initialise[1]) ||
        !c.pair("_ZN15CAESoundManager10InitialiseEv",
                f.soundInit[0], f.soundInit[1]) ||
        !c.pair("_ZN12CDummyObjectC1EP7CObject", f.dummyC1[0],
                f.dummyC1[1]) ||
        !c.pair("_ZN12CDummyObjectC2EP7CObject", f.dummyC2[0],
                f.dummyC2[1]) ||
        !c.pair("_ZN12CDummyObject12CreateObjectEv",
                f.createObject[0], f.createObject[1]) ||
        !c.pair("_ZN12CDummyObject16UpdateFromObjectEP7CObject",
                f.update[0], f.update[1]))
        return false;
    struct Sink {
        const char* mangled;
        void* fn;
    };
    const Sink sinks[] = {
        {"_ZN20CAERadioTrackManager9IsRadioOnEv",
         reinterpret_cast<void*>(&recRadioIsOn)},
        {"_ZN20CAERadioTrackManager9StopRadio"
         "EP21tVehicleAudioSettingsh",
         reinterpret_cast<void*>(&recRadioStop)},
        {"_ZN23CAEAmbienceTrackManager21IsAmbienceTrack"
         "ActiveEv",
         reinterpret_cast<void*>(&recAmbIsActive)},
        {"_ZN23CAEAmbienceTrackManager17StopAmbienceTrackEv",
         reinterpret_cast<void*>(&recAmbStop)},
        {"_ZN23CAEAmbienceTrackManager7ServiceEi",
         reinterpret_cast<void*>(&recAmbService)},
        {"_ZN23CAECutsceneTrackManager21IsCutsceneTrack"
         "ActiveEv",
         reinterpret_cast<void*>(&recCutIsActive)},
        {"_ZN23CAECutsceneTrackManager17StopCutsceneTrackEv",
         reinterpret_cast<void*>(&recCutStop)},
        {"_ZN23CAECollisionAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recCollisionReset)},
        {"_ZN20CAERadioTrackManager5ResetEv",
         reinterpret_cast<void*>(&recRadioReset)},
        {"_ZN22CAEFrontendAudioEntity13AddAudioEventEiff",
         reinterpret_cast<void*>(&recFrontendAdd)},
        {"_ZN22CAEFrontendAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recFrontendReset)},
        {"_ZN20CAEScriptAudioEntity5ResetEv",
         reinterpret_cast<void*>(&recScriptReset)},
        {"_ZN21CAEWeatherAudioEntity11StaticResetEv",
         reinterpret_cast<void*>(&recWeatherReset)},
        {"_ZN15CAESoundManager5ResetEv",
         reinterpret_cast<void*>(&recSoundReset)},
        {"_ZN15CAESoundManager9TerminateEv",
         reinterpret_cast<void*>(&recSoundTerminate)},
        {"_ZN16CAEAudioHardware9TerminateEv",
         reinterpret_cast<void*>(&recHwTerminate)},
        {"_ZN16CAEAudioHardware7ServiceEv",
         reinterpret_cast<void*>(&recHwService)},
        {"_ZN16CAEAudioHardware16GetTrackPlayTimeEv",
         reinterpret_cast<void*>(&recHwTrackTime)},
        {"_ZdlPv", reinterpret_cast<void*>(&recOperatorDelete)},
        {"_ZdaPv",
         reinterpret_cast<void*>(&recOperatorDeleteArray)},
        {"_Znam",
         reinterpret_cast<void*>(&recOperatorNewArray)},
        {"_Z9OS_TimeMSv", reinterpret_cast<void*>(&recTimeMs)},
        {"_Z14OS_ThreadSleepi",
         reinterpret_cast<void*>(&recThreadSleep)},
        {"_ZN14CLoadingScreen5PauseEv",
         reinterpret_cast<void*>(&recLoadingPause)},
        {"_ZN14CLoadingScreen8ContinueEv",
         reinterpret_cast<void*>(&recLoadingContinue)},
        {"_ZN16CAEAudioHardware10InitialiseEv",
         reinterpret_cast<void*>(&recHwInit)},
        {"_ZN8CFileMgr8OpenFileEPKcS1_",
         reinterpret_cast<void*>(&recOpenFile)},
        {"_ZN8CFileMgr9ReadBytesEyPci",
         reinterpret_cast<void*>(&recReadBytes)},
        {"_ZN8CFileMgr9CloseFileEy",
         reinterpret_cast<void*>(&recCloseFile)},
        {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
         reinterpret_cast<void*>(&recRandom)},
        {"_ZN16CAEAudioHardware13LoadSoundBankEts",
         reinterpret_cast<void*>(&recHwLoadBank)},
        {"_ZN16CAEAudioHardware9LoadSoundEtts",
         reinterpret_cast<void*>(&recHwLoadSound)},
        {"_ZN16CAEAudioHardware28SetEffectsFaderScaling"
         "FactorEf",
         reinterpret_cast<void*>(&recHwSetEffects)},
        {"_ZN27CAEPedlessSpeechAudioEntity10InitialiseEv",
         reinterpret_cast<void*>(&recPedlessInit)},
        {"_ZN16CAEAudioHardware23GetNumAvailableChannelsEv",
         reinterpret_cast<void*>(&recNumChannels)},
        {"_ZN6CStats31GetFullFavoriteRadioStationListEv",
         reinterpret_cast<void*>(&recFavoriteList)},
        {"_ZN6CDummyC2Ev",
         reinterpret_cast<void*>(&recDummyBaseCtor)},
        {"_ZN7CEntity21SetModelIndexNoCreateEj",
         reinterpret_cast<void*>(&recSetModelIndexNoCreate)},
        {"_ZN7CEntity16AttachToRwObjectEP8RwObjectb",
         reinterpret_cast<void*>(&recAttach)},
        {"_ZN7CEntity18DetachFromRwObjectEv",
         reinterpret_cast<void*>(&recDetachMut)},
        {"_ZN9CIplStore13IncludeEntityEiP7CEntity",
         reinterpret_cast<void*>(&recIncludeEntity)},
        {"_ZN7CObject6CreateEP12CDummyObject",
         reinterpret_cast<void*>(&recObjectCreate)},
        {"_ZN17CScriptsForBrains27CheckIfNewEntityNeeds"
         "ScriptEP7CEntityaP13CPedGenerator",
         reinterpret_cast<void*>(&recCheckScript)},
        {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag",
         reinterpret_cast<void*>(&recMatrixUpdate)},
        {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
         reinterpret_cast<void*>(&recSimpleUpdate)},
    };
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.shutdown[side]);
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
                    (std::string("w50 slot GOT ") +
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
        {"isPostLoading",
         {&g_fix[0].isPost, &g_fix[1].isPost}},
        {"PostLoadingTimer",
         {&g_fix[0].postTimer, &g_fix[1].postTimer}},
        {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE",
         {&g_fix[0].volumes, &g_fix[1].volumes}},
        {"_ZN15CAEAudioUtility13m_sfLogLookupE",
         {g_fix[0].sfLog, g_fix[1].sfLog}},
        {"_ZN21CAEVehicleAudioEntity18s_DummyEngineSlotsE",
         {g_fix[0].dummySlots, g_fix[1].dummySlots}},
        {"_ZN21CAEVehicleAudioEntity31s_pVehicleAudioSettings"
         "ForRadioE",
         {&g_fix[0].vehSettings, &g_fix[1].vehSettings}},
        {"_ZN21CAEVehicleAudioEntity25s_pPlayerAttached"
         "ForRadioE",
         {&g_fix[0].playerAttached, &g_fix[1].playerAttached}},
        {"_ZN21CAEVehicleAudioEntity15s_pPlayerDriverE",
         {&g_fix[0].playerDriver, &g_fix[1].playerDriver}},
        {"_ZN21CAEVehicleAudioEntity21s_NextDummyEngineSlotE",
         {&g_fix[0].nextDummy, &g_fix[1].nextDummy}},
        {"_ZN21CAEVehicleAudioEntity21s_HelicoptorsDisabledE",
         {&g_fix[0].heliDisabled, &g_fix[1].heliDisabled}},
        {"_ZN27CAEPoliceScannerAudioEntity28s_NextNewScanner"
         "DialogueTimeE",
         {&g_fix[0].scannerTime, &g_fix[1].scannerTime}},
        {"_ZN27CAEPoliceScannerAudioEntity18s_bScanner"
         "DisabledE",
         {&g_fix[0].scannerDisabled, &g_fix[1].scannerDisabled}},
        {"_ZN27CAEPoliceScannerAudioEntity23s_nScanner"
         "PlaybackStateE",
         {&g_fix[0].scannerState, &g_fix[1].scannerState}},
        {"_ZN27CAEPoliceScannerAudioEntity16s_pPSControllingE",
         {&g_fix[0].scannerControlling,
          &g_fix[1].scannerControlling}},
        {"_ZN27CAEPoliceScannerAudioEntity15s_pCurrentSlotsE",
         {&g_fix[0].scannerSlots, &g_fix[1].scannerSlots}},
        {"_ZN27CAEPoliceScannerAudioEntity15s_fVolumeOffsetE",
         {&g_fix[0].scannerVolume, &g_fix[1].scannerVolume}},
        {"_ZTV14CAEAudioEntity",
         {g_fix[0].vtEntity, g_fix[1].vtEntity}},
        {"_ZTV20CAEScriptAudioEntity",
         {g_fix[0].vtScript, g_fix[1].vtScript}},
        {"_ZTV22CAEFrontendAudioEntity",
         {g_fix[0].vtFrontend, g_fix[1].vtFrontend}},
        {"_ZTV26CAEGlobalWeaponAudioEntity",
         {g_fix[0].vtGlobalWeapon, g_fix[1].vtGlobalWeapon}},
        {"_ZTV12CDummyObject",
         {g_fix[0].vtDummy, g_fix[1].vtDummy}},
        {"_ZN11CTheScripts16ScriptsForBrainsE",
         {g_fix[0].brains, g_fix[1].brains}},
        {"_ZN9CIplStore8ms_pPoolE",
         {&g_fix[0].iplPool, &g_fix[1].iplPool}},
        {"_ZN6CTimer22m_snTimeInMillisecondsE",
         {&g_fix[0].timerMs, &g_fix[1].timerMs}},
    };
    for (int side = 0; side < 2; ++side) {
        for (const DataSlot& d : data) {
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + d.mangled,
                           d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            c.check(found,
                    (std::string("w50 slot GOT data ") +
                     (side ? "rev " : "orig ") + d.mangled)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w50 GOT patch sink+global audio/dummy");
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

std::string engHash(int side) {
    return "engHash=" + hashBytes(g_fix[side].eng, kEngSize);
}
std::string entityState(const char* name, unsigned char* e) {
    unsigned char copy[0x60];
    std::memcpy(copy, e, sizeof copy);
    std::memset(copy, 0, 8); // vptr: tag terpisah
    wr<void*>(copy, 0x18, nullptr);
    wr<void*>(copy, 0x20, nullptr);
    wr<void*>(copy, 0x50, nullptr);
    return std::string(name) + "{vptr=" +
           tagPtr(rd<void*>(e, 0)) +
           ",mat=" + tagPtr(rd<void*>(e, 0x18)) +
           ",rw=" + tagPtr(rd<void*>(e, 0x20)) +
           ",flags=" + hexOff((long long)rd<uint64_t>(e, 0x28)) +
           ",model=" + num(rd<int16_t>(e, 0x32)) +
           ",ipl=" + num(e[0x4A]) + ",area=" + num(e[0x4B]) +
           ",lod=" + tagPtr(rd<void*>(e, 0x50)) +
           ",hash=" + hashBytes(copy, sizeof copy) + "}";
}

} // namespace wave50

// ------------------------------------------------------------- cases
DT_TEST(wave50, w50_set_post_loading,
        "_Z19SetPostLoadingTimeri") {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    auto run = [&](int side, int32_t ms) {
        claim(f.setPost[side], ms);
        out("state(isPost=" + num(g_fix[side].isPost) +
            ",timer=" + num(g_fix[side].postTimer) + ")");
    };
    script(c, {"OS_TimeMS()->424242", "state(isPost=1,timer=424242)"},
           "w50 set-post ms0", [&](int side) { run(side, 0); });
    script(c, {"state(isPost=1,timer=454242)"},
           "w50 set-post 30000",
           [&](int side) { run(side, 30000); });
    script(c, {"OS_TimeMS()->1000", "state(isPost=1,timer=995)"},
           "w50 set-post negatif", [&](int side) {
               g_pre.timeMs = 1000;
               run(side, -5);
           });
}

DT_TEST(wave50, w50_audio_shutdown,
        "_ZN12CAudioEngine8ShutdownEv") {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    auto run = [&](int side) {
        claim(f.shutdown[side], engP(side));
        Fixture& F = g_fix[side];
        out("state(volumes=" + tagPtr(F.volumes) +
            ",weaponVptr=" + tagPtr(rd<void*>(F.weapon, 0)) +
            ",weaponSoundPhys=" +
            tagPtr(rd<void*>(F.weapon, 0x20)) + "," +
            engHash(side) + ")");
    };
    auto seedWeapon = [&](int side, bool withPhys) {
        Fixture& F = g_fix[side];
        wr<void*>(engP(side), kWeaponPtr, F.weapon);
        wr<void*>(F.weapon, 0xB8,
                  withPhys ? (void*)F.phys : nullptr);
        wr<void*>(F.phys, 0, F.vtPhys);
        wr<void*>(F.vtPhys, 8,
                  reinterpret_cast<void*>(&recDeletingDtor));
        F.volumes = F.alloc[0];
    };
    script(c,
           {"Radio::IsRadioOn(RADIO)->1",
            "Radio::StopRadio(RADIO,null,1)",
            "Collision::Reset(ENG.COLLISION)",
            "Frontend::AddAudioEvent(ENG.FRONTEND,36,0x0,"
            "0x3f800000)",
            "Frontend::AddAudioEvent(ENG.FRONTEND,35,0x0,"
            "0x3f800000)",
            "Weather::StaticReset()",
            // PedSpeech::Reset + CAESound dtor asli dua sisi:
            // random 3000..7000 perekam, phys tetap null.
            "GetRandomNumberInRange(3000,7000)->0",
            "PhysicalDeletingDtor(PHYS)",
            "operator delete(WEAPON)",
            "weaponSoundPhys=null",
            "SoundMgr::Terminate(SOUNDMGR)",
            "HW::Terminate(HW)",
            "operator delete[](ALLOC0)",
            "state(volumes=null,weaponVptr=VT_ENTITY+0x10"},
           "w50 shutdown radio weapon phys",
           [&](int side) {
               g_pre.radioOn.set({1});
               seedWeapon(side, true);
               run(side);
           });
    script(c,
           {"Ambience::IsAmbienceTrackActive(AMBIENCE)->1",
            "Ambience::StopAmbienceTrack(AMBIENCE)",
            "Ambience::Service(AMBIENCE,12345)",
            "HW::Service(HW)", "OS_ThreadSleep(2000)",
            "state(volumes=null"},
           "w50 shutdown ambience wait weapon tanpa phys",
           [&](int side) {
               g_pre.radioOn.set({0});
               // Shutdown cek, lalu StopAmbienceTrack wait:
               // aktif 1 putaran lalu inactive.
               g_pre.ambActive.set({1, 1, 0});
               seedWeapon(side, false);
               run(side);
           });
    script(c,
           {"Cutscene::IsCutsceneTrackActive(CUTSCENE)->1",
            "Cutscene::StopCutsceneTrack(CUTSCENE)",
            "state(volumes=ALLOC0"},
           "w50 shutdown cutscene weapon null",
           [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({1});
               g_fix[side].volumes = g_fix[side].alloc[0];
               run(side);
           });
    script(c,
           {"Radio::Reset(RADIO)", "Script::Reset(ENG.SCRIPT)",
            "SoundMgr::Reset(SOUNDMGR)",
            "state(volumes=null,weaponVptr=BADPTR"},
           "w50 shutdown semua inactive", [&](int side) {
               g_pre.radioOn.set({0});
               g_pre.ambActive.set({0});
               g_pre.cutActive.set({0});
               run(side);
           });
}

DT_TEST(wave50, w50_audio_dtor, "_ZN12CAudioEngineD2Ev") {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    script(c,
           {// Dtor CAESound/TwinLoop asli dua sisi: TwinLoop
            // inUse 1->0, semua m_pPhysicalEntity tetap null.
            "dtorState(twin238InUse=0,twin170InUse=0,"
            "soundPhys=null,null,null,null,null,null,null)",
            "vptr(door=VT_ENTITY+0x10,pedless=VT_ENTITY+0x10,"
            "collision=VT_ENTITY+0x10,script=VT_SCRIPT+0x10,"
            "sub1=VT_ENTITY+0x10,sub2=VT_ENTITY+0x10,"
            "frontend=VT_ENTITY+0x10)"},
           "w50 audio dtor", [&](int side) {
               claim(f.dtor[side], engP(side));
               unsigned char* e = engP(side);
               std::string phys;
               for (size_t off : {0x2ec0, 0x2d60, 0x5b8, 0x520,
                                  0x480, 0x310, 0xc8})
                   phys +=
                       "," + tagPtr(rd<void*>(e, off + 0x10));
               out("dtorState(twin238InUse=" +
                   num(rd<uint16_t>(e, 0x238 + 0xA0)) +
                   ",twin170InUse=" +
                   num(rd<uint16_t>(e, 0x170 + 0xA0)) +
                   ",soundPhys=" + phys.substr(1) + ")");
               out("vptr(door=" +
                   tagPtr(rd<void*>(e, kDoor)) +
                   ",pedless=" + tagPtr(rd<void*>(e, kPedless)) +
                   ",collision=" +
                   tagPtr(rd<void*>(e, kCollision)) +
                   ",script=" + tagPtr(rd<void*>(e, kScript)) +
                   ",sub1=" + tagPtr(rd<void*>(e, 0x510)) +
                   ",sub2=" + tagPtr(rd<void*>(e, 0x470)) +
                   ",frontend=" +
                   tagPtr(rd<void*>(e, kFrontend)) + ")");
           });
}

DT_TEST(wave50, w50_audio_initialise,
        "_ZN12CAudioEngine10InitialiseEv") {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    auto run = [&](int side) {
        uint8_t ret = claim(f.initialise[side], engP(side));
        Fixture& F = g_fix[side];
        std::string slots;
        for (int i = 0; i < 20; ++i)
            slots += num(F.dummySlots[i]) + ",";
        out("state(ret=" + num(ret) +
            ",handle=" + num(rd<int32_t>(engP(side), 4)) +
            ",tune=" + num(engP(side)[0x149]) +
            ",volumes=" + tagPtr(F.volumes) +
            ",veh=" + tagPtr(F.vehSettings) +
            ",nextDummy=" + num(F.nextDummy) +
            ",heli=" + num(F.heliDisabled) +
            ",scannerTime=" + num(F.scannerTime) +
            ",scannerVol=" + fbits(F.scannerVolume) +
            ",slots=" + slots +
            "sfLog=" + hashBytes(F.sfLog, sizeof F.sfLog) +
            ",sf0=" + fbits(F.sfLog[0]) +
            ",sf1=" + fbits(F.sfLog[1]) +
            ",sf3=" + fbits(F.sfLog[3]) +
            ",cutHash=" + hashBytes(F.cut, sizeof F.cut) +
            ",ambHash=" + hashBytes(F.amb, sizeof F.amb) +
            ",hwHash=" + hashBytes(F.hw, sizeof F.hw) +
            ",radioHash=" + hashBytes(F.radio, sizeof F.radio) +
            ",soundAlloc=" + num(rd<uint16_t>(F.soundMgr, 0)) +
            ",soundHandle=" + num(rd<int16_t>(F.soundMgr, 2)) +
            ",hwAvail=" + num(rd<uint16_t>(F.hw, 0x48)) + "," +
            engHash(side) + ")");
    };
    script(c,
           {"LoadingScreen::Pause()", "HW::Initialise(HW)->0",
            "state(ret=0"},
           "w50 initialise hw gagal", [&](int side) {
               g_pre.hwInit.set({0});
               run(side);
           });
    script(c,
           {"CStats::GetFullFavoriteRadioStationList()->LISTEN",
            "GetRandomNumberInRange(1,13)->0",
            "HW::GetNumAvailableChannels(HW)->10",
            "state(ret=0,handle=2"},
           "w50 initialise soundmgr gagal handle2",
           [&](int side) {
               g_pre.numChannels.set({10});
               run(side);
           });
    script(c,
           {"operator new[](45401)->ALLOC3",
            "CFileMgr::OpenFile(AUDIO\\CONFIG\\EVENTVOL.DAT,r)"
            "->0",
            "state(ret=0"},
           "w50 initialise open gagal", [&](int side) {
               g_pre.openRet.set({0});
               run(side);
           });
    script(c,
           {"CFileMgr::ReadBytes(4660,ALLOC3,45401)->100",
            "CFileMgr::CloseFile(4660)", "state(ret=0"},
           "w50 initialise read pendek", [&](int side) {
               g_pre.readRet.set({100});
               run(side);
           });
    script(c,
           {"HW::LoadSoundBank(HW,60,1)",
            "HW::LoadSoundBank(HW,59,0)",
            "HW::LoadSoundBank(HW,28,42)",
            "GetRandomNumberInRange(1,13)->7",
            "GetRandomNumberInRange(0,3)->2",
            "HW::LoadSound(HW,82,4,2)",
            "HW::LoadSound(HW,82,5,5)",
            "HW::SetEffectsFader(HW,0x0)",
            // StaticInitialise asli: Reset 360 + loop 360
            // random, antrean habis sesudah station+tune.
            "GetRandomNumberInRange(3000,7000)->0:EMPTY",
            "Pedless::Initialise(ENG.PEDLESS)",
            "LoadingScreen::Continue()",
            "state(ret=1,handle=2,tune=2,volumes=ALLOC3,"
            "veh=null,nextDummy=0,heli=0,scannerTime=0",
            "soundAlloc=11,soundHandle=3,hwAvail=8"},
           "w50 initialise sukses tune2", [&](int side) {
               g_pre.randomQ.set({7, 2});
               run(side);
           });
    script(c,
           {"GetRandomNumberInRange(1,13)->7",
            "HW::GetNumAvailableChannels(HW)->11",
            // AllocateChannels asli: available 0 -> -1,
            // SoundManager gagal, Initialise ret=0.
            "state(ret=0,handle=-1"},
           "w50 initialise kanal bebas0 soundmgr gagal",
           [&](int side) {
               wr<uint16_t>(g_fix[side].hw, 0x48, 0);
               g_pre.randomQ.set({7});
               run(side);
           });
    script(c,
           {"GetRandomNumberInRange(1,13)->7",
            "HW::GetNumAvailableChannels(HW)->11",
            // AllocateChannels asli ikut melompat ke index
            // 30 > 29 -> -1, SoundManager gagal.
            "state(ret=0,handle=-1"},
           "w50 initialise scan kanal lewat 0x1d",
           [&](int side) {
               // Entri pertama 0x1E: index melompat melewati
               // 0x1D tanpa menemukan slot bebas.
               wr<uint16_t>(g_fix[side].hw, 0x4C, 0x1E);
               g_pre.randomQ.set({7});
               run(side);
           });
}

DT_TEST(wave50, w50_soundmgr_init,
        "_ZN15CAESoundManager10InitialiseEv") {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    auto run = [&](int side) {
        uint8_t ret = claim(f.soundInit[side], g_fix[side].soundMgr);
        Fixture& F = g_fix[side];
        int inUse = 0, phys = 0;
        for (int i = 0; i < 300; ++i) {
            unsigned char* snd = F.soundMgr + 8 + i * 0x80;
            inUse += rd<uint16_t>(snd, 0x64) ? 1 : 0;
            phys += rd<uint16_t>(snd, 0x6A) ? 1 : 0;
        }
        void* physList = rd<void*>(F.soundMgr, 0x9608);
        int neg = 0;
        if (physList) {
            int32_t alloc = rd<uint16_t>(F.soundMgr, 0);
            for (int i = 0; i < alloc; ++i)
                if (rd<int16_t>(physList, i * 2) == -1) ++neg;
        }
        out("state(ret=" + num(ret) +
            ",allocated=" + num(rd<uint16_t>(F.soundMgr, 0)) +
            ",handle=" + num(rd<int16_t>(F.soundMgr, 2)) +
            ",physList=" + tagPtr(physList) +
            ",chanPos=" + tagPtr(rd<void*>(F.soundMgr, 0x9610)) +
            ",prio=" + tagPtr(rd<void*>(F.soundMgr, 0x9618)) +
            ",inUse=" + num(inUse) + ",phys=" + num(phys) +
            ",negRefs=" + num(neg) +
            ",time=" + num(rd<uint32_t>(F.soundMgr, 0x9AD0)) +
            ",paused=" + num(F.soundMgr[0x9AD4]) +
            ",manual=" + num(F.soundMgr[0x9AD5]) +
            ",unpaused=" +
            num(rd<uint32_t>(F.soundMgr, 0x9AD8)) +
            ",hwAvail=" + num(rd<uint16_t>(F.hw, 0x48)) +
            ",hwList2=" + num(rd<uint16_t>(F.hw, 0x50)) + ")");
    };
    script(c,
           {"HW::GetNumAvailableChannels(HW)->10",
            "state(ret=0,allocated=30583"},
           "w50 soundmgr kanal kurang", [&](int side) {
               g_pre.numChannels.set({10});
               run(side);
           });
    script(c,
           {"HW::GetNumAvailableChannels(HW)->11",
            // AllocateChannels asli: available 10 < 11 -> -1.
            "state(ret=0,allocated=11,handle=-1",
            "hwAvail=10"},
           "w50 soundmgr allocate gagal", [&](int side) {
               g_pre.numChannels.set({11});
               wr<uint16_t>(g_fix[side].hw, 0x48, 10);
               run(side);
           });
    script(c,
           {"operator new[](30)->ALLOC0",
            "operator new[](22)->ALLOC1",
            "operator new[](22)->ALLOC2",
            // AllocateChannels asli first-fit: list[0]=2,
            // slot bebas index 2 -> handle 2, avail 20-11=9.
            "state(ret=1,allocated=11,handle=2,"
            "physList=ALLOC0+0x8,chanPos=ALLOC1,prio=ALLOC2,"
            "inUse=0,phys=0,negRefs=11,time=777000,paused=0,"
            "manual=0,unpaused=0,hwAvail=9,hwList2=11)"},
           "w50 soundmgr sukses 11", [&](int side) {
               g_pre.numChannels.set({11});
               run(side);
           });
    script(c,
           {"HW::GetNumAvailableChannels(HW)->350",
            "state(ret=1,allocated=300,handle=2",
            "hwAvail=100"},
           "w50 soundmgr cap 300", [&](int side) {
               g_pre.numChannels.set({350});
               wr<uint16_t>(g_fix[side].hw, 0x48, 400);
               run(side);
           });
}

namespace {
void dummyCtorCase(dt::Ctx& c, bool c1) {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        if (c1)
            claim(f.dummyC1[side], F.dummy, F.object);
        else
            claim(f.dummyC2[side], F.dummy, F.object);
        out("state(" + entityState("dummy", F.dummy) + "," +
            entityState("object", F.object) + ")");
    };
    script(c,
           {"CDummy::CDummy(DUMMY)",
            "CEntity::SetModelIndexNoCreate(DUMMY,321)",
            "CEntity::AttachToRwObject(DUMMY,RWOBJ,1)",
            "CEntity::DetachFromRwObject(OBJECT)",
            "CIplStore::IncludeEntity(7,DUMMY)",
            "dummy{vptr=VT_DUMMY+0x10,mat=null,rw=RWOBJ",
            "model=321,ipl=7,area=9"},
           c1 ? "w50 dummy ctor c1 rw" : "w50 dummy ctor c2 rw",
           [&](int side) {
               wr<void*>(g_fix[side].object, 0x20,
                         g_fix[side].rwobj);
               run(side);
           });
    script(c,
           {"CIplStore::IncludeEntity(7,DUMMY)",
            "dummy{vptr=VT_DUMMY+0x10,mat=null,rw=null"},
           c1 ? "w50 dummy ctor c1 tanpa rw"
              : "w50 dummy ctor c2 tanpa rw",
           [&](int side) { run(side); });
}
} // namespace

DT_TEST(wave50, w50_dummy_ctor_c1,
        "_ZN12CDummyObjectC1EP7CObject") {
    dummyCtorCase(c, true);
}

DT_TEST(wave50, w50_dummy_ctor_c2,
        "_ZN12CDummyObjectC2EP7CObject") {
    dummyCtorCase(c, false);
}

DT_TEST(wave50, w50_dummy_create,
        "_ZN12CDummyObject12CreateObjectEv") {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        wr<uint64_t>(F.dummy, 0x28,
                     0xDEADBEEF00000081ull); // collision+visible
        wr<void*>(F.dummy, 0x50, F.lod);
        void* ret = claim(f.createObject[side], F.dummy);
        out("state(ret=" + tagPtr(ret) + "," +
            entityState("dummy", F.dummy) + "," +
            entityState("created", F.created) + ")");
    };
    script(c,
           {"CObject::Create(DUMMY)->CREATED",
            "ScriptsForBrains::CheckIfNewEntityNeedsScript("
            "BRAINS,CREATED,1,null)",
            "state(ret=CREATED,dummy{vptr=BADPTR,mat=null,"
            "rw=null,flags=0xdeadbeef00000000"},
           "w50 dummy create sukses",
           [&](int side) { run(side); });
    script(c,
           {"CObject::Create(DUMMY)->null",
            "state(ret=null,dummy{vptr=BADPTR,mat=null,"
            "rw=null,flags=0xdeadbeef00000081"},
           "w50 dummy create null", [&](int side) {
               g_pre.createRet.set({0});
               run(side);
           });
}

DT_TEST(wave50, w50_dummy_update,
        "_ZN12CDummyObject16UpdateFromObjectEP7CObject") {
    using namespace wave50;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        wr<void*>(F.object, 0x50, F.lod);
        claim(f.update[side], F.dummy, F.object);
        out("state(" + entityState("dummy", F.dummy) + "," +
            entityState("object", F.object) + ")");
    };
    script(c,
           {"CEntity::AttachToRwObject(DUMMY,RWOBJ,0)",
            "CMatrix::UpdateRwMatrix(MAT,FRAME+0x20)",
            "CEntity::DetachFromRwObject(OBJECT)",
            "dummy{vptr=BADPTR,mat=MAT,rw=RWOBJ,"
            "flags=0xdeadbeef00000280"},
           "w50 dummy update ipl aktif mat", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.object, 0x20, F.rwobj);
               wr<void*>(F.dummy, 0x18, F.mat);
               F.object[0x4A] = 3;
               wr<uint64_t>(F.object, 0x28,
                            0xDEADBEEF00000280ull);
               F.iplObjects[3 * 0x34 + 0x2F] = 1;
               run(side);
           });
    script(c,
           {"CSimpleTransform::UpdateRwMatrix(DUMMY+0x8,"
            "FRAME+0x20)",
            "dummy{vptr=BADPTR,mat=null,rw=RWOBJ,"
            "flags=0xdeadbeef00000081"},
           "w50 dummy update pool byte0 transform",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.object, 0x20, F.rwobj);
               F.object[0x4A] = 3;
               wr<uint64_t>(F.object, 0x28,
                            0xDEADBEEF00000280ull);
               run(side);
           });
    script(c,
           {"CEntity::AttachToRwObject(DUMMY,null,0)",
            "dummy{vptr=BADPTR,mat=null,rw=null,"
            "flags=0xdeadbeef00000081"},
           "w50 dummy update rw null ipl0",
           [&](int side) {
               g_fix[side].object[0x4A] = 0;
               run(side);
           });
}
