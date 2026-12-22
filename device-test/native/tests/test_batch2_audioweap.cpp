// Differential A/B BATCH2: slice eksklusif Audio +
// Weapons + Entity/Physics + Vehicle, HEAD 3bdd362,
// verified 12.636/18.265, ADB offline saat ditulis.
// Audit ledger + regex DT_TEST gen_includes.py:
// sisa reversed belum terklaim Audio 65, Weapons 27,
// Entity/Physics 27, Vehicle 18 (137 baris). File
// ini mengklaim 48 simbol (Audio 26, Entity/Physics
// 11, Vehicle 7, Weapons 5), semuanya `reversed`,
// tepat 1 baris ledger, belum terklaim regex,
// dipanggil literal (mangled+alamat ledger di body
// case-nya) dan dibedakan tag klaim di log, alamat
// orig base+alamat persis, model-check hadir/absen
// per skrip, oracle log sink/virtual + return +
// hash state ternormalisasi persis orig vs rev.
//
// Sudut baru terhadap batch1 (test_batch_audio 37 +
// test_batch_wepentveh 22): (1) direct-bl/tail-b
// callee yang sudah verified atau terklaim (batch1
// atau file ini) JALAN ASLI di kedua sisi -- orig
// lewat direct-bl-nya, rev lewat perekam real-run
// yang memanggil rev_<callee> tanpa baris log
// sendiri -- dan sink PLT/virtual di seberang
// callee itu direkam di kedua DSO; isi seberang
// sink yang direkam TIDAK diklaim, callee real-run
// tidak diklaim di case pemanggilnya. (2) D0 dan
// daun PLT-only yang terlewat batch1 (D0 direct-bl
// D2 terklaim/verified, Process* vehicle-audio
// tail-b ke Play*/Update* terklaim, CObject
// ctor/Init/D0-D2, water fog/wakes, aiming/fire
// weapons PLT-only). Pengungkapan asimetri perekam
// di bawah; tidak ada klaim gate/skeleton: gate
// forwarding batch1, dispatcher ProcessAircraft,
// 4-byte ret/b D0-CreateRwObject-
// RenderTransparentWater, dan stub rev
// DoFixed/FireFixed/DoDriveByShootings tidak
// diambil. Yang ditolak per simbol di batch1 tetap
// ditolak dan TIDAK diklaim: OALSource
// SetZero/SetVolume/Pause, CAEAudioHardware
// Service + gate LoadSoundBank/LoadSound/PlayTrack/
// StartTrackPlayback, HasLoadTask/AddLoaderTask,
// HandleSwimWake, CAEStaticChannel SetAudioBuffer,
// CAESoundManager Service, CWeapon
// Initialise/Shutdown/UpdateWeapons, CWaterLevel
// HandleBeachToysStuff/ChangeWaterConfiguration/
// Shutdown (PreRenderWater juga tidak diambil
// karena memanggil HandleBeachToysStuff),
// RemoveNotAdd, CopyObjectsCB, IsOnScreen, CObject
// C1/C2 64-byte. Juga tidak diambil:
// OALSource SetData + RequestPlayerConversation
// (asimetri inline batch1), LoadSound/LoadRequest
// MP3 (tail ke AddLoaderTask tertolak), CProjectile
// ctor (blr vtable asli), Process* orkestrasi
// besar sisa, Fire* besar sisa.
//
// Perekam GOT: slot bernama sink di kedua DSO
// dipatch (nama polos + rev_); setup gagal
// eksplisit bila fn orig bukan base+alamat ledger,
// slot sink wajib hilang di sisi yang dinyatakan,
// global rev wajib hilang, slot GOT data global
// menunjuk storage selain orig/rev sisi itu, atau
// rentang global tumpang-tindih. Slot + global
// dipulihkan utuh sesudah case. Global di-seed
// in-place per sisi (orig base+alamat dynsym
// ab39a4ce, rev rev_<nama> bila ada; nama polos di
// rev yang menunjuk storage orig dinyatakan
// bersama). Tabel read-only tidak di-seed; isinya
// masuk hash sisi itu sehingga beda tabel
// orig/rev terdeteksi. Fabrikasi THIS/OBJ/arena
// nol + patch per skrip, tag pointer
// ternormalisasi, hash state ternormalisasi (kata
// sejajar menunjuk fabrikasi/arena/global/vtable/
// DSO diganti tag; global writable di-hash XOR
// orig^rev agar storage bersama vs terpisah sama).
// Skrip per klaim: cabang utama/gate/nilai tepi +
// mutasi perekam (balik field THIS/global/preset
// di sink bernama) dan/atau reentransi klaim sekali
// di sink bernama, dinyatakan di seed tiap skrip;
// flag reentransi disimpan/dipulihkan di
// invokeClaim agar sink luar sesudah reentransi
// tetap terekam.
//
// Asimetri perekam dinyatakan eksplisit:
// memcpy/memmove/memset dilakukan nyata tetapi
// TIDAK di-log (inline di salah satu sisi; hasil
// teramati via hash state). Sink real-run (callee
// verified/terklaim) tidak di-log sendiri; sink di
// dalamnya di-log. Sink silent dinyatakan per
// baris tabel (dtor member/base yang di-inline
// satu sisi: CMatrix/CAESound/OALBase D2, operator
// delete array); silent melakukan
// efek minimum yang dinyatakan (livingCount--
// untuk OALBase D2) atau no-op. malloc/operator
// new -> arena pola deterministik; free/delete ->
// log tag no-op. AudioLog10/powf/sinf/cosf/tanf/
// atan2f/acosf/exp2f dihitung nyata satu proses.
// Out-param sink (alGen*, alGetSourcei,
// FindObjectsInRange, ProcessLineOfSight,
// CalcScreenCoors, ProcessVerticalLine,
// GetWaterLevelNoWaves real-run) ditulis dari
// preset skrip; isi seberang sink tidak diklaim.
// Virtual blr lewat vtable palsu 64 slot stub
// berbeda per slot, return dari preset skrip.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline); verified tidak naik
// karena file ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py lalu run
// perangkat; case yang lulus menaikkan tepat
// simbol daftarnya. Bukti disasm memakai
// libGTASA.so ab39a4ce (SHA-256 terverifikasi di
// samptest, baca-saja; alamat+ukuran sama ledger);
// hash terkunci 12527bfd di docs/TARGET.md BELUM
// TERBUKTI untuk rincian slot ini. Unchecked: isi
// seberang sink, sink memutasi slot GOT itu
// sendiri, alias fabrikasi satu sama lain,
// reentransi lintas klaim, bentuk panggilan rev
// (inline vs PLT) untuk callee real-run/silent,
// slot GOT/global rev di DSO terkunci 12527bfd,
// __cxa_guard_acquire/release (tidak di-patch dan
// tidak di-log: infra bahasa, bukan sink klaim;
// badan klaim yang memicu static-init rev menjalankan
// guard asli kedua sisi). Di luar claim dan di dalam
// perekam, sink libc/allocator (malloc/free/operator
// new/delete, strcmp, rand, sinf/cosf/tanf/atan2f/
// acosf/exp2f/powf; memcpy/memmove/memset selalu
// nyata) passthrough ke implementasi asli dari nilai
// slot GOT lama (GotPatch.old, sisi rev didahulukan)
// agar adapter tidak membajak dirinya sendiri
// (batch35 crash-lapis2 cluster A); di dalam claim
// tetap log + preset/arena, free/delete klaim bocor.
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <link.h>
#include <elf.h>
#include <initializer_list>
#include <map>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch2_aw {

// ------------------------------------------------ fabrikasi
constexpr size_t kThisSize = 0x25000; // CAEStreamingChannel 0x24090
constexpr int kNumObj = 12;
constexpr size_t kObjSize = 0x4000;
constexpr size_t kArenaSize = 0x80000;
alignas(16) unsigned char g_this[2][kThisSize];
alignas(16) unsigned char g_obj[2][kNumObj][kObjSize];
alignas(16) unsigned char g_arena[2][kArenaSize];
struct Alloc { size_t off; size_t size; };
std::vector<Alloc> g_allocs;
size_t g_arenaUsed = 0;

int g_side = 0;
int g_claimId = -1;
void* g_claimFn[2] = {nullptr, nullptr};
uintptr_t g_base[2] = {0, 0};
// Rentang pemetaan nyata tiap DSO (dl_iterate_phdr di
// setup): libGTASA extent 0xD3DE90 (<16MB) tetapi
// libdtrev extent ~0x944DFE0, jadi batas keras lama
// base+0x1000000 menandai global/tabel/vtable rev
// sebagai "asing" (log RequestFade/GetPiecewiseLinear
// DSO-vs-asing + hash state D0 beda, batch39).
uintptr_t g_dsoExtent[2] = {0x1000000, 0x1000000};
bool g_inClaim = false;
bool g_inRecorder = false;
// Selama perekam bekerja, panggilan libc/allocator adapter
// sendiri passthrough ke implementasi asli (lihat
// passthroughLibc); klaim yang masuk lewat invokeClaim
// mematikan flag ini lagi selama badan klaim jalan.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
// Compare byte sendiri, bukan std::strcmp: slot strcmp
// ter-patch ke stub sink, jadi findGotSlots/sinkId/
// globalIndex tidak boleh bergantung padanya (pertahanan
// berlapis batch35 cluster A). volatile mencegah compiler
// mengubah loop ini kembali menjadi panggilan strcmp.
int strCmpOwn(const char* a, const char* b) {
    const volatile unsigned char* x =
        (const volatile unsigned char*)a;
    const volatile unsigned char* y =
        (const volatile unsigned char*)b;
    for (;;) {
        unsigned char ca = *x++;
        unsigned char cb = *y++;
        if (ca != cb) return ca < cb ? -1 : 1;
        if (!ca) return 0;
    }
}
bool nameEq(const char* a, const char* b) {
    return strCmpOwn(a, b) == 0;
}
int g_depth = 0;
std::vector<std::string> g_out;
std::vector<std::string> g_want;
std::vector<std::string> g_absent;
int g_calls = 1;
size_t g_hashThis = 0x800;

