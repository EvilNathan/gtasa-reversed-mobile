// Differential A/B BATCH4: sisa slice Audio + Weapons +
// Vehicle + Entity/Physics, HEAD 937a7a8 saat task
// diterima (verified 12.636/18.265, ADB offline).
// Audit ledger + regex DT_TEST gen_includes.py: sisa
// reversed belum terklaim tepat 39 baris (Audio 20,
// Weapons 7, Vehicle 7, Entity/Physics 5 termasuk
// alias C1/C2 alamat sama). File ini mengklaim 29
// simbol: Audio 14, Weapons 7, Vehicle 4,
// Entity/Physics 4 (CObject C1/C2 dan CProjectile
// C1/C2 qualified "mangled@0xADDR", tepat 1 baris
// ledger per klaim). Semua klaim `reversed`, belum
// terklaim regex sebelum file ini, literal
// mangled+alamat ledger di body case, alamat orig
// base+alamat persis, oracle log sink/virtual +
// return + hash state ternormalisasi persis
// orig vs rev, model-check hadir/absen per skrip.
//
// Sudut batch4: direct-bl/tail callee verified/
// terklaim (batch1-3/file ini) JALAN ASLI di kedua
// sisi (orig direct-bl, rev perekam real-run
// rev_<callee> tanpa log sendiri), sink PLT/virtual
// di seberang callee direkam di kedua DSO. Isi
// seberang sink TIDAK diklaim; callee real-run tidak
// diklaim di case pemanggilnya. Orkestrasi
// Initialise/Shutdown/UpdateWeapons diklaim sebagai
// urutan 5-6 callee + global, bukan gate tunggal.
//
// Tetap ditolak 10 (gate/skeleton/tail, tidak
// diklaim; sebagian hanya sink/real-run seberang):
// CAEAudioChannel D0 4B, CAEStreamingDecoder D0 4B,
// CAEAudioHardware LoadSoundBank/LoadSound/
// PlayTrack/StartTrackPlayback 20-32B,
// CWaterLevel HandleBeachToysStuff 72B,
// RenderTransparentWater 4B, ChangeWaterConfiguration
// 32B, CObject CreateRwObject 4B.
//
// Fix stub terbukti disasm ab39a4ce + host test:
// CVehicle DoDriveByShootings/DoFixedMachineGuns/
// FireFixedMachineGuns di Vehicle.cpp ditulis ulang
// penuh (stub lama salah total) + tests/
// test_vehicle.cpp; compile manual dua file hijau
// ("test_vehicle: all checks passed"). CMake
// build-host terhalang file worker paralel lain,
// bukan perubahan ini. Juga mangled
// ReportWeaponEvent diperbaiki (this=&AudioEngine).
// tests/collision_stubs.cpp stub weak mangled lama
// tidak disentuh (di luar scope).
//
// Perekam GOT: slot sink/real-run di kedua DSO
// dipatch (nama polos + rev_); setup gagal eksplisit
// bila fn orig bukan base+alamat ledger, slot sink
// wajib hilang, slot GOT data global menunjuk
// storage selain orig/rev, global writable
// tumpang-tindih, atau real-run hilang. Slot+global
// dipulihkan utuh sesudah case. Global seed in-place
// per sisi (orig base+alamat dynsym ab39a4ce, rev
// rev_<nama> bila ada; nama polos rev menunjuk
// storage orig = bersama). Fabrikasi THIS/OBJ/arena
// nol + patch per skrip, tag pointer ternormalisasi,
// hash state ternormalisasi. Tiap klaim: cabang
// utama + gate/tepi + mutasi dan/atau reentransi
// sekali di sink/real-run/virtual yang pasti
// terpanggil pada skrip itu, dinyatakan di seed.
//
// Asimetri perekam: memcpy/memmove/memset nyata
// tidak di-log; strcpy/strcat/snprintf/sscanf/
// strlen nyata+tercatat (stub variadic khusus);
// RenderAddTri stub 16 float+12 int; DebugLog hanya
// format; sink silent per baris tabel (dtor inline,
// guard, __stack_chk_fail); malloc/new arena pola
// deterministik, entity new arena nol+vtable palsu,
// free/delete log tag no-op; math float dihitung
// nyata satu proses; rand preset deterministik,
// srand hanya log; vektor/matriks dihitung nyata
// (CrossProduct/Multiply3x3/operator*/Normalise/
// assign/Invert salin/SetTranslate/RotateZ/
// SetRotate/RwV3dTransformPoints); out-param sink
// (alGen/alGetSourcei/FindObjects/LOS/CalcScreen/
// VerticalLine/LoadLine + batch4 GetChannelPlayTimes/
// GetVirtualChannelSoundLengths/LoopStartTimes
// int16[300]) dari preset; virtual vtable palsu 64
// slot; argumen stack di luar x0-x7/s0-s7 sink
// generik tidak di-log kecuali stub khusus.
//
// BELUM TERBUKTI: belum run perangkat (ADB offline),
// verified tidak naik karena file ini. Integrator:
// regen cases.inc/ledger.inc lalu run perangkat.
// Bukti disasm libGTASA.so ab39a4ce (SHA-256
// terverifikasi di samptest, baca-saja, alamat+
// ukuran sama ledger); hash terkunci 12527bfd
// docs/TARGET.md BELUM TERBUKTI untuk rincian
// offset/slot ini. Unchecked: isi seberang sink,
// inline-vs-PLT callee (terutama CAESoundManager
// Service), cabang yang dihindari di seed
// (env request-updates/lifespan tertentu, layout
// seed longgar), slot GOT/global rev DSO terkunci,
// reentransi lintas klaim -- oracle yang memutuskan.
// Batch36: fix cluster A batch35 yang belum masuk file ini
// (29 case semua fail gerbang GOT global di run 58cd5be,
// rerun batch34 tidak mencakup grup batch4): filter tipe
// reloc findGotSlots (JUMP_SLOT+GLOB_DAT; RsGlobal ABS64),
// __cxa_guard keluar dari kSinks, passthrough libc/allocator
// di luar claim+di perekam (GotPatch.old), nameEq/strCmpOwn/
// strLenOwn/strCatOwn, RecGuard sinkCore/virt/stub khusus.
// Audit undef arm64: adapter memanggil strcmp/guard/snprintf/
// strcat/strlen/math/alloc yang semuanya sink di file ini.
// BELUM TERBUKTI di perangkat (ADB offline).
#include "../framework.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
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

