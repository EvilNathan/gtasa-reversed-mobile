// Differential A/B wave 65: upgrade parsial gelombang 35 --
// cluster CAERadioTrackManager 8 simbol terkecil (5.212 byte:
// StartRadio(tVehicleAudioSettings*),
// CheckForStationRetuneDuringPause,
// StartRadio(int8,int8,float,uint8), UpdateRadioVolumes,
// CheckForStationRetune, CheckForTrackConcatenation,
// DisplayRadioStationName, Reset).
// HEAD bf65621 (wave64), verified 12.636/18.265.
//
// Asal parsial: proposals/worldaudio/09-audio-radio-stream-
// bank.md memberi kedelapannya parsial (global radio/engine/
// hardware/kamera/timer hidup, rand/probabilitas, CFont,
// file/settings). Alasan itu gugur dengan perekam GOT pola
// wave37-64: 52 sink wajib + 2 sink opsional (ctor CRGBA
// C1/C2, senyap) diganti perekam preset/queue lewat slot GOT
// di kedua DSO (kandidat nama mangled ledger + awalan "rev_"
// untuk sisi rev; semua slot yang ditemukan dipatch), dan 23
// global data (CTimer pause/time, CClock + daysInMonth,
// TheCamera, AEAudioHardware, AudioEngine, s_bForceAudible,
// FrontEndMenuManager, RsGlobal, HudColour,
// MobileSettings::settings, 4 history radio, special DJ
// banter pending/index, CGame::currArea) dialihkan lewat
// slot GOT-nya ke storage fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Helper se-class yang bukan
// klaim file ini (IsRadioOn, IsVehicleRadioActive,
// GetRadioStationName, StartRadio 4-arg saat dipanggil dari
// case lain, StopRadio, ResetStatistics) juga sink perekam,
// bukan dijalankan asli. PENGECUALIAN batch34 cluster D:
// QueueUpTracksForStation, ChooseIdentIndex,
// TrackRadioStation, ChooseTracksForStation slot GOT-nya
// absen di orig (direct-bl se-TU; TERAMATI relokasi ELF,
// dua yang terakhir di luar daftar fail-massal) --
// keempatnya BUKAN sink lagi, kedua sisi menjalankan
// aslinya atas radio fabrikasi + history/special/currArea
// ter-redirect, dengan sub-sink perekam
// GetRandomNumberInRange, ResolveProbability,
// LaRiotsActiveHere, ForecastWeather, GetStatValue untuk
// men-steer jalur Choose*Index secara deterministik
// (preset random wajib in-range tabel). Konsekuensi
// dinyatakan: tabel gRadio* tiap DSO ikut teruji;
// station 12 Queue type4 membaca tabel di luar dimensi
// [12] (numTracks/music/intro/outro row 12) dan adjacency
// .data orig vs rev berbeda TERAMATI, jadi skrip
// station12 diperkirakan log-beda pada rerun -- itu
// temuan rev (dimensi tabel), bukan ditutupi adapter. Tidak ada engine/hardware/kamera/pad/font/vehicle
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (radio 0x370, requested+0x88/active+0xC4
// tRadioSettings 0x3C, tracking+0x100 stride 0x2C,
// tVehicleAudioSettings 0x24 RadioStation+0x1A/RadioType+0x1B,
// vehicle type+0x738, TheCamera wide+0x43/speed+0x128,
// RsGlobal w+0x8/h+0xC, FrontEndMenuManager+0x80,
// MobileSettings+0x218). Semantik perekam yang memutasi
// dinyatakan eksplisit:
// GetPositionRelativeToCamera perekam menulis vektor preset
// ke out, CHudColours::GetRGBA perekam menulis byte preset
// ke out-param, ctor CRGBA perekam menulis 4 byte argumennya
// tanpa log (inlining ctor di salah satu sisi tidak boleh
// menggagalkan case; byte-nya tetap terverifikasi di
// SetDropColor). Perekam lain hanya mencatat / mengembalikan
// queue preset. Perilaku di seberang sink (isi engine/
// hardware/font/choose-track sungguhan, posisi kamera
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-64 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate, png_image,
// mpg123, OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped/Models, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init,
// loader Init_overlay, sisa CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio besar,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// DoFade/AppEvent/Pump/TemporaryFPS, MaterialUpdateUVAnimCB,
// LoadPedStats, CloseFile gate, SurfaceInfos/UserDisplay/
// FileMgrInit/PedStatsInit, GetNearestDistance, SetupLighting,
// LoadIniFile/PlaceNameProcess, Render_BeforeClouds,
// PlayerSkin/Skidmarks Shutdown gate, RemoveRefsForAtomic,
// ShCam CB, DeleteMarkerObject. (CFont/CRGBA/HudColour di
// sini hanya sink perekam DisplayRadioStationName, bukan
// klaim cluster CFont; AEAudioHardware/AudioEngine hanya
// global fabrikasi + sink perekam, bukan klaim
// CAEAudioHardware; CAEVehicleAudioEntity hanya sink
// StaticGetPlayerVehicleAudioSettingsForRadio.)
// Pembanding termurah dinilai ulang dari ledger: subset 8
// simbol terkecil per class (>=8 sisa, tanpa D0, di luar
// daftar hindari) berikutnya sesudah wave64 adalah cluster
// ini 8/5.212 (336+544+568+676+736+740+772+840); semua
// class yang lebih murah (CPostEffects 440, CClumpModelInfo
// callback 576, CWaterLevel 960, CEntity 1.180, CRenderer
// 1.432, CEventHandler 1.612, CWorld 1.720, CPlantMgr
// 2.524) masuk daftar hindari, dan sisa Audio di luar
// daftar hindari sudah diambil wave64.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.729 baris / 1.705 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.721 baris / 1.697 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w65_radio_start_set  StartRadio(tVehicleAudioSettings*) 0x47EA28
//   w65_radio_retune_pause CheckForStationRetuneDuringPause 0x47B990
//   w65_radio_start4     StartRadio(int8,int8,float,uint8) 0x47DC90
//   w65_radio_volumes    UpdateRadioVolumes 0x47D280
//   w65_radio_retune     CheckForStationRetune 0x47C960
//   w65_radio_concat     CheckForTrackConcatenation 0x47D524
//   w65_radio_display    DisplayRadioStationName 0x47F29C
//   w65_radio_reset      Reset 0x47D808
//
// Cakupan cabang:
// - StartRadio(settings): RadioType 1/2/4/-1 no-op tanpa
//   sink; type 3 -> StartRadio(0,bass,flag 0); type 0 tanpa
//   auto-retune (toggle mati, last -1/0/13/sama station,
//   waktu lewat 60 dtk, exit-days negatif, jam game >5)
//   -> StartRadio(RadioStation,...); auto-retune penuh ->
//   event 0x22 lalu StartRadio(last,...); batas waktu tepat
//   exit+60000 dan jam tepat 5 tetap auto; wrap bulan
//   (daysInMonth bulan sebelumnya, termasuk Januari).
// - CheckForStationRetuneDuringPause: active 0 + IsRadioOn
//   -> return; retune 13 -> event 0x26+0x23, pause+radio-on+
//   active 13 -> tracking[13] stopped=pause-time, retune=-1;
//   selain itu SetupOffSettings dari bass active, pending=1,
//   status <=2 -> 3 (status 3/negatif utuh), tracking[13]
//   stopped=-1; retune negatif -> return sesudah gate awal;
//   retune 5 active 13 -> event 0x25, active=-1, event 0x22;
//   active lain -> AudioEngine::StopRadio(null,1), event
//   0x22; StartRadio hanya bila pause-time > retuneTime+700
//   (batas sama tidak start), lalu retune=-1.
// - StartRadio 4-arg: pause + radio-on + active==clamped ->
//   playDuringPause=1, tracking[station].started=pause-time,
//   return; station>12 -> off-settings; ambience aktif +
//   pause -> StopAmbienceTrack(0) lanjut; ambience aktif +
//   override -> event 0x23 return tanpa pending; override
//   mati lanjut; tracking stopped<0 -> ChooseTracks +
//   PlayTime=random(0,300000); stopped>=0 + TrackRadioStation
//   1 -> tanpa choose/random; TrackRadioStation 0 -> choose;
//   pending=1, status <=2 -> 3 (3/7/negatif utuh),
//   tracking[requested].started=-1.
// - UpdateRadioVolumes: pause+playDuringPause -> -4 tanpa
//   slow-motion/ambience; slow-motion -> -100; widescreen
//   -> -16; effects/music <=0 tanpa duck; force-audible
//   duck; misi finished/event 0xFFFF dilewati dua slot;
//   posisi null duck; jarak <=15 duck, >15 tidak; ducking
//   clamp 0, release-step dan clamp release; ambience-radio
//   -20 (tidak di cabang pause); bass-enhance setting 2
//   +1,5 / 1 -2 / lain 0 / enhance mati; handle terpotong
//   int16 di SetChannelVolume.
// - CheckForStationRetune: active 0 return sebelum
//   retuneStarted dibersihkan; input tidak aktif -> hanya
//   retuneStarted=0; cutscene status !=0 / settings null /
//   RadioType 1/2/3/4 melewati input; script-retune, Next,
//   Last (ConditionSatisfied 0x40, prev=retunes, display=1,
//   lastRetune=time, retuneStarted=1); retunes+prev 0
//   return; wrap station <=0 +13 / >13 -13; station 12
//   diskip searah retunes; station 13 -> StopRadio(self,
//   null,0)+event 0x26+0x23+StartRadio(13)+pending bersih;
//   active 13 -> event 0x25+active=-1, selain itu StopRadio;
//   event 0x22; delay kamera >0,9 -> 4000 selain itu 2000;
//   StartRadio hanya bila time > lastRetune+1500 dan
//   > lastPlay+delay (batas sama tidak start).
// - CheckForTrackConcatenation: activeID != TrackIDs[1] /
//   TrackIDs[1] negatif return tanpa geser; geser antrean
//   penuh (ID/type/music-index, previous, ekor -1/6/-1);
//   oldID2 != -1 langsung PlayTrack; station 12 frontend
//   menyala / probabilitas 0,17 gagal -> Queue type4 x2,
//   probabilitas lolos -> type1+4+4; station 0 -> Queue
//   type2; tracksSince<=1 + prob lolos -> ident (valid:
//   TrackIDs[1]=ident,index 2; -1: index tetap) + Queue
//   type3; prob pertama gagal / tracksSince>1 -> ident
//   opsional + Queue type2, gagal -> Queue type1; type
//   di luar 3..5 -> Queue type3; PlayTrack(track0,track1,0,
//   flags,type0==7,type1==7).
// - DisplayRadioStationName: pause / widescreen return;
//   vehicle null (1 lookup); type 10 (2 lookup); type 6
//   (3 lookup); display-flag + radio aktif -> flag bersih,
//   end=time+2500; flag + tidak aktif end utuh; time>=end
//   return; station requested+retunes==12 diskip retunes
//   lagi, ==0 return, <=0 +13, >13 -13; urutan CFont penuh
//   dengan RsGlobal w/h, scale h/448*0,9, warna index 9
//   bila retunes/prev nonzero selain itu 7, x=100 bila
//   aspect>1,9 selain itu 0, y=min(h-20h/448, h-GetHeight),
//   PrintString(x,y,name), RenderFontBuffer.
// - Reset: listen-times disalin dari list perekam; 4
//   history semua -1; tracking 14 station default (OldTrack
//   IDs[0]=0 quirk); requested queue reset, PlayTime/length
//   0, flags 2, station=random(1,13), bass setting 0,
//   BassFactor requested TIDAK direset (quirk) dan active
//   menyalin requested utuh; pending/prev/waktu 0, flag
//   ready/playDuringPause/pausedLast/retuneStarted 0, exit
//   days/hours/station/retune/script -1, bass-enhance 1,
//   special pending 3/index -1, ducking 0; ResetStatistics
//   dipanggil; auto-retune = (uint8)MobileSettings+0x218
//   (0/1/0x101->1/0x100->0); handle/status/numInvalid/
//   lastRadioMode utuh.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-53 sink wajib + 22 global di kedua
// DSO dan nama slot rev-nya belum terverifikasi tanpa run;
// ABI CRGBA by-value (invisible reference) dan
// GetRGBA out-param mengikuti catatan source reversed.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave65 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) { return std::to_string(v); }
std::string fbits(float f) {
    uint32_t b;
    std::memcpy(&b, &f, sizeof b);
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08X", b);
    return buf;
}
float bitsf(uint32_t b) {
    float f;
    std::memcpy(&f, &b, sizeof f);
    return f;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

enum {
    kStationChangePending = 0x00,
    kDisplayNewStation = 0x01,
    kReadyToRetune = 0x02,
    kPlayDuringPause = 0x03,
    kUseBassEnhance = 0x04,
    kPausedLastFrame = 0x05,
    kRetuneStarted = 0x06,
    kUseAutoRetune = 0x07,
    kTracksSince = 0x08,       // int8[14]
    kLastExitDays = 0x16,
    kLastExitHours = 0x17,
    kListenTimes = 0x18,       // int32[14]
    kLastRetuneTime = 0x50,
    kDisplayEndTime = 0x54,
    kLastExitTime = 0x58,
    kRetuneTime = 0x5C,
    kLastPlayStartTime = 0x60,
    kHandle = 0x64,
    kRadioStatus = 0x68,
    kRetunesPending = 0x6C,
    kPrevRetunesPending = 0x70,
    kLastVehicleStation = 0x74,
    kRetuneStation = 0x78,
    kScriptRetuneStation = 0x7C,
    kDuckVolume = 0x80,
    kDuckStep = 0x84,
    kRequested = 0x88,         // tRadioSettings
    kActive = 0xC4,            // tRadioSettings
    kTracking = 0x100,         // tRadioStationTracking[14]
    kTrackingStride = 0x2C,
    kNumInvalid = 0x368,
    kLastRadioMode = 0x36C,
    // tRadioSettings
    kSetTrackIDs = 0x00,       // int32[5]
    kSetPlayingID = 0x14,
    kSetPreviousID = 0x18,
    kSetPlayTime = 0x1C,
    kSetTrackLength = 0x20,
    kSetTrackFlags = 0x24,
    kSetStation = 0x25,
    kSetBassSetting = 0x26,
    kSetBassFactor = 0x28,
    kSetTrackTypes = 0x2C,     // int8[5]
    kSetPlayingType = 0x31,
    kSetPreviousType = 0x32,
    kSetMusicIndices = 0x33,   // int8[5]
    kSetPlayingMusicIndex = 0x38,
    kSetPreviousMusicIndex = 0x39,
    // tRadioStationTracking
    kTrkPeriods = 0x00,        // int32[3]
    kTrkStarted = 0x0C,
    kTrkStopped = 0x10,
    kTrkOldPlayTime = 0x14,
    kTrkOldIDs = 0x18,         // int32[3]
    kTrkOldTypes = 0x24,       // int8[3]
    kTrkClockDays = 0x27,
    kTrkClockHours = 0x28,
    // tVehicleAudioSettings
    kVehBassSetting = 0x06,
    kVehBassFactor = 0x08,
    kVehRadioStation = 0x1A,
    kVehRadioType = 0x1B,
    kVehicleType = 0x738,
    kCameraWide = 0x43,
    kCameraSpeed = 0x128,
    kRsWidth = 0x8,
    kRsHeight = 0xC,
    kFrontEndByte = 0x80,
    kMobileAutoRetune = 0x218,
};

struct Fixture {
    alignas(16) unsigned char radio[0x370];
    alignas(16) unsigned char settings[0x24];
    alignas(16) unsigned char vehicle[0x740];
    alignas(16) unsigned char pad[0x40];
    alignas(16) unsigned char pos[0x10];
    alignas(16) uint16_t name[16];
    alignas(16) int32_t listenList[14];
    alignas(16) unsigned char camera[0x140];
    alignas(16) unsigned char rsGlobal[0x20];
    alignas(16) unsigned char frontEnd[0x90];
    alignas(16) unsigned char mobile[0x220];
    alignas(16) unsigned char hardware[0x40];
    alignas(16) unsigned char engine[0x40];
    alignas(16) unsigned char hudColour[0x20];
    alignas(16) int8_t musicHist[14][20];
    alignas(16) int32_t identHist[14][8];
    alignas(16) int32_t advertHist[14][40];
    alignas(16) int32_t djHist[14][15];
    uint8_t daysInMonth[12];
    uint8_t userPause = 0;
    uint8_t codePause = 0;
    uint32_t timeMs = 0;
    uint32_t timePauseMs = 0;
    uint8_t clockMonths = 0;
    uint8_t clockDays = 0;
    uint8_t clockHours = 0;
    uint8_t forceAudible = 0;
    int8_t specialPending = 0;
    int8_t specialIndex = 0;
    int32_t currArea = 0;
};
Fixture g_fix[2];
int g_side = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
    };
    const Range ranges[] = {
        {F.radio, sizeof F.radio, "RADIO"},
        {F.settings, sizeof F.settings, "SETTINGS"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.pad, sizeof F.pad, "PAD"},
        {F.pos, sizeof F.pos, "POS"},
        {reinterpret_cast<const unsigned char*>(F.name),
         sizeof F.name, "NAME"},
        {reinterpret_cast<const unsigned char*>(F.listenList),
         sizeof F.listenList, "LIST"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.rsGlobal, sizeof F.rsGlobal, "RSGLOBAL"},
        {F.frontEnd, sizeof F.frontEnd, "FRONTEND"},
        {F.mobile, sizeof F.mobile, "MOBILE"},
        {F.hardware, sizeof F.hardware, "HARDWARE"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {F.hudColour, sizeof F.hudColour, "HUDCOLOUR"},
        {reinterpret_cast<const unsigned char*>(F.musicHist),
         sizeof F.musicHist, "MUSICHIST"},
        {reinterpret_cast<const unsigned char*>(F.identHist),
         sizeof F.identHist, "IDENTHIST"},
        {reinterpret_cast<const unsigned char*>(F.advertHist),
         sizeof F.advertHist, "ADVERTHIST"},
        {reinterpret_cast<const unsigned char*>(F.djHist),
         sizeof F.djHist, "DJHIST"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
        if (sub) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "+0x%zx", sub);
            t += buf;
        }
        return t;
    }
    return "BADPTR";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<long long> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<long long> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    long long next(long long def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue isRadioOn;
    Queue ambActive;
    Queue ambOverride;
    Queue random;
    Queue slowMo;
    Queue effectsBits;
    Queue musicBits;
    Queue missionFinished;
    Queue missionEvent;
    Queue missionPosPick;   // 0=null, 1=POS
    Queue ambRadio;
    Queue cutscene;
    Queue settingsPick;     // 0=null, 1=SETTINGS
    Queue nextStation;
    Queue lastStation;
    Queue activeTrack;
    Queue resolveProb;
    Queue laRiots;
    Queue forecast;
    Queue statValue;
    Queue vehPick;          // 0=null, 1=VEHICLE
    Queue vehActive;
    Queue fontHeightBits;
    Queue screenW;
    Queue screenH;
    float relVec[3] = {0.0f, 0.0f, 0.0f};
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}

// ---------------------------------------------------------- perekam
void rec_Report(void* self, int32_t event, float a, float b) {
    out("CAudioEngine::ReportFrontendAudioEvent(" + tagPtr(self) +
        "," + num(event) + "," + fbits(a) + "," + fbits(b) + ")");
}
void rec_StartRadio4(void* self, int8_t station, int8_t bass,
                     float factor, uint8_t flag) {
    out("CAERadioTrackManager::StartRadio4(" + tagPtr(self) + "," +
        num(station) + "," + num(bass) + "," + fbits(factor) + "," +
        num(flag) + ")");
}
uint8_t rec_IsRadioOn(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.isRadioOn, 0, mark);
    out("CAERadioTrackManager::IsRadioOn(" + tagPtr(self) + ")->" +
        num(ret) + mark);
    return (uint8_t)ret;
}
void rec_EngineStopRadio(void* self, void* settings, uint8_t flag) {
    out("CAudioEngine::StopRadio(" + tagPtr(self) + "," +
        tagPtr(settings) + "," + num(flag) + ")");
}
uint8_t rec_AmbActive(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.ambActive, 0, mark);
    out("CAudioEngine::IsAmbienceTrackActive(" + tagPtr(self) +
        ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
void rec_StopAmb(void* self, uint8_t flag) {
    out("CAudioEngine::StopAmbienceTrack(" + tagPtr(self) + "," +
        num(flag) + ")");
}
uint8_t rec_AmbOverride(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.ambOverride, 0, mark);
    out("CAudioEngine::DoesAmbienceTrackOverrideRadio(" +
        tagPtr(self) + ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
int32_t rec_GetRandom(int32_t lo, int32_t hi) {
    std::string mark;
    long long ret = qnext(g_pre.random, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) + "," +
        num(hi) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
uint8_t rec_SlowMo() {
    std::string mark;
    long long ret = qnext(g_pre.slowMo, 0, mark);
    out("CTimer::GetIsSlowMotionActive()->" + num(ret) + mark);
    return (uint8_t)ret;
}
float rec_Effects(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.effectsBits, 0, mark);
    float f = bitsf((uint32_t)ret);
    out("CAEAudioHardware::GetEffectsMasterScalingFactor(" +
        tagPtr(self) + ")->" + fbits(f) + mark);
    return f;
}
float rec_Music(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.musicBits, 0, mark);
    float f = bitsf((uint32_t)ret);
    out("CAEAudioHardware::GetMusicMasterScalingFactor(" +
        tagPtr(self) + ")->" + fbits(f) + mark);
    return f;
}
uint8_t rec_MissionFinished(void* self, uint8_t slot) {
    std::string mark;
    long long ret = qnext(g_pre.missionFinished, 1, mark);
    out("CAudioEngine::IsMissionAudioSampleFinished(" +
        tagPtr(self) + "," + num(slot) + ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
int32_t rec_MissionEvent(void* self, uint8_t slot) {
    std::string mark;
    long long ret = qnext(g_pre.missionEvent, 0xFFFF, mark);
    out("CAudioEngine::GetMissionAudioEvent(" + tagPtr(self) +
        "," + num(slot) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_MissionPos(void* self, uint8_t slot) {
    std::string mark;
    long long pick = qnext(g_pre.missionPosPick, 0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].pos : nullptr;
    out("CAudioEngine::GetMissionAudioPosition(" + tagPtr(self) +
        "," + num(slot) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_GetPosRel(void* outp, void* pos) {
    out("CAEAudioEnvironment::GetPositionRelativeToCamera(" +
        tagPtr(outp) + "," + tagPtr(pos) + ")");
    if (outp) {
        float* v = static_cast<float*>(outp);
        v[0] = g_pre.relVec[0];
        v[1] = g_pre.relVec[1];
        v[2] = g_pre.relVec[2];
    }
}
uint8_t rec_AmbRadio(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.ambRadio, 0, mark);
    out("CAudioEngine::IsAmbienceRadioActive(" + tagPtr(self) +
        ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
void rec_SetChannelVolume(void* self, int16_t handle,
                          uint16_t channel, float volume,
                          uint8_t flag) {
    out("CAEAudioHardware::SetChannelVolume(" + tagPtr(self) +
        "," + num(handle) + "," + num(channel) + "," +
        fbits(volume) + "," + num(flag) + ")");
}
uint8_t rec_CutsceneStatus(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.cutscene, 0, mark);
    out("CAudioEngine::GetCutsceneTrackStatus(" + tagPtr(self) +
        ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
void* rec_StaticSettings() {
    std::string mark;
    long long pick = qnext(g_pre.settingsPick, 0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].settings : nullptr;
    out("CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettings"
        "ForRadio()->" +
        tagPtr(ret) + mark);
    return ret;
}
void* rec_GetPad(int32_t idx) {
    out("CPad::GetPad(" + num(idx) + ")->PAD");
    return g_fix[g_side].pad;
}
uint8_t rec_NextStation(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.nextStation, 0, mark);
    out("CPad::NextStationJustUp(" + tagPtr(self) + ")->" +
        num(ret) + mark);
    return (uint8_t)ret;
}
uint8_t rec_LastStation(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.lastStation, 0, mark);
    out("CPad::LastStationJustUp(" + tagPtr(self) + ")->" +
        num(ret) + mark);
    return (uint8_t)ret;
}
void rec_Condition(uint32_t condition) {
    out("CWidgetHelpText::ConditionSatisfied(" + unum(condition) +
        ")");
}
void rec_StopRadioSelf(void* self, void* settings, uint8_t flag) {
    out("CAERadioTrackManager::StopRadio(" + tagPtr(self) + "," +
        tagPtr(settings) + "," + num(flag) + ")");
}
int32_t rec_GetActiveTrackID(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.activeTrack, -1, mark);
    out("CAEAudioHardware::GetActiveTrackID(" + tagPtr(self) +
        ")->" + num(ret) + mark);
    return (int32_t)ret;
}
uint8_t rec_ResolveProb(float p) {
    std::string mark;
    long long ret = qnext(g_pre.resolveProb, 0, mark);
    out("CAEAudioUtility::ResolveProbability(" + fbits(p) +
        ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
uint8_t rec_LaRiots() {
    std::string mark;
    long long ret = qnext(g_pre.laRiots, 0, mark);
    out("CGameLogic::LaRiotsActiveHere()->" + num(ret) + mark);
    return (uint8_t)ret;
}
uint8_t rec_Forecast(int32_t weather, int32_t hours) {
    std::string mark;
    long long ret = qnext(g_pre.forecast, 0, mark);
    out("CWeather::ForecastWeather(" + num(weather) + "," +
        num(hours) + ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
float rec_StatValue(uint16_t id) {
    std::string mark;
    long long ret = qnext(g_pre.statValue, 0, mark);
    out("CStats::GetStatValue(" + num(id) + ")->" + num(ret) +
        mark);
    return (float)ret;
}
void rec_PlayTrackHW(void* self, uint32_t track, int32_t next,
                     uint32_t playTime, int8_t flags, bool userA,
                     bool userB) {
    out("CAEAudioHardware::PlayTrack(" + tagPtr(self) + "," +
        unum(track) + "," + num(next) + "," + unum(playTime) +
        "," + num(flags) + "," + num(userA ? 1 : 0) + "," +
        num(userB ? 1 : 0) + ")");
}
void* rec_FindPlayerVehicle(int32_t idx, bool flag) {
    std::string mark;
    long long pick = qnext(g_pre.vehPick, 0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].vehicle : nullptr;
    out("FindPlayerVehicle(" + num(idx) + "," + num(flag ? 1 : 0) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
uint8_t rec_IsVehActive(void* self) {
    std::string mark;
    long long ret = qnext(g_pre.vehActive, 0, mark);
    out("CAERadioTrackManager::IsVehicleRadioActive(" +
        tagPtr(self) + ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
void* rec_GetName(void* self, int8_t station) {
    out("CAERadioTrackManager::GetRadioStationName(" +
        tagPtr(self) + "," + num(station) + ")->NAME");
    return g_fix[g_side].name;
}
void rec_FontStyle(uint8_t v) {
    out("CFont::SetFontStyle(" + num(v) + ")");
}
void rec_FontJustify(uint8_t v) {
    out("CFont::SetJustify(" + num(v) + ")");
}
void rec_FontBackground(uint8_t a, uint8_t b) {
    out("CFont::SetBackground(" + num(a) + "," + num(b) + ")");
}
void rec_FontWrapx(float v) {
    out("CFont::SetWrapx(" + fbits(v) + ")");
}
void rec_FontScale(float v) {
    out("CFont::SetScale(" + fbits(v) + ")");
}
void rec_FontProportional(uint8_t v) {
    out("CFont::SetProportional(" + num(v) + ")");
}
void rec_FontOrientation(uint8_t v) {
    out("CFont::SetOrientation(" + num(v) + ")");
}
void rec_FontRightJustifyWrap(float v) {
    out("CFont::SetRightJustifyWrap(" + fbits(v) + ")");
}
void rec_FontEdge(int8_t v) {
    out("CFont::SetEdge(" + num(v) + ")");
}
std::string rgbaStr(const void* p) {
    if (!p) return "null";
    const unsigned char* q = static_cast<const unsigned char*>(p);
    return "rgba(" + num(q[0]) + "," + num(q[1]) + "," + num(q[2]) +
           "," + num(q[3]) + ")";
}
void rec_FontDropColor(void* color) {
    out("CFont::SetDropColor(" + rgbaStr(color) + ")");
}
void rec_FontColor(void* color) {
    out("CFont::SetColor(" + rgbaStr(color) + ")");
}
float rec_FontHeight(bool full) {
    std::string mark;
    long long ret = qnext(g_pre.fontHeightBits, 0, mark);
    float f = bitsf((uint32_t)ret);
    out("CFont::GetHeight(" + num(full ? 1 : 0) + ")->" +
        fbits(f) + mark);
    return f;
}
void rec_FontPrint(float x, float y, void* text) {
    out("CFont::PrintString(" + fbits(x) + "," + fbits(y) + "," +
        tagPtr(text) + ")");
}
void rec_FontRender() { out("CFont::RenderFontBuffer()"); }
void rec_GetRGBA(void* outp, void* self, uint8_t index) {
    out("CHudColours::GetRGBA(" + tagPtr(self) + "," + num(index) +
        ")");
    if (outp) {
        unsigned char* q = static_cast<unsigned char*>(outp);
        q[0] = 10; q[1] = 20; q[2] = 30; q[3] = 40;
    }
}
int32_t rec_ScreenW() {
    std::string mark;
    long long ret = qnext(g_pre.screenW, 0, mark);
    out("OS_ScreenGetWidth()->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_ScreenH() {
    std::string mark;
    long long ret = qnext(g_pre.screenH, 0, mark);
    out("OS_ScreenGetHeight()->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_GetFullList() {
    out("CStats::GetFullFavoriteRadioStationList()->LIST");
    return g_fix[g_side].listenList;
}
void rec_ResetStats(void* self) {
    out("CAERadioTrackManager::ResetStatistics(" + tagPtr(self) +
        ")");
}
void rec_CRGBACtor(void* self, uint8_t r, uint8_t g, uint8_t b,
                   uint8_t a) {
    if (!self) return;
    unsigned char* q = static_cast<unsigned char*>(self);
    q[0] = r; q[1] = g; q[2] = b; q[3] = a;
}

void seedSettings(unsigned char* s, int8_t station) {
    for (int i = 0; i < 5; ++i) {
        wr<int32_t>(s, kSetTrackIDs + 4 * i, 100 + i);
        s[kSetTrackTypes + i] = (uint8_t)(i % 8);
        s[kSetMusicIndices + i] = (uint8_t)(10 + i);
    }
    wr<int32_t>(s, kSetPlayingID, 555);
    wr<int32_t>(s, kSetPreviousID, 444);
    wr<int32_t>(s, kSetPlayTime, 1234);
    wr<int32_t>(s, kSetTrackLength, 9999);
    s[kSetTrackFlags] = 2;
    s[kSetStation] = (uint8_t)station;
    s[kSetBassSetting] = 1;
    wr<float>(s, kSetBassFactor, 1.5f);
    s[kSetPlayingType] = 4;
    s[kSetPreviousType] = 6;
    s[kSetPlayingMusicIndex] = 7;
    s[kSetPreviousMusicIndex] = 8;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    unsigned char* R = F.radio;
    R[kStationChangePending] = 0;
    R[kDisplayNewStation] = 0;
    R[kReadyToRetune] = 1;
    R[kPlayDuringPause] = 0;
    R[kUseBassEnhance] = 1;
    R[kPausedLastFrame] = 1;
    R[kRetuneStarted] = 1;
    R[kUseAutoRetune] = 1;
    for (int i = 0; i < 14; ++i) {
        R[kTracksSince + i] = (uint8_t)i;
        wr<int32_t>(R, kListenTimes + 4 * i, 1000 + i);
        unsigned char* trk = R + kTracking + i * kTrackingStride;
        wr<int32_t>(trk, kTrkPeriods, 10 + i);
        wr<int32_t>(trk, kTrkPeriods + 4, 20 + i);
        wr<int32_t>(trk, kTrkPeriods + 8, 30 + i);
        wr<int32_t>(trk, kTrkStarted, 4000 + i);
        wr<int32_t>(trk, kTrkStopped, -1);
        wr<int32_t>(trk, kTrkOldPlayTime, 50 + i);
        wr<int32_t>(trk, kTrkOldIDs, 60 + i);
        wr<int32_t>(trk, kTrkOldIDs + 4, 70 + i);
        wr<int32_t>(trk, kTrkOldIDs + 8, 80 + i);
        trk[kTrkOldTypes] = 1;
        trk[kTrkOldTypes + 1] = 2;
        trk[kTrkOldTypes + 2] = 3;
        trk[kTrkClockDays] = 9;
        trk[kTrkClockHours] = 10;
        F.listenList[i] = 2000 + i;
    }
    R[kLastExitDays] = 10;
    R[kLastExitHours] = 12;
    wr<uint32_t>(R, kLastRetuneTime, 1000);
    wr<uint32_t>(R, kDisplayEndTime, 5000);
    wr<uint32_t>(R, kLastExitTime, 10000);
    wr<uint32_t>(R, kRetuneTime, 2000);
    wr<uint32_t>(R, kLastPlayStartTime, 1000);
    wr<int32_t>(R, kHandle, 0x12345);
    wr<int32_t>(R, kRadioStatus, 2);
    wr<int32_t>(R, kRetunesPending, 0);
    wr<int32_t>(R, kPrevRetunesPending, 0);
    wr<int32_t>(R, kLastVehicleStation, 7);
    wr<int32_t>(R, kRetuneStation, -1);
    wr<int32_t>(R, kScriptRetuneStation, -1);
    wr<float>(R, kDuckVolume, 0.0f);
    wr<float>(R, kDuckStep, 0.0f);
    seedSettings(R + kRequested, 5);
    seedSettings(R + kActive, 5);
    wr<uint32_t>(R, kNumInvalid, 77);
    R[kLastRadioMode] = 3;
    F.settings[kVehBassSetting] = 2;
    wr<float>(F.settings, kVehBassFactor, 0.75f);
    F.settings[kVehRadioStation] = 5;
    F.settings[kVehRadioType] = 0;
    wr<int32_t>(F.vehicle, kVehicleType, 0);
    F.camera[kCameraWide] = 0;
    wr<float>(F.camera, kCameraSpeed, 0.0f);
    wr<int32_t>(F.rsGlobal, kRsWidth, 800);
    wr<int32_t>(F.rsGlobal, kRsHeight, 448);
    F.frontEnd[kFrontEndByte] = 0;
    wr<int32_t>(F.mobile, kMobileAutoRetune, 1);
    const uint8_t dim[12] = {31, 28, 31, 30, 31, 30,
                             31, 31, 30, 31, 30, 31};
    std::memcpy(F.daysInMonth, dim, sizeof dim);
    F.userPause = 0;
    F.codePause = 0;
    F.timeMs = 20000;
    F.timePauseMs = 30000;
    F.clockMonths = 5;
    F.clockDays = 10;
    F.clockHours = 12;
    F.forceAudible = 0;
    F.specialPending = 9;
    F.specialIndex = 9;
    F.currArea = 0;
    for (int i = 0; i < 16; ++i) F.name[i] = (uint16_t)('A' + i);
}

uint64_t hashBytes(uint64_t h, const void* p, size_t n) {
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (size_t i = 0; i < n; ++i) {
        h ^= q[i];
        h *= 1099511628211ULL;
    }
    return h;
}
std::string settingsStr(const unsigned char* s) {
    std::string t = "set(ids=";
    for (int i = 0; i < 5; ++i)
        t += num(rd<int32_t>(s, kSetTrackIDs + 4 * i)) + ",";
    t += "play=" + num(rd<int32_t>(s, kSetPlayingID)) +
         ",prev=" + num(rd<int32_t>(s, kSetPreviousID)) +
         ",time=" + num(rd<int32_t>(s, kSetPlayTime)) +
         ",len=" + num(rd<int32_t>(s, kSetTrackLength)) +
         ",flags=" + num(s[kSetTrackFlags]) +
         ",station=" + num((int8_t)s[kSetStation]) +
         ",bass=" + num((int8_t)s[kSetBassSetting]) +
         ",factor=" + fbits(rd<float>(s, kSetBassFactor)) +
         ",types=";
    for (int i = 0; i < 5; ++i)
        t += num((int8_t)s[kSetTrackTypes + i]) + ",";
    t += "playType=" + num((int8_t)s[kSetPlayingType]) +
         ",prevType=" + num((int8_t)s[kSetPreviousType]) +
         ",music=";
    for (int i = 0; i < 5; ++i)
        t += num((int8_t)s[kSetMusicIndices + i]) + ",";
    t += "playMusic=" + num((int8_t)s[kSetPlayingMusicIndex]) +
         ",prevMusic=" + num((int8_t)s[kSetPreviousMusicIndex]) +
         ")";
    return t;
}
std::string radioState(int side) {
    Fixture& F = g_fix[side];
    const unsigned char* R = F.radio;
    uint64_t h = 1469598103934665603ULL;
    h = hashBytes(h, F.radio, sizeof F.radio);
    h = hashBytes(h, F.settings, sizeof F.settings);
    h = hashBytes(h, F.musicHist, sizeof F.musicHist);
    h = hashBytes(h, F.identHist, sizeof F.identHist);
    h = hashBytes(h, F.advertHist, sizeof F.advertHist);
    h = hashBytes(h, F.djHist, sizeof F.djHist);
    h = hashBytes(h, F.camera, sizeof F.camera);
    h = hashBytes(h, F.frontEnd, sizeof F.frontEnd);
    h = hashBytes(h, F.mobile, sizeof F.mobile);
    h = hashBytes(h, F.rsGlobal, sizeof F.rsGlobal);
    char hbuf[32];
    std::snprintf(hbuf, sizeof hbuf, "0x%016llX",
                  (unsigned long long)h);
    std::string t = "state(pending=" +
        num(R[kStationChangePending]) +
        ",display=" + num(R[kDisplayNewStation]) +
        ",ready=" + num(R[kReadyToRetune]) +
        ",playPause=" + num(R[kPlayDuringPause]) +
        ",bassEnh=" + num(R[kUseBassEnhance]) +
        ",pausedLast=" + num(R[kPausedLastFrame]) +
        ",retuneStarted=" + num(R[kRetuneStarted]) +
        ",autoRetune=" + num(R[kUseAutoRetune]) +
        ",exitDays=" + num((int8_t)R[kLastExitDays]) +
        ",exitHours=" + num((int8_t)R[kLastExitHours]) +
        ",lastRetune=" + unum(rd<uint32_t>(R, kLastRetuneTime)) +
        ",displayEnd=" + unum(rd<uint32_t>(R, kDisplayEndTime)) +
        ",lastExit=" + unum(rd<uint32_t>(R, kLastExitTime)) +
        ",retuneTime=" + unum(rd<uint32_t>(R, kRetuneTime)) +
        ",lastPlay=" + unum(rd<uint32_t>(R, kLastPlayStartTime)) +
        ",handle=" + num(rd<int32_t>(R, kHandle)) +
        ",status=" + num(rd<int32_t>(R, kRadioStatus)) +
        ",retunes=" + num(rd<int32_t>(R, kRetunesPending)) +
        ",prevRetunes=" + num(rd<int32_t>(R, kPrevRetunesPending)) +
        ",lastVehStation=" + num(rd<int32_t>(R, kLastVehicleStation)) +
        ",retuneStation=" + num(rd<int32_t>(R, kRetuneStation)) +
        ",scriptStation=" + num(rd<int32_t>(R, kScriptRetuneStation)) +
        ",duck=" + fbits(rd<float>(R, kDuckVolume)) +
        ",duckStep=" + fbits(rd<float>(R, kDuckStep)) +
        ",numInvalid=" + unum(rd<uint32_t>(R, kNumInvalid)) +
        ",lastMode=" + num((int8_t)R[kLastRadioMode]) +
        ",specialPending=" + num(F.specialPending) +
        ",specialIndex=" + num(F.specialIndex) +
        ",hash=" + hbuf + ")";
    t += "\nrequested=" + settingsStr(R + kRequested);
    t += "\nactive=" + settingsStr(R + kActive);
    t += "\ntracking=";
    for (int i = 0; i < 14; ++i) {
        const unsigned char* trk = R + kTracking + i * kTrackingStride;
        t += num(i) + ":" + num(rd<int32_t>(trk, kTrkStarted)) +
             "/" + num(rd<int32_t>(trk, kTrkStopped)) + ",";
    }
    t += "\nlisten=";
    for (int i = 0; i < 14; ++i)
        t += num(rd<int32_t>(R, kListenTimes + 4 * i)) + ",";
    t += "\ntracksSince=";
    for (int i = 0; i < 14; ++i)
        t += num((int8_t)R[kTracksSince + i]) + ",";
    return t;
}

// ------------------------------------------------------- GOT perekam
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

constexpr uint32_t kM_startSet = 1u << 0;
constexpr uint32_t kM_during = 1u << 1;
constexpr uint32_t kM_start4 = 1u << 2;
constexpr uint32_t kM_vol = 1u << 3;
constexpr uint32_t kM_retune = 1u << 4;
constexpr uint32_t kM_concat = 1u << 5;
constexpr uint32_t kM_display = 1u << 6;
constexpr uint32_t kM_reset = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
    bool optional;
};
const Sink kSinks[] = {
    {"_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     reinterpret_cast<void*>(&rec_Report),
     kM_startSet | kM_during | kM_start4 | kM_retune, false},
    {"_ZN20CAERadioTrackManager10StartRadioEaafh",
     reinterpret_cast<void*>(&rec_StartRadio4),
     kM_startSet | kM_during | kM_retune, false},
    {"_ZN20CAERadioTrackManager9IsRadioOnEv",
     reinterpret_cast<void*>(&rec_IsRadioOn),
     kM_during | kM_start4, false},
    {"_ZN12CAudioEngine9StopRadioEP21tVehicleAudioSettingsh",
     reinterpret_cast<void*>(&rec_EngineStopRadio), kM_during,
     false},
    {"_ZN12CAudioEngine21IsAmbienceTrackActiveEv",
     reinterpret_cast<void*>(&rec_AmbActive), kM_start4, false},
    {"_ZN12CAudioEngine17StopAmbienceTrackEh",
     reinterpret_cast<void*>(&rec_StopAmb), kM_start4, false},
    {"_ZN12CAudioEngine30DoesAmbienceTrackOverrideRadioEv",
     reinterpret_cast<void*>(&rec_AmbOverride), kM_start4, false},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
     reinterpret_cast<void*>(&rec_GetRandom),
     kM_start4 | kM_concat | kM_reset, false},
    {"_ZN6CTimer21GetIsSlowMotionActiveEv",
     reinterpret_cast<void*>(&rec_SlowMo), kM_vol, false},
    {"_ZN16CAEAudioHardware29GetEffectsMasterScalingFactorEv",
     reinterpret_cast<void*>(&rec_Effects), kM_vol, false},
    {"_ZN16CAEAudioHardware27GetMusicMasterScalingFactorEv",
     reinterpret_cast<void*>(&rec_Music), kM_vol, false},
    {"_ZN12CAudioEngine28IsMissionAudioSampleFinishedEh",
     reinterpret_cast<void*>(&rec_MissionFinished), kM_vol, false},
    {"_ZN12CAudioEngine20GetMissionAudioEventEh",
     reinterpret_cast<void*>(&rec_MissionEvent), kM_vol, false},
    {"_ZN12CAudioEngine23GetMissionAudioPositionEh",
     reinterpret_cast<void*>(&rec_MissionPos), kM_vol, false},
    {"_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorS1_",
     reinterpret_cast<void*>(&rec_GetPosRel), kM_vol, false},
    {"_ZN12CAudioEngine21IsAmbienceRadioActiveEv",
     reinterpret_cast<void*>(&rec_AmbRadio), kM_vol, false},
    {"_ZN16CAEAudioHardware16SetChannelVolumeEstfh",
     reinterpret_cast<void*>(&rec_SetChannelVolume), kM_vol, false},
    {"_ZN12CAudioEngine22GetCutsceneTrackStatusEv",
     reinterpret_cast<void*>(&rec_CutsceneStatus), kM_retune, false},
    {"_ZN21CAEVehicleAudioEntity43StaticGetPlayerVehicleAudioSettingsForRadioEv",
     reinterpret_cast<void*>(&rec_StaticSettings), kM_retune, false},
    {"_ZN4CPad6GetPadEi", reinterpret_cast<void*>(&rec_GetPad),
     kM_retune, false},
    {"_ZN4CPad17NextStationJustUpEv",
     reinterpret_cast<void*>(&rec_NextStation), kM_retune, false},
    {"_ZN4CPad17LastStationJustUpEv",
     reinterpret_cast<void*>(&rec_LastStation), kM_retune, false},
    {"_ZN15CWidgetHelpText18ConditionSatisfiedEj",
     reinterpret_cast<void*>(&rec_Condition), kM_retune, false},
    {"_ZN20CAERadioTrackManager9StopRadioEP21tVehicleAudioSettingsh",
     reinterpret_cast<void*>(&rec_StopRadioSelf), kM_retune, false},
    {"_ZN16CAEAudioHardware16GetActiveTrackIDEv",
     reinterpret_cast<void*>(&rec_GetActiveTrackID), kM_concat,
     false},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf",
     reinterpret_cast<void*>(&rec_ResolveProb),
     kM_start4 | kM_concat, false},
    {"_ZN10CGameLogic17LaRiotsActiveHereEv",
     reinterpret_cast<void*>(&rec_LaRiots),
     kM_start4 | kM_concat, false},
    {"_ZN8CWeather15ForecastWeatherEii",
     reinterpret_cast<void*>(&rec_Forecast),
     kM_start4 | kM_concat, false},
    {"_ZN6CStats12GetStatValueEt",
     reinterpret_cast<void*>(&rec_StatValue),
     kM_start4 | kM_concat, false},
    {"_ZN16CAEAudioHardware9PlayTrackEjijcbb",
     reinterpret_cast<void*>(&rec_PlayTrackHW), kM_concat, false},
    {"_Z17FindPlayerVehicleib",
     reinterpret_cast<void*>(&rec_FindPlayerVehicle), kM_display,
     false},
    {"_ZN20CAERadioTrackManager20IsVehicleRadioActiveEv",
     reinterpret_cast<void*>(&rec_IsVehActive), kM_display, false},
    {"_ZN20CAERadioTrackManager19GetRadioStationNameEa",
     reinterpret_cast<void*>(&rec_GetName), kM_display, false},
    {"_ZN5CFont12SetFontStyleEh",
     reinterpret_cast<void*>(&rec_FontStyle), kM_display, false},
    {"_ZN5CFont10SetJustifyEh",
     reinterpret_cast<void*>(&rec_FontJustify), kM_display, false},
    {"_ZN5CFont13SetBackgroundEhh",
     reinterpret_cast<void*>(&rec_FontBackground), kM_display,
     false},
    {"_ZN5CFont8SetWrapxEf",
     reinterpret_cast<void*>(&rec_FontWrapx), kM_display, false},
    {"_ZN5CFont8SetScaleEf",
     reinterpret_cast<void*>(&rec_FontScale), kM_display, false},
    {"_ZN5CFont15SetProportionalEh",
     reinterpret_cast<void*>(&rec_FontProportional), kM_display,
     false},
    {"_ZN5CFont14SetOrientationEh",
     reinterpret_cast<void*>(&rec_FontOrientation), kM_display,
     false},
    {"_ZN5CFont19SetRightJustifyWrapEf",
     reinterpret_cast<void*>(&rec_FontRightJustifyWrap), kM_display,
     false},
    {"_ZN5CFont7SetEdgeEa",
     reinterpret_cast<void*>(&rec_FontEdge), kM_display, false},
    {"_ZN5CFont12SetDropColorE5CRGBA",
     reinterpret_cast<void*>(&rec_FontDropColor), kM_display, false},
    {"_ZN5CFont8SetColorE5CRGBA",
     reinterpret_cast<void*>(&rec_FontColor), kM_display, false},
    {"_ZN5CFont9GetHeightEb",
     reinterpret_cast<void*>(&rec_FontHeight), kM_display, false},
    {"_ZN5CFont11PrintStringEffPt",
     reinterpret_cast<void*>(&rec_FontPrint), kM_display, false},
    {"_ZN5CFont16RenderFontBufferEv",
     reinterpret_cast<void*>(&rec_FontRender), kM_display, false},
    {"_ZN11CHudColours7GetRGBAEh",
     reinterpret_cast<void*>(&rec_GetRGBA), kM_display, false},
    {"_Z17OS_ScreenGetWidthv",
     reinterpret_cast<void*>(&rec_ScreenW), kM_display, false},
    {"_Z18OS_ScreenGetHeightv",
     reinterpret_cast<void*>(&rec_ScreenH), kM_display, false},
    {"_ZN6CStats31GetFullFavoriteRadioStationListEv",
     reinterpret_cast<void*>(&rec_GetFullList), kM_reset, false},
    {"_ZN20CAERadioTrackManager15ResetStatisticsEv",
     reinterpret_cast<void*>(&rec_ResetStats), kM_reset, false},
    {"_ZN5CRGBAC1Ehhhh",
     reinterpret_cast<void*>(&rec_CRGBACtor), kM_display, true},
    {"_ZN5CRGBAC2Ehhhh",
     reinterpret_cast<void*>(&rec_CRGBACtor), kM_display, true},
};

struct DataSlot {
    const char* name;
    const char* alt;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"_ZN6CTimer11m_UserPauseE", nullptr,
     {&g_fix[0].userPause, &g_fix[1].userPause},
     kM_during | kM_start4 | kM_vol | kM_display},
    {"_ZN6CTimer11m_CodePauseE", nullptr,
     {&g_fix[0].codePause, &g_fix[1].codePause},
     kM_during | kM_start4 | kM_vol | kM_display},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
     {&g_fix[0].timeMs, &g_fix[1].timeMs},
     kM_startSet | kM_start4 | kM_retune | kM_display},
    {"_ZN6CTimer31m_snTimeInMillisecondsPauseModeE", nullptr,
     {&g_fix[0].timePauseMs, &g_fix[1].timePauseMs},
     kM_during | kM_start4},
    {"_ZN6CClock19ms_nGameClockMonthsE", nullptr,
     {&g_fix[0].clockMonths, &g_fix[1].clockMonths},
     kM_startSet | kM_start4},
    {"_ZN6CClock17ms_nGameClockDaysE", nullptr,
     {&g_fix[0].clockDays, &g_fix[1].clockDays},
     kM_startSet | kM_start4},
    {"_ZN6CClock18ms_nGameClockHoursE", nullptr,
     {&g_fix[0].clockHours, &g_fix[1].clockHours},
     kM_startSet | kM_start4},
    {"_ZN6CClock11daysInMonthE", nullptr,
     {g_fix[0].daysInMonth, g_fix[1].daysInMonth},
     kM_startSet | kM_start4},
    {"TheCamera", nullptr, {g_fix[0].camera, g_fix[1].camera},
     kM_vol | kM_retune | kM_display},
    {"AEAudioHardware", nullptr,
     {g_fix[0].hardware, g_fix[1].hardware}, kM_vol | kM_concat},
    {"AudioEngine", nullptr, {g_fix[0].engine, g_fix[1].engine},
     kM_during | kM_start4 | kM_vol | kM_retune},
    {"_ZN23CAEPedSpeechAudioEntity15s_bForceAudibleE", nullptr,
     {&g_fix[0].forceAudible, &g_fix[1].forceAudible}, kM_vol},
    {"FrontEndMenuManager", nullptr,
     {g_fix[0].frontEnd, g_fix[1].frontEnd},
     kM_start4 | kM_concat},
    {"RsGlobal", nullptr, {g_fix[0].rsGlobal, g_fix[1].rsGlobal},
     kM_display},
    {"HudColour", nullptr, {g_fix[0].hudColour, g_fix[1].hudColour},
     kM_display},
    {"_ZN14MobileSettings8settingsE", nullptr,
     {g_fix[0].mobile, g_fix[1].mobile}, kM_reset},
    {"_ZN20CAERadioTrackManager25m_nMusicTrackIndexHistoryE",
     nullptr, {g_fix[0].musicHist, g_fix[1].musicHist},
     kM_start4 | kM_concat | kM_reset},
    {"_ZN20CAERadioTrackManager20m_nIdentIndexHistoryE", nullptr,
     {g_fix[0].identHist, g_fix[1].identHist},
     kM_start4 | kM_concat | kM_reset},
    {"_ZN20CAERadioTrackManager21m_nAdvertIndexHistoryE", nullptr,
     {g_fix[0].advertHist, g_fix[1].advertHist},
     kM_start4 | kM_concat | kM_reset},
    {"_ZN20CAERadioTrackManager23m_nDJBanterIndexHistoryE", nullptr,
     {g_fix[0].djHist, g_fix[1].djHist},
     kM_start4 | kM_concat | kM_reset},
    {"_ZN20CAERadioTrackManager25m_nSpecialDJBanterPendingE",
     "_ZN20CAERadioTrackManager24m_nSpecialDJBanterPendingE",
     {&g_fix[0].specialPending, &g_fix[1].specialPending},
     kM_start4 | kM_concat | kM_reset},
    {"_ZN20CAERadioTrackManager23m_nSpecialDJBanterIndexE",
     nullptr,
     {&g_fix[0].specialIndex, &g_fix[1].specialIndex},
     kM_start4 | kM_concat | kM_reset},
    {"_ZN5CGame8currAreaE", nullptr,
     {&g_fix[0].currArea, &g_fix[1].currArea},
     kM_start4 | kM_concat},
};

using VoidSelfFn = void (*)(void*);
using StartSetFn = void (*)(void*, void*);
using Start4Fn = void (*)(void*, int8_t, int8_t, float, uint8_t);
struct Fns {
    StartSetFn startSet[2];
    VoidSelfFn during[2];
    Start4Fn start4[2];
    VoidSelfFn vol[2];
    VoidSelfFn retune[2];
    VoidSelfFn concat[2];
    VoidSelfFn display[2];
    VoidSelfFn reset[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN20CAERadioTrackManager10StartRadioEP21tVehicleAudioSettings",
                f.startSet[0], f.startSet[1]) ||
        !c.pair("_ZN20CAERadioTrackManager32CheckForStationRetuneDuringPauseEv",
                f.during[0], f.during[1]) ||
        !c.pair("_ZN20CAERadioTrackManager10StartRadioEaafh",
                f.start4[0], f.start4[1]) ||
        !c.pair("_ZN20CAERadioTrackManager18UpdateRadioVolumesEv",
                f.vol[0], f.vol[1]) ||
        !c.pair("_ZN20CAERadioTrackManager21CheckForStationRetuneEv",
                f.retune[0], f.retune[1]) ||
        !c.pair("_ZN20CAERadioTrackManager26CheckForTrackConcatenationEv",
                f.concat[0], f.concat[1]) ||
        !c.pair("_ZN20CAERadioTrackManager23DisplayRadioStationNameEv",
                f.display[0], f.display[1]) ||
        !c.pair("_ZN20CAERadioTrackManager5ResetEv", f.reset[0],
                f.reset[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.startSet[side]);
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
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            if (!sink.optional) {
                c.check(found,
                        (std::string("w65 slot GOT ") +
                         (side ? "rev " : "orig ") + sink.name)
                            .c_str());
                if (!found) ok = false;
            }
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            const char* names[2] = {d.name, d.alt};
            for (const char* nm : names) {
                if (!nm) continue;
                if (side)
                    patchSlots(side, std::string("rev_") + nm,
                               d.value[side], found);
                patchSlots(side, nm, d.value[side], found);
            }
            c.check(found,
                    (std::string("w65 slot GOT data ") +
                     (side ? "rev " : "orig ") + d.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w65 GOT patch sink+global radio");
    return ok;
}

template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            F&& fn) {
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

} // namespace wave65

// ------------------------------------------------------------- cases
DT_TEST(wave65, w65_radio_start_set,
        "_ZN20CAERadioTrackManager10StartRadioEP21tVehicleAudioSettings") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_startSet)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            f.startSet[side](g_fix[side].radio,
                             g_fix[side].settings);
            out(radioState(side));
        };
    };
    auto noop = [&](int8_t type) {
        return run([type](int side) {
            g_fix[side].settings[kVehRadioType] = (uint8_t)type;
        });
    };
    script(c, {"state(pending=0"}, {"StartRadio4", "ReportFrontend"},
           "w65 startset type1 noop", noop(1));
    script(c, {"state(pending=0"}, {"StartRadio4", "ReportFrontend"},
           "w65 startset type2 noop", noop(2));
    script(c, {"state(pending=0"}, {"StartRadio4", "ReportFrontend"},
           "w65 startset type4 noop", noop(4));
    script(c, {"state(pending=0"}, {"StartRadio4", "ReportFrontend"},
           "w65 startset type-1 noop", noop(-1));
    script(c,
           {"CAERadioTrackManager::StartRadio4(RADIO,0,2," +
            fbits(0.75f) + ",0)"},
           {"ReportFrontend"}, "w65 startset type3 station0",
           run([](int side) {
               g_fix[side].settings[kVehRadioType] = 3;
               g_fix[side].settings[kVehRadioStation] = 9;
           }));
    // type0, auto-retune penuh: last=7, station=5, waktu di
    // dalam 60 dtk, jam game sama.
    script(c,
           {"CAudioEngine::ReportFrontendAudioEvent(ENGINE,34," +
            fbits(0.0f) + "," + fbits(1.0f) +
            ")\nCAERadioTrackManager::StartRadio4(RADIO,7,2," +
            fbits(0.75f) + ",0)"},
           {"StartRadio4(RADIO,5"}, "w65 startset auto-retune",
           run([](int) {}));
    // Batas: time tepat exit+60000, jam tepat 5 -> auto.
    script(c, {"StartRadio4(RADIO,7"}, {"StartRadio4(RADIO,5"},
           "w65 startset auto batas waktu+jam",
           run([](int side) {
               Fixture& F = g_fix[side];
               F.timeMs = 10000 + 60000;
               F.clockHours = 17; // exit 12 -> 5 jam
           }));
    script(c, {"StartRadio4(RADIO,5"}, {"ReportFrontend"},
           "w65 startset waktu lewat 60001",
           run([](int side) { g_fix[side].timeMs = 10000 + 60001; }));
    script(c, {"StartRadio4(RADIO,5"}, {"ReportFrontend"},
           "w65 startset jam 6 lewat",
           run([](int side) { g_fix[side].clockHours = 18; }));
    script(c, {"StartRadio4(RADIO,5"}, {"ReportFrontend"},
           "w65 startset toggle mati",
           run([](int side) {
               g_fix[side].radio[kUseAutoRetune] = 0;
           }));
    for (int32_t last : {-1, 0, 13, 5}) {
        script(c, {"StartRadio4(RADIO,5"}, {"ReportFrontend"},
               "w65 startset last penghalang",
               run([last](int side) {
                   wr<int32_t>(g_fix[side].radio,
                               kLastVehicleStation, last);
               }));
    }
    script(c, {"StartRadio4(RADIO,5"}, {"ReportFrontend"},
           "w65 startset exit-days negatif",
           run([](int side) {
               g_fix[side].radio[kLastExitDays] = (uint8_t)-1;
           }));
    // Wrap bulan: exit hari 28 bulan lalu (Mei 31 hari),
    // sekarang 1 Juni jam sama -> 4 hari = 96 jam > 5.
    script(c, {"StartRadio4(RADIO,5"}, {"ReportFrontend"},
           "w65 startset wrap bulan lewat",
           run([](int side) {
               Fixture& F = g_fix[side];
               F.radio[kLastExitDays] = 28;
               F.clockDays = 1;
               F.clockMonths = 5;
           }));
    // Wrap Januari: exit 31 Des, sekarang 1 Jan, jam +5.
    script(c, {"StartRadio4(RADIO,7"}, {"StartRadio4(RADIO,5"},
           "w65 startset wrap januari auto",
           run([](int side) {
               Fixture& F = g_fix[side];
               F.radio[kLastExitDays] = 31;
               F.radio[kLastExitHours] = 12;
               F.clockDays = 1;
               F.clockMonths = 0;
               F.clockHours = 17;
           }));
}

DT_TEST(wave65, w65_radio_retune_pause,
        "_ZN20CAERadioTrackManager32CheckForStationRetuneDuringPauseEv") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_during)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            f.during[side](g_fix[side].radio);
            out(radioState(side));
        };
    };
    auto setActiveStation = [](int side, int8_t st) {
        g_fix[side].radio[kActive + kSetStation] = (uint8_t)st;
    };
    auto setRetune = [](int side, int32_t st) {
        wr<int32_t>(g_fix[side].radio, kRetuneStation, st);
    };
    // active 0 + radio on -> return, retune 13 tidak diproses.
    script(c, {"IsRadioOn(RADIO)->1", "retuneStation=13"},
           {"ReportFrontend", "StartRadio4"},
           "w65 during active0 radio-on return",
           run([&](int side) {
               setActiveStation(side, 0);
               setRetune(side, 13);
               g_pre.isRadioOn.set({1});
           }));
    // active 0 + radio off -> lanjut ke retune negatif return.
    script(c, {"IsRadioOn(RADIO)->0"},
           {"ReportFrontend", "StartRadio4", "StopRadio"},
           "w65 during active0 radio-off retune-negatif",
           run([&](int side) {
               setActiveStation(side, 0);
               setRetune(side, -1);
               g_pre.isRadioOn.set({0});
           }));
    // active bukan 0: IsRadioOn tidak dipanggil di gate awal.
    script(c, {"state(pending=0"},
           {"IsRadioOn", "ReportFrontend"},
           "w65 during retune-negatif tanpa IsRadioOn",
           run([&](int side) { setRetune(side, -5); }));
    // retune 13, tidak pause: off-settings dari bass active.
    script(c,
           {"ReportFrontendAudioEvent(ENGINE,38",
            "ReportFrontendAudioEvent(ENGINE,35",
            "pending=1", "status=3", "retuneStation=-1",
            "requested=set(ids=-1,-1,-1,-1,-1", "station=13",
            "13:4013/-1"},
           {"StartRadio4", "IsRadioOn"},
           "w65 during retune13 tidak pause",
           run([&](int side) { setRetune(side, 13); }));
    // retune 13, pause + radio-on + active 13: tracking
    // stopped = pause-time, requested utuh.
    script(c,
           {"IsRadioOn(RADIO)->1", "13:4013/30000",
            "retuneStation=-1", "playPause=1", "pending=0",
            "requested=set(ids=100,101,102,103,104"},
           {"StartRadio4"},
           "w65 during retune13 pause radio-on active13",
           run([&](int side) {
               setActiveStation(side, 13);
               setRetune(side, 13);
               g_fix[side].userPause = 1;
               g_pre.isRadioOn.set({1});
           }));
    // retune 13, pause tapi radio-off: off-settings, status
    // 7 utuh (tidak <=2).
    script(c,
           {"IsRadioOn(RADIO)->0", "pending=1", "status=7",
            "playPause=1", "station=13"},
           {"StartRadio4"},
           "w65 during retune13 pause radio-off status7",
           run([&](int side) {
               setRetune(side, 13);
               g_fix[side].codePause = 1;
               wr<int32_t>(g_fix[side].radio, kRadioStatus, 7);
               g_pre.isRadioOn.set({0});
           }));
    // retune 5, active 13, waktu lewat: event 25, active -1,
    // event 22, StartRadio(5, bass active), retune -1.
    script(c,
           {"ReportFrontendAudioEvent(ENGINE,37",
            "ReportFrontendAudioEvent(ENGINE,34",
            "StartRadio4(RADIO,5,1," + fbits(1.5f) + ",0)",
            "retuneStation=-1"},
           {"StopRadio"},
           "w65 during retune5 active13 start",
           run([&](int side) {
               setActiveStation(side, 13);
               setRetune(side, 5);
           }));
    // Batas waktu sama persis retuneTime+700: tidak start,
    // retune tetap 5, active tetap -1.
    script(c,
           {"ReportFrontendAudioEvent(ENGINE,37",
            "retuneStation=5"},
           {"StartRadio4"},
           "w65 during retune5 batas waktu sama",
           run([&](int side) {
               setActiveStation(side, 13);
               setRetune(side, 5);
               g_fix[side].timePauseMs = 2000 + 700;
           }));
    // retune 5, active 5: AudioEngine::StopRadio(null,1).
    script(c,
           {"CAudioEngine::StopRadio(ENGINE,null,1)",
            "ReportFrontendAudioEvent(ENGINE,34",
            "StartRadio4(RADIO,5,1"},
           {"ReportFrontendAudioEvent(ENGINE,37"},
           "w65 during retune5 active5 stop-engine",
           run([&](int side) { setRetune(side, 5); }));
}

DT_TEST(wave65, w65_radio_start4,
        "_ZN20CAERadioTrackManager10StartRadioEaafh") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_start4)) return;
    auto run = [&](int8_t station, int8_t bass, float factor,
                   uint8_t flag, auto&& tweak) {
        return [&, station, bass, factor, flag, tweak](int side) {
            tweak(side);
            f.start4[side](g_fix[side].radio, station, bass, factor,
                           flag);
            out(radioState(side));
        };
    };
    // pause + radio-on + active == station: tracking started
    // = pause-time, return tanpa pending.
    script(c,
           {"IsRadioOn(RADIO)->1", "playPause=1", "pending=0",
            "5:30000/-1"},
           {"ResolveProbability", "IsAmbienceTrackActive"},
           "w65 start4 pause radio-on sama",
           run(5, 2, 0.5f, 0, [](int side) {
               g_fix[side].userPause = 1;
               g_pre.isRadioOn.set({1});
           }));
    // pause + radio-on tapi active beda: lanjut normal.
    script(c,
           {"IsRadioOn(RADIO)->1", "playPause=1", "pending=1",
            "time=4242", "ids=1112,1111,1115,-1,-1"},
           {},
           "w65 start4 pause radio-on beda station",
           run(6, 2, 0.5f, 0, [](int side) {
               g_fix[side].userPause = 1;
               g_pre.isRadioOn.set({1});
               g_pre.ambActive.set({0});
               // ChooseTracks asli: prob 0,95+0,9 lolos ->
               // Queue type3 (music0/intro/outro), lalu
               // PlayTime random.
               g_pre.resolveProb.set({1, 1});
               g_pre.random.set({0, 1112, 1115, 4242});
           }));
    // station 13 pause radio-on active 13 (clamped).
    script(c, {"playPause=1", "pending=0", "13:30000/-1"},
           {"ResolveProbability"},
           "w65 start4 pause station13",
           run(13, 0, 1.0f, 0, [](int side) {
               g_fix[side].radio[kActive + kSetStation] = 13;
               g_fix[side].codePause = 1;
               g_pre.isRadioOn.set({1});
           }));
    // station > 12: off-settings, status 2->3, tracking[13]
    // started -1.
    script(c,
           {"pending=1", "status=3", "station=13", "bass=2",
            "factor=" + fbits(0.25f), "13:-1/-1",
            "requested=set(ids=-1,-1,-1,-1,-1"},
           {"ResolveProbability", "IsAmbienceTrackActive",
            "GetRandom"},
           "w65 start4 station20 off",
           run(20, 2, 0.25f, 1, [](int) {}));
    // station 12, ambience mati, tracking stopped -1:
    // ChooseTracks + PlayTime random.
    script(c,
           {"IsAmbienceTrackActive(ENGINE)->0",
            "GetRandomNumberInRange(0,300000)->12345",
            "time=12345", "pending=1", "status=3", "12:-1/-1"},
           {},
           "w65 start4 station12 choose",
           run(12, 1, 2.0f, 0, [](int) {
               g_pre.ambActive.set({0});
               // ChooseTracks asli station12: prob 0,95
               // lolos, 0,17 advert gagal -> Queue type4
               // (outro preset aman), lalu PlayTime.
               // Row12 tabel OOB: log-beda diperkirakan,
               // lihat header.
               g_pre.resolveProb.set({1, 0});
               g_pre.random.set({0, 900, 0, 901, 12345});
           }));
    // tracking stopped >=0 + TrackRadioStation 1: tanpa
    // choose/random, PlayTime utuh.
    script(c,
           {"time=6965", "pending=1",
            "ids=981,900,-1,-1,-1"},
           {"GetRandomNumberInRange(0,300000)"},
           "w65 start4 track-radio sukses",
           run(5, 1, 1.5f, 1, [](int side) {
               unsigned char* trk = g_fix[side].radio + kTracking +
                                    5 * kTrackingStride;
               wr<int32_t>(trk, kTrkStopped, 8000);
               // Game-clock tracking dibuat negatif supaya
               // GameClockHoursSince tidak >5; elapsed
               // 12000 di jendela p2+7000.. -> Queue
               // type4 asli, PlayTime 12000-35-5000.
               trk[kTrkClockDays] = (uint8_t)-1;
               g_pre.ambActive.set({0});
               g_pre.random.set({0, 900});
           }));
    // TrackRadioStation 0: choose + random.
    script(c,
           {"time=777", "ids=982,981,984,-1,-1"},
           {},
           "w65 start4 track-radio gagal choose",
           run(5, 1, 1.5f, 0, [](int side) {
               unsigned char* trk = g_fix[side].radio + kTracking +
                                    5 * kTrackingStride;
               wr<int32_t>(trk, kTrkStopped, 8000);
               // Clock tracking seed (9/10 vs 10/12) =
               // 26 jam >5 -> Track asli return 0,
               // ChooseTracks type3 + PlayTime.
               g_pre.ambActive.set({0});
               g_pre.resolveProb.set({1, 1});
               g_pre.random.set({0, 982, 984, 777});
           }));
    // ambience aktif + pause: StopAmbienceTrack(0), lanjut.
    script(c,
           {"IsAmbienceTrackActive(ENGINE)->1",
            "StopAmbienceTrack(ENGINE,0)", "pending=1",
            "time=111"},
           {"DoesAmbienceTrackOverrideRadio", "ReportFrontend"},
           "w65 start4 ambience pause stop",
           run(5, 1, 1.5f, 0, [](int side) {
               g_fix[side].userPause = 1;
               g_pre.isRadioOn.set({0});
               g_pre.ambActive.set({1});
               g_pre.resolveProb.set({1, 1});
               g_pre.random.set({0, 982, 984, 111});
           }));
    // ambience aktif + override: event 0x23, return, requested
    // dan pending utuh.
    script(c,
           {"DoesAmbienceTrackOverrideRadio(ENGINE)->1",
            "ReportFrontendAudioEvent(ENGINE,35", "pending=0",
            "requested=set(ids=100,101,102,103,104"},
           {"ResolveProbability", "GetRandom"},
           "w65 start4 ambience override return",
           run(6, 2, 0.5f, 0, [](int) {
               g_pre.ambActive.set({1});
               g_pre.ambOverride.set({1});
           }));
    // ambience aktif, override mati: lanjut; status negatif
    // utuh (uint32 > 2).
    script(c,
           {"DoesAmbienceTrackOverrideRadio(ENGINE)->0",
            "pending=1", "status=-1", "time=222"},
           {"ReportFrontend"},
           "w65 start4 ambience override mati status-negatif",
           run(6, 2, 0.5f, 0, [](int side) {
               wr<int32_t>(g_fix[side].radio, kRadioStatus, -1);
               g_pre.ambActive.set({1});
               g_pre.ambOverride.set({0});
               g_pre.resolveProb.set({1, 1});
               g_pre.random.set({0, 1112, 1115, 222});
           }));
    // status 7 utuh.
    script(c, {"pending=1", "status=7", "time=333"}, {},
           "w65 start4 status7 utuh",
           run(5, 1, 1.5f, 0, [](int side) {
               wr<int32_t>(g_fix[side].radio, kRadioStatus, 7);
               g_pre.ambActive.set({0});
               g_pre.resolveProb.set({1, 1});
               g_pre.random.set({0, 982, 984, 333});
           }));
}

DT_TEST(wave65, w65_radio_volumes,
        "_ZN20CAERadioTrackManager18UpdateRadioVolumesEv") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_vol)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            f.vol[side](g_fix[side].radio);
            out(radioState(side));
        };
    };
    const long long kOne = 0x3F800000LL;   // 1.0f
    const long long kHundred = 0x42C80000LL; // 100.0f
    const long long kTenth = 0x3DCCCCCDLL; // 0.1f
    // pause + playDuringPause: -4, tanpa slow-mo/ambience.
    script(c,
           {"SetChannelVolume(HARDWARE,9029,0,0xC0800000,0)"},
           {"GetIsSlowMotionActive", "IsAmbienceRadioActive",
            "GetEffects"},
           "w65 vol pause play-during-pause",
           run([](int side) {
               g_fix[side].userPause = 1;
               g_fix[side].radio[kPlayDuringPause] = 1;
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
           }));
    // pause tanpa playDuringPause -> slow-motion -100,
    // ambience-radio -20 => -120.
    script(c,
           {"GetIsSlowMotionActive()->1",
            "IsAmbienceRadioActive(ENGINE)->1",
            "SetChannelVolume(HARDWARE,9029,0,0xC2F00000,0)"},
           {"GetEffects"},
           "w65 vol slow-motion ambience",
           run([](int side) {
               g_fix[side].codePause = 1;
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({1});
               g_pre.ambRadio.set({1});
           }));
    // widescreen -16, ambience mati.
    script(c,
           {"GetIsSlowMotionActive()->0",
            "SetChannelVolume(HARDWARE,9029,0,0xC1800000,0)"},
           {"GetEffects"},
           "w65 vol widescreen",
           run([](int side) {
               g_fix[side].camera[kCameraWide] = 1;
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({0});
               g_pre.ambRadio.set({0});
           }));
    // widescreen + ambience -20 => -36.
    script(c, {"SetChannelVolume(HARDWARE,9029,0,0xC2100000,0)"},
           {"GetEffects"}, "w65 vol widescreen ambience",
           run([](int side) {
               g_fix[side].camera[kCameraWide] = 1;
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({0});
               g_pre.ambRadio.set({1});
           }));
    // effects 0: tanpa duck, -4; bass setting 2 -> -2,5.
    script(c,
           {"GetEffectsMasterScalingFactor(HARDWARE)->0x00000000",
            "SetChannelVolume(HARDWARE,9029,0,0xC0200000,0)"},
           {"IsMissionAudioSampleFinished"},
           "w65 vol effects nol bass2",
           run([&](int side) {
               g_fix[side].radio[kActive + kSetBassSetting] = 2;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({0});
               g_pre.musicBits.set({kOne});
               g_pre.ambRadio.set({0});
           }));
    // music negatif: tanpa duck; bass setting 1 -> -6.
    script(c, {"SetChannelVolume(HARDWARE,9029,0,0xC0C00000,0)"},
           {"IsMissionAudioSampleFinished"},
           "w65 vol music negatif bass1",
           run([&](int side) {
               g_fix[side].radio[kActive + kSetBassSetting] = 1;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({kOne});
               g_pre.musicBits.set({0xBF800000LL});
               g_pre.ambRadio.set({0});
           }));
    // bass-enhance mati: setting 2 diabaikan, -4.
    script(c, {"SetChannelVolume(HARDWARE,9029,0,0xC0800000,0)"},
           {}, "w65 vol bass-enhance mati",
           run([&](int side) {
               g_fix[side].radio[kUseBassEnhance] = 0;
               g_fix[side].radio[kActive + kSetBassSetting] = 2;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({0});
               g_pre.musicBits.set({kOne});
               g_pre.ambRadio.set({0});
           }));
    // force-audible duck: effects=music=1 -> ducking -9,
    // volume -13, step 0,18.
    script(c,
           {"SetChannelVolume(HARDWARE,9029,0,0xC1500000,0)",
            "duck=0xC1100000"},
           {"IsMissionAudioSampleFinished"},
           "w65 vol force-audible duck",
           run([&](int side) {
               g_fix[side].forceAudible = 1;
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({kOne});
               g_pre.musicBits.set({kOne});
               g_pre.ambRadio.set({0});
           }));
    // ducking positif di-clamp 0: effects 100 music 1.
    script(c,
           {"SetChannelVolume(HARDWARE,9029,0,0xC0800000,0)",
            "duck=0x00000000", "duckStep=0x80000000"},
           {}, "w65 vol duck clamp nol",
           run([&](int side) {
               g_fix[side].forceAudible = 1;
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({kHundred});
               g_pre.musicBits.set({kOne});
               g_pre.ambRadio.set({0});
           }));
    // misi: slot0 finished, slot1 event 0xFFFF -> tanpa duck.
    script(c,
           {"IsMissionAudioSampleFinished(ENGINE,0)->1",
            "IsMissionAudioSampleFinished(ENGINE,1)->0",
            "GetMissionAudioEvent(ENGINE,1)->65535",
            "SetChannelVolume(HARDWARE,9029,0,0xC0800000,0)"},
           {"GetMissionAudioPosition"},
           "w65 vol misi dilewati",
           run([&](int side) {
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({kOne});
               g_pre.musicBits.set({kOne});
               g_pre.missionFinished.set({1, 0});
               g_pre.missionEvent.set({0xFFFF});
               g_pre.ambRadio.set({0});
           }));
    // misi posisi null -> duck.
    script(c,
           {"GetMissionAudioPosition(ENGINE,0)->null",
            "SetChannelVolume(HARDWARE,9029,0,0xC1500000,0)"},
           {"GetPositionRelativeToCamera"},
           "w65 vol misi posisi null duck",
           run([&](int side) {
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({kOne});
               g_pre.musicBits.set({kOne});
               g_pre.missionFinished.set({0});
               g_pre.missionEvent.set({42});
               g_pre.missionPosPick.set({0});
               g_pre.ambRadio.set({0});
           }));
    // misi jarak tepat 15 -> duck (<=).
    script(c,
           {"GetPositionRelativeToCamera(BADPTR,POS)",
            "SetChannelVolume(HARDWARE,9029,0,0xC1500000,0)"},
           {}, "w65 vol misi jarak 15 duck",
           run([&](int side) {
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({kOne});
               g_pre.musicBits.set({kOne});
               g_pre.missionFinished.set({0});
               g_pre.missionEvent.set({42});
               g_pre.missionPosPick.set({1});
               g_pre.relVec[0] = 9.0f;
               g_pre.relVec[1] = 12.0f;
               g_pre.relVec[2] = 0.0f;
               g_pre.ambRadio.set({0});
           }));
    // misi jarak >15 dua slot -> tanpa duck; release ducking
    // -10 + step 0,2.
    script(c,
           {"GetMissionAudioPosition(ENGINE,1)->POS",
            "duck=" + fbits(-9.8f)},
           {}, "w65 vol misi jauh release",
           run([&](int side) {
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               wr<float>(g_fix[side].radio, kDuckVolume, -10.0f);
               wr<float>(g_fix[side].radio, kDuckStep, 0.2f);
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({kTenth});
               g_pre.musicBits.set({kOne});
               g_pre.missionFinished.set({0, 0});
               g_pre.missionEvent.set({42, 43});
               g_pre.missionPosPick.set({1, 1});
               g_pre.relVec[0] = 20.0f;
               g_pre.relVec[1] = 0.0f;
               g_pre.relVec[2] = 0.0f;
               g_pre.ambRadio.set({0});
           }));
    // release clamp 0: duck -0,1 step 0,2 -> 0, volume -4.
    script(c,
           {"duck=0x00000000",
            "SetChannelVolume(HARDWARE,9029,0,0xC0800000,0)"},
           {}, "w65 vol release clamp",
           run([&](int side) {
               g_fix[side].radio[kActive + kSetBassSetting] = 0;
               wr<float>(g_fix[side].radio, kDuckVolume, -0.1f);
               wr<float>(g_fix[side].radio, kDuckStep, 0.2f);
               g_pre.slowMo.set({0});
               g_pre.effectsBits.set({0});
               g_pre.musicBits.set({kOne});
               g_pre.ambRadio.set({0});
           }));
}

