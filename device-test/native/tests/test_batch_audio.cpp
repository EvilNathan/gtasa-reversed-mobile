// Differential A/B batch Audio: slice eksklusif
// subsystem Audio, HEAD 19e95df (wave171) saat
// audit; verified 12.636/18.265. Audit ledger +
// regex DT_TEST gen_includes.py: Audio 820 baris,
// 284 reversed, 103 baris reversed belum
// terklaim. File ini mengklaim 37 simbol, 37
// case, semuanya `reversed`, tepat 1 baris
// ledger, belum terklaim regex, tidak ada di 4
// case tak-terlihat regex (jpeg_huffman_dct_
// helpers, wanted_crimes, generic_matrix_blend,
// w77_nv_texture; simbol tak-terlihatnya yang
// masih bebas hanya jpeg_fdct_float,
// jpeg_make_c_derived_tbl,
// NvCreateTextureFromHHDDSImage). Tiap simbol
// dipanggil literal (mangled+alamat ledger di
// body case-nya) dan dibedakan oleh tag klaim
// di log, alamat orig base+alamat persis,
// model-check hadir/absen per skrip, dan
// oracle log sink/virtual + return + hash state
// ternormalisasi persis orig vs rev.
//
// Alasan baru terhadap label blanket wave39-171
// (OpenAL/OAL, CAEAudioHardware, MP3Bank,
// AEStream/CAEStreamingChannel/CAEStreamThread,
// CAEPedSpeech, CAEVehicleAudioEntity "mahal",
// Audio/Radio besar): 37 badan di bawah adalah
// daun terbukti disasm libGTASA.so ab39a4ce
// (SHA-256 terverifikasi di samptest, baca-saja;
// alamat+ukuran sama ledger) tanpa direct-bl
// orig; semua panggilan keluar adalah PLT/GOT
// atau virtual (blr) yang direkam di kedua DSO.
// Multiset sink orig vs TU rev terkompilasi NDK
// android26 -O2 sama persis untuk 20 badan;
// sisanya beda hanya cleanup exception
// (_Unwind_Resume/D2/delete di jalur throw yang
// tidak dieksekusi skrip), __stack_chk_fail
// orig, situs unroll berbeda dengan panggilan
// tereksekusi sama (LoadTask::Load TryLoadSound
// 2/3 situs, IsCJDressed GetUppercaseKey 15/7,
// PlayLoadedSound Initialise 2/1 + CAESound D1
// 1/2, ChooseTalkRadioShow GetStatValue 48/38),
// atau asimetri perekam yang dinyatakan di
// bawah. Isi seberang sink tidak diklaim;
// sink direct-bl tidak diklaim.
//
// Yang ditolak per simbol tetap ditolak dan
// TIDAK diklaim: OALSource::SetZero/SetVolume
// (direct-bl wave165), CAEAudioHardware::
// Service (direct-bl wave161), OALSource::Pause
// (direct-bl), gate CAEAudioHardware::
// LoadSoundBank/LoadSound/PlayTrack/
// StartTrackPlayback, HasLoadTask/AddLoaderTask,
// CAEPedAudioEntity::HandleSwimWake,
// CAEStaticChannel::SetAudioBuffer,
// CAESoundManager::Service. Juga tidak diambil:
// semua direct-bl sisa Audio (QueueBuffer/Play
// OALSource, LoadRequest/LoadSound MP3,
// AddSayEvent, Radio Service/Track/
// ChooseTracks, Process* Vehicle selain Rain,
// StreamThread MainLoop), D0 deleting-dtor,
// __cxx_global_array_dtor (32 baris duplikat),
// OALSource::SetData (orig meng-inline ctor
// OALBuffer, rev memanggilnya sebagai sink --
// log tidak bisa disamakan jujur),
// RequestPlayerConversation (rev memanggil
// Reserve yang di-inline orig).
//
// Kelompok pola (37):
// (1) MP3 bank/loader x6: BankLoadingThread,
//     CAEMP3BankLoader::Initialise/Service,
//     LoadTask::Load/TryLoadSound, OALService.
// (2) OALBuffer/OALSource x8: ctor kecil C1/C2,
//     ctor preloop C1/C2, dtor D1/D2 (pasangan
//     alias alamat sama, kedua nama dipanggil
//     literal dan dibedakan tag klaim; hasil
//     badan sama, itu jujur), UnqueueBuffers,
//     ObtainSource.
// (3) CAEAudioHardware x5: InitOpenALListener,
//     Terminate, RescaleChannelVolumes,
//     PlaySound, GetBeatInfo.
// (4) CAEPedSpeechAudioEntity x6:
//     StopCurrentSpeech, LoadAndPlaySpeech,
//     UpdateParameters, Service,
//     IsCJDressedInForGangSpeech,
//     PlayLoadedSound.
// (5) CAERadioTrackManager x3:
//     CheckForMissionStatsChanges, StopRadio,
//     ChooseTalkRadioShow.
// (6) Streaming x5: CAEStreamingChannel::Play/
//     SetFrequencyScalingFactor,
//     CAEStreamThread::Initialise/Start (20 B,
//     bukan gate forwarding: m_bActive=true +
//     OS_SemaphorePost daun)/PlayTrack.
// (7) CAEVehicleAudioEntity x4:
//     UpdateParameters, RequestBankSlot,
//     JustGotOutOfVehicleAsDriver,
//     ProcessRainOnVehicle.
//
// Perekam GOT: semua slot bernama sink di kedua
// DSO dipatch (orig nama polos, rev nama polos +
// rev_ + alias mangled al* TU OALService);
// setup gagal eksplisit bila fn orig bukan
// base+alamat ledger, slot sink orig/rev hilang
// (kecuali asimetri di bawah), global rev
// hilang, slot GOT data orig/rev tidak menunjuk
// storage yang di-seed, slot polos global di
// DSO rev menunjuk storage orig, atau rentang
// global tumpang-tindih. Slot + global
// dipulihkan utuh sesudah case. Global di-seed
// in-place per sisi (orig base+alamat, rev
// rev_<nama>); tabel read-only (daysInMonth,
// gnTalkRadioShowLengthsMs,
// gRadioNumMusicTracksPerStation) tidak
// di-seed, isinya masuk hash state sehingga
// beda tabel orig/rev terdeteksi. Global yang
// hanya alamatnya diteruskan ke sink
// (AEAudioHardware/AESoundManager/AudioEngine/
// AESmoothFadeThread) di-seed pola 0x40 byte.
// Fabrikasi THIS/OBJ/arena per sisi, tag
// pointer ternormalisasi, hash state
// ternormalisasi (kata sejajar menunjuk
// fabrikasi/arena/global/vtable/DSO diganti
// tag). Flag reentransi disimpan/dipulihkan di
// invokeClaim agar sink luar sesudah reentransi
// tetap terekam (pelajaran wave167-171).
// Skrip per klaim: cabang utama/gate/nilai
// tepi + mutasi perekam (balik field
// THIS/global/preset di sink bernama) dan/atau
// reentransi klaim sekali di sink bernama,
// dinyatakan di seed tiap skrip; panggilan
// kedua memakai fabrikasi sama tanpa seed ulang
// pada skrip yang menyatakannya.
//
// Asimetri perekam dinyatakan eksplisit:
// memcpy/memmove/memset dilakukan nyata tetapi
// TIDAK di-log (rev meng-inline-nya di
// GetBeatInfo/MP3; hasil teramati via hash
// state). CMatrix::~CMatrix orig-only di
// Speech UpdateParameters: perekam senyap
// no-op tidak di-log. OALBase::~OALBase
// rev-only di OALBuffer dtor (orig meng-inline
// --livingCount): perekam senyap melakukan
// --livingCount rev, tidak di-log; D2 sendiri
// tidak diklaim. CAESound::Initialise perekam
// menolkan objek scratch 0x80 byte agar scratch
// stack deterministik. malloc/operator new ->
// arena pola deterministik; free/delete ->
// log tag no-op. AudioLog10/powf dihitung nyata
// (log10f/powf, satu proses). Out-param sink
// (alGen*, alGetSourcei, OS_FileRead/Open,
// DecodeEntireFile, GetSoundBuffer,
// TryLoadSound, ZIP ReadExisting) ditulis dari
// preset skrip; isi seberang sink tidak diklaim.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat, verified tidak naik karena file
// ditulis; integrator perlu regen cases.inc/
// ledger.inc via gen_includes.py lalu run
// perangkat. Hash terkunci 12527bfd di
// docs/TARGET.md BELUM TERBUKTI untuk rincian
// ini; bukti disasm memakai ab39a4ce.
// Batch36: passthrough libc/allocator di luar claim+di
// perekam (malloc/free/_Znwm/_ZdlPv/_ZdaPv/strlen/strcat/
// powf dari GotPatch.old), snprintf stub variadic vsnprintf
// nyata, RecGuard sinkCore/virtCore, nameEq, filter tipe
// reloc findGotSlots. Sebelumnya hex32/strTag adapter kena
// stub snprintf/strlen/strcat dan alokasi string/map masuk
// arena klaim untuk klaim yang me-list sink itu. Timeout
// service/thread (8) dan crash (12) BELUM TERBUKTI akarnya;
// rerun perangkat yang memutuskan (ADB offline).
#include "../framework.h"

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <map>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch_audio {

// ------------------------------------------------------------ fabrikasi
constexpr size_t kThisSize = 0x26000;
constexpr int kNumObj = 12;
constexpr size_t kObjSize = 0x3000;
constexpr size_t kArenaSize = 0x100000;
alignas(16) static unsigned char g_this[2][kThisSize];
alignas(16) static unsigned char g_obj[2][kNumObj][kObjSize];
alignas(16) static unsigned char g_arena[2][kArenaSize];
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

std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char b[16]; std::snprintf(b, sizeof b, "%08x", v); return b;
}
std::string hex64(uint64_t v) {
    char b[24]; std::snprintf(b, sizeof b, "%016llx",
                              (unsigned long long)v); return b;
}
void out(const std::string& s) { g_out.push_back(s); }
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = (unsigned char)((i * 17 + seed * 41 + 9) & 0xFF);
}