namespace batch4_aw {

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
uintptr_t g_dsoEnd[2] = {0, 0}; // extent PT_LOAD nyata (batch41)
bool g_inClaim = false;
bool g_inRecorder = false;
// Batch36 (pola batch35 crash-lapis2 cluster A): selama
// perekam bekerja, panggilan libc/allocator adapter sendiri
// passthrough ke implementasi asli (passthroughLibc); klaim
// yang masuk lewat invokeClaim mematikan flag ini lagi.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
// Compare byte sendiri, bukan std::strcmp/strlen/strcat:
// slot libc itu ter-patch ke stub sink, jadi adapter tidak
// boleh bergantung padanya (pertahanan berlapis). volatile
// mencegah compiler mengubah loop kembali jadi panggilan libc.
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
    const volatile unsigned char* x =
        (const volatile unsigned char*)a;
    size_t n = 0;
    while (x[n]) ++n;
    return n;
}
char* strCatOwn(char* dst, const char* src) {
    char* d = dst + strLenOwn(dst);
    const volatile unsigned char* s =
        (const volatile unsigned char*)src;
    while ((*d++ = (char)*s++)) {
    }
    return dst;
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
    {"loaderTasks", "loaderTasks", 0x8BE348, 16, 0},
    {"finishedTasks", "finishedTasks", 0x8BE358, 16, 0},
    {"numChannelsUsed", "g_numSoundChannelsUsed", 0xBA9638, 4, 0},
    {"desiredFlowX", "_ZN11CWaterLevel21m_CurrentDesiredFlowXE", 0xCBCCFC, 4, 0},
    {"desiredFlowY", "_ZN11CWaterLevel21m_CurrentDesiredFlowYE", 0xCBCD00, 4, 0},
    {"gpClump", "_ZL14gpClumpToAddTo", 0xCB3308, 8, 0},
    {"aeSoundMgr", "AESoundManager", 0xBAC900, 0x40, 0},
    {"audioEngine", "AudioEngine", 0xBB65F8, 0x40, 0},
    {"camera", "TheCamera", 0xBBA8D0, 0xB00, 0},
    {"gFx", "g_fx", 0xA062A8, 0x50, 0},
    {"gFxMan", "g_fxMan", 0xA06380, 0x40, 0},
    {"surfaceInfos", "g_surfaceInfos", 0xBD6B6C, 0x40, 0},
    {"frontEnd", "FrontEndMenuManager", 0xC1DE40, 0x100, 0},
    {"rsGlobal", "RsGlobal", 0xC9B320, 0x50, 0},
    {"wakeTex", "gpWaterWakeTex", 0xCBD078, 8, 0},
    {"tempVerts", "TempVertexBuffer", 0xCFE6F8, 0x2000, 0},
    {"breakMan", "g_breakMan", 0xC31CF0, 0x40, 0},
    {"paths", "ThePaths", 0x9869C0, 0x40, 0},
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
    {"smoothFade", "AESmoothFadeThread", 0xBAA3D8, 512, 0},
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
    A_GETPAD2, A_REMOVEHEAD, A_OPENFILE, A_OUT16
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
    {"_Z13RwTextureReadPKcS0_", nullptr, "pp", "", 2, A_NONE, 0, 7, 3}, // RwTextureRead(char const*, char const*)
    {"_Z14GetFirstAtomicP7RpClump", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // GetFirstAtomic(RpClump*)
    {"_Z14ZIP_FileCreatePKc", nullptr, "p", "", 2, A_NONE, 0, 7, 3}, // ZIP_FileCreate(char const*)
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
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr, "ip", "", 1, A_NONE, 1, -1, 3}, // CInterestingEvents::Add(CInterestingEvents::EType, CEntity*)
    {"_ZN19CAESmoothFadeThread10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAESmoothFadeThread::Initialise()
    {"_ZN19CAESmoothFadeThread5StartEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAESmoothFadeThread::Start()
    {"_ZN19CAEStreamingChannel10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CAEStreamingChannel::Initialise()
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
    {"_ZN7CMatrixaSERKS_", nullptr, "pp", "", 2, A_MATASSIGN, 0, -1, 3}, // CMatrix::operator=(CMatrix const&)
    {"_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", nullptr, "pvvpi", "f", 1, A_NONE, 1, -1, 3}, // CObject::ObjectDamage(float, CVector*, CVector*, CEntity*, eWeaponType)
    {"_ZN7CObjectC1Eib", nullptr, "pii", "", 2, A_NONE, 0, -3, 3}, // CObject::CObject(int, bool)
    {"_ZN7CObjectnwEm", nullptr, "pu", "", 2, A_ENTITYNEW, 0, -1, 3}, // CObject::operator new(unsigned long)
    {"_ZN7CWeapon35EvaluateTargetForHeatSeekingMissileEP7CEntityR7CVectorS3_fbS1_", nullptr, "pppip", "f", 2, A_NONE, 0, 7, 3}, // CWeapon::EvaluateTargetForHeatSeekingMissile(CEntity*, CVector&, CVector&, float, bool, CEntity*)
    {"_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity", nullptr, "pp", "", 1, A_NONE, 1, -1, 3}, // CAESound::RegisterWithPhysicalEntity(CEntity*)
    {"_ZN8CColLineC1ERK7CVectorS2_", nullptr, "ppp", "", 2, A_COLLINE, 0, -1, 3}, // CColLine::CColLine(CVector const&, CVector const&)
    {"_ZN8CFileMgr4SeekEyii", nullptr, "uii", "", 1, A_NONE, 1, -1, 3}, // CFileMgr::Seek(unsigned long long, int, int)
    {"_ZN8CFileMgr6SetDirEPKc", nullptr, "p", "", 1, A_NONE, 1, -1, 3}, // CFileMgr::SetDir(char const*)
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr, "pp", "", 2, A_OPENFILE, 0, -1, 3}, // CFileMgr::OpenFile(char const*, char const*)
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
    {"_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh", nullptr, "pis", "", 1, A_NONE, 1, -1, 3}, // CPhysical::CanPhysicalBeDamaged(eWeaponType, unsigned char*)
    {"_ZN9CPhysical8GetSpeedE7CVector", nullptr, "p", "fff", 3, A_NONE, 0, -1, 3}, // CPhysical::GetSpeed(CVector)
    {"_ZN9CTxdStore11FindTxdSlotEPKc", nullptr, "p", "", 1, A_NONE, 3, -1, 3}, // CTxdStore::FindTxdSlot(char const*)
    {"_ZN9CTxdStore13PopCurrentTxdEv", nullptr, "", "", 1, A_NONE, 1, -1, 3}, // CTxdStore::PopCurrentTxd()
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", nullptr, "ip", "", 1, A_NONE, 1, -1, 3}, // CTxdStore::SetCurrentTxd(int, char const*)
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
    {"srand", nullptr, "", "", 0, A_SRAND, 0, -1, 3}, // srand
    {"sscanf", nullptr, "ss", "", 1, A_NONE, 0, -1, 3}, // sscanf
    {"strcat", nullptr, "", "", 2, A_STRCAT, 0, -1, 3}, // strcat
    {"strlen", nullptr, "", "", 1, A_STRLEN, 0, -1, 3},
    {"_ZN13CAEBankLoader13GetBankLookupEt", nullptr, "pu", "", 2, A_NONE, 0, 9, 3},
    {"alBufferData", nullptr, "uipu", "", 0, A_NONE, 0, -1, 3},
    {"alSourcef", nullptr, "ui", "f", 0, A_NONE, 0, -1, 3},
    {"alSourcePause", nullptr, "u", "", 0, A_NONE, 0, -1, 3},
    {"_ZN12CAudioEngine19IsLoadingTuneActiveEv", nullptr, "p", "", 1, A_NONE, 0, -1, 3},
    {"_ZN15CAESoundManager51AreSoundsOfThisEventPlayingForThisEntityAndPhysicalEsP14CAEAudioEntityP9CPhysical", nullptr, "pip", "", 1, A_NONE, 0, -1, 3},
    {"_ZN16CAEAudioHardware19GetChannelPlayTimesEsPs", nullptr, "pip", "", 0, A_OUT16, 0, -1, 3},
    {"_ZN16CAEAudioHardware29GetVirtualChannelSoundLengthsEPs", nullptr, "pp", "", 0, A_OUT16, 0, -1, 3},
    {"_ZN16CAEAudioHardware36GetVirtualChannelSoundLoopStartTimesEPs", nullptr, "pp", "", 0, A_OUT16, 0, -1, 3},
    {"_ZN16CAEAudioHardware9PlaySoundEstttssf", nullptr, "puiuiii", "f", 0, A_NONE, 0, -1, 3},
    {"_ZN16CAEAudioHardware16SetChannelVolumeEstfh", nullptr, "puiu", "f", 0, A_NONE, 0, -1, 3},
    {"_ZN16CAEAudioHardware18SetChannelPositionEstP7CVectorh", nullptr, "puipu", "", 0, A_NONE, 0, -1, 3},
    {"_ZN16CAEAudioHardware32SetChannelFrequencyScalingFactorEstf", nullptr, "pui", "f", 0, A_NONE, 0, -1, 3},
    {"_ZN16CAEAudioHardware9StopSoundEst", nullptr, "pii", "", 0, A_NONE, 0, -1, 3},
    {"_Z13RpAtomicCloneP8RpAtomic", nullptr, "p", "", 2, A_NONE, 0, 1, 3},
    {"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic", nullptr, "pp", "", 2, A_NONE, 0, -3, 3},
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", nullptr, "pp", "", 2, A_NONE, 0, -3, 3},
    {"_Z16emu_SetWaterTimef", nullptr, "", "f", 0, A_NONE, 0, -1, 3},
    {"_ZN11CWeaponInfo10InitialiseEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CShotInfo10InitialiseEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN10CExplosion10InitialiseEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN15CProjectileInfo10InitialiseEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN11CBulletInfo10InitialiseEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN11CWeaponInfo8ShutdownEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CShotInfo8ShutdownEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN10CExplosion8ShutdownEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN15CProjectileInfo8ShutdownEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN11CBulletInfo8ShutdownEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CShotInfo6UpdateEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN10CExplosion6UpdateEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN11CBulletInfo6UpdateEv", nullptr, "", "", 0, A_NONE, 0, -1, 3},
    {"_ZN9CColModel22RemoveCollisionVolumesEv", nullptr, "p", "", 0, A_NONE, 0, -1, 3},
    {"_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv", nullptr, "p", "", 2, A_NONE, 0, 4, 3},
    {"_ZN4CPad14GetCarGunFiredEbb", nullptr, "pii", "", 1, A_NONE, 1, -1, 3},
    {"_ZN4CPad11GetLookLeftEb", nullptr, "pi", "", 1, A_NONE, 1, -1, 3},
    {"_ZN4CPad12GetLookRightEb", nullptr, "pi", "", 1, A_NONE, 0, -1, 3},
    {"_ZN4CPed10DoGunFlashEib", nullptr, "pii", "", 0, A_NONE, 0, -1, 3},
    {"_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorS1_", nullptr, "ppp", "", 0, A_NONE, 0, -1, 3},
    {"_ZN19CAEAudioEnvironment22GetDistanceAttenuationEf", nullptr, "", "f", 3, A_NONE, 0, -1, 3},
    {"_ZN19CAEAudioEnvironment29GetDirectionalMikeAttenuationERK7CVector", nullptr, "p", "", 3, A_NONE, 0, -1, 3},
    {"_ZN19CAEAudioEnvironment27GetDopplerRelativeFrequencyEffjjf", nullptr, "puu", "fff", 3, A_NONE, 0, -1, 3},
    {"_ZN6CTimer21GetIsSlowMotionActiveEv", nullptr, "", "", 1, A_NONE, 0, -1, 3},
 // strlen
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
// patchAll di setup, nama polos menang atas rev_.
void* g_realSink[kNumSinks][2] = {};
unsigned g_randFallback = 1u;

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
    "_Z13AddLoaderTaskP8LoadTask",
    "_ZN16CAEMP3BankLoader11LoadRequestEP7ZIPFileiii",
    "_ZN9OALBufferC1EPvjjj", "_ZN9OALSource7SetDataEPvjjj",
    "_ZN9OALSource9SetVolumeEf", "_ZN9OALSourceC1Ev",
    "_ZN9OALSource9SetBufferEP9OALBuffer",
    "_Z10OALServicev",
    "_ZN16CAEAudioHardware21RescaleChannelVolumesEv",
    "_ZN16CAEMP3BankLoader21UpdateVirtualChannelsEP23tVirtualChannelSettingsPsS2_",
    "_ZN16CAEMP3BankLoader7ServiceEv",
    "_ZN15CAEStreamThread5CheckEv",
    "_ZN16CAEAudioHardware7ServiceEv",
    "_ZN8CAESound14UpdatePlayTimeEsss",
    "_ZN8CAESound16SoundHasFinishedEv",
    "_ZN8CAESound16UpdateParametersEs",
    "_ZN8CAESound15CalculateVolumeEv",
    "_ZN8CAESound19GetRelativePositionEP7CVector",
    "_ZN8CAESound39GetRelativePlaybackFrequencyWithDopplerEv",
    "_ZN8CAESound31GetSlowMoFrequencyScalingFactorEv",
    "_ZN21CAEVehicleAudioEntity16ProcessPlayerJetER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity17ProcessPlayerPropER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity15ProcessDummyJetER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity13ProcessAIPropER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity16ProcessDummyPropER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity17ProcessPlayerHeliER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity13ProcessAIHeliER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity16ProcessDummyHeliER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity21ProcessPlayerSeaPlaneER14cVehicleParams",
    "_ZN21CAEVehicleAudioEntity20ProcessDummySeaPlaneER14cVehicleParams",
    "_ZN23CAEPedSpeechAudioEntity35ReservePlayerConversationSpeechSlotEv",
    "_ZN15CProjectileInfo6UpdateEv",
    "_ZN7CWeapon6UpdateEP4CPed",
    "_ZN7CWeapon11FireFromCarEP8CVehiclebb",
    "_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_",
    "_Z22FireOneInstantHitRoundP7CVectorS0_i",
    "_ZN8CVehicle20FireFixedMachineGunsEv",
    "_ZN11CWaterLevel17ScanThroughBlocksEv",
    "_ZN11CWaterLevel26FindNearestWaterAndItsFlowEv",
    "_ZN11CWaterLevel20HandleBeachToysStuffEv",
    "_ZN7CObjectC2Ev",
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
    std::vector<int> out16;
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
    if (base >= 100) {
        void* s = g_globals[base - 100].storage[g_side];
        if (!s) s = g_globals[base - 100].storage[0];
        return (unsigned char*)s;
    }
    return g_obj[g_side][base];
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
            (uintptr_t)p < (g_dsoEnd[side] ? g_dsoEnd[side]
                                       : g_base[side] + 0x1000000))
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
// sink:strlen()=N batch39, terulang batch42 di batch4
// (12 case) karena fix batch39 hanya masuk batch2/3.
// Badan fungsi di bawah RecGuard agar operasi string
// adapter passthrough, bukan log sink.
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
// timeout 10 dtk di SEMUA case batch4, bukan crash.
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

    case A_OUT16: {
        int16_t* dst = (int16_t*)(std::strstr(sd.name, "GetChannelPlayTimes") ? a.x[2] : a.x[1]);
        if (dst) for (int i = 0; i < 300; ++i)
            dst[i] = (int16_t)(i < (int)presetState().out16.size() ? presetState().out16[i] : 1000 + i);
        extra = ",out16=" + num(dst ? dst[0] : -9999);
        break; }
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
    g_inRecorder=true;
    out(std::string("sink:sscanf(")+strTag(line)+","+strTag(fmt)+")="+num(n));
    g_inRecorder=false;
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
    g_inRecorder=true;
    out(std::string("sink:snprintf(")+strTag(fmt)+")="+strTag(dst)+"="+num(n));
    g_inRecorder=false;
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
    g_inRecorder=true; out(s); g_inRecorder=false;
    maybeMutate(nm,count);
}
int debugLogStub(const char* fmt, ...) {
    const char* nm="_ZN6CDebug8DebugLogEPKcz";
    int id=sinkId(nm);
    if (!recActive()) return 0;
    RecGuard recGuard;
    ++g_sinkCount[id]; int count=g_sinkCount[id];
    g_inRecorder=true;
    out(std::string("sink:")+nm+"("+strTag(fmt)+")=1");
    g_inRecorder=false;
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
    // Batch41: nameEq bool; "== 0" lama terbalik sehingga
    // SEMUA sink kecuali sscanf/snprintf/RenderAddTri
    // mendapat renderAddTriStub (memcpy/malloc no-op,
    // container adapter korup) = crash 29/29 case b4_*
    // rerun batch40. Pola benar = test_batch3_audioweap.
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
        std::strstr(n, "GetBaseVolume") || std::strstr(n, "GetVolFor") ||
        std::strstr(n, "GetRelativePlaybackFrequency") ||
        std::strstr(n, "GetSlowMoFrequency"))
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
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            // Hanya slot GOT: ABS64 (entri vtable/tabel,
            // RsGlobal+addend) bukan slot dan tidak di-patch
            // (batch34/35 cluster filter reloc).
            unsigned rtype = ELF64_R_TYPE(rel->r_info);
            if (rtype != R_AARCH64_JUMP_SLOT &&
                rtype != R_AARCH64_GLOB_DAT)
                continue;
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
// Batch41: extent DSO dari PT_LOAD (p_vaddr+p_memsz
// maksimum). Batas lama base+16MB memotong vtable rev
// libdtrev (>16MB) jadi tag "asing" -> hashRegion
// meng-hash byte pointer mentah (ASLR) sedangkan orig
// "DSO": state hash beda sejak sink pertama walau log
// identik (OALBuffer ctor/dtor, StopRadio batch40).
uintptr_t dsoEnd(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return 0;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return 0;
    uintptr_t end = base;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_LOAD) {
            uintptr_t e = base + ph->p_vaddr + ph->p_memsz;
            if (e > end) end = e;
        }
    }
    return end;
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