DT_TEST(wave65, w65_radio_retune,
        "_ZN20CAERadioTrackManager21CheckForStationRetuneEv") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_retune)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            f.retune[side](g_fix[side].radio);
            out(radioState(side));
        };
    };
    auto setActive = [](int side, int8_t st) {
        g_fix[side].radio[kActive + kSetStation] = (uint8_t)st;
    };
    auto setRequested = [](int side, int8_t st) {
        g_fix[side].radio[kRequested + kSetStation] = (uint8_t)st;
    };
    // active 0: return sebelum retuneStarted dibersihkan.
    script(c, {"retuneStarted=1"},
           {"GetCutsceneTrackStatus", "StartRadio4"},
           "w65 retune active0 return",
           run([&](int side) { setActive(side, 0); }));
    // input tidak aktif: status 3, pending 0, retunes 0.
    script(c, {"retuneStarted=0"},
           {"GetCutsceneTrackStatus", "StartRadio4"},
           "w65 retune input tidak aktif",
           run([&](int side) {
               wr<int32_t>(g_fix[side].radio, kRadioStatus, 3);
           }));
    // cutscene status != 0: input dilewati, retunes 0 return.
    script(c, {"GetCutsceneTrackStatus(ENGINE)->2"},
           {"StaticGetPlayerVehicleAudioSettings", "StartRadio4",
            "StopRadio"},
           "w65 retune cutscene aktif",
           run([](int) { g_pre.cutscene.set({2}); }));
    // settings null.
    script(c, {"StaticGetPlayerVehicleAudioSettingsForRadio()->null"},
           {"CPad::GetPad", "StartRadio4"},
           "w65 retune settings null",
           run([](int) {
               g_pre.cutscene.set({0});
               g_pre.settingsPick.set({0});
           }));
    // RadioType 1/2/3/4: input dilewati.
    for (int8_t type : {(int8_t)1, (int8_t)2, (int8_t)3,
                        (int8_t)4}) {
        script(c, {"ForRadio()->SETTINGS"},
               {"CPad::GetPad", "StartRadio4"},
               "w65 retune radiotype bukan nol",
               run([type](int side) {
                   g_fix[side].settings[kVehRadioType] =
                       (uint8_t)type;
                   g_pre.cutscene.set({0});
                   g_pre.settingsPick.set({1});
               }));
    }
    // script-retune 8 dari requested 5: retunes 3, lastRetune
    // diperbarui ke time sehingga StartRadio belum jalan di
    // panggilan yang sama (StopRadio+event 22 tetap jalan).
    script(c,
           {"retunes=3", "prevRetunes=0", "display=1",
            "lastRetune=20000", "retuneStarted=1",
            "scriptStation=-1",
            "CAERadioTrackManager::StopRadio(RADIO,null,0)",
            "ReportFrontendAudioEvent(ENGINE,34"},
           {"CPad::GetPad", "ConditionSatisfied", "StartRadio4"},
           "w65 retune script belum start",
           run([&](int side) {
               wr<int32_t>(g_fix[side].radio, kScriptRetuneStation,
                           8);
               g_pre.cutscene.set({0});
               g_pre.settingsPick.set({1});
           }));
    // Next station: retunes 0->1, station 6, tapi waktu belum
    // lewat lastRetune+1500 (lastRetune diperbarui ke time)
    // sehingga tidak start; prev=0.
    script(c,
           {"CPad::GetPad(0)->PAD", "NextStationJustUp(PAD)->1",
            "ConditionSatisfied(64)", "retunes=1", "prevRetunes=0",
            "display=1", "retuneStarted=1"},
           {"LastStationJustUp", "StartRadio4"},
           "w65 retune next belum start",
           run([](int) {
               g_pre.cutscene.set({0});
               g_pre.settingsPick.set({1});
               g_pre.nextStation.set({1});
           }));
    // Last station: retunes -1, station 4 belum start.
    script(c,
           {"NextStationJustUp(PAD)->0",
            "LastStationJustUp(PAD)->1", "ConditionSatisfied(64)",
            "retunes=-1"},
           {"StartRadio4"},
           "w65 retune last belum start",
           run([](int) {
               g_pre.cutscene.set({0});
               g_pre.settingsPick.set({1});
               g_pre.nextStation.set({0});
               g_pre.lastStation.set({1});
           }));
    // Next+Last sama-sama mati, retunes lama 2: station 7
    // start (waktu lewat), prev tetap lama.
    script(c,
           {"NextStationJustUp(PAD)->0",
            "LastStationJustUp(PAD)->0", "StartRadio4(RADIO,7,1",
            "retunes=0", "prevRetunes=0"},
           {"ConditionSatisfied"},
           "w65 retune pending lama start",
           run([&](int side) {
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 2);
               wr<int32_t>(g_fix[side].radio, kPrevRetunesPending,
                           9);
               g_pre.cutscene.set({0});
               g_pre.settingsPick.set({1});
               g_pre.nextStation.set({0});
               g_pre.lastStation.set({0});
           }));
    // Wrap bawah: requested 1 retunes -1 -> station 0 -> +13
    // -> jalur station 13.
    script(c,
           {"CAERadioTrackManager::StopRadio(RADIO,null,0)",
            "ReportFrontendAudioEvent(ENGINE,38",
            "ReportFrontendAudioEvent(ENGINE,35",
            "StartRadio4(RADIO,13,1", "retunes=0"},
           {},
           "w65 retune wrap bawah ke 13",
           run([&](int side) {
               setRequested(side, 1);
               wr<int32_t>(g_fix[side].radio, kRetunesPending, -1);
               g_pre.cutscene.set({1});
           }));
    // Wrap atas: requested 13 retunes 1 -> 14 -> -13 = 1.
    script(c, {"StartRadio4(RADIO,1,1"}, {"StopRadio(RADIO,null,0)\nCAudioEngine"},
           "w65 retune wrap atas ke 1",
           run([&](int side) {
               setRequested(side, 13);
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 1);
               g_pre.cutscene.set({1});
           }));
    // Station 12 diskip naik: requested 11 retunes 1 -> 12
    // -> 13 jalur off.
    script(c,
           {"ReportFrontendAudioEvent(ENGINE,38",
            "StartRadio4(RADIO,13,1"},
           {},
           "w65 retune skip 12 naik ke 13",
           run([&](int side) {
               setRequested(side, 11);
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 1);
               g_pre.cutscene.set({1});
           }));
    // Station 12 diskip turun: requested 13 retunes -1 -> 12
    // -> 11 start.
    script(c, {"StartRadio4(RADIO,11,1"},
           {"ReportFrontendAudioEvent(ENGINE,38"},
           "w65 retune skip 12 turun ke 11",
           run([&](int side) {
               setRequested(side, 13);
               wr<int32_t>(g_fix[side].radio, kRetunesPending, -1);
               g_pre.cutscene.set({1});
           }));
    // active 13: event 25, active -1, event 22, start.
    script(c,
           {"ReportFrontendAudioEvent(ENGINE,37",
            "ReportFrontendAudioEvent(ENGINE,34",
            "StartRadio4(RADIO,7,1"},
           {"StopRadio"},
           "w65 retune active13 start",
           run([&](int side) {
               setActive(side, 13);
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 2);
               g_pre.cutscene.set({1});
           }));
    // Batas delay: time == lastRetune+1500 tidak start.
    script(c, {"retunes=2"}, {"StartRadio4"},
           "w65 retune batas lastRetune sama",
           run([&](int side) {
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 2);
               wr<uint32_t>(g_fix[side].radio, kLastRetuneTime,
                            18500);
               g_pre.cutscene.set({1});
           }));
    // Kamera cepat: delay 4000, time == lastPlay+4000 tidak
    // start; kamera lambat delay 2000 start pada time sama.
    script(c, {"retunes=2"}, {"StartRadio4"},
           "w65 retune kamera cepat batas delay",
           run([&](int side) {
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 2);
               wr<uint32_t>(g_fix[side].radio, kLastPlayStartTime,
                            16000);
               wr<float>(g_fix[side].camera, kCameraSpeed, 1.0f);
               g_pre.cutscene.set({1});
           }));
    script(c, {"StartRadio4(RADIO,7,1"}, {},
           "w65 retune kamera lambat delay 2000",
           run([&](int side) {
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 2);
               wr<uint32_t>(g_fix[side].radio, kLastPlayStartTime,
                            16000);
               wr<float>(g_fix[side].camera, kCameraSpeed, 0.9f);
               g_pre.cutscene.set({1});
           }));
    // prevRetunes saja nonzero: input aktif, lalu station dari
    // retunes 0 -> requested 5 start, prev dibersihkan.
    script(c, {"StartRadio4(RADIO,5,1", "prevRetunes=0"}, {},
           "w65 retune prev saja start",
           run([&](int side) {
               wr<int32_t>(g_fix[side].radio, kRadioStatus, 3);
               wr<int32_t>(g_fix[side].radio, kPrevRetunesPending,
                           4);
               g_pre.cutscene.set({1});
           }));
}