// ------------------------------------------------------------ global
struct GlobalDef {
    const char* key;
    const char* name;
    uint32_t addr;
    size_t size;
    int mode; // 0 seed, 1 readonly
};
const GlobalDef kGlobals[] = {
    {"kill", "killLoaderThread", 0x8BE330, 1, 0},
    {"skip", "SkipBankLoader", 0x85DCE8, 4, 0},
    {"loaderSem", "loaderSemaphore", 0x8BE328, 8, 0},
    {"loaderMutex", "loaderMutex", 0x8BE368, 8, 0},
    {"loaderTasks", "loaderTasks", 0x8BE348, 16, 0},
    {"finishedTasks", "finishedTasks", 0x8BE358, 16, 0},
    {"bankInfo", "bankInfo", 0x8BE308, 16, 0},
    {"soundInfoFile", "soundInfoFile", 0x8BE318, 8, 0},
    {"trashMutex", "trashMutex", 0x8BE390, 8, 0},
    {"trashCan", "_ZN7OALBase8trashCanE", 0x8BE378, 16, 0},
    {"livingCount", "_ZN7OALBase11livingCountE", 0x8BE388, 4, 0},
    {"activeSources", "_ZN9OALSource13activeSourcesE", 0x8BE398, 16, 0},
    {"lastZIP", "_ZN8LoadTask7lastZIPE", 0x8BE338, 8, 0},
    {"lastHandle", "_ZN8LoadTask10lastHandleE", 0x8BE340, 8, 0},
    {"aeHW", "AEAudioHardware", 0xBA9640, 0x40, 0},
    {"aeFade", "AESmoothFadeThread", 0xBAA3D8, 0x40, 0},
    {"aeSoundMgr", "AESoundManager", 0xBAC900, 0x40, 0},
    {"audioEngine", "AudioEngine", 0xBB65F8, 0x40, 0},
    {"slots", "_ZN23CAEPedSpeechAudioEntity16s_PedSpeechSlotsE", 0xBAB850, 0xF0, 0},
    {"playerSpeaking", "_ZN23CAEPedSpeechAudioEntity18s_bAPlayerSpeakingE", 0xBAB97D, 1, 0},
    {"forceAudible", "_ZN23CAEPedSpeechAudioEntity15s_bForceAudibleE", 0xBAB97E, 1, 0},
    {"convPed1", "_ZN23CAEPedSpeechAudioEntity19s_pConversationPed1E", 0xBAB948, 8, 0},
    {"convPed2", "_ZN23CAEPedSpeechAudioEntity19s_pConversationPed2E", 0xBAB950, 8, 0},
    {"convSlot1", "_ZN23CAEPedSpeechAudioEntity23s_pConversationPedSlot1E", 0xBAB958, 2, 0},
    {"convSlot2", "_ZN23CAEPedSpeechAudioEntity23s_pConversationPedSlot2E", 0xBAB95A, 2, 0},
    {"pedConv", "_ZN23CAEPedSpeechAudioEntity27s_bPedConversationHappeningE", 0xBAB968, 1, 0},
    {"playerConv", "_ZN23CAEPedSpeechAudioEntity30s_bPlayerConversationHappeningE", 0xBAB969, 1, 0},
    {"playerConvPed", "_ZN23CAEPedSpeechAudioEntity24s_pPlayerConversationPedE", 0xBAB960, 8, 0},
    {"timerMs", "_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4, 0},
    {"timerPauseMs", "_ZN6CTimer31m_snTimeInMillisecondsPauseModeE", 0xBDC560, 4, 0},
    {"userPause", "_ZN6CTimer11m_UserPauseE", 0xBDC594, 1, 0},
    {"codePause", "_ZN6CTimer11m_CodePauseE", 0xBDC595, 1, 0},
    {"clockMonths", "_ZN6CClock19ms_nGameClockMonthsE", 0xBBBC18, 1, 0},
    {"clockDays", "_ZN6CClock17ms_nGameClockDaysE", 0xBBBC19, 1, 0},
    {"clockHours", "_ZN6CClock18ms_nGameClockHoursE", 0xBBBC1A, 1, 0},
    {"daysInMonth", "_ZN6CClock11daysInMonthE", 0x885CC8, 12, 1},
    {"djPending", "_ZN20CAERadioTrackManager25m_nSpecialDJBanterPendingE", 0xBABA00, 1, 0},
    {"djIndex", "_ZN20CAERadioTrackManager23m_nSpecialDJBanterIndexE", 0xBABA01, 1, 0},
    {"cities", "_ZN20CAERadioTrackManager20m_nStatsCitiesPassedE", 0xBABA02, 1, 0},
    {"stat0", "_ZN20CAERadioTrackManager21m_nStatsPassedCasino3E", 0xBABA03, 1, 0},
    {"stat1", "_ZN20CAERadioTrackManager21m_nStatsPassedCasino6E", 0xBABA04, 1, 0},
    {"stat2", "_ZN20CAERadioTrackManager22m_nStatsPassedCasino10E", 0xBABA05, 1, 0},
    {"stat3", "_ZN20CAERadioTrackManager18m_nStatsPassedCat1E", 0xBABA06, 1, 0},
    {"stat4", "_ZN20CAERadioTrackManager21m_nStatsPassedDesert1E", 0xBABA07, 1, 0},
    {"stat5", "_ZN20CAERadioTrackManager21m_nStatsPassedDesert3E", 0xBABA08, 1, 0},
    {"stat6", "_ZN20CAERadioTrackManager21m_nStatsPassedDesert5E", 0xBABA09, 1, 0},
    {"stat7", "_ZN20CAERadioTrackManager21m_nStatsPassedDesert8E", 0xBABA0A, 1, 0},
    {"stat8", "_ZN20CAERadioTrackManager22m_nStatsPassedDesert10E", 0xBABA0B, 1, 0},
    {"stat9", "_ZN20CAERadioTrackManager21m_nStatsPassedFarlie3E", 0xBABA0C, 1, 0},
    {"stat10", "_ZN20CAERadioTrackManager20m_nStatsPassedLAFin2E", 0xBABA0D, 1, 0},
    {"stat11", "_ZN20CAERadioTrackManager22m_nStatsPassedMansion2E", 0xBABA0E, 1, 0},
    {"stat12", "_ZN20CAERadioTrackManager20m_nStatsPassedRyder2E", 0xBABA0F, 1, 0},
    {"stat13", "_ZN20CAERadioTrackManager19m_nStatsPassedRiot1E", 0xBABA10, 1, 0},
    {"stat14", "_ZN20CAERadioTrackManager21m_nStatsPassedSCrash1E", 0xBABA11, 1, 0},
    {"stat15", "_ZN20CAERadioTrackManager20m_nStatsPassedStrap4E", 0xBABA12, 1, 0},
    {"stat16", "_ZN20CAERadioTrackManager20m_nStatsPassedSweet2E", 0xBABA13, 1, 0},
    {"stat17", "_ZN20CAERadioTrackManager20m_nStatsPassedTruth2E", 0xBABA14, 1, 0},
    {"stat18", "_ZN20CAERadioTrackManager21m_nStatsPassedVCrash2E", 0xBABA15, 1, 0},
    {"stat19", "_ZN20CAERadioTrackManager23m_nStatsStartedBadlandsE", 0xBABA16, 1, 0},
    {"stat20", "_ZN20CAERadioTrackManager19m_nStatsStartedCat2E", 0xBABA17, 1, 0},
    {"stat21", "_ZN20CAERadioTrackManager21m_nStatsStartedCrash1E", 0xBABA18, 1, 0},
    {"lastHitDays", "_ZN20CAERadioTrackManager28m_nStatsLastHitGameClockDaysE", 0xBABA19, 1, 0},
    {"lastHitHours", "_ZN20CAERadioTrackManager29m_nStatsLastHitGameClockHoursE", 0xBABA1A, 1, 0},
    {"lastHitTimeout", "_ZN20CAERadioTrackManager27m_nStatsLastHitTimeOutHoursE", 0xBABA1B, 1, 0},
    {"musicHistory", "_ZN20CAERadioTrackManager25m_nMusicTrackIndexHistoryE", 0xBABA1C, 280, 0},
    {"talkLengths", "gnTalkRadioShowLengthsMs", 0x884510, 124, 1},
    {"radioNumTracks", "gRadioNumMusicTracksPerStation", 0x8827D0, 48, 1},
    {"wasPlaylist", "wasPlaylistPlaying", 0xBB63E8, 1, 0},
    {"dummySlots", "_ZN21CAEVehicleAudioEntity18s_DummyEngineSlotsE", 0xBB63F0, 40, 0},
    {"nextDummy", "_ZN21CAEVehicleAudioEntity21s_NextDummyEngineSlotE", 0xBB6420, 2, 0},
    {"playerDriver", "_ZN21CAEVehicleAudioEntity15s_pPlayerDriverE", 0xBB6428, 8, 0},
    {"attachedRadio", "_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE", 0xBB6430, 8, 0},
    {"eventVolumes", "_ZN14CAEAudioEntity20m_pAudioEventVolumesE", 0xC55B70, 8, 0},
    {"underWater", "_ZN8CWeather14UnderWaternessE", 0xD21714, 4, 0},
    {"rainVolume", "_ZN21CAEWeatherAudioEntity14m_sfRainVolumeE", 0x8853D0, 4, 0},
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

// ------------------------------------------------------------ sink
enum Action {
    A_NONE, A_MALLOC, A_FREE, A_MEMCPY, A_MEMMOVE, A_MEMSET,
    A_STRLEN, A_STRCAT, A_SNPRINTF, A_ALGEN, A_ALGETSRC,
    A_ALUNQUEUE, A_ALQUEUE, A_ALDEL, A_ALBUFFERDATA,
    A_LISTENERFV, A_ALCCREATE, A_FILEREAD, A_FILEOPEN,
    A_DECODE, A_READ, A_GETSOUNDBUF, A_TRYLOAD,
    A_REQNEWSOUND, A_SOUNDINIT, A_OALBUFCTOR, A_TRACKCTOR,
    A_STAT, A_KEY, A_LOG10, A_POWF, A_SILENT, A_OALBASED2
};
struct SinkDef {
    const char* name;
    const char* alt;   // alias rev, nullptr bila sama
    const char* x;     // kode arg x: p i u l s
    const char* f;     // kode arg s-reg: f
    int ret;           // 0 void 1 int 2 ptr 3 float
    int action;
    long long defInt;
    int defPtr;        // obj idx, -1 null, -3 this
    int require;       // 0 kedua DSO, 1 orig saja, 2 rev saja, 3 longgar
};
const SinkDef kSinks[] = {
    {"_Z14OS_ThreadSleepi", nullptr, "i", "", 0, A_NONE, 0, -1, 0},
    {"_Z16OS_SemaphoreWaitPv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_Z16OS_SemaphorePostPv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_Z14OS_MutexObtainPv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_Z15OS_MutexReleasePv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_Z14OS_MutexCreatePKc", nullptr, "s", "", 2, A_NONE, 0, 4, 0},
    {"_Z18OS_SemaphoreCreatev", nullptr, "", "", 2, A_NONE, 0, 4, 0},
    {"_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority", nullptr, "ppusii", "", 2, A_NONE, 0, 5, 0},
    {"_ZN8LoadTask4LoadEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8LoadTask12TryLoadSoundEiR9SoundData", nullptr, "pip", "", 1, A_TRYLOAD, 0, -1, 0},
    {"memmove", nullptr, "ppu", "", 2, A_MEMMOVE, 0, -1, 3},
    {"memcpy", nullptr, "ppu", "", 2, A_MEMCPY, 0, -1, 3},
    {"memset", nullptr, "piu", "", 2, A_MEMSET, 0, -1, 3},
    {"malloc", nullptr, "u", "", 2, A_MALLOC, 0, -1, 0},
    {"free", nullptr, "p", "", 0, A_FREE, 0, -1, 0},
    {"_Znwm", nullptr, "u", "", 2, A_MALLOC, 0, -1, 0},
    {"_ZdlPv", nullptr, "p", "", 0, A_FREE, 0, -1, 0},
    {"_ZdaPv", nullptr, "p", "", 0, A_FREE, 0, -1, 0},
    {"_ZN13CAEBankLoader10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 0},
    {"strcat", nullptr, "ss", "", 2, A_STRCAT, 0, -1, 0},
    {"strlen", nullptr, "s", "", 1, A_STRLEN, 0, -1, 0},
    {"snprintf", nullptr, "pusii", "", 1, A_SNPRINTF, 0, -1, 0},
    {"_Z14ZIP_FileCreatePKc", nullptr, "s", "", 2, A_NONE, 0, 2, 0},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr, "ss", "", 1, A_NONE, 12345, -1, 0},
    {"_ZN8CFileMgr4SeekEyii", nullptr, "lii", "", 1, A_NONE, 0, -1, 0},
    {"_Z11OS_FileReadPvS_i", nullptr, "ppi", "", 1, A_FILEREAD, 0, -1, 0},
    {"_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType", nullptr, "ipsi", "", 1, A_FILEOPEN, 0, -1, 0},
    {"_Z12OS_FileClosePv", nullptr, "p", "", 1, A_NONE, 0, -1, 0},
    {"_ZN7ZIPFile12ReadExistingEPviS0_j", nullptr, "ppipu", "", 0, A_READ, 0, -1, 0},
    {"_ZN13CAEMP3Decoder16DecodeEntireFileEPhjPjS1_S1_S1_", nullptr, "pupppp", "", 2, A_DECODE, 0, -1, 0},
    {"_ZN9OALBufferC1EPvjjj", nullptr, "ppuuu", "", 2, A_OALBUFCTOR, 0, -3, 0},
    {"_ZN9OALBufferC1EPvjS0_jjj", nullptr, "ppupuuu", "", 2, A_OALBUFCTOR, 0, -3, 0},
    {"alGenBuffers", nullptr, "ip", "", 0, A_ALGEN, 0, -1, 0},
    {"alGenSources", nullptr, "ip", "", 0, A_ALGEN, 0, -1, 0},
    {"alBufferData", nullptr, "uipuu", "", 0, A_ALBUFFERDATA, 0, -1, 0},
    {"alDeleteBuffers", nullptr, "ip", "", 0, A_ALDEL, 0, -1, 0},
    {"alGetSourcei", "_Z12alGetSourceijiPi", "uip", "", 0, A_ALGETSRC, 0, -1, 0},
    {"alSourceUnqueueBuffers", "_Z22alSourceUnqueueBuffersjiPj", "uip", "", 0, A_ALUNQUEUE, 0, -1, 0},
    {"alSourceQueueBuffers", "_Z20alSourceQueueBuffersjiPKj", "uip", "", 0, A_ALQUEUE, 0, -1, 0},
    {"alSourcei", nullptr, "uii", "", 0, A_NONE, 0, -1, 0},
    {"alSourceStop", nullptr, "u", "", 0, A_NONE, 0, -1, 0},
    {"_ZN7OALBase7ReleaseEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN7OALBaseD2Ev", nullptr, "p", "", 0, A_OALBASED2, 0, -1, 2},
    {"alcOpenDevice", nullptr, "s", "", 2, A_NONE, 0, 2, 0},
    {"alcCreateContext", nullptr, "pp", "", 2, A_ALCCREATE, 0, 3, 0},
    {"alcMakeContextCurrent", nullptr, "p", "", 1, A_NONE, 1, -1, 0},
    {"alcDestroyContext", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"alcCloseDevice", nullptr, "p", "", 1, A_NONE, 1, -1, 0},
    {"alListenerf", nullptr, "i", "f", 0, A_NONE, 0, -1, 0},
    {"alListener3f", nullptr, "i", "fff", 0, A_NONE, 0, -1, 0},
    {"alListenerfv", nullptr, "ip", "", 0, A_LISTENERFV, 0, -1, 0},
    {"alDistanceModel", nullptr, "i", "", 0, A_NONE, 0, -1, 0},
    {"_ZN15CAEStreamThread4StopEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN19CAESmoothFadeThread4StopEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN15CAEStreamThread11WaitForExitEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN19CAESmoothFadeThread11WaitForExitEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN17CAEMP3TrackLoaderD1Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN17CAEMP3TrackLoaderC1Ev", nullptr, "p", "", 2, A_TRACKCTOR, 0, -3, 0},
    {"_ZN17CAEMP3TrackLoader10InitialiseEv", nullptr, "p", "", 1, A_NONE, 1, -1, 0},
    {"powf", nullptr, "", "ff", 3, A_POWF, 0, -1, 0},
    {"_ZN15CAEAudioUtility10AudioLog10Ef", nullptr, "", "f", 3, A_LOG10, 0, -1, 0},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr, "ii", "", 1, A_NONE, 0, -1, 0},
    {"_ZN15CAEAudioChannel9SetVolumeEf", nullptr, "p", "f", 0, A_NONE, 0, -1, 0},
    {"_ZN15CAEAudioChannel20SetOriginalFrequencyEj", nullptr, "pu", "", 0, A_NONE, 0, -1, 0},
    {"_ZN15CAEAudioChannel15IsBufferPlayingEv", nullptr, "p", "", 1, A_NONE, 1, -1, 0},
    {"_ZN15CAEAudioChannel12SetFrequencyEj", nullptr, "pu", "", 0, A_NONE, 0, -1, 0},
    {"_ZN16CAEMP3BankLoader14GetSoundBufferEtsPt", nullptr, "puip", "", 2, A_GETSOUNDBUF, 0, 6, 0},
    {"_ZN16CAEMP3BankLoader13GetLoopOffsetEts", nullptr, "pui", "", 1, A_NONE, 0, -1, 0},
    {"_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", nullptr, "ppuiiu", "", 1, A_NONE, 1, -1, 0},
    {"_ZN15CAEStreamThread16GetActiveTrackIDEv", nullptr, "p", "", 1, A_NONE, 0, -1, 0},
    {"_ZN19CAEStreamingChannel16GetActiveTrackIDEv", nullptr, "p", "", 1, A_NONE, 0, -1, 0},
    {"_ZN19CAEStreamingChannel17GetPlayingTrackIDEv", nullptr, "p", "", 1, A_NONE, 0, -1, 0},
    {"_ZN15CAEStreamThread16GetTrackPlayTimeEv", nullptr, "p", "", 1, A_NONE, 0, -1, 0},
    {"_ZNK12CTaskManager16GetTaskSecondaryEi", nullptr, "pi", "", 2, A_NONE, 0, 5, 0},
    {"_ZN18CTaskComplexFacial7StopAllEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN18CTaskComplexFacial10SetRequestEiiii", nullptr, "piiii", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESound18StopSoundAndForgetEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESound9StopSoundEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESound11SetPositionE7CVector", nullptr, "p", "fff", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESound24SetIndividualEnvironmentEtt", nullptr, "puu", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESoundD1Ev", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs", nullptr, "piipuui", "ffffffff", 0, A_SOUNDINIT, 0, -1, 0},
    {"_ZN7CMatrixD1Ev", nullptr, "p", "", 0, A_SILENT, 0, -1, 1},
    {"_ZN16CAEAudioHardware9LoadSoundEtts", nullptr, "puui", "", 0, A_NONE, 0, -1, 0},
    {"_ZN16CAEAudioHardware13IsSoundLoadedEtts", nullptr, "puui", "", 1, A_NONE, 1, -1, 0},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr, "pui", "", 1, A_NONE, 1, -1, 0},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr, "pui", "", 0, A_NONE, 0, -1, 0},
    {"_Z13FindPlayerPedi", nullptr, "i", "", 2, A_NONE, 0, 0, 0},
    {"_ZN10CGameLogic22FindCityClosestToPointE7CVector", nullptr, "", "fff", 1, A_NONE, 1, -1, 0},
    {"_ZN7CKeyGen15GetUppercaseKeyEPKc", nullptr, "s", "", 1, A_KEY, 0, -1, 0},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr, "pp", "", 2, A_REQNEWSOUND, 0, 6, 0},
    {"_ZN15CAESoundManager22CancelSoundsInBankSlotEsh", nullptr, "piu", "", 0, A_NONE, 0, -1, 0},
    {"_ZN6CStats12GetStatValueEt", nullptr, "u", "", 3, A_STAT, 0, -1, 0},
    {"_ZN12CAudioEngine24ReportFrontendAudioEventEiff", nullptr, "pi", "ff", 0, A_NONE, 0, -1, 0},
    {"_ZN19CAESmoothFadeThread10CancelFadeEP9OALSource", nullptr, "pp", "", 0, A_NONE, 0, -1, 0},
    {"_ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb", nullptr, "ppii", "f", 1, A_NONE, 1, -1, 0},
    {"_ZN9OALSource14UnqueueBuffersEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN9OALSource9SetVolumeEf", nullptr, "p", "f", 0, A_NONE, 0, -1, 0},
    {"_ZN9OALSource4PlayEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN9OALSource5PauseEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_ZN9OALSource12ObtainSourceEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
    {"_Z14IsRemovedTracki", nullptr, "i", "", 1, A_NONE, 0, -1, 0},
    {"_ZN22CAETwinLoopSoundEntity18StopSoundAndForgetEv", nullptr, "p", "", 0, A_NONE, 0, -1, 0},
};
constexpr int kNumSinks = (int)(sizeof(kSinks) / sizeof(kSinks[0]));
int sinkIndex(const char* name) {
    for (int i = 0; i < kNumSinks; ++i)
        if (nameEq(kSinks[i].name, name)) return i;
    return -1;
}
int g_sinkCount[kNumSinks] = {};
void* g_realSink[kNumSinks][2] = {};

// ------------------------------------------------------------ preset
struct Patch {
    int base;      // -1 this, 0..kNumObj-1 obj, 100+global
    uint32_t off;
    int kind;      // 0 u8 1 i16 2 u16 3 i32 4 u32 5 i64 6 f32 7 ptr
    long long val;
    int ptrBase;
    int32_t ptrOff;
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
    bool virtOutVec = false;
    float virtVec[3] = {1.5f, -2.5f, 3.5f};
    std::vector<int> processedSeq;
    std::vector<uint32_t> unqueueSeq;
    std::vector<int> fileReadInts;
    std::vector<std::vector<unsigned char>> fileReadBytes;
    std::vector<unsigned char> readBytes;
    uint32_t decodeSize = 0x400, decodeChannels = 1;
    uint32_t decodeFreq = 22050, decodeLength = 500;
    uint16_t soundFreq = 22050;
    uint32_t tryFreq = 22050, tryChannels = 1, tryLength = 500;
    int32_t tryInfo[4] = {0, -1, 22050, 0};
    int alIdBase = 1000;
    std::string mutateSink;
    int mutateCount = 1;
    bool mutateReenter = false;
    bool mutated = false;
    std::vector<Patch> mutatePatches;
    void* argPtr[4] = {nullptr, nullptr, nullptr, nullptr};
    long long argI[8] = {};
    float argF[4] = {};
};
Preset g_pre;

unsigned char* basePtr(int base) {
    if (base == -1) return g_this[g_side];
    if (base >= 100) return (unsigned char*)g_globals[base - 100].storage[g_side];
    return g_obj[g_side][base];
}
void applyPatch(const Patch& p) {
    unsigned char* q = basePtr(p.base) + p.off;
    switch (p.kind) {
    case 0: *q = (unsigned char)p.val; break;
    case 1: { int16_t v = (int16_t)p.val; std::memcpy(q, &v, 2); } break;
    case 2: { uint16_t v = (uint16_t)p.val; std::memcpy(q, &v, 2); } break;
    case 3: { int32_t v = (int32_t)p.val; std::memcpy(q, &v, 4); } break;
    case 4: { uint32_t v = (uint32_t)p.val; std::memcpy(q, &v, 4); } break;
    case 5: { int64_t v = (int64_t)p.val; std::memcpy(q, &v, 8); } break;
    case 6: { float v; uint32_t b = (uint32_t)p.val;
              std::memcpy(&v, &b, 4); std::memcpy(q, &v, 4); } break;
    case 7: { void* v = p.ptrBase == -2 ? nullptr
                        : (void*)(basePtr(p.ptrBase) + p.ptrOff);
              std::memcpy(q, &v, 8); } break;
    }
}
uint32_t fbits(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
void setV(int base, uint32_t off, int kind, long long v) {
    applyPatch({base, off, kind, v, -2, 0});
}
void setF(int base, uint32_t off, float v) {
    applyPatch({base, off, 6, (long long)fbits(v), -2, 0});
}
void setP(int base, uint32_t off, int ptrBase, int32_t ptrOff = 0) {
    applyPatch({base, off, 7, 0, ptrBase, ptrOff});
}
int GB(const char* key) { return 100 + globalIndex(key); }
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
// vtable palsu: 64 slot stub virtual (diisi di bawah).
void* g_fakeVtable[64] = {};
void setVtable(int base, uint32_t off = 0) {
    void* v = (void*)g_fakeVtable;
    std::memcpy(basePtr(base) + off, &v, 8);
}
void R(const char* sink, std::initializer_list<long long> v) {
    g_pre.retSeq[sinkIndex(sink)] = v;
}
void P(const char* sink, std::initializer_list<int> v) {
    g_pre.ptrSeq[sinkIndex(sink)] = v;
}
void argObj(int i, int obj, int32_t off = 0) {
    g_pre.argPtr[i] = g_obj[g_side][obj] + off;
}
void argThis(int i, int32_t off = 0) {
    g_pre.argPtr[i] = g_this[g_side] + off;
}
void mutateAt(const char* sink, std::initializer_list<Patch> patches,
              int count = 1) {
    g_pre.mutateSink = sink;
    g_pre.mutateCount = count;
    g_pre.mutatePatches = patches;
}
void reenterAt(const char* sink, int count = 1) {
    g_pre.mutateSink = sink;
    g_pre.mutateCount = count;
    g_pre.mutateReenter = true;
}
Patch MP(int base, uint32_t off, int kind, long long v) {
    return {base, off, kind, v, -2, 0};
}
Patch MPP(int base, uint32_t off, int ptrBase, int32_t ptrOff = 0) {
    return {base, off, 7, 0, ptrBase, ptrOff};
}

// ------------------------------------------------------------ tag/hash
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
        const unsigned char* b =
            (const unsigned char*)g_globals[i].storage[g_side];
        if (b && inRange(p, b, kGlobals[i].size, off))
            return std::string("GLOBAL:") + kGlobals[i].key + "+" +
                   num((long long)off);
    }
    if (p == (const unsigned char*)g_fakeVtable) return "VT";
    for (int side = 0; side < 2; ++side)
        if (g_base[side] &&
            (uintptr_t)p >= g_base[side] &&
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
                i += 8;
                continue;
            }
        }
        h ^= p[i]; h *= 1099511628211ull; ++i;
    }
    return h;
}
size_t g_thisHashSize = 0x400;
bool g_thisHashTail = false;
std::string snap() {
    // batch37: hash per region (this/obj/glob/alloc) agar
    // diff state terlokalisasi dari firstFail, bukan satu
    // hash gabungan (oal_buffer ctor/dtor @0).
    const uint64_t seed = 1469598103934665603ull;
    uint64_t ht = seed, ho = seed, hg = seed, ha = seed;
    if (g_thisHashTail) {
        ht = hashRegion(g_this[g_side], 0x100, ht);
        ht = hashRegion(g_this[g_side] + 0x24000, 0x90, ht);
    } else {
        ht = hashRegion(g_this[g_side], g_thisHashSize, ht);
    }
    for (int i = 0; i < kNumObj; ++i)
        ho = hashRegion(g_obj[g_side][i], kObjSize, ho);
    for (int i = 0; i < kNumGlobals; ++i) {
        if (!g_globals[i].active) continue;
        hg = hashRegion((const unsigned char*)g_globals[i].storage[g_side],
                        kGlobals[i].size, hg);
    }
    for (auto& a : g_allocs)
        ha = hashRegion(g_arena[g_side] + a.off, a.size, ha);
    return hex64(ht) + "/" + hex64(ho) + "/" + hex64(hg) +
           "/" + hex64(ha);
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
    return g_obj[g_side][code];
}
long long nextRet(int id, long long def) {
    auto it = g_pre.retSeq.find(id);
    if (it == g_pre.retSeq.end() || it->second.empty()) return def;
    int idx = g_sinkCount[id] - 1;
    if (idx >= (int)it->second.size()) idx = (int)it->second.size() - 1;
    return it->second[idx];
}
void* nextPtr(int id, int def, void* fallbackThis) {
    auto it = g_pre.ptrSeq.find(id);
    if (it == g_pre.ptrSeq.end() || it->second.empty())
        return ptrFromCode(def, fallbackThis);
    int idx = g_sinkCount[id] - 1;
    if (idx >= (int)it->second.size()) idx = (int)it->second.size() - 1;
    return ptrFromCode(it->second[idx], fallbackThis);
}
bool recActive() { return g_inClaim && !g_inRecorder; }
void invokeClaim(); // di bawah
void maybeMutate(const std::string& sinkName, int count) {
    if (g_pre.mutated || g_pre.mutateSink != sinkName ||
        count != g_pre.mutateCount)
        return;
    g_pre.mutated = true;
    bool saved = g_inRecorder;
    g_inRecorder = true;
    out(std::string(g_pre.mutateReenter ? "reentransi(" : "mutasi(") +
        sinkName + ")");
    g_inRecorder = saved;
    for (auto& p : g_pre.mutatePatches) applyPatch(p);
    if (g_pre.mutateReenter && g_depth == 0) {
        ++g_depth;
        invokeClaim();
        --g_depth;
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = saved;
    }
}

// ------------------------------------------------------------ perekam sink
using XFn = void* (*)(void*, void*, void*, void*, void*, void*, void*,
                      void*, float, float, float, float, float, float,
                      float, float);
using FFn = float (*)(void*, void*, void*, void*, void*, void*, void*,
                      void*, float, float, float, float, float, float,
                      float, float);
