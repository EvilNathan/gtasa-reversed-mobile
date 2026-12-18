// Differential A/B wave 64: upgrade parsial gelombang 34 --
// cluster Audio sisa kecil lintas slice (8 simbol, 684 byte:
// CAECutsceneTrackManager::PreloadBeatTrack,
// CAEAudioEnvironment::GetPositionRelativeToCamera(placeable),
// CAEAudioUtility::GetCurrentTimeInMilliseconds,
// CAESmoothFadeThread::SmoothFadeProc,
// CAEAudioUtility::FindVehicleOfPlayer,
// CAESmoothFadeThread::SetBufferVolume,
// CAECutsceneTrackManager::PreloadCutsceneTrack,
// CAEStaticChannel::Play).
// HEAD f9da4cb (wave63), verified 12.636/18.265.
//
// Asal parsial: proposals/worldaudio/07-audio-engine.md
// memberi PreloadBeatTrack/PreloadCutsceneTrack parsial
// (wait=1 busy-wait 1 dtk, SetPostLoadingTimer wall-clock,
// AEAudioHardware::Service mutex/channel fabrikasi, panjang
// gBeatTrackLookup BELUM TERBUKTI), GetPositionRelativeToCamera
// (CPlaceable*) parsial (TheCamera + placeable fabrikasi),
// FindVehicleOfPlayer parsial (cabang attach butuh fabrikasi
// player/ped), GetCurrentTimeInMilliseconds parsial (OS_TimeMS
// wall-clock, hanya bracket); 09-audio-radio-stream-bank.md
// memberi SmoothFadeProc parsial (loop aktif = timing) dan
// SetBufferVolume parsial; 10-audio-hardware-sound-oal.md
// memberi CAEStaticChannel::Play P (vptr per sisi + oalSource
// fake + AL). Alasan itu gugur dengan perekam GOT pola
// wave37-63: 16 sink diganti perekam preset/queue lewat slot
// GOT di kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; semua slot yang ditemukan dipatch),
// dan 3 global data (gBeatTrackLookup, AEAudioHardware,
// CWorld::PlayerInFocus) dialihkan lewat slot GOT-nya ke
// storage fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Tidak ada kamera/player/ped/
// hardware/channel/OAL hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi (cutscene 0x34
// status+0x08/RequestedSettings+0x0C, placeable m_pMat+0x18/
// translate+0x08, matrix tx+0x30, fade 0xA20 requests+0x08
// stride 0x28 state+0x1C/shouldStop+0x18/finishVol+0x0C,
// m_bActive+0xA09, m_bSmoothFadesDisabled+0xA14, channel
// oalSource+0x08/m_bPaused+0x24/m_bLooping+0x30/
// m_bNeedFade+0x34/m_bShouldPlay+0x35/m_dwLoopStart+0x38,
// source sourceId+0x0C/posOffset+0x30, ped attach+0x150,
// entity info+0x5A). Semantik perekam yang memutasi
// dinyatakan eksplisit: CAESmoothFadeThread::Service
// perekam menghitung mundur preset lalu mengosongkan
// m_bActive (mengakhiri loop SmoothFadeProc secara
// deterministik, bukan timing), CAECutsceneTrackManager::
// Service perekam menghitung mundur preset lalu menulis
// m_nCutsceneStatus=2 (mengakhiri wait-loop
// PreloadCutsceneTrack), SetPostLoadingTimer/hardware
// perekam membaca snapshot field cutscene saat dipanggil
// (membuktikan urutan tulis badan). Perekam lain hanya
// mencatat / mengembalikan queue preset. Perilaku di
// seberang sink (isi Service/hardware/OS_TimeMS sungguhan,
// posisi kamera sungguhan, volume OAL sungguhan) bukan
// badan fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-63 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate, png_image,
// mpg123, OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped, CustomBuilding,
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
// CVehicleModelInfo/Models/Vehicle besar, LoadPathSplines,
// CWeapon/CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, DoFade/AppEvent/Pump/TemporaryFPS,
// MaterialUpdateUVAnimCB, LoadPedStats, CloseFile gate,
// SurfaceInfos/UserDisplay/FileMgrInit/PedStatsInit,
// GetNearestDistance, SetupLighting, LoadIniFile/
// PlaceNameProcess, Render_BeforeClouds, PlayerSkin/
// Skidmarks Shutdown gate, RemoveRefsForAtomic, ShCam CB,
// DeleteMarkerObject. (OALSource::SetVolume/ObtainSource
// dan alSourcei di sini hanya sink perekam
// SetBufferVolume/Play, bukan klaim cluster OAL/OpenAL;
// AEAudioHardware hanya global fabrikasi + sink perekam
// PreloadCutsceneTrack, bukan klaim CAEAudioHardware.)
// Di pool Audio yang sama juga ditolak yang lebih murah
// dari cluster ini: D0 CAEAudioChannel/
// CAEStreamingDecoder 4, CAEMP3BankLoader/OALSource/
// CAEStreamingChannel 36, CAEStaticChannel 92;
// CAEAudioHardware LoadSoundBank/LoadSound 20, PlayTrack
// 24, StartTrackPlayback 32, PauseAllSounds 96 (daftar
// hindari); CAEStreamThread Start 20/Check 64/Stop 80
// (AEStream); OALSource::Pause 36/SetZero 108/SetVolume
// 108/Update 124 (OAL); CAEStreamingChannel::Pause 156
// (keluarga AEStream); HasLoadTask 176/AddLoaderTask 220
// (file MP3Bank). Pembanding termurah dinilai ulang dari
// ledger: subset 8 simbol terkecil per class (>=8 sisa,
// tanpa D0, di luar daftar hindari) berikutnya tetap
// CAERadioTrackManager 8/5.212 -- semua class di antaranya
// daftar hindari; subset Models callback 8/656 ditolak
// callback traversal Clump. Preseden wave50/59/60/61/62/63
// menggabungkan cluster kecil satu subsistem: sisa parsial
// Audio di luar yang ditolak di atas adalah cluster ini
// 8/684 (20+24+24+64+100+128+160+164), jauh di bawah
// CAERadioTrackManager.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.737 baris / 1.713 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.729 baris / 1.705 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w64_beat_preload   CAECutsceneTrackManager::PreloadBeatTrack 0x4700A4
//   w64_env_getpos     CAEAudioEnvironment::GetPositionRelativeToCamera(CVector*,CPlaceable*) 0x46C4C0
//   w64_util_time      CAEAudioUtility::GetCurrentTimeInMilliseconds 0x46DE80
//   w64_fade_proc      CAESmoothFadeThread::SmoothFadeProc 0x482FEC
//   w64_util_findveh   CAEAudioUtility::FindVehicleOfPlayer 0x46DE00
//   w64_fade_setvol    CAESmoothFadeThread::SetBufferVolume 0x482F6C
//   w64_cut_preload    CAECutsceneTrackManager::PreloadCutsceneTrack 0x46FFA0
//   w64_static_play    CAEStaticChannel::Play 0x48501C
//
// Cakupan cabang:
// - PreloadBeatTrack: indeks tabel fabrikasi 0/1/5/7 ->
//   PreloadCutsceneTrack(this, nilai uint16 sebagai int16,
//   wait) urut; nilai 0x8001/0xFFFF -> -32767/-1 (cast
//   int16); indeks negatif -2/-1 membaca guard fabrikasi
//   (tanpa bounds-check asli); wait 0/1/2/255 diteruskan
//   apa adanya.
// - GetPositionRelativeToCamera(placeable): m_pMat null ->
//   overload (CVector*,CVector*) menerima PLACEABLE+0x8
//   (m_transform.m_translate); m_pMat terisi -> menerima
//   MATRIX+0x30 (tx); out diteruskan apa adanya.
// - GetCurrentTimeInMilliseconds: OS_TimeMS preset 0/1/
//   0x7FFFFFFF/0x80000000/0xFFFFFFFF -> return uint64
//   zero-extended persis (bukan sign-extended, bukan
//   bracket wall-clock).
// - SmoothFadeProc: m_bActive 0 -> return 0 tanpa sink;
//   aktif + countdown Service 1 -> Service lalu
//   OS_ThreadSleep(1000) sekali; countdown 3 -> tiga
//   siklus urut; m_bActive=2 (nonzero) tetap loop.
// - FindVehicleOfPlayer: FindPlayerVehicle(PlayerInFocus,
//   true) lalu FindPlayerPed(-1) selalu keduanya, urut;
//   vehicle ada -> vehicle (attach diabaikan); vehicle
//   null + ped null -> null; attach null -> null; attach
//   nType low-3-bit 2 (byte 0xFA/0x0A) -> attached; nType
//   3/0 -> null; PlayerInFocus 0/1/3 diteruskan.
// - SetBufferVolume: disabled -> SetVolume langsung,
//   request shouldStop tak disentuh; enabled tanpa match /
//   match source lain / match state cancelled -> SetVolume;
//   match aktif shouldStop -> tanpa SetVolume, state tetap
//   aktif; finishVol dekat (selisih 0,009) / NaN -> tanpa
//   SetVolume (NaN dihitung dekat); selisih tepat 0,01f ->
//   slot dibatalkan + SetVolume; dua match -> hanya yang
//   pertama dibatalkan (break), SetVolume sekali.
// - PreloadCutsceneTrack: wait 0 -> SetPostLoadingTimer
//   (30000) snapshot lama, StopTrack, hardware Service,
//   SetPostLoadingTimer snapshot baru (status 0, TrackID
//   argumen, PlayTime 0), field lain utuh; wait nonzero +
//   countdown Service 1/2 -> loop Service(GetTrackPlayTime
//   preset) + hardware Service + OS_ThreadSleep(1000)
//   sampai status perekam 2; status awal 2 tetap di-reset
//   0 sehingga loop tetap jalan; TrackID negatif.
// - CAEStaticChannel::Play: startTime 0 -> tanpa sink
//   seek, m_bNeedFade=0; volume 0/-0.0 -> m_bPaused=1,
//   volume nonzero/NaN -> 0, m_bShouldPlay(+0x35)=1
//   selalu; startTime nonzero + tidak looping-dari-
//   loopStart -> ConvertFromMsToBytes(startTime sebagai
//   uint32) -> ObtainSource -> alSourcei(sourceId,0x1026,
//   bytes) -> posOffset=bytes, m_bNeedFade=1; looping +
//   loopStart nonzero -> tanpa seek; looping + loopStart
//   0 -> seek; startTime negatif -> ms 4294967246, bytes
//   negatif tersimpan uint32; flags diabaikan.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-16 sink + 3 global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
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