struct ClaimDef { const char* mangled; uintptr_t addr; bool alias = false; };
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
    if (claim.alias) {
        g_claimFn[0] = c.origAtFn((unsigned)claim.addr);
        std::string rn = std::string("rev_") + claim.mangled;
        g_claimFn[1] = c.revNamedFn(rn.c_str());
    } else {
        g_claimFn[0] = c.origFn(claim.mangled);
        g_claimFn[1] = c.revFn(claim.mangled);
    }
    bool ok = g_claimFn[0] && g_claimFn[1];
    c.check(ok, "batch4 fn orig/rev klaim");
    if (!ok) return false;
    g_base[0] = dsoBase(g_claimFn[0]);
    g_base[1] = dsoBase(g_claimFn[1]);
    g_dsoEnd[0] = dsoEnd(g_claimFn[0]);
    g_dsoEnd[1] = dsoEnd(g_claimFn[1]);
    ok = g_base[0] && g_base[1] &&
         reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
             g_base[0] + claim.addr;
    c.check(ok, "batch4 orig alamat ledger");
    if (!ok) return false;
    // Global: orig base+alamat, rev rev_<nama> bila ada.
    for (int i = 0; i < kNumGlobals; ++i) {
        g_globals[i].storage[0] =
            reinterpret_cast<void*>(g_base[0] + kGlobals[i].addr);
        std::string revName = std::string("rev_") + kGlobals[i].name;
        g_globals[i].storage[1] = c.revNamedFn(revName.c_str());
        // Batch41: global tanpa rev_<nama> = storage bersama
        // orig (slot plain rev menunjuk orig); tanpa ini
        // seed/setV sisi rev menulis nullptr.
        if (!g_globals[i].storage[1])
            g_globals[i].storage[1] = g_globals[i].storage[0];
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
    c.check(ok, "batch4 global tidak tumpang-tindih");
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
    c.check(ok, "batch4 slot GOT data global kedua DSO");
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
            c.check(false, (std::string("batch4 GOT sink hilang ") +
                            kSinks[i].name)
                               .c_str());
            ok = false;
        }
    }
    for (int i = 0; i < kNumReal; ++i) {
        if (nameEq(kRealRun[i], "_ZN7CObjectC2Ev")) {
            g_realFn[i][0] = c.origAtFn(0x53B828);
            g_realFn[i][1] = c.revNamedFn("rev__ZN7CObjectC2Ev");
        } else {
            g_realFn[i][0] = c.origFn(kRealRun[i]);
            g_realFn[i][1] = c.revFn(kRealRun[i]);
        }
        if (!g_realFn[i][0] || !g_realFn[i][1]) {
            c.check(false, (std::string("batch4 real-run hilang ") +
                            kRealRun[i])
                               .c_str());
            ok = false;
            continue;
        }
        int found[2] = {0, 0};
        patchAll(kRealRun[i], nullptr, g_realStub[i], found);
    }
    c.check(ok, "batch4 GOT patch sink+real-run");
    claimByName()[0][claim.mangled] = g_claimFn[0];
    claimByName()[1][claim.mangled] = g_claimFn[1];
    for (const ClaimDef& e : g_extraClaims) {
        void* of = e.alias ? c.origAtFn((unsigned)e.addr)
                           : c.origFn(e.mangled);
        std::string ern = std::string("rev_") + e.mangled;
        void* rf = e.alias ? c.revNamedFn(ern.c_str())
                           : c.revFn(e.mangled);
        bool good = of && rf &&
                    reinterpret_cast<uintptr_t>(of) == g_base[0] + e.addr;
        c.check(good, (std::string("batch4 klaim ekstra ") + e.mangled)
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
    // perilaku klaim -- cluster ret=THIS+0/<low32> batch39,
    // terulang batch42 di batch4 (3 case).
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
// ------------------------------------------------ seed batch3 (dipakai ulang batch4)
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
    setV(-1, 0x04, 4, 10);
    setV(-1, 0x08, 4, 2);
    // track lookup OBJ0 stride? seed beberapa entri longgar:
    // pack di +0, offset +4 (INFERENSI dari ringkasan)
    setP(-1, 0x10, 0);
    for (int i = 0; i < 10; ++i) {
        setV(0, i * 16, 4, 0);
        setV(0, i * 16 + 4, 4, i * 1000);
        setV(0, i * 16 + 8, 4, 500);
    }
    setP(-1, 0x18, 1);
    // stream pack table OBJ1: filename ptr di entri
    setStr(2, 0, "CUTSCENE");
    for (int i = 0; i < 2; ++i) {
        setP(1, i * 32, 2);
        setP(1, i * 32 + 8, 5);
    }
    setVtable(5);
    presetState().virtRet = {0, 0, 0};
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


// ------------------------------------------------ seed batch4
void seedLoaderTaskObj(int obj, int zipObj, int bank, int sound, int slot) {
    setArray(obj, 0, 0, 0, -2);
    setP(obj, 0x10, zipObj);
    setV(obj, 0x18, 3, bank);
    setV(obj, 0x1C, 3, sound);
    setV(obj, 0x20, 3, slot);
}
void seedLoader() {
    seedCommon();
    setArray(GB("loaderTasks"), 0, 4, 2, 5);
    seedLoaderTaskObj(6, 1, 7, 3, 2);
    seedLoaderTaskObj(7, 2, 8, -1, 4);
    setP(5, 0, 6); setP(5, 8, 7);
    setP(GB("loaderMutex"), 0, 8);
    setP(GB("loaderSem"), 0, 8, 0x40);
    argObj(0, 6);
}
void seedMP3Loader() {
    seedCommon();
    setVtable(-1);
    setV(-1, 0x20, 1, 4);       // bankSlotCount
    setV(-1, 0x22, 1, 20);      // bankCount
    setV(-1, 0x28, 0, 1);       // initialised
    setArray(-1, 0x30, 4, 2, 5); // zipFiles
    setP(5, 0, 1); setP(5, 8, 2);
    setArray(-1, 0x40, 4, 3, 6); // bankSlots stride 0x20
    for (int i = 0; i < 3; ++i) {
        int b = i * 0x20;
        setV(6, b, 2, 30 + i);
        setArray(6, b + 8, 4, 5, 7);
        setV(6, b + 0x18, 2, 0xFFFF);
    }
    setV(9, 0, 0, 1);           // GetBankLookup PackFile
    setArray(GB("loaderTasks"), 0, 4, 0, 8);
    setP(GB("loaderMutex"), 0, 8, 0x80);
    setP(GB("loaderSem"), 0, 8, 0xC0);
    argThis(0);
}
void seedHWService() {
    seedCommon();
    // THIS = AEAudioHardware fabrikasi; bankLoader OBJ0,
    // streamThread OBJ1, physical channels OBJ2..4.
    setV(-1, 0x00, 0, 1);
    setV(-1, 0x4A, 2, 3);       // numAudioChannels
    for (int i = 0; i < 3; ++i) {
        setV(-1, 0x06 + i * 2, 1, 0);       // requestedFlags
        setV(-1, 0x4C + i * 2, 2, i);       // allocationList
        setF(-1, 0x88 + i * 4, -6.0f - i);  // requestedVolumes
        setF(-1, 0x100 + i * 4, 0.5f);
        setF(-1, 0x178 + i * 4, 1.0f);
        setP(-1, 0xBF8 + i * 8, 2 + i);
        setVtable(2 + i);
        setP(2 + i, 0x08, 5);               // oalSource OBJ5
    }
    setF(-1, 0x1F0, 1.0f); setF(-1, 0x1F4, 1.0f);
    setF(-1, 0x1F8, 1.0f); setF(-1, 0x1FC, 1.0f);
    setF(-1, 0x200, 1.0f); setF(-1, 0x204, 1.0f);
    setF(-1, 0x208, -20.0f); setF(-1, 0x20C, -20.0f);
    setP(-1, 0xB78, 0);         // bankLoader
    setP(-1, 0xBA0, 1);         // streamThread
    setVtable(0); setVtable(1); setVtable(5);
    setV(5, 0x08, 4, 2); setV(5, 0x0C, 4, 77);
    setF(5, 0x34, 0.75f);
    // MP3 bank loader fields for Service/UpdateVirtualChannels
    setV(0, 0x28, 0, 1);
    setArray(0, 0x30, 4, 0, 6);
    setArray(0, 0x40, 4, 0, 6, 0x40);
    setArray(GB("loaderTasks"), 0, 4, 0, 6, 0x80);
    setArray(GB("finishedTasks"), 0, 4, 0, 6, 0xC0);
    setP(GB("loaderMutex"), 0, 6, 0x100);
    setP(GB("loaderSem"), 0, 6, 0x140);
    presetState().virtRet = {1,1,1,1,1,1,1,1,1,1,1,1};
    argThis(0);
}
void seedSwimWake() {
    seedCommon();
    setVtable(-1);
    setP(-1, 0xA8, 0);          // m_pParentPed OBJ0
    seedEntityObj(0, 3, 0);
    setV(-1, 0x94, 4, 90000);
    argThis(0); argVal(1, 76);
}
void seedConversation() {
    seedSpeech();
    seedEntityObj(0, 3, 0);
    seedEntityObj(1, 3, 0);
    setV(0, 0x401, 0, 0); setV(0, 0x402, 0, 0);
    setV(1, 0x401, 0, 0); setV(1, 0x402, 0, 0);
    P("_Z13FindPlayerPedi", {1, 1, 1, 1});
    // Batch46: RequestPlayerConversation static uint8
    // (x0=ped, tanpa this; pola RequestPedConversation
    // batch43). Seed lama argThis(0)+argObj(1,0) menggeser
    // ped: gate 0x402 di OBJ0 tidak pernah terbaca.
    argObj(0, 0);
}
void seedSoundManager() {
    seedCommon();
    g_hashThis = 0x9AE0;
    setV(-1, 0x00, 2, 2);       // allocated channels
    setV(-1, 0x02, 1, 7);       // hardware handle
    setP(-1, 0x9608, 5);        // physically list int16[]
    setP(-1, 0x9610, 6);        // channel position int16[]
    setP(-1, 0x9618, 7);        // prioritised int16[]
    setV(5, 0, 1, -1); setV(5, 2, 1, 1);
    setV(6, 0, 1, -1); setV(6, 2, 1, 120);
    setV(7, 0, 1, 99); setV(7, 2, 1, 99);
    setV(-1, 0x9AD0, 4, 99900);
    setV(-1, 0x9AD8, 4, 99800);
    // sound 0: virtual, start-percentage env 0x20
    auto sound = [&](int i, int env, float vol, int play) {
        int b = 8 + i * 0x80;
        setV(-1, b + 0x00, 1, 2);
        setV(-1, b + 0x02, 1, 3 + i);
        setP(-1, b + 0x08, 0);
        setP(-1, b + 0x10, 1);
        setV(-1, b + 0x18, 3, 76);
        setF(-1, b + 0x20, vol);
        setF(-1, b + 0x24, 1.0f);
        setF(-1, b + 0x28, 1.0f);
        setVec(-1, b + 0x30, 10.0f, 20.0f, 1.0f);
        setVec(-1, b + 0x3C, 10.0f, 20.0f, 1.0f);
        setF(-1, b + 0x54, 5.0f);
        setF(-1, b + 0x5C, 1.0f);
        setV(-1, b + 0x60, 0, 0);
        setV(-1, b + 0x62, 2, env);
        setV(-1, b + 0x64, 2, 1);
        setV(-1, b + 0x66, 2, 1);
        setV(-1, b + 0x68, 1, play);
        setF(-1, b + 0x6C, vol);
        setF(-1, b + 0x70, 1.0f);
        setV(-1, b + 0x7C, 1, 1000);
    };
    sound(0, 0x20, -10.0f, 50);
    sound(1, 0x02, -12.0f, 100);
    setV(-1, 8 + 0x80 + 0x6A, 2, 1); // sound1 physically
    sound(2, 0x00, -8.0f, 10);
    seedEntityObj(0, 3, 0);
    seedEntityObj(1, 3, 0);
    setVtable(0);
    // AEAudioHardware global aman untuk HW Service real-run:
    // numChannels=1 (loop channel virtual kosong).
    setV(GB("aeHW"), 0x4A, 2, 1);
    setP(GB("aeHW"), 0xBF8, 2);
    setVtable(2);
    setP(2, 0x08, 3);
    setVtable(3); setV(3, 0x08, 4, 2); setV(3, 0x0C, 4, 77);
    setF(3, 0x34, 0.75f);
    setF(GB("aeHW"), 0x88, -6.0f);
    setF(GB("aeHW"), 0x208, -20.0f);
    setF(GB("aeHW"), 0x20C, -20.0f);
    setP(GB("aeHW"), 0xB78, 4);
    setP(GB("aeHW"), 0xBA0, 8);
    setVtable(4); setVtable(8);
    setV(4, 0x28, 0, 1);
    setArray(4, 0x30, 4, 0, 9);
    setArray(4, 0x40, 4, 0, 9, 0x40);
    setArray(GB("loaderTasks"), 0, 4, 0, 9, 0x80);
    setArray(GB("finishedTasks"), 0, 4, 0, 9, 0xC0);
    setP(GB("loaderMutex"), 0, 9, 0x100);
    setP(GB("loaderSem"), 0, 9, 0x140);
    presetState().out16.assign(300, 1000);
    presetState().out16[0] = 1000; presetState().out16[1] = 1000; presetState().out16[2] = 1000;
    presetState().virtRet = {1,1,1,1,1,1,1,1};
    argThis(0);
}
void seedStaticChannel() {
    seedCommon();
    setVtable(-1);
    setP(-1, 0x08, 0);          // old oalSource OBJ0
    setVtable(0); setV(0, 0x08, 4, 2); setV(0, 0x0C, 4, 77);
    setF(0, 0x34, 0.75f);
    setVtable(1);               // buffer OBJ1
    setV(1, 0x08, 4, 3); setV(1, 0x0C, 4, 1001);
    setV(1, 0x14, 4, 4096);
    setV(GB("numChannelsUsed"), 0, 3, 5);
    setV(GB("livingCount"), 0, 4, 10);
    setArray(GB("activeSources"), 0, 4, 1, 5);
    setP(5, 0, 0);
    argThis(0); argObj(1, 1); argVal(2, 2); argVal(3, 3);
    argVal(4, 10); argVal(5, 44100);
}
void seedVehicleGuns() {
    seedCommon();
    setVtable(-1);
    setP(-1, 0x18, 3);          // m_pMat OBJ3
    seedMatrix(3, 0.0f, 0.0f, 0.0f);
    setP(-1, 0x5A0, 0);         // pDriver OBJ0
    setV(-1, 0x568, 4, 0);
    setV(-1, 0x61D, 0, 5);      // AmmoInClip
    setV(-1, 0x65C, 4, 90000);  // TimeOfLastShotFired
    setV(-1, 0x738, 3, 0);      // vehicleType
    // driver + weapon slot 0 at +0x730
    seedEntityObj(0, 3, 0);
    setV(0, 0x720, 3, 0);
    setV(0, 0x730, 3, 22);
    setV(0, 0x734, 3, 0);
    setV(0, 0x738, 3, 10);
    setV(0, 0x73C, 3, 50);
    setV(0, 0x740, 4, 0);
    setV(0, 0x8DC, 0, 0);
    setP(0, 0x20, 8);
    // player info OBJ4, pad OBJ5, assoc OBJ7, weaponInfo OBJ9
    setV(4, 0x18F, 0, 1);
    setVtable(5);
    setVtable(7);
    setF(7, 0x30, 1.0f); setF(7, 0x34, 0.5f); setV(7, 0x46, 0, 0);
    seedWeaponInfo(22);
    setV(9, 0x14, 3, 4);
    setV(9, 0x20, 1, 5);
    P("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv", {4});
    P("_ZN10CPlayerPed16GetPadFromPlayerEv", {5});
    P("_ZN4CPad6GetPadEi", {5, 5});
    R("_ZN4CPad14GetCarGunFiredEbb", {1});
    R("_ZN4CPad11GetLookLeftEb", {1});
    R("_ZN4CPad12GetLookRightEb", {0});
    P("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj", {7});
    P("_ZN12CAnimManager12BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf", {7});
    presetState().virtPtr = {-1, -1, -1, -1};
    argThis(0);
}
void seedObjectCtor() {
    seedCommon();
    g_hashThis = 0x1F8;
    setV(-1, 0x1A0, 0, 9);
    setP(-1, 0x1E8, 0);
    argThis(0);
}
void seedProjectileCtor() {
    seedObjectCtor();
    argThis(0); argVal(1, 411);
}

} // namespace batch4_aw

using namespace batch4_aw;

// ------------------------------------------------ kasus batch4
DT_TEST(batch4, b4_add_loader_task, "_Z13AddLoaderTaskP8LoadTask") {
    Sides sides;
    if (!setup(c, sides, {"_Z13AddLoaderTaskP8LoadTask", 0x33764C})) return;
    script(c, "b4_add_loader_task utama", [](int) {
        claimTag("_Z13AddLoaderTaskP8LoadTask", 0x33764C);
        seedLoader(); seedLoaderTaskObj(9,1,7,3,2); argObj(0,9); g_want={"OS_SemaphorePost"};
    });
    script(c, "b4_add_loader_task tumbuh", [](int) {
        claimTag("_Z13AddLoaderTaskP8LoadTask", 0x33764C);
        seedLoader(); setArray(GB("loaderTasks"),0,2,2,5); seedLoaderTaskObj(9,2,8,1,1); argObj(0,9);
    });
    script(c, "b4_add_loader_task reentransi", [](int) {
        claimTag("_Z13AddLoaderTaskP8LoadTask", 0x33764C);
        seedLoader(); seedLoaderTaskObj(9,1,7,3,2); argObj(0,9); reenterAt("_Z14OS_MutexObtainPv");
    });
}
DT_TEST(batch4, b4_has_load_task, "_Z11HasLoadTaskP7ZIPFileiii") {
    Sides sides;
    if (!setup(c, sides, {"_Z11HasLoadTaskP7ZIPFileiii", 0x337728})) return;
    script(c, "b4_has_load_task cocok", [](int) {
        claimTag("_Z11HasLoadTaskP7ZIPFileiii", 0x337728);
        // Batch46: HasLoadTask bool bebas, bukan return
        // this; cocok -> ret=asing/1 (batch45 model hilang).
        seedLoader(); argObj(0,1); argVal(1,7); argVal(2,3); argVal(3,99); g_want={"ret=asing/1"};
    });
    script(c, "b4_has_load_task whole-bank", [](int) {
        claimTag("_Z11HasLoadTaskP7ZIPFileiii", 0x337728);
        seedLoader(); argObj(0,2); argVal(1,8); argVal(2,123); argVal(3,0);
    });
    script(c, "b4_has_load_task mutasi", [](int) {
        claimTag("_Z11HasLoadTaskP7ZIPFileiii", 0x337728);
        seedLoader(); argObj(0,1); argVal(1,7); argVal(2,4); argVal(3,0); mutateAt("_Z14OS_MutexObtainPv",{MP(7,0x1C,3,4)});
    });
}
DT_TEST(batch4, b4_mp3_load_request, "_ZN16CAEMP3BankLoader11LoadRequestEP7ZIPFileiii") {
    Sides sides;
    if (!setup(c, sides, {"_ZN16CAEMP3BankLoader11LoadRequestEP7ZIPFileiii", 0x3382CC})) return;
    script(c, "b4_mp3_load_request utama", [](int) {
        claimTag("_ZN16CAEMP3BankLoader11LoadRequestEP7ZIPFileiii", 0x3382CC);
        seedMP3Loader(); argObj(1,1); argVal(2,30); argVal(3,2); argVal(4,1); g_want={"OS_SemaphorePost"};
    });
    script(c, "b4_mp3_load_request duplikat", [](int) {
        claimTag("_ZN16CAEMP3BankLoader11LoadRequestEP7ZIPFileiii", 0x3382CC);
        seedMP3Loader(); setArray(GB("loaderTasks"),0,4,1,5); seedLoaderTaskObj(8,1,30,-1,0); setP(5,0,8); argObj(1,1); argVal(2,30); argVal(3,2); argVal(4,1);
    });
    script(c, "b4_mp3_load_request reentransi", [](int) {
        claimTag("_ZN16CAEMP3BankLoader11LoadRequestEP7ZIPFileiii", 0x3382CC);
        seedMP3Loader(); argObj(1,2); argVal(2,31); argVal(3,1); argVal(4,2); reenterAt("_Z14OS_MutexObtainPv");
    });
}
DT_TEST(batch4, b4_mp3_load_sound, "_ZN16CAEMP3BankLoader9LoadSoundEtts") {
    Sides sides;
    if (!setup(c, sides, {"_ZN16CAEMP3BankLoader9LoadSoundEtts", 0x33849C})) return;
    script(c, "b4_mp3_load_sound utama", [](int) {
        claimTag("_ZN16CAEMP3BankLoader9LoadSoundEtts", 0x33849C);
        // Batch47: akar model hilang batch45/46 bukan
        // slot Bank, tapi guard bank>m_nBankCount:
        // seedMP3Loader bankCount=20, arg bank=30 ->
        // return sebelum GetBankLookup di kedua sisi
        // (log sama, model absen). Naikkan bankCount ke
        // 40 + slot0 Bank=29 agar jalur utama
        // GetBankLookup->LoadRequest benar-benar terlatih.
        seedMP3Loader(); setV(-1,0x22,1,40); setV(6,0,2,29); argVal(1,30); argVal(2,2); argVal(3,0); g_want={"GetBankLookup","OS_SemaphorePost"};
    });
    script(c, "b4_mp3_load_sound gate", [](int) {
        claimTag("_ZN16CAEMP3BankLoader9LoadSoundEtts", 0x33849C);
        seedMP3Loader(); argVal(1,30); argVal(2,0x190); argVal(3,0); g_absent={"GetBankLookup"};
    });
    script(c, "b4_mp3_load_sound sudah", [](int) {
        claimTag("_ZN16CAEMP3BankLoader9LoadSoundEtts", 0x33849C);
        seedMP3Loader(); setV(6,0,2,30); setV(6,0x18,2,2); argVal(1,30); argVal(2,2); argVal(3,0); mutateAt("_ZN13CAEBankLoader13GetBankLookupEt",{MP(-1,0x28,0,0)});
    });
}
DT_TEST(batch4, b4_oal_set_data, "_ZN9OALSource7SetDataEPvjjj") {
    Sides sides;
    if (!setup(c, sides, {"_ZN9OALSource7SetDataEPvjjj", 0x33A47C})) return;
    script(c, "b4_oal_set_data utama", [](int) {
        claimTag("_ZN9OALSource7SetDataEPvjjj", 0x33A47C);
        seedOALSource(); setV(-1,0x10,3,1); argObj(1,2); argVal(2,4096); argVal(3,44100); argVal(4,1); g_want={"alGenBuffers","alBufferData","alSourcei"};
    });
    script(c, "b4_oal_set_data preloop", [](int) {
        claimTag("_ZN9OALSource7SetDataEPvjjj", 0x33A47C);
        seedOALSource(); argObj(1,2); argVal(2,2048); argVal(3,22050); argVal(4,2);
    });
    script(c, "b4_oal_set_data mutasi", [](int) {
        claimTag("_ZN9OALSource7SetDataEPvjjj", 0x33A47C);
        seedOALSource(); setP(-1,0x18,-2); argObj(1,2); argVal(2,1024); argVal(3,8000); argVal(4,1); mutateAt("alBufferData",{MP(-1,0x34,6,(long long)fbits(0.25f))});
    });
}
DT_TEST(batch4, b4_oal_set_zero, "_ZN9OALSource7SetZeroEjj") {
    Sides sides;
    if (!setup(c, sides, {"_ZN9OALSource7SetZeroEjj", 0x33A5E4})) return;
    script(c, "b4_oal_set_zero utama", [](int) {
        claimTag("_ZN9OALSource7SetZeroEjj", 0x33A5E4);
        seedOALSource(); argVal(1,2048); argVal(2,44100); g_want={"alBufferData","sink:free"};
    });
    script(c, "b4_oal_set_zero kecil", [](int) {
        claimTag("_ZN9OALSource7SetZeroEjj", 0x33A5E4);
        seedOALSource(); setP(-1,0x18,-2); argVal(1,16); argVal(2,8000);
    });
    script(c, "b4_oal_set_zero reentransi", [](int) {
        claimTag("_ZN9OALSource7SetZeroEjj", 0x33A5E4);
        seedOALSource(); argVal(1,512); argVal(2,11025); reenterAt("alBufferData");
    });
}
DT_TEST(batch4, b4_oal_pause, "_ZN9OALSource5PauseEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN9OALSource5PauseEv", 0x33A72C})) return;
    script(c, "b4_oal_pause utama", [](int) {
        claimTag("_ZN9OALSource5PauseEv", 0x33A72C);
        seedOALSource(); g_want={"alSourcePause"};
    });
    script(c, "b4_oal_pause obtain", [](int) {
        claimTag("_ZN9OALSource5PauseEv", 0x33A72C);
        seedOALSource(); setV(-1,0x0C,4,0); setV(-1,0x10,3,1); g_want={"alGenSources","alSourcePause"};
    });
    script(c, "b4_oal_pause mutasi", [](int) {
        claimTag("_ZN9OALSource5PauseEv", 0x33A72C);
        seedOALSource(); mutateAt("alSourcePause",{MP(-1,0x34,6,(long long)fbits(0.5f))});
    });
}
DT_TEST(batch4, b4_oal_set_volume, "_ZN9OALSource9SetVolumeEf") {
    Sides sides;
    if (!setup(c, sides, {"_ZN9OALSource9SetVolumeEf", 0x33A8A0})) return;
    script(c, "b4_oal_set_volume utama", [](int) {
        claimTag("_ZN9OALSource9SetVolumeEf", 0x33A8A0);
        seedOALSource(); argFlt(0,-6.0f); g_want={"exp2f","alSourcef"};
    });
    script(c, "b4_oal_set_volume clamp", [](int) {
        claimTag("_ZN9OALSource9SetVolumeEf", 0x33A8A0);
        seedOALSource(); argFlt(0,12.0f);
    });
    script(c, "b4_oal_set_volume mutasi", [](int) {
        claimTag("_ZN9OALSource9SetVolumeEf", 0x33A8A0);
        seedOALSource(); argFlt(0,-12.0f); mutateAt("alSourcef",{MP(-1,0x38,3,123)});
    });
}
DT_TEST(batch4, b4_hw_service, "_ZN16CAEAudioHardware7ServiceEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN16CAEAudioHardware7ServiceEv", 0x46CB9C})) return;
    script(c, "b4_hw_service utama", [](int) {
        claimTag("_ZN16CAEAudioHardware7ServiceEv", 0x46CB9C);
        seedHWService(); g_want={"virt3","virt7"};
    });
    script(c, "b4_hw_service satu", [](int) {
        claimTag("_ZN16CAEAudioHardware7ServiceEv", 0x46CB9C);
        seedHWService(); setV(-1,0x4A,2,1);
    });
    script(c, "b4_hw_service mutasi", [](int) {
        claimTag("_ZN16CAEAudioHardware7ServiceEv", 0x46CB9C);
        seedHWService(); mutateAt("virt3",{MP(-1,0x208,6,(long long)fbits(-30.0f))});
    });
}
DT_TEST(batch4, b4_handle_swim_wake, "_ZN17CAEPedAudioEntity14HandleSwimWakeEi") {
    Sides sides;
    if (!setup(c, sides, {"_ZN17CAEPedAudioEntity14HandleSwimWakeEi", 0x474BC8})) return;
    script(c, "b4_handle_swim_wake utama", [](int) {
        claimTag("_ZN17CAEPedAudioEntity14HandleSwimWakeEi", 0x474BC8);
        seedSwimWake(); R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",{1}); g_want={"Initialise","RequestNewSound"};
    });
    script(c, "b4_handle_swim_wake gate-bank", [](int) {
        claimTag("_ZN17CAEPedAudioEntity14HandleSwimWakeEi", 0x474BC8);
        seedSwimWake(); R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",{0}); R("_ZN12CAudioEngine19IsLoadingTuneActiveEv",{0}); g_want={"LoadSoundBank"}; g_absent={"RequestNewSound"};
    });
    script(c, "b4_handle_swim_wake sudah-main", [](int) {
        claimTag("_ZN17CAEPedAudioEntity14HandleSwimWakeEi", 0x474BC8);
        seedSwimWake(); R("_ZN15CAESoundManager51AreSoundsOfThisEventPlayingForThisEntityAndPhysicalEsP14CAEAudioEntityP9CPhysical",{1}); mutateAt("_ZN15CAESoundManager51AreSoundsOfThisEventPlayingForThisEntityAndPhysicalEsP14CAEAudioEntityP9CPhysical",{MP(-1,0x94,4,12345)});
    });
}
DT_TEST(batch4, b4_request_player_conversation, "_ZN23CAEPedSpeechAudioEntity25RequestPlayerConversationEP4CPed") {
    Sides sides;
    if (!setup(c, sides, {"_ZN23CAEPedSpeechAudioEntity25RequestPlayerConversationEP4CPed", 0x47744C})) return;
    script(c, "b4_request_player_conversation utama", [](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity25RequestPlayerConversationEP4CPed", 0x47744C);
        seedConversation(); g_want={"FindPlayerPed","ret=asing/1"};
    });
    script(c, "b4_request_player_conversation gate", [](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity25RequestPlayerConversationEP4CPed", 0x47744C);
        seedConversation(); setV(0,0x402,0,1); g_absent={"FindPlayerPed"};
    });
    script(c, "b4_request_player_conversation penuh", [](int) {
        claimTag("_ZN23CAEPedSpeechAudioEntity25RequestPlayerConversationEP4CPed", 0x47744C);
        seedConversation(); for(int i=0;i<6;i++) setV(GB("slots"),i*0x28,1,1); mutateAt("_Z13FindPlayerPedi",{MP(GB("playerConv"),0,0,0)});
    });
}
DT_TEST(batch4, b4_sound_manager_service, "_ZN15CAESoundManager7ServiceEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN15CAESoundManager7ServiceEv", 0x483E18})) return;
    script(c, "b4_sound_manager_service utama", [](int) {
        claimTag("_ZN15CAESoundManager7ServiceEv", 0x483E18);
        seedSoundManager(); g_want={"GetChannelPlayTimes","PlaySound"};
    });
    script(c, "b4_sound_manager_service pause", [](int) {
        claimTag("_ZN15CAESoundManager7ServiceEv", 0x483E18);
        seedSoundManager(); setV(GB("userPause"),0,0,1); setV(-1,0x9AD4,0,0);
    });
    script(c, "b4_sound_manager_service mutasi", [](int) {
        claimTag("_ZN15CAESoundManager7ServiceEv", 0x483E18);
        seedSoundManager(); mutateAt("_ZN16CAEAudioHardware19GetChannelPlayTimesEsPs",{MP(-1,0x9AD0,4,99950)});
    });
}
DT_TEST(batch4, b4_static_set_audio_buffer, "_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst") {
    Sides sides;
    if (!setup(c, sides, {"_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", 0x485360})) return;
    script(c, "b4_static_set_audio_buffer utama", [](int) {
        claimTag("_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", 0x485360);
        seedStaticChannel(); g_want={"alSourcei","alSourcef"};
    });
    script(c, "b4_static_set_audio_buffer gate", [](int) {
        claimTag("_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", 0x485360);
        seedStaticChannel(); argVal(5,0); g_absent={"alSourcei"};
    });
    script(c, "b4_static_set_audio_buffer tanpa-loop", [](int) {
        claimTag("_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", 0x485360);
        seedStaticChannel(); setP(-1,0x08,-2); argVal(4,0xFFFF); mutateAt("alSourcei",{MP(GB("numChannelsUsed"),0,3,9)});
    });
}
DT_TEST(batch4, b4_process_aircraft, "_ZN21CAEVehicleAudioEntity15ProcessAircraftER14cVehicleParams") {
    Sides sides;
    if (!setup(c, sides, {"_ZN21CAEVehicleAudioEntity15ProcessAircraftER14cVehicleParams", 0x48F2C0})) return;
    script(c, "b4_process_aircraft player-jet", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity15ProcessAircraftER14cVehicleParams", 0x48F2C0);
        seedVehicleAudio(); setV(-1,0x94,0,5); setV(-1,0xB9,0,1); setV(1,0x32,1,0x207);
    });
    script(c, "b4_process_aircraft ai-heli", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity15ProcessAircraftER14cVehicleParams", 0x48F2C0);
        seedVehicleAudio(); setV(-1,0x94,0,4); setV(-1,0xB9,0,0); setV(1,0x5A,0,0x18);
    });
    script(c, "b4_process_aircraft gate", [](int) {
        claimTag("_ZN21CAEVehicleAudioEntity15ProcessAircraftER14cVehicleParams", 0x48F2C0);
        seedVehicleAudio(); setV(-1,0x94,0,6); setV(-1,0xB9,0,0); R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",{0}); mutateAt("_ZN16CAEAudioHardware17IsSoundBankLoadedEts",{MP(-1,0xBC,0,1)});
    });
}
DT_TEST(batch4, b4_remove_not_add, "_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector") {
    Sides sides;
    if (!setup(c, sides, {"_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector", 0x6FF1A8})) return;
    script(c, "b4_remove_not_add grenade", [](int) {
        claimTag("_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector", 0x6FF1A8);
        seedCommon(); argObj(0,0); argVal(1,16); argFlt(0,10.0f); argFlt(1,20.0f); argFlt(2,1.0f); g_want={"AddExplosion"};
    });
    script(c, "b4_remove_not_add rocket", [](int) {
        claimTag("_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector", 0x6FF1A8);
        seedCommon(); argObj(0,0); argVal(1,19); argFlt(0,1.0f); argFlt(1,2.0f); argFlt(2,3.0f);
    });
    script(c, "b4_remove_not_add default", [](int) {
        claimTag("_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector", 0x6FF1A8);
        seedCommon(); argObj(0,0); argVal(1,22); argFlt(0,0.0f); argFlt(1,0.0f); argFlt(2,0.0f); g_absent={"AddExplosion"}; reenterAt("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
    });
}
DT_TEST(batch4, b4_initialise_weapons, "_ZN7CWeapon17InitialiseWeaponsEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon17InitialiseWeaponsEv", 0x700A8C})) return;
    script(c, "b4_initialise_weapons utama", [](int) {
        claimTag("_ZN7CWeapon17InitialiseWeaponsEv", 0x700A8C);
        seedCommon(); setV(GB("photoTaken"),0,0,1); setV(GB("takePhoto"),0,0,1); g_want={"CWeaponInfo10Initialise","CBulletInfo10Initialise"};
    });
    script(c, "b4_initialise_weapons ulang", [](int) {
        claimTag("_ZN7CWeapon17InitialiseWeaponsEv", 0x700A8C);
        seedCommon(); g_calls=2;
    });
    script(c, "b4_initialise_weapons mutasi", [](int) {
        claimTag("_ZN7CWeapon17InitialiseWeaponsEv", 0x700A8C);
        seedCommon(); mutateAt("_ZN9CShotInfo10InitialiseEv",{MP(GB("photoTaken"),0,0,1)});
    });
}
DT_TEST(batch4, b4_shutdown_weapons, "_ZN7CWeapon15ShutdownWeaponsEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon15ShutdownWeaponsEv", 0x700AC8})) return;
    script(c, "b4_shutdown_weapons utama", [](int) {
        claimTag("_ZN7CWeapon15ShutdownWeaponsEv", 0x700AC8);
        seedCommon(); g_want={"CWeaponInfo8Shutdown","RemoveCollisionVolumes"};
    });
    script(c, "b4_shutdown_weapons ulang", [](int) {
        claimTag("_ZN7CWeapon15ShutdownWeaponsEv", 0x700AC8);
        seedCommon(); g_calls=2;
    });
    script(c, "b4_shutdown_weapons reentransi", [](int) {
        claimTag("_ZN7CWeapon15ShutdownWeaponsEv", 0x700AC8);
        seedCommon(); reenterAt("_ZN10CExplosion8ShutdownEv");
    });
}
DT_TEST(batch4, b4_update_weapons, "_ZN7CWeapon13UpdateWeaponsEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CWeapon13UpdateWeaponsEv", 0x700AF4})) return;
    script(c, "b4_update_weapons utama", [](int) {
        claimTag("_ZN7CWeapon13UpdateWeaponsEv", 0x700AF4);
        seedCommon(); g_want={"CShotInfo6Update","CBulletInfo6Update"};
    });
    script(c, "b4_update_weapons ulang", [](int) {
        claimTag("_ZN7CWeapon13UpdateWeaponsEv", 0x700AF4);
        seedCommon(); g_calls=2;
    });
    script(c, "b4_update_weapons mutasi", [](int) {
        claimTag("_ZN7CWeapon13UpdateWeaponsEv", 0x700AF4);
        seedCommon(); mutateAt("_ZN10CExplosion6UpdateEv",{MP(GB("photoFrames"),0,3,77)});
    });
}
DT_TEST(batch4, b4_do_drive_by, "_ZN8CVehicle18DoDriveByShootingsEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN8CVehicle18DoDriveByShootingsEv", 0x70801C})) return;
    script(c, "b4_do_drive_by fire", [](int) {
        claimTag("_ZN8CVehicle18DoDriveByShootingsEv", 0x70801C);
        seedVehicleGuns(); g_want={"DoGunFlash"};
    });
    script(c, "b4_do_drive_by no-look", [](int) {
        claimTag("_ZN8CVehicle18DoDriveByShootingsEv", 0x70801C);
        seedVehicleGuns(); R("_ZN4CPad11GetLookLeftEb",{0}); R("_ZN4CPad12GetLookRightEb",{0}); setV(0,0x73C,3,50);
    });
    script(c, "b4_do_drive_by gate-slot", [](int) {
        claimTag("_ZN8CVehicle18DoDriveByShootingsEv", 0x70801C);
        seedVehicleGuns(); setV(9,0x14,3,3); g_absent={"DoGunFlash"}; mutateAt("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",{MP(9,0x14,3,4)});
    });
}
DT_TEST(batch4, b4_do_fixed, "_ZN8CVehicle18DoFixedMachineGunsEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN8CVehicle18DoFixedMachineGunsEv", 0x708394})) return;
    script(c, "b4_do_fixed fire", [](int) {
        claimTag("_ZN8CVehicle18DoFixedMachineGunsEv", 0x708394);
        seedVehicleGuns(); setV(GB("camera"),0x198,3,3); g_want={"ReportWeaponEvent"};
    });
    script(c, "b4_do_fixed reload", [](int) {
        claimTag("_ZN8CVehicle18DoFixedMachineGunsEv", 0x708394);
        seedVehicleGuns(); setV(GB("camera"),0x198,3,3); R("_ZN4CPad14GetCarGunFiredEbb",{0}); setV(-1,0x65C,4,98000); setV(-1,0x61D,0,1);
    });
    script(c, "b4_do_fixed gate", [](int) {
        claimTag("_ZN8CVehicle18DoFixedMachineGunsEv", 0x708394);
        seedVehicleGuns(); setV(GB("camera"),0x198,3,2); g_absent={"GetCarGunFired"}; mutateAt("_ZN4CPad6GetPadEi",{MP(-1,0x61D,0,7)});
    });
}
DT_TEST(batch4, b4_fire_fixed, "_ZN8CVehicle20FireFixedMachineGunsEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN8CVehicle20FireFixedMachineGunsEv", 0x708448})) return;
    script(c, "b4_fire_fixed utama", [](int) {
        claimTag("_ZN8CVehicle20FireFixedMachineGunsEv", 0x708448);
        seedVehicleGuns(); setV(-1,0x61D,0,1); g_want={"ReportWeaponEvent","FindPlayerVehicle"};
    });
    script(c, "b4_fire_fixed gate", [](int) {
        claimTag("_ZN8CVehicle20FireFixedMachineGunsEv", 0x708448);
        seedVehicleGuns(); setV(-1,0x65C,4,99900); g_absent={"ReportWeaponEvent"};
    });
    script(c, "b4_fire_fixed mutasi", [](int) {
        claimTag("_ZN8CVehicle20FireFixedMachineGunsEv", 0x708448);
        seedVehicleGuns(); mutateAt("rand",{MP(-1,0x61D,0,3)});
    });
}
DT_TEST(batch4, b4_copy_objects_cb, "_Z13CopyObjectsCBP8RwObjectPv") {
    Sides sides;
    if (!setup(c, sides, {"_Z13CopyObjectsCBP8RwObjectPv", 0x6B0E7C})) return;
    script(c, "b4_copy_objects_cb utama", [](int) {
        claimTag("_Z13CopyObjectsCBP8RwObjectPv", 0x6B0E7C);
        seedCommon(); setV(0,0,3,1); setP(GB("gpClump"),0,3); argObj(0,0); argObj(1,2); g_want={"RpAtomicClone","RpClumpAddAtomic","RpAtomicSetFrame"};
    });
    script(c, "b4_copy_objects_cb bukan-atomic", [](int) {
        claimTag("_Z13CopyObjectsCBP8RwObjectPv", 0x6B0E7C);
        seedCommon(); setV(0,0,3,2); argObj(0,0); argObj(1,2); g_absent={"RpAtomicClone"};
    });
    script(c, "b4_copy_objects_cb mutasi", [](int) {
        claimTag("_Z13CopyObjectsCBP8RwObjectPv", 0x6B0E7C);
        seedCommon(); setV(0,0,3,1); setP(GB("gpClump"),0,3); argObj(0,0); argObj(1,2); mutateAt("_Z13RpAtomicCloneP8RpAtomic",{MP(0,0,3,9)});
    });
}
DT_TEST(batch4, b4_water_shutdown, "_ZN11CWaterLevel8ShutdownEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN11CWaterLevel8ShutdownEv", 0x6B9894})) return;
    script(c, "b4_water_shutdown utama", [](int) {
        claimTag("_ZN11CWaterLevel8ShutdownEv", 0x6B9894);
        seedWater(); g_want={"RwTextureDestroy"};
    });
    script(c, "b4_water_shutdown sebagian", [](int) {
        claimTag("_ZN11CWaterLevel8ShutdownEv", 0x6B9894);
        seedWater(); setP(GB("gpSeaBedTex"),0,-2); setP(GB("wakeTex"),0,-2);
    });
    script(c, "b4_water_shutdown mutasi", [](int) {
        claimTag("_ZN11CWaterLevel8ShutdownEv", 0x6B9894);
        seedWater(); mutateAt("_Z16RwTextureDestroyP9RwTexture",{MP(GB("waterConfig"),0,3,4)});
    });
}
DT_TEST(batch4, b4_is_on_screen, "_Z10IsOnScreenRK7CVectorfb") {
    Sides sides;
    if (!setup(c, sides, {"_Z10IsOnScreenRK7CVectorfb", 0x6BB314})) return;
    script(c, "b4_is_on_screen depan", [](int) {
        claimTag("_Z10IsOnScreenRK7CVectorfb", 0x6BB314);
        seedCommon(); setP(GB("scene"),8,1); setF(1,0xA8,0.5f); setF(1,0xAC,100.0f); setVec(0,0,0.0f,0.0f,10.0f); argObj(0,0); argFlt(0,1.0f); argVal(1,1);
    });
    script(c, "b4_is_on_screen belakang", [](int) {
        claimTag("_Z10IsOnScreenRK7CVectorfb", 0x6BB314);
        seedCommon(); setP(GB("scene"),8,1); setF(1,0xA8,0.5f); setF(1,0xAC,100.0f); setVec(0,0,0.0f,0.0f,-10.0f); argObj(0,0); argFlt(0,1.0f); argVal(1,1);
    });
    script(c, "b4_is_on_screen jauh", [](int) {
        claimTag("_Z10IsOnScreenRK7CVectorfb", 0x6BB314);
        seedCommon(); setP(GB("scene"),8,1); setF(1,0xA8,0.5f); setF(1,0xAC,100.0f); setVec(0,0,0.0f,0.0f,200.0f); argObj(0,0); argFlt(0,1.0f); argVal(1,0); mutateAt("_ZmlRK7CMatrixRK7CVector",{MP(0,8,6,(long long)fbits(5.0f))});
    });
}
DT_TEST(batch4, b4_pre_render_water, "_ZN11CWaterLevel14PreRenderWaterEv") {
    Sides sides;
    if (!setup(c, sides, {"_ZN11CWaterLevel14PreRenderWaterEv", 0x6BB3A8})) return;
    script(c, "b4_pre_render_water utama", [](int) {
        claimTag("_ZN11CWaterLevel14PreRenderWaterEv", 0x6BB3A8);
        seedWater(); setP(GB("camera"),0x930,1); setF(1,0x90,0.5f); setF(1,0x94,0.5f); setF(1,0xAC,100.0f); setP(1,8,2); setP(2,0x20,3); seedMatrix(3); setF(GB("desiredFlowX"),0,1.0f); setF(GB("desiredFlowY"),0,0.0f); g_want={"emu_SetWaterTime","FindPlayerPed"};
    });
    script(c, "b4_pre_render_water gate", [](int) {
        claimTag("_ZN11CWaterLevel14PreRenderWaterEv", 0x6BB3A8);
        seedWater(); R("_ZN5CGame23CanSeeWaterFromCurrAreaEv",{0}); g_absent={"emu_SetWaterTime"};
    });
    script(c, "b4_pre_render_water frame29", [](int) {
        claimTag("_ZN11CWaterLevel14PreRenderWaterEv", 0x6BB3A8);
        seedWater(); setV(GB("frameCounter"),0,4,29); setP(GB("camera"),0x930,1); setF(1,0x90,0.5f); setF(1,0x94,0.5f); setF(1,0xAC,100.0f); setP(1,8,2); setP(2,0x20,3); seedMatrix(3); mutateAt("_Z16emu_SetWaterTimef",{MP(GB("flowX"),0,6,(long long)fbits(0.75f))});
    });
}
DT_TEST(batch4, b4_object_c1, "_ZN7CObjectC1Ev@0x53B828") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObjectC1Ev", 0x53B828, true})) return;
    script(c, "b4_object_c1 utama", [](int) {
        claimTag("_ZN7CObjectC1Ev", 0x53B828);
        seedObjectCtor();
    });
    script(c, "b4_object_c1 ulang", [](int) {
        claimTag("_ZN7CObjectC1Ev", 0x53B828);
        seedObjectCtor(); g_calls=2;
    });
    script(c, "b4_object_c1 mutasi", [](int) {
        claimTag("_ZN7CObjectC1Ev", 0x53B828);
        seedObjectCtor(); mutateAt("_ZN9CPhysicalC2Ev",{MP(-1,0x1A0,0,7)});
    });
}
DT_TEST(batch4, b4_object_c2, "_ZN7CObjectC2Ev@0x53B828") {
    Sides sides;
    if (!setup(c, sides, {"_ZN7CObjectC2Ev", 0x53B828, true})) return;
    script(c, "b4_object_c2 utama", [](int) {
        claimTag("_ZN7CObjectC2Ev", 0x53B828);
        seedObjectCtor();
    });
    script(c, "b4_object_c2 ulang", [](int) {
        claimTag("_ZN7CObjectC2Ev", 0x53B828);
        seedObjectCtor(); g_calls=2;
    });
    script(c, "b4_object_c2 reentransi", [](int) {
        claimTag("_ZN7CObjectC2Ev", 0x53B828);
        seedObjectCtor(); reenterAt("_ZN9CPhysicalC2Ev");
    });
}
DT_TEST(batch4, b4_projectile_c1, "_ZN11CProjectileC1Ei@0x54093C") {
    Sides sides;
    if (!setup(c, sides, {"_ZN11CProjectileC1Ei", 0x54093C, true})) return;
    script(c, "b4_projectile_c1 utama", [](int) {
        claimTag("_ZN11CProjectileC1Ei", 0x54093C);
        seedProjectileCtor();
    });
    script(c, "b4_projectile_c1 model0", [](int) {
        claimTag("_ZN11CProjectileC1Ei", 0x54093C);
        seedProjectileCtor(); argVal(1,0);
    });
    script(c, "b4_projectile_c1 mutasi", [](int) {
        claimTag("_ZN11CProjectileC1Ei", 0x54093C);
        seedProjectileCtor(); mutateAt("_ZN9CPhysicalC2Ev",{MP(-1,0x1A0,0,8)});
    });
}
DT_TEST(batch4, b4_projectile_c2, "_ZN11CProjectileC2Ei@0x54093C") {
    Sides sides;
    if (!setup(c, sides, {"_ZN11CProjectileC2Ei", 0x54093C, true})) return;
    script(c, "b4_projectile_c2 utama", [](int) {
        claimTag("_ZN11CProjectileC2Ei", 0x54093C);
        seedProjectileCtor();
    });
    script(c, "b4_projectile_c2 model400", [](int) {
        claimTag("_ZN11CProjectileC2Ei", 0x54093C);
        seedProjectileCtor(); argVal(1,400);
    });
    script(c, "b4_projectile_c2 reentransi", [](int) {
        claimTag("_ZN11CProjectileC2Ei", 0x54093C);
        seedProjectileCtor(); reenterAt("_ZN9CPhysicalC2Ev");
    });
}