DT_TEST(wave65, w65_radio_concat,
        "_ZN20CAERadioTrackManager26CheckForTrackConcatenationEv") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_concat)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            f.concat[side](g_fix[side].radio);
            out(radioState(side));
        };
    };
    // Seed active: ids 100..104, types 0,1,2,3,4, music
    // 10..14. Geser: ids 101,102,103,104,-1 types 1,2,3,4,6.
    auto setActiveStation = [](int side, int8_t st) {
        g_fix[side].radio[kActive + kSetStation] = (uint8_t)st;
    };
    auto setActiveType = [](int side, int idx, int8_t t) {
        g_fix[side].radio[kActive + kSetTrackTypes + idx] =
            (uint8_t)t;
    };
    script(c, {"GetActiveTrackID(HARDWARE)->999",
               "active=set(ids=100,101,102,103,104"},
           {"GetRandomNumberInRange", "PlayTrack"},
           "w65 concat active beda return",
           run([](int) { g_pre.activeTrack.set({999}); }));
    script(c, {"GetActiveTrackID(HARDWARE)->-1"},
           {"GetRandomNumberInRange", "PlayTrack"},
           "w65 concat track1 negatif return",
           run([](int side) {
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 4, -1);
               g_pre.activeTrack.set({-1});
           }));
    // oldID2 != -1: geser + PlayTrack saja.
    script(c,
           {"active=set(ids=101,102,103,104,-1", "prev=100",
            "prevType=0", "prevMusic=10",
            "PlayTrack(HARDWARE,101,102,0,2,0,0)"},
           {"GetRandomNumberInRange", "ResolveProbability"},
           "w65 concat antrean ada next",
           run([](int) { g_pre.activeTrack.set({101}); }));
    // station 12, frontend menyala: Queue type4 asli x2.
    script(c,
           {"GetRandomNumberInRange(0,900)->901",
            "PlayTrack(HARDWARE,101,"},
           {"ResolveProbability"},
           "w65 concat station12 frontend",
           run([&](int side) {
               setActiveStation(side, 12);
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_fix[side].frontEnd[kFrontEndByte] = 1;
               g_pre.activeTrack.set({101});
               // Queue type4 asli x2; row12 OOB, lihat
               // header (log-beda diperkirakan).
               g_pre.random.set({0, 900, 0, 901});
           }));
    // station 12, probabilitas 0,17 lolos: type1+4+4.
    script(c,
           {"ResolveProbability(" + fbits(0.17f) + ")->1",
            "active=set(ids=101,100,",
            "GetRandomNumberInRange(0,900)->901"},
           {},
           "w65 concat station12 probabilitas lolos",
           run([&](int side) {
               setActiveStation(side, 12);
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               g_pre.resolveProb.set({1});
               // Queue type1 advert + type4 x2 asli;
               // type4 terakhir menulis ids[5]
               // (PlayingID fabrikasi), row12 OOB.
               g_pre.random.set({100, 0, 900, 0, 901});
           }));
    // station 12, probabilitas gagal: type4 x2.
    script(c,
           {"ResolveProbability(" + fbits(0.17f) + ")->0",
            "GetRandomNumberInRange(0,900)->901"},
           {"GetRandomNumberInRange(66,134)"},
           "w65 concat station12 probabilitas gagal",
           run([&](int side) {
               setActiveStation(side, 12);
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               g_pre.resolveProb.set({0});
               g_pre.random.set({0, 900, 0, 901});
           }));
    // station 0, type sesudah geser 4: Queue type2.
    script(c,
           {"CGameLogic::LaRiotsActiveHere()->0",
            "active=set(ids=101,5,103,104,-1",
            "PlayTrack(HARDWARE,101,5,0,2,0,0)"},
           {"ResolveProbability"},
           "w65 concat station0 queue2",
           run([&](int side) {
               setActiveStation(side, 0);
               setActiveType(side, 1, 4);
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               // Queue type2 asli: DJ generic GN
               // [0,38] lewat LaRiots perekam 0.
               g_pre.random.set({5});
           }));
    // tracksSince<=1, prob lolos x2, ident valid: ids[1]
    // diganti ident, Queue type3 index 2.
    script(c,
           {"ResolveProbability(" + fbits(0.5f) + ")->1",
            "active=set(ids=101,1106,1112,1111,1115",
            "PlayTrack(HARDWARE,101,1106,0,2,0,0)"},
           {},
           "w65 concat ident valid queue3",
           run([&](int side) {
               // Station6: ident asli [1100,1110],
               // 1106 di luar bad-range; station5
               // ident 0x782 selalu -1.
               setActiveStation(side, 6);
               setActiveType(side, 1, 4);
               g_fix[side].radio[kTracksSince + 6] = 1;
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               g_pre.resolveProb.set({1, 1});
               g_pre.random.set({1106, 0, 1112, 1115});
           }));
    // ident -1: index tetap 1, Queue type3.
    script(c,
           {"active=set(ids=101,982,981,984,-1",
            "PlayTrack(HARDWARE,101,982,0,2,0,0)"},
           {},
           "w65 concat ident -1 queue3",
           run([&](int side) {
               setActiveType(side, 1, 3);
               g_fix[side].radio[kTracksSince + 5] = 0;
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               // Ident station5 asli selalu -1
               // (0x782), tanpa random ident.
               g_pre.resolveProb.set({1, 1});
               g_pre.random.set({0, 982, 984});
           }));
    // prob kedua gagal: tanpa ident, Queue type3.
    script(c,
           {"active=set(ids=101,982,981,984,-1"},
           {"GetRandomNumberInRange(1922,1922)"},
           "w65 concat prob kedua gagal",
           run([&](int side) {
               setActiveType(side, 1, 5);
               g_fix[side].radio[kTracksSince + 5] = 1;
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               g_pre.resolveProb.set({1, 0});
               g_pre.random.set({0, 982, 984});
           }));
    // tracksSince>1: satu prob, ident valid, Queue type2
    // sukses -> tanpa type1.
    script(c,
           {"active=set(ids=101,1106,1061,104,-1",
            "PlayTrack(HARDWARE,101,1106,0,2,0,0)"},
           {"GetRandomNumberInRange(66,134)"},
           "w65 concat since>1 queue2 sukses",
           run([&](int side) {
               setActiveStation(side, 6);
               setActiveType(side, 1, 4);
               g_fix[side].radio[kTracksSince + 6] = 5;
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               g_pre.resolveProb.set({1});
               // DJ station6: specialPending 0 -> BC
               // 1061 langsung.
               g_fix[side].specialPending = 0;
               g_pre.random.set({1106});
           }));
    // Queue type2 gagal -> Queue type1.
    script(c,
           {"active=set(ids=101,100,103,104,-1",
            "PlayTrack(HARDWARE,101,100,0,2,0,0)"},
           {},
           "w65 concat queue2 gagal queue1",
           run([&](int side) {
               setActiveType(side, 1, 4);
               g_fix[side].radio[kTracksSince + 5] = 5;
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               // Prob concat 0,5 gagal; Queue type2
               // asli gagal (pending 9 + prob DJ
               // generic 0,6 gagal, ids[1]=-1, index
               // tetap), lalu Queue type1 advert.
               g_pre.resolveProb.set({0, 0});
               g_pre.random.set({100});
           }));
    // type sesudah geser di luar 3..5 (2): Queue type3;
    // PlayTrack user flags dari type 7.
    script(c,
           {"active=set(ids=101,982,981,984,-1",
            "PlayTrack(HARDWARE,101,982,0,2,0,0)"},
           {"ResolveProbability"},
           "w65 concat type2 queue3",
           run([&](int side) {
               setActiveType(side, 1, 2);
               wr<int32_t>(g_fix[side].radio,
                           kActive + kSetTrackIDs + 8, -1);
               g_pre.activeTrack.set({101});
               g_pre.random.set({0, 982, 984});
           }));
    // type0==7 dan type1==7 sesudah geser: user flags 1,1.
    script(c, {"PlayTrack(HARDWARE,101,102,0,7,1,1)"},
           {"GetRandomNumberInRange"},
           "w65 concat playtrack user flags",
           run([&](int side) {
               setActiveType(side, 1, 7);
               setActiveType(side, 2, 7);
               g_fix[side].radio[kActive + kSetTrackFlags] = 7;
               g_pre.activeTrack.set({101});
           }));
}