std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char b[16]; std::snprintf(b, sizeof b, "%08x", v); return b;
}
std::string hex64(uint64_t v) {
    char b[24];
    std::snprintf(b, sizeof b, "%016llx", (unsigned long long)v);
    return b;
}
void out(const std::string& s) { g_out.push_back(s); }
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = (unsigned char)((i * 17 + seed * 41 + 9) & 0xFF);
}
uint32_t fbits(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

// ------------------------------------------------ global
// mode: 0 seed writable, 1 read-only (hash saja)
struct GlobalDef {
    const char* key; const char* name; uint32_t addr;
    size_t size; int mode;
};
const GlobalDef kGlobals[] = {
    {"kill", "killLoaderThread", 0x8BE330, 1, 0},
    {"loaderSem", "loaderSemaphore", 0x8BE328, 8, 0},
    {"loaderMutex", "loaderMutex", 0x8BE368, 8, 0},
    {"loaderThread", "loaderThread", 0x8BE320, 8, 0},
    {"soundInfoFile", "soundInfoFile", 0x8BE318, 8, 0},
    {"trashCan", "_ZN7OALBase8trashCanE", 0x8BE378, 16, 0},
    {"livingCount", "_ZN7OALBase11livingCountE", 0x8BE388, 4, 0},
    {"activeSources", "_ZN9OALSource13activeSourcesE", 0x8BE398, 16, 0},
    {"aeHW", "AEAudioHardware", 0xBA9640, 0xD98, 0},
    {"aeSoundMgr", "AESoundManager", 0xBAC900, 0x9AE0, 0},
    {"audioEngine", "AudioEngine", 0xBB65F8, 0x2F50, 0},
    {"camera", "TheCamera", 0xBBA8D0, 0xDB0, 0},
    {"gFx", "g_fx", 0xA062A8, 0xA8, 0},
    {"gFxMan", "g_fxMan", 0xA06380, 0x40, 0},
    {"surfaceInfos", "g_surfaceInfos", 0xBD6B6C, 0x40, 0},
    {"frontEnd", "FrontEndMenuManager", 0xC1DE40, 0x1B60, 0},
    {"rsGlobal", "RsGlobal", 0xC9B320, 0x20, 0},
    {"wakeTex", "gpWaterWakeTex", 0xCBD078, 8, 0},
    {"tempVerts", "TempVertexBuffer", 0xCFE6F8, 0x2000, 0},
    {"breakMan", "g_breakMan", 0xC31CF0, 0x40, 0},
    {"paths", "ThePaths", 0x9869C0, 0x4CA8, 0},
    {"slots", "_ZN23CAEPedSpeechAudioEntity16s_PedSpeechSlotsE", 0xBAB850, 0xF0, 0},
    {"convPed1", "_ZN23CAEPedSpeechAudioEntity19s_pConversationPed1E", 0xBAB948, 8, 0},
    {"convPed2", "_ZN23CAEPedSpeechAudioEntity19s_pConversationPed2E", 0xBAB950, 8, 0},
    {"convSlot1", "_ZN23CAEPedSpeechAudioEntity23s_pConversationPedSlot1E", 0xBAB958, 2, 0},
    {"convSlot2", "_ZN23CAEPedSpeechAudioEntity23s_pConversationPedSlot2E", 0xBAB95A, 2, 0},
    {"pedConv", "_ZN23CAEPedSpeechAudioEntity27s_bPedConversationHappeningE", 0xBAB968, 1, 0},
    {"playerConv", "_ZN23CAEPedSpeechAudioEntity30s_bPlayerConversationHappeningE", 0xBAB969, 1, 0},
    {"playerConvPed", "_ZN23CAEPedSpeechAudioEntity24s_pPlayerConversationPedE", 0xBAB960, 8, 0},
    {"allSpeechOff", "_ZN23CAEPedSpeechAudioEntity20s_bAllSpeechDisabledE", 0xBAB97C, 1, 0},
    {"moodOverride", "_ZN23CAEPedSpeechAudioEntity21s_nCJMoodOverrideTimeE", 0xBAB980, 4, 0},
    {"timerMs", "_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4, 0},
    {"timerPrevMs", "_ZN6CTimer30m_snPreviousTimeInMillisecondsE", 0xBDC564, 4, 0},
    {"frameCounter", "_ZN6CTimer14m_FrameCounterE", 0xBDC590, 4, 0},
    {"timeStep", "_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4, 0},
    {"timeScale", "_ZN6CTimer13ms_fTimeScaleE", 0xBDC578, 4, 0},
    {"dummySlots", "_ZN21CAEVehicleAudioEntity18s_DummyEngineSlotsE", 0xBB63F0, 40, 0},
    {"nextDummy", "_ZN21CAEVehicleAudioEntity21s_NextDummyEngineSlotE", 0xBB6420, 2, 0},
    {"heliDisabled", "_ZN21CAEVehicleAudioEntity21s_HelicoptorsDisabledE", 0xBB6422, 1, 0},
    {"playerDriver", "_ZN21CAEVehicleAudioEntity15s_pPlayerDriverE", 0xBB6428, 8, 0},
    {"attachedRadio", "_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE", 0xBB6430, 8, 0},
    {"radioSettings", "_ZN21CAEVehicleAudioEntity31s_pVehicleAudioSettingsForRadioE", 0xBB6418, 8, 0},
    {"eventVolumes", "_ZN14CAEAudioEntity20m_pAudioEventVolumesE", 0xC55B70, 8, 0},
    {"underWater", "_ZN8CWeather14UnderWaternessE", 0xD21714, 4, 0},
    {"fogControl", "_ZN8CWeather17WaterFogFXControlE", 0xD21754, 4, 0},
    {"vehSettings", "gVehicleAudioSettings", 0x74C928, 231 * 0x24, 1},
    {"djHistory", "_ZN20CAERadioTrackManager23m_nDJBanterIndexHistoryE", 0xBAC5B4, 840, 0},
    {"musicHistory", "_ZN20CAERadioTrackManager25m_nMusicTrackIndexHistoryE", 0xBABA1C, 280, 0},
    {"djGN", "gRadioDJBanterGN", 0x882470, 96, 1},
    {"musicOutros", "gRadioMusicOutros", 0x883970, 2976, 1},
    {"waterFog", "_ZN11CWaterLevel11m_bWaterFogE", 0x88DF74, 1, 0},
    {"waterFogScript", "_ZN11CWaterLevel17m_bWaterFogScriptE", 0x88DF75, 1, 0},
    {"fogDensity", "_ZN11CWaterLevel17m_WaterFogDensityE", 0x88DF80, 4, 0},
    {"fogHeight", "_ZN11CWaterLevel17m_fWaterFogHeightE", 0x88DF84, 4, 0},
    {"fogFadeSpeed", "_ZN11CWaterLevel26m_fWaterFogInsideFadeSpeedE", 0x88DF88, 4, 0},
    {"msWaterFog", "_ZN11CWaterLevel11ms_WaterFogE", 0xCBCD14, 840, 0},
    {"fogCol", "_ZN11CWaterLevel13m_WaterFogColE", 0xCBCD0C, 4, 0},
    {"fogInsideCol", "_ZN11CWaterLevel19m_WaterFogInsideColE", 0xCBCD10, 4, 0},
    {"fogStart", "_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE", 0x88EC24, 4, 0},
    {"modelPtrs", "_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 0x2000, 0},
    {"objectInfo", "_ZN11CObjectData14ms_aObjectInfoE", 0xC32F18, 0x100, 0},
    {"objectPool", "_ZN6CPools14ms_pObjectPoolE", 0xBC3BD0, 8, 0},
    {"pedPool", "_ZN6CPools11ms_pPedPoolE", 0xBC3BB8, 8, 0},
    {"vehiclePool", "_ZN6CPools15ms_pVehiclePoolE", 0xBC3BC0, 8, 0},
    {"ropes", "_ZN6CRopes6aRopesE", 0xBD3E50, 0x680, 0},
    {"brains", "_ZN11CTheScripts16ScriptsForBrainsE", 0x9F613C, 0x100, 0},
    {"lastMission", "_ZN11CTheScripts21LastMissionPassedTimeE", 0x9F83FC, 4, 0},
    {"pedGroups", "_ZN10CPedGroups9ms_groupsE", 0xC89C20, 0x4B0, 0},
    {"shadowPedTex", "gpShadowPedTex", 0xCEB1C8, 8, 0},
    {"shadowHeliTex", "gpShadowHeliTex", 0xCEB1D0, 8, 0},
    {"timeCycle", "_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 0x60, 0},
    {"dnBalance", "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE", 0x85EBBC, 4, 0},
    {"noTempObjects", "_ZN7CObject14nNoTempObjectsE", 0xC32714, 2, 0},
    {"area51Off", "_ZN7CObject22bArea51SamSiteDisabledE", 0xC32716, 1, 0},
    {"carrierOff", "_ZN7CObject31bAircraftCarrierSamSiteDisabledE", 0x889E54, 1, 0},
    {"controlList", "_ZN6CWorld29ms_listObjectsWithControlCodeE", 0xC18348, 8, 0},
    {"wakeBoats", "_ZN5CBoat26apFrameWakeGeneratingBoatsE", 0xCA26E0, 32, 0},
    {"ambulances", "_ZN8CCarCtrl19NumAmbulancesOnDutyE", 0x976834, 4, 0},
    {"fireTrucks", "_ZN8CCarCtrl19NumFireTrucksOnDutyE", 0x976838, 4, 0},
    {"miGrassPlant", "MI_GRASSPLANT", 0x8862D4, 2, 1},
    {"miGrassHouse", "MI_GRASSHOUSE", 0x8862D0, 2, 1},
    {"miSamSite", "MI_SAMSITE", 0x8862AC, 2, 0},
    {"miSamSite2", "MI_SAMSITE2", 0x8862AE, 2, 0},
    {"miTrainCross", "MI_TRAINCROSSING", 0x8862B0, 2, 1},
    {"miTrainCross1", "MI_TRAINCROSSING1", 0x8862B2, 2, 1},
    {"miMagnocrane", "MI_MAGNOCRANE", 0x8862B4, 2, 1},
    {"miBuoy", "MI_BUOY", 0x88624A, 2, 1},
    {"djPending", "_ZN20CAERadioTrackManager25m_nSpecialDJBanterPendingE", 0xBABA00, 1, 0},
    {"djIndex", "_ZN20CAERadioTrackManager23m_nSpecialDJBanterIndexE", 0xBABA01, 1, 0},
    {"clockHours", "_ZN6CClock18ms_nGameClockHoursE", 0xBBBC1A, 1, 0},
    {"currArea", "_ZN5CGame8currAreaE", 0xBC2418, 4, 0},
    {"smoothFade", "AESmoothFadeThread", 0xBAA3D8, 0xA20, 0},
};
constexpr int kNumGlobals = (int)(sizeof(kGlobals) / sizeof(kGlobals[0]));
int globalIndex(const char* key) {
    for (int i = 0; i < kNumGlobals; ++i)
        if (nameEq(kGlobals[i].key, key)) return i;
    return -1;
}
struct GlobalState {
    void* storage[2] = {nullptr, nullptr};
    std::vector<unsigned char> saved[2];
    bool active = false;
};
GlobalState g_globals[kNumGlobals];
int GB(const char* key) { return 100 + globalIndex(key); }

// ------------------------------------------------ sink
enum Action {
    A_NONE, A_MALLOC, A_FREE, A_MEMCPY, A_MEMMOVE, A_MEMSET,
    A_ALGEN, A_ALGETSRC, A_ALUNQUEUE, A_ALQUEUE, A_ALDEL,
    A_LOG10, A_POWF, A_SINF, A_COSF, A_TANF, A_ATAN2F, A_ACOSF,
    A_EXP2F, A_SILENT, A_OALBASED2, A_FINDOBJ, A_LOS,
    A_CALCSCREEN, A_VERTLINE, A_SOUNDINIT, A_REQNEWSOUND,
    A_STAT, A_RAND, A_STRCMP, A_MISSIONNAME, A_COORS,
    A_DISTTOLINE, A_PIECEWISE
};
struct SinkDef {
    const char* name; const char* alt;
    const char* x; const char* f;
    int ret; // 0 void 1 int 2 ptr 3 float 4 vec3
    int action; long long defInt; int defPtr;
    int require; // 0 kedua, 1 orig, 2 rev, 3 longgar
};
const SinkDef kSinks[] = {
    {"malloc", nullptr, "u", "", 2, A_MALLOC, 0, -1, 3},
    {"free", nullptr, "p", "", 0, A_FREE, 0, -1, 3},
    {"_Znwm", nullptr, "u", "", 2, A_MALLOC, 0, -1, 3},
    {"_Znam", nullptr, "u", "", 2, A_MALLOC, 0, -1, 3},
    {"_ZdlPv", nullptr, "p", "", 0, A_FREE, 0, -1, 0},
    {"_ZdaPv", nullptr, "p", "", 0, A_FREE, 0, -1, 3},
    {"memcpy", nullptr, "ppu", "", 2, A_MEMCPY, 0, -1, 3},
    {"memmove", nullptr, "ppu", "", 2, A_MEMMOVE, 0, -1, 3},
    {"memset", nullptr, "piu", "", 2, A_MEMSET, 0, -1, 3},
    {"strcmp", nullptr, "ss", "", 1, A_STRCMP, 0, -1, 3},
    {"rand", nullptr, "", "", 1, A_RAND, 0, -1, 3},
    {"sinf", nullptr, "", "f", 3, A_SINF, 0, -1, 3},
    {"cosf", nullptr, "", "f", 3, A_COSF, 0, -1, 3},
    {"tanf", nullptr, "", "f", 3, A_TANF, 0, -1, 3},
    {"atan2f", nullptr, "", "ff", 3, A_ATAN2F, 0, -1, 3},
    {"acosf", nullptr, "", "f", 3, A_ACOSF, 0, -1, 3},
    {"exp2f", nullptr, "", "f", 3, A_EXP2F, 0, -1, 3},
    {"powf", nullptr, "", "ff", 3, A_POWF, 0, -1, 3},
    {"_Z16OS_SemaphorePostPv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_Z13OS_ThreadWaitPv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z14OS_ThreadClosePv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z18OS_SemaphoreDeletePv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z14OS_ThreadSleepi", nullptr, "i", "", 0, A_NONE, 0, -1, 3},
    {"_Z14OS_MutexDeletePv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z14OS_MutexObtainPv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z15OS_MutexReleasePv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN8CFileMgr9CloseFileEy", nullptr, "l", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7ZIPFileD1Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN13CAEBankLoaderD2Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN15CAEAudioChannelD2Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN7OALBase7ReleaseEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN7OALBaseD2Ev", nullptr, "p", "", 0, A_OALBASED2, 0, -1, 2},
    {"alDeleteBuffers", nullptr, "ip", "", 0, A_ALDEL, 0, -1, 0},
    {"alDeleteSources", nullptr, "ip", "", 0, A_ALDEL, 0, -1, 3},
    {"alGenSources", nullptr, "ip", "", 0, A_ALGEN, 0, -1, 3},
    {"alGenBuffers", nullptr, "ip", "", 0, A_ALGEN, 0, -1, 3},
    {"alSourcei", nullptr, "uii", "", 0, A_NONE, 0, -1, 0},
    {"alSourceStop", nullptr, "u", "", 0, A_NONE, 0, -1, 3},
    {"alSourcePlay", nullptr, "u", "", 0, A_NONE, 0, -1, 0},
    {"alGetSourcei", "_Z12alGetSourceijiPi", "uip", "", 0, A_ALGETSRC, 0, -1, 3},
    {"alSourceQueueBuffers", "_Z20alSourceQueueBuffersjiPKj", "uip", "", 0, A_ALQUEUE, 0, -1, 0},
    {"alSourceUnqueueBuffers", "_Z22alSourceUnqueueBuffersjiPj", "uip", "", 0, A_ALUNQUEUE, 0, -1, 3},
    {"_ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb", nullptr, "ppii", "f", 1, A_NONE, 1, -1, 3},
    {"_ZN9OALBufferC1EPvjjj", nullptr, "ppuuu", "", 2, A_NONE, 0, -3, 3},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr, "pui", "", 1, A_NONE, 1, -1, 0},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr, "pui", "", 0, A_NONE, 0, -1, 3},
    {"_ZN15CAESoundManager22CancelSoundsInBankSlotEsh", nullptr, "piu", "", 1, A_NONE, 1, -1, 3},
    {"_ZN15CAEAudioUtility10AudioLog10Ef", nullptr, "", "f", 3, A_LOG10, 0, -1, 0},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf", nullptr, "", "f", 1, A_NONE, 1, -1, 0},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr, "ii", "", 1, A_NONE, 0, -1, 3},
    {"_ZN15CAEAudioUtility18GetPiecewiseLinearEfsPA2_f", nullptr, "ip", "f", 3, A_PIECEWISE, 0, -1, 3},
    {"_ZN4CPed22CanPedHoldConversationEv", nullptr, "p", "", 1, A_NONE, 1, -1, 0},
    {"_ZN4CPed13GetPedTalkingEv", nullptr, "p", "", 1, A_NONE, 0, -1, 0},
    {"_Z13FindPlayerPedi", nullptr, "i", "", 2, A_NONE, 0, 0, 0},
    {"_Z17FindPlayerVehicleib", nullptr, "ii", "", 2, A_NONE, 0, 1, 3},
    {"_ZN6CStats12GetStatValueEt", nullptr, "u", "", 3, A_STAT, 0, -1, 0},
    {"_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv", nullptr, "p", "", 1, A_NONE, 0, -1, 0},
    {"_ZNK19CPedGroupMembership9GetMemberEi", nullptr, "pi", "", 2, A_NONE, 0, 2, 3},
    {"_ZN8CWeather15ForecastWeatherEii", nullptr, "ii", "", 1, A_NONE, 0, -1, 3},
    {"_ZN10CGameLogic17LaRiotsActiveHereEv", nullptr, "", "", 1, A_NONE, 0, -1, 3},
    {"_ZN8CAESound24SetIndividualEnvironmentEtt", nullptr, "puu", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESound9StopSoundEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESound18StopSoundAndForgetEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN22CAETwinLoopSoundEntity18StopSoundAndForgetEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN8CAESoundD1Ev", nullptr, "p", "", 0, A_SILENT, 0, -1, 3},
    {"_ZN22CAETwinLoopSoundEntityD1Ev", nullptr, "p", "", 0, A_SILENT, 0, -1, 3},
    {"_ZN12CAudioEngine9StopRadioEP21tVehicleAudioSettingsh", nullptr, "ppu", "", 0, A_NONE, 0, -1, 3},
    {"_ZNK8CVehicle9UsesSirenEv", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZN14SurfaceInfos_c12IsAudioGrassEj", nullptr, "pu", "", 1, A_NONE, 0, -1, 3},
    {"_ZN14SurfaceInfos_c16IsAudioLongGrassEj", nullptr, "pu", "", 1, A_NONE, 0, -1, 3},
    {"_ZN14SurfaceInfos_c13IsAudioGravelEj", nullptr, "pu", "", 1, A_NONE, 0, -1, 3},
    {"_ZN14SurfaceInfos_c11IsAudioSandEj", nullptr, "pu", "", 1, A_NONE, 0, -1, 3},
    {"_ZN14SurfaceInfos_c12IsAudioWaterEj", nullptr, "pu", "", 1, A_NONE, 0, -1, 3},
    {"_ZN4CPad6GetPadEi", nullptr, "i", "", 2, A_NONE, 0, 3, 3},
    {"_ZN4CPad13GetAccelerateEv", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZN4CPad8GetBrakeEv", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZNK4CPed7IsAliveEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3},
    {"_ZN10CPlayerPed16GetPadFromPlayerEv", nullptr, "p", "", 2, A_NONE, 0, 3, 3},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs", nullptr, "piipuui", "ffffffff", 0, A_SOUNDINIT, 0, -1, 3},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr, "pp", "", 2, A_REQNEWSOUND, 0, 6, 3},
    {"_ZN22CAETwinLoopSoundEntity19UpdateTwinLoopSoundE7CVectorff", nullptr, "p", "fffff", 0, A_NONE, 0, -1, 3},
    {"_ZN22CAETwinLoopSoundEntity10InitialiseEsssP14CAEAudioEntityttss", nullptr, "piiipiiii", "", 0, A_NONE, 0, -1, 3},
    {"_ZN22CAETwinLoopSoundEntity17PlayTwinLoopSoundE7CVectorfffft", nullptr, "pi", "fffffff", 0, A_NONE, 0, -1, 3},
    {"_ZN15CAEAudioChannel20SetOriginalFrequencyEj", nullptr, "pu", "", 0, A_NONE, 0, -1, 3},
    {"_ZN8CVehicle15GetPlaneNumGunsEv", nullptr, "p", "", 1, A_NONE, 2, -1, 3},
    {"_ZN10FxSystem_c4KillEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN21CAEVehicleAudioEntity9TerminateEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN11CAutomobileD2Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_", nullptr, "ppp", "", 2, A_NONE, 0, -3, 3},
    {"_ZN7CEntity14DeleteRwObjectEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN6CRadar18ClearBlipForEntityE9eBlipTypei", nullptr, "ii", "", 0, A_NONE, 0, -1, 3},
    {"_ZN5CFire10ExtinguishEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh", nullptr, "ppu", "", 0, A_NONE, 0, -1, 3},
    {"_Z16RwTextureDestroyP9RwTexture", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN5CRope6RemoveEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei", nullptr, "ppi", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CPhysicalD2Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CPhysicalC2Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CEntity13SetModelIndexEj", nullptr, "pu", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CEntity21SetModelIndexNoCreateEj", nullptr, "pu", "", 0, A_NONE, 0, -1, 3},
    {"_ZN10CStreaming28SetMissionDoesntRequireModelEi", nullptr, "i", "", 0, A_NONE, 0, -1, 3},
    {"_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys", nullptr, "ppi", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CColStore9RemoveRefEi", nullptr, "pi", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CColStore6AddRefEi", nullptr, "pi", "", 0, A_NONE, 0, -1, 3},
    {"_ZN14CBaseModelInfo9RemoveRefEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN18CPtrNodeDoubleLinkdlEPv", nullptr, "p", "", 0, A_FREE, 0, -1, 3},
    {"_ZN18CPtrNodeDoubleLinknwEm", nullptr, "u", "", 2, A_MALLOC, 0, -1, 3},
    {"_ZN9CPathFind20SetLinksBridgeLightsEffffb", nullptr, "pi", "ffff", 0, A_NONE, 0, -1, 3},
    {"_ZN11CObjectData13SetObjectDataEiR7CObject", nullptr, "ipp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CEntity11GetColModelEv", nullptr, "p", "", 2, A_NONE, 0, 7, 3},
    {"_ZN8CGarages17IsModelIndexADoorEi", nullptr, "i", "", 1, A_NONE, 0, -1, 3},
    {"_ZN6CRopes8FindRopeEy", nullptr, "l", "", 1, A_NONE, -1, -1, 3},
    {"_ZmlRK7CMatrixRK7CVector", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali", nullptr, "luipuupi", "fff", 0, A_NONE, 0, -1, 3},
    {"_ZN7CObject26ProcessGarageDoorBehaviourEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN8CGeneral11GetATanOfXYEff", nullptr, "", "ff", 3, A_NONE, 0, -1, 3},
    {"_ZNK8CVehicle20GetVehicleAppearanceEv", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZNK16CPedIntelligence14GetTaskJetPackEv", nullptr, "p", "", 2, A_NONE, 0, -1, 3},
    {"_ZN7CMatrix14SetRotateZOnlyEf", nullptr, "p", "f", 0, A_NONE, 0, -1, 3},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CEntity13UpdateRwFrameEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_", nullptr, "ppupp", "ffff", 1, A_NONE, 0, -1, 3},
    {"_ZN6CTrain16FindNearestTrainE7CVectorb", nullptr, "i", "fff", 2, A_NONE, 0, -1, 3},
    {"_Z12CrossProductRK7CVectorS1_", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", nullptr, "ppppiiiiiiip", "f", 1, A_VERTLINE, 0, -1, 3},
    {"_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb", nullptr, "uppppppii", "ffffffff", 0, A_NONE, 0, -1, 3},
    {"_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump", nullptr, "p", "", 1, A_NONE, 200, -1, 3},
    {"_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi", nullptr, "pi", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CEntity9PreRenderEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType", nullptr, "ppi", "", 0, A_NONE, 0, -1, 3},
    {"_Z20RwFrameUpdateObjectsP7RwFrame", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CEntity13UpdateRpHAnimEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf", nullptr, "uppppppui", "ffffffff", 0, A_NONE, 0, -1, 3},
    {"_ZN12CAudioEngine23ReportObjectDestructionEP7CEntity", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi", nullptr, "pppi", "f", 0, A_NONE, 0, -1, 3},
    {"_ZN9CPhysical20RemoveFromMovingListEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_Z9RenderEndv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_Z11RenderBeginP8RwRasterP11RwMatrixTagj", nullptr, "ppu", "", 0, A_NONE, 0, -1, 3},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", nullptr, "ppip", "", 0, A_NONE, 0, -1, 3},
    {"_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii", nullptr, "iiiiiiiiiiii", "ffffffffffffffff", 0, A_NONE, 0, -1, 3},
    {"_Z15FindPlayerCoorsi", nullptr, "i", "", 4, A_COORS, 0, -1, 3},
    {"_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN12CPostEffects28ImmediateModeRenderStatesSetEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN12CPostEffects8DrawQuadEffffhhhhP8RwRaster", nullptr, "uuuup", "ffff", 0, A_NONE, 0, -1, 3},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr, "ip", "", 1, A_NONE, 1, -1, 3},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj", nullptr, "pupu", "", 2, A_NONE, 0, 8, 3},
    {"_Z21RwIm3DRenderPrimitive15RwPrimitiveType", nullptr, "i", "", 1, A_NONE, 1, -1, 3},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti", nullptr, "ipi", "", 1, A_NONE, 1, -1, 3},
    {"_Z9RwIm3DEndv", nullptr, "", "", 1, A_NONE, 1, -1, 3},
    {"_ZN5CBoat12FillBoatListEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_Z10LittleTestv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb", nullptr, "pipipiiiii", "fff", 0, A_FINDOBJ, 0, -1, 3},
    {"_ZN10CCollision10DistToLineEPK7CVectorS2_S2_", nullptr, "ppp", "", 3, A_DISTTOLINE, 0, -1, 3},
    {"_ZN8CVehicle24GetPlaneGunsAutoAimAngleEv", nullptr, "p", "", 3, A_NONE, 0, -1, 3},
    {"_ZN11CTheScripts18CurrentMissionNameEv", nullptr, "", "", 2, A_MISSIONNAME, 0, -1, 3},
    {"_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed", nullptr, "p", "", 1, A_NONE, 1, -1, 3},
    {"_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb", nullptr, "ppppii", "fff", 1, A_CALCSCREEN, 1, -1, 3},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", nullptr, "ii", "", 2, A_NONE, 0, 9, 3},
    {"_ZN8CGeneral21GetAngleBetweenPointsEffff", nullptr, "", "ffff", 3, A_NONE, 0, -1, 3},
    {"_ZN4CPed15GetBonePositionER5RwV3djb", nullptr, "ppui", "", 0, A_NONE, 0, -1, 3},
    {"_ZN7CVector9NormaliseEv", nullptr, "p", "", 3, A_NONE, 0, -1, 3},
    {"_ZN9CShotInfo7AddShotEP7CEntity11eWeaponType7CVectorS3_", nullptr, "pi", "ffffff", 0, A_NONE, 0, -1, 3},
    {"_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf", nullptr, "iii", "ffff", 1, A_NONE, 1, -1, 3},
    {"_ZN6CStats13IncrementStatEtf", nullptr, "u", "f", 0, A_NONE, 0, -1, 3},
    {"_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed", nullptr, "ippp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN4CCam22Using3rdPersonMouseCamEv", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_", nullptr, "ppp", "ffff", 0, A_NONE, 0, -1, 3},
    {"_ZN10CPlaceable14AllocateMatrixEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN4CPed12CanSeeEntityEP7CEntityf", nullptr, "pp", "f", 1, A_NONE, 1, -1, 3},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb", nullptr, "ppppiiiiiiii", "", 1, A_LOS, 0, -1, 3},
    {"_ZN7CMatrixD1Ev", nullptr, "p", "", 0, A_SILENT, 0, -1, 3},
    {"_ZN7CMatrixC1ERKS_", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
};
constexpr int kNumSinks = (int)(sizeof(kSinks) / sizeof(kSinks[0]));
int sinkIndex(const char* name) {
    for (int i = 0; i < kNumSinks; ++i)
        if (nameEq(kSinks[i].name, name)) return i;
    return -1;
}
int g_sinkCount[kNumSinks] = {};
// Nilai slot GOT lama per sink/sisi saat patch (GotPatch.old)
// untuk passthrough libc/allocator di luar claim; diisi
// patchAll di setup, nama polos menang atas rev_ karena
// di-patch lebih dulu. POD nol-init: aman sebelum setup.
void* g_realSink[kNumSinks][2] = {};
unsigned g_randFallback = 1u; // hanya bila slot rand hilang

// Callee verified/terklaim jalan asli (tanpa log sendiri).
const char* kRealRun[] = {
    "_ZN16CAEMP3BankLoaderD2Ev", "_ZN9OALSourceD2Ev",
    "_ZN19CAEStreamingChannelD2Ev", "_ZN9OALSource12ObtainSourceEv",
    "_ZN9OALSource14UnqueueBuffersEv",
    "_ZN21CAEVehicleAudioEntity15RequestBankSlotEs",
    "_ZN23CAEPedSpeechAudioEntity17StopCurrentSpeechEv",
    "_ZN23CAEPedSpeechAudioEntity33ReservePedConversationSpeechSlotsEv",
    "_ZN23CAEPedSpeechAudioEntity17SetUpConversationEv",
    "_ZN23CAEPedSpeechAudioEntity26IsCJDressedInForGangSpeechEv",
    "_ZN20CAERadioTrackManager27ChooseDJBanterIndexFromListEaPA2_i",
    "_ZN20CAERadioTrackManager23QueueUpTracksForStationEaPaaP14tRadioSettings",
    "_ZN20CAERadioTrackManager16ChooseIdentIndexEa",
    "_ZN20CAERadioTrackManager17ChooseAdvertIndexEa",
    "_ZN20CAERadioTrackManager19ChooseDJBanterIndexEa",
    "_ZN20CAERadioTrackManager21ChooseMusicTrackIndexEa",
    "_ZN20CAERadioTrackManager27AddMusicTrackIndexToHistoryEaa",
    "_ZN21CAEVehicleAudioEntity18PlayRoadNoiseSoundEsff",
    "_ZN21CAEVehicleAudioEntity13PlaySkidSoundEsff",
    "_ZN21CAEVehicleAudioEntity16PlayBicycleSoundEsssff",
    "_ZN21CAEVehicleAudioEntity15UpdateBoatSoundEsssff",
    "_ZN21CAEVehicleAudioEntity16UpdateTrainSoundEsssff",
    "_ZN21CAEVehicleAudioEntity17PlayAircraftSoundEsssff",
    "_ZN21CAEVehicleAudioEntity25UpdateGenericVehicleSoundEssssfff",
    "_ZN21CAEVehicleAudioEntity16GetAccelAndBrakeER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity27DoesBankSlotContainThisBankEss",
    "_ZN21CAEVehicleAudioEntity20StoppedUsingBankSlotEs",
    "_ZN21CAEVehicleAudioEntity29GetVehicleDriveWheelSkidValueEP8CVehicleifP13cTransmissionf",
    "_ZN21CAEVehicleAudioEntity32GetVehicleNonDriveWheelSkidValueEP8CVehicleiP13cTransmissionf",
    "_ZN21CAEVehicleAudioEntity27GetBaseVolumeForBicycleTyreEf",
    "_ZN19CAEStreamingChannel10FillBufferEPvm",
    "_ZN5CHeliD2Ev", "_ZN6CPlaneD2Ev", "_ZN8CVehicleD2Ev",
    "_ZN7CObjectD2Ev", "_ZN7CObject4InitEv",
    "_ZN7CObject23ProcessSamSiteBehaviourEv",
    "_ZN7CObject29ProcessTrainCrossingBehaviourEv",
    "_ZN7CObject12DoBurnEffectEv",
    "_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
    "_ZN11CWaterLevel17RenderWakeSegmentER9CVector2DS1_S1_S1_RfS2_S2_S2_S2_",
    "_ZN7CWeapon14DoWeaponEffectE7CVectorS0_",
    // StopAndClear: inline kedua sisi, tanpa simbol -- bukan real-run (batch43)
    "_ZN21CAEVehicleAudioEntity19PlayTrainBrakeSoundEsff",
    "_ZN9OALSource11QueueBufferEP9OALBuffer",
};
constexpr int kNumReal = (int)(sizeof(kRealRun) / sizeof(kRealRun[0]));
void* g_realFn[kNumReal][2] = {};
int g_realCount[kNumReal] = {};

// ------------------------------------------------ preset
struct Patch {
    int base; uint32_t off; int kind;
    long long val; int ptrBase; int32_t ptrOff;
};
struct Preset {
    std::map<int, std::vector<long long>> retSeq;
    std::map<int, std::vector<int>> ptrSeq;
    std::map<int, std::vector<float>> floatSeq;
    std::map<int, float> statMap;
    float statDefault = 0.0f;
    std::vector<long long> virtRet;
    std::vector<int> virtPtr;
    int virtCount = 0;
    std::vector<int> processedSeq;
    std::vector<uint32_t> unqueueSeq;
    int alIdBase = 1000;
    int findObjCount = 0;
    int findObjBase = 4; // obj idx pertama hasil
    bool losHit = false;
    bool vertHit = false;
    float vertGround = 2.5f;
    std::string mission = "none";
    float coors[3] = {10.0f, 20.0f, 1.0f};
    std::string mutateSink;
    int mutateCount = 1;
    bool mutateReenter = false;
    bool mutated = false;
    std::vector<Patch> mutatePatches;
    void* argPtr[6] = {};
    long long argI[8] = {};
    float argF[8] = {};
};
// Meyers (batch34 cluster B): .init_array libdtrev dineuter,
// jadi global std::map ter-nol tidak valid dan default member
// Preset hilang; function-local static guard-init tetap jalan.
auto& presetState() {
    static Preset p;
    return p;
}
unsigned char* basePtr(int base) {
    if (base == -1) return g_this[g_side];
    if (base >= 100 && base < 100 + kNumGlobals) {
        void* s = g_globals[base - 100].storage[g_side];
        if (!s) s = g_globals[base - 100].storage[0];
        return (unsigned char*)s;
    }
    if (base >= 0 && base < kNumObj) return g_obj[g_side][base];
    // Kunci GB() tak terdefinisi -> GB()=99 -> dulu
    // g_obj[side][99] OOB menimpa arena/BSS (cluster
    // bankSlots/speechSlots/playerPed/radioStation/
    // djBanter/miSam/numBoats/boats batch39). Scratch
    // fail-closed: seed hilang terlihat sebagai model
    // hilang, bukan korupsi diam-diam.
    static unsigned char scratch[0x1000];
    return scratch;
}
void applyPatch(const Patch& p) {
    unsigned char* q = basePtr(p.base) + p.off;
    if (!q) return;
    switch (p.kind) {
    case 0: *q = (unsigned char)p.val; break;
    case 1: { int16_t v = (int16_t)p.val; std::memcpy(q, &v, 2); } break;
    case 2: { uint16_t v = (uint16_t)p.val; std::memcpy(q, &v, 2); } break;
    case 3: { int32_t v = (int32_t)p.val; std::memcpy(q, &v, 4); } break;
    case 4: { uint32_t v = (uint32_t)p.val; std::memcpy(q, &v, 4); } break;
    case 5: { int64_t v = (int64_t)p.val; std::memcpy(q, &v, 8); } break;
    case 6: { uint32_t b = (uint32_t)p.val; std::memcpy(q, &b, 4); } break;
    case 7: {
        void* v = p.ptrBase == -2 ? nullptr
                                  : (void*)(basePtr(p.ptrBase) + p.ptrOff);
        std::memcpy(q, &v, 8);
    } break;
    }
}
void setV(int base, uint32_t off, int kind, long long v) {
    applyPatch({base, off, kind, v, -2, 0});
}
void setF(int base, uint32_t off, float v) {
    applyPatch({base, off, 6, (long long)fbits(v), -2, 0});
}
void setP(int base, uint32_t off, int ptrBase, int32_t ptrOff = 0) {
    applyPatch({base, off, 7, 0, ptrBase, ptrOff});
}
void setStr(int base, uint32_t off, const char* s) {
    std::strcpy((char*)basePtr(base) + off, s);
}
void setArray(int base, uint32_t off, uint32_t cap, uint32_t entries,
              int dataBase, int32_t dataOff = 0) {
    setV(base, off, 4, cap);
    setV(base, off + 4, 4, entries);
    if (dataBase == -2) setP(base, off + 8, -2);
    else setP(base, off + 8, dataBase, dataOff);
}
void* g_fakeVtable[64] = {};
void setVtable(int base, uint32_t off = 0) {
    void* v = (void*)g_fakeVtable;
    std::memcpy(basePtr(base) + off, &v, 8);
}
void R(const char* sink, std::initializer_list<long long> v) {
    presetState().retSeq[sinkIndex(sink)] = v;
}
void P(const char* sink, std::initializer_list<int> v) {
    presetState().ptrSeq[sinkIndex(sink)] = v;
}
void argObj(int i, int obj, int32_t off = 0) {
    presetState().argPtr[i] = g_obj[g_side][obj] + off;
}
void argThis(int i, int32_t off = 0) {
    presetState().argPtr[i] = g_this[g_side] + off;
}
// Argumen integer klaim WAJIB lewat argVal: invokeClaim
// meneruskan argPtr[0..5] + argI[6..7] saja, jadi
// argI[0..5] yang ditulis seed lama diabaikan dan
// argumen int menerima pointer fabrikasi sisa seed
// (DemandBankSlot bank=low32 OBJ0, ChooseDJBanterIndex
// station=NULL, CObject ctor model=pointer -> crash;
// cluster batch39). Pola argVal batch3.
void argVal(int i, long long v) {
    if (i < 6) presetState().argPtr[i] = (void*)(intptr_t)v;
    else presetState().argI[i] = v;
}
void mutateAt(const char* sink, std::initializer_list<Patch> patches,
              int count = 1) {
    presetState().mutateSink = sink; presetState().mutateCount = count;
    presetState().mutatePatches = patches;
}
void reenterAt(const char* sink, int count = 1) {
    presetState().mutateSink = sink; presetState().mutateCount = count;
    presetState().mutateReenter = true;
}
Patch MP(int base, uint32_t off, int kind, long long v) {
    return {base, off, kind, v, -2, 0};
}
Patch MPP(int base, uint32_t off, int ptrBase, int32_t ptrOff = 0) {
    return {base, off, 7, 0, ptrBase, ptrOff};
}

// ------------------------------------------------ tag/hash
bool inRange(const unsigned char* p, const unsigned char* b, size_t n,
             size_t& off) {
    if (p >= b && p < b + n) { off = (size_t)(p - b); return true; }
    return false;
}
std::string ptrTag(const void* ptr) {
    if (!ptr) return "NULL";
    const unsigned char* p = (const unsigned char*)ptr;
    size_t off = 0;
    if (inRange(p, g_this[g_side], kThisSize, off))
        return "THIS+" + num((long long)off);
    for (int i = 0; i < kNumObj; ++i)
        if (inRange(p, g_obj[g_side][i], kObjSize, off))
            return "OBJ" + num(i) + "+" + num((long long)off);
    for (size_t i = 0; i < g_allocs.size(); ++i) {
        const unsigned char* b = g_arena[g_side] + g_allocs[i].off;
        if (inRange(p, b, g_allocs[i].size, off))
            return "ARENA" + num((long long)i) + "+" + num((long long)off);
    }
    if (inRange(p, g_arena[g_side], kArenaSize, off))
        return "ARENAraw+" + num((long long)off);
    for (int i = 0; i < kNumGlobals; ++i) {
        if (!g_globals[i].active) continue;
        for (int s = 0; s < 2; ++s) {
            const unsigned char* b =
                (const unsigned char*)g_globals[i].storage[s];
            if (b && inRange(p, b, kGlobals[i].size, off))
                return std::string("GLOBAL:") + kGlobals[i].key + "+" +
                       num((long long)off);
        }
    }
    if (p == (const unsigned char*)g_fakeVtable) return "VT";
    for (int side = 0; side < 2; ++side)
        if (g_base[side] && (uintptr_t)p >= g_base[side] &&
            (uintptr_t)p < g_base[side] + g_dsoExtent[side])
            return "DSO";
    return "asing";
}
uint64_t fnv(const unsigned char* p, size_t n, uint64_t h) {
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}
uint64_t hashRegion(const unsigned char* p, size_t n, uint64_t h) {
    size_t i = 0;
    while (i < n) {
        if ((i % 8) == 0 && i + 8 <= n) {
            void* w; std::memcpy(&w, p + i, 8);
            std::string tag = ptrTag(w);
            if (tag != "asing" && tag != "NULL") {
                h = fnv((const unsigned char*)tag.data(), tag.size(), h);
                i += 8; continue;
            }
        }
        h ^= p[i]; h *= 1099511628211ull; ++i;
    }
    return h;
}
std::string snap() {
    uint64_t h = 1469598103934665603ull;
    h = hashRegion(g_this[g_side], g_hashThis, h);
    for (int i = 0; i < kNumObj; ++i)
        h = hashRegion(g_obj[g_side][i], 0x800, h);
    for (int i = 0; i < kNumGlobals; ++i) {
        if (!g_globals[i].active) continue;
        if (kGlobals[i].mode == 1) {
            const unsigned char* b = (const unsigned char*)
                (g_globals[i].storage[g_side]
                     ? g_globals[i].storage[g_side]
                     : g_globals[i].storage[0]);
            if (b) h = hashRegion(b, kGlobals[i].size, h);
        } else {
            uint64_t x = 0;
            for (int s = 0; s < 2; ++s) {
                const unsigned char* b =
                    (const unsigned char*)g_globals[i].storage[s];
                if (b) x ^= hashRegion(b, kGlobals[i].size,
                                       1469598103934665603ull);
            }
            h ^= x; h *= 1099511628211ull;
        }
    }
    for (auto& a : g_allocs)
        h = hashRegion(g_arena[g_side] + a.off, a.size, h);
    return hex64(h);
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 128 && s[i]; ++i) {
        unsigned char c = (unsigned char)s[i];
        if (c >= 32 && c < 127 && c != '"' && c != '\\') r += (char)c;
        else { char b[8]; std::snprintf(b, sizeof b, "\\x%02x", c); r += b; }
    }
    return r + "\"";
}
void* arenaAlloc(size_t size) {
    size_t need = (size + 15) & ~(size_t)15;
    if (need == 0) need = 16;
    if (g_arenaUsed + need > kArenaSize) return nullptr;
    size_t off = g_arenaUsed;
    g_arenaUsed += need;
    g_allocs.push_back({off, size});
    fillPattern(g_arena[g_side] + off, size, 90 + (int)g_allocs.size());
    return g_arena[g_side] + off;
}
void* ptrFromCode(int code, void* fallbackThis) {
    if (code == -1) return nullptr;
    if (code == -3) return fallbackThis;
    if (code == -2) return arenaAlloc(0x100);
    if (code < 0 || code >= kNumObj) return nullptr;
    return g_obj[g_side][code];
}
long long nextRet(int id, long long def) {
    auto it = presetState().retSeq.find(id);
    if (it == presetState().retSeq.end() || it->second.empty()) return def;
    int idx = g_sinkCount[id] - 1;
    if (idx >= (int)it->second.size()) idx = (int)it->second.size() - 1;
    return it->second[idx];
}
void* nextPtr(int id, int def, void* fallbackThis) {
    auto it = presetState().ptrSeq.find(id);
    if (it == presetState().ptrSeq.end() || it->second.empty())
        return ptrFromCode(def, fallbackThis);
    int idx = g_sinkCount[id] - 1;
    if (idx >= (int)it->second.size()) idx = (int)it->second.size() - 1;
    return ptrFromCode(it->second[idx], fallbackThis);
}
float nextFloat(int id, float def) {
    auto it = presetState().floatSeq.find(id);
    if (it == presetState().floatSeq.end() || it->second.empty()) return def;
    int idx = g_sinkCount[id] - 1;
    if (idx >= (int)it->second.size()) idx = (int)it->second.size() - 1;
    return it->second[idx];
}
bool recActive() { return g_inClaim && !g_inRecorder; }
void invokeClaim();
int sinkId(const char* name) {
    for (int i = 0; i < kNumSinks; ++i)
        if (nameEq(kSinks[i].name, name)) return i;
    return -1;
}
// sinkName const char*, BUKAN const std::string&: temp
// string di titik panggil realStub (di luar RecGuard,
// g_inClaim=true) memanggil strlen(mangled) lewat PLT
// ter-patch dan ter-log sebagai sink klaim sisi rev saja
// (orig direct-bl melewati realStub) -- cluster
// sink:strlen()=N batch39, N persis panjang mangled
// real-run. Badan fungsi di bawah RecGuard agar operasi
// string adapter passthrough, bukan log sink.
void maybeMutate(const char* sinkName, int count) {
    RecGuard recGuard;
    if (presetState().mutated ||
        !nameEq(presetState().mutateSink.c_str(), sinkName) ||
        count != presetState().mutateCount)
        return;
    presetState().mutated = true;
    bool saved = g_inRecorder;
    g_inRecorder = true;
    out(std::string(presetState().mutateReenter ? "reentransi(" : "mutasi(") +
        sinkName + ")");
    g_inRecorder = saved;
    for (auto& p : presetState().mutatePatches) applyPatch(p);
    if (presetState().mutateReenter && g_depth == 0) {
        ++g_depth;
        invokeClaim();
        --g_depth;
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = saved;
    }
}

// ------------------------------------------------ perekam sink
using XFn = void* (*)(void*, void*, void*, void*, void*, void*, void*,
                      void*, float, float, float, float, float, float,
                      float, float);
using FFn = float (*)(void*, void*, void*, void*, void*, void*, void*,
                      void*, float, float, float, float, float, float,
                      float, float);
struct Args { void* x[8]; float f[8]; };
std::string logArgs(const SinkDef& sd, const Args& a) {
    std::string s;
    int xi = 0;
    for (const char* c = sd.x; *c && xi < 8; ++c, ++xi) { // logArgs cap: stack args tidak di-log
        if (!s.empty()) s += ",";
        void* v = a.x[xi];
        long long iv = (long long)(intptr_t)v;
        switch (*c) {
        case 'p': s += ptrTag(v); break;
        case 's': s += strTag((const char*)v); break;
        case 'u': s += num((long long)(uint32_t)iv); break;
        case 'l': s += num(iv); break;
        default: s += num((long long)(int32_t)iv); break;
        }
    }
    int fi = 0;
    for (const char* c = sd.f; *c && fi < 8; ++c, ++fi) {
        if (!s.empty()) s += ",";
        s += "f" + hex32(fbits(a.f[fi]));
    }
    return s;
}
// Passthrough semantik libc/allocator asli di luar claim dan
// di dalam perekam (batch35 crash-lapis2 cluster A): slot GOT
// libc kedua DSO ter-patch ke stub, jadi panggilan adapter
// sendiri (string/map/log, hex32, math handler) wajib sampai
// ke implementasi asli, bukan preset/defPtr/arena. Implementasi
// asli = GotPatch.old saat patch (BIND_NOW: sudah ter-resolve),
// sisi rev didahulukan karena adapter hidup di DSO rev, agar
// pasangan alloc/free adapter memakai allocator yang sama.
// Di dalam claim tetap log + preset/arena seperti sebelumnya;
// free/delete klaim tetap bocor (jangan free arena/fabrikasi).
// Nama dicocokkan nameEq, bukan std::strcmp (slot strcmp
// sendiri ter-patch). Bila slot tidak ditemukan di kedua DSO,
// fallback semantik sendiri agar adapter tidak pernah rusak.
bool passthroughLibc(int id, const Args& a, float* floatRet,
                     void** ret) {
    const char* n = kSinks[id].name;
    void* real = g_realSink[id][1] ? g_realSink[id][1]
                                   : g_realSink[id][0];
    *ret = nullptr;
    if (nameEq(n, "malloc") || nameEq(n, "_Znwm") ||
        nameEq(n, "_Znam")) {
        size_t size = (size_t)(uintptr_t)a.x[0];
        *ret = real ? reinterpret_cast<void* (*)(size_t)>(real)(size)
                    : arenaAlloc(size);
        return true;
    }
    if (nameEq(n, "free") || nameEq(n, "_ZdlPv") ||
        nameEq(n, "_ZdaPv")) {
        if (real)
            reinterpret_cast<void (*)(void*)>(real)(a.x[0]);
        return true;
    }
    if (nameEq(n, "strcmp")) {
        int r = real ? reinterpret_cast<int (*)(const char*,
                                                const char*)>(real)(
                           (const char*)a.x[0], (const char*)a.x[1])
                     : strCmpOwn((const char*)a.x[0],
                                 (const char*)a.x[1]);
        *ret = (void*)(intptr_t)r;
        return true;
    }
    if (nameEq(n, "rand")) {
        int r;
        if (real) {
            r = reinterpret_cast<int (*)()>(real)();
        } else {
            g_randFallback = g_randFallback * 1103515245u + 12345u;
            r = (int)((g_randFallback >> 16) & 0x7fffu);
        }
        *ret = (void*)(intptr_t)r;
        return true;
    }
    float v = 0.0f;
    if (nameEq(n, "sinf") || nameEq(n, "cosf") ||
        nameEq(n, "tanf") || nameEq(n, "acosf") ||
        nameEq(n, "exp2f")) {
        if (real) {
            v = reinterpret_cast<float (*)(float)>(real)(a.f[0]);
        } else if (nameEq(n, "sinf")) {
            v = (float)std::sin((double)a.f[0]);
        } else if (nameEq(n, "cosf")) {
            v = (float)std::cos((double)a.f[0]);
        } else if (nameEq(n, "tanf")) {
            v = (float)std::tan((double)a.f[0]);
        } else if (nameEq(n, "acosf")) {
            v = (float)std::acos((double)a.f[0]);
        } else if (nameEq(n, "exp2f")) {
            v = (float)std::exp2((double)a.f[0]);
        }
    } else if (nameEq(n, "atan2f") || nameEq(n, "powf")) {
        v = real ? reinterpret_cast<float (*)(float, float)>(real)(
                       a.f[0], a.f[1])
                 : (float)(nameEq(n, "atan2f")
                               ? std::atan2((double)a.f[0],
                                            (double)a.f[1])
                               : std::pow((double)a.f[0],
                                          (double)a.f[1]));
    } else {
        return false;
    }
    if (floatRet) *floatRet = v;
    return true;
}
// memcpy/memmove/memset selalu nyata, tetapi TIDAK boleh lewat
// PLT: slot GOT ketiganya ter-patch ke stub sink, dan compiler
// mengoptimalkan sinkStub<6/7/8> menjadi satu tail-branch ke
// memcpy/memmove/memset@plt (TERAMATI disasm libdtrev build
// rerun 2026-12-21) -- PLT memuat slot GOT yang kini menunjuk
// stub itu sendiri, jadi panggilan adapter pertama sesudah
// patch (memmove vector di patchAll, memset seedBase, memcpy
// snap/Sides) berputar PLT<->stub tanpa tumbuh stack =
// timeout 10 dtk di SEMUA case batch2/batch3, bukan crash.
// Jalur benar: panggil implementasi asli dari nilai slot GOT
// lama (g_realSink, BIND_NOW kedua DSO jadi sudah ter-resolve
// ke libc, bukan PLT stub), pola passthroughLibc. Fallback
// loop volatile bila slot tidak ditemukan di kedua DSO:
// volatile mencegah compiler mengubah loop kembali menjadi
// panggilan memcpy/memset PLT (idiom recognition).
void* memSinkReal(int id, int action, const Args& a) {
    void* real = g_realSink[id][1] ? g_realSink[id][1]
                                   : g_realSink[id][0];
    size_t n = (size_t)(uintptr_t)a.x[2];
    if (real) {
        if (action == A_MEMSET)
            return reinterpret_cast<void* (*)(void*, int, size_t)>(
                real)(a.x[0], (int)(intptr_t)a.x[1], n);
        return reinterpret_cast<void* (*)(void*, const void*,
                                           size_t)>(real)(
            a.x[0], a.x[1], n);
    }
    volatile unsigned char* d =
        (volatile unsigned char*)a.x[0];
    if (action == A_MEMSET) {
        unsigned char v = (unsigned char)(intptr_t)a.x[1];
        for (size_t i = 0; i < n; ++i) d[i] = v;
    } else {
        const volatile unsigned char* s =
            (const volatile unsigned char*)a.x[1];
        if (action == A_MEMMOVE &&
            (const unsigned char*)a.x[0] >
                (const unsigned char*)a.x[1]) {
            for (size_t i = n; i-- > 0;) d[i] = s[i];
        } else {
            for (size_t i = 0; i < n; ++i) d[i] = s[i];
        }
    }
    return a.x[0];
}
void* sinkCore(int id, const Args& a, float* floatRet) {
    const SinkDef& sd = kSinks[id];
    if (sd.action == A_MEMCPY || sd.action == A_MEMMOVE ||
        sd.action == A_MEMSET)
        return memSinkReal(id, sd.action, a);
    if (sd.action == A_SILENT) return nullptr;
    if (sd.action == A_OALBASED2) {
        int gi = globalIndex("livingCount");
        if (gi >= 0 && g_globals[gi].active) {
            void* s = g_globals[gi].storage[g_side]
                          ? g_globals[gi].storage[g_side]
                          : g_globals[gi].storage[0];
            uint32_t* p = (uint32_t*)s;
            if (p) *p = *p - 1;
        }
        return nullptr;
    }
    if (!g_inClaim || g_inRecorder) {
        void* r = nullptr;
        if (passthroughLibc(id, a, floatRet, &r)) return r;
        if (sd.action == A_MALLOC)
            return arenaAlloc((size_t)(uintptr_t)a.x[0]);
        if (floatRet) *floatRet = 0.0f;
        return ptrFromCode(sd.defPtr, a.x[0]);
    }
    // Perekam: alokasi/string/math internal passthrough asli,
    // bukan log sink klaim dan bukan arena (arenaAlloc sendiri
    // mem-push_back g_allocs lewat operator new ter-patch).
    RecGuard recGuard;
    ++g_sinkCount[id];
    int count = g_sinkCount[id];
    void* retPtr = nullptr;
    long long retInt = sd.defInt;
    float retFloat = 0.0f;
    std::string extra;
    switch (sd.action) {
    case A_MALLOC: {
        size_t size = (size_t)(uintptr_t)a.x[0];
        retPtr = arenaAlloc(size);
        extra = ",size=" + num((long long)size);
        break;
    }
    case A_FREE: break;
    case A_STRCMP:
        retInt = strCmpOwn((const char*)a.x[0], (const char*)a.x[1]);
        retInt = retInt < 0 ? -1 : (retInt > 0 ? 1 : 0);
        break;
    case A_RAND: {
        static const int seq[8] = {2, 1073741824, 5, 123456789,
                                   42, 987654321, 7, 2000000000};
        retInt = seq[(count - 1) & 7];
        break;
    }
    case A_ALGEN: {
        int n = (int)(intptr_t)a.x[0];
        uint32_t* outIds = (uint32_t*)a.x[1];
        for (int i = 0; i < n; ++i)
            outIds[i] = (uint32_t)(presetState().alIdBase + (count - 1) * 10 + i);
        if (n > 0) extra = ",id0=" + num(outIds[0]);
        break;
    }
    case A_ALGETSRC: {
        int v = 0;
        if (!presetState().processedSeq.empty()) {
            int idx = count - 1;
            if (idx >= (int)presetState().processedSeq.size())
                idx = (int)presetState().processedSeq.size() - 1;
            v = presetState().processedSeq[idx];
        }
        *(int32_t*)a.x[2] = v;
        extra = ",nilai=" + num(v);
        break;
    }
    case A_ALUNQUEUE: {
        uint32_t v = 0;
        if (!presetState().unqueueSeq.empty()) {
            int idx = count - 1;
            if (idx >= (int)presetState().unqueueSeq.size())
                idx = (int)presetState().unqueueSeq.size() - 1;
            v = presetState().unqueueSeq[idx];
        }
        *(uint32_t*)a.x[2] = v;
        extra = ",bufferId=" + num(v);
        break;
    }
    case A_ALQUEUE:
    case A_ALDEL:
        extra = ",bufferId=" + num((long long)*(uint32_t*)a.x[1]);
        break;
    case A_LOG10:
        retFloat = a.f[0] > 0.0f ? std::log10(a.f[0]) : -100.0f;
        break;
    case A_POWF: retFloat = std::pow(a.f[0], a.f[1]); break;
    case A_SINF: retFloat = std::sin(a.f[0]); break;
    case A_COSF: retFloat = std::cos(a.f[0]); break;
    case A_TANF: retFloat = std::tan(a.f[0]); break;
    case A_ATAN2F: retFloat = std::atan2(a.f[0], a.f[1]); break;
    case A_ACOSF: retFloat = std::acos(a.f[0]); break;
    case A_EXP2F: retFloat = std::exp2(a.f[0]); break;
    case A_STAT: {
        int key = (int)(uint32_t)(intptr_t)a.x[0];
        auto it = presetState().statMap.find(key);
        retFloat = it == presetState().statMap.end() ? presetState().statDefault
                                            : it->second;
        break;
    }
    case A_PIECEWISE: {
        // (float ratio, int n, float (*table)[2])
        const float* tab = (const float*)a.x[1];
        int n = (int)(intptr_t)a.x[0];
        float r = a.f[0];
        retFloat = tab[2 * (n - 1) + 1];
        for (int i = 0; i + 1 < n; ++i) {
            if (r <= tab[2 * (i + 1)]) {
                float x0 = tab[2 * i], x1 = tab[2 * (i + 1)];
                float y0 = tab[2 * i + 1], y1 = tab[2 * (i + 1) + 1];
                retFloat = x1 > x0 ? y0 + (y1 - y0) * (r - x0) / (x1 - x0)
                                   : y1;
                break;
            }
        }
        break;
    }
    case A_FINDOBJ: {
        // x: pos*, radius f, bool, int16* num, int16 max,
        //    CEntity** found, bools...
        int16_t* numPtr = (int16_t*)a.x[2];
        void** found = (void**)a.x[4];
        int n = presetState().findObjCount;
        if (n > 16) n = 16;
        for (int i = 0; i < n; ++i)
            found[i] = g_obj[g_side][(presetState().findObjBase + i) % kNumObj];
        *numPtr = (int16_t)n;
        extra = ",num=" + num(n);
        break;
    }
    case A_LOS: {
        // x: start*, end*, colPoint*, CEntity** hit, bools
        if (a.x[2]) fillPattern((unsigned char*)a.x[2], 0x30, 77);
        if (a.x[3])
            *(void**)a.x[3] = presetState().losHit ? (void*)g_obj[g_side][5]
                                           : nullptr;
        retInt = presetState().losHit ? 1 : 0;
        break;
    }
    case A_VERTLINE: {
        // x: pos*, dist f, colPoint*, CEntity** hit, bools, poly*
        if (a.x[1]) {
            float* col = (float*)a.x[1];
            col[0] = 1.0f; col[1] = 2.0f; col[2] = presetState().vertGround;
        }
        if (a.x[2])
            *(void**)a.x[2] = presetState().vertHit ? (void*)g_obj[g_side][5]
                                            : nullptr;
        retInt = presetState().vertHit ? 1 : 0;
        break;
    }
    case A_CALCSCREEN: {
        // x: pos*(vec f), screen*, float* w, float* h, bools
        float* screen = (float*)a.x[0];
        // a.x[0] adalah screen out bila pos by-value di f-reg;
        // pemanggil rev/orig: (RwV3d by value, RwV3d*, float*,
        // float*, bool, bool) -> x0=screen, x1=w, x2=h
        if (screen) {
            screen[0] = 320.0f; screen[1] = 240.0f; screen[2] = 10.0f;
        }
        if (a.x[1]) *(float*)a.x[1] = 20.0f;
        if (a.x[2]) *(float*)a.x[2] = 15.0f;
        retInt = nextRet(id, sd.defInt);
        break;
    }
    case A_SOUNDINIT:
        std::memset(a.x[0], 0, 0x80);
        break;
    case A_REQNEWSOUND:
        retPtr = nextPtr(id, sd.defPtr, a.x[0]);
        break;
    case A_MISSIONNAME: {
        static char buf[64];
        std::strncpy(buf, presetState().mission.c_str(), sizeof buf - 1);
        buf[sizeof buf - 1] = 0;
        retPtr = buf;
        extra = ",nama=" + strTag(buf);
        break;
    }
    case A_COORS:
        break; // return vec3 di floatRet[0..2]
    case A_DISTTOLINE: {
        const float* s = (const float*)a.x[0];
        const float* e = (const float*)a.x[1];
        const float* p = (const float*)a.x[2];
        float dx = e[0] - s[0], dy = e[1] - s[1], dz = e[2] - s[2];
        float len2 = dx * dx + dy * dy + dz * dz;
        float t = len2 > 0 ? ((p[0] - s[0]) * dx + (p[1] - s[1]) * dy +
                              (p[2] - s[2]) * dz) / len2
                           : 0.0f;
        float cx = s[0] + t * dx - p[0], cy = s[1] + t * dy - p[1],
              cz = s[2] + t * dz - p[2];
        retFloat = std::sqrt(cx * cx + cy * cy + cz * cz);
        break;
    }
    default:
        retInt = nextRet(id, sd.defInt);
        retPtr = nextPtr(id, sd.defPtr, a.x[0]);
        retFloat = nextFloat(id, 0.0f);
        break;
    }
    if (sd.ret == 1 && sd.action != A_RAND && sd.action != A_STRCMP &&
        sd.action != A_LOS && sd.action != A_VERTLINE &&
        sd.action != A_CALCSCREEN)
        retInt = nextRet(id, retInt);
    if (sd.ret == 2 && sd.action != A_MALLOC &&
        sd.action != A_REQNEWSOUND && sd.action != A_MISSIONNAME)
        retPtr = nextPtr(id, sd.defPtr, a.x[0]);
    std::string line = std::string("sink:") + sd.name + "(" +
                       logArgs(sd, a) + extra + ")";
    if (sd.ret == 1) line += "=" + num(retInt);
    else if (sd.ret == 2) line += "=" + ptrTag(retPtr);
    else if (sd.ret == 3) line += "=f" + hex32(fbits(retFloat));
    else if (sd.ret == 4)
        line += "=vec(" + hex32(fbits(presetState().coors[0])) + "," +
                hex32(fbits(presetState().coors[1])) + "," +
                hex32(fbits(presetState().coors[2])) + ")";
    out(line);
    maybeMutate(sd.name, count);
    if (floatRet) {
        floatRet[0] = sd.ret == 4 ? presetState().coors[0] : retFloat;
        if (sd.ret == 4) {
            floatRet[1] = presetState().coors[1];
            floatRet[2] = presetState().coors[2];
        }
    }
    if (sd.ret == 2) return retPtr;
    if (sd.ret == 1) return (void*)(intptr_t)retInt;
    return nullptr;
}
template <int ID>
void* sinkStub(void* a0, void* a1, void* a2, void* a3, void* a4,
               void* a5, void* a6, void* a7, float f0, float f1,
               float f2, float f3, float f4, float f5, float f6,
               float f7) {
    Args a{{a0, a1, a2, a3, a4, a5, a6, a7},
           {f0, f1, f2, f3, f4, f5, f6, f7}};
    return sinkCore(ID, a, nullptr);
}
template <int ID>
float sinkStubF(void* a0, void* a1, void* a2, void* a3, void* a4,
                void* a5, void* a6, void* a7, float f0, float f1,
                float f2, float f3, float f4, float f5, float f6,
                float f7) {
    Args a{{a0, a1, a2, a3, a4, a5, a6, a7},
           {f0, f1, f2, f3, f4, f5, f6, f7}};
    float fr[3] = {0, 0, 0};
    sinkCore(ID, a, fr);
    return fr[0];
}
struct Vec3Ret { float x, y, z; };
template <int ID>
Vec3Ret sinkStubV(void* a0, void* a1, void* a2, void* a3, void* a4,
                  void* a5, void* a6, void* a7, float f0, float f1,
                  float f2, float f3, float f4, float f5, float f6,
                  float f7) {
    Args a{{a0, a1, a2, a3, a4, a5, a6, a7},
           {f0, f1, f2, f3, f4, f5, f6, f7}};
    float fr[3] = {0, 0, 0};
    sinkCore(ID, a, fr);
    return {fr[0], fr[1], fr[2]};
}
// Stub per sink via tabel fungsi yang diisi makro.
void* g_sinkStub[kNumSinks] = {};
template <int... Is>
void fillStubs(std::integer_sequence<int, Is...>) {
    ((g_sinkStub[Is] = kSinks[Is].ret == 3
                           ? (void*)&sinkStubF<Is>
                           : (kSinks[Is].ret == 4
                                  ? (void*)&sinkStubV<Is>
                                  : (void*)&sinkStub<Is>)),
     ...);
}
// Real-run: panggil fn asli sisi itu, tanpa log sendiri.
template <int ID>
void* realStub(void* a0, void* a1, void* a2, void* a3, void* a4,
               void* a5, void* a6, void* a7, float f0, float f1,
               float f2, float f3, float f4, float f5, float f6,
               float f7) {
    void* fn = g_realFn[ID][g_side];
    if (!fn) return nullptr;
    ++g_realCount[ID];
    maybeMutate(kRealRun[ID], g_realCount[ID]);
    bool savedRec = g_inRecorder;
    g_inRecorder = false;
    void* r = reinterpret_cast<XFn>(fn)(a0, a1, a2, a3, a4, a5, a6, a7,
                                        f0, f1, f2, f3, f4, f5, f6, f7);
    g_inRecorder = savedRec;
    return r;
}
template <int ID>
float realStubF(void* a0, void* a1, void* a2, void* a3, void* a4,
                void* a5, void* a6, void* a7, float f0, float f1,
                float f2, float f3, float f4, float f5, float f6,
                float f7) {
    void* fn = g_realFn[ID][g_side];
    if (!fn) return 0.0f;
    ++g_realCount[ID];
    maybeMutate(kRealRun[ID], g_realCount[ID]);
    bool savedRec = g_inRecorder;
    g_inRecorder = false;
    float r = reinterpret_cast<FFn>(fn)(a0, a1, a2, a3, a4, a5, a6, a7,
                                       f0, f1, f2, f3, f4, f5, f6, f7);
    g_inRecorder = savedRec;
    return r;
}
void* g_realStub[kNumReal] = {};
template <int ID> void* realStubFor() {
    // Real-run return float: stub void* meninggalkan s0
    // sampah di sisi rev (orig direct-bl benar) --
    // GetBaseVolumeForBicycleTyre/GetVehicle*SkidValue.
    const char* n = kRealRun[ID];
    if (nameEq(n, "_ZN21CAEVehicleAudioEntity27GetBaseVolumeForBicycleTyreEf") ||
        nameEq(n, "_ZN21CAEVehicleAudioEntity29GetVehicleDriveWheelSkidValueEP8CVehicleifP13cTransmissionf") ||
        nameEq(n, "_ZN21CAEVehicleAudioEntity32GetVehicleNonDriveWheelSkidValueEP8CVehicleiP13cTransmissionf"))
        return (void*)&realStubF<ID>;
    return (void*)&realStub<ID>;
}
template <int... Is>
void fillRealStubs(std::integer_sequence<int, Is...>) {
    ((g_realStub[Is] = realStubFor<Is>()), ...);
}
// Virtual palsu: stub berbeda per slot.
template <int SLOT>
void* virtStub(void* a0, void* a1, void* a2, void* a3, void* a4,
               void* a5, void* a6, void* a7, float f0, float f1,
               float f2, float f3, float f4, float f5, float f6,
               float f7) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)a7;
    (void)f2; (void)f3; (void)f4; (void)f5; (void)f6; (void)f7;
    if (!recActive()) return nullptr;
    RecGuard recGuard;
    ++presetState().virtCount;
    int idx = presetState().virtCount - 1;
    long long ri = 0;
    int pi = -1;
    if (!presetState().virtRet.empty())
        ri = presetState().virtRet[idx < (int)presetState().virtRet.size()
                               ? idx
                               : (int)presetState().virtRet.size() - 1];
    if (!presetState().virtPtr.empty())
        pi = presetState().virtPtr[idx < (int)presetState().virtPtr.size()
                               ? idx
                               : (int)presetState().virtPtr.size() - 1];
    void* rp = pi == -2 ? a0 : ptrFromCode(pi, a0);
    // Batch45: f0/f1 are only real arguments for some
    // virtual signatures; for the rest they hold caller
    // register residue (batch44 virt5: orig f0=0x41/0x51
    // small-int bits, rev f0=0x6b6e6973 "sink" residue).
    // Normalise residue patterns to 0; plausible float
    // arguments compare exact as before.
    auto virtF = [](float f) {
        uint32_t b = fbits(f);
        return (b < 0x10000u || b == 0x6b6e6973u) ? 0u : b;
    };
    std::string line = "virt" + num(SLOT) + "(" + ptrTag(a0) + "," +
                       ptrTag(a1) + ",f" + hex32(virtF(f0)) + ",f" +
                       hex32(virtF(f1)) + ")=" + num(ri) + "/" +
                       ptrTag(rp);
    out(line);
    maybeMutate(("virt" + num(SLOT)).c_str(), 1);
    // Return gabungan: ptr bila preset ptr, else int.
    if (!presetState().virtPtr.empty()) return rp;
    return (void*)(intptr_t)ri;
}
template <int... Is>
void fillVirt(std::integer_sequence<int, Is...>) {
    ((g_fakeVtable[Is] = (void*)&virtStub<Is>), ...);
}

// ------------------------------------------------ GOT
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
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            // Hanya slot GOT asli; ABS64 .data.rel.ro (mis.
            // RsGlobal+addend) bukan slot GOT. Pola
            // test_batch4_world.cpp:1507.
            unsigned type = ELF64_R_TYPE(rel->r_info);
            if (type != R_AARCH64_JUMP_SLOT &&
                type != R_AARCH64_GLOB_DAT)
                continue;
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* sy = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + sy->st_name);
            if (nameEq(symName, name))
                slots.push_back(
                    reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}
struct GotPatch {
    void** slot = nullptr; void* old = nullptr; bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page),
                     (size_t)ps + sizeof(void*),
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot; *slot = value; ok = true;
        return true;
    }
    void restore() { if (ok && slot) *slot = old; ok = false; }
};
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() {
        for (auto& p : patches) p.restore();
        for (int i = 0; i < kNumGlobals; ++i) {
            if (!g_globals[i].active) continue;
            for (int s = 0; s < 2; ++s)
                if (g_globals[i].storage[s] &&
                    !g_globals[i].saved[s].empty())
                    std::memcpy(g_globals[i].storage[s],
                                g_globals[i].saved[s].data(),
                                g_globals[i].saved[s].size());
            g_globals[i].active = false;
        }
    }
};

struct ClaimDef { const char* mangled; uintptr_t addr; };
std::vector<ClaimDef> g_extraClaims;
// Meyers (batch34 cluster B): .init_array libdtrev dineuter,
// jadi global std::map ter-nol tidak valid dan default member
// Preset hilang; function-local static guard-init tetap jalan.
auto& claimByName() {
    static std::map<std::string, void*> m[2];
    return m;
}
bool setup(dt::Ctx& c, Sides& sides, const ClaimDef& claim) {
    fillStubs(std::make_integer_sequence<int, kNumSinks>{});
    fillRealStubs(std::make_integer_sequence<int, kNumReal>{});
    fillVirt(std::make_integer_sequence<int, 64>{});
    std::memset(g_realSink, 0, sizeof g_realSink);
    g_claimFn[0] = c.origFn(claim.mangled);
    g_claimFn[1] = c.revFn(claim.mangled);
    bool ok = g_claimFn[0] && g_claimFn[1];
    c.check(ok, "batch2 fn orig/rev klaim");
    if (!ok) return false;
    g_base[0] = dsoBase(g_claimFn[0]);
    g_base[1] = dsoBase(g_claimFn[1]);
    for (int side = 0; side < 2; ++side) {
        g_dsoExtent[side] = 0x1000000;
        if (!g_base[side]) continue;
        struct ExtentCtx { uintptr_t base; uintptr_t extent; };
        ExtentCtx ctx{g_base[side], 0x1000000};
        dl_iterate_phdr(
            [](dl_phdr_info* info, size_t, void* data) -> int {
                auto* c = (ExtentCtx*)data;
                if ((uintptr_t)info->dlpi_addr != c->base)
                    return 0;
                for (int i = 0; i < info->dlpi_phnum; ++i) {
                    const ElfW(Phdr)& ph = info->dlpi_phdr[i];
                    if (ph.p_type != PT_LOAD) continue;
                    uintptr_t end =
                        (uintptr_t)ph.p_vaddr + (uintptr_t)ph.p_memsz;
                    if (end > c->extent) c->extent = end;
                }
                return 1;
            },
            &ctx);
        g_dsoExtent[side] = ctx.extent;
    }
    ok = g_base[0] && g_base[1] &&
         reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
             g_base[0] + claim.addr;
    c.check(ok, "batch2 orig alamat ledger");
    if (!ok) return false;
    // Global: orig base+alamat, rev rev_<nama> bila ada.
    for (int i = 0; i < kNumGlobals; ++i) {
        g_globals[i].storage[0] =
            reinterpret_cast<void*>(g_base[0] + kGlobals[i].addr);
        std::string revName = std::string("rev_") + kGlobals[i].name;
        g_globals[i].storage[1] = c.revNamedFn(revName.c_str());
        g_globals[i].active = true;
        for (int s = 0; s < 2; ++s) {
            g_globals[i].saved[s].clear();
            if (g_globals[i].storage[s] && kGlobals[i].mode == 0)
                g_globals[i].saved[s].assign(
                    (unsigned char*)g_globals[i].storage[s],
                    (unsigned char*)g_globals[i].storage[s] +
                        kGlobals[i].size);
        }
        // Rentang writable tidak tumpang-tindih (orig).
        if (kGlobals[i].mode == 0)
            for (int j = 0; j < i; ++j) {
                if (kGlobals[j].mode != 0) continue;
                uintptr_t a0 = kGlobals[i].addr;
                uintptr_t a1 = a0 + kGlobals[i].size;
                uintptr_t b0 = kGlobals[j].addr;
                uintptr_t b1 = b0 + kGlobals[j].size;
                if (a0 < b1 && b0 < a1) ok = false;
            }
    }
    c.check(ok, "batch2 global tidak tumpang-tindih");
    if (!ok) return false;
    // Slot GOT data global menunjuk storage orig/rev.
    for (int i = 0; i < kNumGlobals; ++i) {
        for (void** slot : findGotSlots(g_claimFn[0], kGlobals[i].name))
            if (*slot != g_globals[i].storage[0]) ok = false;
        std::string revName = std::string("rev_") + kGlobals[i].name;
        if (g_globals[i].storage[1])
            for (void** slot : findGotSlots(g_claimFn[1], revName.c_str()))
                if (*slot != g_globals[i].storage[1]) ok = false;
        for (void** slot : findGotSlots(g_claimFn[1], kGlobals[i].name))
            if (*slot != g_globals[i].storage[0] &&
                *slot != g_globals[i].storage[1])
                ok = false;
    }
    c.check(ok, "batch2 slot GOT data global kedua DSO");
    if (!ok) return false;
    auto patchAll = [&](const char* name, const char* alt, void* value,
                        int found[2], int sinkId = -1) {
        const char* names[2] = {name, alt};
        for (int k = 0; k < 2; ++k) {
            if (!names[k]) continue;
            for (int side = 0; side < 2; ++side) {
                std::string plain = names[k];
                std::string rev = std::string("rev_") + names[k];
                for (const std::string& n : {plain, rev}) {
                    for (void** slot :
                         findGotSlots(g_claimFn[side], n.c_str())) {
                        ++found[side];
                        bool dup = false;
                        for (auto& p : sides.patches)
                            if (p.slot == slot) dup = true;
                        if (dup) continue;
                        sides.patches.emplace_back();
                        if (!sides.patches.back().apply(slot, value)) {
                            ok = false;
                        } else if (sinkId >= 0 &&
                                   sides.patches.back().old &&
                                   !g_realSink[sinkId][side]) {
                            // Simpan implementasi asli untuk
                            // passthrough di luar claim SEBELUM
                            // alokasi adapter berikutnya (vector/
                            // string patchAll sendiri lewat slot
                            // yang baru ter-patch). Nama polos
                            // menang: di-patch sebelum rev_.
                            g_realSink[sinkId][side] =
                                sides.patches.back().old;
                        }
                    }
                }
            }
        }
    };
    for (int i = 0; i < kNumSinks; ++i) {
        int found[2] = {0, 0};
        patchAll(kSinks[i].name, kSinks[i].alt, g_sinkStub[i], found, i);
        bool good = true;
        if (kSinks[i].require == 0) good = found[0] >= 1 && found[1] >= 1;
        else if (kSinks[i].require == 1) good = found[0] >= 1;
        else if (kSinks[i].require == 2) good = found[1] >= 1;
        if (!good) {
            c.check(false, (std::string("batch2 GOT sink hilang ") +
                            kSinks[i].name)
                               .c_str());
            ok = false;
        }
    }
    for (int i = 0; i < kNumReal; ++i) {
        g_realFn[i][0] = c.origFn(kRealRun[i]);
        g_realFn[i][1] = c.revFn(kRealRun[i]);
        if (!g_realFn[i][0] || !g_realFn[i][1]) {
            c.check(false, (std::string("batch2 real-run hilang ") +
                            kRealRun[i])
                               .c_str());
            ok = false;
            continue;
        }
        int found[2] = {0, 0};
        patchAll(kRealRun[i], nullptr, g_realStub[i], found);
    }
    c.check(ok, "batch2 GOT patch sink+real-run");
    claimByName()[0][claim.mangled] = g_claimFn[0];
    claimByName()[1][claim.mangled] = g_claimFn[1];
    for (const ClaimDef& e : g_extraClaims) {
        void* of = c.origFn(e.mangled);
        void* rf = c.revFn(e.mangled);
        bool good = of && rf &&
                    reinterpret_cast<uintptr_t>(of) == g_base[0] + e.addr;
        c.check(good, (std::string("batch2 klaim ekstra ") + e.mangled)
                          .c_str());
        if (!good) ok = false;
        claimByName()[0][e.mangled] = of;
        claimByName()[1][e.mangled] = rf;
    }
    g_extraClaims.clear();
    return ok;
}

// ------------------------------------------------ seed/invoke
void seedBase() {
    std::memset(g_this[g_side], 0, kThisSize);
    for (int i = 0; i < kNumObj; ++i)
        std::memset(g_obj[g_side][i], 0, kObjSize);
    std::memset(g_arena[g_side], 0, kArenaSize);
    g_allocs.clear();
    g_arenaUsed = 0;
    for (int i = 0; i < kNumGlobals; ++i) {
        if (!g_globals[i].active || kGlobals[i].mode != 0) continue;
        for (int s = 0; s < 2; ++s)
            if (g_globals[i].storage[s])
                std::memset(g_globals[i].storage[s], 0, kGlobals[i].size);
    }
    g_hashThis = 0x800;
    g_calls = 1;
    g_want.clear();
    g_absent.clear();
}
using ClaimFn = void* (*)(void*, void*, void*, void*, void*, void*,
                          void*, void*, float, float, float, float,
                          float, float, float, float);
void invokeClaim() {
    bool savedClaim = g_inClaim;
    bool savedRec = g_inRecorder;
    g_inClaim = true;
    g_inRecorder = false;
    void* r = reinterpret_cast<ClaimFn>(g_claimFn[g_side])(
        presetState().argPtr[0], presetState().argPtr[1], presetState().argPtr[2],
        presetState().argPtr[3], presetState().argPtr[4], presetState().argPtr[5],
        (void*)(intptr_t)presetState().argI[6], (void*)(intptr_t)presetState().argI[7],
        presetState().argF[0], presetState().argF[1], presetState().argF[2], presetState().argF[3],
        presetState().argF[4], presetState().argF[5], presetState().argF[6], presetState().argF[7]);
    g_inClaim = savedClaim;
    g_inRecorder = savedRec;
    g_inRecorder = true;
    // Komponen int hanya untuk return int (tag asing/NULL):
    // untuk return pointer ternormalisasi, low32 mentah
    // berbeda per sisi (alamat fabrikasi/DSO) dan bukan
    // perilaku klaim -- cluster ret=THIS+0/<low32> batch39.
    std::string tag = ptrTag(r);
    out("ret=" + tag + "/" +
        num(tag == "asing" || tag == "NULL"
                ? (long long)(int32_t)(intptr_t)r
                : 0));
    g_inRecorder = savedRec;
}
template <typename Fn>
void script(dt::Ctx& c, const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        presetState() = Preset{};
        std::memset(g_sinkCount, 0, sizeof g_sinkCount);
        std::memset(g_realCount, 0, sizeof g_realCount);
        g_inClaim = false;
        g_inRecorder = false;
        g_depth = 0;
        seedBase();
        fn(side);
        for (int call = 0; call < g_calls; ++call) invokeClaim();
        g_inRecorder = true;
        out("state=" + snap());
        g_inRecorder = false;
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
    for (const std::string& w : g_want)
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    for (const std::string& w : g_absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false,
                    (std::string(what) + " model absen dilanggar: " + w)
                        .c_str());
            return;
        }
    c.check(true, what);
}
void claimTag(const char* mangled, uintptr_t addr) {
    auto it = claimByName()[g_side].find(mangled);
    if (it != claimByName()[g_side].end())
        g_claimFn[g_side] = it->second;
    out(std::string("klaim:") + mangled + "@" + hex32((uint32_t)addr));
}
// Seed bersama vehicle-audio entity (THIS 0x310) + params OBJ0,
// vehicle OBJ1, transmission OBJ2, matrix OBJ3.
void seedVehicleAudio() {
    setVtable(-1);
    setP(-1, 0x08, 1);                    // m_pGameEntity
    setV(-1, 0x94, 0, 0);                 // VehicleAudioType
    setV(-1, 0x96, 1, 10);                // PlayerBank
    setV(-1, 0x98, 1, 11);                // DummyBank
    setV(-1, 0xB8, 0, 1);                 // m_bInitialised
    setF(-1, 0xEC, -6.0f);                // m_fEventVolume
    setV(-1, 0xF0, 1, 11);                // m_DummyEngineBank
    setV(-1, 0xF2, 1, 10);                // m_PlayerEngineBank
    setV(-1, 0xF4, 1, 3);                 // m_DummySlot
    setV(-1, 0x1CA, 1, -1);               // m_SurfaceSoundID
    setV(-1, 0x1D8, 1, -1);
    setV(-1, 0x1E8, 1, -1);
    setV(-1, 0x1F8, 1, -1);
    setF(-1, 0x2F0, -1.0f);
    setF(-1, 0x2F4, -100.0f);
    setF(-1, 0x2F8, -1.0f);
    // params OBJ0
    setV(0, 0x00, 3, 0);
    setV(0, 0x04, 3, 0);
    setF(0, 0x0C, 100.0f);
    setP(0, 0x10, 1);
    setP(0, 0x18, 2);
    setF(0, 0x24, 0.5f);
    setF(0, 0x2C, 0.5f);
    setF(0, 0x34, 0.5f);
    setP(0, 0x38, 0, 0x80);
    setF(0, 0x80, 0.5f);
    setV(0, 0x50, 1, 5);
    setP(0, 0x58, 0, 0x90);
    // vehicle OBJ1
    setVtable(1);
    setP(1, 0x18, 3);
    setF(1, 0x08, 10.0f); setF(1, 0x0C, 20.0f); setF(1, 0x10, 1.0f);
    setV(1, 0x32, 1, 411);
    setV(1, 0x5A, 0, 0);
    setV(1, 0xEA, 0, 10);
    setV(1, 0x568, 0, 0x10);
    setF(1, 0x75C, 0.5f);
    setV(1, 0x770, 2, 0x48);
    setF(1, 0x838, 0.5f);
    setV(1, 0xA08, 0, 2);
    setF(1, 0xA0C, 1.0f);
    setF(1, 0xA1C, 1.0f);
    setF(1, 0xA24, 0.5f);
    setF(1, 0xA68, 0.11f);
    setV(1, 0xB94, 0, 4);
    setF(1, 0xB98, 1.0f);
    setF(1, 0xBC8, 0.75f);
    setF(1, 0xC04, 0.17f);
    // matrix OBJ3 identity-ish
    setF(3, 0x00, 1.0f); setF(3, 0x14, 1.0f); setF(3, 0x28, 1.0f);
    setF(3, 0x30, 10.0f); setF(3, 0x34, 20.0f); setF(3, 0x38, 1.0f);
    // transmission OBJ2
    setV(2, 0x48, 0, '4');
    setF(2, 0x58, 1.0f);
    // globals
    setV(GB("timerMs"), 0, 4, 100000);
    setF(GB("timeStep"), 0, 1.0f);
    setF(GB("timeScale"), 0, 1.0f);
    setP(GB("eventVolumes"), 0, 4);
    for (int i = 0; i < 128; ++i) setV(4, i, 0, 200);
    argThis(0);
    argObj(1, 0);
}
void seedOALSource() {
    setVtable(-1);
    setV(-1, 0x08, 4, 2);       // refCount
    setV(-1, 0x0C, 4, 77);      // sourceId
    setV(-1, 0x10, 3, 3);       // type streaming
    setP(-1, 0x18, 0);          // oalBuffer OBJ0
    setArray(-1, 0x20, 4, 1, 5);
    setP(5, 0, 0);
    setF(-1, 0x34, 0.75f);
    setVtable(0);
    setV(0, 0x08, 4, 3);
    setV(0, 0x0C, 4, 1001);
    setV(0, 0x10, 4, 1002);
    setV(0, 0x14, 4, 4096);
    setArray(GB("activeSources"), 0, 4, 1, 6);
    setP(6, 0, -1);
    setV(GB("livingCount"), 0, 4, 10);
    argThis(0);
    argObj(1, 0);
}
} // namespace batch2_aw

using namespace batch2_aw;

DT_TEST(batch2, b2_mp3_d0, "_ZN16CAEMP3BankLoaderD0Ev") {
    Sides sides;
    if (!setup(c, sides, {"_ZN16CAEMP3BankLoaderD0Ev", 0x337BAC})) return;
    script(c, "mp3 d0 kosong", [](int) {
        claimTag("_ZN16CAEMP3BankLoaderD0Ev", 0x337BAC);
        setVtable(-1);
        setP(GB("loaderSem"), 0, 0);
        setP(GB("loaderThread"), 0, 1);
        setP(GB("loaderMutex"), 0, 2);
        setV(GB("soundInfoFile"), 0, 5, 12345);
        argThis(0);
        g_want = {"OS_SemaphorePost", "OS_ThreadWait", "_ZdlPv"};
    });
    script(c, "mp3 d0 array+mutasi", [](int) {
        claimTag("_ZN16CAEMP3BankLoaderD0Ev", 0x337BAC);
        setVtable(-1);
        setP(GB("loaderSem"), 0, 0);
        setP(GB("loaderThread"), 0, 1);
        setP(GB("loaderMutex"), 0, 2);
        // zipFiles/bankSlots OSArray di THIS (offset sesudah
        // CAEBankLoader 0x28; dua array pertama yang dibaca
        // dtor) -- seed keduanya di beberapa offset kandidat
        // tidak jujur, jadi hanya array di 0x28/0x38.
        setArray(-1, 0x28, 4, 2, 5);
        setP(5, 0, 7); setP(5, 8, 8);
        setArray(-1, 0x38, 4, 1, 6);
        setP(6, 0, 9);
        argThis(0);
        mutateAt("_Z16OS_SemaphorePostPv", {MP(GB("kill"), 0, 0, 0)});
        g_want = {"mutasi(", "ZIPFileD1"};
    });
    script(c, "mp3 d0 reentransi", [](int) {
        claimTag("_ZN16CAEMP3BankLoaderD0Ev", 0x337BAC);
        setVtable(-1);
        argThis(0);
        reenterAt("_Z14OS_ThreadSleepi");
        g_want = {"reentransi(", "reentransi-selesai"};
        g_absent = {"ZIPFileD1"};
    });
}

DT_TEST(batch2, b2_oalsource_d0, "_ZN9OALSourceD0Ev") {
    Sides sides;
    if (!setup(c, sides, {"_ZN9OALSourceD0Ev", 0x33A354})) return;
    script(c, "oalsource d0 streaming", [](int) {
        claimTag("_ZN9OALSourceD0Ev", 0x33A354);
        seedOALSource();
        presetState().processedSeq = {1};
        presetState().unqueueSeq = {1001};
        g_want = {"alSourcei", "OALBase7Release", "alDeleteSources",
                  "_ZdlPv"};
    });
    script(c, "oalsource d0 preloop+mutasi", [](int) {
        claimTag("_ZN9OALSourceD0Ev", 0x33A354);
        seedOALSource();
        setV(-1, 0x10, 3, 2);
        presetState().processedSeq = {2, 0};
        presetState().unqueueSeq = {1002, 9999};
        mutateAt("alDeleteSources", {MP(-1, 0x38, 3, 0x1014)});
        g_want = {"mutasi(", "alSourceUnqueueBuffers"};
        g_absent = {"alSourcei"};
    });
    script(c, "oalsource d0 nol+reentransi", [](int) {
        claimTag("_ZN9OALSourceD0Ev", 0x33A354);
        setVtable(-1);
        argThis(0);
        reenterAt("_ZdlPv");
        g_want = {"reentransi("};
        g_absent = {"alDeleteSources"};
    });
}

DT_TEST(batch2, b2_streaming_d0, "_ZN19CAEStreamingChannelD0Ev") {
    Sides sides;
    if (!setup(c, sides, {"_ZN19CAEStreamingChannelD0Ev", 0x485934}))
        return;
    script(c, "streaming d0 sumber+stream", [](int) {
        claimTag("_ZN19CAEStreamingChannelD0Ev", 0x485934);
        // Batch67: offset lama 0x30/0x38/0x40 salah --
        // oalSource CAEAudioChannel +0x08, m_pCurrentStream
        // +0x24048, m_pNextStream +0x24050 (AEStreaming-
        // Channel.h VALIDATE_OFFSET; 0x40 = m_pReadBuffer).
        // Batch66 log kedua sisi sama tetapi model "virt"
        // hilang karena delete stream tak pernah jalan.
        setVtable(-1);
        setVtable(0);                 // oalSource OBJ0
        setV(0, 0x08, 4, 2);          // refCount
        setV(0, 0x0C, 4, 77);         // sourceId
        setV(0, 0x10, 3, 3);          // type streaming
        setV(0, 0x38, 3, 0x1012);     // curState AL_PLAYING
        setP(-1, 0x08, 0);            // oalSource
        setF(-1, 0x20, -6.0f);        // m_fVol
        setV(-1, 0x26, 1, 0);         // m_channelID
        setV(-1, 0x28, 3, 44100);     // m_frequency
        setV(-1, 0x2C, 3, 44100);     // m_originalFrequency
        setP(-1, 0x24048, 7);         // m_pCurrentStream
        setP(-1, 0x24050, 8);         // m_pNextStream
        setV(-1, 0x24058, 3, -3);     // m_trackStatus
        setVtable(7); setVtable(8);
        g_hashThis = 0x24090;
        presetState().virtPtr = {-1};
        argThis(0);
        g_want = {"RequestFade", "OALBase7Release", "virt",
                  "CAEAudioChannelD2", "_ZdlPv"};
    });
    script(c, "streaming d0 kosong+mutasi", [](int) {
        claimTag("_ZN19CAEStreamingChannelD0Ev", 0x485934);
        setVtable(-1);
        argThis(0);
        mutateAt("_ZdlPv", {MP(-1, 0x50, 3, -5)});
        g_want = {"mutasi("};
        g_absent = {"OALBase7Release"};
    });
}

DT_TEST(batch2, b2_static_d0, "_ZN16CAEStaticChannelD0Ev") {
    Sides sides;
    if (!setup(c, sides, {"_ZN16CAEStaticChannelD0Ev", 0x484FC0}))
        return;
    script(c, "static d0 sumber", [](int) {
        claimTag("_ZN16CAEStaticChannelD0Ev", 0x484FC0);
        setVtable(-1);
        seedOALSource();
        setP(-1, 0x30, 0);
        argThis(0);
        g_want = {"OALBase7Release", "CAEAudioChannelD2", "_ZdlPv"};
    });
    script(c, "static d0 kosong+reentransi", [](int) {
        claimTag("_ZN16CAEStaticChannelD0Ev", 0x484FC0);
        setVtable(-1);
        argThis(0);
        reenterAt("_ZdlPv");
        g_want = {"reentransi("};
        g_absent = {"OALBase7Release"};
    });
}

DT_TEST(batch2, b2_oalbuffer_d0, "_ZN9OALBufferD0Ev") {
    Sides sides;
    if (!setup(c, sides, {"_ZN9OALBufferD0Ev", 0x33A06C})) return;
    script(c, "oalbuffer d0 preloop", [](int) {
        claimTag("_ZN9OALBufferD0Ev", 0x33A06C);
        setVtable(-1);
        setV(-1, 0x08, 4, 1);
        setV(-1, 0x0C, 4, 1001);
        setV(-1, 0x10, 4, 1002);
        setV(-1, 0x14, 4, 4096);
        setV(GB("livingCount"), 0, 4, 10);
        argThis(0);
        g_want = {"alDeleteBuffers", "bufferId=1001", "bufferId=1002",
                  "_ZdlPv"};
    });
    script(c, "oalbuffer d0 tanpa preloop+mutasi", [](int) {
        claimTag("_ZN9OALBufferD0Ev", 0x33A06C);
        setVtable(-1);
        setV(-1, 0x0C, 4, 1001);
        setV(GB("livingCount"), 0, 4, 10);
        argThis(0);
        mutateAt("alDeleteBuffers", {MP(-1, 0x14, 4, 0)});
        g_want = {"mutasi("};
        g_absent = {"bufferId=1002"};
    });
}

DT_TEST(batch2, b2_oal_queue_play, "_ZN9OALSource11QueueBufferEP9OALBuffer",
        "_ZN9OALSource4PlayEv") {
    g_extraClaims = {{"_ZN9OALSource4PlayEv", 0x33A750}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN9OALSource11QueueBufferEP9OALBuffer", 0x33A65C}))
        return;
    script(c, "queue buffer obtain+unqueue asli", [](int) {
        claimTag("_ZN9OALSource11QueueBufferEP9OALBuffer", 0x33A65C);
        seedOALSource();
        setV(-1, 0x0C, 4, 0);
        presetState().processedSeq = {1};
        presetState().unqueueSeq = {1001};
        g_want = {"alGenSources", "alSourceQueueBuffers", "malloc"};
    });
    script(c, "queue buffer mutasi", [](int) {
        claimTag("_ZN9OALSource11QueueBufferEP9OALBuffer", 0x33A65C);
        seedOALSource();
        presetState().processedSeq = {0};
        mutateAt("alSourceQueueBuffers", {MP(0, 0x08, 4, 9)});
        g_want = {"mutasi("};
    });
    // Play: fn klaim kedua dipanggil literal lewat argPtr fn.
    script(c, "play preloop", [](int) {
        claimTag("_ZN9OALSource4PlayEv", 0x33A750);
        seedOALSource();
        setV(-1, 0x10, 3, 2);
        presetState().processedSeq = {1};
        presetState().unqueueSeq = {1002};
        g_want = {"alSourceQueueBuffers", "alSourcePlay"};
    });
    script(c, "play statis+reentransi", [](int) {
        claimTag("_ZN9OALSource4PlayEv", 0x33A750);
        seedOALSource();
        setV(-1, 0x10, 3, 1);
        reenterAt("alSourcePlay");
        g_want = {"reentransi(", "alSourcePlay"};
        g_absent = {"alSourceQueueBuffers"};
    });
}

DT_TEST(batch2, b2_demand_bank, "_ZN21CAEVehicleAudioEntity14DemandBankSlotEs") {
    Sides sides;
    if (!setup(c, sides,
               {"_ZN21CAEVehicleAudioEntity14DemandBankSlotEs", 0x489154}))
        return;
    auto seed = [](int16_t slot, int16_t bank) {
        seedVehicleAudio();
        // s_DummyEngineSlots[10]: {int16 BankId, int16
        // NumberOfUsers} stride 4 (GB bankSlots/bankSlot
        // lama tak terdefinisi -> OOB, lihat basePtr).
        for (int i = 0; i < 10; ++i) {
            setV(GB("dummySlots"), i * 4, 1, 100 + i);
            setV(GB("dummySlots"), i * 4 + 2, 1, 0);
        }
        setV(GB("nextDummy"), 0, 1, 0);
        setV(-1, 0xF4, 1, slot);
        // Batch45: DemandBankSlot is static in the
        // original (bank in w0, no this; disasm
        // 0x489154 mov w19,w0). Passing this first made
        // orig read bank=low32(this).
        argVal(0, bank);
    };
    script(c, "demand slot cocok", [=](int) {
        claimTag("_ZN21CAEVehicleAudioEntity14DemandBankSlotEs", 0x489154);
        seed(3, 11);
        setV(GB("dummySlots"), 3 * 4, 1, 11);
        setV(GB("dummySlots"), 3 * 4 + 2, 1, 2);
        g_want = {"ret="};
        g_absent = {"LoadSoundBank"};
    });
    script(c, "demand request asli+mutasi", [=](int) {
        claimTag("_ZN21CAEVehicleAudioEntity14DemandBankSlotEs", 0x489154);
        seed(-1, 11);
        mutateAt("_ZN16CAEAudioHardware13LoadSoundBankEts",
                 {MP(-1, 0xF4, 1, 2)});
        g_want = {"LoadSoundBank", "CancelSoundsInBankSlot", "mutasi("};
    });
    script(c, "demand bank beda+reentransi", [=](int) {
        claimTag("_ZN21CAEVehicleAudioEntity14DemandBankSlotEs", 0x489154);
        seed(3, 12);
        reenterAt("_ZN16CAEAudioHardware13LoadSoundBankEts");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_speech_conv,
        "_ZN23CAEPedSpeechAudioEntity22ReleasePedConversationEv",
        "_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_",
        "_ZN23CAEPedSpeechAudioEntity16GetCurrentCJMoodEv") {
    g_extraClaims = {
        {"_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_",
         0x477614},
        {"_ZN23CAEPedSpeechAudioEntity16GetCurrentCJMoodEv", 0x4780D4}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN23CAEPedSpeechAudioEntity22ReleasePedConversationEv",
                0x477AB0}))
        return;
    auto seedSlots = [](bool inUse) {
        setVtable(-1);
        // s_PedSpeechSlots[6] stride 0x28: m_InUse int32
        // +0, m_pAudioEntity +8. Release butuh
        // s_bPedConversationHappening + slot1/2 >= 0.
        setV(GB("slots"), 0, 3, inUse ? 1 : 0);
        setP(GB("slots"), 8, 0);
        setV(GB("pedConv"), 0, 0, 1);
        setV(GB("convSlot1"), 0, 1, 0);
        setV(GB("convSlot2"), 0, 1, 1);
        setV(GB("slots"), 0x28, 3, 0);
        setP(GB("slots"), 0x28 + 8, 0);
        setVtable(0);
        setV(0, 0x08, 3, 1);
        setV(GB("timerMs"), 0, 4, 100000);
        argThis(0);
    };
    script(c, "release slot aktif", [=](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity22ReleasePedConversationEv",
                 0x477AB0);
        seedSlots(true);
        g_want = {"ret="};
    });
    script(c, "release kosong+mutasi", [=](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity22ReleasePedConversationEv",
                 0x477AB0);
        seedSlots(false);
        mutateAt("_ZN23CAEPedSpeechAudioEntity17StopCurrentSpeechEv",
                 {MP(-1, 0x08, 3, 7)});
        g_want = {"mutasi("};
    });
    script(c, "request reserve+setup asli", [=](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_",
                 0x477614);
        seedSlots(false);
        // RequestPedConversation static (x0=ped1, x1=ped2;
        // batch43): argThis lama menggeser ped, dan
        // s_bPedConversationHappening=1 dari seedSlots
        // memblokir reserve. Voice 0x3FC wajib beda.
        setV(GB("pedConv"), 0, 0, 0);
        setVtable(1); setVtable(2);
        setV(1, 0x32, 1, 7);
        setV(2, 0x32, 1, 7);
        setV(1, 0x3FC, 1, 1);
        setV(2, 0x3FC, 1, 2);
        setF(1, 0x08, 0.0f); setF(2, 0x08, 1.0f);
        P("_Z13FindPlayerPedi", {3});
        setVtable(3);
        argObj(0, 1); argObj(1, 2);
        g_want = {"ret="};
    });
    script(c, "request reentransi", [=](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_",
                 0x477614);
        seedSlots(false);
        setV(GB("pedConv"), 0, 0, 0);
        setVtable(1); setVtable(2);
        setV(1, 0x3FC, 1, 1);
        setV(2, 0x3FC, 1, 2);
        setF(1, 0x08, 0.0f); setF(2, 0x08, 1.0f);
        argObj(0, 1); argObj(1, 2);
        reenterAt("_ZN4CPed22CanPedHoldConversationEv");
        g_want = {"reentransi("};
    });
    auto seedMood = [](int groupID, const char* mission) {
        setVtable(-1);
        P("_Z13FindPlayerPedi", {0});
        setVtable(0);
        setP(0, 0x540, 1);
        setV(1, 0x4C, 3, groupID);
        setV(0, 0x18, 3, 0);
        setV(GB("timerMs"), 0, 4, 100000);
        setV(GB("lastMission"), 0, 4, 1000);
        presetState().mission = mission;
        argThis(0);
    };
    script(c, "mood gang dressed", [=](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity16GetCurrentCJMoodEv",
                 0x4780D4);
        seedMood(0, "INTRO1");
        presetState().statMap = {{66, 1.0f}, {14, 0.0f}, {21, 0.0f}, {23, 0.0f}};
        presetState().retSeq[sinkId("_ZN8CPedStat16IsCJDressedInForGangSpeechEv")] =
            {1};
        g_want = {"GetStatValue", "ret="};
    });
    script(c, "mood grup+mutasi", [=](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity16GetCurrentCJMoodEv",
                 0x4780D4);
        seedMood(2, "SWEET1A");
        presetState().statMap = {{66, 0.0f}, {14, 1.0f}, {21, 1.0f}, {23, 1.0f}};
        mutateAt("_ZN6CStats12GetStatValueEt", {MP(0, 0x18, 3, 3)});
        g_want = {"mutasi("};
    });
    script(c, "mood override+reentransi", [=](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity16GetCurrentCJMoodEv",
                 0x4780D4);
        seedMood(-1, "");
        // moodOverride = s_nCJMoodOverrideTime (uint32);
        // > timerMs 100000 agar override aktif.
        setV(GB("moodOverride"), 0, 4, 200000);
        reenterAt("_ZN6CStats12GetStatValueEt");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_radio_choose,
        "_ZN20CAERadioTrackManager19ChooseDJBanterIndexEa",
        "_ZN20CAERadioTrackManager22ChooseTracksForStationEa") {
    g_extraClaims = {
        {"_ZN20CAERadioTrackManager22ChooseTracksForStationEa", 0x47E638}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN20CAERadioTrackManager19ChooseDJBanterIndexEa",
                0x47FCBC}))
        return;
    auto seedRadio = [](int8_t station) {
        setVtable(-1);
        // Pending 3 -> id=-1 -> jalur generik
        // ChooseDJBanterIndexFromList(GN) ->
        // GetRandomNumberInRange sink (bukan rand;
        // GB radioStation/djBanter lama tak terdefinisi).
        setV(GB("djPending"), 0, 0, 3);
        setV(GB("djIndex"), 0, 0, 0);
        setV(GB("currArea"), 0, 3, 0);
        setV(GB("clockHours"), 0, 0, 12);
        setV(GB("timerMs"), 0, 4, 100000);
        for (int i = 0; i < 15; ++i)
            setV(GB("djHistory"), (station * 15 + i) * 4, 3, -100 - i);
        argThis(0);
        argVal(1, station);
    };
    script(c, "banter stasiun musik", [=](int) {
        claimTag("_ZN20CAERadioTrackManager19ChooseDJBanterIndexEa",
                 0x47FCBC);
        seedRadio(3);
        g_want = {"GetRandomNumberInRange", "ret="};
    });
    script(c, "banter talk+mutasi", [=](int) {
        claimTag("_ZN20CAERadioTrackManager19ChooseDJBanterIndexEa",
                 0x47FCBC);
        seedRadio(11);
        mutateAt("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
                 {MP(GB("djPending"), 0, 0, 0)});
        g_want = {"mutasi("};
    });
    script(c, "tracks stasiun musik asli", [=](int) {
        claimTag("_ZN20CAERadioTrackManager22ChooseTracksForStationEa",
                 0x47E638);
        seedRadio(3);
        setV(-1, 0x00, 3, 0);
        g_want = {"ret="};
    });
    script(c, "tracks talk+reentransi", [=](int) {
        claimTag("_ZN20CAERadioTrackManager22ChooseTracksForStationEa",
                 0x47E638);
        seedRadio(11);
        reenterAt("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_veh_term_wreck_init,
        "_ZN21CAEVehicleAudioEntity9TerminateEv",
        "_ZN21CAEVehicleAudioEntity18JustWreckedVehicleEv",
        "_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity") {
    g_extraClaims = {
        {"_ZN21CAEVehicleAudioEntity18JustWreckedVehicleEv", 0x489E2C},
        {"_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity", 0x48928C}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN21CAEVehicleAudioEntity9TerminateEv", 0x4895DC}))
        return;
    script(c, "terminate sound penuh", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity9TerminateEv", 0x4895DC);
        seedVehicleAudio();
        for (int i = 0; i < 8; ++i)
            setP(-1, 0xF8 + i * 0x10 + 8, 5);
        setVtable(5);
        setP(-1, 0x1D0, 5); setP(-1, 0x1E0, 5); setP(-1, 0x1F0, 5);
        setP(-1, 0x200, 5); setP(-1, 0x210, 5); setP(-1, 0x218, 5);
        setP(-1, 0x220, 5); setP(-1, 0x228, 5);
        setP(-1, 0x10, 5);
        g_want = {"StopSoundAndForget"};
    });
    script(c, "terminate kosong+mutasi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity9TerminateEv", 0x4895DC);
        seedVehicleAudio();
        mutateAt("_ZN21CAEVehicleAudioEntity20StoppedUsingBankSlotEs",
                 {MP(-1, 0xB8, 0, 0)});
        g_want = {"mutasi("};
        g_absent = {"StopSoundAndForget"};
    });
    script(c, "just wrecked", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity18JustWreckedVehicleEv",
                 0x489E2C);
        seedVehicleAudio();
        setV(1, 0xEA, 0, 10);
        g_want = {"RequestNewSound"};
    });
    script(c, "just wrecked reentransi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity18JustWreckedVehicleEv",
                 0x489E2C);
        seedVehicleAudio();
        setV(1, 0xEA, 0, 11);
        reenterAt("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
        g_want = {"reentransi("};
    });
    script(c, "initialise kendaraan", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity",
                 0x48928C);
        seedVehicleAudio();
        setV(1, 0x32, 1, 411);
        // vehSettings .rodata (0x74C928) tidak boleh ditulis
        // dan indeksnya model-400=11, bukan 411 (batch36:
        // tulisan lama ke 411*0x24 = crash RO + di luar
        // tabel 231 entri). Entri asli 11 kedua sisi sama.
        argThis(0); argObj(1, 1);
        g_want = {"ret="};
    });
    script(c, "initialise null+mutasi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity",
                 0x48928C);
        seedVehicleAudio();
        argThis(0);
        presetState().argPtr[1] = nullptr;
        mutateAt("_ZN21CAEVehicleAudioEntity9TerminateEv",
                 {MP(-1, 0xB9, 0, 1)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch2, b2_veh_road_skid,
        "_ZN21CAEVehicleAudioEntity23ProcessVehicleRoadNoiseER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity22ProcessVehicleSkiddingER14cVehicleParams") {
    g_extraClaims = {
        {"_ZN21CAEVehicleAudioEntity22ProcessVehicleSkiddingER14cVehicleParams",
         0x48C730}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN21CAEVehicleAudioEntity23ProcessVehicleRoadNoiseER14cVehicleParams",
                0x48C4CC}))
        return;
    script(c, "road noise jalan", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity23ProcessVehicleRoadNoiseER14cVehicleParams",
                 0x48C4CC);
        seedVehicleAudio();
        setV(0, 0x28, 0, 200);
        setV(1, 0x5A, 0, 0);
        g_want = {"RequestNewSound"};
    });
    script(c, "road noise berhenti+mutasi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity23ProcessVehicleRoadNoiseER14cVehicleParams",
                 0x48C4CC);
        seedVehicleAudio();
        setF(0, 0x24, 0.0f);
        setF(0, 0x2C, 0.0f);
        setV(-1, 0x1D8, 1, 3);
        setP(-1, 0x1E0, 5);
        setVtable(5);
        mutateAt("_ZN8CAESound9StopSoundEv",
                 {MP(-1, 0x1D8, 1, -1)});
        g_want = {"mutasi("};
        g_absent = {"RequestNewSound"};
    });
    // Batch67: seed lama (NumGears/params+0x90) tak menyentuh
    // roda sama sekali -- wheelState kendaraan +0xB9C nol
    // semua, skidValue 0, PlaySkidSound(-1) no-op, dan
    // ProcessVehicleSkidding/PlaySkidSound memang tidak
    // memanggil IsSoundBankLoaded (model lama mustahil).
    // Seed nyata: 4 roda state 2 (WS_SKIDDING), wheelSpeed
    // +0xA10 = 1,0; rearSkiddingOnly (vehicle+0xBA0/0xBA8
    // nol != 2) melewati roda depan, dua roda belakang
    // drive '4' menyumbang 0,375+0,375 (fSpeed 0,5).
    auto seedSkid = []() {
        seedVehicleAudio();
        for (int i = 0; i < 4; ++i) {
            setV(1, 0xB9C + i * 4, 3, 2);
            setF(1, 0xA10 + i * 4, 1.0f);
        }
    };
    script(c, "skidding roda", [&](int) {
        claimTag("_ZN21CAEVehicleAudioEntity22ProcessVehicleSkiddingER14cVehicleParams",
                 0x48C730);
        seedSkid();
        g_want = {"AudioLog10", "PlayTwinLoopSound"};
    });
    script(c, "skidding reentransi twinloop", [&](int) {
        claimTag("_ZN21CAEVehicleAudioEntity22ProcessVehicleSkiddingER14cVehicleParams",
                 0x48C730);
        seedSkid();
        // Reentransi di sink PLT di dalam PlaySkidSound,
        // bukan nama real-run PlaySkidSound: orig memanggil
        // callee itu direct-bl (tanpa slot GOT di
        // libGTASA.so, TERAMATI relokasi batch66), jadi
        // mutasi/reentransi nama real-run hanya terpicu di
        // sisi rev lewat realStub -- log tak pernah simetris.
        // Klaim ulang saat PlayTwinLoopSound: m_SurfaceSoundID
        // sudah = soundType, jadi PlaySkidSound kedua masuk
        // cabang UpdateTwinLoopSound.
        reenterAt("_ZN22CAETwinLoopSoundEntity17PlayTwinLoopSoundE7CVectorfffft");
        g_want = {"reentransi(", "UpdateTwinLoopSound"};
    });
}