struct Args {
    void* x[8];
    float f[8];
};
std::string logArgs(const SinkDef& sd, const Args& a) {
    std::string s;
    int xi = 0;
    for (const char* c = sd.x; *c; ++c, ++xi) {
        if (!s.empty()) s += ",";
        void* v = a.x[xi];
        long long iv = (long long)(intptr_t)v;
        switch (*c) {
        case 'p':
            // batch37: alListenerfv vec ptr -- orig salinan
            // stack (disasm 0x46CA74 x1=sp), rev static;
            // isi vec ter-log terpisah (vec=...).
            s += sd.action == A_LISTENERFV && xi == 1
                     ? std::string("VEC")
                     : ptrTag(v);
            break;
        case 's': s += strTag((const char*)v); break;
        case 'u': s += num((long long)(uint32_t)iv); break;
        case 'l': s += num(iv); break;
        default: s += num((long long)(int32_t)iv); break;
        }
    }
    int fi = 0;
    for (const char* c = sd.f; *c; ++c, ++fi) {
        if (!s.empty()) s += ",";
        s += "f" + hex32(fbits(a.f[fi]));
    }
    return s;
}
// Passthrough semantik libc/allocator asli di luar claim dan
// di dalam perekam (batch36, pola batch35 cluster A): slot
// GOT libc kedua DSO ter-patch ke stub per klaim, jadi
// panggilan adapter sendiri (string/map/log hex32, powf)
// wajib sampai ke implementasi asli (GotPatch.old, sisi rev
// didahulukan), bukan preset/defPtr/arena. Di dalam claim
// tetap log + preset/arena; free/delete klaim tetap bocor.
// snprintf lewat stub variadic khusus (vsnprintf nyata).
bool passthroughLibc(int id, const Args& a, float* floatRet,
                     void** ret) {
    const char* n = kSinks[id].name;
    void* real = g_realSink[id][1] ? g_realSink[id][1]
                                   : g_realSink[id][0];
    *ret = nullptr;
    if (nameEq(n, "malloc") || nameEq(n, "_Znwm")) {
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
    if (nameEq(n, "strlen")) {
        *ret = (void*)(uintptr_t)(real
            ? reinterpret_cast<size_t (*)(const char*)>(real)(
                  (const char*)a.x[0])
            : strLenOwn((const char*)a.x[0]));
        return true;
    }
    if (nameEq(n, "strcat")) {
        *ret = real ? reinterpret_cast<char* (*)(char*, const char*)>(
                          real)((char*)a.x[0], (const char*)a.x[1])
                    : strCatOwn((char*)a.x[0], (const char*)a.x[1]);
        return true;
    }
    if (nameEq(n, "powf")) {
        float v = real ? reinterpret_cast<float (*)(float, float)>(
                             real)(a.f[0], a.f[1])
                       : (float)std::pow((double)a.f[0],
                                         (double)a.f[1]);
        if (floatRet) *floatRet = v;
        return true;
    }
    return false;
}
// memcpy/memmove/memset selalu nyata, tetapi TIDAK boleh lewat
// PLT: slot GOT ketiganya ter-patch ke stub sink, dan compiler
// mengoptimalkan sinkStub<10/11/12> menjadi satu tail-branch ke
// memcpy/memmove/memset@plt (TERAMATI disasm libdtrev build
// rerun 2026-12-21) -- PLT memuat slot GOT yang kini menunjuk
// stub itu sendiri, jadi panggilan adapter pertama sesudah
// patch (memmove vector saat setup, memcpy snap/Sides)
// berputar PLT<->stub tanpa tumbuh stack =
// timeout 10 dtk di SEMUA case batch_audio, bukan crash.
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
            uint32_t* p = (uint32_t*)g_globals[gi].storage[g_side];
            *p = *p - 1;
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
    case A_FREE:
        break;
    case A_STRLEN:
        retInt = (long long)strLenOwn((const char*)a.x[0]);
        break;
    case A_STRCAT:
        retPtr = strCatOwn((char*)a.x[0], (const char*)a.x[1]);
        extra = ",hasil=" + strTag((const char*)a.x[0]);
        break;
    case A_SNPRINTF: {
        int n = std::snprintf((char*)a.x[0], (size_t)(uintptr_t)a.x[1],
                              (const char*)a.x[2],
                              (int)(intptr_t)a.x[3],
                              (int)(intptr_t)a.x[4]);
        retInt = n;
        extra = ",hasil=" + strTag((const char*)a.x[0]);
        break;
    }
    case A_ALGEN: {
        int n = (int)(intptr_t)a.x[0];
        uint32_t* outIds = (uint32_t*)a.x[1];
        for (int i = 0; i < n; ++i)
            outIds[i] = (uint32_t)(g_pre.alIdBase + (count - 1) * 10 + i);
        extra = ",id0=" + num(outIds[0]);
        break;
    }
    case A_ALGETSRC: {
        int v = 0;
        if (!g_pre.processedSeq.empty()) {
            int idx = count - 1;
            if (idx >= (int)g_pre.processedSeq.size())
                idx = (int)g_pre.processedSeq.size() - 1;
            v = g_pre.processedSeq[idx];
        }
        *(int32_t*)a.x[2] = v;
        extra = ",processed=" + num(v);
        break;
    }
    case A_ALUNQUEUE: {
        uint32_t v = 0;
        if (!g_pre.unqueueSeq.empty()) {
            int idx = count - 1;
            if (idx >= (int)g_pre.unqueueSeq.size())
                idx = (int)g_pre.unqueueSeq.size() - 1;
            v = g_pre.unqueueSeq[idx];
        }
        *(uint32_t*)a.x[2] = v;
        extra = ",bufferId=" + num(v);
        break;
    }
    case A_ALQUEUE:
    case A_ALDEL:
        extra = ",bufferId=" + num((long long)*(uint32_t*)a.x[1]);
        break;
    case A_ALBUFFERDATA: {
        uint32_t size = (uint32_t)(uintptr_t)a.x[3];
        if (a.x[2] && size <= 8192) {
            uint64_t h = fnv((const unsigned char*)a.x[2], size,
                             1469598103934665603ull);
            extra = ",dataHash=" + hex64(h);
        }
        break;
    }
    case A_LISTENERFV: {
        const float* v = (const float*)a.x[1];
        extra = ",vec=";
        for (int i = 0; i < 6; ++i)
            extra += (i ? "/" : "") + hex32(fbits(v[i]));
        break;
    }
    case A_ALCCREATE: {
        const int32_t* v = (const int32_t*)a.x[1];
        extra = ",attribs=" + num(v[0]) + "/" + num(v[1]) + "/" + num(v[2]);
        retPtr = nextPtr(id, sd.defPtr, a.x[0]);
        break;
    }
    case A_FILEREAD: {
        int32_t size = (int32_t)(intptr_t)a.x[2];
        unsigned char* buf = (unsigned char*)a.x[1];
        if (!g_pre.fileReadBytes.empty()) {
            auto& bytes = g_pre.fileReadBytes[0];
            size_t n = bytes.size() < (size_t)size ? bytes.size() : (size_t)size;
            std::memcpy(buf, bytes.data(), n);
            g_pre.fileReadBytes.erase(g_pre.fileReadBytes.begin());
        } else if (!g_pre.fileReadInts.empty()) {
            int32_t v = g_pre.fileReadInts[0];
            g_pre.fileReadInts.erase(g_pre.fileReadInts.begin());
            std::memcpy(buf, &v, size < 4 ? (size_t)size : 4);
            extra = ",nilai=" + num(v);
        } else {
            fillPattern(buf, (size_t)size, 120 + count);
        }
        retInt = nextRet(id, size);
        break;
    }
    case A_FILEOPEN: {
        void* handle = nextPtr(id, 4, a.x[0]);
        *(void**)a.x[1] = handle;
        retInt = nextRet(id, 0);
        extra = ",handle=" + ptrTag(handle);
        break;
    }
    case A_DECODE: {
        *(uint32_t*)a.x[2] = g_pre.decodeSize;
        *(uint32_t*)a.x[3] = g_pre.decodeChannels;
        *(uint32_t*)a.x[4] = g_pre.decodeFreq;
        *(uint32_t*)a.x[5] = g_pre.decodeLength;
        retPtr = arenaAlloc(g_pre.decodeSize);
        if (retPtr) {
            int16_t* pcm = (int16_t*)retPtr;
            for (uint32_t i = 0; i < g_pre.decodeSize / 2; ++i)
                pcm[i] = (int16_t)((i % 2) ? -10000 : 10000);
        }
        extra = ",decodedSize=" + num(g_pre.decodeSize);
        break;
    }
    case A_READ: {
        uint32_t size = (uint32_t)(uintptr_t)a.x[4];
        unsigned char* buf = (unsigned char*)a.x[3];
        if (!g_pre.readBytes.empty()) {
            size_t n = g_pre.readBytes.size() < size
                           ? g_pre.readBytes.size() : size;
            std::memcpy(buf, g_pre.readBytes.data(), n);
            if (n < size) fillPattern(buf + n, size - n, 130 + count);
        } else {
            fillPattern(buf, size, 130 + count);
        }
        break;
    }
    case A_GETSOUNDBUF:
        *(uint16_t*)a.x[3] = g_pre.soundFreq;
        retPtr = nextPtr(id, sd.defPtr, a.x[0]);
        break;
    case A_TRYLOAD: {
        unsigned char* o = (unsigned char*)a.x[2];
        void* buffer = nextPtr(id, -1, a.x[0]);
        std::memcpy(o, &buffer, 8);
        std::memcpy(o + 8, &g_pre.tryFreq, 4);
        std::memcpy(o + 12, &g_pre.tryChannels, 4);
        std::memcpy(o + 16, &g_pre.tryLength, 4);
        std::memcpy(o + 20, g_pre.tryInfo, 12);
        retInt = nextRet(id, 0);
        extra = ",buffer=" + ptrTag(buffer);
        break;
    }
    case A_REQNEWSOUND: {
        uint64_t h = hashRegion((const unsigned char*)a.x[1], 0x80,
                                1469598103934665603ull);
        extra = ",scratchHash=" + hex64(h);
        retPtr = nextPtr(id, sd.defPtr, a.x[0]);
        break;
    }
    case A_SOUNDINIT:
        std::memset(a.x[0], 0, 0x80);
        break;
    case A_OALBUFCTOR:
        std::memset(a.x[0], 0, 0x18);
        retPtr = a.x[0];
        break;
    case A_TRACKCTOR:
        std::memset(a.x[0], 0, 0x38);
        retPtr = a.x[0];
        break;
    case A_STAT: {
        int stat = (int)(uint32_t)(uintptr_t)a.x[0];
        auto it = g_pre.statMap.find(stat);
        retFloat = it == g_pre.statMap.end() ? g_pre.statDefault : it->second;
        extra = ",stat=" + num(stat);
        break;
    }
    case A_KEY: {
        if (g_pre.retSeq.count(id)) {
            retInt = nextRet(id, 0);
        } else {
            const char* s = (const char*)a.x[0];
            uint32_t h = 2166136261u;
            for (int i = 0; s && s[i]; ++i) {
                h ^= (unsigned char)s[i]; h *= 16777619u;
            }
            retInt = (long long)h;
        }
        break;
    }
    case A_LOG10:
        retFloat = std::log10(a.f[0]);
        break;
    case A_POWF:
        retFloat = std::pow(a.f[0], a.f[1]);
        break;
    default:
        if (sd.ret == 2) retPtr = nextPtr(id, sd.defPtr, a.x[0]);
        else if (sd.ret == 1) retInt = nextRet(id, sd.defInt);
        break;
    }
    if (sd.ret == 1 && sd.action != A_TRYLOAD &&
        sd.action != A_FILEREAD && sd.action != A_FILEOPEN &&
        sd.action != A_STRLEN && sd.action != A_SNPRINTF &&
        sd.action != A_KEY)
        retInt = nextRet(id, sd.defInt);
    std::string retStr = sd.ret == 2 ? ptrTag(retPtr)
                         : sd.ret == 3 ? "f" + hex32(fbits(retFloat))
                         : sd.ret == 1 ? num(retInt) : "void";
    out(std::string(sd.name) + "[sink](" + logArgs(sd, a) + extra +
        ",ret=" + retStr + ",state=" + snap() + ")");
    maybeMutate(sd.name, count);
    if (floatRet) *floatRet = retFloat;
    if (sd.ret == 2) return retPtr;
    return (void*)(intptr_t)retInt;
}
template <int ID>
void* sinkStub(void* x0, void* x1, void* x2, void* x3, void* x4,
               void* x5, void* x6, void* x7, float f0, float f1,
               float f2, float f3, float f4, float f5, float f6,
               float f7) {
    Args a{{x0, x1, x2, x3, x4, x5, x6, x7},
           {f0, f1, f2, f3, f4, f5, f6, f7}};
    return sinkCore(ID, a, nullptr);
}
template <int ID>
float sinkStubF(void* x0, void* x1, void* x2, void* x3, void* x4,
                void* x5, void* x6, void* x7, float f0, float f1,
                float f2, float f3, float f4, float f5, float f6,
                float f7) {
    Args a{{x0, x1, x2, x3, x4, x5, x6, x7},
           {f0, f1, f2, f3, f4, f5, f6, f7}};
    float r = 0.0f;
    sinkCore(ID, a, &r);
    return r;
}

// Stub variadic snprintf: vsnprintf nyata selalu (adapter
// hex32/strTag di luar claim tidak boleh kena preset),
// log+mutasi hanya di dalam claim. Format log sama pola
// sink lain agar want/absent "snprintf" tetap berlaku.
int snprintfStub(char* dst, size_t cap, const char* fmt, ...) {
    int id = sinkIndex("snprintf");
    va_list ap; va_start(ap, fmt);
    int n = std::vsnprintf(dst, cap, fmt, ap);
    va_end(ap);
    if (!recActive()) return n;
    RecGuard recGuard;
    ++g_sinkCount[id]; int count = g_sinkCount[id];
    out(std::string("snprintf[sink](fmt=") + strTag(fmt) +
        ",hasil=" + strTag(dst) + ",ret=" + num(n) +
        ",state=" + snap() + ")");
    maybeMutate("snprintf", count);
    return n;
}
void* sinkRecorderPtr(int id) {
    // Tabel stub per id: diisi makro di bawah.
    extern void* kSinkStubs[];
    if (nameEq(kSinks[id].name, "snprintf"))
        return (void*)&snprintfStub;
    return kSinkStubs[id];
}
#define SINK_STUB(n) \
    (void*)(kSinks[n].ret == 3 ? (void*)&sinkStubF<n> : (void*)&sinkStub<n>)
void* kSinkStubs[] = {
    SINK_STUB(0), SINK_STUB(1), SINK_STUB(2), SINK_STUB(3),
    SINK_STUB(4), SINK_STUB(5), SINK_STUB(6), SINK_STUB(7),
    SINK_STUB(8), SINK_STUB(9), SINK_STUB(10), SINK_STUB(11),
    SINK_STUB(12), SINK_STUB(13), SINK_STUB(14), SINK_STUB(15),
    SINK_STUB(16), SINK_STUB(17), SINK_STUB(18), SINK_STUB(19),
    SINK_STUB(20), SINK_STUB(21), SINK_STUB(22), SINK_STUB(23),
    SINK_STUB(24), SINK_STUB(25), SINK_STUB(26), SINK_STUB(27),
    SINK_STUB(28), SINK_STUB(29), SINK_STUB(30), SINK_STUB(31),
    SINK_STUB(32), SINK_STUB(33), SINK_STUB(34), SINK_STUB(35),
    SINK_STUB(36), SINK_STUB(37), SINK_STUB(38), SINK_STUB(39),
    SINK_STUB(40), SINK_STUB(41), SINK_STUB(42), SINK_STUB(43),
    SINK_STUB(44), SINK_STUB(45), SINK_STUB(46), SINK_STUB(47),
    SINK_STUB(48), SINK_STUB(49), SINK_STUB(50), SINK_STUB(51),
    SINK_STUB(52), SINK_STUB(53), SINK_STUB(54), SINK_STUB(55),
    SINK_STUB(56), SINK_STUB(57), SINK_STUB(58), SINK_STUB(59),
    SINK_STUB(60), SINK_STUB(61), SINK_STUB(62), SINK_STUB(63),
    SINK_STUB(64), SINK_STUB(65), SINK_STUB(66), SINK_STUB(67),
    SINK_STUB(68), SINK_STUB(69), SINK_STUB(70), SINK_STUB(71),
    SINK_STUB(72), SINK_STUB(73), SINK_STUB(74), SINK_STUB(75),
    SINK_STUB(76), SINK_STUB(77), SINK_STUB(78), SINK_STUB(79),
    SINK_STUB(80), SINK_STUB(81), SINK_STUB(82), SINK_STUB(83),
    SINK_STUB(84), SINK_STUB(85), SINK_STUB(86), SINK_STUB(87),
    SINK_STUB(88), SINK_STUB(89), SINK_STUB(90), SINK_STUB(91),
    SINK_STUB(92), SINK_STUB(93), SINK_STUB(94), SINK_STUB(95),
    SINK_STUB(96), SINK_STUB(97), SINK_STUB(98), SINK_STUB(99),
    SINK_STUB(100), SINK_STUB(101), SINK_STUB(102),
};
#undef SINK_STUB

// ------------------------------------------------------------ virtual
void* virtCore(int slot, const Args& a) {
    if (!recActive()) return nullptr;
    RecGuard recGuard;
    ++g_pre.virtCount;
    int count = g_pre.virtCount;
    long long retInt = 0;
    void* retPtr = nullptr;
    bool ptrRet = (slot == 9);
    if (!g_pre.virtRet.empty()) {
        int idx = count - 1;
        if (idx >= (int)g_pre.virtRet.size())
            idx = (int)g_pre.virtRet.size() - 1;
        retInt = g_pre.virtRet[idx];
    }
    if (!g_pre.virtPtr.empty()) {
        int idx = count - 1;
        if (idx >= (int)g_pre.virtPtr.size())
            idx = (int)g_pre.virtPtr.size() - 1;
        retPtr = ptrFromCode(g_pre.virtPtr[idx], a.x[0]);
    }
    if (slot == 26 && g_pre.virtOutVec && a.x[2])
        std::memcpy(a.x[2], g_pre.virtVec, 12);
    std::string args = ptrTag(a.x[0]);
    if (slot == 0) args += "," + strTag((const char*)a.x[1]);
    else if (slot == 6)
        args += "," + num((long long)(int32_t)(intptr_t)a.x[1]) + "," +
                num((long long)(int32_t)(intptr_t)a.x[2]) + ",f" +
                hex32(fbits(a.f[0]));
    else if (slot == 26)
        args += "," + num((long long)(int32_t)(intptr_t)a.x[1]) + "," +
                ptrTag(a.x[2]);
    out("VIRT" + num(slot) + "[sink](" + args + ",ret=" +
        (ptrRet ? ptrTag(retPtr) : num(retInt)) + ",state=" + snap() + ")");
    maybeMutate("VIRT" + num(slot), count);
    return ptrRet ? retPtr : (void*)(intptr_t)retInt;
}
template <int SLOT>
void* virtStub(void* x0, void* x1, void* x2, void* x3, void* x4,
               void* x5, void* x6, void* x7, float f0, float f1,
               float f2, float f3, float f4, float f5, float f6,
               float f7) {
    Args a{{x0, x1, x2, x3, x4, x5, x6, x7},
           {f0, f1, f2, f3, f4, f5, f6, f7}};
    return virtCore(SLOT, a);
}
void initFakeVtable() {
    if (g_fakeVtable[0]) return;
#define V(n) g_fakeVtable[n] = (void*)&virtStub<n>
    V(0); V(1); V(2); V(3); V(4); V(5); V(6); V(7);
    V(8); V(9); V(10); V(11); V(12); V(13); V(14); V(15);
    V(16); V(17); V(18); V(19); V(20); V(21); V(22); V(23);
    V(24); V(25); V(26); V(27); V(28); V(29); V(30); V(31);
    V(32); V(33); V(34); V(35); V(36); V(37); V(38); V(39);
    V(40); V(41); V(42); V(43); V(44); V(45); V(46); V(47);
    V(48); V(49); V(50); V(51); V(52); V(53); V(54); V(55);
    V(56); V(57); V(58); V(59); V(60); V(61); V(62); V(63);
#undef V
}