namespace wave64 {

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
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

enum {
    kCutStatus = 0x08,     // m_nCutsceneStatus
    kCutReqTrack = 0x0C,   // m_RequestedSettings.TrackID
    kCutReqPlaying = 0x10, // .PlayingTrackID
    kCutReqPlayTime = 0x14,// .PlayTime
    kCutReqLen = 0x18,     // .TrackLengthMs
    kCutReqFlags = 0x1C,   // .TrackFlags
    kPlaceTranslate = 0x08,// m_transform.m_translate
    kPlaceMat = 0x18,      // m_pMat
    kMatrixTx = 0x30,      // CMatrix::tx
    kFadeRequests = 0x08,  // m_fadeRequests[64]
    kFadeStride = 0x28,    // FadeRequest
    kReqSource = 0x00,     // FadeRequest::oalSource
    kReqFinishVol = 0x0C,  // .finishVol
    kReqShouldStop = 0x18, // .shouldStop
    kReqState = 0x1C,      // .state
    kFadeActive = 0xA09,   // m_bActive
    kFadeDisabled = 0xA14, // m_bSmoothFadesDisabled
    kChanSource = 0x08,    // CAEAudioChannel::oalSource
    kChanPaused = 0x24,    // m_bPaused
    kChanLooping = 0x30,   // m_bLooping
    kChanNeedFade = 0x34,  // m_bNeedFade
    kChanShouldPlay = 0x35,// derived m_bShouldPlay
    kChanLoopStart = 0x38, // m_dwLoopStart
    kSrcId = 0x0C,         // OALSource::sourceId
    kSrcPosOffset = 0x30,  // OALSource::posOffset
    kPedAttach = 0x150,    // CPed::m_pAttachToEntity
    kEntInfo = 0x5A,       // CEntity::m_info (nType low 3 bit)
};

struct Fixture {
    alignas(16) unsigned char cutscene[0x34];
    alignas(16) unsigned char hardware[0x40];
    alignas(16) uint16_t beatTable[16];
    alignas(16) unsigned char placeable[0x20];
    alignas(16) unsigned char matrix[0x50];
    alignas(16) unsigned char outVec[0x10];
    alignas(16) unsigned char fade[0xA20];
    alignas(16) unsigned char source[0x40];
    alignas(16) unsigned char otherSource[0x40];
    alignas(16) unsigned char channel[0x68];
    alignas(16) unsigned char ped[0x160];
    alignas(16) unsigned char vehicle[0x80];
    alignas(16) unsigned char attached[0x80];
    uint8_t playerInFocus = 0;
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
        {F.cutscene, sizeof F.cutscene, "CUTSCENE"},
        {F.hardware, sizeof F.hardware, "HARDWARE"},
        {reinterpret_cast<const unsigned char*>(F.beatTable),
         sizeof F.beatTable, "BEATTABLE"},
        {F.placeable, sizeof F.placeable, "PLACEABLE"},
        {F.matrix, sizeof F.matrix, "MATRIX"},
        {F.outVec, sizeof F.outVec, "OUTVEC"},
        {F.fade, sizeof F.fade, "FADE"},
        {F.source, sizeof F.source, "SOURCE"},
        {F.otherSource, sizeof F.otherSource, "OTHERSOURCE"},
        {F.channel, sizeof F.channel, "CHANNEL"},
        {F.ped, sizeof F.ped, "PED"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.attached, sizeof F.attached, "ATTACHED"},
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
    Queue timeMs;     // OS_TimeMS return (uint32)
    Queue vehPick;    // 0=null, 1=VEHICLE
    Queue pedPick;    // 0=null, 1=PED
    Queue playTime;   // GetTrackPlayTime return
    Queue convBytes;  // ConvertFromMsToBytes return
    long long fadeCountdown = -1; // Service perekam -> m_bActive=0
    long long cutCountdown = -1;  // Service perekam -> status=2
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

std::string cutSnapshot(int side) {
    Fixture& F = g_fix[side];
    return "status=" + num(rd<int32_t>(F.cutscene, kCutStatus)) +
           ",reqTrack=" + num(rd<int32_t>(F.cutscene, kCutReqTrack)) +
           ",reqPlayTime=" +
           num(rd<int32_t>(F.cutscene, kCutReqPlayTime));
}

// ---------------------------------------------------------- perekam
void rec_PreloadCutscene(void* self, int16_t track, uint8_t wait) {
    out("CAECutsceneTrackManager::PreloadCutsceneTrack(" +
        tagPtr(self) + "," + num(track) + "," + num(wait) + ")");
}
void rec_GetPosVec(void* outp, void* pos) {
    out("CAEAudioEnvironment::GetPositionRelativeToCamera(" +
        tagPtr(outp) + "," + tagPtr(pos) + ")");
}
uint32_t rec_OS_TimeMS() {
    std::string mark;
    long long ret = g_pre.timeMs.next(0, mark);
    out("OS_TimeMS()->" + unum((uint32_t)ret) + mark);
    return (uint32_t)ret;
}
void rec_FadeService(void* self) {
    Fixture& F = g_fix[g_side];
    out("CAESmoothFadeThread::Service(" + tagPtr(self) +
        ",active=" + num(F.fade[kFadeActive]) + ")");
    if (g_pre.fadeCountdown > 0 && --g_pre.fadeCountdown == 0)
        F.fade[kFadeActive] = 0;
}
void rec_OS_ThreadSleep(int32_t ms) {
    out("OS_ThreadSleep(" + num(ms) + ")");
}
void* rec_FindPlayerVehicle(int32_t idx, bool /*unused*/) {
    std::string mark;
    long long pick = g_pre.vehPick.next(0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].vehicle : nullptr;
    out("FindPlayerVehicle(" + num(idx) + ",1)->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_FindPlayerPed(int32_t idx) {
    std::string mark;
    long long pick = g_pre.pedPick.next(0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].ped : nullptr;
    out("FindPlayerPed(" + num(idx) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_SetVolume(void* self, float vol) {
    out("OALSource::SetVolume(" + tagPtr(self) + "," + fbits(vol) +
        ")");
}
void rec_SetPostLoadingTimer(int32_t ms) {
    out("SetPostLoadingTimer(" + num(ms) + "," +
        cutSnapshot(g_side) + ")");
}
void rec_HWStopTrack(void* self) {
    out("CAEAudioHardware::StopTrack(" + tagPtr(self) + "," +
        cutSnapshot(g_side) + ")");
}
void rec_HWService(void* self) {
    out("CAEAudioHardware::Service(" + tagPtr(self) + "," +
        cutSnapshot(g_side) + ")");
}
int32_t rec_HWGetTrackPlayTime(void* self) {
    std::string mark;
    long long ret = g_pre.playTime.next(0, mark);
    out("CAEAudioHardware::GetTrackPlayTime(" + tagPtr(self) +
        ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void rec_CutsceneService(void* self, int32_t playTime) {
    Fixture& F = g_fix[g_side];
    out("CAECutsceneTrackManager::Service(" + tagPtr(self) + "," +
        num(playTime) + "," + cutSnapshot(g_side) + ")");
    if (g_pre.cutCountdown > 0 && --g_pre.cutCountdown == 0)
        wr<int32_t>(F.cutscene, kCutStatus, 2);
}
int32_t rec_ConvertMsToBytes(void* self, uint32_t ms) {
    std::string mark;
    long long ret = g_pre.convBytes.next(0, mark);
    out("CAEAudioChannel::ConvertFromMsToBytes(" + tagPtr(self) +
        "," + unum(ms) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void rec_ObtainSource(void* self) {
    out("OALSource::ObtainSource(" + tagPtr(self) + ")");
}
void rec_alSourcei(uint32_t source, int32_t param, int32_t value) {
    out("alSourcei(" + unum(source) + "," + num(param) + "," +
        num(value) + ")");
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.cutscene[0] = 1; // m_bStartCutscenePlayback
    F.cutscene[1] = 1; // m_bManuallyPauseTrack
    wr<int32_t>(F.cutscene, kCutStatus, 7);
    wr<int32_t>(F.cutscene, kCutReqTrack, 111);
    wr<int32_t>(F.cutscene, kCutReqPlaying, 333);
    wr<int32_t>(F.cutscene, kCutReqPlayTime, 222);
    wr<int32_t>(F.cutscene, kCutReqLen, 444);
    F.cutscene[kCutReqFlags] = 0x2A;
    // Tabel beat: slot GOT menunjuk beatTable+4, jadi indeks
    // -4..11 terbaca; nilai khas per indeks.
    for (int i = 0; i < 16; ++i) F.beatTable[i] = (uint16_t)(900 + i);
    F.beatTable[2] = 0x8001; // indeks -2
    F.beatTable[3] = 0xFFFF; // indeks -1
    F.beatTable[4] = 180;    // indeks 0
    F.beatTable[5] = 175;    // indeks 1
    F.beatTable[6] = 0x1234; // indeks 2
    F.beatTable[9] = 0x8000; // indeks 5
    F.beatTable[11] = 42;    // indeks 7
    wr<void*>(F.placeable, kPlaceMat, nullptr);
    for (int i = 0; i < 64; ++i) {
        unsigned char* req = F.fade + kFadeRequests + i * kFadeStride;
        wr<void*>(req, kReqSource, nullptr);
        wr<float>(req, kReqFinishVol, 0.0f);
        req[kReqShouldStop] = 0;
        wr<int32_t>(req, kReqState, 0);
    }
    F.fade[kFadeActive] = 0;
    F.fade[kFadeDisabled] = 0;
    wr<uint32_t>(F.source, kSrcId, 77);
    wr<uint32_t>(F.source, kSrcPosOffset, 999);
    wr<uint32_t>(F.otherSource, kSrcId, 78);
    wr<uint32_t>(F.otherSource, kSrcPosOffset, 888);
    wr<void*>(F.channel, kChanSource, F.source);
    F.channel[kChanPaused] = 9;
    F.channel[kChanLooping] = 0;
    F.channel[kChanNeedFade] = 9;
    F.channel[kChanShouldPlay] = 9;
    wr<uint32_t>(F.channel, kChanLoopStart, 0);
    wr<void*>(F.ped, kPedAttach, nullptr);
    F.attached[kEntInfo] = 0;
    F.vehicle[kEntInfo] = 2;
    F.playerInFocus = 1;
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

constexpr uint32_t kM_beat = 1u << 0;
constexpr uint32_t kM_env = 1u << 1;
constexpr uint32_t kM_time = 1u << 2;
constexpr uint32_t kM_fadeProc = 1u << 3;
constexpr uint32_t kM_findVeh = 1u << 4;
constexpr uint32_t kM_setVol = 1u << 5;
constexpr uint32_t kM_cut = 1u << 6;
constexpr uint32_t kM_play = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN23CAECutsceneTrackManager20PreloadCutsceneTrackEsh",
     reinterpret_cast<void*>(&rec_PreloadCutscene), kM_beat},
    {"_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorS1_",
     reinterpret_cast<void*>(&rec_GetPosVec), kM_env},
    {"_Z9OS_TimeMSv", reinterpret_cast<void*>(&rec_OS_TimeMS),
     kM_time},
    {"_ZN19CAESmoothFadeThread7ServiceEv",
     reinterpret_cast<void*>(&rec_FadeService), kM_fadeProc},
    {"_Z14OS_ThreadSleepi",
     reinterpret_cast<void*>(&rec_OS_ThreadSleep),
     kM_fadeProc | kM_cut},
    {"_Z17FindPlayerVehicleib",
     reinterpret_cast<void*>(&rec_FindPlayerVehicle), kM_findVeh},
    {"_Z13FindPlayerPedi",
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_findVeh},
    {"_ZN9OALSource9SetVolumeEf",
     reinterpret_cast<void*>(&rec_SetVolume), kM_setVol},
    {"_Z19SetPostLoadingTimeri",
     reinterpret_cast<void*>(&rec_SetPostLoadingTimer), kM_cut},
    {"_ZN16CAEAudioHardware9StopTrackEv",
     reinterpret_cast<void*>(&rec_HWStopTrack), kM_cut},
    {"_ZN16CAEAudioHardware7ServiceEv",
     reinterpret_cast<void*>(&rec_HWService), kM_cut},
    {"_ZN16CAEAudioHardware16GetTrackPlayTimeEv",
     reinterpret_cast<void*>(&rec_HWGetTrackPlayTime), kM_cut},
    {"_ZN23CAECutsceneTrackManager7ServiceEi",
     reinterpret_cast<void*>(&rec_CutsceneService), kM_cut},
    {"_ZN15CAEAudioChannel20ConvertFromMsToBytesEj",
     reinterpret_cast<void*>(&rec_ConvertMsToBytes), kM_play},
    {"_ZN9OALSource12ObtainSourceEv",
     reinterpret_cast<void*>(&rec_ObtainSource), kM_play},
    {"alSourcei", reinterpret_cast<void*>(&rec_alSourcei), kM_play},
};

struct DataSlot {
    const char* name;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"gBeatTrackLookup",
     {&g_fix[0].beatTable[4], &g_fix[1].beatTable[4]}, kM_beat},
    {"AEAudioHardware", {g_fix[0].hardware, g_fix[1].hardware},
     kM_cut},
    {"_ZN6CWorld13PlayerInFocusE",
     {&g_fix[0].playerInFocus, &g_fix[1].playerInFocus}, kM_findVeh},
};

using PreloadFn = void (*)(void*, int16_t, uint8_t);
using GetPosFn = void (*)(void*, void*);
using TimeFn = uint64_t (*)();
using FadeProcFn = uint32_t (*)(void*);
using FindVehFn = void* (*)();
using SetVolFn = void (*)(void*, void*, float);
using PlayFn = void (*)(void*, int16_t, int8_t, float);
struct Fns {
    PreloadFn beat[2];
    GetPosFn env[2];
    TimeFn time[2];
    FadeProcFn fadeProc[2];
    FindVehFn findVeh[2];
    SetVolFn setVol[2];
    PreloadFn cut[2];
    PlayFn play[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN23CAECutsceneTrackManager16PreloadBeatTrackEsh",
                f.beat[0], f.beat[1]) ||
        !c.pair("_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorP10CPlaceable",
                f.env[0], f.env[1]) ||
        !c.pair("_ZN15CAEAudioUtility28GetCurrentTimeInMillisecondsEv",
                f.time[0], f.time[1]) ||
        !c.pair("_ZN19CAESmoothFadeThread14SmoothFadeProcEPv",
                f.fadeProc[0], f.fadeProc[1]) ||
        !c.pair("_ZN15CAEAudioUtility19FindVehicleOfPlayerEv",
                f.findVeh[0], f.findVeh[1]) ||
        !c.pair("_ZN19CAESmoothFadeThread15SetBufferVolumeEP9OALSourcef",
                f.setVol[0], f.setVol[1]) ||
        !c.pair("_ZN23CAECutsceneTrackManager20PreloadCutsceneTrackEsh",
                f.cut[0], f.cut[1]) ||
        !c.pair("_ZN16CAEStaticChannel4PlayEsaf", f.play[0],
                f.play[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.beat[side]);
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
            c.check(found, (std::string("w64 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.name)
                               .c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + d.name,
                           d.value[side], found);
            patchSlots(side, d.name, d.value[side], found);
            c.check(found, (std::string("w64 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.name)
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w64 GOT patch sink+global audio sisa");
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

std::string cutState(int side) {
    Fixture& F = g_fix[side];
    return "state(start=" + num(F.cutscene[0]) +
           ",manual=" + num(F.cutscene[1]) + "," +
           cutSnapshot(side) +
           ",reqPlaying=" +
           num(rd<int32_t>(F.cutscene, kCutReqPlaying)) +
           ",reqLen=" + num(rd<int32_t>(F.cutscene, kCutReqLen)) +
           ",reqFlags=" + num(F.cutscene[kCutReqFlags]) + ")";
}
void setReq(int side, int idx, void* src, int32_t state,
            uint8_t shouldStop, float finishVol) {
    Fixture& F = g_fix[side];
    unsigned char* req = F.fade + kFadeRequests + idx * kFadeStride;
    wr<void*>(req, kReqSource, src);
    wr<float>(req, kReqFinishVol, finishVol);
    req[kReqShouldStop] = shouldStop;
    wr<int32_t>(req, kReqState, state);
}
std::string reqState(int side, int idx) {
    Fixture& F = g_fix[side];
    const unsigned char* req =
        F.fade + kFadeRequests + idx * kFadeStride;
    return "req" + num(idx) + "(state=" +
           num(rd<int32_t>(req, kReqState)) + ")";
}

} // namespace wave64

// ------------------------------------------------------------- cases
DT_TEST(wave64, w64_beat_preload,
        "_ZN23CAECutsceneTrackManager16PreloadBeatTrackEsh") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_beat)) return;
    auto run = [&](int16_t idx, uint8_t wait) {
        return [&, idx, wait](int side) {
            f.beat[side](g_fix[side].cutscene, idx, wait);
            out(cutState(side));
        };
    };
    script(c,
           {"CAECutsceneTrackManager::PreloadCutsceneTrack(CUTSCENE,180,0)"},
           {"175"}, "w64 beat idx0 wait0", run(0, 0));
    script(c,
           {"CAECutsceneTrackManager::PreloadCutsceneTrack(CUTSCENE,175,1)"},
           {"180"}, "w64 beat idx1 wait1", run(1, 1));
    script(c,
           {"CAECutsceneTrackManager::PreloadCutsceneTrack(CUTSCENE,-32768,255)"},
           {}, "w64 beat idx5 cast int16 wait255", run(5, 255));
    script(c,
           {"CAECutsceneTrackManager::PreloadCutsceneTrack(CUTSCENE,4660,2)"},
           {}, "w64 beat idx2 wait2", run(2, 2));
    script(c,
           {"CAECutsceneTrackManager::PreloadCutsceneTrack(CUTSCENE,-32767,0)"},
           {}, "w64 beat idx-2 guard", run(-2, 0));
    script(c,
           {"CAECutsceneTrackManager::PreloadCutsceneTrack(CUTSCENE,-1,1)"},
           {}, "w64 beat idx-1 guard", run(-1, 1));
    script(c,
           {"CAECutsceneTrackManager::PreloadCutsceneTrack(CUTSCENE,42,0)",
            "state(start=1,manual=1,status=7,reqTrack=111,"
            "reqPlayTime=222,reqPlaying=333,reqLen=444,reqFlags=42)"},
           {}, "w64 beat idx7 this utuh", run(7, 0));
}

DT_TEST(wave64, w64_env_getpos,
        "_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorP10CPlaceable") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_env)) return;
    script(c,
           {"CAEAudioEnvironment::GetPositionRelativeToCamera(OUTVEC,PLACEABLE+0x8)"},
           {"MATRIX"}, "w64 env tanpa matrix", [&](int side) {
               f.env[side](g_fix[side].outVec,
                           g_fix[side].placeable);
           });
    script(c,
           {"CAEAudioEnvironment::GetPositionRelativeToCamera(OUTVEC,MATRIX+0x30)"},
           {"PLACEABLE+0x8"}, "w64 env dengan matrix",
           [&](int side) {
               wr<void*>(g_fix[side].placeable, kPlaceMat,
                         g_fix[side].matrix);
               f.env[side](g_fix[side].outVec,
                           g_fix[side].placeable);
           });
}

DT_TEST(wave64, w64_util_time,
        "_ZN15CAEAudioUtility28GetCurrentTimeInMillisecondsEv") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_time)) return;
    auto run = [&](long long preset) {
        return [&, preset](int side) {
            g_pre.timeMs.set({preset});
            out("return=" + unum(f.time[side]()));
        };
    };
    script(c, {"OS_TimeMS()->0", "return=0"}, {"EMPTY"},
           "w64 time nol", run(0));
    script(c, {"OS_TimeMS()->1", "return=1"}, {"EMPTY"},
           "w64 time satu", run(1));
    script(c, {"return=2147483647"}, {"EMPTY"}, "w64 time 2^31-1",
           run(2147483647LL));
    script(c, {"return=2147483648"}, {"EMPTY"},
           "w64 time 2^31 zero-extend", run(2147483648LL));
    script(c, {"OS_TimeMS()->4294967295", "return=4294967295"},
           {"EMPTY", "return=18446744073709551615"},
           "w64 time max uint32 zero-extend", run(4294967295LL));
}

DT_TEST(wave64, w64_fade_proc,
        "_ZN19CAESmoothFadeThread14SmoothFadeProcEPv") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_fadeProc)) return;
    auto state = [&](int side) {
        out("state(active=" +
            num(g_fix[side].fade[kFadeActive]) + ")");
    };
    script(c, {"return=0", "state(active=0)"},
           {"Service", "OS_ThreadSleep"}, "w64 fadeproc inactive",
           [&](int side) {
               out("return=" + unum(f.fadeProc[side](
                                      g_fix[side].fade)));
               state(side);
           });
    script(c,
           {"CAESmoothFadeThread::Service(FADE,active=1)\n"
            "OS_ThreadSleep(1000)",
            "return=0", "state(active=0)"},
           {}, "w64 fadeproc satu siklus", [&](int side) {
               g_fix[side].fade[kFadeActive] = 1;
               g_pre.fadeCountdown = 1;
               out("return=" + unum(f.fadeProc[side](
                                      g_fix[side].fade)));
               state(side);
           });
    script(c,
           {"CAESmoothFadeThread::Service(FADE,active=1)\n"
            "OS_ThreadSleep(1000)\n"
            "CAESmoothFadeThread::Service(FADE,active=1)\n"
            "OS_ThreadSleep(1000)\n"
            "CAESmoothFadeThread::Service(FADE,active=1)\n"
            "OS_ThreadSleep(1000)",
            "return=0"},
           {}, "w64 fadeproc tiga siklus", [&](int side) {
               g_fix[side].fade[kFadeActive] = 1;
               g_pre.fadeCountdown = 3;
               out("return=" + unum(f.fadeProc[side](
                                      g_fix[side].fade)));
               state(side);
           });
    script(c,
           {"CAESmoothFadeThread::Service(FADE,active=2)",
            "return=0", "state(active=0)"},
           {}, "w64 fadeproc active nonzero", [&](int side) {
               g_fix[side].fade[kFadeActive] = 2;
               g_pre.fadeCountdown = 1;
               out("return=" + unum(f.fadeProc[side](
                                      g_fix[side].fade)));
               state(side);
           });
}

DT_TEST(wave64, w64_util_findveh,
        "_ZN15CAEAudioUtility19FindVehicleOfPlayerEv") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_findVeh)) return;
    auto run = [&](long long veh, long long ped, uint8_t focus,
                   int attach, int info) {
        return [&, veh, ped, focus, attach, info](int side) {
            Fixture& F = g_fix[side];
            F.playerInFocus = focus;
            if (attach)
                wr<void*>(F.ped, kPedAttach, F.attached);
            F.attached[kEntInfo] = (uint8_t)info;
            g_pre.vehPick.set({veh});
            g_pre.pedPick.set({ped});
            out("return=" + tagPtr(f.findVeh[side]()));
        };
    };
    script(c,
           {"FindPlayerVehicle(1,1)->VEHICLE\nFindPlayerPed(-1)->PED",
            "return=VEHICLE"},
           {"EMPTY"}, "w64 findveh vehicle ada attach diabaikan",
           run(1, 1, 1, 1, 2));
    script(c,
           {"FindPlayerVehicle(0,1)->null\nFindPlayerPed(-1)->null",
            "return=null"},
           {}, "w64 findveh keduanya null focus0",
           run(0, 0, 0, 0, 2));
    script(c, {"return=null"}, {}, "w64 findveh attach null",
           run(0, 1, 3, 0, 2));
    script(c,
           {"FindPlayerVehicle(3,1)->null", "return=ATTACHED"}, {},
           "w64 findveh attach nType2 byte 0xFA",
           run(0, 1, 3, 1, 0xFA));
    script(c, {"return=ATTACHED"}, {},
           "w64 findveh attach nType low3 dari 0x0A",
           run(0, 1, 1, 1, 0x0A));
    script(c, {"return=null"}, {}, "w64 findveh attach nType3",
           run(0, 1, 1, 1, 3));
    script(c, {"return=null"}, {}, "w64 findveh attach nType0",
           run(0, 1, 1, 1, 0));
}