DT_TEST(wave65, w65_radio_display,
        "_ZN20CAERadioTrackManager23DisplayRadioStationNameEv") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_display)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            f.display[side](g_fix[side].radio);
            out(radioState(side));
        };
    };
    script(c, {"state(pending=0"}, {"FindPlayerVehicle", "CFont"},
           "w65 display pause return",
           run([](int side) { g_fix[side].userPause = 1; }));
    script(c, {"state(pending=0"}, {"FindPlayerVehicle", "CFont"},
           "w65 display widescreen return",
           run([](int side) {
               g_fix[side].camera[kCameraWide] = 1;
           }));
    script(c, {"FindPlayerVehicle(-1,0)->null"},
           {"IsVehicleRadioActive", "CFont"},
           "w65 display vehicle null",
           run([](int) { g_pre.vehPick.set({0}); }));
    script(c,
           {"FindPlayerVehicle(-1,0)->VEHICLE\n"
            "FindPlayerVehicle(-1,0)->VEHICLE"},
           {"IsVehicleRadioActive", "CFont"},
           "w65 display vehicle type10",
           run([](int side) {
               wr<int32_t>(g_fix[side].vehicle, kVehicleType, 10);
               g_pre.vehPick.set({1, 1});
           }));
    script(c, {"state(pending=0"},
           {"IsVehicleRadioActive", "CFont"},
           "w65 display vehicle type6",
           run([](int side) {
               wr<int32_t>(g_fix[side].vehicle, kVehicleType, 6);
               g_pre.vehPick.set({1, 1, 1});
           }));
    // Jalur penuh: display flag + aktif -> end=time+2500,
    // station requested 5, warna 7, aspect 800/448<=1,9 x=0,
    // y = min(448-20, 448-10)=428.
    script(c,
           {"IsVehicleRadioActive(RADIO)->1", "display=0",
            "displayEnd=22500",
            "GetRadioStationName(RADIO,5)->NAME",
            "CFont::SetFontStyle(2)", "CFont::SetJustify(0)",
            "CFont::SetBackground(0,0)",
            "CFont::SetWrapx(" + fbits(800.0f) + ")",
            "CFont::SetScale(" + fbits(0.9f) + ")",
            "CFont::SetProportional(1)",
            "CFont::SetOrientation(1)",
            "CFont::SetRightJustifyWrap(" + fbits(0.0f) + ")",
            "CFont::SetEdge(1)",
            "CFont::SetDropColor(rgba(0,0,0,255))",
            "CHudColours::GetRGBA(HUDCOLOUR,7)",
            "CFont::SetColor(rgba(10,20,30,40))",
            "OS_ScreenGetWidth()->800",
            "OS_ScreenGetHeight()->448",
            "CFont::GetHeight(0)->" + fbits(10.0f),
            "CFont::PrintString(" + fbits(0.0f) + "," +
                fbits(428.0f) + ",NAME)",
            "CFont::RenderFontBuffer()"},
           {"EMPTY"},
           "w65 display penuh warna7",
           run([](int side) {
               g_fix[side].radio[kDisplayNewStation] = 1;
               g_pre.vehPick.set({1, 1, 1});
               g_pre.vehActive.set({1});
               g_pre.screenW.set({800});
               g_pre.screenH.set({448});
               g_pre.fontHeightBits.set({0x41200000LL}); // 10.0f
           }));
    // flag + tidak aktif: end utuh (5000 < time 20000) return
    // sebelum nama/font.
    script(c,
           {"IsVehicleRadioActive(RADIO)->0", "display=1",
            "displayEnd=5000"},
           {"GetRadioStationName", "CFont"},
           "w65 display flag tidak aktif kedaluwarsa",
           run([](int side) {
               g_fix[side].radio[kDisplayNewStation] = 1;
               g_pre.vehPick.set({1, 1, 1});
               g_pre.vehActive.set({0});
           }));
    // time tepat == end: return.
    script(c, {"displayEnd=20000"},
           {"GetRadioStationName", "CFont", "IsVehicleRadioActive"},
           "w65 display time sama end",
           run([](int side) {
               wr<uint32_t>(g_fix[side].radio, kDisplayEndTime,
                            20000);
               g_pre.vehPick.set({1, 1, 1});
           }));
    // station 0: requested 0 retunes 0 return sesudah gate
    // waktu (end di masa depan).
    script(c, {"displayEnd=30000"},
           {"GetRadioStationName", "CFont"},
           "w65 display station0 return",
           run([](int side) {
               g_fix[side].radio[kRequested + kSetStation] = 0;
               wr<uint32_t>(g_fix[side].radio, kDisplayEndTime,
                            30000);
               g_pre.vehPick.set({1, 1, 1});
           }));
    // station 12 diskip: requested 11 retunes 1 -> 12 -> 13,
    // warna 9 (retunes nonzero), aspect >1,9 x=100,
    // GetHeight besar -> y = 448-100=348.
    script(c,
           {"GetRadioStationName(RADIO,13)->NAME",
            "CHudColours::GetRGBA(HUDCOLOUR,9)",
            "CFont::PrintString(" + fbits(100.0f) + "," +
                fbits(348.0f) + ",NAME)"},
           {"EMPTY"},
           "w65 display skip12 warna9 aspect lebar",
           run([](int side) {
               g_fix[side].radio[kRequested + kSetStation] = 11;
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 1);
               wr<uint32_t>(g_fix[side].radio, kDisplayEndTime,
                            30000);
               g_pre.vehPick.set({1, 1, 1});
               g_pre.screenW.set({1920});
               g_pre.screenH.set({800});
               g_pre.fontHeightBits.set({0x42C80000LL}); // 100.0f
           }));
    // station <=0: requested 1 retunes -2 -> -1 -> +13 = 12.
    script(c, {"GetRadioStationName(RADIO,12)->NAME",
               "CHudColours::GetRGBA(HUDCOLOUR,9)"},
           {"EMPTY"}, "w65 display wrap bawah 12",
           run([](int side) {
               g_fix[side].radio[kRequested + kSetStation] = 1;
               wr<int32_t>(g_fix[side].radio, kRetunesPending, -2);
               wr<uint32_t>(g_fix[side].radio, kDisplayEndTime,
                            30000);
               g_pre.vehPick.set({1, 1, 1});
               g_pre.screenW.set({800});
               g_pre.screenH.set({448});
               g_pre.fontHeightBits.set({0x41200000LL});
           }));
    // station >13: requested 13 retunes 2 -> 15 -> 2;
    // prevRetunes saja nonzero juga warna 9 diuji terpisah.
    script(c, {"GetRadioStationName(RADIO,2)->NAME"},
           {"EMPTY"}, "w65 display wrap atas 2",
           run([](int side) {
               g_fix[side].radio[kRequested + kSetStation] = 13;
               wr<int32_t>(g_fix[side].radio, kRetunesPending, 2);
               wr<uint32_t>(g_fix[side].radio, kDisplayEndTime,
                            30000);
               g_pre.vehPick.set({1, 1, 1});
               g_pre.screenW.set({800});
               g_pre.screenH.set({448});
               g_pre.fontHeightBits.set({0x41200000LL});
           }));
    script(c, {"CHudColours::GetRGBA(HUDCOLOUR,9)"}, {"EMPTY"},
           "w65 display warna9 prev saja",
           run([](int side) {
               wr<int32_t>(g_fix[side].radio, kPrevRetunesPending,
                           3);
               wr<uint32_t>(g_fix[side].radio, kDisplayEndTime,
                            30000);
               g_pre.vehPick.set({1, 1, 1});
               g_pre.screenW.set({800});
               g_pre.screenH.set({448});
               g_pre.fontHeightBits.set({0x41200000LL});
           }));
}