// ------------------------------------------------------------ klaim
struct ClaimDef {
    const char* mangled;
    uint32_t addr;
    size_t thisSize;
    int ret; // 0 void 1 int 2 ptr
    const char* sinks;   // nama sink pisah spasi
    const char* globals; // key global pisah spasi
};
const ClaimDef kClaims[] = {
    {"_Z17BankLoadingThreadPv", 0x3377D8, 0x100, 1,
     "_Z14OS_ThreadSleepi _Z16OS_SemaphoreWaitPv _Z14OS_MutexObtainPv _Z15OS_MutexReleasePv _ZN8LoadTask4LoadEv memmove malloc memcpy free",
     "kill skip loaderSem loaderMutex loaderTasks finishedTasks"},
    {"_ZN16CAEMP3BankLoader10InitialiseEv", 0x337BD0, 0x50, 1,
     // Batch41: strcat/strlen TIDAK diklaim di sini --
     // orig memanggil strcat PLT, rev meng-inline-nya
     // (path literal 10 char, TERAMATI log batch40
     // skrip2/3); efek string sama, oracle ZIP_FileCreate.
     "_ZN13CAEBankLoader10InitialiseEv _Z14ZIP_FileCreatePKc malloc memcpy free _ZdaPv memset _ZN8CFileMgr8OpenFileEPKcS1_ _Z11OS_FileReadPvS_i",
     "soundInfoFile bankInfo"},
    {"_ZN16CAEMP3BankLoader7ServiceEv", 0x337F74, 0x50, 0,
     "_Z14OS_MutexObtainPv malloc memcpy free _Z15OS_MutexReleasePv _ZdlPv",
     "loaderMutex finishedTasks trashMutex trashCan"},
    {"_ZN8LoadTask4LoadEv", 0x3388E0, 0x28, 0,
     "_ZN8LoadTask12TryLoadSoundEiR9SoundData malloc memcpy free",
     "kill"},
    {"_ZN8LoadTask12TryLoadSoundEiR9SoundData", 0x338A7C, 0x28, 1,
     "snprintf _Z12OS_FileClosePv _Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType malloc _ZN7ZIPFile12ReadExistingEPviS0_j _ZN13CAEMP3Decoder16DecodeEntireFileEPhjPjS1_S1_S1_ _ZN8CFileMgr4SeekEyii _Z11OS_FileReadPvS_i _Znwm _ZN9OALBufferC1EPvjS0_jjj _ZN9OALBufferC1EPvjjj free",
     "bankInfo lastZIP lastHandle soundInfoFile"},
    {"_Z10OALServicev", 0x339C5C, 0x40, 0,
     "_Z14OS_MutexObtainPv _Z15OS_MutexReleasePv alGetSourcei alSourceUnqueueBuffers alSourceQueueBuffers",
     "trashMutex trashCan activeSources"},
    // Batch46: ctor tidak punya return value; ret=2 lama
    // me-log x0 sampah (sama kedua sisi, tapi model
    // ret=THIS+0 mustahil). ret=0 (void) jujur ABI.
    {"_ZN9OALBufferC1EPvjjj", 0x339DE8, 0x18, 0,
     "alGenBuffers alBufferData", "livingCount"},
    {"_ZN9OALBufferC2EPvjjj", 0x339DE8, 0x18, 0,
     "alGenBuffers alBufferData", "livingCount"},
    {"_ZN9OALBufferC1EPvjS0_jjj", 0x339E88, 0x18, 0,
     "alGenBuffers alBufferData malloc memcpy free", "livingCount"},
    {"_ZN9OALBufferC2EPvjS0_jjj", 0x339E88, 0x18, 0,
     "alGenBuffers alBufferData malloc memcpy free", "livingCount"},
    {"_ZN9OALBufferD1Ev", 0x339FEC, 0x18, 0,
     "alDeleteBuffers _ZN7OALBaseD2Ev", "livingCount"},
    {"_ZN9OALBufferD2Ev", 0x339FEC, 0x18, 0,
     "alDeleteBuffers _ZN7OALBaseD2Ev", "livingCount"},
    {"_ZN9OALSource14UnqueueBuffersEv", 0x33A274, 0x40, 0,
     "alGetSourcei memmove _ZN7OALBase7ReleaseEv alSourceUnqueueBuffers", ""},
    {"_ZN9OALSource12ObtainSourceEv", 0x33A378, 0x40, 0,
     "alGenSources malloc memcpy free alSourcei", "activeSources"},
    {"_ZN16CAEAudioHardware18InitOpenALListenerEv", 0x46C9F8, 0xD98, 0,
     "alcOpenDevice alcCreateContext alcMakeContextCurrent alListenerf alListener3f alListenerfv alDistanceModel _Z14OS_MutexCreatePKc",
     "trashMutex"},
    {"_ZN16CAEAudioHardware9TerminateEv", 0x46CAD4, 0xD98, 0,
     "_ZN15CAEStreamThread4StopEv _ZN19CAESmoothFadeThread4StopEv _ZN15CAEStreamThread11WaitForExitEv _ZN19CAESmoothFadeThread11WaitForExitEv _ZN17CAEMP3TrackLoaderD1Ev _ZdlPv alcMakeContextCurrent alcDestroyContext alcCloseDevice",
     "aeFade"},
    {"_ZN16CAEAudioHardware21RescaleChannelVolumesEv", 0x46CC48, 0xD98, 0,
     "powf _ZN15CAEAudioUtility10AudioLog10Ef _ZN15CAEAudioChannel9SetVolumeEf", ""},
    {"_ZN16CAEAudioHardware9PlaySoundEstttssf", 0x46D040, 0xD98, 0,
     "_ZN16CAEMP3BankLoader14GetSoundBufferEtsPt _ZN16CAEMP3BankLoader13GetLoopOffsetEts _ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", ""},
    {"_ZN16CAEAudioHardware11GetBeatInfoEP9tBeatInfo", 0x46D400, 0xD98, 0,
     "_ZN15CAEStreamThread16GetActiveTrackIDEv memset memcpy _ZN15CAEStreamThread16GetTrackPlayTimeEv", ""},
    {"_ZN23CAEPedSpeechAudioEntity17StopCurrentSpeechEv", 0x475DC8, 0x130, 0,
     "_ZNK12CTaskManager16GetTaskSecondaryEi _ZN18CTaskComplexFacial7StopAllEv _ZN8CAESound18StopSoundAndForgetEv",
     "slots playerSpeaking timerMs"},
    {"_ZN23CAEPedSpeechAudioEntity17LoadAndPlaySpeechEj", 0x4769EC, 0x130, 0,
     "_ZN16CAEAudioHardware9LoadSoundEtts", "slots aeHW timerMs"},
    {"_ZN23CAEPedSpeechAudioEntity16UpdateParametersEP8CAESounds", 0x476F88, 0x130, 0,
     "_ZN8CAESound9StopSoundEv _ZN8CAESound11SetPositionE7CVector _ZNK12CTaskManager16GetTaskSecondaryEi _ZN18CTaskComplexFacial7StopAllEv _ZN7CMatrixD1Ev",
     "slots playerSpeaking pedConv convPed1 convSlot1 convPed2 convSlot2 playerConv playerConvPed timerMs"},
    {"_ZN23CAEPedSpeechAudioEntity7ServiceEv", 0x477198, 0x130, 0,
     "_ZN16CAEAudioHardware13IsSoundLoadedEtts", "slots aeHW timerMs forceAudible"},
    {"_ZN23CAEPedSpeechAudioEntity26IsCJDressedInForGangSpeechEv", 0x4783DC, 0x130, 1,
     "_Z13FindPlayerPedi _ZN10CGameLogic22FindCityClosestToPointE7CVector _ZN7CKeyGen15GetUppercaseKeyEPKc", "timerMs"},
    {"_ZN23CAEPedSpeechAudioEntity15PlayLoadedSoundEv", 0x478E2C, 0x130, 0,
     "_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs _ZN15CAESoundManager15RequestNewSoundEP8CAESound _ZNK12CTaskManager16GetTaskSecondaryEi _ZN18CTaskComplexFacial10SetRequestEiiii _ZN8CAESoundD1Ev",
     "aeSoundMgr slots attachedRadio playerSpeaking timerMs"},
    {"_ZN20CAERadioTrackManager27CheckForMissionStatsChangesEv", 0x47BBB0, 0x370, 0,
     "_ZN6CStats12GetStatValueEt",
     "djPending djIndex cities stat0 stat1 stat2 stat3 stat4 stat5 stat6 stat7 stat8 stat9 stat10 stat11 stat12 stat13 stat14 stat15 stat16 stat17 stat18 stat19 stat20 stat21 lastHitDays lastHitHours lastHitTimeout clockDays clockMonths clockHours daysInMonth"},
    {"_ZN20CAERadioTrackManager9StopRadioEP21tVehicleAudioSettingsh", 0x47EB78, 0x370, 0,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff _ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
     "userPause codePause timerMs clockDays clockHours timerPauseMs talkLengths audioEngine"},
    {"_ZN20CAERadioTrackManager19ChooseTalkRadioShowEv", 0x4800B4, 0x370, 1,
     "_ZN6CStats12GetStatValueEt _ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
     "radioNumTracks musicHistory"},
    {"_ZN19CAEStreamingChannel4PlayEsaf", 0x486104, 0x24090, 0,
     "_ZN15CAEAudioChannel20SetOriginalFrequencyEj _ZN19CAESmoothFadeThread10CancelFadeEP9OALSource _ZN9OALSource14UnqueueBuffersEv alSourceStop _ZN9OALSource9SetVolumeEf _ZN9OALSource4PlayEv",
     "aeFade"},
    {"_ZN19CAEStreamingChannel25SetFrequencyScalingFactorEf", 0x486798, 0x24090, 0,
     "_ZN15CAEAudioChannel15IsBufferPlayingEv _ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb _ZN9OALSource5PauseEv _ZN15CAEAudioChannel12SetFrequencyEj _ZN9OALSource9SetVolumeEf _ZN9OALSource12ObtainSourceEv alSourcei _ZN9OALSource4PlayEv",
     "aeFade wasPlaylist"},
    {"_ZN15CAEStreamThread10InitialiseEP19CAEStreamingChannel", 0x486A98, 0x58, 1,
     "_ZN19CAEStreamingChannel17GetPlayingTrackIDEv _ZN19CAEStreamingChannel16GetActiveTrackIDEv _Z18OS_SemaphoreCreatev _Z14OS_MutexCreatePKc _Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority _Znwm _ZN17CAEMP3TrackLoaderC1Ev _ZN17CAEMP3TrackLoader10InitialiseEv", ""},
    {"_ZN15CAEStreamThread5StartEv", 0x486C38, 0x58, 0,
     "_Z16OS_SemaphorePostPv", ""},
    {"_ZN15CAEStreamThread9PlayTrackEjijcbb", 0x486FE0, 0x58, 0,
     "_Z14IsRemovedTracki _Z14OS_MutexObtainPv _Z15OS_MutexReleasePv", ""},
    {"_ZN21CAEVehicleAudioEntity16UpdateParametersEP8CAESounds", 0x48887C, 0x310, 0,
     "_ZN8CAESound11SetPositionE7CVector _ZN8CAESound9StopSoundEv _ZN15CAEAudioUtility10AudioLog10Ef",
     "eventVolumes underWater"},
    {"_ZN21CAEVehicleAudioEntity15RequestBankSlotEs", 0x488C94, 0x310, 1,
     "_ZN15CAESoundManager22CancelSoundsInBankSlotEsh _ZN16CAEAudioHardware13LoadSoundBankEts",
     "dummySlots nextDummy aeSoundMgr aeHW eventVolumes underWater"},
    {"_ZN21CAEVehicleAudioEntity27JustGotOutOfVehicleAsDriverEv", 0x48AC60, 0x310, 0,
     "_ZN8CAESound24SetIndividualEnvironmentEtt _ZN8CAESound9StopSoundEv _ZN16CAEAudioHardware17IsSoundBankLoadedEts _ZN22CAETwinLoopSoundEntity18StopSoundAndForgetEv _ZN8CAESoundD1Ev",
     "timerMs eventVolumes aeHW playerDriver underWater"},
    {"_ZN21CAEVehicleAudioEntity20ProcessRainOnVehicleER14cVehicleParams", 0x48BC1C, 0x310, 0,
     "_ZN16CAEAudioHardware17IsSoundBankLoadedEts _ZN15CAEAudioUtility22GetRandomNumberInRangeEii _ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs _ZN15CAESoundManager15RequestNewSoundEP8CAESound",
     "aeHW rainVolume aeSoundMgr eventVolumes underWater"},
};
std::vector<std::string> splitWords(const char* s) {
    std::vector<std::string> r;
    std::string cur;
    for (const char* p = s;; ++p) {
        if (*p == ' ' || *p == '\0') {
            if (!cur.empty()) r.push_back(cur);
            cur.clear();
            if (!*p) break;
        } else cur += *p;
    }
    return r;
}

// ------------------------------------------------------------ GOT patch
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
            unsigned rtype = ELF64_R_TYPE(rel->r_info);
            if (rtype != R_AARCH64_JUMP_SLOT &&
                rtype != R_AARCH64_GLOB_DAT)
                continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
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