DT_TEST(wave64, w64_fade_setvol,
        "_ZN19CAESmoothFadeThread15SetBufferVolumeEP9OALSourcef") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_setVol)) return;
    auto call = [&](int side, float vol) {
        f.setVol[side](g_fix[side].fade, g_fix[side].source, vol);
        out("state(" + reqState(side, 0) + "," +
            reqState(side, 1) + ")");
    };
    script(c,
           {"OALSource::SetVolume(SOURCE,0x3F000000)",
            "req0(state=1)"},
           {}, "w64 setvol disabled langsung", [&](int side) {
               g_fix[side].fade[kFadeDisabled] = 1;
               setReq(side, 0, g_fix[side].source, 1, 1, 0.0f);
               call(side, 0.5f);
           });
    script(c, {"OALSource::SetVolume(SOURCE,0x3F000000)"}, {},
           "w64 setvol tanpa match", [&](int side) {
               call(side, 0.5f);
           });
    script(c,
           {"OALSource::SetVolume(SOURCE,0x3F000000)",
            "req0(state=1)"},
           {}, "w64 setvol match source lain", [&](int side) {
               setReq(side, 0, g_fix[side].otherSource, 1, 1,
                      0.0f);
               call(side, 0.5f);
           });
    script(c,
           {"OALSource::SetVolume(SOURCE,0x3F000000)",
            "req0(state=2)"},
           {}, "w64 setvol match sudah cancelled",
           [&](int side) {
               setReq(side, 0, g_fix[side].source, 2, 1, 0.0f);
               call(side, 0.5f);
           });
    script(c, {"req0(state=1)"}, {"SetVolume"},
           "w64 setvol match shouldStop ditelan", [&](int side) {
               setReq(side, 0, g_fix[side].source, 1, 1, 0.0f);
               call(side, 0.5f);
           });
    script(c, {"req0(state=1)"}, {"SetVolume"},
           "w64 setvol finishVol dekat ditelan", [&](int side) {
               setReq(side, 0, g_fix[side].source, 1, 0, 0.0f);
               call(side, 0.009f);
           });
    script(c, {"req0(state=1)"}, {"SetVolume"},
           "w64 setvol finishVol NaN dihitung dekat",
           [&](int side) {
               uint32_t nanBits = 0x7FC00000;
               float nan;
               std::memcpy(&nan, &nanBits, sizeof nan);
               setReq(side, 0, g_fix[side].source, 1, 0, nan);
               call(side, 1.0f);
           });
    script(c,
           {"OALSource::SetVolume(SOURCE,0x3C23D70A)",
            "req0(state=2)"},
           {}, "w64 setvol selisih tepat 0,01 batalkan",
           [&](int side) {
               setReq(side, 0, g_fix[side].source, 1, 0, 0.0f);
               call(side, 0.01f);
           });
    script(c,
           {"OALSource::SetVolume(SOURCE,0x3F000000)",
            "req0(state=2)", "req1(state=1)"},
           {}, "w64 setvol dua match break pertama",
           [&](int side) {
               setReq(side, 0, g_fix[side].source, 1, 0, 0.0f);
               setReq(side, 1, g_fix[side].source, 1, 0, 0.0f);
               call(side, 0.5f);
           });
    script(c,
           {"OALSource::SetVolume(SOURCE,0x3F000000)",
            "req0(state=1)", "req1(state=2)"},
           {}, "w64 setvol match slot kedua", [&](int side) {
               setReq(side, 0, g_fix[side].otherSource, 1, 0,
                      0.0f);
               setReq(side, 1, g_fix[side].source, 1, 0, 0.0f);
               call(side, 0.5f);
           });
}