DT_TEST(wave65, w65_radio_reset,
        "_ZN20CAERadioTrackManager5ResetEv") {
    using namespace wave65;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_reset)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            f.reset[side](g_fix[side].radio);
            out(radioState(side));
            // History: semua -1 atau laporkan penyimpangan.
            Fixture& F = g_fix[side];
            bool histOk = true;
            for (int i = 0; i < 14 && histOk; ++i) {
                for (int j = 0; j < 20; ++j)
                    if (F.musicHist[i][j] != -1) histOk = false;
                for (int j = 0; j < 8; ++j)
                    if (F.identHist[i][j] != -1) histOk = false;
                for (int j = 0; j < 40; ++j)
                    if (F.advertHist[i][j] != -1) histOk = false;
                for (int j = 0; j < 15; ++j)
                    if (F.djHist[i][j] != -1) histOk = false;
            }
            out(std::string("historyAllMinusOne=") +
                (histOk ? "1" : "0"));
        };
    };
    script(c,
           {"CStats::GetFullFavoriteRadioStationList()->LIST",
            "GetRandomNumberInRange(1,13)->9",
            "CAERadioTrackManager::ResetStatistics(RADIO)",
            "pending=0", "display=0", "ready=0", "playPause=0",
            "bassEnh=1", "pausedLast=0", "retuneStarted=0",
            "autoRetune=1", "exitDays=-1", "exitHours=-1",
            "lastRetune=0", "displayEnd=0", "lastExit=0",
            "retuneTime=0", "lastPlay=0", "handle=74565",
            "status=2", "retunes=0", "prevRetunes=0",
            "lastVehStation=-1", "retuneStation=-1",
            "scriptStation=-1", "duck=0x00000000",
            "duckStep=0x00000000", "numInvalid=77", "lastMode=3",
            "specialPending=3", "specialIndex=-1",
            "requested=set(ids=-1,-1,-1,-1,-1,play=-1,prev=-1,"
            "time=0,len=0,flags=2,station=9,bass=0,factor=" +
                fbits(1.5f) +
                ",types=6,6,6,6,6,playType=6,prevType=6,"
                "music=-1,-1,-1,-1,-1,playMusic=-1,prevMusic=-1)",
            "active=set(ids=-1,-1,-1,-1,-1,play=-1,prev=-1,"
            "time=0,len=0,flags=2,station=9,bass=0,factor=" +
                fbits(1.5f),
            "tracking=0:-1/0,1:-1/0",
            "13:-1/0,",
            "listen=2000,2001,2002",
            "2013,",
            "tracksSince=0,0,0",
            "historyAllMinusOne=1"},
           {"EMPTY"},
           "w65 reset penuh autoRetune1",
           run([](int) { g_pre.random.set({9}); }));
    // BassFactor requested khas dipertahankan (quirk) dan
    // disalin ke active; station random batas 1.
    script(c,
           {"GetRandomNumberInRange(1,13)->1", "station=1",
            "factor=" + fbits(-2.25f)},
           {"EMPTY"},
           "w65 reset bassfactor quirk",
           run([](int side) {
               wr<float>(g_fix[side].radio, kRequested + kSetBassFactor,
                         -2.25f);
               wr<float>(g_fix[side].radio, kActive + kSetBassFactor,
                         8.0f);
               g_pre.random.set({1});
           }));
    // MobileSettings auto-retune: 0 -> 0, 0x101 -> 1,
    // 0x100 -> 0 (cast uint8).
    script(c, {"autoRetune=0"}, {"EMPTY"},
           "w65 reset mobile 0",
           run([](int side) {
               wr<int32_t>(g_fix[side].mobile, kMobileAutoRetune, 0);
               g_pre.random.set({13});
           }));
    script(c, {"autoRetune=1"}, {"EMPTY"},
           "w65 reset mobile 0x101",
           run([](int side) {
               wr<int32_t>(g_fix[side].mobile, kMobileAutoRetune,
                           0x101);
               g_pre.random.set({13});
           }));
    script(c, {"autoRetune=0"}, {"EMPTY"},
           "w65 reset mobile 0x100",
           run([](int side) {
               wr<int32_t>(g_fix[side].mobile, kMobileAutoRetune,
                           0x100);
               g_pre.random.set({13});
           }));
}
