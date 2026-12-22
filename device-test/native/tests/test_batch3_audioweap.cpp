// Differential A/B BATCH3: slice eksklusif Audio +
// Weapons + Entity/Physics + Vehicle, HEAD 33c6557
// (audit batch1+batch2 61674a3 sesudahnya), verified
// 12.636/18.265, ADB offline saat ditulis.
// Audit ledger + regex DT_TEST gen_includes.py:
// sisa reversed belum terklaim Audio 39, Weapons 22,
// Entity/Physics 16, Vehicle 10 (87 baris; Entity
// termasuk alias C1/C2 alamat sama). File ini
// mengklaim 48 simbol (Audio 19, Weapons 15,
// Entity/Physics 11, Vehicle 3), semuanya
// `reversed`, tepat 1 baris ledger, belum terklaim
// regex, dipanggil literal (mangled+alamat ledger
// di body case-nya) dan dibedakan tag klaim di log,
// alamat orig base+alamat persis, model-check
// hadir/absen per skrip, oracle log sink/virtual +
// return + hash state ternormalisasi persis
// orig vs rev.
//
// Sudut: (1) direct-bl/tail-b callee yang sudah
// verified atau terklaim (batch1/batch2/file ini)
// JALAN ASLI di kedua sisi -- orig lewat direct-bl,
// rev lewat perekam real-run yang memanggil
// rev_<callee> tanpa baris log sendiri -- dan sink
// PLT/virtual di seberang callee itu direkam di
// kedua DSO; isi seberang sink yang direkam TIDAK
// diklaim, callee real-run tidak diklaim di case
// pemanggilnya. (2) Orkestrasi besar sisa yang
// direct-bl-nya ke klaim file ini sendiri (Fire ->
// FireInstantHit/FireSniper/FireM16/FireProjectile/
// TakePhotograph, ProcessVehicle ->
// ProcessPlayerVehicleEngine, ProcessControl ->
// ObjectDamage, Explode -> ObjectDamage,
// AddObjects -> AddObject, Create dummy -> ctor
// dummy C2). ObjectDamage dan AddProjectile
// sengaja SINK (bukan real-run): panggilan PLT-nya
// direkam, panggilan direct-bl di orig/rev jalan
// asli kedua sisi dan sink di dalamnya direkam.
// RemoveNotAdd hanya sink terekam, tidak diklaim
// dan tidak dijalankan sebagai klaim.
//
// Tidak diklaim (ditolak per simbol di batch
// sebelumnya tetap ditolak): Audio AddLoaderTask,
// HasLoadTask, CAEMP3BankLoader LoadRequest/
// LoadSound, OALSource SetData/SetZero/Pause/
// SetVolume, CAEAudioHardware Service + gate
// LoadSoundBank/LoadSound/PlayTrack/
// StartTrackPlayback (gate HW di radio hanya sink),
// HandleSwimWake, RequestPlayerConversation,
// CAESoundManager Service, CAEStaticChannel
// SetAudioBuffer, CAEAudioChannel D0,
// CAEStreamingDecoder D0, dispatcher
// ProcessAircraft (skrip ProcessVehicle menghindari
// cabang aircraft tipe 6); Weapons RemoveNotAdd,
// Initialise/Shutdown/UpdateWeapons, CVehicle
// DoDriveByShootings/DoFixedMachineGuns/
// FireFixedMachineGuns; Entity CObject C1/C2(),
// CProjectile C1/C2, CObject CreateRwObject;
// Vehicle CopyObjectsCB, CWaterLevel Shutdown,
// IsOnScreen, HandleBeachToysStuff,
// RenderTransparentWater, ChangeWaterConfiguration,
// PreRenderWater. Gate/skeleton/seberang sink tidak
// diklaim.
//
// Fix terbukti disasm ab39a4ce + host test:
// CAEVehicleAudioEntity::AddAudioEvent(int,float)
// 0x487734 entry orig memeriksa
// IsSoundBankLoaded(0x8A,0x13), (0x27,2), (0x1B,3)
// berurutan sebelum switch event 0x4E..0x7A; rev
// sebelumnya tidak punya gate itu. Fix di
// AEVehicleAudioEntity.cpp + host test
// test_ae_vehicle_audio (mask urutan gate) hijau.
//
// Perekam GOT: slot bernama sink di kedua DSO
// dipatch (nama polos + rev_); setup gagal
// eksplisit bila fn orig bukan base+alamat ledger,
// slot sink wajib hilang di sisi yang dinyatakan,
// slot GOT data global menunjuk storage selain
// orig/rev sisi itu, atau rentang global
// tumpang-tindih. Slot + global dipulihkan utuh
// sesudah case. Global di-seed in-place per sisi
// (orig base+alamat dynsym ab39a4ce, rev
// rev_<nama> bila ada; nama polos di rev yang
// menunjuk storage orig dinyatakan bersama).
// Tabel read-only tidak di-seed; isinya masuk hash
// sisi itu. Fabrikasi THIS/OBJ/arena nol + patch
// per skrip, tag pointer ternormalisasi, hash
// state ternormalisasi (kata sejajar menunjuk
// fabrikasi/arena/global/vtable/DSO diganti tag;
// global writable di-hash XOR orig^rev).
// Skrip per klaim: cabang utama/gate/nilai tepi +
// mutasi perekam dan/atau reentransi klaim sekali
// di sink/real-run/virtual yang pasti terpanggil,
// dinyatakan di seed tiap skrip. Perbaikan dari
// batch2: realStub memanggil maybeMutate sebelum
// callee (mutasi/reentransi nama real-run kini
// benar-benar terpicu), dan semua kunci GB()
// terdefinisi di kGlobals.
//
// Asimetri perekam dinyatakan eksplisit:
// memcpy/memmove/memset dilakukan nyata tetapi
// TIDAK di-log (inline di salah satu sisi; hasil
// teramati via hash state). strcpy/strcat/
// snprintf/sscanf/strlen nyata + tercatat
// (sscanf/snprintf stub variadic khusus: parse/
// format nyata, log string+count). RenderAddTri
// stub tanda tangan persis 16 float + 12 int.
// DebugLog hanya format yang di-log. Sink
// real-run tidak di-log sendiri; sink di dalamnya
// di-log. Sink silent dinyatakan per baris tabel
// (dtor member/base inline satu sisi,
// __stack_chk_fail); silent no-op atau
// efek minimum yang dinyatakan. malloc/operator
// new -> arena pola deterministik; operator new
// entity (CObject/CBuilding) arena nol + vtable
// palsu; free/delete -> log tag no-op.
// AudioLog10/powf/sinf/cosf/tanf/atan2f/acosf/
// asinf/exp2f dihitung nyata satu proses; srand
// hanya di-log (rand preset deterministik urutan
// tetap). Vektor/matriks dihitung nyata:
// CrossProduct, Multiply3x3, operator* matriks,
// Normalise, assign matriks/colpoint, Invert
// (salin input ke output, preset sink dinyatakan),
// SetTranslate/RotateZ/SetRotate,
// RwV3dTransformPoints. Out-param sink
// (alGen*, alGetSourcei, FindObjectsInRange,
// ProcessLineOfSight, CalcScreenCoors,
// ProcessVerticalLine, LoadLine) ditulis dari
// preset skrip; isi seberang sink tidak diklaim.
// Virtual blr lewat vtable palsu 64 slot stub
// berbeda per slot, return dari preset skrip.
// Argumen stack di luar x0-x7/s0-s7 pada sink
// generik tidak di-log (kecuali stub khusus di
// atas); hasil teramati via hash/return.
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
// guard asli kedua sisi), cabang yang sengaja
// dihindari (ProcessAircraft tipe 6), layout seed
// longgar yang dinyatakan di seed helper (track
// lookup, water quad/tri,
// break info) -- oracle hash/log yang memutuskan.
// Di luar claim dan di dalam perekam, sink
// libc/allocator (malloc/free/operator new/delete,
// strcmp, strlen, strcat, rand, srand, sinf/cosf/
// tanf/atan2f/acosf/asinf/exp2f/powf; memcpy/
// memmove/memset selalu nyata; snprintf stub
// variadic selalu format nyata) passthrough ke
// implementasi asli dari nilai slot GOT lama
// (GotPatch.old, sisi rev didahulukan) agar adapter
// tidak membajak dirinya sendiri (batch35
// crash-lapis2 cluster A); di dalam claim tetap
// log + preset/arena, free/delete klaim bocor.
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <link.h>
#include <elf.h>
#include <cstdarg>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch3_aw {