DT_TEST(wave64, w64_cut_preload,
        "_ZN23CAECutsceneTrackManager20PreloadCutsceneTrackEsh") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_cut)) return;
    script(c,
           {"SetPostLoadingTimer(30000,status=7,reqTrack=111,"
            "reqPlayTime=222)\n"
            "CAEAudioHardware::StopTrack(HARDWARE,status=0,"
            "reqTrack=55,reqPlayTime=0)\n"
            "CAEAudioHardware::Service(HARDWARE,status=0,"
            "reqTrack=55,reqPlayTime=0)\n"
            "SetPostLoadingTimer(30000,status=0,reqTrack=55,"
            "reqPlayTime=0)",
            "state(start=1,manual=1,status=0,reqTrack=55,"
            "reqPlayTime=0,reqPlaying=333,reqLen=444,reqFlags=42)"},
           {"OS_ThreadSleep", "CAECutsceneTrackManager::Service"},
           "w64 cut wait0 urutan+field utuh", [&](int side) {
               f.cut[side](g_fix[side].cutscene, 55, 0);
               out(cutState(side));
           });
    script(c,
           {"CAEAudioHardware::GetTrackPlayTime(HARDWARE)->-2\n"
            "CAECutsceneTrackManager::Service(CUTSCENE,-2,"
            "status=0,reqTrack=55,reqPlayTime=0)\n"
            "CAEAudioHardware::Service(HARDWARE,status=2,"
            "reqTrack=55,reqPlayTime=0)\n"
            "OS_ThreadSleep(1000)\n"
            "SetPostLoadingTimer(30000,status=2,reqTrack=55,"
            "reqPlayTime=0)"},
           {"EMPTY"}, "w64 cut wait1 satu putaran", [&](int side) {
               g_pre.playTime.set({-2});
               g_pre.cutCountdown = 1;
               f.cut[side](g_fix[side].cutscene, 55, 1);
               out(cutState(side));
           });
    script(c,
           {"CAECutsceneTrackManager::Service(CUTSCENE,10,",
            "CAECutsceneTrackManager::Service(CUTSCENE,-2,",
            "state(start=1,manual=1,status=2,reqTrack=-5,"},
           {"EMPTY"}, "w64 cut wait2 dua putaran track negatif",
           [&](int side) {
               g_pre.playTime.set({10, -2});
               g_pre.cutCountdown = 2;
               f.cut[side](g_fix[side].cutscene, -5, 2);
               out(cutState(side));
           });
    script(c,
           {"CAECutsceneTrackManager::Service(CUTSCENE,0,"
            "status=0,reqTrack=55,reqPlayTime=0)"},
           {"EMPTY"},
           "w64 cut status awal 2 tetap reset+loop",
           [&](int side) {
               wr<int32_t>(g_fix[side].cutscene, kCutStatus, 2);
               g_pre.playTime.set({0});
               g_pre.cutCountdown = 1;
               f.cut[side](g_fix[side].cutscene, 55, 1);
               out(cutState(side));
           });
}