DT_TEST(batch2, b2_veh_bicycle_boat,
        "_ZN21CAEVehicleAudioEntity20ProcessPlayerBicycleER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity17ProcessBoatEngineER14cVehicleParams") {
    g_extraClaims = {
        {"_ZN21CAEVehicleAudioEntity17ProcessBoatEngineER14cVehicleParams",
         0x48B914}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN21CAEVehicleAudioEntity20ProcessPlayerBicycleER14cVehicleParams",
                0x48ED1C}))
        return;
    script(c, "bicycle kayuh", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity20ProcessPlayerBicycleER14cVehicleParams",
                 0x48ED1C);
        seedVehicleAudio();
        setV(-1, 0xB9, 0, 1);
        setF(0, 0x24, 0.2f);
        setV(0, 0x28, 0, 200);
        g_want = {"IsSoundBankLoaded"};
    });
    script(c, "bicycle diam+mutasi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity20ProcessPlayerBicycleER14cVehicleParams",
                 0x48ED1C);
        seedVehicleAudio();
        setF(0, 0x24, 0.0f);
        setF(0, 0x2C, 0.0f);
        mutateAt("_ZN21CAEVehicleAudioEntity16PlayBicycleSoundEsssff",
                 {MP(-1, 0xB9, 0, 1)});
        g_want = {"mutasi("};
    });
    script(c, "boat engine", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessBoatEngineER14cVehicleParams",
                 0x48B914);
        seedVehicleAudio();
        setV(-1, 0x94, 0, 3);
        setF(0, 0x24, 0.3f);
        g_want = {"IsSoundBankLoaded"};
    });
    script(c, "boat wrecked+reentransi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessBoatEngineER14cVehicleParams",
                 0x48B914);
        seedVehicleAudio();
        setV(-1, 0xBC, 0, 1);
        reenterAt("_ZN21CAEVehicleAudioEntity15UpdateBoatSoundEsssff");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_veh_dummy,
        "_ZN21CAEVehicleAudioEntity23ProcessDummyTrainEngineER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity22ProcessDummyHovercraftER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity19ProcessDummyRCPlaneER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity18ProcessDummyRCHeliER14cVehicleParams") {
    g_extraClaims = {
        {"_ZN21CAEVehicleAudioEntity22ProcessDummyHovercraftER14cVehicleParams",
         0x4966F8},
        {"_ZN21CAEVehicleAudioEntity19ProcessDummyRCPlaneER14cVehicleParams",
         0x49639C},
        {"_ZN21CAEVehicleAudioEntity18ProcessDummyRCHeliER14cVehicleParams",
         0x495E28}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN21CAEVehicleAudioEntity23ProcessDummyTrainEngineER14cVehicleParams",
                0x48BFCC}))
        return;
    script(c, "dummy train", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity23ProcessDummyTrainEngineER14cVehicleParams",
                 0x48BFCC);
        seedVehicleAudio();
        setF(0, 0x24, 0.4f);
        g_want = {"IsSoundBankLoaded"};
    });
    script(c, "dummy hovercraft", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity22ProcessDummyHovercraftER14cVehicleParams",
                 0x4966F8);
        seedVehicleAudio();
        setF(0, 0x24, 0.4f);
        g_want = {"IsSoundBankLoaded"};
    });
    script(c, "dummy rc plane", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity19ProcessDummyRCPlaneER14cVehicleParams",
                 0x49639C);
        seedVehicleAudio();
        setF(0, 0x24, 0.4f);
        mutateAt("_ZN21CAEVehicleAudioEntity17PlayAircraftSoundEsssff",
                 {MP(-1, 0x2F4, 4, 0)});
        g_want = {"mutasi("};
    });
    script(c, "dummy rc heli+reentransi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity18ProcessDummyRCHeliER14cVehicleParams",
                 0x495E28);
        seedVehicleAudio();
        setF(0, 0x24, 0.4f);
        reenterAt("_ZN21CAEVehicleAudioEntity17PlayAircraftSoundEsssff");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_veh_train_brakes,
        "_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainBrakesER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides,
               {"_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainBrakesER14cVehicleParams",
                0x48C284}))
        return;
    script(c, "train brakes", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainBrakesER14cVehicleParams",
                 0x48C284);
        seedVehicleAudio();
        setF(0, 0x24, 0.4f);
        setV(0, 0x2A, 0, 200);
        g_want = {"IsSoundBankLoaded"};
    });
    script(c, "train brakes lepas+mutasi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainBrakesER14cVehicleParams",
                 0x48C284);
        seedVehicleAudio();
        setF(0, 0x24, 0.0f);
        mutateAt("_ZN21CAEVehicleAudioEntity19PlayTrainBrakeSoundEsff",
                 {MP(0, 0x2A, 0, 200)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch2, b2_prepare_stream,
        "_ZN19CAEStreamingChannel13PrepareStreamEP19CAEStreamingDecoderab") {
    Sides sides;
    if (!setup(c, sides,
               {"_ZN19CAEStreamingChannel13PrepareStreamEP19CAEStreamingDecoderab",
                0x485C10}))
        return;
    auto seed = [](int8_t kind, bool loop) {
        setVtable(-1);
        setP(-1, 0x08, 0); // oalSource (bukan 0x30)
        setVtable(0);
        setV(0, 0x08, 4, 2);
        setV(0, 0x0C, 4, 77);
        setV(0, 0x10, 3, 3);
        setVtable(1);
        setP(1, 0x08, 2); // decoder->m_pStream
        setV(2, 0x24, 4, 0x10000); // m_size
        setV(GB("livingCount"), 0, 4, 10);
        argThis(0); argObj(1, 1);
        argVal(2, kind);
        argVal(3, loop ? 1 : 0);
    };
    script(c, "prepare stream loop", [=](int) {
        claimTag("_ZN19CAEStreamingChannel13PrepareStreamEP19CAEStreamingDecoderab",
                 0x485C10);
        seed(0, true);
        presetState().virtRet = {44100};
        g_want = {"virt", "OALBufferC1", "alSourceQueueBuffers"};
    });
    script(c, "prepare stream sekali+mutasi", [=](int) {
        claimTag("_ZN19CAEStreamingChannel13PrepareStreamEP19CAEStreamingDecoderab",
                 0x485C10);
        seed(1, false);
        presetState().virtRet = {22050};
        mutateAt("_ZN9OALSource11QueueBufferEP9OALBuffer",
                 {MP(-1, 0x48, 3, 1)});
        g_want = {"mutasi("};
    });
    script(c, "prepare decoder null+reentransi", [=](int) {
        claimTag("_ZN19CAEStreamingChannel13PrepareStreamEP19CAEStreamingDecoderab",
                 0x485C10);
        seed(0, false);
        presetState().argPtr[1] = nullptr;
        reenterAt("_ZN9OALSource11QueueBufferEP9OALBuffer");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_object_dtor_ctor, "_ZN7CObjectD0Ev", "_ZN7CObjectD1Ev",
        "_ZN7CObjectD2Ev", "_ZN7CObjectC1Eib", "_ZN7CObjectC2Eib",
        "_ZN7CObject4InitEv") {
    g_extraClaims = {{"_ZN7CObjectD1Ev", 0x53BDA0},
                     {"_ZN7CObjectD2Ev", 0x53BDA0},
                     {"_ZN7CObjectC1Eib", 0x53BC64},
                     {"_ZN7CObjectC2Eib", 0x53BC64},
                     {"_ZN7CObject4InitEv", 0x53B868}};
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObjectD0Ev", 0x53C014})) return;
    auto seedObj = [](int model) {
        setVtable(-1);
        setV(-1, 0x32, 1, model);
        setP(-1, 0x18, 3);
        setF(3, 0x30, 10.0f); setF(3, 0x34, 20.0f); setF(3, 0x38, 1.0f);
        setF(3, 0x00, 1.0f); setF(3, 0x14, 1.0f); setF(3, 0x28, 1.0f);
        setP(GB("objectPool"), 0, 4);
        setV(GB("timerMs"), 0, 4, 100000);
        argThis(0);
    };
    script(c, "object d0", [=](int) {
        claimTag("_ZN7CObjectD0Ev", 0x53C014);
        seedObj(100);
        g_want = {"ClearBlipForEntity", "_ZdlPv"};
    });
    script(c, "object d1", [=](int) {
        claimTag("_ZN7CObjectD1Ev", 0x53BDA0);
        seedObj(100);
        mutateAt("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei",
                 {MP(-1, 0x1A4, 3, 1)});
        g_want = {"mutasi("};
    });
    script(c, "object d2 alias", [=](int) {
        claimTag("_ZN7CObjectD2Ev", 0x53BDA0);
        seedObj(0);
        g_want = {"ret="};
    });
    script(c, "object c1 init asli", [=](int) {
        claimTag("_ZN7CObjectC1Eib", 0x53BC64);
        seedObj(0);
        argVal(1, 100);
        argVal(2, 1);
        g_want = {"virt", "ret="};
    });
    script(c, "object c2 alias+mutasi", [=](int) {
        claimTag("_ZN7CObjectC2Eib", 0x53BC64);
        seedObj(0);
        argVal(1, 100);
        argVal(2, 0);
        mutateAt("_ZN7CObject4InitEv", {MP(-1, 0x1A0, 0, 2)});
        g_want = {"mutasi("};
    });
    script(c, "object init langsung+reentransi", [=](int) {
        claimTag("_ZN7CObject4InitEv", 0x53B868);
        seedObj(100);
        reenterAt("_ZN7CObject4InitEv");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_object_behaviour,
        "_ZN7CObject19ProcessControlLogicEv",
        "_ZN7CObject23ProcessSamSiteBehaviourEv",
        "_ZN7CObject29ProcessTrainCrossingBehaviourEv",
        "_ZN7CObject9PreRenderEv") {
    g_extraClaims = {
        {"_ZN7CObject23ProcessSamSiteBehaviourEv", 0x53D640},
        {"_ZN7CObject29ProcessTrainCrossingBehaviourEv", 0x53D998},
        {"_ZN7CObject9PreRenderEv", 0x53DE48}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN7CObject19ProcessControlLogicEv", 0x53D434}))
        return;
    auto seedObj = [](int model) {
        setVtable(-1);
        setV(-1, 0x32, 1, model);
        setP(-1, 0x18, 3);
        setF(3, 0x00, 1.0f); setF(3, 0x14, 1.0f); setF(3, 0x28, 1.0f);
        setF(3, 0x30, 10.0f); setF(3, 0x34, 20.0f); setF(3, 0x38, 1.0f);
        P("_Z13FindPlayerPedi", {0});
        setVtable(0);
        setP(0, 0x18, 4);
        setF(4, 0x30, 11.0f); setF(4, 0x34, 20.0f); setF(4, 0x38, 1.0f);
        setV(GB("timerMs"), 0, 4, 100000);
        setF(GB("timeStep"), 0, 1.0f);
        argThis(0);
    };
    script(c, "control logic sam", [=](int) {
        claimTag("_ZN7CObject19ProcessControlLogicEv", 0x53D434);
        seedObj(388);
        setV(GB("miSamSite"), 0, 2, 388);
        setV(GB("miSamSite2"), 0, 2, 389);
        g_want = {"ret="};
    });
    script(c, "control logic biasa+mutasi", [=](int) {
        claimTag("_ZN7CObject19ProcessControlLogicEv", 0x53D434);
        seedObj(100);
        mutateAt("_ZN7CObject12DoBurnEffectEv", {MP(-1, 0x1A4, 3, 2)});
        g_want = {"mutasi("};
    });
    script(c, "sam site", [=](int) {
        claimTag("_ZN7CObject23ProcessSamSiteBehaviourEv", 0x53D640);
        seedObj(388);
        g_want = {"ret="};
    });
    script(c, "train crossing", [=](int) {
        claimTag("_ZN7CObject29ProcessTrainCrossingBehaviourEv", 0x53D998);
        seedObj(100);
        mutateAt("_ZN7CObject12DoBurnEffectEv", {MP(-1, 0x1A4, 3, 4)});
        g_want = {"mutasi("};
    });
    script(c, "pre render+reentransi", [=](int) {
        claimTag("_ZN7CObject9PreRenderEv", 0x53DE48);
        seedObj(100);
        reenterAt("_ZN7CObject9PreRenderEv");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_object_fire,
        "_ZN7CObject16ObjectFireDamageEfP7CEntity") {
    Sides sides;
    if (!setup(c, sides,
               {"_ZN7CObject16ObjectFireDamageEfP7CEntity", 0x53EC34}))
        return;
    auto seed = [](float health) {
        setVtable(-1);
        setV(-1, 0x32, 1, 100);
        setP(-1, 0x18, 3);
        setF(3, 0x30, 10.0f); setF(3, 0x34, 20.0f); setF(3, 0x38, 1.0f);
        setF(-1, 0x1B8, health);
        setVtable(0);
        argThis(0);
        presetState().argF[0] = 5.0f;
        argObj(1, 0);
    };
    script(c, "fire damage", [=](int) {
        claimTag("_ZN7CObject16ObjectFireDamageEfP7CEntity", 0x53EC34);
        seed(100.0f);
        g_want = {"ret="};
    });
    script(c, "fire damage hancur+mutasi", [=](int) {
        claimTag("_ZN7CObject16ObjectFireDamageEfP7CEntity", 0x53EC34);
        seed(1.0f);
        mutateAt("_ZN7CObject12DoBurnEffectEv", {MP(-1, 0x1A4, 3, 8)});
        g_want = {"mutasi("};
    });
    script(c, "fire damage nol+reentransi", [=](int) {
        claimTag("_ZN7CObject16ObjectFireDamageEfP7CEntity", 0x53EC34);
        seed(100.0f);
        presetState().argF[0] = 0.0f;
        presetState().argPtr[1] = nullptr;
        reenterAt("_ZN7CObject12DoBurnEffectEv");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_vehicle_d0, "_ZN5CHeliD0Ev", "_ZN6CPlaneD0Ev",
        "_ZN8CVehicleD0Ev") {
    g_extraClaims = {{"_ZN6CPlaneD0Ev", 0x699394},
                     {"_ZN8CVehicleD0Ev", 0x6A5730}};
    Sides sides;
    if (!setup(c, sides, {"_ZN5CHeliD0Ev", 0x693954})) return;
    auto seedVeh = [](int model) {
        setVtable(-1);
        setV(-1, 0x32, 1, model);
        setP(-1, 0x18, 3);
        setF(3, 0x30, 10.0f); setF(3, 0x34, 20.0f); setF(3, 0x38, 1.0f);
        setV(GB("ambulances"), 0, 4, 2);
        setV(GB("fireTrucks"), 0, 4, 1);
        argThis(0);
    };
    script(c, "heli d0", [=](int) {
        claimTag("_ZN5CHeliD0Ev", 0x693954);
        seedVeh(487);
        g_want = {"DestroyFxSystem", "Terminate", "_ZdlPv"};
    });
    script(c, "plane d0+mutasi", [=](int) {
        claimTag("_ZN6CPlaneD0Ev", 0x699394);
        seedVeh(520);
        mutateAt("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c",
                 {MP(-1, 0xEA, 0, 10)});
        g_want = {"mutasi("};
    });
    script(c, "vehicle d0", [=](int) {
        claimTag("_ZN8CVehicleD0Ev", 0x6A5730);
        seedVeh(411);
        g_want = {"DeleteRwObject", "ClearBlipForEntity", "_ZdlPv"};
    });
    script(c, "vehicle d0 reentransi", [=](int) {
        claimTag("_ZN8CVehicleD0Ev", 0x6A5730);
        seedVeh(411);
        reenterAt("_ZdlPv");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_water,
        "_ZN11CWaterLevel13GetWaterDepthERK7CVectorPfS3_S3_",
        "_ZN11CWaterLevel13SetUpWaterFogEiiii",
        "_ZN11CWaterLevel14RenderWaterFogEv",
        "_ZN11CWaterLevel15RenderBoatWakesEv") {
    g_extraClaims = {
        {"_ZN11CWaterLevel13SetUpWaterFogEiiii", 0x6BE600},
        {"_ZN11CWaterLevel14RenderWaterFogEv", 0x6C0268},
        {"_ZN11CWaterLevel15RenderBoatWakesEv", 0x6BCA80}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN11CWaterLevel13GetWaterDepthERK7CVectorPfS3_S3_",
                0x6C0178}))
        return;
    auto seedWater = []() {
        setVtable(-1);
        setF(0, 0x00, 10.0f); setF(0, 0x04, 20.0f); setF(0, 0x08, 0.0f);
        setV(GB("timerMs"), 0, 4, 100000);
        setF(GB("timeStep"), 0, 1.0f);
        P("_Z13FindPlayerPedi", {1});
        setVtable(1);
        setP(1, 0x18, 3);
        setF(3, 0x30, 10.0f); setF(3, 0x34, 20.0f); setF(3, 0x38, 0.0f);
        // apFrameWakeGeneratingBoats[4], null-terminated
        setP(GB("wakeBoats"), 0, 2);
        setVtable(2);
        setP(2, 0x18, 3);
    };
    script(c, "get water depth", [=](int) {
        claimTag("_ZN11CWaterLevel13GetWaterDepthERK7CVectorPfS3_S3_",
                 0x6C0178);
        seedWater();
        argObj(0, 0);
        argObj(1, 5, 0x00);
        argObj(2, 5, 0x10);
        argObj(3, 5, 0x20);
        g_want = {"ret="};
    });
    script(c, "setup water fog+mutasi", [=](int) {
        claimTag("_ZN11CWaterLevel13SetUpWaterFogEiiii", 0x6BE600);
        seedWater();
        argVal(0, 0); argVal(1, 0);
        argVal(2, 100); argVal(3, 100);
        mutateAt("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
                 {MP(GB("timerMs"), 0, 4, 100001)});
        g_want = {"mutasi("};
    });
    script(c, "render water fog", [=](int) {
        claimTag("_ZN11CWaterLevel14RenderWaterFogEv", 0x6C0268);
        seedWater();
        g_want = {"ret="};
    });
    script(c, "render boat wakes+reentransi", [=](int) {
        claimTag("_ZN11CWaterLevel15RenderBoatWakesEv", 0x6BCA80);
        seedWater();
        reenterAt("_ZN11CWaterLevel17RenderWakeSegmentER9CVector2DS1_S1_S1_RfS2_S2_S2_S2_");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_weapon_aim,
        "_ZN7CWeapon19DoDriveByAutoAimingEP7CEntityP8CVehicleP7CVectorS5_b",
        "_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_",
        "_ZN7CWeapon12DoDoomAimingEP7CEntityP7CVectorS3_",
        "_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_") {
    g_extraClaims = {
        {"_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_",
         0x7086D0},
        {"_ZN7CWeapon12DoDoomAimingEP7CEntityP7CVectorS3_", 0x705290},
        {"_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_",
         0x707284}};
    Sides sides;
    if (!setup(c, sides,
               {"_ZN7CWeapon19DoDriveByAutoAimingEP7CEntityP8CVehicleP7CVectorS5_b",
                0x704EEC}))
        return;
    auto seedWeapon = []() {
        setVtable(-1);
        setV(-1, 0x00, 3, 31);
        setV(-1, 0x08, 3, 100);
        setVtable(0); setVtable(1);
        setP(0, 0x18, 3);
        setF(3, 0x00, 1.0f); setF(3, 0x14, 1.0f); setF(3, 0x28, 1.0f);
        setF(3, 0x30, 0.0f); setF(3, 0x34, 0.0f); setF(3, 0x38, 1.0f);
        setF(1, 0x08, 5.0f); setF(1, 0x0C, 0.0f); setF(1, 0x10, 1.0f);
        setV(GB("timerMs"), 0, 4, 100000);
        setF(GB("timeStep"), 0, 1.0f);
        presetState().findObjCount = 1;
        presetState().findObjBase = 1;
        presetState().coors[0] = 0.0f; presetState().coors[1] = 0.0f;
        presetState().coors[2] = 1.0f;
    };
    script(c, "driveby auto aiming", [=](int) {
        claimTag("_ZN7CWeapon19DoDriveByAutoAimingEP7CEntityP8CVehicleP7CVectorS5_b",
                 0x704EEC);
        seedWeapon();
        argThis(0); argObj(1, 0); argObj(2, 1);
        argObj(3, 5, 0x00); argObj(4, 5, 0x10);
        argVal(5, 1);
        g_want = {"FindObjectsInRange", "ret="};
    });
    script(c, "driveby tanpa target+mutasi", [=](int) {
        claimTag("_ZN7CWeapon19DoDriveByAutoAimingEP7CEntityP8CVehicleP7CVectorS5_b",
                 0x704EEC);
        seedWeapon();
        presetState().findObjCount = 0;
        argThis(0); argObj(1, 0); argObj(2, 1);
        argObj(3, 5, 0x00); argObj(4, 5, 0x10);
        mutateAt("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
                 {MP(-1, 0x08, 3, 99)});
        g_want = {"mutasi("};
    });
    script(c, "nearest screen coors", [=](int) {
        claimTag("_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_",
                 0x7086D0);
        seedWeapon();
        argThis(0);
        presetState().argF[0] = 320.0f; presetState().argF[1] = 240.0f;
        presetState().argF[2] = 50.0f;
        presetState().argF[3] = 0.0f; presetState().argF[4] = 0.0f;
        presetState().argF[5] = 1.0f;
        argObj(1, 5, 0x00); argObj(2, 5, 0x10);
        g_want = {"CalcScreenCoors", "ret="};
    });
    script(c, "doom aiming", [=](int) {
        claimTag("_ZN7CWeapon12DoDoomAimingEP7CEntityP7CVectorS3_",
                 0x705290);
        seedWeapon();
        argThis(0); argObj(1, 0);
        argObj(2, 5, 0x00); argObj(3, 5, 0x10);
        g_want = {"ret="};
    });
    script(c, "tank doom aiming+reentransi", [=](int) {
        claimTag("_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_",
                 0x707284);
        seedWeapon();
        argThis(0); argObj(1, 0); argObj(2, 1);
        argObj(3, 5, 0x00); argObj(4, 5, 0x10);
        reenterAt("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch2, b2_weapon_area,
        "_ZN7CWeapon14FireAreaEffectEP7CEntityP7CVectorS1_S3_") {
    Sides sides;
    if (!setup(c, sides,
               {"_ZN7CWeapon14FireAreaEffectEP7CEntityP7CVectorS1_S3_",
                0x703A2C}))
        return;
    auto seed = []() {
        setVtable(-1);
        setV(-1, 0x00, 3, 38);
        setVtable(0);
        setP(0, 0x18, 3);
        setF(3, 0x30, 0.0f); setF(3, 0x34, 0.0f); setF(3, 0x38, 1.0f);
        setF(1, 0x00, 1.0f); setF(1, 0x04, 0.0f); setF(1, 0x08, 1.0f);
        setV(GB("timerMs"), 0, 4, 100000);
        presetState().findObjCount = 1;
        presetState().findObjBase = 2;
        argThis(0); argObj(1, 0); argObj(2, 1);
        argObj(3, 5, 0x00); argObj(4, 5, 0x10);
    };
    script(c, "fire area effect", [=](int) {
        claimTag("_ZN7CWeapon14FireAreaEffectEP7CEntityP7CVectorS1_S3_",
                 0x703A2C);
        seed();
        g_want = {"FindObjectsInRange", "ret="};
    });
    script(c, "fire area kosong+mutasi", [=](int) {
        claimTag("_ZN7CWeapon14FireAreaEffectEP7CEntityP7CVectorS1_S3_",
                 0x703A2C);
        seed();
        presetState().findObjCount = 0;
        mutateAt("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
                 {MP(-1, 0x08, 3, 0)});
        g_want = {"mutasi("};
    });
    script(c, "fire area reentransi", [=](int) {
        claimTag("_ZN7CWeapon14FireAreaEffectEP7CEntityP7CVectorS1_S3_",
                 0x703A2C);
        seed();
        reenterAt("_ZN7CWeapon14DoWeaponEffectE7CVectorS0_");
        g_want = {"reentransi("};
    });
}