// ------------------------------------------------ fabrikasi
constexpr size_t kThisSize = 0x25000;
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
size_t strLenOwn(const char* a) {
    const volatile unsigned char* p =
        (const volatile unsigned char*)a;
    size_t n = 0;
    while (p[n]) ++n;
    return n;
}
char* strCatOwn(char* d, const char* src) {
    size_t i = strLenOwn(d);
    size_t j = 0;
    while (src[j]) d[i++] = src[j++];
    d[i] = 0;
    return d;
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
    {"rsGlobal", "RsGlobal", 0xC9B320, 0x50, 0},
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
    {"objectInfo", "_ZN11CObjectData14ms_aObjectInfoE", 0xC32F18, 0x400, 0},
    {"objectPool", "_ZN6CPools14ms_pObjectPoolE", 0xBC3BD0, 8, 0},
    {"pedPool", "_ZN6CPools11ms_pPedPoolE", 0xBC3BB8, 8, 0},
    {"vehiclePool", "_ZN6CPools15ms_pVehiclePoolE", 0xBC3BC0, 8, 0},
    {"ropes", "_ZN6CRopes6aRopesE", 0xBD3E50, 0x680, 0},
    {"brains", "_ZN11CTheScripts16ScriptsForBrainsE", 0x9F613C, 0x100, 0},
    {"lastMission", "_ZN11CTheScripts21LastMissionPassedTimeE", 0x9F83FC, 4, 0},
    {"pedGroups", "_ZN10CPedGroups9ms_groupsE", 0xC89C20, 0x4B0, 0},
    {"shadowPedTex", "gpShadowPedTex", 0xCEB1C8, 8, 0},
    {"shadowHeliTex", "gpShadowHeliTex", 0xCEB1D0, 8, 0},
    {"timeCycle", "_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 220, 0},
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
    {"miSamSite", "MI_SAMSITE", 0x8862AC, 2, 1},
    {"miSamSite2", "MI_SAMSITE2", 0x8862AE, 2, 1},
    {"miTrainCross", "MI_TRAINCROSSING", 0x8862B0, 2, 1},
    {"miTrainCross1", "MI_TRAINCROSSING1", 0x8862B2, 2, 1},
    {"miMagnocrane", "MI_MAGNOCRANE", 0x8862B4, 2, 1},
    {"miBuoy", "MI_BUOY", 0x88624A, 2, 1},
    {"smoothFade", "AESmoothFadeThread", 0xBAA3D8, 0xA20, 0},
    {"radioMgr", "AERadioTrackManager", 0x884EB0, 0x370, 0},
    {"playerSpeaking", "_ZN23CAEPedSpeechAudioEntity18s_bAPlayerSpeakingE", 0xBAB97D, 1, 0},
    {"speechNextPlay", "gGlobalSpeechContextNextPlayTime", 0xBAB058, 512, 0},
    {"speechLookup", "gSpeechContextLookup", 0x880C92, 1024, 1},
    {"identHistory", "_ZN20CAERadioTrackManager20m_nIdentIndexHistoryE", 0xBABB34, 448, 0},
    {"advertHistory", "_ZN20CAERadioTrackManager21m_nAdvertIndexHistoryE", 0xBABCF4, 1024, 0},
    {"clockDays", "_ZN6CClock17ms_nGameClockDaysE", 0xBBBC19, 1, 0},
    {"clockHours", "_ZN6CClock18ms_nGameClockHoursE", 0xBBBC1A, 1, 0},
    {"clockMonths", "_ZN6CClock19ms_nGameClockMonthsE", 0xBBBC18, 1, 0},
    {"clockMinutes", "_ZN6CClock20ms_nGameClockMinutesE", 0xBBBC1B, 1, 0},
    {"daysInMonth", "_ZN6CClock11daysInMonthE", 0x885CC8, 12, 1},
    {"codePause", "_ZN6CTimer11m_CodePauseE", 0xBDC595, 1, 0},
    {"userPause", "_ZN6CTimer11m_UserPauseE", 0xBDC594, 1, 0},
    {"pauseModeMs", "_ZN6CTimer31m_snTimeInMillisecondsPauseModeE", 0xBDC560, 4, 0},
    {"postLoading", "PostLoadingTimer", 0xBB954C, 4, 0},
    {"gameState", "_ZN10CGameLogic9GameStateE", 0x982111, 1, 0},
    {"modelsRequested", "_ZN10CStreaming21ms_numModelsRequestedE", 0x9729D8, 4, 0},
    {"breakPlugin", "g_BreakablePlugin", 0xC326F0, 4, 0},
    {"ambientFrame", "AmbientLightColourForFrame", 0xD282DC, 16, 0},
    {"gaProj", "gaProjectileInfo", 0xD29508, 1792, 0},
    {"apProj", "_ZN15CProjectileInfo15ms_apProjectileE", 0xD29C08, 256, 0},
    {"interesting", "g_InterestingEvents", 0xC8C180, 376, 0},
    {"crossHair", "gCrossHair", 0xD2B070, 88, 0},
    {"aimOffsets", "_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE", 0xD2D3FC, 504, 0},
    {"shotgunSpread", "SHOTGUN_SPREAD_RATE", 0x88F6A0, 4, 1},
    {"shotgunPellets", "SHOTGUN_NUM_PELLETS", 0x88F6A4, 4, 1},
    {"spasPellets", "SPAS_NUM_PELLETS", 0x88F6A8, 4, 1},
    {"aimScale", "fPlayerAimScale", 0x88F694, 4, 1},
    {"aimRotRate", "fPlayerAimRotRate", 0x88F69C, 4, 1},
    {"aimScaleDist", "fPlayerAimScaleDist", 0x88F698, 4, 1},
    {"gasTankVeh", "_ZN8CVehicle23m_pTappedGasTankVehicleE", 0xCB33E0, 8, 0},
    {"cheats", "_ZN6CCheat15m_aCheatsActiveE", 0x9768E0, 111, 0},
    {"players", "_ZN6CWorld7PlayersE", 0xBDC738, 944, 0},
    {"playerInFocus", "_ZN6CWorld13PlayerInFocusE", 0xBDCAE8, 1, 0},
    {"ignoreEntity", "_ZN6CWorld13pIgnoreEntityE", 0xBDCAF8, 8, 0},
    {"incDeadPeds", "_ZN6CWorld16bIncludeDeadPedsE", 0xBDCAEB, 1, 0},
    {"incCarTyres", "_ZN6CWorld16bIncludeCarTyresE", 0xBDCAEC, 1, 0},
    {"incBikers", "_ZN6CWorld14bIncludeBikersE", 0xBDCAED, 1, 0},
    {"weaponSpread", "_ZN6CWorld17fWeaponSpreadRateE", 0xBDCB00, 4, 0},
    {"tempColPts", "_ZN6CWorld13m_aTempColPtsE", 0xC18354, 512, 0},
    {"photoTaken", "_ZN7CWeapon26ms_bPhotographHasBeenTakenE", 0xD2B028, 1, 0},
    {"takePhoto", "_ZN7CWeapon13ms_bTakePhotoE", 0xD2B029, 1, 0},
    {"photoFrames", "_ZN7CWeapon18m_nTakePhotoFramesE", 0xD2B02C, 4, 0},
    {"pelletCol", "_ZN7CWeapon16ms_PelletTestColE", 0xD2B030, 56, 0},
    {"moonSize", "_ZN8CCoronas8MoonSizeE", 0x88DFF8, 4, 1},
    {"scene", "Scene", 0xC9B370, 16, 0},
    {"visCamera", "_ZN18CVisibilityPlugins10ms_pCameraE", 0xD28618, 8, 0},
    {"visCameraPos", "_ZN18CVisibilityPlugins14ms_pCameraPosnE", 0xD28620, 8, 0},
    {"recipNear", "_ZN7CSprite21m_fRecipNearClipPlaneE", 0xD20708, 4, 0},
    {"msgFormatting", "_ZN11CTheScripts21bUseMessageFormattingE", 0x9FCA3F, 1, 0},
    {"procObjMan", "g_procObjMan", 0xC36618, 31776, 0},
    {"waterCreatureMan", "g_waterCreatureMan", 0xCB4540, 1024, 0},
    {"buoyancy", "mod_Buoyancy", 0xCA6760, 224, 0},
    {"buildingPool", "_ZN6CPools16ms_pBuildingPoolE", 0xBC3BC8, 8, 0},
    {"currArea", "_ZN5CGame8currAreaE", 0xBC2418, 4, 0},
    {"waterVerts", "_ZN11CWaterLevel11m_aVerticesE", 0xCB7578, 4096, 0},
    {"waterQuads", "_ZN11CWaterLevel8m_aQuadsE", 0xCB69B0, 2816, 0},
    {"waterTris", "_ZN11CWaterLevel12m_aTrianglesE", 0xCB6980, 48, 0},
    {"numWaterQuads", "_ZN11CWaterLevel18m_nNumOfWaterQuadsE", 0xCB697C, 4, 0},
    {"numWaterTris", "_ZN11CWaterLevel22m_nNumOfWaterTrianglesE", 0xCB6978, 4, 0},
    {"waterConfig", "_ZN11CWaterLevel21m_nWaterConfigurationE", 0xCBCD04, 4, 0},
    {"waterTimeOffset", "_ZN11CWaterLevel18m_nWaterTimeOffsetE", 0xCBCD08, 4, 0},
    {"flowX", "_ZN11CWaterLevel14m_CurrentFlowXE", 0xCBCCF4, 4, 0},
    {"flowY", "_ZN11CWaterLevel14m_CurrentFlowYE", 0xCBCCF8, 4, 0},
    {"blocksOutside", "_ZN11CWaterLevel35m_NumBlocksOutsideWorldToBeRenderedE", 0xCBCBD8, 4, 0},
    {"blocksX", "_ZN11CWaterLevel33m_BlocksToBeRenderedOutsideWorldXE", 0xCBCBDC, 140, 0},
    {"blocksY", "_ZN11CWaterLevel33m_BlocksToBeRenderedOutsideWorldYE", 0xCBCC68, 140, 0},
    {"quadsTrisList", "_ZN11CWaterLevel23m_QuadsAndTrianglesListE", 0xCBC65C, 1024, 0},
    {"quadsTrisBlock", "_ZN11CWaterLevel30m_QuadsAndTrianglesInEachBlockE", 0xCBC53C, 288, 0},
    {"gpWaterTex", "gpWaterTex", 0xCBD068, 8, 0},
    {"gpSeaBedTex", "gpSeaBedTex", 0xCBD070, 8, 0},
    {"texShiftU", "TextureShiftU", 0xCBD080, 4, 0},
    {"texShiftV", "TextureShiftV", 0xCBD084, 4, 0},
    {"texShift2U", "TextureShiftSecondU", 0xCBD088, 4, 0},
    {"texShift2V", "TextureShiftSecondV", 0xCBD08C, 4, 0},
    {"texShiftHiU", "TextureShiftHighLightU", 0xCBD090, 4, 0},
    {"texShiftHiV", "TextureShiftHighLightV", 0xCBD094, 4, 0},
    {"curTexShiftU", "CurrentTextureShiftU", 0x88DFAC, 4, 1},
    {"curTexShiftV", "CurrentTextureShiftV", 0x88DFB0, 4, 1},
    {"curTexShift2U", "CurrentTextureShiftSecondU", 0x88DFB4, 4, 1},
    {"curTexShift2V", "CurrentTextureShiftSecondV", 0x88DFB8, 4, 1},
    {"waterColor", "WaterColor", 0xCBD098, 4, 0},
    {"waterColorDbg", "WaterColorDebug", 0xCBD09C, 4, 0},
    {"camRangeMinX", "CameraRangeMinX", 0xCBE8A4, 4, 0},
    {"camRangeMaxX", "CameraRangeMaxX", 0xCBE8A8, 4, 0},
    {"camRangeMinY", "CameraRangeMinY", 0xCBE8AC, 4, 0},
    {"camRangeMaxY", "CameraRangeMaxY", 0xCBE8B0, 4, 0},
    {"tempIdxStored", "TempBufferIndicesStored", 0xD206F8, 4, 0},
    {"tempVertStored", "TempBufferVerticesStored", 0xD206FC, 4, 0},
    {"tempIndexList", "TempBufferRenderIndexList", 0xD1E6F8, 4096, 0},
    {"detailedWaterDist", "DETAILEDWATERDIST", 0x88DF70, 4, 1},
    {"wavyness", "_ZN8CWeather8WavynessE", 0xD2173C, 4, 0},
    {"mi_beachball", "MI_BEACHBALL", 0x886272, 2, 1},
    {"mi_beachtowel01", "MI_BEACHTOWEL01", 0x88629C, 2, 1},
    {"mi_beachtowel02", "MI_BEACHTOWEL02", 0x88629E, 2, 1},
    {"mi_beachtowel03", "MI_BEACHTOWEL03", 0x8862A0, 2, 1},
    {"mi_beachtowel04", "MI_BEACHTOWEL04", 0x8862A2, 2, 1},
    {"mi_lotion", "MI_LOTION", 0x88629A, 2, 1},
    {"mi_lounge_towel_up", "MI_LOUNGE_TOWEL_UP", 0x886296, 2, 1},
    {"mi_lounge_wood_dn", "MI_LOUNGE_WOOD_DN", 0x886298, 2, 1},
    {"mi_lounge_wood_up", "MI_LOUNGE_WOOD_UP", 0x886294, 2, 1},
    {"mi_flare", "MI_FLARE", 0x886306, 2, 1},
    {"mi_imy_shash_wall", "MI_IMY_SHASH_WALL", 0x8862FC, 2, 1},
    {"mi_crane_magnet", "MI_CRANE_MAGNET", 0x8862D8, 2, 1},
    {"mi_crane_harness", "MI_CRANE_HARNESS", 0x8862D6, 2, 1},
    {"mi_cranetrolley", "MI_CRANETROLLEY", 0x8862B6, 2, 1},
    {"mi_wrecking_ball", "MI_WRECKING_BALL", 0x8862E6, 2, 1},
    {"mi_mini_magnet", "MI_MINI_MAGNET", 0x8862F8, 2, 1},
    {"mi_rcbomb", "MI_RCBOMB", 0x886270, 2, 1},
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
    A_DISTTOLINE, A_PIECEWISE, A_STRLEN, A_STRCPY, A_STRCAT,
    A_SPRINTF, A_LOADLINE, A_VECOP, A_NORMALISE, A_MATASSIGN,
    A_COLASSIGN, A_INVERT, A_ENTITYNEW, A_ALLOC_MATRIX,
    A_EVENTCTOR, A_CALCCTOR, A_COLSPHERE, A_COLLINE,
    A_MATRIXCOPY, A_SETTRANSLATE, A_ROTATEZ, A_SETROTATE,
    A_TRANSFORMPTS, A_SRAND, A_ASINF, A_LIMITANGLE,
    A_GETPAD2, A_REMOVEHEAD, A_OPENFILE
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
    {"_ZmlRK7CMatrixRK7CVector", nullptr, "pv", "", 4, A_VECOP, 0, -1, 3},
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
    {"_Z12CrossProductRK7CVectorS1_", nullptr, "vv", "", 4, A_VECOP, 0, -1, 3},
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
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", nullptr, "ppip", "", 2, A_TRANSFORMPTS, 0, -1, 3},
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
    {"_ZN7CVector9NormaliseEv", nullptr, "v", "", 3, A_NORMALISE, 0, -1, 3},
    {"_ZN9CShotInfo7AddShotEP7CEntity11eWeaponType7CVectorS3_", nullptr, "pi", "ffffff", 0, A_NONE, 0, -1, 3},
    {"_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf", nullptr, "iii", "ffff", 1, A_NONE, 1, -1, 3},
    {"_ZN6CStats13IncrementStatEtf", nullptr, "u", "f", 0, A_NONE, 0, -1, 3},
    {"_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed", nullptr, "ippp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN4CCam22Using3rdPersonMouseCamEv", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_", nullptr, "ppp", "ffff", 0, A_NONE, 0, -1, 3},
    {"_ZN10CPlaceable14AllocateMatrixEv", nullptr, "p", "", 0, A_ALLOC_MATRIX, 0, -1, 3},
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", nullptr, "pp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN4CPed12CanSeeEntityEP7CEntityf", nullptr, "pp", "f", 1, A_NONE, 1, -1, 3},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb", nullptr, "ppppiiiiiiii", "", 1, A_LOS, 0, -1, 3},
    {"_ZN7CMatrixD1Ev", nullptr, "p", "", 0, A_SILENT, 0, -1, 3},
    {"_ZN7CMatrixC1ERKS_", nullptr, "pp", "", 2, A_MATRIXCOPY, 0, -1, 3},
    {"_Z11Multiply3x3RK7CMatrixRK7CVector", nullptr, "pp", "", 4, A_VECOP, 0, -1, 3}, // Multiply3x3(CMatrix const&, CVector const&)
    {"_Z11OS_FileReadPvS_i", nullptr, "ppi", "", 1, A_NONE, 1, -1, 3}, // OS_FileRead(void*, void*, int)
    {"_Z12DefinedStatev", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // DefinedState()
    {"_Z12emu_SetWaterh", nullptr, "u", "", 1, A_NONE, 1, -1, 3}, // emu_SetWater(unsigned char)
    {"_Z13CamShakeNoPosP7CCameraf", nullptr, "p", "f", 1, A_NONE, 1, -1, 3}, // CamShakeNoPos(CCamera*, float)
    {"_Z13RwFrameGetLTMP7RwFrame", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // RwFrameGetLTM(RwFrame*)
    {"_Z13RwTextureReadPKcS0_", nullptr, "ss", "", 2, A_NONE, 0, 7, 3}, // RwTextureRead(char const*, char const*)
    {"_Z14GetFirstAtomicP7RpClump", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // GetFirstAtomic(RpClump*)
    {"_Z14ZIP_FileCreatePKc", nullptr, "s", "", 2, A_NONE, 0, 7, 3}, // ZIP_FileCreate(char const*)
    {"_Z16OS_SemaphoreWaitPv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // OS_SemaphoreWait(void*)
    {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi", nullptr, "pi", "", 1, A_NONE, 2, -1, 3}, // RpHAnimIDGetIndex(RpHAnimHierarchy*, int)
    {"_Z19GetEventGlobalGroupv", nullptr, "", "", 2, A_NONE, 0, 7, 3}, // GetEventGlobalGroup()
    {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // GetAnimHierarchyFromSkinClump(RpClump*)
    {"_Z30RpAnimBlendClumpGetAssociationP7RpClumpj", nullptr, "pu", "", 2, A_NONE, 0, 7, 3}, // RpAnimBlendClumpGetAssociation(RpClump*, unsigned int)
    {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy*)
    {"_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj", nullptr, "pu", "", 1, A_NONE, 1, -1, 3}, // RpAnimBlendClumpGetFirstAssociation(RpClump*, unsigned int)
    {"_Z6InvertRK7CMatrixRS_", nullptr, "pp", "", 2, A_INVERT, 0, -1, 3}, // Invert(CMatrix const&, CMatrix&)
    {"_ZN10CColSphere3SetEfRK7CVectorhhh", nullptr, "ppuuu", "f", 0, A_COLSPHERE, 0, -1, 3}, // CColSphere::Set(float, CVector const&, unsigned char, unsigned char, unsigned char)
    {"_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb", nullptr, "pppppppi", "", 1, A_NONE, 1, -1, 3}, // CCollision::ProcessColModels(CMatrix const&, CColModel&, CMatrix const&, CColModel&, CColPoint*, CColPoint*, float*, bool)
    {"_ZN10CCollision16TestLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlane", nullptr, "pppp", "", 1, A_NONE, 1, -1, 3}, // CCollision::TestLineTriangle(CColLine const&, CVector const*, CColTriangle const&, CColTrianglePlane const&)
    {"_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf", nullptr, "pppp", "", 1, A_NONE, 1, -1, 3}, // CCollision::ProcessLineSphere(CColLine const&, CColSphere const&, CColPoint&, float&)
    {"_ZN10CCollision23CalculateTrianglePlanesEP9CColModel", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CCollision::CalculateTrianglePlanes(CColModel*)
    {"_ZN10CCullZones29DoExtraAirResistanceForPlayerEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CCullZones::DoExtraAirResistanceForPlayer()
    {"_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh", nullptr, "ppiuuu", "ffff", 1, A_NONE, 1, -1, 3}, // CExplosion::AddExplosion(CEntity*, CEntity*, eExplosionType, CVector, unsigned int, unsigned char, float, unsigned char)
    {"_ZN10CMemoryMgr6MallocEm", nullptr, "u", "", 2, A_NONE, 0, 7, 3}, // CMemoryMgr::Malloc(unsigned long)
    {"_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CPedGroups::AreInSameGroup(CPed const*, CPed const*)
    {"_ZN10CPlaceable20AllocateStaticMatrixEv", nullptr, "p", "", 0, A_ALLOC_MATRIX, 0, -1, 3}, // CPlaceable::AllocateStaticMatrix()
    {"_ZN10CPlaceable9SetMatrixERK7CMatrix", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CPlaceable::SetMatrix(CMatrix const&)
    {"_ZN10CStreaming10IsVeryBusyEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CStreaming::IsVeryBusy()
    {"_ZN10CStreaming12RequestModelEii", nullptr, "ii", "", 1, A_NONE, 1, -1, 3}, // CStreaming::RequestModel(int, int)
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh", nullptr, "ppppu", "ffff", 1, A_NONE, 1, -1, 3}, // FxSystem_c::AddParticle(RwV3d*, RwV3d*, float, FxPrtMult_c*, float, float, float, unsigned char)
    {"_ZN10FxSystem_c11PlayAndKillEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // FxSystem_c::PlayAndKill()
    {"_ZN10FxSystem_c4PlayEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // FxSystem_c::Play()
    {"_ZN11CAutomobile14SetPanelDamageE7ePanelsb", nullptr, "pii", "", 1, A_NONE, 1, -1, 3}, // CAutomobile::SetPanelDamage(ePanels, bool)
    {"_ZN11CBulletInfo9AddBulletEP7CEntity11eWeaponType7CVectorS3_", nullptr, "pi", "ffffff", 1, A_NONE, 1, -1, 3}, // CBulletInfo::AddBullet(CEntity*, eWeaponType, CVector, CVector)
    {"_ZN11CEventGroup3AddER6CEventb", nullptr, "ppi", "", 1, A_NONE, 1, -1, 3}, // CEventGroup::Add(CEvent&, bool)
    {"_ZN11CFileLoader8LoadLineEy", nullptr, "pu", "", 2, A_LOADLINE, 0, -1, 3}, // CFileLoader::LoadLine(unsigned long long)
    {"_ZN11CProjectileC1Ei", nullptr, "pi", "", 2, A_NONE, 0, -3, 3}, // CProjectile::CProjectile(int)
    {"_ZN11CWaterLevel20TestLineAgainstWaterE7CVectorS0_PS0_", nullptr, "p", "ffffff", 1, A_NONE, 1, -1, 3}, // CWaterLevel::TestLineAgainstWater(CVector, CVector, CVector*)
    {"_ZN11CWeaponInfo19GetWeaponReloadTimeEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CWeaponInfo::GetWeaponReloadTime()
    {"_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP11RwMatrixTagS3_h", nullptr, "ppppu", "", 2, A_NONE, 0, 7, 3}, // FxManager_c::CreateFxSystem(FxSystemBP_c*, RwMatrixTag*, RwMatrixTag*, unsigned char)
    {"_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh", nullptr, "ppppu", "", 2, A_NONE, 0, 7, 3}, // FxManager_c::CreateFxSystem(FxSystemBP_c*, RwV3d*, RwMatrixTag*, unsigned char)
    {"_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh", nullptr, "psppu", "", 2, A_NONE, 0, 7, 3}, // FxManager_c::CreateFxSystem(char*, RwV3d*, RwMatrixTag*, unsigned char)
    {"_ZN11FxPrtMult_cC1Efffffff", nullptr, "p", "fffffff", 2, A_CALCCTOR, 0, -1, 3}, // FxPrtMult_c::FxPrtMult_c(float, float, float, float, float, float, float)
    {"_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId", nullptr, "pii", "", 2, A_NONE, 0, 7, 3}, // CAnimManager::AddAnimation(RpClump*, AssocGroupId, AnimationId)
    {"_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf", nullptr, "pii", "f", 2, A_NONE, 0, 7, 3}, // CAnimManager::BlendAnimation(RpClump*, AssocGroupId, AnimationId, float)
    {"_ZN12CAudioEngine10StartRadioEP21tVehicleAudioSettings", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CAudioEngine::StartRadio(tVehicleAudioSettings*)
    {"_ZN12CAudioEngine15ReportBulletHitEP7CEntityhR7CVectorf", nullptr, "ppup", "f", 1, A_NONE, 1, -1, 3}, // CAudioEngine::ReportBulletHit(CEntity*, unsigned char, CVector&, float)
    {"_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical", nullptr, "piip", "", 1, A_NONE, 1, -1, 3}, // CAudioEngine::ReportWeaponEvent(int, eWeaponType, CPhysical*)
    {"_ZN12CAudioEngine18ReportDoorMovementEP9CPhysical", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CAudioEngine::ReportDoorMovement(CPhysical*)
    {"_ZN12CAudioEngine21IsAmbienceTrackActiveEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAudioEngine::IsAmbienceTrackActive()
    {"_ZN12CAudioEngine24ReportFrontendAudioEventEiff", nullptr, "pi", "ff", 1, A_NONE, 1, -1, 3}, // CAudioEngine::ReportFrontendAudioEvent(int, float, float)
    {"_ZN12CEventDamage16ComputeDeathAnimEP4CPedb", nullptr, "ppi", "", 1, A_NONE, 1, -1, 3}, // CEventDamage::ComputeDeathAnim(CPed*, bool)
    {"_ZN12CEventDamage17ComputeDamageAnimEP4CPedb", nullptr, "ppi", "", 1, A_NONE, 1, -1, 3}, // CEventDamage::ComputeDamageAnim(CPed*, bool)
    {"_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb", nullptr, "ppuiiuii", "", 2, A_EVENTCTOR, 0, -1, 3}, // CEventDamage::CEventDamage(CEntity*, unsigned int, eWeaponType, ePedPieceTypes, unsigned char, bool, bool)
    {"_ZN12CEventDamageD1Ev", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CEventDamage::~CEventDamage()
    {"_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity", nullptr, "uuip", "ffffffffff", 1, A_NONE, 1, -1, 3}, // CPointLights::AddLight(unsigned char, CVector, CVector, float, float, float, float, unsigned char, bool, CEntity*)
    {"_ZN13CAEDataStream10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEDataStream::Initialise()
    {"_ZN13CAEDataStream4SeekEli", nullptr, "pli", "", 1, A_NONE, 0, -1, 3}, // CAEDataStream::Seek(long, int)
    {"_ZN13CAEDataStreamC1EiPciib", nullptr, "pisiii", "", 2, A_NONE, 0, -3, 3}, // CAEDataStream::CAEDataStream(int, char*, int, int, bool)
    {"_ZN13CAEDataStreamD1Ev", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEDataStream::~CAEDataStream()
    {"_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity", nullptr, "ppip", "", 1, A_NONE, 1, -1, 3}, // CBulletTraces::AddTrace(CVector*, CVector*, int, CEntity*)
    {"_ZN13CEventGunShotC1EP7CEntity7CVectorS2_b", nullptr, "ppi", "ffffff", 2, A_EVENTCTOR, 0, -1, 3}, // CEventGunShot::CEventGunShot(CEntity*, CVector, CVector, bool)
    {"_ZN13CEventGunShotD1Ev", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CEventGunShot::~CEventGunShot()
    {"_ZN13CLocalisation15KickingWhenDownEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CLocalisation::KickingWhenDown()
    {"_ZN13CLocalisation5BloodEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CLocalisation::Blood()
    {"_ZN13CPedModelInfo25AnimatePedColModelSkinnedEP7RpClump", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CPedModelInfo::AnimatePedColModelSkinned(RpClump*)
    {"_ZN14CDamageManager19ProgressPanelDamageEh", nullptr, "pu", "", 1, A_NONE, 0, -1, 3}, // CDamageManager::ProgressPanelDamage(unsigned char)
    {"_ZN14CWeaponEffects10IsLockedOnEi", nullptr, "pi", "", 1, A_NONE, 1, -1, 3}, // CWeaponEffects::IsLockedOn(int)
    {"_ZN14SurfaceInfos_c7IsGlassEj", nullptr, "u", "", 1, A_NONE, 1, -1, 3}, // SurfaceInfos_c::IsGlass(unsigned int)
    {"_ZN14SurfaceInfos_c7IsWaterEj", nullptr, "u", "", 1, A_NONE, 1, -1, 3}, // SurfaceInfos_c::IsWater(unsigned int)
    {"_ZN15CAEAudioChannel12UpdateStatusEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEAudioChannel::UpdateStatus()
    {"_ZN15CAEAudioChannel9SetVolumeEf", nullptr, "p", "f", 1, A_NONE, 1, -1, 3}, // CAEAudioChannel::SetVolume(float)
    {"_ZN15CAEAudioUtility19FindVehicleOfPlayerEv", nullptr, "", "", 2, A_NONE, 0, 7, 3}, // CAEAudioUtility::FindVehicleOfPlayer()
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEff", nullptr, "", "ff", 3, A_NONE, 0, -1, 3}, // CAEAudioUtility::GetRandomNumberInRange(float, float)
    {"_ZN15CAEAudioUtility28GetCurrentTimeInMillisecondsEv", nullptr, "", "", 1, A_NONE, 100000, -1, 3}, // CAEAudioUtility::GetCurrentTimeInMilliseconds()
    {"_ZN15CAESoundManager22CancelSoundsInBankSlotEsh", nullptr, "piu", "", 1, A_NONE, 1, -1, 3}, // CAESoundManager::CancelSoundsInBankSlot(short, unsigned char)
    {"_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs", nullptr, "pi", "", 1, A_NONE, 1, -1, 3}, // CAESoundManager::AreSoundsPlayingInBankSlot(short)
    {"_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity", nullptr, "pip", "", 1, A_NONE, 1, -1, 3}, // CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(short, CAEAudioEntity*)
    {"_ZN15CAEStreamThread10InitialiseEP19CAEStreamingChannel", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CAEStreamThread::Initialise(CAEStreamingChannel*)
    {"_ZN15CAEStreamThread5StartEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEStreamThread::Start()
    {"_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector", nullptr, "pi", "fff", 1, A_NONE, 1, -1, 3}, // CProjectileInfo::RemoveNotAdd(CEntity*, eWeaponType, CVector)
    {"_ZN16CAEAudioHardware14SetBassSettingEaf", nullptr, "pi", "f", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::SetBassSetting(signed char, float)
    {"_ZN16CAEAudioHardware15SetChannelFlagsEsts", nullptr, "piui", "", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::SetChannelFlags(short, unsigned short, short)
    {"_ZN16CAEAudioHardware16GetActiveTrackIDEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::GetActiveTrackID()
    {"_ZN16CAEAudioHardware16GetTrackLengthMsEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::GetTrackLengthMs()
    {"_ZN16CAEAudioHardware17GetPlayingTrackIDEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::GetPlayingTrackID()
    {"_ZN16CAEAudioHardware18StartTrackPlaybackEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::StartTrackPlayback()
    {"_ZN16CAEAudioHardware9PlayTrackEjijcbb", nullptr, "puiuiii", "", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::PlayTrack(unsigned int, int, unsigned int, char, bool, bool)
    {"_ZN16CAEAudioHardware9StopTrackEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEAudioHardware::StopTrack()
    {"_ZN16CAEMP3BankLoader10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEMP3BankLoader::Initialise()
    {"_ZN16CAEMP3BankLoaderC1Ev", nullptr, "p", "", 2, A_NONE, 0, -3, 3}, // CAEMP3BankLoader::CAEMP3BankLoader()
    {"_ZN16CAEStaticChannelC1Etjt", nullptr, "puuu", "", 2, A_NONE, 0, -3, 3}, // CAEStaticChannel::CAEStaticChannel(unsigned short, unsigned int, unsigned short)
    {"_ZN17CAEMP3TrackLoader10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEMP3TrackLoader::Initialise()
    {"_ZN17CAEMP3TrackLoaderC1Ev", nullptr, "p", "", 2, A_NONE, 0, -3, 3}, // CAEMP3TrackLoader::CAEMP3TrackLoader()
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr, "pip", "", 1, A_NONE, 1, -1, 3}, // CInterestingEvents::Add(EType, CEntity*) non-static: disasm 0x5B8EF4 x0=this (field 0x14c), w1=type, x2=entity; spec "ip" lama melog low32 this + type sbg pointer asing
    {"_ZN19CAESmoothFadeThread10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAESmoothFadeThread::Initialise()
    {"_ZN19CAESmoothFadeThread5StartEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAESmoothFadeThread::Start()
    {"_ZN19CAEStreamingChannel10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEStreamingChannel::Initialise()
    {"alcOpenDevice", nullptr, "s", "", 2, A_NONE, 0, 2, 3},
    {"alcCreateContext", nullptr, "pp", "", 2, A_NONE, 0, 3, 3},
    {"alcMakeContextCurrent", nullptr, "p", "", 1, A_NONE, 1, -1, 3},
    {"alListenerf", nullptr, "i", "f", 0, A_NONE, 0, -1, 3},
    {"alListener3f", nullptr, "i", "fff", 0, A_NONE, 0, -1, 3},
    // Batch46: format V = isi vec6 saja; orig salinan
    // stack (asing), rev static rodata (DSO) -- tag
    // pointer beda, isi sama (pola A_LISTENERFV
    // test_batch_audio batch37).
    {"alListenerfv", nullptr, "iV", "", 0, A_NONE, 0, -1, 3},
    {"alDistanceModel", nullptr, "i", "", 0, A_NONE, 0, -1, 3},
    {"_Z14OS_MutexCreatePKc", nullptr, "s", "", 2, A_NONE, 0, 4, 3},
    {"_ZN19CAEStreamingChannelC1Et", nullptr, "pu", "", 2, A_NONE, 0, -3, 3}, // CAEStreamingChannel::CAEStreamingChannel(unsigned short)
    {"_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType", nullptr, "pppi", "", 2, A_EVENTCTOR, 0, -1, 3}, // CEventVehicleDamage::CEventVehicleDamage(CVehicle*, CEntity*, eWeaponType)
    {"_ZN19CEventVehicleDamageD2Ev", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CEventVehicleDamage::~CEventVehicleDamage()
    {"_ZN21CAEVehicleAudioEntity43StaticGetPlayerVehicleAudioSettingsForRadioEv", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio()
    {"_ZN21CAnimBlendAssociation14SetCurrentTimeEf", nullptr, "p", "f", 1, A_NONE, 1, -1, 3}, // CAnimBlendAssociation::SetCurrentTime(float)
    {"_ZN22CEventGunShotWhizzedByC1EP7CEntityRK7CVectorS4_b", nullptr, "ppppi", "", 2, A_EVENTCTOR, 0, -1, 3}, // CEventGunShotWhizzedBy::CEventGunShotWhizzedBy(CEntity*, CVector const&, CVector const&, bool)
    {"_ZN22CEventGunShotWhizzedByD1Ev", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CEventGunShotWhizzedBy::~CEventGunShotWhizzedBy()
    {"_ZN22WaterCreatureManager_c25TryToFreeUpWaterCreaturesEi", nullptr, "pi", "", 1, A_NONE, 1, -1, 3}, // WaterCreatureManager_c::TryToFreeUpWaterCreatures(int)
    {"_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi", nullptr, "pi", "", 1, A_NONE, 1, -1, 3}, // CAEPedWeaponAudioEntity::AddAudioEvent(int)
    {"_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic*)
    {"_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb", nullptr, "pppi", "", 1, A_NONE, 1, -1, 3}, // CPedDamageResponseCalculator::ComputeDamageResponse(CPed*, CPedDamageResponse&, bool)
    {"_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb", nullptr, "ppiii", "f", 2, A_CALCCTOR, 0, -1, 3}, // CPedDamageResponseCalculator::CPedDamageResponseCalculator(CEntity const*, float, eWeaponType, ePedPieceTypes, bool)
    {"_ZN28CPedDamageResponseCalculatorD1Ev", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CPedDamageResponseCalculator::~CPedDamageResponseCalculator()
    {"_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CCam::Get_TwoPlayer_AimVector(CVector&)
    {"_ZN4CPad10StartShakeEshj", nullptr, "piuu", "", 1, A_NONE, 1, -1, 3}, // CPad::StartShake(short, unsigned char, unsigned int)
    {"_ZN4CPad19StartShake_DistanceEshfff", nullptr, "piu", "fff", 1, A_NONE, 1, -1, 3}, // CPad::StartShake_Distance(short, unsigned char, float, float, float)
    {"_ZN4CPad5ClearEbb", nullptr, "pii", "", 1, A_NONE, 1, -1, 3}, // CPad::Clear(bool, bool)
    {"_ZN4CPed10GiveWeaponE11eWeaponTypejb", nullptr, "piui", "", 1, A_NONE, 1, -1, 3}, // CPed::GiveWeapon(eWeaponType, unsigned int, bool)
    {"_ZN4CPed13GetWeaponSlotE11eWeaponType", nullptr, "pi", "", 1, A_NONE, 1, -1, 3}, // CPed::GetWeaponSlot(eWeaponType)
    {"_ZN4CPed14GetWeaponSkillE11eWeaponType", nullptr, "pi", "", 1, A_NONE, 1, -1, 3}, // CPed::GetWeaponSkill(eWeaponType)
    {"_ZN4CPed14GetWeaponSkillEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CPed::GetWeaponSkill()
    {"_ZN4CPed14IsPointerValidEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CPed::IsPointerValid()
    {"_ZN4CPed16SetCurrentWeaponE11eWeaponType", nullptr, "pi", "", 1, A_NONE, 1, -1, 3}, // CPed::SetCurrentWeapon(eWeaponType)
    {"_ZN4CPed17GetLocalDirectionERK9CVector2D", nullptr, "pp", "", 1, A_NONE, 0, -1, 3}, // CPed::GetLocalDirection(CVector2D const&)
    {"_ZN4CPed26GetTransformedBonePositionER5RwV3djb", nullptr, "ppui", "", 1, A_NONE, 1, -1, 3}, // CPed::GetTransformedBonePosition(RwV3d&, unsigned int, bool)
    {"_ZN4CPed3SayEtjfhhh", nullptr, "puuuuu", "f", 1, A_NONE, 1, -1, 3}, // CPed::Say(unsigned short, unsigned int, float, unsigned char, unsigned char, unsigned char)
    {"_ZN4Fx_c12AddTyreBurstER7CVectorS1_", nullptr, "ppp", "", 1, A_NONE, 1, -1, 3}, // Fx_c::AddTyreBurst(CVector&, CVector&)
    {"_ZN4Fx_c14TriggerGunshotEP7CEntityR7CVectorS3_b", nullptr, "ppppi", "", 1, A_NONE, 1, -1, 3}, // Fx_c::TriggerGunshot(CEntity*, CVector&, CVector&, bool)
    {"_ZN4Fx_c15AddBulletImpactER7CVectorS1_iif", nullptr, "pppii", "f", 1, A_NONE, 1, -1, 3}, // Fx_c::AddBulletImpact(CVector&, CVector&, int, int, float)
    {"_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_", nullptr, "pppp", "", 1, A_NONE, 1, -1, 3}, // Fx_c::CreateMatFromVec(RwMatrixTag*, CVector*, CVector*)
    {"_ZN4Fx_c19TriggerBulletSplashER7CVector", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // Fx_c::TriggerBulletSplash(CVector&)
    {"_ZN4Fx_c8AddBloodER7CVectorS1_if", nullptr, "pppi", "f", 1, A_NONE, 1, -1, 3}, // Fx_c::AddBlood(CVector&, CVector&, int, float)
    {"_ZN5CGame23CanSeeWaterFromCurrAreaEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CGame::CanSeeWaterFromCurrArea()
    {"_ZN6CBirds13HandleGunShotEPK7CVectorS2_", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CBirds::HandleGunShot(CVector const*, CVector const*)
    {"_ZN6CDebug8DebugLogEPKcz", nullptr, "s", "", 1, A_NONE, 1, -1, 3}, // CDebug::DebugLog(char const*, ...)
    {"_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector", nullptr, "p", "fff", 1, A_NONE, 1, -1, 3}, // CGlass::WasGlassHitByBullet(CEntity*, CVector)
    {"_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc", nullptr, "iiuis", "", 1, A_NONE, 1, -1, 3}, // CRadar::SetEntityBlip(eBlipType, int, unsigned int, eBlipDisplay, char*)
    {"_ZN6CRadar15ChangeBlipScaleEii", nullptr, "ii", "", 1, A_NONE, 1, -1, 3}, // CRadar::ChangeBlipScale(int, int)
    {"_ZN6CRadar16ChangeBlipColourEij", nullptr, "iu", "", 1, A_NONE, 1, -1, 3}, // CRadar::ChangeBlipColour(int, unsigned int)
    {"_ZN6CRopes15IsCarriedByRopeEP9CPhysical", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CRopes::IsCarriedByRope(CPhysical*)
    {"_ZN6CStats21GetPercentageProgressEv", nullptr, "", "", 3, A_NONE, 0, -1, 3}, // CStats::GetPercentageProgress()
    {"_ZN6CStats24UpdateStatsWhenWeaponHitEi", nullptr, "i", "", 1, A_NONE, 1, -1, 3}, // CStats::UpdateStatsWhenWeaponHit(int)
    {"_ZN6CWorld12UseDetonatorEP7CEntity", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CWorld::UseDetonator(CEntity*)
    {"_ZN6CWorld14SetPedsChokingEffffP7CEntity", nullptr, "p", "ffff", 1, A_NONE, 1, -1, 3}, // CWorld::SetPedsChoking(float, float, float, float, CEntity*)
    {"_ZN6CWorld20ResetLineTestOptionsEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CWorld::ResetLineTestOptions()
    {"_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb", nullptr, "ppiiiiiii", "", 1, A_NONE, 1, -1, 3}, // CWorld::GetIsLineOfSightClear(CVector const&, CVector const&, bool, bool, bool, bool, bool, bool, bool)
    {"_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb", nullptr, "piiiiii", "ffff", 2, A_NONE, 0, 7, 3}, // CWorld::TestSphereAgainstWorld(CVector, float, CEntity*, bool, bool, bool, bool, bool, bool)
    {"_ZN6CWorld3AddEP7CEntity", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CWorld::Add(CEntity*)
    {"_ZN6CWorld6RemoveEP7CEntity", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CWorld::Remove(CEntity*)
    {"_ZN6List_c10RemoveHeadEv", nullptr, "", "", 2, A_REMOVEHEAD, 0, 10, 3}, // List_c::RemoveHead()
    {"_ZN6List_c7AddItemEP10ListItem_c", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // List_c::AddItem(ListItem_c*)
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf", nullptr, "pp", "f", 1, A_NONE, 1, -1, 3}, // CCamera::IsSphereVisible(CVector const&, float)
    {"_ZN7CEntity16AttachToRwObjectEP8RwObjectb", nullptr, "ppi", "", 1, A_NONE, 1, -1, 3}, // CEntity::AttachToRwObject(RwObject*, bool)
    {"_ZN7CEntity17RegisterReferenceEPPS_", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CEntity::RegisterReference(CEntity**)
    {"_ZN7CEntity18DetachFromRwObjectEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CEntity::DetachFromRwObject()
    {"_ZN7CEntity9IsVisibleEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CEntity::IsVisible()
    {"_ZN7CMatrix12SetTranslateEfff", nullptr, "p", "fff", 0, A_SETTRANSLATE, 0, -1, 3}, // CMatrix::SetTranslate(float, float, float)
    {"_ZN7CMatrix7RotateZEf", nullptr, "p", "f", 0, A_ROTATEZ, 0, -1, 3}, // CMatrix::RotateZ(float)
    {"_ZN7CMatrix9SetRotateEfff", nullptr, "p", "fff", 0, A_SETROTATE, 0, -1, 3}, // CMatrix::SetRotate(float, float, float)
    {"_ZN7CMatrixC1EP11RwMatrixTagb", nullptr, "ppi", "", 2, A_MATRIXCOPY, 0, -1, 3}, // CMatrix::CMatrix(RwMatrixTag*, bool)
    {"_ZN7CMatrixaSERKS_", nullptr, "pp", "", 2, A_SILENT, 0, -1, 3}, // CMatrix::operator=(CMatrix const&)
    {"_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", nullptr, "pvvpi", "f", 1, A_NONE, 1, -1, 3}, // CObject::ObjectDamage(float, CVector*, CVector*, CEntity*, eWeaponType)
    {"_ZN7CObjectC1Eib", nullptr, "pii", "", 2, A_NONE, 0, -3, 3}, // CObject::CObject(int, bool)
    {"_ZN7CObjectnwEm", nullptr, "pu", "", 2, A_ENTITYNEW, 0, -1, 3}, // CObject::operator new(unsigned long)
    {"_ZN7CWeapon35EvaluateTargetForHeatSeekingMissileEP7CEntityR7CVectorS3_fbS1_", nullptr, "pppip", "f", 2, A_NONE, 0, 7, 3}, // CWeapon::EvaluateTargetForHeatSeekingMissile(CEntity*, CVector&, CVector&, float, bool, CEntity*)
    {"_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CAESound::RegisterWithPhysicalEntity(CEntity*)
    {"_ZN8CColLineC1ERK7CVectorS2_", nullptr, "ppp", "", 2, A_COLLINE, 0, -1, 3}, // CColLine::CColLine(CVector const&, CVector const&)
    {"_ZN8CFileMgr4SeekEyii", nullptr, "uii", "", 1, A_NONE, 1, -1, 3}, // CFileMgr::Seek(unsigned long long, int, int)
    {"_ZN8CFileMgr6SetDirEPKc", nullptr, "s", "", 1, A_NONE, 1, -1, 3}, // CFileMgr::SetDir(char const*)
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr, "ss", "", 2, A_OPENFILE, 0, -1, 3}, // CFileMgr::OpenFile(char const*, char const*)
    {"_ZN8CGeneral16LimitRadianAngleEf", nullptr, "", "f", 3, A_LIMITANGLE, 0, -1, 3}, // CGeneral::LimitRadianAngle(float)
    {"_ZN8CPickups12PictureTakenEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CPickups::PictureTaken()
    {"_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CShadows::GunShotSetsOilOnFire(CVector const*, CVector const*)
    {"_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector", nullptr, "ppi", "ffff", 1, A_NONE, 1, -1, 3}, // CVehicle::InflictDamage(CEntity*, eWeaponType, float, CVector)
    {"_ZN8CVehicle18GetGasTankPositionEv", nullptr, "p", "", 4, A_COORS, 0, -1, 3}, // CVehicle::GetGasTankPosition()
    {"_ZN9CBuildingC1Ev", nullptr, "p", "", 2, A_NONE, 0, -3, 3}, // CBuilding::CBuilding()
    {"_ZN9CBuildingnwEm", nullptr, "pu", "", 2, A_ENTITYNEW, 0, -1, 3}, // CBuilding::operator new(unsigned long)
    {"_ZN9CColModel12AllocateDataEiiiiib", nullptr, "piiiiii", "", 1, A_NONE, 1, -1, 3}, // CColModel::AllocateData(int, int, int, int, int, bool)
    {"_ZN9CColPointaSERKS_", nullptr, "pp", "", 2, A_COLASSIGN, 0, -1, 3}, // CColPoint::operator=(CColPoint const&)
    {"_ZN9CPhysical10ApplyForceE7CVectorS0_b", nullptr, "pi", "ffffff", 1, A_NONE, 1, -1, 3}, // CPhysical::ApplyForce(CVector, CVector, bool)
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", nullptr, "p", "fff", 1, A_NONE, 1, -1, 3}, // CPhysical::ApplyMoveForce(CVector)
    {"_ZN9CPhysical14ApplyTurnForceE7CVectorS0_", nullptr, "p", "ffffff", 1, A_NONE, 1, -1, 3}, // CPhysical::ApplyTurnForce(CVector, CVector)
    {"_ZN9CPhysical14ProcessControlEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CPhysical::ProcessControl()
    {"_ZN9CPhysical15AddToMovingListEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CPhysical::AddToMovingList()
    {"_ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat", nullptr, "pppp", "", 1, A_NONE, 1, -1, 3}, // CPhysical::AttachEntityToEntity(CEntity*, CVector*, RtQuat*)
    {"_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh", nullptr, "pip", "", 1, A_NONE, 1, -1, 3}, // CPhysical::CanPhysicalBeDamaged(eWeaponType, unsigned char*)
    {"_ZN9CPhysical8GetSpeedE7CVector", nullptr, "p", "fff", 3, A_NONE, 0, -1, 3}, // CPhysical::GetSpeed(CVector)
    {"_ZN9CTxdStore11FindTxdSlotEPKc", nullptr, "s", "", 1, A_NONE, 3, -1, 3}, // CTxdStore::FindTxdSlot(char const*)
    {"_ZN9CTxdStore13PopCurrentTxdEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CTxdStore::PopCurrentTxd()
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", nullptr, "is", "", 1, A_NONE, 1, -1, 3}, // CTxdStore::SetCurrentTxd(int, char const*)
    {"_ZN9CTxdStore14PushCurrentTxdEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CTxdStore::PushCurrentTxd()
    {"_ZN9OALSource11QueueBufferEP9OALBuffer", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // OALSource::QueueBuffer(OALBuffer*)
    {"_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_", nullptr, "pppp", "f", 1, A_NONE, 1, -1, 3}, // cBuoyancy::ProcessBuoyancy(CPhysical*, float, CVector*, CVector*)
    {"_ZNK12CEventDamage10AffectsPedEP4CPed", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CEventDamage::AffectsPed(CPed*) const
    {"_ZNK12CTaskManager13GetActiveTaskEv", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // CTaskManager::GetActiveTask() const
    {"_ZNK12CTaskManager21GetSimplestActiveTaskEv", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // CTaskManager::GetSimplestActiveTask() const
    {"_ZNK14CDamageManager14GetPanelStatusEi", nullptr, "pi", "", 1, A_NONE, 0, -1, 3}, // CDamageManager::GetPanelStatus(int) const
    {"_ZNK16CPedIntelligence13GetTaskUseGunEv", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // CPedIntelligence::GetTaskUseGun() const
    {"_ZNK4CPed8IsPlayerEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CPed::IsPlayer() const
    {"_ZNK7CMatrix8UpdateRWEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CMatrix::UpdateRW() const
    {"__stack_chk_fail", nullptr, "", "", 0, A_SILENT, 0, -1, 3}, // __stack_chk_fail
    {"asinf", nullptr, "", "", 3, A_ASINF, 0, -1, 3}, // asinf
    {"snprintf", nullptr, "sui", "", 1, A_NONE, 0, -1, 3}, // snprintf
    // Batch67: rev fortify wrapper snprintf lokal
    // (pass_object_size) memanggil __vsnprintf_chk, orig
    // snprintf polos -- slot GOT __vsnprintf_chk hanya di
    // libdtrev (TERAMATI relokasi artefak batch66), jadi
    // panggilan rev tak ter-log dan log beda di
    // GetDataStream. Stub chk di bawah me-log baris yang
    // sama persis dengan snprintfStub.
    {"__vsnprintf_chk", nullptr, "sui", "", 1, A_NONE, 0, -1, 3},
    {"srand", nullptr, "", "", 0, A_SRAND, 0, -1, 3}, // srand
    {"sscanf", nullptr, "ss", "", 1, A_NONE, 0, -1, 3}, // sscanf
    {"strcat", nullptr, "", "", 2, A_STRCAT, 0, -1, 3}, // strcat
    {"strlen", nullptr, "", "", 1, A_STRLEN, 0, -1, 3}, // strlen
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
    "_ZN11CWaterLevel15RenderBoatWakesEv",
    "_ZN11CWaterLevel17AddWaterLevelQuadEii7CRenPariiS0_iiS0_iiS0_j",
    "_ZN11CWaterLevel19RenderSeaBedSegmentEiiffff",
    "_ZN11CWaterLevel19RenderWaterTriangleEii7CRenPariiS0_iiS0_",
    "_ZN11CWaterLevel20RenderWaterRectangleEiiii7CRenParS0_S0_S0_",
    "_ZN11CWaterLevel21AddWaterLevelTriangleEii7CRenPariiS0_iiS0_j",
    "_ZN11CWaterLevel25FillQuadsAndTrianglesListEv",
    "_ZN11CWaterLevel27RenderDetailedSeaBedSegmentEiiffff",
    "_ZN13BreakObject_c12SetBreakInfoEP11BreakInfo_ti",
    "_ZN13BreakObject_c12SetGroupDataEP11RwMatrixTagP5RwV3df",
    "_ZN15CAEStreamThread7ServiceEv",
    "_ZN15CProjectileInfo16RemoveProjectileEPS_P11CProjectile",
    "_ZN16CAEAudioHardware18InitOpenALListenerEv",
    "_ZN17ProcSurfaceInfo_c9AddObjectE7CVectorS0_h",
    "_ZN19CAEStreamingChannel13PrepareStreamEP19CAEStreamingDecoderab",
    "_ZN20CAERadioTrackManager13CheckForPauseEv",
    "_ZN20CAERadioTrackManager18UpdateRadioVolumesEv",
    "_ZN20CAERadioTrackManager21CheckForStationRetuneEv",
    "_ZN20CAERadioTrackManager26CheckForTrackConcatenationEv",
    "_ZN20CAERadioTrackManager27CheckForMissionStatsChangesEv",
    "_ZN20CAERadioTrackManager32CheckForStationRetuneDuringPauseEv",
    "_ZN21CAEVehicleAudioEntity12ProcessNitroER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity13AddAudioEventEif",
    "_ZN21CAEVehicleAudioEntity14ProcessVehicleEP9CPhysical",
    "_ZN21CAEVehicleAudioEntity16PlayReverseSoundEsff",
    "_ZN21CAEVehicleAudioEntity17ProcessBoatEngineER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity17ProcessGenericJetEhR14cVehicleParamsfffff",
    "_ZN21CAEVehicleAudioEntity18JustWreckedVehicleEv",
    "_ZN21CAEVehicleAudioEntity18ProcessMovingPartsER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity19ProcessDummyBicycleER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity19ProcessEngineDamageER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity20ProcessPlayerBicycleER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity20ProcessPlayerCombineER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity20ProcessRainOnVehicleER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity21ProcessSpecialVehicleER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity22ProcessTrainTrackSoundER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity22ProcessVehicleFlatTyreER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity22ProcessVehicleSkiddingER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity23ProcessDummyTrainEngineER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity23ProcessVehicleRoadNoiseER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity24JustGotInVehicleAsDriverEv",
    "_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainBrakesER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity25ProcessDummyVehicleEngineER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity26ProcessPlayerVehicleEngineER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity27GetFreqForPlayerEngineSoundER14cVehicleParamss",
    "_ZN21CAEVehicleAudioEntity27JustGotOutOfVehicleAsDriverEv",
    "_ZN21CAEVehicleAudioEntity28ProcessVehicleSirenAlarmHornER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity30RequestNewPlayerCarEngineSoundEsff",
    "_ZN23CAEPedSpeechAudioEntity17LoadAndPlaySpeechEj",
    "_ZN23CAEPedSpeechAudioEntity18GetSoundAndBankIDsEsPs",
    "_ZN23CAEPedSpeechAudioEntity28CanWePlayGlobalSpeechContextEs",
    "_ZN23CAEPedSpeechAudioEntity28GetSpeechContextVolumeOffsetEs",
    "_ZN7CObject14ResetDoorAngleEv",
    "_ZN7CObject7ExplodeEv",
    "_ZN7CWeapon10FireSniperEP4CPedP7CEntityP7CVector",
    "_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df",
    "_ZN7CWeapon12DoDoomAimingEP7CEntityP7CVectorS3_",
    "_ZN7CWeapon14DoBulletImpactEP7CEntityS1_P7CVectorS3_P9CColPointi",
    "_ZN7CWeapon14FireAreaEffectEP7CEntityP7CVectorS1_S3_",
    "_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb",
    "_ZN7CWeapon14FireProjectileEP7CEntityP7CVectorS1_S3_f",
    "_ZN7CWeapon14SetUpPelletColEiP7CEntityS1_R7CVectorR9CColPointR7CMatrix",
    "_ZN7CWeapon14TakePhotographEP7CEntityP7CVector",
    "_ZN7CWeapon17FireM16_1stPersonEP4CPed",
    "_ZN7CWeapon19DoDriveByAutoAimingEP7CEntityP8CVehicleP7CVectorS5_b",
    "_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi",
    "_ZN7CWeapon21FireInstantHitFromCarEP8CVehiclebb",
    "_ZN7CWeapon22FireInstantHitFromCar2E7CVectorS0_P8CVehicleP7CEntity",
    "_ZN7CWeapon31CheckForShootingVehicleOccupantEPP7CEntityP9CColPoint11eWeaponTypeRK7CVectorS8_",
    "_ZN7CWeapon31PickTargetForHeatSeekingMissileE7CVectorS0_fP7CEntitybS2_",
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
    // Batch67 opt-in: virt slot 1 decoder FillBuffer
    // (this, buffer, size, int* flag) menulis *flag = 0.
    // CAEStreamingChannel::FillBuffer membaca flag yang
    // tak terinisialisasi di orig; tanpa ini cabang
    // sesudah decoder FillBuffer bergantung residu stack
    // per sisi (batch66 streaming service: orig virt5
    // GetSampleRate cabang next-stream, rev virt3
    // GetStreamPlayTimeMs cabang flag==0).
    bool virtFlagZero = false;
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
    std::vector<std::string> lines;
    int eventAnimId = 0x10;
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
    static unsigned char scratch[0x1000]; // GB tak dikenal: fail-closed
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
        h = hashRegion(g_obj[g_side][i], 0x1000, h);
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
        case 'v': {
            s += ptrTag(v);
            if (v) { const float* q=(const float*)v;
                s += "(" + hex32(fbits(q[0])) + "," + hex32(fbits(q[1])) +
                     "," + hex32(fbits(q[2])) + ")"; }
            break; }
        case 'V': {
            if (v) { const float* q=(const float*)v;
                s += "vec(";
                for (int i=0;i<6;++i)
                    s += (i?",":"") + hex32(fbits(q[i]));
                s += ")"; }
            else s += "NULL";
            break; }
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
        nameEq(n, "exp2f") ||
        nameEq(n, "asinf")) {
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
        } else {
            v = (float)std::asin((double)a.f[0]);
        }
    } else if (nameEq(n, "atan2f") || nameEq(n, "powf")) {
        v = real ? reinterpret_cast<float (*)(float, float)>(real)(
                       a.f[0], a.f[1])
                 : (float)(nameEq(n, "atan2f")
                               ? std::atan2((double)a.f[0],
                                            (double)a.f[1])
                               : std::pow((double)a.f[0],
                                          (double)a.f[1]));
    } else if (nameEq(n, "strlen")) {
        size_t r;
        if (real) {
            r = reinterpret_cast<size_t (*)(const char*)>(real)(
                (const char*)a.x[0]);
        } else {
            r = strLenOwn((const char*)a.x[0]);
        }
        *ret = (void*)(uintptr_t)r;
        return true;
    } else if (nameEq(n, "strcat")) {
        if (real) {
            *ret = reinterpret_cast<char* (*)(char*, const char*)>(
                real)((char*)a.x[0], (const char*)a.x[1]);
        } else {
            *ret = strCatOwn((char*)a.x[0], (const char*)a.x[1]);
        }
        return true;
    } else if (nameEq(n, "srand")) {
        unsigned seed = (unsigned)(uintptr_t)a.x[0];
        if (real)
            reinterpret_cast<void (*)(unsigned)>(real)(seed);
        else
            g_randFallback = seed ? seed : 1u;
        return true;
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
    if (sd.action == A_SILENT) {
        // CMatrix::operator= : orig PLT ter-log, rev
        // EntityPosition tidak memanggilnya (seaplane
        // batch40 @3 assign-vs-Normalise). Salin diam-diam
        // agar state klaim tetap benar, tanpa baris log.
        if (nameEq(sd.name, "_ZN7CMatrixaSERKS_") && a.x[0] && a.x[1]) {
            std::memcpy(a.x[0], a.x[1], 0x40);
            return a.x[0];
        }
        return nullptr;
    }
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

    case A_STRLEN: retInt = (long long)strLenOwn((const char*)a.x[0]); break;
    case A_STRCPY: std::strcpy((char*)a.x[0], (const char*)a.x[1]); retPtr=a.x[0]; break;
    case A_STRCAT: retPtr=strCatOwn((char*)a.x[0], (const char*)a.x[1]); break;
    case A_SRAND: break;
    case A_ASINF: retFloat = std::asin(a.f[0]); break;
    case A_LIMITANGLE: {
        float v=a.f[0]; const float pi=3.14159265358979323846f;
        while (v>pi) v-=2.0f*pi; while (v<-pi) v+=2.0f*pi;
        retFloat=v; break; }
    case A_LOADLINE: {
        static char buf[512];
        int idx=count-1;
        if (presetState().lines.empty()) { retPtr=nullptr; break; }
        if (idx>=(int)presetState().lines.size()) idx=(int)presetState().lines.size()-1;
        std::strncpy(buf,presetState().lines[idx].c_str(),sizeof buf-1); buf[sizeof buf-1]=0;
        retPtr=buf; extra=",baris="+strTag(buf); break; }
    case A_OPENFILE: retPtr=nextPtr(id,sd.defPtr,a.x[0]); if(!retPtr) retPtr=(void*)(intptr_t)12345; break;
    case A_VECOP: {
        // CrossProduct/Multiply3x3/matvec: hasil vec3 di floatRet,
        // dibedakan nama sink.
        const float* m=(const float*)a.x[0]; const float* v=(const float*)a.x[1];
        float r[3]={0,0,0};
        if (std::strstr(sd.name,"CrossProduct")) {
            r[0]=m[1]*v[2]-m[2]*v[1]; r[1]=m[2]*v[0]-m[0]*v[2]; r[2]=m[0]*v[1]-m[1]*v[0];
        } else {
            // RwMatrix: right(0..2,pad) up(4..6) at(8..10) pos(12..14)
            for(int i=0;i<3;++i) r[i]=m[i]*v[0]+m[4+i]*v[1]+m[8+i]*v[2];
            if (std::strstr(sd.name,"_Zml")) for(int i=0;i<3;++i) r[i]+=m[12+i];
        }
        presetState().coors[0]=r[0]; presetState().coors[1]=r[1]; presetState().coors[2]=r[2];
        break; }
    case A_NORMALISE: {
        float* v=(float*)a.x[0];
        float len=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
        if (len>0) { v[0]/=len; v[1]/=len; v[2]/=len; }
        retFloat=len; break; }
    case A_MATASSIGN: std::memcpy(a.x[0],a.x[1],0x40); retPtr=a.x[0]; break;
    case A_COLASSIGN: std::memcpy(a.x[0],a.x[1],0x30); retPtr=a.x[0]; break;
    case A_INVERT: std::memcpy(a.x[1],a.x[0],0x40); retPtr=a.x[1]; break;
    case A_ENTITYNEW: {
        size_t size=(size_t)(uintptr_t)a.x[0];
        retPtr=arenaAlloc(size);
        if (retPtr) { std::memset(retPtr,0,size);
            void* vt=(void*)g_fakeVtable; std::memcpy(retPtr,&vt,8); }
        extra=",size="+num((long long)size); break; }
    case A_ALLOC_MATRIX: {
        // entity+0x18 = OBJ3 matrix fabrikasi
        void* m=(void*)g_obj[g_side][3];
        std::memcpy((char*)a.x[0]+0x18,&m,8); break; }
    case A_EVENTCTOR:
        std::memset(a.x[0],0,0x80);
        *(int32_t*)((char*)a.x[0]+0x34)=presetState().eventAnimId;
        *(float*)((char*)a.x[0]+0x38)=1.0f;
        retPtr=a.x[0]; break;
    case A_CALCCTOR: std::memset(a.x[0],0,0x40); retPtr=a.x[0]; break;
    case A_COLSPHERE: {
        float* q=(float*)a.x[0]; const float* c=(const float*)a.x[1];
        q[0]=c[0]; q[1]=c[1]; q[2]=c[2]; q[3]=a.f[0]; break; }
    case A_COLLINE:
        std::memcpy(a.x[0],a.x[1],12); std::memcpy((char*)a.x[0]+12,a.x[2],12);
        retPtr=a.x[0]; break;
    case A_MATRIXCOPY: std::memcpy(a.x[0],a.x[1],0x40); retPtr=a.x[0]; break;
    case A_SETTRANSLATE: {
        float* m=(float*)a.x[0];
        std::memset(m,0,0x40); m[0]=1; m[5]=1; m[10]=1;
        m[12]=a.f[0]; m[13]=a.f[1]; m[14]=a.f[2]; break; }
    case A_ROTATEZ: {
        float* m=(float*)a.x[0]; float c=std::cos(a.f[0]), s=std::sin(a.f[0]);
        float r0=m[0],r1=m[1],u0=m[4],u1=m[5];
        m[0]=r0*c-u0*s; m[1]=r1*c-u1*s; m[4]=r0*s+u0*c; m[5]=r1*s+u1*c; break; }
    case A_SETROTATE: {
        float* m=(float*)a.x[0];
        std::memset(m,0,0x40);
        float cx=std::cos(a.f[0]),sx=std::sin(a.f[0]);
        float cy=std::cos(a.f[1]),sy=std::sin(a.f[1]);
        float cz=std::cos(a.f[2]),sz=std::sin(a.f[2]);
        m[0]=cz*cy; m[1]=sz*cy; m[2]=-sy;
        m[4]=cz*sy*sx-sz*cx; m[5]=sz*sy*sx+cz*cx; m[6]=cy*sx;
        m[8]=cz*sy*cx+sz*sx; m[9]=sz*sy*cx-cz*sx; m[10]=cy*cx;
        break; }
    case A_TRANSFORMPTS: {
        // RwV3dTransformPoints(out,in,count,matrix)
        float* o=(float*)a.x[0]; const float* in=(const float*)a.x[1];
        int n=(int)(intptr_t)a.x[2]; const float* m=(const float*)a.x[3];
        if (n<0) n=0; if (n>64) n=64;
        for(int i=0;i<n;++i){ float x=in[3*i],y=in[3*i+1],z=in[3*i+2];
            o[3*i]=m[0]*x+m[4]*y+m[8]*z+m[12];
            o[3*i+1]=m[1]*x+m[5]*y+m[9]*z+m[13];
            o[3*i+2]=m[2]*x+m[6]*y+m[10]*z+m[14]; }
        retPtr=a.x[0]; break; }
    case A_REMOVEHEAD: retPtr=nextPtr(id,sd.defPtr,a.x[0]); break;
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
        sd.action != A_REQNEWSOUND && sd.action != A_MISSIONNAME &&
        sd.action != A_STRCPY && sd.action != A_STRCAT &&
        sd.action != A_LOADLINE && sd.action != A_OPENFILE &&
        sd.action != A_MATASSIGN && sd.action != A_COLASSIGN &&
        sd.action != A_INVERT && sd.action != A_ENTITYNEW &&
        sd.action != A_EVENTCTOR && sd.action != A_CALCCTOR &&
        sd.action != A_COLLINE && sd.action != A_MATRIXCOPY &&
        sd.action != A_TRANSFORMPTS && sd.action != A_REMOVEHEAD)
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

// Stub variadic khusus: sscanf/snprintf/RenderAddTri/DebugLog.
// Log format+hasil, efek nyata deterministik; isi seberang sink
// tidak diklaim.
int sscanfStub(const char* line, const char* fmt, ...) {
    int id = sinkId("sscanf");
    if (!recActive()) return 0;
    RecGuard recGuard;
    ++g_sinkCount[id]; int count=g_sinkCount[id];
    va_list ap; va_start(ap, fmt);
    int n=0; const char* p=line;
    for (const char* f=fmt; *f; ++f) {
        if (*f!='%') continue;
        ++f; if (*f=='%') continue;
        while (*f && std::strchr("0123456789.*",*f)) ++f;
        if (!*f) break;
        void* outp = va_arg(ap, void*);
        while (*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
        if (!*p) break;
        char* end=nullptr;
        if (*f=='f'||*f=='g'||*f=='e') { *(float*)outp=std::strtof(p,&end); }
        else if (*f=='d'||*f=='i') { *(int*)outp=(int)std::strtol(p,&end,10); }
        else if (*f=='u'||*f=='x') { *(unsigned*)outp=(unsigned)std::strtoul(p,&end,10); }
        else { break; }
        if (end==p) break;
        p=end; ++n;
        if (*p==',') ++p;
    }
    va_end(ap);
    out(std::string("sink:sscanf(")+strTag(line)+","+strTag(fmt)+")="+num(n));
    maybeMutate("sscanf",count);
    return n;
}
int snprintfStub(char* dst, size_t cap, const char* fmt, ...) {
    int id = sinkId("snprintf");
    va_list ap; va_start(ap, fmt);
    int n = std::vsnprintf(dst, cap, fmt, ap);
    va_end(ap);
    if (!recActive()) return n;
    RecGuard recGuard;
    ++g_sinkCount[id]; int count=g_sinkCount[id];
    out(std::string("sink:snprintf(")+strTag(fmt)+")="+strTag(dst)+"="+num(n));
    maybeMutate("snprintf",count);
    return n;
}
int vsnprintfChkStub(char* dst, size_t cap, int flag, size_t objsize,
                     const char* fmt, va_list ap) {
    (void)flag; (void)objsize;
    int id = sinkId("snprintf");
    int n = std::vsnprintf(dst, cap, fmt, ap);
    if (!recActive()) return n;
    RecGuard recGuard;
    ++g_sinkCount[id]; int count=g_sinkCount[id];
    out(std::string("sink:snprintf(")+strTag(fmt)+")="+strTag(dst)+"="+num(n));
    maybeMutate("snprintf",count);
    return n;
}
void renderAddTriStub(float f0,float f1,float f2,float f3,float f4,float f5,
                      float f6,float f7,float f8,float f9,float f10,float f11,
                      float f12,float f13,float f14,float f15,
                      int i0,int i1,int i2,int i3,int i4,int i5,int i6,int i7,
                      int i8,int i9,int i10,int i11) {
    const char* nm="_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii";
    int id=sinkId(nm);
    if (!recActive()) return;
    RecGuard recGuard;
    ++g_sinkCount[id]; int count=g_sinkCount[id];
    float fs[16]={f0,f1,f2,f3,f4,f5,f6,f7,f8,f9,f10,f11,f12,f13,f14,f15};
    int is[12]={i0,i1,i2,i3,i4,i5,i6,i7,i8,i9,i10,i11};
    std::string s=std::string("sink:")+nm+"(";
    for(int i=0;i<16;++i){ if(i)s+=","; s+="f"+hex32(fbits(fs[i])); }
    for(int i=0;i<12;++i){ s+=","+num(is[i]); }
    s+=")";
    out(s);
    maybeMutate(nm,count);
}
int debugLogStub(const char* fmt, ...) {
    const char* nm="_ZN6CDebug8DebugLogEPKcz";
    int id=sinkId(nm);
    if (!recActive()) return 0;
    RecGuard recGuard;
    ++g_sinkCount[id]; int count=g_sinkCount[id];
    out(std::string("sink:")+nm+"("+strTag(fmt)+")=1");
    maybeMutate(nm,count);
    return 1;
}

// Stub per sink via tabel fungsi yang diisi makro.
void* g_sinkStub[kNumSinks] = {};
template <int ID> void* stubFor() {
    if (nameEq(kSinks[ID].name, "sscanf"))
        return (void*)&sscanfStub;
    if (nameEq(kSinks[ID].name, "snprintf"))
        return (void*)&snprintfStub;
    if (nameEq(kSinks[ID].name, "__vsnprintf_chk"))
        return (void*)&vsnprintfChkStub;
    if (nameEq(kSinks[ID].name,
               "_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii"))
        return (void*)&renderAddTriStub;
    if (nameEq(kSinks[ID].name, "_ZN6CDebug8DebugLogEPKcz"))
        return (void*)&debugLogStub;
    return kSinks[ID].ret == 3
               ? (void*)&sinkStubF<ID>
               : (kSinks[ID].ret == 4 ? (void*)&sinkStubV<ID>
                                      : (void*)&sinkStub<ID>);
}
template <int... Is>
void fillStubs(std::integer_sequence<int, Is...>) {
    void* arr[] = {stubFor<Is>()...};
    for (int i = 0; i < kNumSinks; ++i) g_sinkStub[i] = arr[i];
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
    const char* n = kRealRun[ID];
    if (std::strstr(n, "GetFreqFor") || std::strstr(n, "GetVolumeOffset") ||
        std::strstr(n, "GetBaseVolume") || std::strstr(n, "GetVolFor"))
        return (void*)&realStubF<ID>;
    return (void*)&realStub<ID>;
}
template <int... Is>
void fillRealStubs(std::integer_sequence<int, Is...>) {
    void* arr[] = {realStubFor<Is>()...};
    for (int i = 0; i < kNumReal; ++i) g_realStub[i] = arr[i];
}
// Virtual palsu: stub berbeda per slot.
template <int SLOT>
void* virtStub(void* a0, void* a1, void* a2, void* a3, void* a4,
               void* a5, void* a6, void* a7, float f0, float f1,
               float f2, float f3, float f4, float f5, float f6,
               float f7) {
    (void)a2; (void)a4; (void)a5; (void)a6; (void)a7;
    (void)f2; (void)f3; (void)f4; (void)f5; (void)f6; (void)f7;
    if (!recActive()) return nullptr;
    RecGuard recGuard;
    if (SLOT == 1 && presetState().virtFlagZero && a3)
        *static_cast<int*>(a3) = 0;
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
    void* arr[] = {(void*)&virtStub<Is>...};
    for (int i = 0; i < 64; ++i) g_fakeVtable[i] = arr[i];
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
    c.check(ok, "batch3 fn orig/rev klaim");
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
    c.check(ok, "batch3 orig alamat ledger");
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
    c.check(ok, "batch3 global tidak tumpang-tindih");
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
    c.check(ok, "batch3 slot GOT data global kedua DSO");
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
            c.check(false, (std::string("batch3 GOT sink hilang ") +
                            kSinks[i].name)
                               .c_str());
            ok = false;
        }
    }
    for (int i = 0; i < kNumReal; ++i) {
        g_realFn[i][0] = c.origFn(kRealRun[i]);
        g_realFn[i][1] = c.revFn(kRealRun[i]);
        if (!g_realFn[i][0] || !g_realFn[i][1]) {
            c.check(false, (std::string("batch3 real-run hilang ") +
                            kRealRun[i])
                               .c_str());
            ok = false;
            continue;
        }
        int found[2] = {0, 0};
        patchAll(kRealRun[i], nullptr, g_realStub[i], found);
    }
    c.check(ok, "batch3 GOT patch sink+real-run");
    claimByName()[0][claim.mangled] = g_claimFn[0];
    claimByName()[1][claim.mangled] = g_claimFn[1];
    for (const ClaimDef& e : g_extraClaims) {
        void* of = c.origFn(e.mangled);
        void* rf = c.revFn(e.mangled);
        bool good = of && rf &&
                    reinterpret_cast<uintptr_t>(of) == g_base[0] + e.addr;
        c.check(good, (std::string("batch3 klaim ekstra ") + e.mangled)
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
    // radioMgr nilai awal orig (TERAMATI .data 0x884EB0:
    // hanya +0x64 m_nHardwareClientHandle = -1, sisa 0x370
    // nol; rev BSS nol semua). Seed kedua storage sama agar
    // A/B simetris; tanpa ini mode-1 lama membuat state=
    // selalu beda di semua case batch3/4.
    {
        int gi = globalIndex("radioMgr");
        if (gi >= 0 && g_globals[gi].active)
            for (int s = 0; s < 2; ++s)
                if (g_globals[gi].storage[s]) {
                    int32_t v = -1;
                    std::memcpy((unsigned char*)g_globals[gi].storage[s] + 0x64,
                                &v, 4);
                }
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
// ------------------------------------------------ seed batch3
void argVal(int i, long long v) {
    if (i < 6) presetState().argPtr[i] = (void*)(intptr_t)v;
    else presetState().argI[i] = v;
}
void argFlt(int i, float v) { presetState().argF[i] = v; }
void setVec(int base, uint32_t off, float x, float y, float z) {
    setF(base, off, x); setF(base, off + 4, y); setF(base, off + 8, z);
}
void seedMatrix(int obj, float px = 10.0f, float py = 20.0f,
                float pz = 1.0f) {
    setF(obj, 0x00, 1.0f); setF(obj, 0x14, 1.0f); setF(obj, 0x28, 1.0f);
    setVec(obj, 0x30, px, py, pz);
}
void seedEntityObj(int obj, int typeByte = 0, int16_t model = 411) {
    setVtable(obj);
    setVec(obj, 0x08, 10.0f, 20.0f, 1.0f);
    setP(obj, 0x18, 3);
    setP(obj, 0x20, 8);              // rwObject OBJ8
    setV(obj, 0x32, 1, model);
    setV(obj, 0x5A, 0, typeByte);
    setV(obj, 0x584, 4, 0);
    seedMatrix(3);
    setVtable(8);
    setP(8, 0x08, 8, 0x40);          // rw frame -> matrix area
    seedMatrix(8, 10.0f, 20.0f, 1.0f);
    // frame matrix at OBJ8+0x60 (rwObject+8 -> frame, +0x20 matrix)
    setF(8, 0x60, 1.0f); setF(8, 0x74, 1.0f); setF(8, 0x88, 1.0f);
    setVec(8, 0x90, 10.0f, 20.0f, 1.0f);
}
void seedCommon() {
    setV(GB("timerMs"), 0, 4, 100000);
    setV(GB("timerPrevMs"), 0, 4, 99900);
    setV(GB("frameCounter"), 0, 4, 640);
    setF(GB("timeStep"), 0, 1.0f);
    setF(GB("timeScale"), 0, 1.0f);
    setP(GB("eventVolumes"), 0, 4);
    for (int i = 0; i < 256; ++i) setV(4, i, 0, 200);
    // camera: matrix ptr +0x18, pos +0x08, cam base byte +0x5F=0,
    // CamMode int16 +0x186, front +0x2E0, source +0x2EC
    setP(GB("camera"), 0x18, 3);
    setVec(GB("camera"), 0x08, 0.0f, 0.0f, 2.0f);
    setV(GB("camera"), 0x43, 0, 0);
    setV(GB("camera"), 0x5F, 0, 0);
    setV(GB("camera"), 0x186, 1, 0);
    setVec(GB("camera"), 0x2E0, 0.0f, 1.0f, 0.0f);
    setVec(GB("camera"), 0x2EC, 0.0f, 0.0f, 2.0f);
    seedMatrix(3, 0.0f, 0.0f, 2.0f);
    // model info ptrs -> OBJ7 for a range of models
    for (int m = 0; m < 64; ++m) setP(GB("modelPtrs"), m * 8, 7);
    setP(GB("modelPtrs"), 411 * 8, 7);
    setP(GB("modelPtrs"), 400 * 8, 7);
    setVtable(7);
    setP(7, 0x30, 7, 0x100);         // col model area
    setV(7, 0x134, 4, 0);
    // object info entry 0
    setF(GB("objectInfo"), 0x18, 1.0f);
    setV(GB("objectInfo"), 0x1F, 0, 0);
    setV(GB("objectInfo"), 0x20, 3, 0);
    setVec(GB("objectInfo"), 0x24, -999.0f, 0.0f, 0.0f);
    setV(GB("noTempObjects"), 0, 1, 3);
    presetState().virtRet = {1, 1, 1, 1, 1, 1, 1, 1};
}
void seedWeaponInfo(int type = 22) {
    // OBJ9 weapon info
    setV(9, 0x00, 3, 1);            // fire type instant
    setF(9, 0x04, 50.0f);
    setF(9, 0x08, 80.0f);
    setV(9, 0x0C, 3, 346);
    setV(9, 0x14, 3, 2);
    setV(9, 0x18, 4, 0);
    setV(9, 0x20, 1, 17);
    setV(9, 0x22, 1, 25);
    setVec(9, 0x24, 0.1f, 0.2f, 0.3f);
    setF(9, 0x38, 1.0f);
    setF(9, 0x40, 0.0f); setF(9, 0x44, 1.0f);
    setF(9, 0x68, 0.01f);
    setV(9, 0x6C, 3, 0);
    (void)type;
}
void seedWeapon(int type = 22, int state = 0, int clip = 10,
                int total = 100) {
    seedCommon();
    seedWeaponInfo(type);
    setV(-1, 0x00, 3, type);
    setV(-1, 0x04, 3, state);
    setV(-1, 0x08, 3, clip);
    setV(-1, 0x0C, 3, total);
    setV(-1, 0x10, 4, 0);
    // owner ped OBJ0, target OBJ1, origin OBJ2, dir/targetPos OBJ5
    seedEntityObj(0, 3 << 3 | 3, 0); // ent type bits ped-ish
    setV(0, 0x5A, 0, 3);
    setP(0, 0x18, 3);
    setP(0, 0x470, 6);               // ped weapon audio entity
    setP(0, 0x538, 6, 0x100);        // intelligence
    setVtable(6, 0x100);
    setV(0, 0x584, 4, 0);
    setF(0, 0x6AC, 100.0f);
    setV(0, 0x698, 0, 1);
    setV(0, 0x720, 3, 0);
    setP(0, 0x540, 6, 0x200);        // player data
    setF(6, 0x200, 1.0f);
    seedEntityObj(1, 3, 0);
    setV(1, 0x5A, 0, 3);
    setF(1, 0x6AC, 100.0f);
    setVec(2, 0, 10.0f, 20.0f, 1.5f);
    setVec(5, 0, 12.0f, 30.0f, 1.5f);
    setVtable(5, 0x40);
    argThis(0);
    argObj(1, 0);
}
void seedRadio(int status = 2, int station = 3) {
    seedCommon();
    setV(-1, 0x00, 0, 0);
    setV(-1, 0x64, 3, 1);
    setV(-1, 0x68, 3, status);
    setF(-1, 0x80, 0.0f);
    // requested +0x88, active +0xC4 (tRadioSettings stride 0x3C)
    for (int base : {0x88, 0xC4}) {
        for (int i = 0; i < 5; ++i) {
            setV(-1, base + i * 4, 3, 100 + i);
            setV(-1, base + 0x2C + i, 0, 2);
            setV(-1, base + 0x33 + i, 0, i);
        }
        setV(-1, base + 0x14, 3, 100);
        setV(-1, base + 0x18, 3, 99);
        setV(-1, base + 0x1C, 3, 5000);
        setV(-1, base + 0x20, 3, 60000);
        setV(-1, base + 0x24, 0, 0);
        setV(-1, base + 0x25, 0, station);
        setV(-1, base + 0x26, 0, 1);
        setF(-1, base + 0x28, 1.0f);
        setV(-1, base + 0x31, 0, 2);
    }
    // tracking list +0x100 stride 0x2C
    for (int s = 0; s < 14; ++s) {
        int b = 0x100 + s * 0x2C;
        setV(-1, b + 0x00, 3, 10000);
        setV(-1, b + 0x04, 3, 20000);
        setV(-1, b + 0x08, 3, 30000);
        setV(-1, b + 0x0C, 3, 90000);
        setV(-1, b + 0x10, 3, 95000);
        setV(-1, b + 0x14, 3, 4000);
        for (int i = 0; i < 3; ++i) {
            setV(-1, b + 0x18 + i * 4, 3, 100 + i);
            setV(-1, b + 0x24 + i, 0, 2);
        }
        setV(-1, b + 0x27, 0, 1);
        setV(-1, b + 0x28, 0, 10);
    }
    setV(GB("clockDays"), 0, 0, 2);
    setV(GB("clockHours"), 0, 0, 12);
    argThis(0);
}
void seedSpeech() {
    seedCommon();
    seedEntityObj(0, 3, 0);
    setP(-1, 0x08, 0);
    setV(-1, 0xB8, 0, 1);
    setV(-1, 0xBA, 1, 1);
    setV(-1, 0xBC, 1, 2);
    setV(-1, 0xC0, 0, 0);
    setV(-1, 0xD4, 1, -1);
    setF(-1, 0xD8, -6.0f);
    for (int i = 0; i < 6; ++i) {
        int b = i * 0x28;
        setV(GB("slots"), b, 0, 0);
        setV(GB("slots"), b + 0x18, 1, -1);
        setV(GB("slots"), b + 0x1A, 1, -1);
    }
    argThis(0);
}
void seedStreamChannel(int status = -3) {
    seedCommon();
    g_hashThis = 0x24100;
    setVtable(-1);
    // oalSource OBJ0
    seedEntityObj(0, 0, 0);
    setV(0, 0x08, 4, 2);
    setV(0, 0x0C, 4, 77);
    setV(0, 0x34, 6, (long long)fbits(0.75f));
    setV(0, 0x38, 3, 0x1012);
    setP(-1, 0x08, 0);
    setF(-1, 0x20, -6.0f);
    setV(-1, 0x26, 1, 0);
    setV(-1, 0x28, 4, 44100);
    setV(-1, 0x2C, 4, 44100);
    setV(-1, 0x33, 0, 1);
    setV(-1, 0x39, 0, 0);
    setV(-1, 0x3B, 0, 2);
    setP(-1, 0x40, -1, 0x48);
    // current stream decoder OBJ1 (vtable palsu, m_pStream +8)
    setVtable(1);
    setP(1, 0x08, 2);
    setVtable(2);
    setP(-1, 0x24048, 1);
    setP(-1, 0x24050, 1);
    setV(-1, 0x24058, 3, status);
    setV(-1, 0x24078, 3, 0);
    presetState().processedSeq = {0x1012, 0x1012, 4096, 0x1012};
    presetState().virtRet = {44100, 44100, 44100, 44100};
    argThis(0);
}
void seedTrackLoader() {
    seedCommon();
    setV(-1, 0x00, 0, 1);
    setV(-1, 0x04, 4, 10);   // m_numTracks
    setV(-1, 0x08, 4, 2);    // m_numPacks
    // tTrackLookup stride 0xC: PackFile u8 +0,
    // FileOffset +4, NumBytes +8 (AEMP3TrackLoader.h)
    setP(-1, 0x10, 0);
    for (int i = 0; i < 10; ++i) {
        setV(0, i * 12, 0, 0);
        setV(0, i * 12 + 4, 4, i * 1000);
        setV(0, i * 12 + 8, 4, 500);
    }
    // tStreamPackFile stride 0x10: BaseFilename char[9]
    // inline +0, FileLSN +0xC
    setP(-1, 0x18, 1);
    for (int i = 0; i < 2; ++i) {
        setStr(1, i * 16, i ? "RADIO" : "CUTSCENE");
        setV(1, i * 16 + 12, 4, 7);
    }
    // zipFiles OSArray +0x28 -> data OBJ5, zip OBJ6
    setArray(-1, 0x28, 4, 2, 5);
    setP(5, 0, 6);
    setP(5, 8, 6);
    setVtable(6);            // ZIPFile::Find slot 0
    setArray(6, 0x08, 4, 4, 7); // entries OSArray
    for (int i = 0; i < 4; ++i) {
        setV(7, i * 16, 4, i * 1000);     // offset
        setV(7, i * 16 + 4, 4, 500);      // length
        setP(7, i * 16 + 8, 2);           // filename
    }
    setStr(2, 0, "Track_001.mp3");
    presetState().virtRet = {1, 1, 1};
    argThis(0);
}
void seedObjectThis() {
    seedCommon();
    seedEntityObj(1, 4, 411);
    setVtable(-1);
    setVec(-1, 0x08, 10.0f, 20.0f, 1.0f);
    setP(-1, 0x18, 3);
    setP(-1, 0x20, 8);
    setV(-1, 0x32, 1, 411);
    setV(-1, 0x5A, 0, 4);
    setF(-1, 0x68, 0.1f); setF(-1, 0x6C, 0.0f); setF(-1, 0x70, 0.0f);
    setF(-1, 0xB0, 100.0f);
    setF(-1, 0x1B8, 100.0f);
    setV(-1, 0x1A4, 4, 0);
    setV(-1, 0x1A8, 3, 20);
    setV(-1, 0x1C4, 4, 0);
    setV(-1, 0xE8, 0, 0);
    argThis(0);
}
void seedPool() {
    // object pool OBJ10 struct, objects OBJ11 besar, byteMap OBJ10+0x100
    setP(GB("objectPool"), 0, 10);
    setP(10, 0x00, 11);
    setP(10, 0x08, 10, 0x100);
    setV(10, 0x10, 3, 4);
    setV(10, 0x14, 3, 0);
    for (int i = 0; i < 4; ++i) setV(10, 0x100 + i, 0, 0x80);
    setV(10, 0x100 + 1, 0, 0);
    setP(GB("pedPool"), 0, 10, 0x200);
    setP(10, 0x200, 11);
    setP(10, 0x208, 10, 0x300);
    setV(10, 0x210, 3, 2);
    for (int i = 0; i < 2; ++i) setV(10, 0x300 + i, 0, 0);
}
void seedWater() {
    seedCommon();
    setV(GB("waterConfig"), 0, 3, 0);
    setV(GB("numWaterQuads"), 0, 3, 1);
    setV(GB("numWaterTris"), 0, 3, 1);
    setV(GB("blocksOutside"), 0, 3, 1);
    setV(GB("blocksX"), 0, 3, -1);
    setV(GB("blocksY"), 0, 3, 5);
    setF(GB("flowX"), 0, 0.5f);
    setF(GB("flowY"), 0, 0.25f);
    setF(GB("wavyness"), 0, 0.5f);
    setP(GB("gpWaterTex"), 0, 7);
    setP(GB("gpSeaBedTex"), 0, 7);
    setP(GB("wakeTex"), 0, 7);
    // vertices: stride diasumsikan 0x14 (x,y int + renpar)
    for (int i = 0; i < 8; ++i) {
        setV(GB("waterVerts"), i * 0x14, 3, i * 10);
        setV(GB("waterVerts"), i * 0x14 + 4, 3, i * 7);
        setF(GB("waterVerts"), i * 0x14 + 8, 1.0f);
    }
    // quad/tri flags + indices (layout longgar, hash yang bicara)
    setV(GB("waterQuads"), 0, 2, 1);
    setV(GB("waterTris"), 0, 2, 1);
    for (int i = 0; i < 16; ++i) {
        setF(GB("timeCycle"), i * 4, 100.0f + i);
    }
    setF(GB("timeCycle"), 0x68, 30.0f);
    setF(GB("timeCycle"), 0x6C, 60.0f);
    setF(GB("timeCycle"), 0x70, 90.0f);
    setF(GB("timeCycle"), 0x74, 128.0f);
}

} // namespace batch3_aw

using namespace batch3_aw;

// ------------------------------------------------ kasus batch3
// Tiap klaim: cabang utama + tepi/gate + mutasi/reentransi di
// sink/real-run/virtual yang pasti terpanggil pada skrip itu.

DT_TEST(batch3, b3_mp3_get_data_stream,
        "_ZN17CAEMP3TrackLoader13GetDataStreamEj") {
    Sides sides;
    if (!setup(c, sides, {"_ZN17CAEMP3TrackLoader13GetDataStreamEj", 0x33990C})) return;
    script(c, "getdatastream utama", [](int) {
        claimTag("_ZN17CAEMP3TrackLoader13GetDataStreamEj", 0x33990C);
        seedTrackLoader(); argVal(1, 3);
        g_want = {"snprintf", "CAEDataStreamC1"};
    });
    script(c, "getdatastream gate track", [](int) {
        claimTag("_ZN17CAEMP3TrackLoader13GetDataStreamEj", 0x33990C);
        seedTrackLoader(); argVal(1, 99);
        g_absent = {"snprintf"};
    });
    script(c, "getdatastream mutasi snprintf", [](int) {
        claimTag("_ZN17CAEMP3TrackLoader13GetDataStreamEj", 0x33990C);
        seedTrackLoader(); argVal(1, 1);
        mutateAt("snprintf", {MP(-1, 0x04, 4, 10)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_hw_initialise, "_ZN16CAEAudioHardware10InitialiseEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN16CAEAudioHardware10InitialiseEv", 0x46C890})) return;
    script(c, "hw initialise utama", [](int) {
        claimTag("_ZN16CAEAudioHardware10InitialiseEv", 0x46C890);
        seedCommon(); g_hashThis = 0xE00; argThis(0);
        g_want = {"CAEMP3BankLoaderC1", "CAEStreamingChannelC1"};
    });
    script(c, "hw initialise bank gagal", [](int) {
        claimTag("_ZN16CAEAudioHardware10InitialiseEv", 0x46C890);
        seedCommon(); g_hashThis = 0xE00; argThis(0);
        R("_ZN16CAEMP3BankLoader10InitialiseEv", {0});
        g_absent = {"CAEStreamingChannelC1"};
    });
    script(c, "hw initialise reentransi trackloader", [](int) {
        claimTag("_ZN16CAEAudioHardware10InitialiseEv", 0x46C890);
        seedCommon(); g_hashThis = 0xE00; argThis(0);
        R("_ZN16CAEMP3BankLoader10InitialiseEv", {0, 0});
        reenterAt("_ZN17CAEMP3TrackLoaderC1Ev");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch3, b3_speech_add_say,
        "_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh") {
    Sides sides;
    if (!setup(c, sides, {"_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh", 0x4757C0})) return;
    auto args = []() {
        argVal(1, 52); argVal(2, -1); argVal(3, 0);
        argFlt(0, 0.0f); argVal(4, 0); argVal(5, 0); argVal(6, 0);
    };
    script(c, "addsay utama", [&](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh", 0x4757C0);
        seedSpeech(); args();
        g_want = {"ResolveProbability"};
    });
    script(c, "addsay disabled gate", [&](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh", 0x4757C0);
        seedSpeech(); setV(-1, 0xB8, 0, 0); args();
        g_absent = {"ResolveProbability"};
    });
    script(c, "addsay mutasi resolve", [&](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh", 0x4757C0);
        seedSpeech(); args();
        mutateAt("_ZN15CAEAudioUtility18ResolveProbabilityEf",
                 {MP(-1, 0xC0, 0, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_radio_service, "_ZN20CAERadioTrackManager7ServiceEi") {
    Sides sides;
    if (!setup(c, sides, {"_ZN20CAERadioTrackManager7ServiceEi", 0x47B340})) return;
    script(c, "radio service status2", [](int) {
        claimTag("_ZN20CAERadioTrackManager7ServiceEi", 0x47B340);
        seedRadio(2); argVal(1, 5000);
        R("_ZN16CAEAudioHardware17GetPlayingTrackIDEv", {-2});
        g_want = {"GetPlayingTrackID"};
    });
    script(c, "radio service status0", [](int) {
        claimTag("_ZN20CAERadioTrackManager7ServiceEi", 0x47B340);
        seedRadio(0); argVal(1, 0);
        g_want = {"PlayTrack"};
    });
    script(c, "radio service mutasi playtime", [](int) {
        claimTag("_ZN20CAERadioTrackManager7ServiceEi", 0x47B340);
        seedRadio(3); argVal(1, 100);
        mutateAt("_ZN16CAEAudioHardware9StopTrackEv",
                 {MP(-1, 0x68, 3, 6)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_radio_track_station,
        "_ZN20CAERadioTrackManager17TrackRadioStationEah") {
    Sides sides;
    if (!setup(c, sides, {"_ZN20CAERadioTrackManager17TrackRadioStationEah", 0x47DEFC})) return;
    // Batch67: seedRadio menyetel GameClockDaysWhenStopped
    // =1, jam 10; clockDays=2, clockHours=12, jadi gate
    // awal TrackRadioStation (GameClockHoursSince=26 > 5)
    // return 0 di ketiga skrip lama -- utama/lama lulus
    // vakum, reentransi gagal model mutasi hilang
    // (batch66). Bypass gate per stasiun
    // (GameClockDaysWhenStopped=-1 di tracking+0x27) dan
    // elapsed nyata dari timerMs seedCommon=100000,
    // GameTimeWhenStoppedMs seed=95000, periode
    // 10000/20000/30000. Mutasi di sink
    // GetRandomNumberInRange di dalam QueueUpTracks-
    // ForStation, bukan nama real-run QueueUp itu sendiri
    // (orig direct-bl tanpa slot GOT; mutasi nama
    // real-run hanya terpicu sisi rev).
    script(c, "trackstation utama", [](int) {
        claimTag("_ZN20CAERadioTrackManager17TrackRadioStationEah", 0x47DEFC);
        seedRadio(2);
        setV(-1, 0x100 + 3 * 0x2C + 0x27, 0, -1);
        argVal(1, 3); argVal(2, 0);
        // elapsed 5000 -> clamp 7000 <= p0, slot 0,
        // OldTrackTypes[0]=2 -> QueueUp(3, index, 3)
        g_want = {"GetRandomNumberInRange"};
    });
    script(c, "trackstation lama", [](int) {
        claimTag("_ZN20CAERadioTrackManager17TrackRadioStationEah", 0x47DEFC);
        seedRadio(2);
        setV(-1, 0x100 + 3 * 0x2C + 0x27, 0, -1);
        setV(-1, 0x100 + 3 * 0x2C + 0x10, 3, 0);
        argVal(1, 3); argVal(2, 1);
        // elapsed 100000 > p0+p1+p2 dan <= p2+154744
        // -> QueueUp(3, index, 4), PlayTime 65000
        g_want = {"GetRandomNumberInRange"};
    });
    script(c, "trackstation mutasi queue", [](int) {
        claimTag("_ZN20CAERadioTrackManager17TrackRadioStationEah", 0x47DEFC);
        seedRadio(2);
        setV(-1, 0x100 + 12 * 0x2C + 0x27, 0, -1);
        argVal(1, 12); argVal(2, 0);
        // elapsed 7000 slot 0, OldTrackTypes[0]=2
        // -> QueueUp(12, index, 4) -> GetRandomNumberInRange
        mutateAt("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
                 {MP(-1, 0x68, 3, 2)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_streaming_service,
        "_ZN19CAEStreamingChannel7ServiceEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN19CAEStreamingChannel7ServiceEv", 0x486240})) return;
    script(c, "streaming service refill", [](int) {
        claimTag("_ZN19CAEStreamingChannel7ServiceEv", 0x486240);
        seedStreamChannel(-3);
        presetState().virtFlagZero = true;
        g_want = {"UpdateStatus"};
    });
    script(c, "streaming service stopping", [](int) {
        claimTag("_ZN19CAEStreamingChannel7ServiceEv", 0x486240);
        seedStreamChannel(-5);
        setV(-1, 0x24078, 3, 7);
        g_want = {"UpdateStatus"};
    });
    script(c, "streaming service mutasi status", [](int) {
        claimTag("_ZN19CAEStreamingChannel7ServiceEv", 0x486240);
        seedStreamChannel(-1);
        presetState().virtFlagZero = true;
        mutateAt("_ZN15CAEAudioChannel12UpdateStatusEv",
                 {MP(-1, 0x24058, 3, -3)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_stream_thread_main,
        "_ZN15CAEStreamThread8MainLoopEPv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN15CAEStreamThread8MainLoopEPv", 0x486B9C})) return;
    auto seed = []() {
        seedCommon();
        setP(-1, 0x08, 0); setP(-1, 0x10, 1); setP(-1, 0x18, 2);
        setVtable(5); setP(-1, 0x20, 5);
        setV(-1, 0x30, 0, 1); setV(-1, 0x31, 0, 1);
        argThis(0); argVal(1, 0);
    };
    script(c, "mainloop satu iterasi", [&](int) {
        claimTag("_ZN15CAEStreamThread8MainLoopEPv", 0x486B9C);
        seed();
        mutateAt("_Z14OS_ThreadSleepi", {MP(-1, 0x31, 0, 0)});
        g_want = {"OS_SemaphoreWait", "mutasi("};
    });
    script(c, "mainloop inactive", [&](int) {
        claimTag("_ZN15CAEStreamThread8MainLoopEPv", 0x486B9C);
        seed(); setV(-1, 0x31, 0, 0);
        g_absent = {"OS_ThreadSleep"};
    });
    script(c, "mainloop reentransi sem", [&](int) {
        claimTag("_ZN15CAEStreamThread8MainLoopEPv", 0x486B9C);
        seed(); setV(-1, 0x31, 0, 0);
        reenterAt("_Z16OS_SemaphoreWaitPv");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch3, b3_veh_add_audio_event,
        "_ZN21CAEVehicleAudioEntity13AddAudioEventEif") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity13AddAudioEventEif", 0x487734})) return;
    script(c, "addaudioevent pintu", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity13AddAudioEventEif", 0x487734);
        seedVehicleAudio(); argVal(1, 0x4E); argFlt(0, 0.0f);
        g_want = {"IsSoundBankLoaded", "RequestNewSound"};
    });
    script(c, "addaudioevent gate bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity13AddAudioEventEif", 0x487734);
        seedVehicleAudio(); argVal(1, 0x5A); argFlt(0, 0.0f);
        R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts", {1, 0});
        g_absent = {"RequestNewSound"};
    });
    script(c, "addaudioevent splash mutasi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity13AddAudioEventEif", 0x487734);
        seedVehicleAudio(); argVal(1, 99); argFlt(0, 800.0f);
        mutateAt("_ZN15CAESoundManager15RequestNewSoundEP8CAESound",
                 {MP(GB("timerMs"), 0, 4, 100000)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_veh_service, "_ZN21CAEVehicleAudioEntity7ServiceEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity7ServiceEv", 0x489B78})) return;
    script(c, "veh service dummy", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity7ServiceEv", 0x489B78);
        seedVehicleAudio(); argThis(0);
        P("_Z13FindPlayerPedi", {0});
    });
    script(c, "veh service belum init", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity7ServiceEv", 0x489B78);
        seedVehicleAudio(); setV(-1, 0xB8, 0, 0); argThis(0);
        g_absent = {"FindPlayerPed"};
    });
    script(c, "veh service mutasi findvehicle", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity7ServiceEv", 0x489B78);
        seedVehicleAudio(); argThis(0);
        mutateAt("_ZN15CAEAudioUtility19FindVehicleOfPlayerEv",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_veh_just_got_in,
        "_ZN21CAEVehicleAudioEntity24JustGotInVehicleAsDriverEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity24JustGotInVehicleAsDriverEv", 0x48A19C})) return;
    script(c, "justgotin mobil", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity24JustGotInVehicleAsDriverEv", 0x48A19C);
        seedVehicleAudio(); setP(1, 0x5A0, 0); argThis(0);
        g_want = {"IsSoundBankLoaded"};
    });
    script(c, "justgotin sepeda", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity24JustGotInVehicleAsDriverEv", 0x48A19C);
        seedVehicleAudio(); setV(-1, 0x94, 0, 2); argThis(0);
    });
    script(c, "justgotin mutasi loadbank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity24JustGotInVehicleAsDriverEv", 0x48A19C);
        seedVehicleAudio(); argThis(0);
        R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts", {0});
        mutateAt("_ZN16CAEAudioHardware13LoadSoundBankEts",
                 {MP(-1, 0xBD, 0, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_veh_process_vehicle,
        "_ZN21CAEVehicleAudioEntity14ProcessVehicleEP9CPhysical") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity14ProcessVehicleEP9CPhysical", 0x48B0EC})) return;
    script(c, "processvehicle mobil dummy", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity14ProcessVehicleEP9CPhysical", 0x48B0EC);
        seedVehicleAudio(); argObj(1, 1);
    });
    script(c, "processvehicle sepeda player", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity14ProcessVehicleEP9CPhysical", 0x48B0EC);
        seedVehicleAudio(); setV(-1, 0x94, 0, 2);
        setV(-1, 0xB9, 0, 1); argObj(1, 1);
    });
    script(c, "processvehicle perahu mutasi", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity14ProcessVehicleEP9CPhysical", 0x48B0EC);
        seedVehicleAudio(); setV(-1, 0x94, 0, 3); argObj(1, 1);
        mutateAt("_ZN15CAEAudioUtility10AudioLog10Ef",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_veh_player_engine,
        "_ZN21CAEVehicleAudioEntity26ProcessPlayerVehicleEngineER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity26ProcessPlayerVehicleEngineER14cVehicleParams", 0x48CCF0})) return;
    script(c, "playerengine state0", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity26ProcessPlayerVehicleEngineER14cVehicleParams", 0x48CCF0);
        seedVehicleAudio(); setV(-1, 0xB9, 0, 1); argObj(1, 0);
        g_want = {"IsSoundBankLoaded"};
    });
    script(c, "playerengine gate bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity26ProcessPlayerVehicleEngineER14cVehicleParams", 0x48CCF0);
        seedVehicleAudio(); argObj(1, 0);
        R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts", {0});
        g_absent = {"GetAccelerate"};
    });
    script(c, "playerengine mutasi accel", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity26ProcessPlayerVehicleEngineER14cVehicleParams", 0x48CCF0);
        seedVehicleAudio(); setV(-1, 0xBD, 0, 5); argObj(1, 0);
        mutateAt("_ZN4CPad13GetAccelerateEv", {MP(-1, 0xBD, 0, 5)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_veh_player_jet, "_ZN21CAEVehicleAudioEntity16ProcessPlayerJetER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity16ProcessPlayerJetER14cVehicleParams", 0x491FE4})) return;
    script(c, "b3_veh_player_jet utama", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity16ProcessPlayerJetER14cVehicleParams", 0x491FE4);
        seedVehicleAudio(); setV(-1, 0x94, 0, 6);
        setV(-1, 0xB9, 0, 1); argObj(1, 0);
    });
    script(c, "b3_veh_player_jet lambat", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity16ProcessPlayerJetER14cVehicleParams", 0x491FE4);
        seedVehicleAudio(); setV(-1, 0x94, 0, 6);
        setF(0, 0x24, 0.05f); setF(0, 0x2C, 0.05f); argObj(1, 0);
    });
    script(c, "b3_veh_player_jet mutasi bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity16ProcessPlayerJetER14cVehicleParams", 0x491FE4);
        seedVehicleAudio(); setV(-1, 0x94, 0, 6); argObj(1, 0);
        mutateAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}


DT_TEST(batch3, b3_veh_player_prop, "_ZN21CAEVehicleAudioEntity17ProcessPlayerPropER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity17ProcessPlayerPropER14cVehicleParams", 0x49230C})) return;
    script(c, "b3_veh_player_prop utama", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessPlayerPropER14cVehicleParams", 0x49230C);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4);
        setV(-1, 0xB9, 0, 1); argObj(1, 0);
    });
    script(c, "b3_veh_player_prop lambat", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessPlayerPropER14cVehicleParams", 0x49230C);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4);
        setF(0, 0x24, 0.05f); setF(0, 0x2C, 0.05f); argObj(1, 0);
    });
    script(c, "b3_veh_player_prop mutasi bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessPlayerPropER14cVehicleParams", 0x49230C);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4); argObj(1, 0);
        mutateAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}


DT_TEST(batch3, b3_veh_dummy_prop, "_ZN21CAEVehicleAudioEntity16ProcessDummyPropER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity16ProcessDummyPropER14cVehicleParams", 0x492EC4})) return;
    script(c, "b3_veh_dummy_prop utama", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity16ProcessDummyPropER14cVehicleParams", 0x492EC4);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4);
        setV(-1, 0xB9, 0, 1); argObj(1, 0);
    });
    script(c, "b3_veh_dummy_prop lambat", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity16ProcessDummyPropER14cVehicleParams", 0x492EC4);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4);
        setF(0, 0x24, 0.05f); setF(0, 0x2C, 0.05f); argObj(1, 0);
    });
    script(c, "b3_veh_dummy_prop mutasi bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity16ProcessDummyPropER14cVehicleParams", 0x492EC4);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4); argObj(1, 0);
        mutateAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}


DT_TEST(batch3, b3_veh_player_heli, "_ZN21CAEVehicleAudioEntity17ProcessPlayerHeliER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity17ProcessPlayerHeliER14cVehicleParams", 0x493574})) return;
    script(c, "b3_veh_player_heli utama", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessPlayerHeliER14cVehicleParams", 0x493574);
        seedVehicleAudio(); setV(-1, 0x94, 0, 5);
        setV(-1, 0xB9, 0, 1); argObj(1, 0);
    });
    script(c, "b3_veh_player_heli lambat", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessPlayerHeliER14cVehicleParams", 0x493574);
        seedVehicleAudio(); setV(-1, 0x94, 0, 5);
        setF(0, 0x24, 0.05f); setF(0, 0x2C, 0.05f); argObj(1, 0);
    });
    script(c, "b3_veh_player_heli mutasi bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessPlayerHeliER14cVehicleParams", 0x493574);
        seedVehicleAudio(); setV(-1, 0x94, 0, 5); argObj(1, 0);
        mutateAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}


DT_TEST(batch3, b3_veh_ai_heli, "_ZN21CAEVehicleAudioEntity13ProcessAIHeliER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity13ProcessAIHeliER14cVehicleParams", 0x493A10})) return;
    script(c, "b3_veh_ai_heli utama", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity13ProcessAIHeliER14cVehicleParams", 0x493A10);
        seedVehicleAudio(); setV(-1, 0x94, 0, 5);
        setV(-1, 0xB9, 0, 1); argObj(1, 0);
    });
    script(c, "b3_veh_ai_heli lambat", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity13ProcessAIHeliER14cVehicleParams", 0x493A10);
        seedVehicleAudio(); setV(-1, 0x94, 0, 5);
        setF(0, 0x24, 0.05f); setF(0, 0x2C, 0.05f); argObj(1, 0);
    });
    script(c, "b3_veh_ai_heli mutasi bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity13ProcessAIHeliER14cVehicleParams", 0x493A10);
        seedVehicleAudio(); setV(-1, 0x94, 0, 5); argObj(1, 0);
        mutateAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}


DT_TEST(batch3, b3_veh_seaplane, "_ZN21CAEVehicleAudioEntity21ProcessPlayerSeaPlaneER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity21ProcessPlayerSeaPlaneER14cVehicleParams", 0x494358})) return;
    script(c, "b3_veh_seaplane utama", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity21ProcessPlayerSeaPlaneER14cVehicleParams", 0x494358);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4);
        setV(-1, 0xB9, 0, 1); argObj(1, 0);
    });
    script(c, "b3_veh_seaplane lambat", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity21ProcessPlayerSeaPlaneER14cVehicleParams", 0x494358);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4);
        setF(0, 0x24, 0.05f); setF(0, 0x2C, 0.05f); argObj(1, 0);
    });
    script(c, "b3_veh_seaplane mutasi bank", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity21ProcessPlayerSeaPlaneER14cVehicleParams", 0x494358);
        seedVehicleAudio(); setV(-1, 0x94, 0, 4); argObj(1, 0);
        mutateAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
                 {MP(-1, 0xBC, 0, 0)});
        g_want = {"mutasi("};
    });
}


DT_TEST(batch3, b3_veh_generic_jet, "_ZN21CAEVehicleAudioEntity17ProcessGenericJetEhR14cVehicleParamsfffff") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity17ProcessGenericJetEhR14cVehicleParamsfffff", 0x49493C})) return;
    auto args=[](){ argVal(1,1); argObj(2,0);
        argFlt(0,0.5f); argFlt(1,-6.0f); argFlt(2,1.0f);
        argFlt(3,0.5f); argFlt(4,0.25f); };
    script(c, "genericjet utama", [&](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessGenericJetEhR14cVehicleParamsfffff", 0x49493C);
        seedVehicleAudio(); setV(-1,0x94,0,6); args();
    });
    script(c, "genericjet diam", [&](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessGenericJetEhR14cVehicleParamsfffff", 0x49493C);
        seedVehicleAudio(); setF(0,0x24,0.0f); args(); argFlt(0,0.0f);
    });
    script(c, "genericjet reentransi bank", [&](int) {
        claimTag("_ZN21CAEVehicleAudioEntity17ProcessGenericJetEhR14cVehicleParamsfffff", 0x49493C);
        seedVehicleAudio(); args();
        reenterAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch3, b3_proj_add,
        "_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_") {
    Sides sides;
    if (!setup(c, sides, {"_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_", 0x6FE51C})) return;
    auto args = [](int type) {
        argObj(0, 0); argVal(1, type);
        argFlt(0, 10.0f); argFlt(1, 20.0f); argFlt(2, 1.5f);
        argFlt(3, 0.5f); argObj(2, 5); argObj(3, 1);
    };
    script(c, "addprojectile granat", [&](int) {
        claimTag("_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_", 0x6FE51C);
        seedWeapon(16); args(16);
    });
    script(c, "addprojectile roket", [&](int) {
        claimTag("_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_", 0x6FE51C);
        seedWeapon(35); args(35);
    });
    script(c, "addprojectile penuh mutasi", [&](int) {
        claimTag("_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_", 0x6FE51C);
        seedWeapon(16);
        for (int i = 0; i < 32; ++i)
            setV(GB("gaProj"), i * 0x38 + 0x1C, 0, 1);
        args(16);
        mutateAt("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
                 {MP(GB("gaProj"), 0x1C, 0, 1)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_proj_update, "_ZN15CProjectileInfo6UpdateEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN15CProjectileInfo6UpdateEv", 0x6FF218})) return;
    auto seed = [](int type) {
        seedWeapon(type);
        setV(GB("gaProj"), 0x00, 3, type);
        setP(GB("gaProj"), 0x08, 0);
        setV(GB("gaProj"), 0x18, 4, 1);
        setV(GB("gaProj"), 0x1C, 0, 1);
        setVec(GB("gaProj"), 0x20, 10.0f, 20.0f, 1.0f);
        seedEntityObj(5, 4, 342);
        setP(GB("apProj"), 0, 5);
        argVal(0, 0);
    };
    script(c, "projupdate granat kedaluwarsa", [&](int) {
        claimTag("_ZN15CProjectileInfo6UpdateEv", 0x6FF218);
        seed(16);
    });
    script(c, "projupdate kosong", [&](int) {
        claimTag("_ZN15CProjectileInfo6UpdateEv", 0x6FF218);
        seedWeapon(16); argVal(0, 0);
    });
    script(c, "projupdate mutasi timer", [&](int) {
        claimTag("_ZN15CProjectileInfo6UpdateEv", 0x6FF218);
        seed(17);
        mutateAt("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
                 {MP(GB("timerMs"), 0, 4, 100000)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_fire,
        "_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_", 0x700C64})) return;
    auto args = []() {
        argObj(1, 0); argObj(2, 2); argObj(3, 5);
        argObj(4, 1); argObj(5, 2);
        presetState().argI[6] = (long long)(uintptr_t)(g_obj[g_side][5]);
    };
    script(c, "fire pistol", [&](int) {
        claimTag("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_", 0x700C64);
        seedWeapon(22); args();
        g_want = {"GetWeaponInfo"};
    });
    script(c, "fire granat", [&](int) {
        claimTag("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_", 0x700C64);
        seedWeapon(16); args();
    });
    script(c, "fire state gate reentransi", [&](int) {
        claimTag("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_", 0x700C64);
        seedWeapon(22, 9); args();
        reenterAt("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch3, b3_weapon_fire_instant,
        "_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb", 0x701494})) return;
    auto args = []() {
        argObj(1, 0); argObj(2, 2); argObj(3, 5);
        argObj(4, 1); argObj(5, 2);
        presetState().argI[6] = 1; presetState().argI[7] = 0;
    };
    script(c, "fireinstant target los hit", [&](int) {
        claimTag("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb", 0x701494);
        seedWeapon(22); presetState().losHit = true; args();
        g_want = {"ProcessLineOfSight"};
    });
    script(c, "fireinstant shotgun miss", [&](int) {
        claimTag("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb", 0x701494);
        seedWeapon(25); presetState().losHit = false; args();
    });
    script(c, "fireinstant mutasi los", [&](int) {
        claimTag("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb", 0x701494);
        seedWeapon(22); presetState().losHit = true; args();
        mutateAt("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb",
                 {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_fire_sniper,
        "_ZN7CWeapon10FireSniperEP4CPedP7CEntityP7CVector") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon10FireSniperEP4CPedP7CEntityP7CVector", 0x702B20})) return;
    script(c, "firesniper utama", [](int) {
        claimTag("_ZN7CWeapon10FireSniperEP4CPedP7CEntityP7CVector", 0x702B20);
        seedWeapon(34); argObj(1, 0); argObj(2, 1); argObj(3, 2);
        g_want = {"FindPlayerPed", "AddBullet"};
    });
    script(c, "firesniper bukan player", [](int) {
        claimTag("_ZN7CWeapon10FireSniperEP4CPedP7CEntityP7CVector", 0x702B20);
        seedWeapon(34); argObj(1, 0); argObj(2, 1); argObj(3, 2);
        P("_Z13FindPlayerPedi", {1});
    });
    script(c, "firesniper mutasi bullet", [](int) {
        claimTag("_ZN7CWeapon10FireSniperEP4CPedP7CEntityP7CVector", 0x702B20);
        seedWeapon(34); argObj(1, 0); argObj(2, 1); argObj(3, 2);
        mutateAt("_ZN11CBulletInfo9AddBulletEP7CEntity11eWeaponType7CVectorS3_",
                 {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_fire_m16,
        "_ZN7CWeapon17FireM16_1stPersonEP4CPed") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon17FireM16_1stPersonEP4CPed", 0x702E54})) return;
    script(c, "firem16 los hit", [](int) {
        claimTag("_ZN7CWeapon17FireM16_1stPersonEP4CPed", 0x702E54);
        seedWeapon(31); setV(GB("camera"), 0x186, 1, 0x2D);
        presetState().losHit = true; argObj(1, 0);
        g_want = {"ProcessLineOfSight"};
    });
    script(c, "firem16 los miss", [](int) {
        claimTag("_ZN7CWeapon17FireM16_1stPersonEP4CPed", 0x702E54);
        seedWeapon(31); presetState().losHit = false; argObj(1, 0);
    });
    script(c, "firem16 reentransi info", [](int) {
        claimTag("_ZN7CWeapon17FireM16_1stPersonEP4CPed", 0x702E54);
        seedWeapon(31); argObj(1, 0);
        reenterAt("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch3, b3_weapon_fire_projectile,
        "_ZN7CWeapon14FireProjectileEP7CEntityP7CVectorS1_S3_f") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon14FireProjectileEP7CEntityP7CVectorS1_S3_f", 0x703274})) return;
    auto args = []() {
        argObj(1, 0); argObj(2, 2); argObj(3, 1); argObj(4, 5);
        argFlt(0, 0.5f);
    };
    script(c, "fireprojectile granat clear", [&](int) {
        claimTag("_ZN7CWeapon14FireProjectileEP7CEntityP7CVectorS1_S3_f", 0x703274);
        seedWeapon(16); args();
        R("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb", {1});
        g_want = {"AddProjectile"};
    });
    script(c, "fireprojectile granat blocked", [&](int) {
        claimTag("_ZN7CWeapon14FireProjectileEP7CEntityP7CVectorS1_S3_f", 0x703274);
        seedWeapon(16); args();
        R("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb", {0});
        P("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb", {-1});
    });
    script(c, "fireprojectile roket mutasi", [&](int) {
        claimTag("_ZN7CWeapon14FireProjectileEP7CEntityP7CVectorS1_S3_f", 0x703274);
        seedWeapon(35); args();
        mutateAt("_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_",
                 {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_take_photo,
        "_ZN7CWeapon14TakePhotographEP7CEntityP7CVector") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon14TakePhotographEP7CEntityP7CVector", 0x703D80})) return;
    script(c, "takephoto utama", [](int) {
        claimTag("_ZN7CWeapon14TakePhotographEP7CEntityP7CVector", 0x703D80);
        seedWeapon(43); seedPool();
        setV(GB("camera"), 0x186, 1, 0x2E);
        argObj(1, 0); argObj(2, 2);
        g_want = {"CreateFxSystem"};
    });
    script(c, "takephoto cammode gate", [](int) {
        claimTag("_ZN7CWeapon14TakePhotographEP7CEntityP7CVector", 0x703D80);
        seedWeapon(43); seedPool(); argObj(1, 0); argObj(2, 2);
    });
    script(c, "takephoto mutasi fx", [](int) {
        claimTag("_ZN7CWeapon14TakePhotographEP7CEntityP7CVector", 0x703D80);
        seedWeapon(43); seedPool();
        setV(GB("camera"), 0x186, 1, 0x2E);
        argObj(1, 0); argObj(2, 2);
        mutateAt("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
                 {MP(GB("photoFrames"), 0, 3, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_fire_from_car,
        "_ZN7CWeapon11FireFromCarEP8CVehiclebb") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon11FireFromCarEP8CVehiclebb", 0x7042D4})) return;
    auto seed = []() {
        seedWeapon(28);
        seedEntityObj(1, 2, 411);
        setV(1, 0x5A, 0, 2);
        setP(1, 0x5A0, 0);
        setV(1, 0x734, 3, 0);
        argObj(1, 1); argVal(2, 1); argVal(3, 0);
    };
    script(c, "firefromcar utama", [&](int) {
        claimTag("_ZN7CWeapon11FireFromCarEP8CVehiclebb", 0x7042D4);
        seed();
    });
    script(c, "firefromcar ammo gate", [&](int) {
        claimTag("_ZN7CWeapon11FireFromCarEP8CVehiclebb", 0x7042D4);
        seed(); setV(-1, 0x08, 3, 0); setV(-1, 0x0C, 3, 0);
    });
    script(c, "firefromcar mutasi findveh", [&](int) {
        claimTag("_ZN7CWeapon11FireFromCarEP8CVehiclebb", 0x7042D4);
        seed();
        mutateAt("_Z17FindPlayerVehicleib", {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_fire_instant_car,
        "_ZN7CWeapon21FireInstantHitFromCarEP8CVehiclebb") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon21FireInstantHitFromCarEP8CVehiclebb", 0x704418})) return;
    auto seed = []() {
        seedWeapon(28);
        seedEntityObj(1, 2, 411);
        setV(1, 0x5A, 0, 2);
        setP(1, 0x5A0, 0);
        setV(1, 0x734, 3, 0);
        setP(0, 0x20, 8);
        setP(0, 0x5C8, 6, 0x300);
        setV(6, 0x318, 3, 1);
        argObj(1, 1); argVal(2, 1); argVal(3, 0);
    };
    script(c, "fireinstantcar driver", [&](int) {
        claimTag("_ZN7CWeapon21FireInstantHitFromCarEP8CVehiclebb", 0x704418);
        seed();
        g_want = {"GetAnimHierarchyFromSkinClump"};
    });
    script(c, "fireinstantcar perahu", [&](int) {
        claimTag("_ZN7CWeapon21FireInstantHitFromCarEP8CVehiclebb", 0x704418);
        seed(); setV(1, 0x734, 3, 9); setP(1, 0x5A0, -2);
    });
    script(c, "fireinstantcar mutasi transform", [&](int) {
        claimTag("_ZN7CWeapon21FireInstantHitFromCarEP8CVehiclebb", 0x704418);
        seed();
        mutateAt("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
                 {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_check_occupant,
        "_ZN7CWeapon31CheckForShootingVehicleOccupantEPP7CEntityP9CColPoint11eWeaponTypeRK7CVectorS8_") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon31CheckForShootingVehicleOccupantEPP7CEntityP9CColPoint11eWeaponTypeRK7CVectorS8_", 0x704B18})) return;
    auto seed = []() {
        seedWeapon(22);
        seedEntityObj(1, 2, 411);
        setV(1, 0x5A, 0, 2);
        setP(1, 0x5A0, 0);
        setV(0, 0x58B, 0, 4);
        setP(5, 0x40, 1);
        argObj(1, 5, 0x40); argObj(2, 5, 0x80);
        argVal(3, 22); argObj(4, 2); argObj(5, 5);
    };
    script(c, "checkoccupant utama", [&](int) {
        claimTag("_ZN7CWeapon31CheckForShootingVehicleOccupantEPP7CEntityP9CColPoint11eWeaponTypeRK7CVectorS8_", 0x704B18);
        seed();
    });
    script(c, "checkoccupant bukan kendaraan", [&](int) {
        claimTag("_ZN7CWeapon31CheckForShootingVehicleOccupantEPP7CEntityP9CColPoint11eWeaponTypeRK7CVectorS8_", 0x704B18);
        seed(); setV(1, 0x5A, 0, 3);
    });
    script(c, "checkoccupant mutasi sphere", [&](int) {
        claimTag("_ZN7CWeapon31CheckForShootingVehicleOccupantEPP7CEntityP9CColPoint11eWeaponTypeRK7CVectorS8_", 0x704B18);
        seed();
        R("_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf", {1});
        mutateAt("_ZN10CColSphere3SetEfRK7CVectorhhh",
                 {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_bullet_impact,
        "_ZN7CWeapon14DoBulletImpactEP7CEntityS1_P7CVectorS3_P9CColPointi") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon14DoBulletImpactEP7CEntityS1_P7CVectorS3_P9CColPointi", 0x705C7C})) return;
    auto args = []() {
        argObj(1, 0); argObj(2, 1); argObj(3, 2);
        argObj(4, 5); argObj(5, 5, 0x80); argVal(6, 3);
    };
    script(c, "bulletimpact ped", [&](int) {
        claimTag("_ZN7CWeapon14DoBulletImpactEP7CEntityS1_P7CVectorS3_P9CColPointi", 0x705C7C);
        seedWeapon(22); args();
        g_want = {"AddTrace"};
    });
    script(c, "bulletimpact tanpa hit", [&](int) {
        claimTag("_ZN7CWeapon14DoBulletImpactEP7CEntityS1_P7CVectorS3_P9CColPointi", 0x705C7C);
        seedWeapon(22); args(); argVal(2, 0);
        presetState().argPtr[2] = nullptr;
    });
    script(c, "bulletimpact objek mutasi", [&](int) {
        claimTag("_ZN7CWeapon14DoBulletImpactEP7CEntityS1_P7CVectorS3_P9CColPointi", 0x705C7C);
        seedWeapon(22); setV(1, 0x5A, 0, 4); args();
        mutateAt("_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity",
                 {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_damage_event,
        "_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi", 0x706888})) return;
    auto args = []() {
        argObj(1, 1); argObj(2, 0); argVal(3, 22);
        argVal(4, 25); argVal(5, 3); argVal(6, 0);
    };
    script(c, "damageevent utama", [&](int) {
        claimTag("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi", 0x706888);
        seedWeapon(22); args();
        P("_ZNK12CTaskManager13GetActiveTaskEv", {6});
        g_want = {"PedDamageResponseCalculatorC1"};
    });
    script(c, "damageevent korban mati", [&](int) {
        claimTag("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi", 0x706888);
        seedWeapon(22); setF(1, 0x6AC, 0.0f); args();
        R("_ZNK4CPed7IsAliveEv", {0});
    });
    script(c, "damageevent mutasi compute", [&](int) {
        claimTag("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi", 0x706888);
        seedWeapon(22); args();
        mutateAt("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
                 {MP(-1, 0x08, 3, 9)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_weapon_fire_car2,
        "_ZN7CWeapon22FireInstantHitFromCar2E7CVectorS0_P8CVehicleP7CEntity") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon22FireInstantHitFromCar2E7CVectorS0_P8CVehicleP7CEntity", 0x707098})) return;
    auto args = []() {
        argFlt(0, 10.0f); argFlt(1, 20.0f); argFlt(2, 1.5f);
        argFlt(3, 12.0f); argFlt(4, 30.0f); argFlt(5, 1.5f);
        argObj(1, 1); argObj(2, 0);
    };
    script(c, "firecar2 los hit", [&](int) {
        claimTag("_ZN7CWeapon22FireInstantHitFromCar2E7CVectorS0_P8CVehicleP7CEntity", 0x707098);
        seedWeapon(28); seedEntityObj(1, 2, 411);
        presetState().losHit = true; args();
        g_want = {"ProcessLineOfSight"};
    });
    script(c, "firecar2 los miss", [&](int) {
        claimTag("_ZN7CWeapon22FireInstantHitFromCar2E7CVectorS0_P8CVehicleP7CEntity", 0x707098);
        seedWeapon(28); presetState().losHit = false; args();
    });
    script(c, "firecar2 reentransi info", [&](int) {
        claimTag("_ZN7CWeapon22FireInstantHitFromCar2E7CVectorS0_P8CVehicleP7CEntity", 0x707098);
        seedWeapon(28); args();
        reenterAt("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch3, b3_weapon_update, "_ZN7CWeapon6UpdateEP4CPed") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon6UpdateEP4CPed", 0x707730})) return;
    script(c, "weaponupdate firing", [](int) {
        claimTag("_ZN7CWeapon6UpdateEP4CPed", 0x707730);
        seedWeapon(25, 1); argObj(1, 0);
        g_want = {"GetWeaponInfo"};
    });
    script(c, "weaponupdate reloading", [](int) {
        claimTag("_ZN7CWeapon6UpdateEP4CPed", 0x707730);
        seedWeapon(22, 2); argObj(1, 0);
        P("_ZNK16CPedIntelligence13GetTaskUseGunEv", {6});
    });
    script(c, "weaponupdate mutasi skill", [](int) {
        claimTag("_ZN7CWeapon6UpdateEP4CPed", 0x707730);
        seedWeapon(22, 0); argObj(1, 0);
        mutateAt("_ZN4CPed14GetWeaponSkillE11eWeaponType",
                 {MP(-1, 0x04, 3, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_break_init, "_ZN13BreakObject_c4InitEP7CObjectP5RwV3dfi") {
    Sides sides;
    if (!setup(c, sides, {"_ZN13BreakObject_c4InitEP7CObjectP5RwV3dfi", 0x53A438})) return;
    auto seed = []() {
        seedObjectThis();
        // object OBJ1 rwObject OBJ8 type byte 1, plugin data
        setV(8, 0x00, 0, 1);
        setP(8, 0x30, 6);
        setV(GB("breakPlugin"), 0, 3, 0);
        setP(6, 0x00, 6, 0x100);      // break info
        setV(6, 0x100, 3, 1);         // version
        setV(6, 0x104, 3, 4);         // numVerts
        setP(6, 0x108, 6, 0x200);
        setP(6, 0x110, 6, 0x300);
        setP(6, 0x118, 6, 0x380);
        setV(6, 0x120, 3, 2);         // numTris
        setP(6, 0x128, 6, 0x400);
        setP(6, 0x130, 6, 0x480);
        setV(6, 0x138, 3, 1);         // numGroups
        setP(6, 0x140, 7);
        setVec(2, 0, 1.0f, 0.0f, 0.5f);
        argObj(1, 1); argObj(2, 2); argFlt(0, 1.0f); argVal(3, 1);
    };
    script(c, "breakinit utama", [&](int) {
        claimTag("_ZN13BreakObject_c4InitEP7CObjectP5RwV3dfi", 0x53A438);
        seed();
    });
    script(c, "breakinit tanpa info", [&](int) {
        claimTag("_ZN13BreakObject_c4InitEP7CObjectP5RwV3dfi", 0x53A438);
        seed(); setP(6, 0x00, -2);
    });
    script(c, "breakinit mutasi vertline", [&](int) {
        claimTag("_ZN13BreakObject_c4InitEP7CObjectP5RwV3dfi", 0x53A438);
        seed(); presetState().vertHit = true;
        mutateAt("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
                 {MP(-1, 0x10, 3, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_break_render, "_ZN13BreakObject_c6RenderEh") {
    Sides sides;
    if (!setup(c, sides, {"_ZN13BreakObject_c6RenderEh", 0x53ADC0})) return;
    auto seed = []() {
        seedCommon();
        setV(-1, 0x00, 0, 1);
        setV(-1, 0x01, 0, 1);
        setV(-1, 0x03, 0, 0);
        setV(-1, 0x04, 3, 1);
        setP(-1, 0x08, 0);
        // group OBJ0 stride 0x80, tris OBJ1
        seedMatrix(0);
        setV(0, 0x4E, 1, 1);
        setP(0, 0x50, 1);
        setP(0, 0x58, 7);
        setV(0, 0x78, 3, 100);
        for (int i = 0; i < 12; ++i) setF(1, i * 4, 1.0f + i);
        argThis(0); argVal(1, 0);
    };
    script(c, "breakrender utama", [&](int) {
        claimTag("_ZN13BreakObject_c6RenderEh", 0x53ADC0);
        seed();
        g_want = {"RenderBegin"};
    });
    script(c, "breakrender drawlast beda", [&](int) {
        claimTag("_ZN13BreakObject_c6RenderEh", 0x53ADC0);
        seed(); argVal(1, 1);
        g_absent = {"RenderAddTri"};
    });
    script(c, "breakrender mutasi begin", [&](int) {
        claimTag("_ZN13BreakObject_c6RenderEh", 0x53ADC0);
        seed();
        mutateAt("_Z11RenderBeginP8RwRasterP11RwMatrixTagj",
                 {MP(-1, 0x10, 3, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_object_ctor_dummy,
        "_ZN7CObjectC1EP12CDummyObject", "_ZN7CObjectC2EP12CDummyObject") {
    Sides sides;
    g_extraClaims = {{"_ZN7CObjectC2EP12CDummyObject", 0x53BCC4}};
    if (!setup(c, sides, {"_ZN7CObjectC1EP12CDummyObject", 0x53BCC4})) return;
    auto seed = []() {
        seedObjectThis();
        seedEntityObj(1, 4, 411);
        argObj(1, 1);
    };
    script(c, "object ctor dummy C1", [&](int) {
        claimTag("_ZN7CObjectC1EP12CDummyObject", 0x53BCC4);
        seed();
        g_want = {"SetModelIndexNoCreate"};
    });
    script(c, "object ctor dummy C2 tanpa rw", [&](int) {
        claimTag("_ZN7CObjectC2EP12CDummyObject", 0x53BCC4);
        seed(); setP(1, 0x20, -2);
    });
    script(c, "object ctor dummy mutasi", [&](int) {
        claimTag("_ZN7CObjectC1EP12CDummyObject", 0x53BCC4);
        seed();
        mutateAt("_ZN7CEntity21SetModelIndexNoCreateEj",
                 {MP(-1, 0x32, 1, 411)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_object_create, "_ZN7CObject6CreateEib") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObject6CreateEib", 0x53C19C})) return;
    script(c, "object create utama", [](int) {
        claimTag("_ZN7CObject6CreateEib", 0x53C19C);
        seedCommon(); seedPool();
        argVal(0, 411); argVal(1, 0);
    });
    script(c, "object create pool penuh", [](int) {
        claimTag("_ZN7CObject6CreateEib", 0x53C19C);
        seedCommon(); seedPool();
        for (int i = 0; i < 4; ++i) setV(10, 0x100 + i, 0, 0x80);
        argVal(0, 411); argVal(1, 1);
    });
    script(c, "object create reentransi model", [](int) {
        claimTag("_ZN7CObject6CreateEib", 0x53C19C);
        seedCommon(); seedPool();
        argVal(0, 411); argVal(1, 0);
        reenterAt("_ZN7CEntity21SetModelIndexNoCreateEj");
        g_want = {"reentransi("};
    });
}

DT_TEST(batch3, b3_object_create_dummy,
        "_ZN7CObject6CreateEP12CDummyObject") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObject6CreateEP12CDummyObject", 0x53C4E4})) return;
    script(c, "object create dummy utama", [](int) {
        claimTag("_ZN7CObject6CreateEP12CDummyObject", 0x53C4E4);
        seedCommon(); seedPool(); seedEntityObj(1, 4, 411);
        argObj(0, 1);
    });
    script(c, "object create dummy pool penuh", [](int) {
        claimTag("_ZN7CObject6CreateEP12CDummyObject", 0x53C4E4);
        seedCommon(); seedPool(); seedEntityObj(1, 4, 411);
        for (int i = 0; i < 4; ++i) setV(10, 0x100 + i, 0, 0x80);
        argObj(0, 1);
    });
    script(c, "object create dummy mutasi", [](int) {
        claimTag("_ZN7CObject6CreateEP12CDummyObject", 0x53C4E4);
        seedCommon(); seedPool(); seedEntityObj(1, 4, 411);
        argObj(0, 1);
        mutateAt("_ZN7CEntity21SetModelIndexNoCreateEj",
                 {MP(GB("noTempObjects"), 0, 1, 3)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_object_process_control,
        "_ZN7CObject14ProcessControlEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObject14ProcessControlEv", 0x53C790})) return;
    script(c, "processcontrol utama", [](int) {
        claimTag("_ZN7CObject14ProcessControlEv", 0x53C790);
        seedObjectThis();
        presetState().virtRet = {1, 1, 1, 1};
    });
    script(c, "processcontrol statis", [](int) {
        claimTag("_ZN7CObject14ProcessControlEv", 0x53C790);
        seedObjectThis();
        setF(-1, 0x68, 0.0f); setV(-1, 0xE8, 0, 20);
    });
    script(c, "processcontrol mutasi physical", [](int) {
        claimTag("_ZN7CObject14ProcessControlEv", 0x53C790);
        seedObjectThis();
        mutateAt("_ZN9CPhysical14ProcessControlEv",
                 {MP(-1, 0xE8, 0, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_object_damage,
        "_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", 0x53CF40})) return;
    auto args = []() {
        argFlt(0, 200.0f); argObj(1, 2); argObj(2, 5);
        argObj(3, 0); argVal(4, 22);
    };
    script(c, "objectdamage hancur", [&](int) {
        claimTag("_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", 0x53CF40);
        seedObjectThis(); seedWeapon(22); seedObjectThis(); args();
        g_want = {"CanPhysicalBeDamaged"};
    });
    script(c, "objectdamage effect nol", [&](int) {
        claimTag("_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", 0x53CF40);
        seedObjectThis(); setV(-1, 0x1A8, 3, 0); args();
    });
    script(c, "objectdamage mutasi can", [&](int) {
        claimTag("_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", 0x53CF40);
        seedObjectThis(); args();
        mutateAt("_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh",
                 {MP(-1, 0x1B8, 6, (long long)fbits(100.0f))});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_object_explode, "_ZN7CObject7ExplodeEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObject7ExplodeEv", 0x53EA24})) return;
    script(c, "explode utama", [](int) {
        claimTag("_ZN7CObject7ExplodeEv", 0x53EA24);
        seedObjectThis(); setV(-1, 0x1A8, 3, 20);
        g_want = {"AddExplosion"};
    });
    script(c, "explode effect break", [](int) {
        claimTag("_ZN7CObject7ExplodeEv", 0x53EA24);
        seedObjectThis(); setV(-1, 0x1A8, 3, 200);
        setV(-1, 0x1A4, 4, 1 << 6);
    });
    script(c, "explode mutasi explosion", [](int) {
        claimTag("_ZN7CObject7ExplodeEv", 0x53EA24);
        seedObjectThis();
        mutateAt("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh",
                 {MP(-1, 0x1A4, 4, 1 << 6)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_proc_add_object,
        "_ZN17ProcSurfaceInfo_c9AddObjectE7CVectorS0_h") {
    Sides sides;
    if (!setup(c, sides, {"_ZN17ProcSurfaceInfo_c9AddObjectE7CVectorS0_h", 0x53F8D4})) return;
    auto seed = []() {
        seedCommon();
        setV(-1, 0x00, 3, 1);
        setV(-1, 0x04, 3, 411);
        setF(-1, 0x08, 2.0f); setF(-1, 0x0C, 0.5f);
        setF(-1, 0x10, 100.0f);
        setF(-1, 0x14, 0.0f); setF(-1, 0x18, 6.28f);
        setF(-1, 0x1C, 0.8f); setF(-1, 0x20, 1.2f);
        setF(-1, 0x24, 0.8f); setF(-1, 0x28, 1.2f);
        setF(-1, 0x2C, 0.0f); setF(-1, 0x30, 0.1f);
        setV(-1, 0x34, 0, 0); setV(-1, 0x38, 0, 0);
        setVtable(10);
        argThis(0);
        argFlt(0, 10.0f); argFlt(1, 20.0f); argFlt(2, 1.0f);
        argFlt(3, 0.0f); argFlt(4, 0.0f); argFlt(5, 1.0f);
        argVal(1, 0);
    };
    script(c, "proc addobject utama", [&](int) {
        claimTag("_ZN17ProcSurfaceInfo_c9AddObjectE7CVectorS0_h", 0x53F8D4);
        seed();
        P("_ZN6List_c10RemoveHeadEv", {10});
        g_want = {"RemoveHead"};
    });
    script(c, "proc addobject align", [&](int) {
        claimTag("_ZN17ProcSurfaceInfo_c9AddObjectE7CVectorS0_h", 0x53F8D4);
        seed(); setV(-1, 0x34, 0, 1); argFlt(5, 0.5f);
        P("_ZN6List_c10RemoveHeadEv", {10});
    });
    script(c, "proc addobject mutasi removehead", [&](int) {
        claimTag("_ZN17ProcSurfaceInfo_c9AddObjectE7CVectorS0_h", 0x53F8D4);
        seed();
        P("_ZN6List_c10RemoveHeadEv", {10});
        mutateAt("_ZN6List_c10RemoveHeadEv",
                 {MP(GB("noTempObjects"), 0, 1, 3)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_proc_add_objects,
        "_ZN17ProcSurfaceInfo_c10AddObjectsEP12CPlantLocTri") {
    Sides sides;
    if (!setup(c, sides, {"_ZN17ProcSurfaceInfo_c10AddObjectsEP12CPlantLocTri", 0x53FF24})) return;
    auto seed = []() {
        seedCommon();
        setV(-1, 0x04, 3, 411);
        setF(-1, 0x08, 2.0f); setF(-1, 0x0C, 0.1f);
        setF(-1, 0x10, 10000.0f);
        setF(-1, 0x14, 0.0f); setF(-1, 0x18, 6.28f);
        setF(-1, 0x1C, 0.8f); setF(-1, 0x20, 1.2f);
        setF(-1, 0x24, 0.8f); setF(-1, 0x28, 1.2f);
        setV(-1, 0x38, 0, 0);
        setVec(0, 0x00, 0.0f, 0.0f, 0.0f);
        setVec(0, 0x0C, 10.0f, 0.0f, 0.0f);
        setVec(0, 0x18, 0.0f, 10.0f, 0.0f);
        setVec(0, 0x24, 3.0f, 3.0f, 0.0f);
        setF(0, 0x30, 20.0f);
        setV(0, 0x34, 4, 12345);
        setVtable(10);
        argThis(0); argObj(1, 0);
    };
    script(c, "proc addobjects utama", [&](int) {
        claimTag("_ZN17ProcSurfaceInfo_c10AddObjectsEP12CPlantLocTri", 0x53FF24);
        seed();
        P("_ZN6List_c10RemoveHeadEv", {10});
    });
    script(c, "proc addobjects grid", [&](int) {
        claimTag("_ZN17ProcSurfaceInfo_c10AddObjectsEP12CPlantLocTri", 0x53FF24);
        seed(); setV(-1, 0x38, 0, 1);
        P("_ZN6List_c10RemoveHeadEv", {10});
    });
    script(c, "proc addobjects mutasi srand", [&](int) {
        claimTag("_ZN17ProcSurfaceInfo_c10AddObjectsEP12CPlantLocTri", 0x53FF24);
        seed();
        P("_ZN6List_c10RemoveHeadEv", {10});
        mutateAt("srand", {MP(-1, 0x0C, 6, (long long)fbits(0.1f))});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_water_initialise,
        "_ZN11CWaterLevel20WaterLevelInitialiseEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN11CWaterLevel20WaterLevelInitialiseEv", 0x6B8688})) return;
    script(c, "water initialise baris", [](int) {
        claimTag("_ZN11CWaterLevel20WaterLevelInitialiseEv", 0x6B8688);
        seedWater(); argVal(0, 0);
        presetState().lines = {
            "* komentar",
            "0 0 1 0 0 0 10 0 1 0 0 0 10 10 1 0 0 0 0 10 1 0 0 0 1 0 0 0",
            "0 0 1 0 0 0 10 0 1 0 0 0 0 10 1 0 0 0 1",
            ""};
        g_want = {"OpenFile", "LoadLine"};
    });
    script(c, "water initialise kosong", [](int) {
        claimTag("_ZN11CWaterLevel20WaterLevelInitialiseEv", 0x6B8688);
        seedWater(); argVal(0, 0);
        presetState().lines = {""};
    });
    script(c, "water initialise mutasi loadline", [](int) {
        claimTag("_ZN11CWaterLevel20WaterLevelInitialiseEv", 0x6B8688);
        seedWater(); argVal(0, 0);
        presetState().lines = {"* x", ""};
        mutateAt("_ZN11CFileLoader8LoadLineEy",
                 {MP(GB("numWaterQuads"), 0, 3, 0)});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_water_render, "_ZN11CWaterLevel11RenderWaterEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN11CWaterLevel11RenderWaterEv", 0x6BBCA4})) return;
    script(c, "renderwater utama", [](int) {
        claimTag("_ZN11CWaterLevel11RenderWaterEv", 0x6BBCA4);
        seedWater(); argVal(0, 0);
        R("_ZN5CGame23CanSeeWaterFromCurrAreaEv", {1});
        g_want = {"CanSeeWaterFromCurrArea", "DefinedState"};
    });
    script(c, "renderwater gate area", [](int) {
        claimTag("_ZN11CWaterLevel11RenderWaterEv", 0x6BBCA4);
        seedWater(); argVal(0, 0);
        R("_ZN5CGame23CanSeeWaterFromCurrAreaEv", {0});
        g_absent = {"DefinedState"};
    });
    script(c, "renderwater mutasi defined", [](int) {
        claimTag("_ZN11CWaterLevel11RenderWaterEv", 0x6BBCA4);
        seedWater(); argVal(0, 0);
        R("_ZN5CGame23CanSeeWaterFromCurrAreaEv", {1});
        mutateAt("_Z12DefinedStatev", {MP(GB("flowX"), 0, 6,
                                        (long long)fbits(0.5f))});
        g_want = {"mutasi("};
    });
}

DT_TEST(batch3, b3_water_beach_toy,
        "_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy") {
    Sides sides;
    if (!setup(c, sides, {"_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy", 0x6C0640})) return;
    script(c, "beachtoy bola", [](int) {
        claimTag("_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy", 0x6C0640);
        seedWater(); setVec(2, 0, 10.0f, 20.0f, 1.0f);
        argObj(0, 2); argVal(1, 0);
    });
    script(c, "beachtoy lounge any", [](int) {
        claimTag("_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy", 0x6C0640);
        seedWater(); setVec(2, 0, 10.0f, 20.0f, 1.0f);
        argObj(0, 2); argVal(1, 11);
    });
    script(c, "beachtoy penuh gate", [](int) {
        claimTag("_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy", 0x6C0640);
        seedWater(); setV(GB("noTempObjects"), 0, 1, 200);
        setVec(2, 0, 10.0f, 20.0f, 1.0f);
        argObj(0, 2); argVal(1, 0);
        g_absent = {"CObjectC1Eib"};
    });
    script(c, "beachtoy towel mutasi rand", [](int) {
        claimTag("_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy", 0x6C0640);
        seedWater(); setVec(2, 0, 10.0f, 20.0f, 1.0f);
        argObj(0, 2); argVal(1, 12);
        mutateAt("rand", {MP(GB("noTempObjects"), 0, 1, 3)});
        g_want = {"mutasi("};
    });
}