DT_TEST(wave64, w64_static_play, "_ZN16CAEStaticChannel4PlayEsaf") {
    using namespace wave64;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_play)) return;
    auto state = [&](int side) {
        Fixture& F = g_fix[side];
        out("state(needFade=" + num(F.channel[kChanNeedFade]) +
            ",paused=" + num(F.channel[kChanPaused]) +
            ",shouldPlay=" + num(F.channel[kChanShouldPlay]) +
            ",posOffset=" +
            unum(rd<uint32_t>(F.source, kSrcPosOffset)) + ")");
    };
    script(c,
           {"state(needFade=0,paused=0,shouldPlay=1,posOffset=999)"},
           {"ConvertFromMsToBytes", "ObtainSource", "alSourcei"},
           "w64 play start0 volume nonzero", [&](int side) {
               f.play[side](g_fix[side].channel, 0, 0, 1.5f);
               state(side);
           });
    script(c, {"state(needFade=0,paused=1,shouldPlay=1"}, {},
           "w64 play volume nol paused", [&](int side) {
               f.play[side](g_fix[side].channel, 0, 3, 0.0f);
               state(side);
           });
    script(c, {"state(needFade=0,paused=1,shouldPlay=1"}, {},
           "w64 play volume -0 paused flags diabaikan",
           [&](int side) {
               f.play[side](g_fix[side].channel, 0, -1, -0.0f);
               state(side);
           });
    script(c, {"state(needFade=0,paused=0,shouldPlay=1"}, {},
           "w64 play volume NaN tidak paused", [&](int side) {
               uint32_t nanBits = 0x7FC00000;
               float nan;
               std::memcpy(&nan, &nanBits, sizeof nan);
               f.play[side](g_fix[side].channel, 0, 0, nan);
               state(side);
           });
    script(c,
           {"CAEAudioChannel::ConvertFromMsToBytes(CHANNEL,100)"
            "->12345\n"
            "OALSource::ObtainSource(SOURCE)\n"
            "alSourcei(77,4134,12345)",
            "state(needFade=1,paused=0,shouldPlay=1,"
            "posOffset=12345)"},
           {"EMPTY"}, "w64 play seek tidak looping", [&](int side) {
               g_pre.convBytes.set({12345});
               f.play[side](g_fix[side].channel, 100, 0, 1.5f);
               state(side);
           });
    script(c,
           {"alSourcei(77,4134,222)",
            "state(needFade=1,paused=1,shouldPlay=1,posOffset=222)"},
           {"EMPTY"}, "w64 play looping loopStart0 tetap seek",
           [&](int side) {
               g_fix[side].channel[kChanLooping] = 1;
               g_pre.convBytes.set({222});
               f.play[side](g_fix[side].channel, 100, 0, 0.0f);
               state(side);
           });
    script(c,
           {"state(needFade=0,paused=0,shouldPlay=1,posOffset=999)"},
           {"ConvertFromMsToBytes", "alSourcei"},
           "w64 play looping loopStart nonzero tanpa seek",
           [&](int side) {
               g_fix[side].channel[kChanLooping] = 1;
               wr<uint32_t>(g_fix[side].channel, kChanLoopStart,
                            500);
               f.play[side](g_fix[side].channel, 100, 0, 1.5f);
               state(side);
           });
    script(c,
           {"CAEAudioChannel::ConvertFromMsToBytes(CHANNEL,"
            "4294967246)->-7",
            "alSourcei(77,4134,-7)",
            "state(needFade=1,paused=0,shouldPlay=1,"
            "posOffset=4294967289)"},
           {"EMPTY"}, "w64 play start negatif quirk uint32",
           [&](int side) {
               g_pre.convBytes.set({-7});
               f.play[side](g_fix[side].channel, -50, 0, 1.5f);
               state(side);
           });
}