bool setupClaim(dt::Ctx& c, Sides& sides, int claimId) {
    initFakeVtable();
    std::memset(g_realSink, 0, sizeof g_realSink);
    const ClaimDef& claim = kClaims[claimId];
    g_claimId = claimId;
    g_claimFn[0] = c.origFn(claim.mangled);
    g_claimFn[1] = c.revFn(claim.mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, (std::string("batch_audio fn orig/rev ") +
                        claim.mangled).c_str());
        return false;
    }
    g_base[0] = dsoBase(g_claimFn[0]);
    g_base[1] = dsoBase(g_claimFn[1]);
    g_dsoEnd[0] = dsoEnd(g_claimFn[0]);
    g_dsoEnd[1] = dsoEnd(g_claimFn[1]);
    bool ok = g_base[0] != 0 && g_base[1] != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  g_base[0] + claim.addr;
    c.check(ok, (std::string("batch_audio orig alamat ledger ") +
                 claim.mangled).c_str());
    if (!ok) return false;
    for (int i = 0; i < kNumGlobals; ++i) {
        g_globals[i].active = false;
        // Batch41: storage SELALU valid walau tidak aktif --
        // seed bersama (speech/vehicle) menulis global di
        // luar daftar klaim; storage null/stale = crash
        // seed (Stop/Update/CJ speech, RequestBank/Rain
        // vehicle batch40). Aktif hanya mengatur seed
        // pola/snap/restore.
        g_globals[i].storage[0] =
            reinterpret_cast<void*>(g_base[0] + kGlobals[i].addr);
        std::string rn = std::string("rev_") + kGlobals[i].name;
        g_globals[i].storage[1] = c.revNamedFn(rn.c_str());
        if (!g_globals[i].storage[1])
            g_globals[i].storage[1] = g_globals[i].storage[0];
        g_globals[i].saved[0].clear();
        g_globals[i].saved[1].clear();
    }
    std::string setupDetail; // batch37: lokalisasi gerbang setup
    for (const std::string& key : splitWords(claim.globals)) {
        int gi = globalIndex(key.c_str());
        if (gi < 0) {
            ok = false;
            setupDetail += " key?:" + key;
            continue;
        }
        GlobalState& g = g_globals[gi];
        g.active = true;
        g.storage[0] = reinterpret_cast<void*>(g_base[0] + kGlobals[gi].addr);
        std::string revName = std::string("rev_") + kGlobals[gi].name;
        g.storage[1] = c.revNamedFn(revName.c_str());
        // Batch41: tanpa rev_<nama>, storage bersama orig
        // (slot plain di rev DSO menunjuk storage orig,
        // pola batch4); seed kedua sisi berurutan aman.
        bool shared = false;
        if (!g.storage[1]) {
            g.storage[1] = g.storage[0];
            shared = true;
        }
        int foundOrig = 0, foundRev = 0;
        for (void** slot : findGotSlots(g_claimFn[0], kGlobals[gi].name)) {
            ++foundOrig;
            if (*slot != g.storage[0]) {
                ok = false;
                setupDetail += " slotOrigBeda:" + key;
            }
        }
        for (const std::string& n :
             {revName, std::string(kGlobals[gi].name)}) {
            for (void** slot : findGotSlots(g_claimFn[1], n.c_str())) {
                ++foundRev;
                if (*slot != g.storage[1] &&
                    !(shared && *slot == g.storage[0])) {
                    ok = false;
                    setupDetail += " slotRevBeda:" + key;
                }
            }
        }
        if (foundOrig < 1 || foundRev < 1) {
            ok = false;
            setupDetail += " got:" + key + "=" +
                           num(foundOrig) + "/" + num(foundRev);
        }
        for (int side = 0; side < 2; ++side) {
            if (!g.storage[side] || kGlobals[gi].mode != 0) continue;
            g.saved[side].assign(
                (unsigned char*)g.storage[side],
                (unsigned char*)g.storage[side] + kGlobals[gi].size);
        }
    }
    for (int side = 0; side < 2 && ok; ++side)
        for (int i = 0; i < kNumGlobals; ++i) {
            if (!g_globals[i].active) continue;
            uintptr_t a = (uintptr_t)g_globals[i].storage[side];
            for (int j = i + 1; j < kNumGlobals; ++j) {
                if (!g_globals[j].active) continue;
                uintptr_t b = (uintptr_t)g_globals[j].storage[side];
                if (a < b + kGlobals[j].size &&
                    b < a + kGlobals[i].size)
                    ok = false;
            }
        }
    c.check(ok, (std::string("batch_audio global orig/rev + slot GOT data ") +
                 claim.mangled + setupDetail).c_str());
    if (!ok) return false;
    for (const std::string& name : splitWords(claim.sinks)) {
        int id = sinkIndex(name.c_str());
        if (id < 0) { ok = false; continue; }
        const SinkDef& sd = kSinks[id];
        int found[2] = {0, 0};
        std::vector<std::string> aliases = {sd.name};
        if (sd.alt) aliases.push_back(sd.alt);
        for (const std::string& alias : aliases) {
            for (void** slot : findGotSlots(g_claimFn[0], alias.c_str())) {
                ++found[0];
                bool dup = false;
                for (auto& p : sides.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                sides.patches.emplace_back();
                if (!sides.patches.back().apply(slot, sinkRecorderPtr(id)))
                    ok = false;
                else if (sides.patches.back().old &&
                         !g_realSink[id][0])
                    g_realSink[id][0] = sides.patches.back().old;
            }
            for (const std::string& n :
                 {alias, std::string("rev_") + alias}) {
                for (void** slot : findGotSlots(g_claimFn[1], n.c_str())) {
                    ++found[1];
                    bool dup = false;
                    for (auto& p : sides.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    sides.patches.emplace_back();
                    if (!sides.patches.back().apply(slot, sinkRecorderPtr(id)))
                        ok = false;
                    else if (sides.patches.back().old &&
                             !g_realSink[id][1])
                        g_realSink[id][1] = sides.patches.back().old;
                }
            }
        }
        bool good = sd.require == 0 ? (found[0] >= 1 && found[1] >= 1)
                    : sd.require == 1 ? found[0] >= 1
                    : sd.require == 2 ? found[1] >= 1
                                      : (found[0] + found[1] >= 1);
        c.check(good, (std::string("batch_audio slot GOT sink ") +
                       sd.name + " found=" + num(found[0]) + "/" +
                       num(found[1]) + " require=" +
                       num(sd.require))
                          .c_str());
        if (!good) ok = false;
    }
    c.check(ok, (std::string("batch_audio GOT patch ") +
                 claim.mangled).c_str());
    return ok;
}
void restoreGlobals() {
    for (int i = 0; i < kNumGlobals; ++i) {
        // Batch41: mode 1 = RO (.rodata/RELRO); memcpy
        // restore ke sana crash (daysInMonth/talkLengths).
        if (!g_globals[i].active || kGlobals[i].mode != 0) continue;
        for (int side = 0; side < 2; ++side)
            if (!g_globals[i].saved[side].empty())
                std::memcpy(g_globals[i].storage[side],
                            g_globals[i].saved[side].data(),
                            kGlobals[i].size);
    }
}

// ------------------------------------------------------------ invoke
void* invokeRaw() {
    void* fn = g_claimFn[g_side];
    void* th = g_this[g_side];
    auto& P = g_pre.argPtr;
    auto& I = g_pre.argI;
    auto& F = g_pre.argF;
    switch (g_claimId) {
    case 0: { // BankLoadingThread(void*)
        using Fn = uint32_t (*)(void*);
        return (void*)(uintptr_t)reinterpret_cast<Fn>(fn)(P[0]);
    }
    // Batch41: peta invokeRaw lama geser -- 23 CJ static
    // dipanggil void(th), 24 PlayLoaded fn() TANPA this,
    // 28 StreamingPlay void(th), 29 SetFreq sebagai Play,
    // 30 StreamInit sebagai SetFreq(float) sehingga x1
    // (channel) sampah = crash PlayLoaded+StreamInit
    // batch40. Peta di bawah = urutan kClaims persis.
    case 1: case 2: case 3: case 5: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16: case 19: case 22: case 24:
    case 25: case 31: case 35: {
        using Fn = void* (*)(void*);
        return reinterpret_cast<Fn>(fn)(th);
    }
    case 4: { // TryLoadSound(int, SoundData&)
        using Fn = int (*)(void*, int, void*);
        return (void*)(intptr_t)reinterpret_cast<Fn>(fn)(
            th, (int)I[0], P[0]);
    }
    case 6: case 7: { // OALBuffer ctor kecil
        using Fn = void* (*)(void*, void*, uint32_t, uint32_t, uint32_t);
        return reinterpret_cast<Fn>(fn)(th, P[0], (uint32_t)I[0],
                                        (uint32_t)I[1], (uint32_t)I[2]);
    }
    case 8: case 9: { // OALBuffer ctor preloop
        using Fn = void* (*)(void*, void*, uint32_t, void*, uint32_t,
                             uint32_t, uint32_t);
        return reinterpret_cast<Fn>(fn)(th, P[0], (uint32_t)I[0], P[1],
                                        (uint32_t)I[1], (uint32_t)I[2],
                                        (uint32_t)I[3]);
    }
    case 17: { // HW PlaySound
        using Fn = void (*)(void*, int16_t, uint16_t, uint16_t, uint16_t,
                            int16_t, int16_t, float);
        reinterpret_cast<Fn>(fn)(th, (int16_t)I[0], (uint16_t)I[1],
                                 (uint16_t)I[2], (uint16_t)I[3],
                                 (int16_t)I[4], (int16_t)I[5], F[0]);
        return nullptr;
    }
    case 18: { // GetBeatInfo(tBeatInfo*)
        using Fn = void (*)(void*, void*);
        reinterpret_cast<Fn>(fn)(th, P[0]);
        return nullptr;
    }
    case 20: { // LoadAndPlaySpeech(uint32)
        using Fn = void (*)(void*, uint32_t);
        reinterpret_cast<Fn>(fn)(th, (uint32_t)I[0]);
        return nullptr;
    }
    case 21: case 33: { // UpdateParameters(CAESound*, int16)
        using Fn = void (*)(void*, void*, int16_t);
        reinterpret_cast<Fn>(fn)(th, P[0], (int16_t)I[0]);
        return nullptr;
    }
    case 23: { // IsCJDressed static
        using Fn = int (*)();
        return (void*)(intptr_t)reinterpret_cast<Fn>(fn)();
    }
    case 26: { // StopRadio(settings, flag)
        using Fn = void (*)(void*, void*, uint8_t);
        reinterpret_cast<Fn>(fn)(th, P[0], (uint8_t)I[0]);
        return nullptr;
    }
    case 27: { // ChooseTalkRadioShow
        using Fn = int (*)(void*);
        return (void*)(intptr_t)reinterpret_cast<Fn>(fn)(th);
    }
    case 28: { // Streaming Play(int16, int8, float)
        using Fn = void (*)(void*, int16_t, int8_t, float);
        reinterpret_cast<Fn>(fn)(th, (int16_t)I[0], (int8_t)I[1], F[0]);
        return nullptr;
    }
    case 29: { // SetFrequencyScalingFactor(float)
        using Fn = void (*)(void*, float);
        reinterpret_cast<Fn>(fn)(th, F[0]);
        return nullptr;
    }
    case 30: { // StreamThread Initialise(channel*)
        using Fn = int (*)(void*, void*);
        return (void*)(intptr_t)reinterpret_cast<Fn>(fn)(th, P[0]);
    }
    case 32: { // StreamThread PlayTrack
        using Fn = void (*)(void*, uint32_t, int, uint32_t, char, bool,
                            bool);
        reinterpret_cast<Fn>(fn)(th, (uint32_t)I[0], (int)I[1],
                                 (uint32_t)I[2], (char)I[3],
                                 I[4] != 0, I[5] != 0);
        return nullptr;
    }
    case 34: { // RequestBankSlot(int16) -- static in the
        // original (bank in w0, no this; batch45 disasm).
        // Batch46: return int16 juga; invoke sebagai int
        // membaca w0 zero-extended (65535), model ret=-1
        // mustahil. Fn int16 sign-extend di caller.
        using Fn = int16_t (*)(int16_t);
        return (void*)(intptr_t)reinterpret_cast<Fn>(fn)((int16_t)I[0]);
    }
    case 36: { // ProcessRainOnVehicle(cVehicleParams&)
        using Fn = void (*)(void*, void*);
        reinterpret_cast<Fn>(fn)(th, P[0]);
        return nullptr;
    }
    default:
        return nullptr;
    }
}
void invokeClaim() {
    bool savedClaim = g_inClaim;
    bool savedRecorder = g_inRecorder;
    g_inClaim = true;
    g_inRecorder = false;
    void* ret = invokeRaw();
    g_inClaim = savedClaim;
    g_inRecorder = savedRecorder;
    const ClaimDef& claim = kClaims[g_claimId];
    std::string retStr = claim.ret == 2 ? ptrTag(ret)
                         : claim.ret == 1
                               ? num((long long)(int32_t)(intptr_t)ret)
                               : "void";
    bool saved = g_inRecorder;
    g_inRecorder = true;
    out(std::string(claim.mangled) + "[klaim](ret=" + retStr +
        ",state=" + snap() + ")");
    g_inRecorder = saved;
}
bool seedClaim(int claimId, int script);
void runClaim(dt::Ctx& c, int claimId) {
    Sides sides;
    if (!setupClaim(c, sides, claimId)) {
        restoreGlobals();
        return;
    }
    const ClaimDef& claim = kClaims[claimId];
    g_thisHashSize = claim.thisSize;
    g_thisHashTail = claim.thisSize > 0x4000;
    for (int script = 0;; ++script) {
        std::vector<std::string> logs[2];
        bool exists = false;
        for (int side = 0; side < 2; ++side) {
            g_side = side;
            g_out.clear();
            g_want.clear();
            g_absent.clear();
            g_calls = 1;
            g_pre = Preset{};
            g_allocs.clear();
            g_arenaUsed = 0;
            std::memset(g_sinkCount, 0, sizeof(g_sinkCount));
            g_inClaim = false;
            g_inRecorder = false;
            g_depth = 0;
            fillPattern(g_this[side], claim.thisSize, 11);
            for (int i = 0; i < kNumObj; ++i)
                fillPattern(g_obj[side][i], kObjSize, 21 + i);
            for (int i = 0; i < kNumGlobals; ++i) {
                if (!g_globals[i].active || kGlobals[i].mode != 0) continue;
                fillPattern((unsigned char*)g_globals[i].storage[side],
                            kGlobals[i].size, 31 + i);
            }
            if (!seedClaim(claimId, script)) break;
            exists = true;
            for (int call = 0; call < g_calls; ++call) invokeClaim();
            bool saved = g_inRecorder;
            g_inRecorder = true;
            out("state-akhir " + snap());
            g_inRecorder = saved;
            logs[side] = g_out;
        }
        if (!exists) break;
        std::string what = std::string(claim.mangled) + " skrip" +
                           num(script);
        if (logs[0] != logs[1]) {
            size_t i = 0;
            while (i < logs[0].size() && i < logs[1].size() &&
                   logs[0][i] == logs[1][i])
                ++i;
            std::string lo = i < logs[0].size() ? logs[0][i] : "<habis>";
            std::string lr = i < logs[1].size() ? logs[1][i] : "<habis>";
            size_t j = 0;
            while (j < lo.size() && j < lr.size() && lo[j] == lr[j])
                ++j;
            auto ctx = [](const std::string& t, size_t at) {
                size_t b = at > 24 ? at - 24 : 0;
                return t.substr(b, 72);
            };
            std::string msg = what + " log beda @" + num((long long)i) +
                " char" + num((long long)j) +
                " orig~" + ctx(lo, j) + " rev~" + ctx(lr, j) +
                " | orig=" + lo + " rev=" + lr;
            c.check(false, msg.c_str());
            continue;
        }
        std::string joined;
        for (auto& line : logs[0]) joined += line + "\n";
        bool modelOk = true;
        for (auto& w : g_want)
            if (joined.find(w) == std::string::npos) {
                c.check(false, (what + " model hilang: " + w +
                                " | log~" + joined.substr(0, 220))
                                   .c_str());
                modelOk = false;
            }
        for (auto& w : g_absent)
            if (joined.find(w) != std::string::npos) {
                size_t at = joined.find(w);
                size_t b = at > 40 ? at - 40 : 0;
                c.check(false, (what + " model absen dilanggar: " + w +
                                " | log~" + joined.substr(b, 160))
                                   .c_str());
                modelOk = false;
            }
        if (modelOk) c.check(true, what.c_str());
    }
    restoreGlobals();
}

// ------------------------------------------------------------ skrip
// Base: -1 THIS, 0..11 OBJ, GB(key) global.
bool seedClaim(int claimId, int script) {
    const int T = -1;
    switch (claimId) {
    case 0: { // BankLoadingThread, arg OBJ0 loader
        argObj(0, 0);
        setV(0, 0x29, 0, 0); // bankIsLoading
        setP(GB("loaderSem"), 0, 8);
        setP(GB("loaderMutex"), 0, 9);
        // loaderTasks data OBJ1: [OBJ2, OBJ3]
        setP(1, 0, 2); setP(1, 8, 3);
        setArray(GB("loaderTasks"), 0, 4, 2, 1, 0);
        setArray(GB("finishedTasks"), 0, 0, 0, -2);
        setV(GB("kill"), 0, 0, 0);
        setV(GB("skip"), 0, 3, 0);
        if (script == 0) {
            setV(GB("kill"), 0, 0, 1);
            g_want = {"[klaim](ret=0"};
            g_absent = {"OS_SemaphoreWait", "LoadTask4Load"};
        } else if (script == 1) {
            setV(GB("skip"), 0, 3, 2);
            mutateAt("_Z14OS_ThreadSleepi", {MP(GB("kill"), 0, 0, 1)});
            g_want = {"OS_ThreadSleep", "mutasi"};
            g_absent = {"OS_SemaphoreWait"};
        } else if (script == 2) {
            mutateAt("_ZN8LoadTask4LoadEv", {MP(GB("kill"), 0, 0, 1)});
            g_want = {"LoadTask4Load", "malloc"};
        } else if (script == 3) {
            setV(GB("skip"), 0, 3, 1);
            setArray(GB("finishedTasks"), 0, 4, 0, 10, 0);
            mutateAt("_ZN8LoadTask4LoadEv", {MP(GB("kill"), 0, 0, 1)});
            g_want = {"LoadTask4Load"};
            g_absent = {"malloc"};
        } else if (script == 4) {
            setV(GB("skip"), 0, 3, 3);
            mutateAt("_Z16OS_SemaphoreWaitPv", {MP(GB("kill"), 0, 0, 1)});
            g_want = {"OS_SemaphoreWait"};
            g_absent = {"LoadTask4Load"};
        } else return false;
        return true;
    }
    case 1: { // MP3 Initialise; base CAEBankLoader di THIS+8
        setVtable(T);
        setP(T, 0x08, 7);          // m_pBankSlotData
        setP(T, 0x10, 1);          // m_pBankLookupData (relatif base+8: 0x10)
        setP(T, 0x18, 2);          // m_pSfxPakLookupData
        setV(T, 0x20, 1, 3);       // m_nBankSlotCount
        setV(T, 0x22, 1, 10);      // m_nBankCount
        setV(T, 0x24, 1, 0);       // m_nSfxPakCount
        setArray(T, 0x30, 0, 0, -2); // zipFiles
        setArray(T, 0x40, 0, 0, -2); // bankSlots
        setStr(2, 0, "PACK1");
        setStr(2, 0x34, "B");
        setArray(GB("bankInfo"), 0, 0, 0, -2);
        if (script == 0) {
            R("_ZN13CAEBankLoader10InitialiseEv", {0});
            g_want = {"[klaim](ret=0"};
            g_absent = {"ZIP_FileCreate", "OpenFile"};
        } else if (script == 1) {
            setV(T, 0x20, 1, 0);
            g_pre.fileReadInts = {0};
            g_want = {"[klaim](ret=1", "OpenFile", "OS_FileRead"};
            g_absent = {"ZIP_FileCreate"};
        } else if (script == 2) {
            setV(T, 0x24, 1, 2);
            P("_Z14ZIP_FileCreatePKc", {3, 4});
            g_pre.fileReadInts = {2, 5, 7};
            g_want = {"ZIP_FileCreate", "PACK1.osw", "B.osw", "[klaim](ret=1"};
        } else if (script == 3) {
            setV(T, 0x24, 1, 1);
            setV(T, 0x20, 1, 2);
            setArray(T, 0x30, 4, 0, 5, 0);
            setArray(T, 0x40, 4, 0, 6, 0);
            setArray(GB("bankInfo"), 0, 4, 0, 7, 0x100);
            g_pre.fileReadInts = {3, 1, 2, 3};
            mutateAt("_ZN8CFileMgr8OpenFileEPKcS1_",
                     {MP(T, 0x20, 1, 1)});
            g_want = {"ZIP_FileCreate", "mutasi", "[klaim](ret=1"};
        } else if (script == 4) {
            R("_ZN13CAEBankLoader10InitialiseEv", {1, 0});
            setV(T, 0x20, 1, 1);
            g_pre.fileReadInts = {1, 4};
            reenterAt("_ZN13CAEBankLoader10InitialiseEv");
            g_want = {"reentransi", "[klaim](ret=1"};
        } else return false;
        return true;
    }
    case 2: { // MP3 Service
        setVtable(T);
        setP(T, 0x08, 7); // m_pBankSlotData, Bank di +0x10 stride 0x12D4
        // bankSlots data OBJ1: slot0 sounds OBJ2, slot1 sounds OBJ3
        setV(1, 0, 2, 0xFFFF);
        setArray(1, 0x08, 4, 2, 2, 0);
        setV(1, 0x18, 2, 0xFFFF);
        setV(1, 0x20, 2, 0xFFFF);
        setArray(1, 0x28, 4, 0, 3, 0);
        setV(1, 0x38, 2, 0xFFFF);
        setArray(T, 0x40, 4, 2, 1, 0);
        // slot0 sounds: buffer OBJ4 refCount1, OBJ5 refCount2
        setP(2, 0, 4); setP(2, 0x20, 5);
        setV(4, 8, 4, 1); setV(5, 8, 4, 2);
        // task OBJ6: result OBJ8 (2 SoundData), intoSlot 0
        setArray(6, 0, 4, 2, 8, 0);
        setV(6, 0x18, 3, 42); setV(6, 0x1C, 3, -1); setV(6, 0x20, 3, 0);
        // task2 OBJ9: result kosong, intoSlot 1
        setArray(9, 0, 0, 0, -2);
        setV(9, 0x18, 3, 7); setV(9, 0x1C, 3, 3); setV(9, 0x20, 3, 1);
        setP(10, 0, 6); setP(10, 8, 9);
        setArray(GB("finishedTasks"), 0, 4, 0, 10, 0);
        setArray(GB("trashCan"), 0, 0, 0, -2);
        setP(GB("loaderMutex"), 0, 11);
        setP(GB("trashMutex"), 0, 11, 8);
        if (script == 0) {
            g_want = {"OS_MutexObtain", "OS_MutexRelease"};
            g_absent = {"_ZdlPv"};
        } else if (script == 1) {
            setArray(GB("finishedTasks"), 0, 4, 1, 10, 0);
            g_calls = 2;
            g_want = {"malloc", "_ZdlPv"};
        } else if (script == 2) {
            setArray(GB("finishedTasks"), 0, 4, 2, 10, 0);
            setArray(GB("trashCan"), 0, 4, 0, 11, 0x100);
            mutateAt("_Z14OS_MutexObtainPv", {MP(1, 0, 2, 123)});
            g_want = {"mutasi", "_ZdlPv"};
        } else if (script == 3) {
            setArray(GB("finishedTasks"), 0, 4, 1, 10, 0);
            reenterAt("_Z14OS_MutexObtainPv");
            g_want = {"reentransi", "_ZdlPv"};
        } else return false;
        return true;
    }
    case 3: { // LoadTask::Load
        setArray(T, 0, 0, 0, -2);
        setP(T, 0x10, 1);
        setV(T, 0x18, 3, 5);
        setV(T, 0x1C, 3, 3);
        setV(T, 0x20, 3, 0);
        setV(GB("kill"), 0, 0, 0);
        g_pre.tryInfo[0] = 0; g_pre.tryInfo[1] = -1;
        g_pre.tryInfo[2] = 22050; g_pre.tryInfo[3] = 0;
        if (script == 0) {
            R("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {0});
            P("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {-1});
            g_want = {"TryLoadSound", "malloc"};
        } else if (script == 1) {
            R("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {1});
            P("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {4});
            g_calls = 2;
            g_want = {"TryLoadSound", "buffer=OBJ4"};
        } else if (script == 2) {
            setV(T, 0x1C, 3, -1);
            R("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {1, 1, 0});
            P("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {4, 5, -1});
            g_want = {"TryLoadSound"};
        } else if (script == 3) {
            setV(T, 0x1C, 3, -1);
            setV(GB("kill"), 0, 0, 1);
            R("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {1, 1});
            P("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {4, 5});
            g_want = {"TryLoadSound"};
        } else if (script == 4) {
            setV(T, 0x1C, 3, -1);
            R("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {1, 1, 1});
            P("_ZN8LoadTask12TryLoadSoundEiR9SoundData", {4, 5, 6});
            mutateAt("_ZN8LoadTask12TryLoadSoundEiR9SoundData",
                     {MP(GB("kill"), 0, 0, 1)});
            g_want = {"mutasi", "TryLoadSound"};
        } else return false;
        return true;
    }
    case 4: { // TryLoadSound, out OBJ2
        argObj(0, 2);
        setArray(T, 0, 0, 0, -2);
        setP(T, 0x10, 0); // fromZIP OBJ0
        setV(T, 0x18, 3, 5);
        setV(T, 0x1C, 3, 3);
        setV(T, 0x20, 3, 0);
        setVtable(0);
        setArray(0, 0x08, 4, 2, 1, 0); // entries OBJ1
        setV(1, 0, 4, 0); setV(1, 4, 4, 0x100);
        setV(1, 0x10, 4, 0x100); setV(1, 0x14, 4, 0x80);
        setStr(0, 0x18, "PACKFILE.OSW");
        // bankInfo data OBJ3: BankData[5] numSounds, offset
        for (int i = 0; i < 8; ++i) {
            setV(3, i * 8, 3, 10);
            setV(3, i * 8 + 4, 3, 100 + i * 120);
        }
        setArray(GB("bankInfo"), 0, 8, 8, 3, 0);
        setP(GB("lastZIP"), 0, 0);
        setP(GB("lastHandle"), 0, 9);
        setV(GB("soundInfoFile"), 0, 5, 777);
        g_pre.argI[0] = 3;
        g_pre.virtRet = {0};
        if (script == 0) {
            setP(T, 0x10, -2);
            g_want = {"[klaim](ret=1"};
            g_absent = {"snprintf", "VIRT0"};
        } else if (script == 1) {
            setP(T, 0x10, -2);
            setV(3, 5 * 8, 3, 3);
            g_want = {"[klaim](ret=0"};
            g_absent = {"snprintf"};
        } else if (script == 2) {
            g_pre.virtRet = {-1, -1};
            g_want = {"Bank_006/sound_004.mp3", "Bank_006/sound_004.wav",
                      "[klaim](ret=0"};
        } else if (script == 3) {
            setV(1, 4, 4, 0); // entryLength 0
            g_want = {"VIRT0", "[klaim](ret=1"};
            g_absent = {"malloc", "DecodeEntireFile"};
        } else if (script == 4) {
            // WAV: entry 1, lastZIP beda, header preset
            g_pre.virtRet = {-1, 1};
            setP(GB("lastZIP"), 0, 10);
            P("_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType", {9});
            g_pre.readBytes.assign(0x80, 0);
            uint32_t rate = 11025, chunk = 0x54;
            std::memcpy(&g_pre.readBytes[0x18], &rate, 4);
            std::memcpy(&g_pre.readBytes[0x28], &chunk, 4);
            for (int i = 0x2C; i < 0x80; ++i)
                g_pre.readBytes[i] = (unsigned char)(i * 3);
            g_pre.fileReadBytes = {{0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0x22, 0x56, 0, 0}};
            g_want = {"OS_FileClose", "OS_FileOpen", "ReadExisting",
                      "OALBufferC1EPvjjj", "[klaim](ret=1"};
        } else if (script == 5) {
            // MP3 loop split
            g_pre.decodeSize = 0x800;
            g_pre.decodeChannels = 2;
            g_pre.decodeFreq = 22050;
            g_pre.decodeLength = 2000;
            g_pre.fileReadBytes = {{0, 0, 0, 0, 100, 0, 0, 0,
                                    0x22, 0x56, 0, 0}};
            g_want = {"DecodeEntireFile", "OALBufferC1EPvjS0_jjj",
                      "[klaim](ret=1"};
        } else if (script == 6) {
            // MP3 tanpa loop, length > 999
            g_pre.decodeSize = 0x800;
            g_pre.decodeLength = 2000;
            g_pre.fileReadBytes = {{0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0x22, 0x56, 0, 0}};
            mutateAt("snprintf", {MP(T, 0x18, 3, 9)});
            g_want = {"DecodeEntireFile", "OALBufferC1EPvjjj", "mutasi"};
        } else if (script == 7) {
            g_pre.decodeSize = 0x400;
            g_pre.decodeLength = 500;
            g_pre.fileReadBytes = {{0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0x22, 0x56, 0, 0},
                                   {0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0x22, 0x56, 0, 0}};
            reenterAt("_Z11OS_FileReadPvS_i");
            g_want = {"reentransi", "DecodeEntireFile"};
        } else return false;
        return true;
    }
    case 5: { // OALService
        setP(GB("trashMutex"), 0, 11);
        setP(10, 0, 4); setP(10, 8, -2); setP(10, 16, 5);
        setVtable(4); setVtable(5);
        setArray(GB("trashCan"), 0, 4, 0, 10, 0);
        // activeSources OBJ1 data: OBJ2 type1, OBJ3 type2
        setP(1, 0, 2); setP(1, 8, 3);
        setArray(GB("activeSources"), 0, 4, 2, 1, 0);
        setV(2, 0x0C, 4, 11); setV(2, 0x10, 3, 1);
        setV(2, 0x38, 3, 0x1012);
        setV(3, 0x0C, 4, 12); setV(3, 0x10, 3, 2);
        setP(3, 0x18, 6); setV(6, 0x0C, 4, 99);
        setV(3, 0x38, 3, 0x1012);
        g_pre.processedSeq = {2};
        g_pre.unqueueSeq = {55, 56};
        if (script == 0) {
            setArray(GB("activeSources"), 0, 4, 0, 1, 0);
            g_want = {"OS_MutexObtain", "OS_MutexRelease"};
            g_absent = {"VIRT1", "alGetSourcei"};
        } else if (script == 1) {
            setArray(GB("trashCan"), 0, 4, 3, 10, 0);
            g_calls = 2;
            g_want = {"VIRT1", "alGetSourcei", "alSourceUnqueueBuffers",
                      "alSourceQueueBuffers"};
        } else if (script == 2) {
            setArray(GB("trashCan"), 0, 4, 1, 10, 0);
            g_pre.processedSeq = {0};
            mutateAt("alGetSourcei", {MP(3, 0x10, 3, 1)});
            g_want = {"VIRT1", "mutasi"};
            g_absent = {"alSourceQueueBuffers"};
        } else if (script == 3) {
            setArray(GB("trashCan"), 0, 4, 1, 10, 0);
            reenterAt("_Z14OS_MutexObtainPv");
            g_want = {"reentransi", "VIRT1"};
        } else return false;
        return true;
    }
    case 6: case 7: { // OALBuffer ctor kecil
        argObj(0, 0);
        setV(GB("livingCount"), 0, 4, 10);
        g_pre.argI[0] = 0x100; g_pre.argI[1] = 22050; g_pre.argI[2] = 1;
        if (script == 0) {
            g_want = {"alGenBuffers", "alBufferData"};
        } else if (script == 1) {
            g_pre.argI[0] = 0; g_pre.argI[2] = 2;
            g_calls = 2;
            g_want = {"alBufferData"};
        } else if (script == 2) {
            g_pre.argI[2] = 0;
            mutateAt("alGenBuffers", {MP(GB("livingCount"), 0, 4, 77)});
            g_want = {"mutasi", "alBufferData"};
        } else if (script == 3) {
            reenterAt("alGenBuffers");
            g_want = {"reentransi", "alBufferData"};
        } else return false;
        return true;
    }
    case 8: case 9: { // OALBuffer ctor preloop
        argObj(0, 0); argObj(1, 1);
        setV(GB("livingCount"), 0, 4, 10);
        g_pre.argI[0] = 0x200; g_pre.argI[1] = 400;
        g_pre.argI[2] = 22050; g_pre.argI[3] = 1;
        if (script == 0) {
            g_want = {"alGenBuffers", "alBufferData"};
            g_absent = {"malloc"};
        } else if (script == 1) {
            g_pre.argI[1] = 399;
            g_want = {"malloc", "free", "alBufferData"};
        } else if (script == 2) {
            g_pre.argI[1] = 0; g_pre.argI[3] = 2;
            g_calls = 2;
            g_want = {"malloc", "alBufferData"};
        } else if (script == 3) {
            g_pre.argI[1] = 100;
            mutateAt("alGenBuffers", {MP(T, 0x14, 4, 12345)});
            g_want = {"mutasi", "malloc"};
        } else if (script == 4) {
            reenterAt("alBufferData");
            g_want = {"reentransi", "alBufferData"};
        } else return false;
        return true;
    }
    case 10: case 11: { // OALBuffer dtor
        setVtable(T);
        setV(T, 8, 4, 1);
        setV(T, 0x0C, 4, 42);
        setV(T, 0x10, 4, 0);
        setV(T, 0x14, 4, 0x200);
        setV(GB("livingCount"), 0, 4, 10);
        if (script == 0) {
            g_want = {"alDeleteBuffers"};
        } else if (script == 1) {
            setV(T, 0x10, 4, 43);
            g_calls = 2;
            g_want = {"alDeleteBuffers"};
        } else if (script == 2) {
            setV(T, 0x10, 4, 43);
            mutateAt("alDeleteBuffers", {MP(T, 0x10, 4, 0)});
            g_want = {"mutasi", "alDeleteBuffers"};
        } else if (script == 3) {
            setV(T, 0x10, 4, 43);
            reenterAt("alDeleteBuffers");
            g_want = {"reentransi", "alDeleteBuffers"};
        } else return false;
        return true;
    }
    case 12: { // UnqueueBuffers
        setVtable(T);
        setV(T, 0x0C, 4, 12);
        setV(T, 0x10, 3, 2);
        setP(T, 0x18, 6);
        setP(1, 0, 2); setP(1, 8, 3);
        setArray(T, 0x20, 4, 2, 1, 0);
        setV(T, 0x30, 4, 100);
        setV(2, 0x0C, 4, 55); setV(2, 0x10, 4, 56);
        setV(2, 0x14, 4, 0x100);
        setV(3, 0x0C, 4, 57); setV(3, 0x10, 4, 58);
        setV(3, 0x14, 4, 0x200);
        g_pre.processedSeq = {0};
        if (script == 0) {
            g_want = {"alGetSourcei"};
            g_absent = {"alSourceUnqueueBuffers", "Release"};
        } else if (script == 1) {
            g_pre.processedSeq = {2};
            g_pre.unqueueSeq = {56, 99};
            g_calls = 2;
            g_want = {"alSourceUnqueueBuffers", "Release"};
        } else if (script == 2) {
            g_pre.processedSeq = {2, 1};
            g_pre.unqueueSeq = {57, 55, 58};
            mutateAt("alGetSourcei", {MP(T, 0x30, 4, 999)});
            g_want = {"mutasi", "Release"};
        } else if (script == 3) {
            g_pre.processedSeq = {1, 0};
            g_pre.unqueueSeq = {55};
            reenterAt("alGetSourcei");
            g_want = {"reentransi", "Release"};
        } else return false;
        return true;
    }
    case 13: { // ObtainSource
        setVtable(T);
        setV(T, 0x0C, 4, 0);
        setV(T, 0x10, 3, 1);
        setP(T, 0x18, 2);
        setV(2, 0x0C, 4, 99);
        setArray(GB("activeSources"), 0, 0, 0, -2);
        if (script == 0) {
            setV(T, 0x0C, 4, 12);
            g_want = {"[klaim]"};
            g_absent = {"alGenSources", "alSourcei"};
        } else if (script == 1) {
            g_calls = 2;
            g_want = {"alGenSources", "malloc", "alSourcei"};
        } else if (script == 2) {
            setV(T, 0x10, 3, 2);
            setArray(GB("activeSources"), 0, 4, 0, 1, 0);
            g_want = {"alGenSources"};
            g_absent = {"alSourcei", "malloc"};
        } else if (script == 3) {
            setP(T, 0x18, -2);
            mutateAt("alGenSources", {MPP(T, 0x18, 2)});
            g_want = {"mutasi", "alSourcei"};
        } else if (script == 4) {
            reenterAt("alGenSources");
            g_want = {"reentransi", "alGenSources"};
        } else return false;
        return true;
    }
    case 14: { // InitOpenALListener
        P("alcOpenDevice", {2});
        P("alcCreateContext", {3});
        P("_Z14OS_MutexCreatePKc", {4});
        if (script == 0) {
            g_want = {"alcOpenDevice", "alcCreateContext", "attribs=4103/22050/0",
                      "alListenerf", "alListenerfv", "alDistanceModel",
                      "OALTrash"};
        } else if (script == 1) {
            P("alcOpenDevice", {-1});
            P("alcCreateContext", {-1});
            g_calls = 2;
            g_want = {"alcMakeContextCurrent", "alListener3f"};
        } else if (script == 2) {
            mutateAt("alcOpenDevice", {MP(T, 0xB88, 5, 0)});
            g_want = {"mutasi", "alcCreateContext"};
        } else if (script == 3) {
            reenterAt("alListenerf");
            g_want = {"reentransi", "alDistanceModel"};
        } else return false;
        return true;
    }
    case 15: { // Terminate
        setV(T, 0, 0, 1);
        for (int i = 0; i < 30; ++i) setP(T, 0xBF8 + i * 8, -2);
        setP(T, 0xBF8, 0); setVtable(0);
        setP(T, 0xBF8 + 8, 1); setVtable(1);
        setP(T, 0xB78, 2); setVtable(2);
        setP(T, 0xB80, 3);
        setP(T, 0xB88, 4);
        setP(T, 0xB90, 5);
        setP(T, 0xB98, 0);
        if (script == 0) {
            g_want = {"StreamThread4Stop", "SmoothFadeThread4Stop",
                      "WaitForExit", "VIRT1", "TrackLoaderD1",
                      "alcDestroyContext", "alcCloseDevice"};
        } else if (script == 1) {
            for (int i = 0; i < 30; ++i) setP(T, 0xBF8 + i * 8, -2);
            setP(T, 0xB78, -2);
            setP(T, 0xB80, -2);
            g_calls = 2;
            g_want = {"alcMakeContextCurrent"};
            g_absent = {"VIRT1", "TrackLoaderD1"};
        } else if (script == 2) {
            mutateAt("_ZN15CAEStreamThread4StopEv",
                     {MPP(T, 0xBF8 + 16, 6)});
            setVtable(6);
            g_want = {"mutasi", "VIRT1"};
        } else if (script == 3) {
            reenterAt("alcMakeContextCurrent");
            g_want = {"reentransi", "alcCloseDevice"};
        } else return false;
        return true;
    }
    case 16: { // RescaleChannelVolumes
        setV(T, 0x4A, 2, 3);
        for (int i = 0; i < 30; ++i) setP(T, 0xBF8 + i * 8, -2);
        setP(T, 0xBF8, 0); setVtable(0);
        setP(T, 0xBF8 + 8, 1); setVtable(1);
        setV(T, 0x06, 1, 0x41);      // flags ch0 frontend+rescale
        setV(T, 0x08, 1, 0x12);      // ch1 music+ducked
        setV(T, 0x0A, 1, 0x24);      // ch2 nonstream+cap, channel null
        setF(T, 0x88, -6.0f);
        setF(T, 0x8C, -3.0f);
        setF(T, 0x90, 5.0f);
        setF(T, 0x178, 1.0f);
        setF(T, 0x17C, 0.5f);
        setF(T, 0x180, 2.0f);
        setF(T, 0x1F0, 1.0f); setF(T, 0x1F4, 1.0f);
        setF(T, 0x1F8, 1.0f); setF(T, 0x1FC, 1.0f);
        setF(T, 0x200, 1.0f); setF(T, 0x204, 1.0f);
        setF(T, 0x208, -20.0f); setF(T, 0x20C, -20.0f);
        setV(T, 0x02, 0, 0); setV(T, 0x03, 0, 0);
        // virt: IsPlaying0, IsPlaying1, GetPlayTime, GetLength,
        // GetPlayTime, SetFreq0, SetFreq1
        g_pre.virtRet = {1, 1, 250, 1000, 250, 0, 0};
        if (script == 0) {
            g_want = {"VIRT3", "powf", "AudioLog10", "SetVolume", "VIRT9"};
        } else if (script == 1) {
            setV(T, 0x4A, 2, 0);
            g_want = {"[klaim]"};
            g_absent = {"powf", "VIRT3"};
        } else if (script == 2) {
            setF(T, 0x208, 0.0f); setF(T, 0x20C, 0.0f);
            setV(T, 0x02, 0, 1); setV(T, 0x03, 0, 1);
            g_pre.virtRet = {0, 1, 0, 0};
            g_calls = 2;
            g_want = {"powf", "SetVolume"};
        } else if (script == 3) {
            mutateAt("powf", {MP(T, 0x88, 6, (long long)fbits(-30.0f))});
            g_want = {"mutasi", "powf"};
        } else if (script == 4) {
            reenterAt("powf");
            g_want = {"reentransi", "powf"};
        } else return false;
        return true;
    }
    case 17: { // HW PlaySound
        setV(T, 0x4C, 2, 4); // allocation client0
        setP(T, 0xB78, 0);   // bankLoader
        for (int i = 0; i < 30; ++i) setP(T, 0xBF8 + i * 8, -2);
        setP(T, 0xBF8 + 16, 1); setVtable(1);
        P("_ZN16CAEMP3BankLoader14GetSoundBufferEtsPt", {6});
        R("_ZN16CAEMP3BankLoader13GetLoopOffsetEts", {12});
        R("_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", {1});
        g_pre.virtRet = {1000, 0}; // GetLength, Play
        g_pre.argI[0] = 0; g_pre.argI[1] = 2; g_pre.argI[2] = 7;
        g_pre.argI[3] = 9; g_pre.argI[4] = 25; g_pre.argI[5] = 8;
        g_pre.argF[0] = -6.0f;
        if (script == 0) {
            g_want = {"GetSoundBuffer", "GetLoopOffset", "SetAudioBuffer",
                      "VIRT5", "VIRT6"};
        } else if (script == 1) {
            g_pre.argI[0] = -1;
            g_want = {"[klaim]"};
            g_absent = {"GetSoundBuffer"};
        } else if (script == 2) {
            g_pre.argI[1] = 4;
            g_want = {"[klaim]"};
            g_absent = {"GetSoundBuffer"};
        } else if (script == 3) {
            P("_ZN16CAEMP3BankLoader14GetSoundBufferEtsPt", {-1});
            g_want = {"GetSoundBuffer"};
            g_absent = {"SetAudioBuffer", "VIRT6"};
        } else if (script == 4) {
            R("_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst", {0});
            g_pre.argI[4] = -5; g_pre.argI[5] = 3;
            g_want = {"SetAudioBuffer"};
            g_absent = {"VIRT6"};
        } else if (script == 5) {
            mutateAt("_ZN16CAEMP3BankLoader14GetSoundBufferEtsPt",
                     {MP(T, 0x06 + 4, 1, 99)});
            g_want = {"mutasi", "VIRT6"};
        } else if (script == 6) {
            reenterAt("_ZN16CAEStaticChannel14SetAudioBufferEP9OALBuffertsst");
            g_want = {"reentransi", "VIRT6"};
        } else return false;
        return true;
    }
    case 18: { // GetBeatInfo, out OBJ3
        argObj(0, 3);
        setP(T, 0xB98, T, 0x1000); // streaming channel fabrikasi THIS+0x1000
        setP(T, 0x1000 + 0x24048, 1); // m_pCurrentStream decoder OBJ1
        setVtable(1);
        g_pre.virtPtr = {2, 2}; // GetHeader x2 -> beats OBJ2
        for (int i = 0; i < 20; ++i) {
            setV(2, i * 8, 3, i * 500);
            setV(2, i * 8 + 4, 3, (i % 4) + 1);
        }
        setV(2, 20 * 8, 3, 10000); setV(2, 20 * 8 + 4, 3, 1);
        setV(T, 0xCE8 + 0xA8, 3, -1); // BeatNumber
        R("_ZN15CAEStreamThread16GetActiveTrackIDEv", {5});
        R("_ZN15CAEStreamThread16GetTrackPlayTimeEv", {1250});
        if (script == 0) {
            g_want = {"GetActiveTrackID", "VIRT9", "GetTrackPlayTime"};
        } else if (script == 1) {
            R("_ZN15CAEStreamThread16GetActiveTrackIDEv", {-1});
            g_want = {"GetActiveTrackID"};
            g_absent = {"VIRT9", "GetTrackPlayTime"};
        } else if (script == 2) {
            setP(T, 0x1000 + 0x24048, -2);
            g_want = {"GetActiveTrackID"};
            g_absent = {"VIRT9"};
        } else if (script == 3) {
            g_pre.virtPtr = {-1};
            g_want = {"VIRT9"};
            g_absent = {"GetTrackPlayTime"};
        } else if (script == 4) {
            R("_ZN15CAEStreamThread16GetTrackPlayTimeEv", {-7});
            setV(T, 0xCE8 + 0xA8, 3, 77);
            g_calls = 2;
            g_want = {"GetTrackPlayTime"};
        } else if (script == 5) {
            R("_ZN15CAEStreamThread16GetTrackPlayTimeEv", {-3});
            g_want = {"GetTrackPlayTime"};
        } else if (script == 6) {
            setV(T, 0xCE8 + 0xA8, 3, 2); // previous, playTime-50
            setV(2, 3 * 8 + 4, 3, 0);     // current type invalid
            mutateAt("_ZN15CAEStreamThread16GetTrackPlayTimeEv",
                     {MP(2, 3 * 8 + 4, 3, 9)});
            g_want = {"mutasi", "GetTrackPlayTime"};
        } else if (script == 7) {
            reenterAt("VIRT9", 2);
            g_want = {"reentransi", "VIRT9"};
        } else return false;
        return true;
    }
    case 19: case 20: case 21: case 22: case 23: case 24: {
        // Speech bersama: this vtable, ped OBJ0, taskMgr OBJ1,
        // matrix OBJ2, clothes OBJ3->OBJ4, sound OBJ6, facial OBJ5
        setVtable(T);
        setP(T, 0x08, 0);
        setP(0, 0x538, 1);
        setP(0, 0x18, 2);
        setF(2, 0x30, 1.0f); setF(2, 0x34, 2.0f); setF(2, 0x38, 3.0f);
        setF(0, 0x08, 4.0f); setF(0, 0x0C, 5.0f); setF(0, 0x10, 6.0f);
        setV(0, 0x585, 0, 0);
        setV(0, 0x930, 0, 0);
        P("_ZNK12CTaskManager16GetTaskSecondaryEi", {5, 5});
        for (int i = 0; i < 6; ++i) {
            int b = GB("slots");
            setV(b, i * 0x28, 1, 0);
            setP(b, i * 0x28 + 8, -2);
            setP(b, i * 0x28 + 0x10, -2);
            setV(b, i * 0x28 + 0x18, 1, -1);
            setV(b, i * 0x28 + 0x1A, 1, -1);
            setV(b, i * 0x28 + 0x1C, 4, 0xFFFFFFFFll);
            setV(b, i * 0x28 + 0x20, 1, -1);
            setV(b, i * 0x28 + 0x22, 1, -1);
            setV(b, i * 0x28 + 0x24, 0, 0);
            setV(b, i * 0x28 + 0x25, 0, 0);
            setV(b, i * 0x28 + 0x26, 0, 0);
        }
        setV(GB("timerMs"), 0, 4, 10000);
        setV(T, 0xB8, 0, 1);
        setV(T, 0xBA, 1, 2);
        setV(T, 0xC0, 0, 1);
        setV(T, 0xC3, 0, 0);
        setV(T, 0xC4, 0, 0);
        setP(T, 0xC8, 6);
        setV(T, 0xD0, 1, 11);
        setV(T, 0xD2, 1, 22);
        setV(T, 0xD4, 1, 2);
        setF(T, 0xD8, -9.0f);
        setV(T, 0xDC, 1, 100);
        if (claimId == 19) { // StopCurrentSpeech
            setV(GB("slots"), 2 * 0x28, 1, 5);
            setV(GB("playerSpeaking"), 0, 0, 1);
            if (script == 0) {
                g_want = {"GetTaskSecondary", "StopAll",
                          "StopSoundAndForget"};
            } else if (script == 1) {
                setV(T, 0xB8, 0, 0);
                g_want = {"[klaim]"};
                g_absent = {"GetTaskSecondary", "StopSoundAndForget"};
            } else if (script == 2) {
                setV(GB("slots"), 2 * 0x28, 1, 3);
                setV(GB("slots"), 2 * 0x28 + 0x25, 0, 1);
                setV(T, 0xBA, 1, 1);
                g_calls = 2;
                g_want = {"StopAll"};
                g_absent = {"StopSoundAndForget"};
            } else if (script == 3) {
                P("_ZNK12CTaskManager16GetTaskSecondaryEi", {-1});
                setP(T, 0xC8, -2);
                mutateAt("_ZNK12CTaskManager16GetTaskSecondaryEi",
                         {MP(GB("slots"), 2 * 0x28 + 0x26, 0, 1)});
                g_want = {"mutasi"};
                g_absent = {"StopAll", "StopSoundAndForget"};
            } else if (script == 4) {
                reenterAt("_ZN8CAESound18StopSoundAndForgetEv");
                g_want = {"reentransi", "StopSoundAndForget"};
            } else return false;
            return true;
        }
        if (claimId == 20) { // LoadAndPlaySpeech
            g_pre.argI[0] = 500;
            if (script == 0) {
                g_want = {"LoadSound"};
            } else if (script == 1) {
                setV(GB("slots"), 2 * 0x28, 1, 4);
                setV(T, 0xC4, 0, 1);
                g_calls = 2;
                g_want = {"LoadSound"};
            } else if (script == 2) {
                setV(GB("slots"), 2 * 0x28, 1, 1);
                g_want = {"[klaim]"};
                g_absent = {"LoadSound"};
            } else if (script == 3) {
                mutateAt("_ZN16CAEAudioHardware9LoadSoundEtts",
                         {MP(GB("timerMs"), 0, 4, 20000)});
                g_want = {"mutasi", "LoadSound"};
            } else if (script == 4) {
                reenterAt("_ZN16CAEAudioHardware9LoadSoundEtts");
                g_want = {"reentransi", "LoadSound"};
            } else return false;
            return true;
        }
        if (claimId == 21) { // UpdateParameters
            argObj(0, 6);
            g_pre.argI[0] = 100;
            setV(GB("pedConv"), 0, 0, 0);
            setV(GB("playerConv"), 0, 0, 0);
            setP(GB("convPed1"), 0, -2);
            setP(GB("convPed2"), 0, -2);
            setP(GB("playerConvPed"), 0, -2);
            setV(GB("convSlot1"), 0, 1, -1);
            setV(GB("convSlot2"), 0, 1, -1);
            if (script == 0) {
                g_want = {"SetPosition"};
                g_absent = {"StopSound", "StopAll"};
            } else if (script == 1) {
                setV(0, 0x585, 0, 0x80);
                setV(0, 0x930, 0, 2);
                g_want = {"StopSound"};
                g_absent = {"SetPosition"};
            } else if (script == 2) {
                setV(T, 0xC3, 0, 1);
                g_calls = 2;
                g_want = {"[klaim]"};
                g_absent = {"SetPosition", "StopSound"};
            } else if (script == 3) {
                g_pre.argI[0] = -1;
                g_want = {"GetTaskSecondary", "StopAll"};
            } else if (script == 4) {
                g_pre.argI[0] = -1;
                setV(GB("pedConv"), 0, 0, 1);
                // SpeechOf(convPed1) == THIS
                void* ped = (char*)g_this[g_side] - 0x340;
                std::memcpy(g_globals[globalIndex("convPed1")].storage[g_side],
                            &ped, 8);
                setV(GB("convSlot1"), 0, 1, 2);
                g_want = {"StopAll"};
            } else if (script == 5) {
                mutateAt("_ZN8CAESound11SetPositionE7CVector",
                         {MP(T, 0xC3, 0, 1)});
                g_want = {"mutasi", "SetPosition"};
            } else if (script == 6) {
                g_pre.argI[0] = -1;
                reenterAt("_ZN18CTaskComplexFacial7StopAllEv");
                g_want = {"reentransi", "StopAll"};
            } else return false;
            return true;
        }
        if (claimId == 22) { // Service static
            setVtable(0);
            R("_ZN16CAEAudioHardware13IsSoundLoadedEtts", {1, 0});
            setV(GB("slots"), 0, 1, 1);
            setV(GB("slots"), 0x18, 1, 11);
            setV(GB("slots"), 0x1A, 1, 22);
            setV(GB("slots"), 0x1C, 4, 9000);
            setP(GB("slots"), 8, 0);
            setV(GB("slots"), 0x28, 1, 2);
            setV(GB("slots"), 0x28 + 0x1C, 4, 11000);
            setP(GB("slots"), 0x28 + 8, 0);
            setV(GB("slots"), 2 * 0x28, 1, 5);
            setV(GB("slots"), 3 * 0x28, 1, 3);
            setV(GB("slots"), 3 * 0x28 + 0x24, 0, 1);
            if (script == 0) {
                g_want = {"IsSoundLoaded", "VIRT3"};
            } else if (script == 1) {
                for (int i = 0; i < 6; ++i)
                    setV(GB("slots"), i * 0x28, 1, 0);
                g_want = {"[klaim]"};
                g_absent = {"IsSoundLoaded", "VIRT3"};
            } else if (script == 2) {
                setP(GB("slots"), 8, -2);
                R("_ZN16CAEAudioHardware13IsSoundLoadedEtts", {1});
                g_calls = 2;
                g_want = {"IsSoundLoaded"};
                g_absent = {"VIRT3"};
            } else if (script == 3) {
                mutateAt("_ZN16CAEAudioHardware13IsSoundLoadedEtts",
                         {MP(GB("timerMs"), 0, 4, 20000)});
                g_want = {"mutasi", "VIRT3"};
            } else if (script == 4) {
                reenterAt("VIRT3");
                g_want = {"reentransi", "VIRT3"};
            } else return false;
            return true;
        }
        if (claimId == 23) { // IsCJDressed
            P("_Z13FindPlayerPedi", {0});
            R("_ZN10CGameLogic22FindCityClosestToPointE7CVector", {1});
            setP(0, 0x540, 3);
            setP(3, 8, 4);
            for (int off : {0x28, 0x30, 0x64, 0x68})
                setV(4, off, 4, 0xDEADBEEFll);
            if (script == 0) {
                R("_ZN7CKeyGen15GetUppercaseKeyEPKc", {0xDEADBEEFll});
                g_want = {"FindPlayerPed", "FindCityClosestToPoint",
                          "hoodyagreen", "[klaim](ret=1"};
            } else if (script == 1) {
                P("_Z13FindPlayerPedi", {-1});
                g_want = {"[klaim](ret=0"};
                g_absent = {"FindCityClosestToPoint"};
            } else if (script == 2) {
                R("_ZN10CGameLogic22FindCityClosestToPointE7CVector", {2});
                g_want = {"[klaim](ret=0"};
                g_absent = {"GetUppercaseKey"};
            } else if (script == 3) {
                // cocok di kunci terakhir bandblack3
                std::vector<long long> keys(14, 1);
                keys.push_back(0xDEADBEEFll);
                g_pre.retSeq[sinkIndex("_ZN7CKeyGen15GetUppercaseKeyEPKc")] =
                    keys;
                g_want = {"bandblack3", "[klaim](ret=1"};
            } else if (script == 4) {
                R("_ZN7CKeyGen15GetUppercaseKeyEPKc", {1});
                g_calls = 2;
                g_want = {"[klaim](ret=0", "capgangup"};
            } else if (script == 5) {
                mutateAt("_Z13FindPlayerPedi", {MP(4, 0x28, 4, 1)});
                R("_ZN7CKeyGen15GetUppercaseKeyEPKc", {1});
                g_want = {"mutasi", "[klaim](ret=1"};
            } else if (script == 6) {
                reenterAt("_Z13FindPlayerPedi");
                R("_ZN7CKeyGen15GetUppercaseKeyEPKc", {0xDEADBEEFll});
                g_want = {"reentransi", "[klaim](ret=1"};
            } else return false;
            return true;
        }
        // claimId 24 PlayLoadedSound
        P("_ZN15CAESoundManager15RequestNewSoundEP8CAESound", {6});
        setP(GB("attachedRadio"), 0, -2);
        if (script == 0) {
            g_want = {"Initialise", "RequestNewSound", "GetTaskSecondary",
                      "SetRequest", "CAESoundD1"};
        } else if (script == 1) {
            setP(T, 0x08, -2);
            g_want = {"[klaim]"};
            g_absent = {"Initialise", "RequestNewSound"};
        } else if (script == 2) {
            setV(T, 0xC3, 0, 1);
            setV(T, 0xC4, 0, 1);
            setV(T, 0xDC, 1, 337);
            g_want = {"Initialise", "RequestNewSound"};
            g_absent = {"SetRequest"};
        } else if (script == 3) {
            P("_ZN15CAESoundManager15RequestNewSoundEP8CAESound", {-1});
            g_want = {"RequestNewSound", "CAESoundD1"};
            g_absent = {"SetRequest"};
        } else if (script == 4) {
            setP(GB("attachedRadio"), 0, 7);
            mutateAt("_ZN15CAESoundManager15RequestNewSoundEP8CAESound",
                     {MP(T, 0xDC, 1, 338)});
            g_want = {"mutasi", "RequestNewSound"};
            g_absent = {"SetRequest"};
        } else if (script == 5) {
            reenterAt("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
            g_want = {"reentransi", "SetRequest"};
        } else return false;
        return true;
    }
    case 25: { // CheckForMissionStatsChanges
        setV(GB("djPending"), 0, 0, 0);
        setV(GB("djIndex"), 0, 0, 0);
        setV(GB("cities"), 0, 0, 0);
        for (int i = 0; i < 22; ++i) {
            char key[16]; std::snprintf(key, sizeof key, "stat%d", i);
            setV(GB(key), 0, 0, 0);
        }
        setV(GB("lastHitDays"), 0, 0, 10);
        setV(GB("lastHitHours"), 0, 0, 5);
        setV(GB("lastHitTimeout"), 0, 0, 24);
        setV(GB("clockMonths"), 0, 0, 1);
        setV(GB("clockDays"), 0, 0, 10);
        setV(GB("clockHours"), 0, 0, 6);
        g_pre.statDefault = 0.0f;
        if (script == 0) {
            g_want = {"GetStatValue", "stat=181"};
        } else if (script == 1) {
            setV(GB("clockDays"), 0, 0, 12); // elapsed 49 >= 24
            g_pre.statMap[0xB5] = 2.0f;
            g_pre.statMap[0x147] = 1.0f;
            g_pre.statMap[0x156] = 1.0f;
            g_calls = 2;
            g_want = {"GetStatValue"};
        } else if (script == 2) {
            setV(GB("djPending"), 0, 0, 3);
            setV(GB("cities"), 0, 0, 2);
            g_pre.statMap[0xB5] = 4.0f;
            for (int i = 0; i < 22; ++i) {
                char key[16]; std::snprintf(key, sizeof key, "stat%d", i);
                setV(GB(key), 0, 0, 1);
            }
            g_pre.statDefault = 1.0f;
            g_want = {"GetStatValue"};
        } else if (script == 3) {
            setV(GB("clockDays"), 0, 0, 1); // mundur, bulan sebelumnya
            setV(GB("clockMonths"), 0, 0, 0);
            mutateAt("_ZN6CStats12GetStatValueEt",
                     {MP(GB("stat0"), 0, 0, 5)});
            g_pre.statMap[0x147] = 1.0f;
            g_want = {"mutasi", "GetStatValue"};
        } else if (script == 4) {
            reenterAt("_ZN6CStats12GetStatValueEt");
            g_want = {"reentransi", "GetStatValue"};
        } else return false;
        return true;
    }
    case 26: { // StopRadio, settings OBJ0
        argObj(0, 0);
        setV(T, 0x00, 0, 1); setV(T, 0x01, 0, 1);
        setV(T, 0x03, 0, 1); setV(T, 0x06, 0, 1);
        setV(T, 0x68, 3, 2);
        setV(T, 0x6C, 3, 3); setV(T, 0x70, 3, 2);
        setV(T, 0x74, 3, 9); setV(T, 0x78, 3, 9); setV(T, 0x7C, 3, 9);
        // active settings C4
        for (int i = 0; i < 5; ++i) {
            setV(T, 0xC4 + i * 4, 3, 100 + i);
            setV(T, 0xC4 + 0x2C + i, 0, 4);
            setV(T, 0xC4 + 0x33 + i, 0, i);
        }
        setV(T, 0xC4 + 0x14, 3, 100);
        setV(T, 0xC4 + 0x1C, 3, 1000);
        setV(T, 0xC4 + 0x20, 3, 200000);
        setV(T, 0xC4 + 0x25, 0, 5);
        setV(T, 0xC4 + 0x26, 0, 2);
        setF(T, 0xC4 + 0x28, 1.5f);
        setV(T, 0xC4 + 0x31, 0, 4);
        setV(T, 0xC4 + 0x38, 0, 3);
        // tracking station5
        setV(T, 0x100 + 5 * 0x2C + 0x0C, 3, 5000);
        setV(GB("userPause"), 0, 0, 0);
        setV(GB("codePause"), 0, 0, 0);
        setV(GB("timerMs"), 0, 4, 50000);
        setV(GB("timerPauseMs"), 0, 4, 60000);
        setV(GB("clockDays"), 0, 0, 10);
        setV(GB("clockHours"), 0, 0, 6);
        R("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", {7});
        g_pre.argI[0] = 1;
        if (script == 0) {
            g_want = {"ReportFrontendAudioEvent"};
            g_absent = {"GetRandomNumberInRange"};
        } else if (script == 1) {
            setV(T, 0xC4 + 0x25, 0, 0);
            setV(T, 0xC4 + 0x31, 0, 0);
            g_want = {"ReportFrontendAudioEvent", "GetRandomNumberInRange"};
        } else if (script == 2) {
            setV(T, 0xC4 + 0x25, 0, 11);
            setV(T, 0xC4 + 0x31, 0, 3);
            setV(T, 0xC4 + 0x14, 3, 999);
            g_calls = 2;
            g_want = {"ReportFrontendAudioEvent"};
        } else if (script == 3) {
            setV(T, 0xC4 + 0x25, 0, 13);
            setV(T, 0x68, 3, 7);
            g_want = {"ReportFrontendAudioEvent"};
        } else if (script == 4) {
            g_pre.argPtr[0] = nullptr;
            g_pre.argI[0] = 0;
            setV(GB("userPause"), 0, 0, 1);
            g_want = {"[klaim]"};
            g_absent = {"ReportFrontendAudioEvent"};
        } else if (script == 5) {
            mutateAt("_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
                     {MP(T, 0xC4 + 0x25, 0, 0)});
            g_want = {"mutasi", "GetRandomNumberInRange"};
        } else if (script == 6) {
            reenterAt("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
            g_want = {"reentransi", "ReportFrontendAudioEvent"};
        } else return false;
        return true;
    }
    case 27: { // ChooseTalkRadioShow
        for (int i = 0; i < 280; ++i)
            setV(GB("musicHistory"), i, 0, -1);
        g_pre.statDefault = 0.0f;
        R("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", {0});
        if (script == 0) {
            g_want = {"GetStatValue", "GetRandomNumberInRange"};
        } else if (script == 1) {
            g_pre.statDefault = 1.0f;
            g_pre.statMap[0xB5] = 4.0f;
            R("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", {3});
            g_calls = 2;
            g_want = {"GetRandomNumberInRange"};
        } else if (script == 2) {
            // history[11][0] menabrak pilihan pertama
            g_pre.statMap[0x139] = 1.0f;
            setV(GB("musicHistory"), 11 * 20, 0, 13);
            R("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", {0, 1});
            g_want = {"GetRandomNumberInRange"};
        } else if (script == 3) {
            mutateAt("_ZN6CStats12GetStatValueEt",
                     {MP(GB("musicHistory"), 11 * 20, 0, 12)});
            R("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", {0, 1, 2});
            g_want = {"mutasi", "GetRandomNumberInRange"};
        } else if (script == 4) {
            reenterAt("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
            g_want = {"reentransi", "GetRandomNumberInRange"};
        } else return false;
        return true;
    }
    case 28: { // Streaming Play
        setVtable(T);
        setP(T, 0x08, 0);
        setV(0, 0x0C, 4, 12);
        setV(0, 0x10, 3, 2);
        setP(0, 0x18, 6);
        setF(T, 0x20, -6.0f);
        setV(T, 0x34, 0, 0);
        setP(T, 0x24048, 1);
        setVtable(1);
        g_pre.virtRet = {22050};
        setV(T, 0x24058, 3, -1);
        g_pre.argI[0] = 0; g_pre.argI[1] = 1; g_pre.argF[0] = 1.0f;
        if (script == 0) {
            g_want = {"VIRT5", "SetOriginalFrequency", "SetVolume",
                      "OALSource4Play"};
            g_absent = {"CancelFade", "alSourceStop"};
        } else if (script == 1) {
            setP(T, 0x24048, -2);
            g_want = {"[klaim]"};
            g_absent = {"VIRT5", "SetVolume"};
        } else if (script == 2) {
            setP(T, 0x08, -2);
            g_want = {"[klaim]"};
            g_absent = {"VIRT5"};
        } else if (script == 3) {
            setV(T, 0x24058, 3, -5);
            g_calls = 2;
            g_want = {"CancelFade", "UnqueueBuffers", "alSourceStop",
                      "OALSource4Play"};
        } else if (script == 4) {
            setV(T, 0x24058, 3, -7);
            mutateAt("_ZN15CAEAudioChannel20SetOriginalFrequencyEj",
                     {MP(T, 0x24058, 3, -5)});
            // batch37: status dibaca sesudah
            // SetOriginalFrequency (disasm 0x486158),
            // mutasi -7->-5 memicu CancelFade dua sisi.
            g_want = {"mutasi", "CancelFade", "OALSource4Play"};
        } else if (script == 5) {
            reenterAt("_ZN9OALSource9SetVolumeEf");
            g_want = {"reentransi", "OALSource4Play"};
        } else return false;
        return true;
    }
    case 29: { // Streaming SetFrequencyScalingFactor
        setVtable(T);
        setP(T, 0x08, 0);
        setV(0, 0x0C, 4, 12);
        setV(0, 0x10, 3, 1);
        setP(0, 0x18, 6);
        setV(6, 0x0C, 4, 99);
        setF(T, 0x20, -6.0f);
        setV(T, 0x2C, 4, 22050);
        setV(T, 0x30, 0, 1);
        setV(T, 0x24058, 3, -1);
        setV(GB("wasPlaylist"), 0, 0, 1);
        g_pre.argF[0] = 0.0f;
        if (script == 0) {
            R("_ZN15CAEAudioChannel15IsBufferPlayingEv", {1});
            R("_ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb", {1});
            g_want = {"IsBufferPlaying", "RequestFade"};
            g_absent = {"OALSource5Pause"};
        } else if (script == 1) {
            R("_ZN15CAEAudioChannel15IsBufferPlayingEv", {1});
            R("_ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb", {0});
            g_calls = 2;
            g_want = {"RequestFade", "OALSource5Pause"};
        } else if (script == 2) {
            R("_ZN15CAEAudioChannel15IsBufferPlayingEv", {0});
            g_want = {"IsBufferPlaying"};
            g_absent = {"RequestFade"};
        } else if (script == 3) {
            g_pre.argF[0] = 0.5f;
            g_want = {"SetFrequency"};
            g_absent = {"ObtainSource", "OALSource4Play"};
        } else if (script == 4) {
            g_pre.argF[0] = 2.0f;
            setV(T, 0x24058, 3, -7);
            g_want = {"SetFrequency", "SetVolume", "ObtainSource",
                      "alSourcei", "OALSource4Play"};
        } else if (script == 5) {
            g_pre.argF[0] = 1.0f;
            setV(T, 0x24058, 3, -7);
            setV(0, 0x10, 3, 2);
            mutateAt("_ZN15CAEAudioChannel12SetFrequencyEj",
                     {MP(0, 0x10, 3, 1)});
            g_want = {"mutasi", "alSourcei"};
        } else if (script == 6) {
            g_pre.argF[0] = 1.0f;
            setV(T, 0x24058, 3, -7);
            reenterAt("_ZN9OALSource12ObtainSourceEv");
            g_want = {"reentransi", "OALSource4Play"};
        } else return false;
        return true;
    }
    case 30: { // StreamThread Initialise, channel OBJ0
        argObj(0, 0);
        setVtable(0);
        R("_ZN19CAEStreamingChannel17GetPlayingTrackIDEv", {7});
        R("_ZN19CAEStreamingChannel16GetActiveTrackIDEv", {8});
        g_pre.virtRet = {1234, 5678}; // GetPlayTime, GetLength
        P("_Z18OS_SemaphoreCreatev", {4});
        P("_Z14OS_MutexCreatePKc", {5, 6});
        P("_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority", {7});
        if (script == 0) {
            g_want = {"GetPlayingTrackID", "VIRT4", "GetActiveTrackID",
                      "VIRT5", "OS_SemaphoreCreate", "StreamMutex",
                      "StreamPauseMutex", "OS_ThreadLaunch", "TrackLoaderC1",
                      "TrackLoader10Initialise", "[klaim](ret=1"};
        } else if (script == 1) {
            g_pre.argPtr[0] = nullptr;
            g_calls = 2;
            g_want = {"[klaim](ret=1"};
            g_absent = {"OS_ThreadLaunch", "VIRT4"};
        } else if (script == 2) {
            mutateAt("_Z14OS_MutexCreatePKc", {MP(T, 0x30, 0, 0)});
            g_want = {"mutasi", "[klaim](ret=0"};
        } else if (script == 3) {
            reenterAt("_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority");
            g_want = {"reentransi", "TrackLoaderC1"};
        } else return false;
        return true;
    }
    case 31: { // StreamThread Start
        setP(T, 0x10, 4);
        setV(T, 0x31, 0, 0);
        if (script == 0) {
            g_want = {"OS_SemaphorePost"};
        } else if (script == 1) {
            setP(T, 0x10, -2);
            g_calls = 2;
            g_want = {"OS_SemaphorePost"};
        } else if (script == 2) {
            mutateAt("_Z16OS_SemaphorePostPv", {MP(T, 0x31, 0, 0)});
            g_want = {"mutasi", "OS_SemaphorePost"};
        } else if (script == 3) {
            reenterAt("_Z16OS_SemaphorePostPv");
            g_want = {"reentransi", "OS_SemaphorePost"};
        } else return false;
        return true;
    }
    case 32: { // StreamThread PlayTrack
        setP(T, 0x08, 4);
        setP(T, 0x20, 0);
        setVtable(0);
        g_pre.virtRet = {100};
        R("_Z14IsRemovedTracki", {0});
        g_pre.argI[0] = 42; g_pre.argI[1] = 43; g_pre.argI[2] = 500;
        g_pre.argI[3] = 3; g_pre.argI[4] = 1; g_pre.argI[5] = 0;
        if (script == 0) {
            g_want = {"IsRemovedTrack", "OS_MutexObtain", "VIRT4",
                      "OS_MutexRelease"};
            g_absent = {"VIRT8"};
        } else if (script == 1) {
            R("_Z14IsRemovedTracki", {1});
            g_want = {"IsRemovedTrack"};
            g_absent = {"OS_MutexObtain"};
        } else if (script == 2) {
            g_pre.virtRet = {-2, 0};
            g_calls = 2;
            g_want = {"VIRT4", "VIRT8"};
        } else if (script == 3) {
            mutateAt("_Z14OS_MutexObtainPv", {MP(T, 0x38, 4, 999)});
            g_want = {"mutasi", "VIRT4"};
        } else if (script == 4) {
            reenterAt("_Z14OS_MutexObtainPv");
            g_want = {"reentransi", "OS_MutexRelease"};
        } else return false;
        return true;
    }
    case 33: case 34: case 35: case 36: {
        // Vehicle bersama
        setVtable(T);
        setVtable(0); // entity: virt26 GetAircraftNearPosition
        setP(T, 0x08, 0);
        setP(0, 0x18, 2);
        setF(2, 0x30, 1.0f); setF(2, 0x34, 2.0f); setF(2, 0x38, 3.0f);
        setF(0, 0x08, 4.0f); setF(0, 0x0C, 5.0f); setF(0, 0x10, 6.0f);
        setV(T, 0x94, 0, 0); // type
        setV(T, 0xBD, 0, 0); // state
        setV(T, 0xBE, 0, 3); // gear
        setV(T, 0xC6, 1, 0); // rain count
        setF(T, 0xEC, -9.0f);
        setV(T, 0xF2, 1, 42);
        for (int i = 0; i < 12; ++i)
            setP(T, 0xF8 + i * 0x10 + 8, -2);
        setP(T, 0x1D0, -2); setP(T, 0x1E0, -2); setP(T, 0x1F0, -2);
        setP(T, 0x200, -2); setP(T, 0x210, -2);
        setP(T, 0x218, -2); setP(T, 0x220, -2);
        setV(T, 0x1CA, 1, -1);
        setV(T, 0x1F8, 1, -1);
        setV(T, 0x1BC, 1, 111);
        setV(T, 0x1BE, 1, 100);
        setP(GB("eventVolumes"), 0, 7);
        for (int i = 0; i < 256; ++i) setV(7, i, 0, (i % 20) - 10);
        setF(GB("underWater"), 0, 0.0f);
        if (claimId == 33) { // UpdateParameters
            argObj(0, 6);
            setV(6, 0x18, 3, 50);
            setP(6, 0x10, 3);
            setF(3, 0x74, 0.5f); setF(3, 0x78, 0.0f); setF(3, 0x7C, 0.0f);
            g_pre.argI[0] = 100;
            if (script == 0) {
                g_want = {"SetPosition"};
                g_absent = {"StopSound"};
            } else if (script == 1) {
                setV(6, 0x18, 3, 99);
                setF(GB("underWater"), 0, 0.75f);
                g_want = {"SetPosition", "StopSound"};
            } else if (script == 2) {
                setV(6, 0x18, 3, 99);
                g_pre.argI[0] = -1;
                g_want = {"[klaim]"};
                g_absent = {"SetPosition", "StopSound"};
            } else if (script == 3) {
                setV(6, 0x18, 3, 0x5D);
                g_want = {"AudioLog10"};
                g_absent = {"SetPosition"};
            } else if (script == 4) {
                setV(6, 0x18, 3, 0x5D);
                setP(6, 0x10, -2);
                g_want = {"[klaim]"};
                g_absent = {"AudioLog10"};
            } else if (script == 5) {
                g_pre.argI[0] = -1;
                setP(T, 0x1D0, 6);
                setP(T, 0xF8 + 4 * 0x10 + 8, 6);
                g_calls = 2;
                g_want = {"[klaim]"};
                g_absent = {"SetPosition"};
            } else if (script == 6) {
                setV(T, 0x94, 0, 4);
                setP(T, 0xF8 + 3 * 0x10 + 8, 6);
                g_pre.virtOutVec = true;
                g_want = {"VIRT26", "SetPosition"};
            } else if (script == 7) {
                setP(T, 0xF8 + 4 * 0x10 + 8, 6);
                mutateAt("_ZN8CAESound11SetPositionE7CVector",
                         {MP(T, 0x1BC, 1, 222)});
                g_want = {"mutasi", "SetPosition"};
            } else if (script == 8) {
                reenterAt("_ZN8CAESound11SetPositionE7CVector");
                g_want = {"reentransi", "SetPosition"};
            } else return false;
            return true;
        }
        if (claimId == 34) { // RequestBankSlot
            for (int i = 0; i < 10; ++i) {
                setV(GB("dummySlots"), i * 4, 1, 100 + i);
                setV(GB("dummySlots"), i * 4 + 2, 1, 0);
            }
            setV(GB("nextDummy"), 0, 1, 0);
            g_pre.argI[0] = 42;
            if (script == 0) {
                g_want = {"CancelSoundsInBankSlot", "LoadSoundBank",
                          "[klaim](ret=7"};
            } else if (script == 1) {
                setV(GB("dummySlots"), 3 * 4, 1, 42);
                setV(GB("dummySlots"), 3 * 4 + 2, 1, 2);
                g_calls = 2;
                g_want = {"[klaim](ret=10"};
                g_absent = {"CancelSoundsInBankSlot"};
            } else if (script == 2) {
                for (int i = 0; i < 10; ++i)
                    setV(GB("dummySlots"), i * 4 + 2, 1, 1);
                g_want = {"[klaim](ret=-1"};
                g_absent = {"LoadSoundBank"};
            } else if (script == 3) {
                setV(GB("nextDummy"), 0, 1, 8);
                setV(GB("dummySlots"), 8 * 4 + 2, 1, 1);
                setV(GB("dummySlots"), 9 * 4 + 2, 1, 1);
                g_want = {"[klaim](ret=7", "LoadSoundBank"};
            } else if (script == 4) {
                mutateAt("_ZN15CAESoundManager22CancelSoundsInBankSlotEsh",
                         {MP(GB("dummySlots"), 2, 1, 9)});
                g_want = {"mutasi", "LoadSoundBank"};
            } else if (script == 5) {
                reenterAt("_ZN16CAEAudioHardware13LoadSoundBankEts");
                g_want = {"reentransi", "LoadSoundBank"};
            } else return false;
            return true;
        }
        if (claimId == 35) { // JustGotOutOfVehicleAsDriver
            setV(GB("timerMs"), 0, 4, 50000);
            setP(GB("playerDriver"), 0, 0);
            setP(T, 0xF8 + 8, 4);            // engine0
            setP(T, 0xF8 + 2 * 0x10 + 8, 5); // engine2
            setP(T, 0xF8 + 4 * 0x10 + 8, 6); // engine4 AC
            setV(6, 0x7C, 1, 1000);          // m_nLength
            setP(T, 0x200, 8);               // reverse ptr
            setV(T, 0x1F8, 1, 7);            // reverse ID
            if (script == 0) {
                setV(T, 0xBD, 0, 6);
                g_want = {"SetIndividualEnvironment", "StopSound",
                          "CAESoundD1"};
            } else if (script == 1) {
                setV(T, 0x94, 0, 1);
                setV(T, 0xBD, 0, 3);
                setV(T, 0x1F8, 1, -1);
                g_calls = 2;
                g_want = {"StopSound", "CAESoundD1"};
            } else if (script == 2) {
                setV(T, 0x94, 0, 5);
                g_want = {"StopSound"};
                g_absent = {"CAESoundD1", "IsSoundBankLoaded"};
            } else if (script == 3) {
                setV(T, 0x94, 0, 8);
                setV(T, 0x1CA, 1, 3);
                setV(T, 0x228 + 0xA0, 2, 1);
                R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts", {1});
                g_want = {"IsSoundBankLoaded",
                          "TwinLoopSoundEntity18StopSoundAndForget",
                          "CAESoundD1"};
            } else if (script == 4) {
                setV(T, 0x94, 0, 9);
                g_want = {"[klaim]"};
                g_absent = {"StopSound", "CAESoundD1"};
            } else if (script == 5) {
                mutateAt("_ZN8CAESound24SetIndividualEnvironmentEtt",
                         {MP(T, 0xBD, 0, 9)});
                g_want = {"mutasi", "StopSound"};
            } else if (script == 6) {
                reenterAt("_ZN8CAESoundD1Ev");
                g_want = {"reentransi", "CAESoundD1"};
            } else return false;
            return true;
        }
        // claimId 36 ProcessRainOnVehicle
        argObj(0, 1);
        setF(GB("rainVolume"), 0, -12.0f);
        R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts", {1});
        R("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", {13});
        P("_ZN15CAESoundManager15RequestNewSoundEP8CAESound", {6});
        if (script == 0) {
            setV(T, 0xC6, 1, 2);
            g_want = {"IsSoundBankLoaded", "GetRandomNumberInRange",
                      "Initialise", "RequestNewSound"};
        } else if (script == 1) {
            setV(T, 0xC6, 1, 0);
            g_calls = 2;
            g_want = {"IsSoundBankLoaded"};
            g_absent = {"RequestNewSound"};
        } else if (script == 2) {
            R("_ZN16CAEAudioHardware17IsSoundBankLoadedEts", {0});
            g_want = {"IsSoundBankLoaded"};
            g_absent = {"GetRandomNumberInRange"};
        } else if (script == 3) {
            setF(GB("rainVolume"), 0, -100.0f);
            g_want = {"IsSoundBankLoaded"};
            g_absent = {"RequestNewSound"};
        } else if (script == 4) {
            setV(T, 0xC6, 1, 2);
            mutateAt("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
                     {MP(T, 0xC6, 1, 99)});
            g_want = {"mutasi", "RequestNewSound"};
        } else if (script == 5) {
            setV(T, 0xC6, 1, 2);
            reenterAt("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
            g_want = {"reentransi", "RequestNewSound"};
        } else return false;
        return true;
    }
    default:
        break;
    }
    return false;
}

} // namespace batch_audio

DT_TEST(batch_audio, ba_bank_loading_thread, "_Z17BankLoadingThreadPv") {
    batch_audio::runClaim(c, 0); // _Z17BankLoadingThreadPv 0x3377D8
}
DT_TEST(batch_audio, ba_mp3_initialise, "_ZN16CAEMP3BankLoader10InitialiseEv") {
    batch_audio::runClaim(c, 1); // 0x337BD0
}
DT_TEST(batch_audio, ba_mp3_service, "_ZN16CAEMP3BankLoader7ServiceEv") {
    batch_audio::runClaim(c, 2); // 0x337F74
}
DT_TEST(batch_audio, ba_load_task_load, "_ZN8LoadTask4LoadEv") {
    batch_audio::runClaim(c, 3); // 0x3388E0
}
DT_TEST(batch_audio, ba_load_task_try, "_ZN8LoadTask12TryLoadSoundEiR9SoundData") {
    batch_audio::runClaim(c, 4); // 0x338A7C
}
DT_TEST(batch_audio, ba_oal_service, "_Z10OALServicev") {
    batch_audio::runClaim(c, 5); // 0x339C5C
}
DT_TEST(batch_audio, ba_oal_buffer_ctor_c1, "_ZN9OALBufferC1EPvjjj") {
    batch_audio::runClaim(c, 6); // 0x339DE8
}
DT_TEST(batch_audio, ba_oal_buffer_ctor_c2, "_ZN9OALBufferC2EPvjjj") {
    batch_audio::runClaim(c, 7); // 0x339DE8
}
DT_TEST(batch_audio, ba_oal_buffer_preloop_c1, "_ZN9OALBufferC1EPvjS0_jjj") {
    batch_audio::runClaim(c, 8); // 0x339E88
}
DT_TEST(batch_audio, ba_oal_buffer_preloop_c2, "_ZN9OALBufferC2EPvjS0_jjj") {
    batch_audio::runClaim(c, 9); // 0x339E88
}
DT_TEST(batch_audio, ba_oal_buffer_dtor_d1, "_ZN9OALBufferD1Ev") {
    batch_audio::runClaim(c, 10); // 0x339FEC
}
DT_TEST(batch_audio, ba_oal_buffer_dtor_d2, "_ZN9OALBufferD2Ev") {
    batch_audio::runClaim(c, 11); // 0x339FEC
}
DT_TEST(batch_audio, ba_oal_source_unqueue, "_ZN9OALSource14UnqueueBuffersEv") {
    batch_audio::runClaim(c, 12); // 0x33A274
}
DT_TEST(batch_audio, ba_oal_source_obtain, "_ZN9OALSource12ObtainSourceEv") {
    batch_audio::runClaim(c, 13); // 0x33A378
}
DT_TEST(batch_audio, ba_hw_init_listener, "_ZN16CAEAudioHardware18InitOpenALListenerEv") {
    batch_audio::runClaim(c, 14); // 0x46C9F8
}
DT_TEST(batch_audio, ba_hw_terminate, "_ZN16CAEAudioHardware9TerminateEv") {
    batch_audio::runClaim(c, 15); // 0x46CAD4
}
DT_TEST(batch_audio, ba_hw_rescale, "_ZN16CAEAudioHardware21RescaleChannelVolumesEv") {
    batch_audio::runClaim(c, 16); // 0x46CC48
}
DT_TEST(batch_audio, ba_hw_play_sound, "_ZN16CAEAudioHardware9PlaySoundEstttssf") {
    batch_audio::runClaim(c, 17); // 0x46D040
}
DT_TEST(batch_audio, ba_hw_beat_info, "_ZN16CAEAudioHardware11GetBeatInfoEP9tBeatInfo") {
    batch_audio::runClaim(c, 18); // 0x46D400
}
DT_TEST(batch_audio, ba_speech_stop, "_ZN23CAEPedSpeechAudioEntity17StopCurrentSpeechEv") {
    batch_audio::runClaim(c, 19); // 0x475DC8
}
DT_TEST(batch_audio, ba_speech_load_play, "_ZN23CAEPedSpeechAudioEntity17LoadAndPlaySpeechEj") {
    batch_audio::runClaim(c, 20); // 0x4769EC
}
DT_TEST(batch_audio, ba_speech_update, "_ZN23CAEPedSpeechAudioEntity16UpdateParametersEP8CAESounds") {
    batch_audio::runClaim(c, 21); // 0x476F88
}
DT_TEST(batch_audio, ba_speech_service, "_ZN23CAEPedSpeechAudioEntity7ServiceEv") {
    batch_audio::runClaim(c, 22); // 0x477198
}
DT_TEST(batch_audio, ba_speech_cj_dressed, "_ZN23CAEPedSpeechAudioEntity26IsCJDressedInForGangSpeechEv") {
    batch_audio::runClaim(c, 23); // 0x4783DC
}
DT_TEST(batch_audio, ba_speech_play_loaded, "_ZN23CAEPedSpeechAudioEntity15PlayLoadedSoundEv") {
    batch_audio::runClaim(c, 24); // 0x478E2C
}
DT_TEST(batch_audio, ba_radio_mission_stats, "_ZN20CAERadioTrackManager27CheckForMissionStatsChangesEv") {
    batch_audio::runClaim(c, 25); // 0x47BBB0
}
DT_TEST(batch_audio, ba_radio_stop, "_ZN20CAERadioTrackManager9StopRadioEP21tVehicleAudioSettingsh") {
    batch_audio::runClaim(c, 26); // 0x47EB78
}
DT_TEST(batch_audio, ba_radio_choose_talk, "_ZN20CAERadioTrackManager19ChooseTalkRadioShowEv") {
    batch_audio::runClaim(c, 27); // 0x4800B4
}
DT_TEST(batch_audio, ba_streaming_play, "_ZN19CAEStreamingChannel4PlayEsaf") {
    batch_audio::runClaim(c, 28); // 0x486104
}
DT_TEST(batch_audio, ba_streaming_set_freq, "_ZN19CAEStreamingChannel25SetFrequencyScalingFactorEf") {
    batch_audio::runClaim(c, 29); // 0x486798
}
DT_TEST(batch_audio, ba_stream_thread_init, "_ZN15CAEStreamThread10InitialiseEP19CAEStreamingChannel") {
    batch_audio::runClaim(c, 30); // 0x486A98
}
DT_TEST(batch_audio, ba_stream_thread_start, "_ZN15CAEStreamThread5StartEv") {
    batch_audio::runClaim(c, 31); // 0x486C38
}
DT_TEST(batch_audio, ba_stream_thread_play_track, "_ZN15CAEStreamThread9PlayTrackEjijcbb") {
    batch_audio::runClaim(c, 32); // 0x486FE0
}
DT_TEST(batch_audio, ba_vehicle_update, "_ZN21CAEVehicleAudioEntity16UpdateParametersEP8CAESounds") {
    batch_audio::runClaim(c, 33); // 0x48887C
}
DT_TEST(batch_audio, ba_vehicle_request_bank, "_ZN21CAEVehicleAudioEntity15RequestBankSlotEs") {
    batch_audio::runClaim(c, 34); // 0x488C94
}
DT_TEST(batch_audio, ba_vehicle_just_got_out, "_ZN21CAEVehicleAudioEntity27JustGotOutOfVehicleAsDriverEv") {
    batch_audio::runClaim(c, 35); // 0x48AC60
}
DT_TEST(batch_audio, ba_vehicle_rain, "_ZN21CAEVehicleAudioEntity20ProcessRainOnVehicleER14cVehicleParams") {
    batch_audio::runClaim(c, 36); // 0x48BC1C
}
