// Differential A/B wave 91: upgrade parsial gelombang 61 --
// cluster sisa termurah berikutnya sesudah wave90
// (5 simbol, 25876 byte: FxEmitterBP_c::Render,
// CWeather::Update, CTimeCycle::CalcColoursForPoint,
// CAEFrontendAudioEntity::AddAudioEvent,
// CStats::ConstructStatLine).
// HEAD 4272962 (wave90), verified 12.636/18.265.
// Ukuran: 3700+4100+4940+5144+6992 = 25876.
//
// Asal parsial: kandidat wave90 persis empat pertama, lalu
// sisa >5200 dinilai ulang dari ledger: yang lebih kecil
// dari ConstructStatLine semuanya keluarga hindari
// (CPhysical 5360/6348, INT123 5396/6316, CRope 5588,
// CCam 5596/6364/7004/7152, CShadows 5604, INT123_read_frame
// 5764, CWeapon 5772) dan yang setara/lebih kecil dari
// anggota cluster ini juga ditolak satu-satu: loader
// Init_overlay 3424/3956, CCam 3440, CAERadioTrackManager
// 3504, jpeg read_markers 3528, OpenAL MixSource 3580/
// GetHrtf 3984/CalcSourceParams 4864, p2core 3604,
// CCarCtrl 3636/4200, RQES2ShaderBuilder 3728, mpg123
// 3820/4528, CAEVehicleAudioEntity 3968, png_image 4736,
// CCamera 4936. Jadi 5 simbol ini adalah sisa jujur
// termurah berikutnya di luar gate/skeleton kecil dan
// keluarga hindari yang sudah ditolak wave39-90; sesudahnya
// kandidat berikutnya CCredits::RenderCredits 24804, lalu
// keluarga hindari besar (CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl 7656, CPlayerInfo 7420).
// Alasan parsial kelimanya sama polanya: fx/raster hidup,
// weather state + audio/pad/task hidup, tabel timecycle +
// kamera/postfx hidup, bank/sound-manager hidup, dan
// teks/statistik/player hidup. Semua alasan itu gugur
// dengan perekam GOT pola wave37-90: sink wajib diganti
// perekam preset/queue/model lewat slot GOT di kedua DSO
// (kandidat nama mangled ledger + awalan "rev_" untuk sisi
// rev; ctor/dtor C1/C2 dan varian nama global plain/
// mangled dicoba dua-duanya sebagai kandidat nama yang
// sama; semua slot yang ditemukan dipatch) dan global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi. Setup per case hanya mematch sink/global mask case
// itu, jadi slot yang hilang hanya menggagalkan case
// terkait. Klaim tetap hanya simbol yang dipanggil literal
// pada cabang pembentuk badannya.
//
// Panggilan internal murni/tak-diklaim TIDAK dipatch dan
// jalan asli di kedua sisi, teramati lewat state/log sink:
// FxEmitterBP_c::IsFxInfoPresent (membaca fxInfoMan
// fabrikasi), CWeather::UpdateWeatherRegion +
// FindWeatherTypesList (helper inlined di orig, out-of-line
// di rev; keduanya membaca TheCamera/WeatherRegion
// fabrikasi dan daftar tipe .data yang isinya sama),
// CTimeCycle::FindTimeCycleBox + CColourSet ctor/Interpolate
// + CVector::Normalise (membaca tabel/box/global fabrikasi;
// Interpolate teramati lewat FindPlayerVehicle perekam +
// RQCaps/MobileSettings fabrikasi), dan helper CStats
// GetStatValue/SafeToShowThisStat/BuildStatLine/
// GetPercentageProgress/ConvertToMins/ConvertToSecs/
// PopulateFavoriteRadioStationList/FindMost/LeastFavorite
// (membaca array stat fabrikasi; Populate teramati lewat
// GetRadioStationListenTimes perekam). Sebaliknya
// FxEmitterBP_c::RenderHeatHaze (sudah diklaim wave90),
// CWeather::AddRain/UpdateInTunnelness dan
// CAEWeatherAudioEntity::AddAudioEvent/Service adalah sink
// di seberang badan dan DIGANTI perekam, bukan dijalankan.
// Semantik perekam yang memutasi dinyatakan eksplisit:
// ProcessRenderInfo menulis RenderInfo_t preset per varian
// queue (smokeType -1 kecuali varian smoke);
// FxRwMatrixCreate mengembalikan slot arena matrix
// berurutan, GetCompositeMatrix menulis matrix preset,
// RwV3dNormalize/RwV3dLength adalah model persis,
// RwV3dTransformPoints model matrix kolom-mayor yang sama
// seperti wave90; FindPlayerPed mengembalikan ped
// fabrikasi/null queue, GetPad pad fabrikasi,
// GetSimplestTask task fabrikasi/null queue dan slot
// vtable task fabrikasi adalah perekam tipe queue;
// IsVisionFXActive/PlayerNoRain/CamNoRain/GermanGame/
// Metric/ResolveProbability/GetRandomNumberInRange/
// IsSoundBankLoaded/IsSoundLoaded/AreSounds*/GetWeaponSkill
// mengembalikan queue preset, CalcPedShadowValues menulis
// enam float preset dari vektor matahari yang diteruskan,
// FindPlayerVehicle mengembalikan kendaraan fabrikasi/null
// queue; CAESound::Initialise menanam sentinel
// audioEvent/environment/frequencyVariance pada scratch
// agar store sesudahnya teramati di RequestNewSound, yang
// mengembalikan sound fabrikasi pilihan queue;
// CText::Get adalah model persis pengkodean kunci menjadi
// GxtChar fabrikasi, GxtCharStrcpy/AsciiToGxtChar/
// GxtCharToAscii model persis konversi, FilterOutTokens
// hanya mencatat (teks fabrikasi tanpa token),
// GetRadioStationNameKey menulis kunci preset dari stasiun,
// GetRadioStationListenTimes mengembalikan array fabrikasi.
// Libc sprintf/sinf/cosf/sqrtf yang sama di kedua sisi
// jalan apa adanya; rand() DIGANTI perekam queue lewat
// slot GOT "rand" kedua DSO agar urutan/nilai acak persis
// sama. Daftar tipe cuaca/Windyness dan daftar display
// stat adalah .data konstan yang isinya sama di kedua DSO
// dan tidak dialihkan; yang dibandingkan adalah nilai yang
// dibaca badan darinya.
// Statik tanpa GOT dibuktikan lewat urutan skrip per sisi
// (pola wave88): fHeatHaze/mLast + fWaterFogProcessed/
// bMaximumWaterFogIntensityReached CWeather::Update
// berevolusi dari state awal yang sama karena kedua sisi
// menerima urutan skrip yang sama dalam case fork-nya.
// Tidak ada fx/weather/timecycle/audio/teks hidup: semua
// yang disentuh badan adalah log perekam + storage
// fabrikasi (emitter particleList +0x40/fxInfoMan +0x58/
// tekstur +0x18..+0x30/alphaOn +0x0B/blend +0x09/+0x0A/
// hasHeatHaze +0x75, partikel stride 0x48 pos +0x18/vel
// +0x24/sys +0x30/mult +0x38..+0x3C/rand +0x3E..+0x40/
// brightness +0x41/zRot +0x42/localToSystem +0x43/currRot
// +0x44; global cuaca per nama, kamera mat +0x18/transform
// +0x08/camVec +0x9F0/field +0x988, ped flag +0x4B/taskMgr
// +0x538; tabel timecycle [8][23] per nama, box stride
// 0x28, colourset 0xDC, grades [8][23][4]; entity frontend
// 0x248 field +0x90..+0xB0/twin +0xB8/+0x180 inUse +0xA0,
// scratch sound event +0x18/volume +0x20/frequency +0x28/
// variance +0x2C/pos +0x30/environment +0x62; array stat
// float[82]/int[223], gString/gString2/gGxtString/
// gGxtString2 fabrikasi, Players stride 0x1D8). Perilaku di
// seberang sink (render/weather-audio/shadow/bank/teks
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op tidak lulus diam-diam.
// Cabang yang sengaja tidak dibandingkan: Render partikel
// localToSystem dengan matrix komposit yang membuat cross
// dir nol persis dan alpha NaN; CWeather::Update tipe
// cuaca di luar 0..22 (Windyness OOB) dan FindPlayerPed
// null (dideref unchecked di ekor + jalur heat-haze);
// CalcColoursForPoint indeks extra-colour/blend di luar
// tabel [8][23] dan LightsMult nol (skyFactor inf);
// AddAudioEvent tidak ada yang dikecualikan selain perilaku
// di seberang sink; ConstructStatLine kategori/line yang
// membuat stat 82..119 terbaca (tidak ada di daftar .data)
// dan ped null pada stat 329 dengan line di dalam daftar
// skill (gString2 basi) -- ped null hanya dibandingkan pada
// stat 328 yang memang menanganinya.
//
// Ditolak: seluruh daftar hindari wave39-90 tetap (CCheat,
// NVEvent, RwIm2D/CFont sebagai klaim, jpeg, deflate/trees,
// png_image, mpg123, OpenAL/OAL sebagai klaim,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/ES2Shader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl/basprigl, RQES2Texture/Shader, CGlass/
// C3dMarkers/CMirrors sebagai klaim, im3dpipe sebagai
// klaim, callback traversal Clump/Ped/Models,
// CustomBuilding, RwRenderState sebagai klaim,
// OpenGLLights, CShadowCamera/RealTimeShadow/specialfx
// sebagai klaim, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel sebagai klaim, Grass, CarPlate,
// CFileLoader sebagai klaim, CAEAudioHardware sebagai
// klaim, p2core, ProcObjects, MP3Bank, AEStream sebagai
// klaim, ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/
// Group, CPlayerInfo, Fire/Projectile/Coronas sebagai
// klaim/InteriorOffice, Events/Main/Entity/Renderer/World
// sebagai klaim, HandObject/PedModelInfo/ClumpLoad/
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay sebagai keluarga, sisa besar CObject/
// CCarCtrl/CCamera/CCam/CVehicleModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, TexelToColor8888, SecuromStateDisplay,
// DoGameState, AND_SystemInitialize, CAEStreamingChannel,
// CPad::Update, CAESoundManager::Service,
// nvGetSystemCapabilities, gate/skeleton kecil yang sudah
// ditolak wave61-90 di header file-file itu). Pembanding
// termurah dinilai ulang dari ledger sesudah wave90:
// cluster ini 5/25876 adalah sisa jujur terkecil
// berikutnya; penolakan setara/lebih kecil dirinci di
// paragraf asal parsial di atas.
// Berikutnya sesudah cluster ini untuk dinilai
// kejujurannya: CCredits::RenderCredits 24804, lalu sisa
// besar keluarga hindari CPlayerInfo::Process 7420,
// CCarCtrl::GenerateOneRandomCar 7656, NVEventJNIInit
// 8912, CCamera::CamControl 13048 -- dinilai ulang hanya
// bila kebijakan keluarga hindari berubah.
//
// Klaim file ini: 5 simbol, 5 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.522 baris / 1.498 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.517 baris / 1.493 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w91_fx_render    FxEmitterBP_c::Render 0x437530
//   w91_weather_upd  CWeather::Update 0x6F0BD8
//   w91_timecycle    CTimeCycle::CalcColoursForPoint
//                    0x502B0C
//   w91_frontend     CAEFrontendAudioEntity::AddAudioEvent
//                    0x471088
//   w91_stats        CStats::ConstructStatLine 0x4FBFD0
//
// Cakupan cabang:
// - FxRender: dispatch heat-haze ada/tidak + info present
//   count 0/2, list kosong, alphaOn blend + alphaOff,
//   kamera/dir-vel/dirVec/flat/anim tex1-4+asing+null,
//   colId 0/1/2, mult RGBA/size, brightness selfLit on/off,
//   trail 1/2 + vel nol, smoke + rand, localToSystem,
//   rotasi zRot/currRot, alpha negatif continue.
// - WeatherUpd: region frame%16 + rollover jam forced/list/
//   kamera tinggi, lightning start/burst-flash/end + bunyi
//   thunder + shake, blend wet/rain/sand/cloud/fog/extra-
//   sunny/rainbow/glare snapshot, heat-haze in-hours/
//   inside/before-start/after-end berurutan, water-fog
//   naik/maks/turun/nol berurutan, wind variation + extra,
//   headlight/traffic jam 6/12/20/21, ekor task
//   254/bukan/null + cutscene + frame%8.
// - TimeCycle: tanpa box, box LOD/far-clip sepasang swap
//   lebar/blend index<8 dan >=8 + grup 255/-1 dilewati,
//   height blend cuaca 2/3, extra-colour fade in/out +
//   allZero, underwater + tunnel, fog-reduction naik cap
//   65/turun/kamera/scriptsForceRain/no-rain/cutscene,
//   far-clip tinggi, brightness rendah/tinggi + target
//   scale, LOD luar peta, vision night+infrared, jam
//   batas 0/5/19/23, stored-value wrap, vehicle-cap
//   Interpolate null/tipe 3/4/lain + RQCaps/setting.
// - Frontend: pair/centre semua grup event, unhandled +
//   >101 + negatif, bank hilang, frame-gate pickup/part/
//   bullet, respray coin dua sisi, bullet bank advance +
//   wrap, wakeup sekali + request gagal, timer stamp,
//   twin-loop pause/non-pause/inUse/stop, cancel, loading
//   tune loaded/kurang/sudah main, event 47/49/101 gate.
// - Stats: kategori player/money/weapon/criminal/gang/
//   achievement/mission/misc + kategori asing, line
//   pertama/tengah/terakhir/999 total, tipe display
//   0/3/4/5/6/7/9/10, bar-chart 0/143/144/164/169/173/
//   213/231/241/243/252/320/322/323/324/325/326/327/328/
//   329/330/331/334/337, german hide, stat nol
//   showAlways, radio listen nol, ped null stat 328.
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

namespace wave91 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) { return std::to_string(v); }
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
std::string vnum(const float* v) {
    return "(" + fnum(v[0]) + "," + fnum(v[1]) + "," +
           fnum(v[2]) + ")";
}
std::string vnum3(Vec3 v) {
    float a[3] = {v.x, v.y, v.z};
    return vnum(a);
}
std::string hexBytes(const unsigned char* p, size_t n) {
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x", p[i]);
        s += buf;
    }
    return s;
}
std::string cstr(const char* p) {
    return p ? std::string(p) : std::string("null");
}
std::string gxtStr(const uint16_t* p) {
    std::string s;
    for (int i = 0; i < 128 && p[i]; ++i)
        s += (char)(p[i] & 0xFF);
    return s;
}

struct Fixture {
    // FxRender.
    alignas(16) unsigned char fxBp[0x78];
    alignas(16) unsigned char particles[3][0x48];
    alignas(16) unsigned char fxSys[0x148];
    alignas(16) unsigned char fxSysBp[0x38];
    alignas(16) unsigned char fxTex[4][0x10];
    alignas(16) unsigned char fxRaster[4][0x48];
    alignas(16) unsigned char fxCam[0x40];
    alignas(16) unsigned char fxCamFrame[0x80];
    alignas(16) unsigned char fxMan[0x120];
    alignas(16) unsigned char fxGlobal[0x80];
    alignas(16) unsigned char smokeSys[0x40];
    alignas(16) unsigned char matrixArena[0x40 * 8];
    void* fxInfoPtrs[4];
    alignas(16) unsigned char fxInfos[4][0x10];
    float sinTable[512];
    int32_t blend[16];
    float timeStep;
    // Kamera bersama weather/timecycle + ped/task.
    alignas(16) unsigned char camera[0xC00];
    alignas(16) unsigned char camMat[0x40];
    alignas(16) unsigned char playerPed[0x900];
    alignas(16) unsigned char vehEnt[0x800];
    alignas(16) unsigned char taskMgr[0x40];
    alignas(16) unsigned char taskObj[0x40];
    void* taskVtable[16];
    alignas(16) unsigned char padObj[0x40];
    // Weather globals.
    alignas(16) unsigned char weatherEnt[0x98];
    int16_t oldW, newW, forcedW, region;
    int32_t typeInList;
    float interp, wet, cloud, fog, fogSf, extraSunny, under;
    float waterDepth, inTunnel, rain, sand, wind;
    float windDir[3];
    float windClipped, wavy, rainbow, sunGlare, heatHaze;
    float heatCtrl, waterFog, waterFogCtrl, headSpec;
    uint8_t lightningBurst, lightningFlash;
    int32_t lightningStart, lightningDuration;
    uint32_t whenSound, flashChange;
    int32_t rainStrength;
    float traffic;
    int32_t streamTimer;
    uint8_t clockHour, clockMin;
    uint16_t clockSec;
    uint32_t frameCounter, timerMs;
    uint8_t codePause, userPause, cutscene, snapshot;
    uint8_t scriptsForceRain;
    int32_t currArea;
    int32_t heatStart, heatEnd;
    float heatFade, heatInsideFade;
    // TimeCycle.
    uint8_t tcTab[47][184];
    int16_t tcFar[184];
    int16_t tcFog[184];
    float tcGrade[3][8 * 23 * 4];
    alignas(16) unsigned char currentColours[0xDC];
    alignas(16) unsigned char coloursOut[0xDC];
    alignas(16) unsigned char tcBoxes[32 * 0x28];
    int32_t numBoxes;
    uint32_t storedValue;
    float vectorToSun[16][3];
    float shadowArr[6][16];
    int32_t fogReduction, extraColour, extraWeather, extraOn;
    float extraInter;
    uint8_t belowGrey[4];
    float brightAdded[3];
    float lightsMult;
    alignas(16) unsigned char mobileSettings[0x300];
    uint8_t rqCaps[32];
    uint8_t nightVis, infraVis;
    // Frontend.
    alignas(16) unsigned char feEnt[0x248];
    int8_t volumes[128];
    int8_t* volumesPtr;
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char reqSound[2][0x80];
    // Stats.
    float statFloat[82];
    int32_t statInt[223];
    uint32_t pedsKilled[32];
    int32_t favRadio[14];
    int32_t listen[14];
    uint16_t barChart;
    char gString[256];
    char gString2[256];
    uint16_t gGxt[256];
    uint16_t gGxt2[256];
    uint16_t textBuf[256];
    char asciiBuf[256];
    alignas(16) unsigned char theText[0x40];
    alignas(16) unsigned char audioEngine[0x40];
    alignas(16) unsigned char players[0x1D8 * 2];
    alignas(16) unsigned char playerInfo[0x800];
    float territory;
    int32_t gangRatings[8];
    int32_t gangStrength[8];
    int32_t numTagged, numTags, numJumps;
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
        {F.fxBp, sizeof F.fxBp, "FXBP"},
        {F.particles[0], sizeof F.particles, "PARTICLES"},
        {F.fxSys, sizeof F.fxSys, "FXSYS"},
        {F.fxSysBp, sizeof F.fxSysBp, "FXSYSBP"},
        {F.fxTex[0], sizeof F.fxTex, "FXTEX"},
        {F.fxRaster[0], sizeof F.fxRaster, "FXRASTER"},
        {F.fxCam, sizeof F.fxCam, "FXCAM"},
        {F.fxCamFrame, sizeof F.fxCamFrame, "FXCAMFRAME"},
        {F.fxMan, sizeof F.fxMan, "FXMAN"},
        {F.fxGlobal, sizeof F.fxGlobal, "FXGLOBAL"},
        {F.smokeSys, sizeof F.smokeSys, "SMOKESYS"},
        {F.matrixArena, sizeof F.matrixArena, "MATRIXARENA"},
        {reinterpret_cast<const unsigned char*>(F.fxInfoPtrs),
         sizeof F.fxInfoPtrs, "FXINFOPTRS"},
        {F.fxInfos[0], sizeof F.fxInfos, "FXINFOS"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.camMat, sizeof F.camMat, "CAMMAT"},
        {F.playerPed, sizeof F.playerPed, "PLAYERPED"},
        {F.vehEnt, sizeof F.vehEnt, "VEHENT"},
        {F.taskMgr, sizeof F.taskMgr, "TASKMGR"},
        {F.taskObj, sizeof F.taskObj, "TASK"},
        {F.padObj, sizeof F.padObj, "PAD"},
        {F.weatherEnt, sizeof F.weatherEnt, "WEATHERENT"},
        {F.currentColours, sizeof F.currentColours, "CURCOLOURS"},
        {F.coloursOut, sizeof F.coloursOut, "COLOURSOUT"},
        {F.tcBoxes, sizeof F.tcBoxes, "TCBOXES"},
        {F.mobileSettings, sizeof F.mobileSettings, "MOBILESET"},
        {F.feEnt, sizeof F.feEnt, "FEENT"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.reqSound[0], sizeof F.reqSound, "REQSOUND"},
        {reinterpret_cast<const unsigned char*>(F.gString),
         sizeof F.gString, "GSTRING"},
        {reinterpret_cast<const unsigned char*>(F.gString2),
         sizeof F.gString2, "GSTRING2"},
        {reinterpret_cast<const unsigned char*>(F.gGxt),
         sizeof F.gGxt, "GGXT"},
        {reinterpret_cast<const unsigned char*>(F.gGxt2),
         sizeof F.gGxt2, "GGXT2"},
        {reinterpret_cast<const unsigned char*>(F.textBuf),
         sizeof F.textBuf, "TEXTBUF"},
        {F.theText, sizeof F.theText, "THETEXT"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENGINE"},
        {F.players, sizeof F.players, "PLAYERS"},
        {F.playerInfo, sizeof F.playerInfo, "PLAYERINFO"},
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
std::string tagStack(const void* p) {
    std::string t = tagPtr(p);
    return t == "BADPTR" ? "STACK" : t;
}
std::string tagSmall(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x10000) return "imm" + unum(v);
    return tagPtr(p);
}

// ------------------------------------------------------- preset sink
struct Q {
    std::vector<long long> vals;
    size_t idx = 0;
    bool armed = false;
    void set(std::vector<long long> v) {
        vals = v;
        idx = 0;
        armed = true;
    }
    long long next(long long def, std::string& mark) {
        if (!armed) return def;
        if (idx >= vals.size()) {
            mark = ":EMPTY";
            return def;
        }
        return vals[idx++];
    }
};
struct Preset {
    Q randQ, infoQ, camNoRainQ, playerNoRainQ, playerQ, taskQ;
    Q taskTypeQ, visionQ, bankQ, soundLoadedQ, probQ, rangeQ;
    Q areSoundsQ, bankSlotQ, requestQ, germanQ, metricQ;
    Q skillQ, vehicleQ;
    size_t matrixOff = 0;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long nextQ(Q& q, long long def, std::string& mark) {
    return q.next(def, mark);
}

// ---------------------------------------------------------- perekam
int32_t rec_Rand() {
    std::string mark;
    long long v = nextQ(g_pre.randQ, 0, mark);
    out("rand()->" + num(v) + mark);
    return (int32_t)v;
}
int32_t rec_RenderState(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," + tagSmall(value) +
        ")");
    return 1;
}
void rec_RenderBegin(void* raster, void* mat, uint32_t flags) {
    out("RenderBegin(" + tagPtr(raster) + "," + tagPtr(mat) +
        "," + unum(flags) + ")");
}
void rec_RenderEnd() { out("RenderEnd()"); }
void rec_RenderAddTri(float x1, float y1, float z1, float x2,
                      float y2, float z2, float x3, float y3,
                      float z3, float u1, float v1, float u2,
                      float v2, float u3, float v3, int32_t r1,
                      int32_t g1, int32_t b1, int32_t a1,
                      int32_t r2, int32_t g2, int32_t b2,
                      int32_t a2, int32_t r3, int32_t g3,
                      int32_t b3, int32_t a3) {
    float p[15] = {x1, y1, z1, x2, y2, z2, x3, y3,
                   z3, u1, v1, u2, v2, u3, v3};
    std::string s = "RenderAddTri(";
    for (int i = 0; i < 15; ++i) s += fnum(p[i]) + ",";
    s += num(r1) + "," + num(g1) + "," + num(b1) + "," + num(a1) +
         "," + num(r2) + "," + num(g2) + "," + num(b2) + "," +
         num(a2) + "," + num(r3) + "," + num(g3) + "," + num(b3) +
         "," + num(a3) + ")";
    out(s);
}
void rec_RenderHeatHaze(void* self, void* cam, uint32_t unknown,
                        float alpha) {
    out("FxEmitterBP_c::RenderHeatHaze(" + tagPtr(self) + "," +
        tagPtr(cam) + "," + unum(unknown) + "," + fnum(alpha) +
        ")");
}
float rec_V3dNormalize(Vec3* dst, const Vec3* src) {
    Vec3 v = *src;
    float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.0f) {
        dst->x = v.x / len;
        dst->y = v.y / len;
        dst->z = v.z / len;
    } else {
        *dst = v;
    }
    out("RwV3dNormalize(" + vnum3(v) + ")->" + vnum3(*dst));
    return len;
}
Vec3* rec_V3dTransformPoints(Vec3* dst, const Vec3* src,
                             int32_t count, const void* mat) {
    const float* m = static_cast<const float*>(mat);
    for (int32_t i = 0; i < count; ++i) {
        Vec3 v = src[i];
        dst[i].x = m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12];
        dst[i].y = m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13];
        dst[i].z = m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14];
    }
    out("RwV3dTransformPoints(" + num(count) + "," +
        tagPtr(mat) + ")->" + (count ? vnum3(dst[0]) : "none"));
    return dst;
}
float rec_V3dLength(const Vec3* v) {
    float len = std::sqrt(v->x * v->x + v->y * v->y +
                          v->z * v->z);
    out("RwV3dLength(" + vnum3(*v) + ")->" + fnum(len));
    return len;
}
void rec_ProcessRenderInfo(void* self, float curr, float ratio,
                           float delta, float length,
                           uint8_t unknown, void* info) {
    std::string mark;
    long long variant = nextQ(g_pre.infoQ, 0, mark);
    std::memset(info, 0, 0xA4);
    wr<uint8_t>(info, 0x00, 200);
    wr<uint8_t>(info, 0x01, 100);
    wr<uint8_t>(info, 0x02, 50);
    wr<uint8_t>(info, 0x03, 180);
    wr<uint8_t>(info, 0x04, 10);  // colour2
    wr<uint8_t>(info, 0x05, 20);
    wr<uint8_t>(info, 0x06, 30);
    wr<uint8_t>(info, 0x07, 40);
    wr<float>(info, 0x0C, 2.0f);  // size.x
    wr<float>(info, 0x10, 3.0f);  // size.y
    wr<float>(info, 0x14, 0.5f);  // sizeBias.x
    wr<float>(info, 0x18, -0.5f); // sizeBias.y
    wr<float>(info, 0x1C, 0.25f); // spriteRect
    wr<float>(info, 0x20, 0.5f);
    wr<float>(info, 0x24, 0.75f);
    wr<float>(info, 0x28, 1.0f);
    wr<int8_t>(info, 0x7B, -1);   // smokeType mati
    wr<uint8_t>(info, 0x37, 1);   // isSelfLit
    if (variant == 1) {           // hasDir + useVel
        wr<uint8_t>(info, 0x79, 1);
        wr<uint8_t>(info, 0x7A, 1);
    } else if (variant == 2) { // hasDir + dirVec
        wr<uint8_t>(info, 0x79, 1);
        wr<float>(info, 0x80, 1.0f);
    } else if (variant == 3) { // isFlat + flatMat
        wr<uint8_t>(info, 0x78, 1);
        float* fm = reinterpret_cast<float*>(
            static_cast<char*>(info) + 0x38);
        fm[1] = 1.0f; fm[4] = -1.0f; fm[10] = 1.0f;
        fm[12] = 7.0f; fm[13] = 8.0f; fm[14] = 9.0f;
    } else if (variant >= 4 && variant <= 7) { // anim tex
        wr<uint8_t>(info, 0x34, 1);
        int8_t id = variant == 4 ? 2 : variant == 5 ? 3
                    : variant == 6 ? 9 : 4;
        wr<int8_t>(info, 0x35, id);
        if (variant == 5) wr<int32_t>(info, 0x08, 1); // colId1
        if (variant == 6) wr<int32_t>(info, 0x08, 2); // colId2
    } else if (variant == 8) { // size raksasa: lod negatif
        wr<float>(info, 0x0C, 100.0f);
        wr<float>(info, 0x10, 100.0f);
    } else if (variant == 9 || variant == 12) { // trail vel
        wr<int32_t>(info, 0x2C, 1);
        wr<float>(info, 0x30, 0.5f);
    } else if (variant == 10) { // trail kamera
        wr<int32_t>(info, 0x2C, 2);
        wr<float>(info, 0x30, 0.25f);
    } else if (variant == 11) { // smoke + tidak selfLit
        wr<int8_t>(info, 0x7B, 0);
        wr<uint8_t>(info, 0x37, 0);
        wr<float>(info, 0x88, 255.0f); // smokeRed
        wr<float>(info, 0x8C, 128.0f);
        wr<float>(info, 0x90, 0.0f);
        wr<float>(info, 0x94, 200.0f);
        wr<float>(info, 0x98, 100.0f); // smokeBright
        wr<float>(info, 0x9C, 2.5f);   // smokeSize
        wr<float>(info, 0xA0, 3.5f);   // smokeTime
    } else if (variant == 13) { // anim tex1
        wr<uint8_t>(info, 0x34, 1);
        wr<int8_t>(info, 0x35, 1);
    }
    out("FxInfoManager_c::ProcessRenderInfo(" + tagPtr(self) +
        "," + fnum(curr) + "," + fnum(ratio) + "," + fnum(delta) +
        "," + fnum(length) + "," + num(unknown) + ")->v" +
        num(variant) + mark);
}
void* rec_FxRwMatrixCreate(void* self) {
    Fixture& F = g_fix[g_side];
    size_t off = g_pre.matrixOff;
    g_pre.matrixOff += 0x40;
    void* mat = F.matrixArena + (off % sizeof F.matrixArena);
    out("FxManager_c::FxRwMatrixCreate(" + tagPtr(self) + ")->" +
        tagPtr(mat));
    return mat;
}
void rec_FxRwMatrixDestroy(void* self, void* mat) {
    out("FxManager_c::FxRwMatrixDestroy(" + tagPtr(self) + "," +
        tagPtr(mat) + ")");
}
void rec_GetCompositeMatrix(void* self, void* mat) {
    float* m = static_cast<float*>(mat);
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    m[0] = 1.0f; m[5] = 1.0f; m[10] = 1.0f;
    m[12] = 10.0f; m[13] = 20.0f; m[14] = 30.0f;
    out("FxSystem_c::GetCompositeMatrix(" + tagPtr(self) + "," +
        tagPtr(mat) + ")");
}
void rec_AddParticle(void* self, Vec3* pos, Vec3* vel, float a,
                     void* mult, float b, float c, float d,
                     uint8_t e) {
    const float* m = static_cast<const float*>(mult);
    out("FxSystem_c::AddParticle(" + tagPtr(self) + "," +
        vnum3(*pos) + "," + vnum3(*vel) + "," + fnum(a) +
        ",mult=(" + fnum(m[0]) + "," + fnum(m[1]) + "," +
        fnum(m[2]) + "," + fnum(m[3]) + "," + fnum(m[4]) + "," +
        fnum(m[5]) + "," + fnum(m[6]) + ")," + fnum(b) + "," +
        fnum(c) + "," + fnum(d) + "," + num(e) + ")");
}
uint8_t rec_CamNoRain() {
    std::string mark;
    long long v = nextQ(g_pre.camNoRainQ, 0, mark);
    out("CCullZones::CamNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_PlayerNoRain() {
    std::string mark;
    long long v = nextQ(g_pre.playerNoRainQ, 0, mark);
    out("CCullZones::PlayerNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
void* rec_FindPlayerPed(int32_t player) {
    std::string mark;
    long long v = nextQ(g_pre.playerQ, 1, mark);
    void* ped = v ? (void*)g_fix[g_side].playerPed : nullptr;
    out("FindPlayerPed(" + num(player) + ")->" + tagPtr(ped) +
        mark);
    return ped;
}
void* rec_FindPlayerVehicle(int32_t player, uint8_t unknown) {
    std::string mark;
    long long v = nextQ(g_pre.vehicleQ, 0, mark);
    void* veh = v ? (void*)g_fix[g_side].vehEnt : nullptr;
    out("FindPlayerVehicle(" + num(player) + "," + num(unknown) +
        ")->" + tagPtr(veh) + mark);
    return veh;
}
void* rec_GetPad(int32_t pad) {
    void* ret = g_fix[g_side].padObj;
    out("CPad::GetPad(" + num(pad) + ")->" + tagPtr(ret));
    return ret;
}
void rec_StartShake(void* self, int16_t a, uint8_t b,
                    uint32_t c) {
    out("CPad::StartShake(" + tagPtr(self) + "," + num(a) + "," +
        num(b) + "," + unum(c) + ")");
}
void* rec_GetSimplestTask(const void* mgr) {
    std::string mark;
    long long v = nextQ(g_pre.taskQ, 0, mark);
    void* task = v ? (void*)g_fix[g_side].taskObj : nullptr;
    out("CTaskManager::GetSimplestActiveTask(" + tagPtr(mgr) +
        ")->" + tagPtr(task) + mark);
    return task;
}
int32_t rec_TaskType(void* self) {
    std::string mark;
    long long v = nextQ(g_pre.taskTypeQ, 100, mark);
    out("TaskType(" + tagPtr(self) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_AddRain() { out("CWeather::AddRain()"); }
void rec_UpdateInTunnelness() {
    out("CWeather::UpdateInTunnelness()");
}
void rec_WeatherAddAudioEvent(void* self, int32_t event) {
    out("CAEWeatherAudioEntity::AddAudioEvent(" + tagPtr(self) +
        "," + num(event) + ")");
}
void rec_WeatherService(void* self) {
    out("CAEWeatherAudioEntity::Service(" + tagPtr(self) + ")");
}
uint8_t rec_IsVisionFXActive() {
    std::string mark;
    long long v = nextQ(g_pre.visionQ, 0, mark);
    out("CPostEffects::IsVisionFXActive()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_CalcPedShadowValues(Vec3 sun, float* a, float* b,
                             float* c, float* d, float* e,
                             float* f) {
    *a = sun.x + 1.0f; *b = sun.y + 2.0f; *c = sun.z + 3.0f;
    *d = sun.x - 1.0f; *e = sun.y - 2.0f; *f = sun.z - 3.0f;
    out("CShadows::CalcPedShadowValues(" + vnum3(sun) + ")");
}
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = nextQ(g_pre.bankQ, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + num(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_SoundLoaded(void* self, uint16_t bank,
                        uint16_t sound, int16_t slot) {
    std::string mark;
    long long v = nextQ(g_pre.soundLoadedQ, 1, mark);
    out("CAEAudioHardware::IsSoundLoaded(" + tagPtr(self) + "," +
        num(bank) + "," + num(sound) + "," + num(slot) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) + "," +
        num(bank) + "," + num(slot) + ")");
}
uint8_t rec_ResolveProb(float p) {
    std::string mark;
    long long v = nextQ(g_pre.probQ, 0, mark);
    out("CAEAudioUtility::ResolveProbability(" + fnum(p) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
int32_t rec_RandomRangeI(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = nextQ(g_pre.rangeQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) +
        "," + num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_SoundInitialise(void* self, int16_t slot, int16_t sound,
                         void* entity, Vec3 pos, float volume,
                         float rollOff, float frequency,
                         float doppler, uint8_t a, uint16_t env,
                         float b, int16_t c) {
    wr<int32_t>(self, 0x18, -1);      // sentinel audioEvent
    wr<uint16_t>(self, 0x62, 0x5A5A); // sentinel environment
    wr<float>(self, 0x2C, 9.9f);      // sentinel variance
    wr<float>(self, 0x20, volume);
    wr<float>(self, 0x24, rollOff);
    wr<float>(self, 0x28, frequency);
    wr<float>(self, 0x30, pos.x);
    wr<float>(self, 0x34, pos.y);
    wr<float>(self, 0x38, pos.z);
    out("CAESound::Initialise(" + tagStack(self) + "," + num(slot) +
        "," + num(sound) + "," + tagPtr(entity) + "," + vnum3(pos) +
        "," + fnum(volume) + "," + fnum(rollOff) + "," +
        fnum(frequency) + "," + fnum(doppler) + "," + num(a) + "," +
        num(env) + "," + fnum(b) + "," + num(c) + ")");
}
void* rec_RequestNewSound(void* self, void* sound) {
    std::string mark;
    long long v = nextQ(g_pre.requestQ, 0, mark);
    Fixture& F = g_fix[g_side];
    void* ret = v >= 1 && v <= 2 ? (void*)F.reqSound[v - 1]
                                 : nullptr;
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) + "," +
        tagStack(sound) + ",event=" +
        num(rd<int32_t>(sound, 0x18)) + ",env=" +
        num(rd<uint16_t>(sound, 0x62)) + ",vol=" +
        fnum(rd<float>(sound, 0x20)) + ",roll=" +
        fnum(rd<float>(sound, 0x24)) + ",freq=" +
        fnum(rd<float>(sound, 0x28)) + ",var=" +
        fnum(rd<float>(sound, 0x2C)) + ",pos=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const char*>(sound) + 0x30)) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_SoundDtor(void* self) {
    out("CAESound::~CAESound(" + tagStack(self) + ")");
}
int16_t rec_AreSoundsEvent(void* self, int32_t event,
                           void* entity) {
    std::string mark;
    long long v = nextQ(g_pre.areSoundsQ, 0, mark);
    out("CAESoundManager::AreSoundsOfThisEventPlayingForThis"
        "Entity(" +
        tagPtr(self) + "," + num(event) + "," + tagPtr(entity) +
        ")->" + num(v) + mark);
    return (int16_t)v;
}
int16_t rec_AreSoundsBankSlot(void* self, int16_t slot) {
    std::string mark;
    long long v = nextQ(g_pre.bankSlotQ, 0, mark);
    out("CAESoundManager::AreSoundsPlayingInBankSlot(" +
        tagPtr(self) + "," + num(slot) + ")->" + num(v) + mark);
    return (int16_t)v;
}
void rec_CancelSoundsEvent(void* self, int32_t event,
                           void* entity) {
    out("CAESoundManager::CancelSoundsOfThisEventPlayingForThis"
        "Entity(" +
        tagPtr(self) + "," + num(event) + "," + tagPtr(entity) +
        ")");
}
void rec_TwinInitialise(void* self, int16_t slot, int16_t first,
                        int16_t second, void* entity,
                        uint16_t minSwap, uint16_t maxSwap,
                        int16_t startFirst, int16_t startSecond) {
    out("CAETwinLoopSoundEntity::Initialise(" + tagPtr(self) +
        "," + num(slot) + "," + num(first) + "," + num(second) +
        "," + tagPtr(entity) + "," + num(minSwap) + "," +
        num(maxSwap) + "," + num(startFirst) + "," +
        num(startSecond) + ")");
}
void rec_TwinPlay(void* self, Vec3 pos, float volume,
                  float frequency, float rollOff, float doppler,
                  uint16_t env) {
    out("CAETwinLoopSoundEntity::PlayTwinLoopSound(" +
        tagPtr(self) + "," + vnum3(pos) + "," + fnum(volume) +
        "," + fnum(frequency) + "," + fnum(rollOff) + "," +
        fnum(doppler) + "," + num(env) + ")");
}
void rec_TwinStopForget(void* self) {
    out("CAETwinLoopSoundEntity::StopSoundAndForget(" +
        tagPtr(self) + ")");
}
uint8_t rec_GermanGame() {
    std::string mark;
    long long v = nextQ(g_pre.germanQ, 0, mark);
    out("CLocalisation::GermanGame()->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_Metric() {
    std::string mark;
    long long v = nextQ(g_pre.metricQ, 1, mark);
    out("CLocalisation::Metric()->" + num(v) + mark);
    return (uint8_t)v;
}
uint16_t* rec_TextGet(void* self, const char* key) {
    Fixture& F = g_fix[g_side];
    std::string k = cstr(key);
    size_t i = 0;
    for (; i < k.size() && i < 200; ++i) F.textBuf[i] = (uint8_t)k[i];
    F.textBuf[i] = 0;
    out("CText::Get(" + tagPtr(self) + ",\"" + k + "\")");
    return F.textBuf;
}
void rec_GxtStrcpy(uint16_t* dst, const uint16_t* src) {
    out("GxtCharStrcpy(" + tagPtr(dst) + ",\"" + gxtStr(src) +
        "\")");
    int i = 0;
    for (; i < 200 && src[i]; ++i) dst[i] = src[i];
    dst[i] = 0;
}
void rec_AsciiToGxt(const char* src, uint16_t* dst) {
    out("AsciiToGxtChar(\"" + cstr(src) + "\"," + tagPtr(dst) +
        ")");
    int i = 0;
    for (; i < 200 && src[i]; ++i) dst[i] = (uint8_t)src[i];
    dst[i] = 0;
}
char* rec_GxtToAscii(uint16_t* src, uint16_t unknown) {
    Fixture& F = g_fix[g_side];
    std::string s = gxtStr(src);
    std::snprintf(F.asciiBuf, sizeof F.asciiBuf, "%s", s.c_str());
    out("GxtCharToAscii(\"" + s + "\"," + num(unknown) + ")");
    return F.asciiBuf;
}
void rec_FontFilter(uint16_t* text) {
    out("CFont::FilterOutTokensFromString(" + tagPtr(text) +
        ",\"" + gxtStr(text) + "\")");
}
int8_t rec_PedWeaponSkill(void* self, int32_t weapon) {
    std::string mark;
    long long v = nextQ(g_pre.skillQ, 0, mark);
    out("CPed::GetWeaponSkill(" + tagPtr(self) + "," +
        num(weapon) + ")->" + num(v) + mark);
    return (int8_t)v;
}
void rec_StationNameKey(void* self, int8_t station, char* key) {
    std::snprintf(key, 32, "STATION%d", (int)station);
    out("CAudioEngine::GetRadioStationNameKey(" + tagPtr(self) +
        "," + num(station) + ")->\"" + cstr(key) + "\"");
}
int32_t* rec_ListenTimes(void* self) {
    Fixture& F = g_fix[g_side];
    out("CAudioEngine::GetRadioStationListenTimes(" +
        tagPtr(self) + ")");
    return F.listen;
}

// ------------------------------------------------------------- seed
void seedBase(int side) {
    Fixture& F = g_fix[side]; (void)F;
    std::memset(&F, 0, sizeof F);
    // FxRender.
    for (int i = 0; i < 4; ++i) {
        wr<void*>(F.fxTex[i], 0, F.fxRaster[i]);
        F.fxInfoPtrs[i] = F.fxInfos[i];
    }
    wr<void*>(F.fxCam, 0x08, F.fxCamFrame);
    float* cm = reinterpret_cast<float*>(F.fxCamFrame + 0x20);
    cm[0] = 1.0f; cm[5] = 1.0f; cm[10] = 1.0f;
    wr<void*>(F.fxSys, 0x10, F.fxSysBp);
    wr<float>(F.fxSys, 0x6C, 1.5f);
    wr<float>(F.fxSysBp, 0x14, 4.0f);
    wr<void*>(F.fxGlobal, 0x40, F.smokeSys);
    for (int i = 0; i < 8; ++i)
        wr<uint32_t>(F.matrixArena + i * 0x40, 0x0C, 0x10000);
    for (int i = 0; i < 512; ++i)
        F.sinTable[i] =
            std::sin((float)i * 6.2831855f / 256.0f);
    for (int i = 0; i < 16; ++i) F.blend[i] = 10 + i;
    F.timeStep = 1.0f;
    // Kamera: mat pos LA, transform sama, camVec +0x9F0.
    wr<void*>(F.camera, 0x18, F.camMat);
    float* km = reinterpret_cast<float*>(F.camMat);
    km[0] = 1.0f; km[5] = 1.0f; km[10] = 1.0f;
    km[12] = 1000.0f; km[13] = -1500.0f; km[14] = 50.0f;
    wr<float>(F.camera, 0x08, 1000.0f);
    wr<float>(F.camera, 0x0C, -1500.0f);
    wr<float>(F.camera, 0x10, 50.0f);
    wr<float>(F.camera, 0x9F0, 999.0f);
    wr<float>(F.camera, 0x9F4, -1501.0f);
    wr<float>(F.camera, 0x9F8, 49.0f);
    wr<void*>(F.playerPed, 0x538, F.taskMgr);
    wr<void*>(F.taskObj, 0, F.taskVtable);
    for (int i = 0; i < 16; ++i)
        F.taskVtable[i] = reinterpret_cast<void*>(&rec_TaskType);
    // Ped senjata untuk stats 328/329.
    F.playerPed[0x8DC] = 1;
    wr<uint16_t>(F.playerPed, 0x730, 32);
    wr<uint16_t>(F.playerPed, 0x750, 25);
    // Weather.
    F.oldW = 1; F.newW = 1; F.forcedW = -1; F.region = 0;
    F.heatCtrl = 0.77f;
    F.waterFogCtrl = 0.66f;
    F.streamTimer = 800;
    F.clockHour = 12; F.clockMin = 30; F.clockSec = 0;
    F.frameCounter = 1; F.timerMs = 10000;
    F.heatStart = 7; F.heatEnd = 19;
    F.heatFade = 0.1f; F.heatInsideFade = 0.05f;
    F.storedValue = 3;
    for (int i = 0; i < 16; ++i) F.vectorToSun[i][2] = 0.1f;
    wr<uint16_t>(F.currentColours, 0x2A, 10);
    wr<uint16_t>(F.currentColours, 0x2C, 20);
    wr<uint16_t>(F.currentColours, 0x2E, 30);
    // TimeCycle tabel deterministik per tabel/time/weather.
    for (int k = 0; k < 47; ++k)
        for (int t = 0; t < 8; ++t)
            for (int w = 0; w < 23; ++w) {
                int idx = t * 23 + w;
                int v = 10 + ((k * 37 + t * 23 + w * 11) % 180);
                if (k >= 18 && k <= 20) // sun/sprite signed kecil
                    v = ((t * 3 + w + k) % 20) - 5;
                F.tcTab[k][idx] = (uint8_t)v;
            }
    for (int t = 0; t < 8; ++t)
        for (int w = 0; w < 23; ++w) {
            int idx = t * 23 + w;
            F.tcFar[idx] = (int16_t)(400 + ((t * 50 + w * 30) % 800));
            F.tcFog[idx] = (int16_t)(50 + ((t * 7 + w * 13) % 200));
            for (int g = 0; g < 3; ++g)
                for (int j = 0; j < 4; ++j)
                    F.tcGrade[g][idx * 4 + j] =
                        0.1f * g + 0.01f * t + 0.001f * w +
                        0.25f * j;
        }
    std::memset(F.coloursOut, 0x5A, sizeof F.coloursOut);
    F.belowGrey[0] = 1; F.belowGrey[1] = 2;
    F.belowGrey[2] = 3; F.belowGrey[3] = 4;
    F.brightAdded[0] = F.brightAdded[1] = F.brightAdded[2] = 9.0f;
    F.lightsMult = 1.0f;
    wr<int32_t>(F.mobileSettings, 0x10, 2);
    wr<int32_t>(F.mobileSettings, 0x290, 60);
    // Frontend.
    F.volumesPtr = F.volumes;
    for (int i = 0; i < 128; ++i) F.volumes[i] = (int8_t)(-30 + (i % 50));
    F.feEnt[0x91] = 2;                 // loadingTrackIndex
    wr<int16_t>(F.feEnt, 0x96, 28);    // bulletPassBank
    // Stats.
    for (int i = 0; i < 82; ++i) F.statFloat[i] = 10.0f + i * 1.5f;
    F.statFloat[0] = 25.0f;
    F.statFloat[1] = 50.0f;
    for (int i = 0; i < 223; ++i) F.statInt[i] = 100 + i * 3;
    F.statInt[23] = 3;
    F.statInt[49] = 3661000;
    F.statInt[54] = 5; F.statInt[55] = 6; F.statInt[93] = 7;
    F.statInt[111] = 8; F.statInt[112] = 9;
    F.statInt[121] = 10; F.statInt[122] = 11;
    F.statInt[123] = 12; F.statInt[124] = 13;
    for (int i = 0; i < 32; ++i) F.pedsKilled[i] = (uint32_t)i;
    F.pedsKilled[7] = 5; F.pedsKilled[10] = 50;
    F.pedsKilled[20] = 77;
    for (int i = 0; i < 14; ++i) F.listen[i] = i * 10;
    F.listen[3] = 999; F.listen[5] = 1;
    wr<void*>(F.players, 0, F.playerInfo);
    wr<float>(F.playerInfo, 0x6B4, 123.5f);
    F.territory = 0.42f;
    F.gangRatings[0] = 1; F.gangRatings[1] = 2;
    F.gangRatings[2] = -1;
    F.gangStrength[0] = 10; F.gangStrength[1] = 20;
    F.gangStrength[2] = 30;
    F.numTagged = 30; F.numTags = 100; F.numJumps = 70;
    std::snprintf(F.gString, sizeof F.gString, "SEED");
    std::snprintf(F.gString2, sizeof F.gString2, "SEED2");
    F.gGxt[0] = 'S'; F.gGxt[1] = 0;
    F.gGxt2[0] = 'T'; F.gGxt2[1] = 0;
}
void dumpFx() {
    Fixture& F = g_fix[g_side];
    std::string s = "state count=" +
        num(rd<int32_t>(F.fxBp, 0x50)) + " foundHeat=" +
        num(F.fxMan[0x110]);
    for (int i = 0; i < 3; ++i)
        s += " currRot" + num(i) + "=" +
             fnum(rd<float>(F.particles[i], 0x44));
    out(s);
}
void dumpWeather() {
    Fixture& F = g_fix[g_side];
    out("state old=" + num(F.oldW) + " new=" + num(F.newW) +
        " forced=" + num(F.forcedW) + " region=" + num(F.region) +
        " inList=" + num(F.typeInList) + " interp=" +
        fnum(F.interp) + " wet=" + fnum(F.wet) + " rain=" +
        fnum(F.rain) + " sand=" + fnum(F.sand) + " cloud=" +
        fnum(F.cloud) + " fog=" + fnum(F.fog) + "/" +
        fnum(F.fogSf) + " extraSunny=" + fnum(F.extraSunny) +
        " rainbow=" + fnum(F.rainbow) + " glare=" +
        fnum(F.sunGlare) + " heat=" + fnum(F.heatHaze) + "/" +
        fnum(F.heatCtrl) + " waterFog=" + fnum(F.waterFogCtrl) +
        " wind=" + fnum(F.wind) + "/" + fnum(F.windClipped) +
        " windDir=" + vnum(F.windDir) + " wavy=" + fnum(F.wavy) +
        " head=" + fnum(F.headSpec) + " traffic=" +
        fnum(F.traffic) + " burst=" + num(F.lightningBurst) +
        " flash=" + num(F.lightningFlash) + " lstart=" +
        num(F.lightningStart) + " ldur=" +
        num(F.lightningDuration) + " when=" + unum(F.whenSound) +
        " flashCh=" + unum(F.flashChange));
}
void dumpTimeCycle() {
    Fixture& F = g_fix[g_side];
    uint32_t stored = F.storedValue & 0xF;
    out("state colours=" + hexBytes(F.coloursOut, 0xDC) +
        " stored=" + unum(F.storedValue) + " sun=" +
        vnum(F.vectorToSun[stored]) + " shadow=" +
        fnum(F.shadowArr[0][stored]) + "," +
        fnum(F.shadowArr[1][stored]) + "," +
        fnum(F.shadowArr[2][stored]) + "," +
        fnum(F.shadowArr[3][stored]) + "," +
        fnum(F.shadowArr[4][stored]) + "," +
        fnum(F.shadowArr[5][stored]) + " fogRed=" +
        num(F.fogReduction) + " extraInter=" + fnum(F.extraInter) +
        " grey=" + num(F.belowGrey[0]) + "," + num(F.belowGrey[1]) +
        "," + num(F.belowGrey[2]) + "," + num(F.belowGrey[3]) +
        " brightAdd=" + fnum(F.brightAdded[0]) + "," +
        fnum(F.brightAdded[1]) + "," + fnum(F.brightAdded[2]) +
        " curAmb=" + fnum(rd<float>(F.currentColours, 0)) + "," +
        fnum(rd<float>(F.currentColours, 4)) + "," +
        fnum(rd<float>(F.currentColours, 8)) + " curSky=" +
        num(rd<uint16_t>(F.currentColours, 0x24)) + "," +
        num(rd<uint16_t>(F.currentColours, 0x26)) + "," +
        num(rd<uint16_t>(F.currentColours, 0x28)));
}
void dumpFrontend() {
    Fixture& F = g_fix[g_side];
    out("state wakeTrig=" + num(F.feEnt[0x90]) + " loadIdx=" +
        num((int8_t)F.feEnt[0x91]) + " bulletCount=" +
        num(rd<int16_t>(F.feEnt, 0x94)) + " bulletBank=" +
        num(rd<int16_t>(F.feEnt, 0x96)) + " pickupFrame=" +
        unum(rd<uint32_t>(F.feEnt, 0x98)) + " partFrame=" +
        unum(rd<uint32_t>(F.feEnt, 0x9C)) + " bulletFrame=" +
        unum(rd<uint32_t>(F.feEnt, 0xA0)) + " resprayMs=" +
        unum(rd<uint32_t>(F.feEnt, 0xA4)) + " timerMs=" +
        unum(rd<uint32_t>(F.feEnt, 0xA8)) + " wakePtr=" +
        tagPtr(rd<void*>(F.feEnt, 0xB0)));
}
void dumpStats(int32_t ret) {
    Fixture& F = g_fix[g_side];
    out("state ret=" + num(ret) + " gString=\"" + cstr(F.gString) +
        "\" gString2=\"" + cstr(F.gString2) + "\" gxt=\"" +
        gxtStr(F.gGxt) + "\" gxt2=\"" + gxtStr(F.gGxt2) +
        "\" bar=" + num(F.barChart) + " fav3=" + num(F.favRadio[3]) +
        " fav5=" + num(F.favRadio[5]));
}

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

constexpr uint32_t kM_fx = 1u << 0;
constexpr uint32_t kM_weather = 1u << 1;
constexpr uint32_t kM_tc = 1u << 2;
constexpr uint32_t kM_front = 1u << 3;
constexpr uint32_t kM_stats = 1u << 4;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_fx | kM_weather},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderState), kM_fx},
    {"_Z11RenderBeginP8RwRasterP11RwMatrixTagj", nullptr,
     reinterpret_cast<void*>(&rec_RenderBegin), kM_fx},
    {"_Z9RenderEndv", nullptr,
     reinterpret_cast<void*>(&rec_RenderEnd), kM_fx},
    {"_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii", nullptr,
     reinterpret_cast<void*>(&rec_RenderAddTri), kM_fx},
    {"_ZN13FxEmitterBP_c14RenderHeatHazeEP8RwCamerajf", nullptr,
     reinterpret_cast<void*>(&rec_RenderHeatHaze), kM_fx},
    {"_Z14RwV3dNormalizeP5RwV3dPKS_", nullptr,
     reinterpret_cast<void*>(&rec_V3dNormalize), kM_fx},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_V3dTransformPoints), kM_fx},
    {"_Z11RwV3dLengthPK5RwV3d", nullptr,
     reinterpret_cast<void*>(&rec_V3dLength), kM_fx},
    {"_ZN15FxInfoManager_c17ProcessRenderInfoEffffhP12RenderInfo_t",
     nullptr, reinterpret_cast<void*>(&rec_ProcessRenderInfo),
     kM_fx},
    {"_ZN11FxManager_c16FxRwMatrixCreateEv", nullptr,
     reinterpret_cast<void*>(&rec_FxRwMatrixCreate), kM_fx},
    {"_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_FxRwMatrixDestroy), kM_fx},
    {"_ZN10FxSystem_c18GetCompositeMatrixEP11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_GetCompositeMatrix), kM_fx},
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
     nullptr, reinterpret_cast<void*>(&rec_AddParticle), kM_fx},
    {"_ZN10CCullZones9CamNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_CamNoRain),
     kM_weather | kM_tc},
    {"_ZN10CCullZones12PlayerNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_PlayerNoRain),
     kM_weather | kM_tc},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed),
     kM_weather | kM_stats},
    {"_Z17FindPlayerVehicleib", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerVehicle), kM_tc},
    {"_ZN4CPad6GetPadEi", nullptr,
     reinterpret_cast<void*>(&rec_GetPad), kM_weather},
    {"_ZN4CPad10StartShakeEshj", nullptr,
     reinterpret_cast<void*>(&rec_StartShake), kM_weather},
    {"_ZNK12CTaskManager21GetSimplestActiveTaskEv", nullptr,
     reinterpret_cast<void*>(&rec_GetSimplestTask), kM_weather},
    {"_ZN8CWeather7AddRainEv", nullptr,
     reinterpret_cast<void*>(&rec_AddRain), kM_weather},
    {"_ZN8CWeather18UpdateInTunnelnessEv", nullptr,
     reinterpret_cast<void*>(&rec_UpdateInTunnelness), kM_weather},
    {"_ZN21CAEWeatherAudioEntity13AddAudioEventEi", nullptr,
     reinterpret_cast<void*>(&rec_WeatherAddAudioEvent),
     kM_weather},
    {"_ZN21CAEWeatherAudioEntity7ServiceEv", nullptr,
     reinterpret_cast<void*>(&rec_WeatherService), kM_weather},
    {"_ZN12CPostEffects16IsVisionFXActiveEv", nullptr,
     reinterpret_cast<void*>(&rec_IsVisionFXActive), kM_tc},
    {"_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_",
     nullptr, reinterpret_cast<void*>(&rec_CalcPedShadowValues),
     kM_tc},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_front},
    {"_ZN16CAEAudioHardware13IsSoundLoadedEtts", nullptr,
     reinterpret_cast<void*>(&rec_SoundLoaded), kM_front},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr,
     reinterpret_cast<void*>(&rec_LoadBank), kM_front},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf", nullptr,
     reinterpret_cast<void*>(&rec_ResolveProb), kM_front},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_RandomRangeI), kM_front},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInitialise),
     kM_front},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestNewSound), kM_front},
    {"_ZN8CAESoundD1Ev", "_ZN8CAESoundD2Ev",
     reinterpret_cast<void*>(&rec_SoundDtor), kM_front},
    {"_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity",
     nullptr, reinterpret_cast<void*>(&rec_AreSoundsEvent),
     kM_front},
    {"_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs", nullptr,
     reinterpret_cast<void*>(&rec_AreSoundsBankSlot), kM_front},
    {"_ZN15CAESoundManager43CancelSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity",
     nullptr, reinterpret_cast<void*>(&rec_CancelSoundsEvent),
     kM_front},
    {"_ZN22CAETwinLoopSoundEntity10InitialiseEsssP14CAEAudioEntityttss",
     nullptr, reinterpret_cast<void*>(&rec_TwinInitialise),
     kM_front},
    {"_ZN22CAETwinLoopSoundEntity17PlayTwinLoopSoundE7CVectorfffft",
     nullptr, reinterpret_cast<void*>(&rec_TwinPlay), kM_front},
    {"_ZN22CAETwinLoopSoundEntity18StopSoundAndForgetEv", nullptr,
     reinterpret_cast<void*>(&rec_TwinStopForget), kM_front},
    {"_ZN13CLocalisation10GermanGameEv", nullptr,
     reinterpret_cast<void*>(&rec_GermanGame), kM_stats},
    {"_ZN13CLocalisation6MetricEv", nullptr,
     reinterpret_cast<void*>(&rec_Metric), kM_stats},
    {"_ZN5CText3GetEPKc", nullptr,
     reinterpret_cast<void*>(&rec_TextGet), kM_stats},
    {"_Z12GxtCharStrcpyPtPKt", nullptr,
     reinterpret_cast<void*>(&rec_GxtStrcpy), kM_stats},
    {"_Z14AsciiToGxtCharPKcPt", nullptr,
     reinterpret_cast<void*>(&rec_AsciiToGxt), kM_stats},
    {"_Z14GxtCharToAsciiPtt", nullptr,
     reinterpret_cast<void*>(&rec_GxtToAscii), kM_stats},
    {"_ZN5CFont25FilterOutTokensFromStringEPt", nullptr,
     reinterpret_cast<void*>(&rec_FontFilter), kM_stats},
    {"_ZN4CPed14GetWeaponSkillE11eWeaponType", nullptr,
     reinterpret_cast<void*>(&rec_PedWeaponSkill), kM_stats},
    {"_ZN12CAudioEngine22GetRadioStationNameKeyEaPc", nullptr,
     reinterpret_cast<void*>(&rec_StationNameKey), kM_stats},
    {"_ZN12CAudioEngine26GetRadioStationListenTimesEv", nullptr,
     reinterpret_cast<void*>(&rec_ListenTimes), kM_stats},
};

// Nama tabel CTimeCycle [8][23] urutan tcTab[0..46].
const char* const kTcTabNames[47] = {
    "_ZN10CTimeCycle13m_nAmbientRedE",
    "_ZN10CTimeCycle15m_nAmbientGreenE",
    "_ZN10CTimeCycle14m_nAmbientBlueE",
    "_ZN10CTimeCycle17m_nAmbientRed_ObjE",
    "_ZN10CTimeCycle19m_nAmbientGreen_ObjE",
    "_ZN10CTimeCycle18m_nAmbientBlue_ObjE",
    "_ZN10CTimeCycle12m_nSkyTopRedE",
    "_ZN10CTimeCycle14m_nSkyTopGreenE",
    "_ZN10CTimeCycle13m_nSkyTopBlueE",
    "_ZN10CTimeCycle15m_nSkyBottomRedE",
    "_ZN10CTimeCycle17m_nSkyBottomGreenE",
    "_ZN10CTimeCycle16m_nSkyBottomBlueE",
    "_ZN10CTimeCycle13m_nSunCoreRedE",
    "_ZN10CTimeCycle15m_nSunCoreGreenE",
    "_ZN10CTimeCycle14m_nSunCoreBlueE",
    "_ZN10CTimeCycle15m_nSunCoronaRedE",
    "_ZN10CTimeCycle17m_nSunCoronaGreenE",
    "_ZN10CTimeCycle16m_nSunCoronaBlueE",
    "_ZN10CTimeCycle10m_fSunSizeE",
    "_ZN10CTimeCycle13m_fSpriteSizeE",
    "_ZN10CTimeCycle19m_fSpriteBrightnessE",
    "_ZN10CTimeCycle17m_nShadowStrengthE",
    "_ZN10CTimeCycle22m_nLightShadowStrengthE",
    "_ZN10CTimeCycle21m_nPoleShadowStrengthE",
    "_ZN10CTimeCycle27m_fLightsOnGroundBrightnessE",
    "_ZN10CTimeCycle15m_nLowCloudsRedE",
    "_ZN10CTimeCycle17m_nLowCloudsGreenE",
    "_ZN10CTimeCycle16m_nLowCloudsBlueE",
    "_ZN10CTimeCycle24m_nFluffyCloudsBottomRedE",
    "_ZN10CTimeCycle26m_nFluffyCloudsBottomGreenE",
    "_ZN10CTimeCycle25m_nFluffyCloudsBottomBlueE",
    "_ZN10CTimeCycle11m_fWaterRedE",
    "_ZN10CTimeCycle13m_fWaterGreenE",
    "_ZN10CTimeCycle12m_fWaterBlueE",
    "_ZN10CTimeCycle13m_fWaterAlphaE",
    "_ZN10CTimeCycle13m_fPostFx1RedE",
    "_ZN10CTimeCycle15m_fPostFx1GreenE",
    "_ZN10CTimeCycle14m_fPostFx1BlueE",
    "_ZN10CTimeCycle15m_fPostFx1AlphaE",
    "_ZN10CTimeCycle13m_fPostFx2RedE",
    "_ZN10CTimeCycle15m_fPostFx2GreenE",
    "_ZN10CTimeCycle14m_fPostFx2BlueE",
    "_ZN10CTimeCycle15m_fPostFx2AlphaE",
    "_ZN10CTimeCycle13m_fCloudAlphaE",
    "_ZN10CTimeCycle24m_nHighLightMinIntensityE",
    "_ZN10CTimeCycle16m_nWaterFogAlphaE",
    "_ZN10CTimeCycle18m_nDirectionalMultE",
};

using FxFn = void (*)(void*, void*, uint32_t, float, uint8_t);
using WeatherFn = void (*)();
using TcFn = void (*)(Vec3, void*);
using FrontFn = void (*)(void*, int32_t, float, float);
using StatsFn = int32_t (*)(int32_t, uint8_t);
struct Fns {
    FxFn fx[2];
    WeatherFn weather[2];
    TcFn tc[2];
    FrontFn front[2];
    StatsFn stats[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN13FxEmitterBP_c6RenderEP8RwCamerajfh",
                f.fx[0], f.fx[1]) ||
        !c.pair("_ZN8CWeather6UpdateEv", f.weather[0],
                f.weather[1]) ||
        !c.pair("_ZN10CTimeCycle19CalcColoursForPointE7CVectorP10CColourSet",
                f.tc[0], f.tc[1]) ||
        !c.pair("_ZN22CAEFrontendAudioEntity13AddAudioEventEiff",
                f.front[0], f.front[1]) ||
        !c.pair("_ZN6CStats17ConstructStatLineEih", f.stats[0],
                f.stats[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.fx[side]);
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
                    (std::string("w91 slot GOT ") +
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
        Fixture& F = g_fix[side]; (void)F;
        std::vector<Global> globals = {
            {"g_fxMan", "_Z7g_fxMan", (void*)F.fxMan, kM_fx},
            {"g_fx", "_Z4g_fx", (void*)F.fxGlobal, kM_fx},
            {"g_blendFunctions", "_Z16g_blendFunctions",
             (void*)F.blend, kM_fx},
            {"_ZN6CMaths11ms_SinTableE", nullptr,
             (void*)F.sinTable, kM_fx},
            {"TheCamera", "_Z9TheCamera", (void*)F.camera,
             kM_fx | kM_weather | kM_tc},
            {"_ZN6CTimer12ms_fTimeStepE", nullptr,
             (void*)&F.timeStep, kM_fx | kM_weather | kM_tc},
            {"_ZN6CTimer14m_FrameCounterE", nullptr,
             (void*)&F.frameCounter, kM_weather},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_weather | kM_front | kM_stats},
            {"_ZN6CTimer11m_CodePauseE", nullptr,
             (void*)&F.codePause, kM_weather | kM_front},
            {"_ZN6CTimer11m_UserPauseE", nullptr,
             (void*)&F.userPause, kM_front},
            {"_ZN6CClock18ms_nGameClockHoursE", nullptr,
             (void*)&F.clockHour, kM_weather | kM_tc},
            {"_ZN6CClock20ms_nGameClockMinutesE", nullptr,
             (void*)&F.clockMin, kM_weather | kM_tc},
            {"_ZN6CClock20ms_nGameClockSecondsE", nullptr,
             (void*)&F.clockSec, kM_weather | kM_tc},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_weather},
            {"_ZN12CCutsceneMgr10ms_runningE", nullptr,
             (void*)&F.cutscene, kM_weather | kM_tc},
            {"_ZN10CSpecialFX15bSnapShotActiveE", nullptr,
             (void*)&F.snapshot, kM_weather},
            {"_ZN12CPostEffects26m_HeatHazeFXHourOfDayStartE",
             nullptr, (void*)&F.heatStart, kM_weather},
            {"_ZN12CPostEffects24m_HeatHazeFXHourOfDayEndE",
             nullptr, (void*)&F.heatEnd, kM_weather},
            {"_ZN12CPostEffects22m_fHeatHazeFXFadeSpeedE", nullptr,
             (void*)&F.heatFade, kM_weather},
            {"_ZN12CPostEffects36m_fHeatHazeFXInsideBuildingFadeSpeedE",
             nullptr, (void*)&F.heatInsideFade, kM_weather},
            {"_ZN8CWeather20m_WeatherAudioEntityE", nullptr,
             (void*)F.weatherEnt, kM_weather},
            {"_ZN8CWeather14OldWeatherTypeE", nullptr,
             (void*)&F.oldW, kM_weather | kM_tc},
            {"_ZN8CWeather14NewWeatherTypeE", nullptr,
             (void*)&F.newW, kM_weather | kM_tc},
            {"_ZN8CWeather17ForcedWeatherTypeE", nullptr,
             (void*)&F.forcedW, kM_weather},
            {"_ZN8CWeather13WeatherRegionE", nullptr,
             (void*)&F.region, kM_weather},
            {"_ZN8CWeather17WeatherTypeInListE", nullptr,
             (void*)&F.typeInList, kM_weather},
            {"_ZN8CWeather18InterpolationValueE", nullptr,
             (void*)&F.interp, kM_weather | kM_tc},
            {"_ZN8CWeather8WetRoadsE", nullptr, (void*)&F.wet,
             kM_weather},
            {"_ZN8CWeather13CloudCoverageE", nullptr,
             (void*)&F.cloud, kM_weather},
            {"_ZN8CWeather9FoggynessE", nullptr, (void*)&F.fog,
             kM_weather},
            {"_ZN8CWeather12Foggyness_SFE", nullptr,
             (void*)&F.fogSf, kM_weather},
            {"_ZN8CWeather14ExtraSunnynessE", nullptr,
             (void*)&F.extraSunny, kM_weather},
            {"_ZN8CWeather14UnderWaternessE", nullptr,
             (void*)&F.under, kM_weather | kM_tc},
            {"_ZN8CWeather10WaterDepthE", nullptr,
             (void*)&F.waterDepth, kM_weather},
            {"_ZN8CWeather12InTunnelnessE", nullptr,
             (void*)&F.inTunnel, kM_weather | kM_tc},
            {"_ZN8CWeather4RainE", nullptr, (void*)&F.rain,
             kM_weather},
            {"_ZN8CWeather9SandstormE", nullptr, (void*)&F.sand,
             kM_weather},
            {"_ZN8CWeather4WindE", nullptr, (void*)&F.wind,
             kM_weather},
            {"_ZN8CWeather7WindDirE", nullptr, (void*)F.windDir,
             kM_weather},
            {"_ZN8CWeather11WindClippedE", nullptr,
             (void*)&F.windClipped, kM_weather},
            {"_ZN8CWeather8WavynessE", nullptr, (void*)&F.wavy,
             kM_weather},
            {"_ZN8CWeather7RainbowE", nullptr, (void*)&F.rainbow,
             kM_weather},
            {"_ZN8CWeather8SunGlareE", nullptr, (void*)&F.sunGlare,
             kM_weather},
            {"_ZN8CWeather8HeatHazeE", nullptr, (void*)&F.heatHaze,
             kM_weather},
            {"_ZN8CWeather17HeatHazeFXControlE", nullptr,
             (void*)&F.heatCtrl, kM_weather},
            {"_ZN8CWeather8WaterFogE", nullptr,
             (void*)&F.waterFog, kM_weather},
            {"_ZN8CWeather17WaterFogFXControlE", nullptr,
             (void*)&F.waterFogCtrl, kM_weather},
            {"_ZN8CWeather18HeadLightsSpectrumE", nullptr,
             (void*)&F.headSpec, kM_weather},
            {"_ZN8CWeather14LightningBurstE", nullptr,
             (void*)&F.lightningBurst, kM_weather},
            {"_ZN8CWeather14LightningFlashE", nullptr,
             (void*)&F.lightningFlash, kM_weather},
            {"_ZN8CWeather14LightningStartE", nullptr,
             (void*)&F.lightningStart, kM_weather},
            {"_ZN8CWeather17LightningDurationE", nullptr,
             (void*)&F.lightningDuration, kM_weather},
            {"_ZN8CWeather24WhenToPlayLightningSoundE", nullptr,
             (void*)&F.whenSound, kM_weather},
            {"_ZN8CWeather24LightningFlashLastChangeE", nullptr,
             (void*)&F.flashChange, kM_weather},
            {"_ZN8CWeather27CurrentRainParticleStrengthE", nullptr,
             (void*)&F.rainStrength, kM_weather},
            {"_ZN8CWeather23TrafficLightsBrightnessE", nullptr,
             (void*)&F.traffic, kM_weather},
            {"_ZN8CWeather20StreamAfterRainTimerE", nullptr,
             (void*)&F.streamTimer, kM_weather},
            {"_ZN8CWeather17bScriptsForceRainE", nullptr,
             (void*)&F.scriptsForceRain, kM_tc},
            {"_ZN10CTimeCycle10m_fFarClipE", nullptr,
             (void*)F.tcFar, kM_tc},
            {"_ZN10CTimeCycle11m_fFogStartE", nullptr,
             (void*)F.tcFog, kM_tc},
            {"_ZN10CTimeCycle11m_vRedGradeE", nullptr,
             (void*)F.tcGrade[0], kM_tc},
            {"_ZN10CTimeCycle13m_vGreenGradeE", nullptr,
             (void*)F.tcGrade[1], kM_tc},
            {"_ZN10CTimeCycle12m_vBlueGradeE", nullptr,
             (void*)F.tcGrade[2], kM_tc},
            {"_ZN10CTimeCycle16m_CurrentColoursE", nullptr,
             (void*)F.currentColours, kM_weather | kM_tc},
            {"_ZN10CTimeCycle8m_aBoxesE", nullptr,
             (void*)F.tcBoxes, kM_tc},
            {"_ZN10CTimeCycle10m_NumBoxesE", nullptr,
             (void*)&F.numBoxes, kM_tc},
            {"_ZN10CTimeCycle20m_CurrentStoredValueE", nullptr,
             (void*)&F.storedValue, kM_weather | kM_tc},
            {"_ZN10CTimeCycle13m_VectorToSunE", nullptr,
             (void*)F.vectorToSun, kM_weather | kM_tc},
            {"_ZN10CTimeCycle15m_fShadowFrontXE", nullptr,
             (void*)F.shadowArr[0], kM_tc},
            {"_ZN10CTimeCycle15m_fShadowFrontYE", nullptr,
             (void*)F.shadowArr[1], kM_tc},
            {"_ZN10CTimeCycle14m_fShadowSideXE", nullptr,
             (void*)F.shadowArr[2], kM_tc},
            {"_ZN10CTimeCycle14m_fShadowSideYE", nullptr,
             (void*)F.shadowArr[3], kM_tc},
            {"_ZN10CTimeCycle22m_fShadowDisplacementXE", nullptr,
             (void*)F.shadowArr[4], kM_tc},
            {"_ZN10CTimeCycle22m_fShadowDisplacementYE", nullptr,
             (void*)F.shadowArr[5], kM_tc},
            {"_ZN10CTimeCycle14m_FogReductionE", nullptr,
             (void*)&F.fogReduction, kM_tc},
            {"_ZN10CTimeCycle13m_ExtraColourE", nullptr,
             (void*)&F.extraColour, kM_tc},
            {"_ZN10CTimeCycle24m_ExtraColourWeatherTypeE", nullptr,
             (void*)&F.extraWeather, kM_tc},
            {"_ZN10CTimeCycle16m_bExtraColourOnE", nullptr,
             (void*)&F.extraOn, kM_tc},
            {"_ZN10CTimeCycle18m_ExtraColourInterE", nullptr,
             (void*)&F.extraInter, kM_tc},
            {"_ZN10CTimeCycle18m_BelowHorizonGreyE", nullptr,
             (void*)F.belowGrey, kM_tc},
            {"_ZN10CTimeCycle29m_BrightnessAddedToAmbientRedE",
             nullptr, (void*)&F.brightAdded[0], kM_tc},
            {"_ZN10CTimeCycle31m_BrightnessAddedToAmbientGreenE",
             nullptr, (void*)&F.brightAdded[1], kM_tc},
            {"_ZN10CTimeCycle30m_BrightnessAddedToAmbientBlueE",
             nullptr, (void*)&F.brightAdded[2], kM_tc},
            {"_ZN8CCoronas10LightsMultE", nullptr,
             (void*)&F.lightsMult, kM_tc},
            {"_ZN14MobileSettings8settingsE", nullptr,
             (void*)F.mobileSettings, kM_tc},
            {"RQCaps", "_Z6RQCaps", (void*)F.rqCaps, kM_tc},
            {"_ZN12CPostEffects14m_bNightVisionE", nullptr,
             (void*)&F.nightVis, kM_tc},
            {"_ZN12CPostEffects17m_bInfraredVisionE", nullptr,
             (void*)&F.infraVis, kM_tc},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE", nullptr,
             (void*)&F.volumesPtr, kM_front},
            {"AEAudioHardware", "_Z15AEAudioHardware",
             (void*)F.audioHw, kM_front},
            {"AESoundManager", "_Z14AESoundManager",
             (void*)F.soundMgr, kM_front},
            {"_ZN6CStats14StatTypesFloatE", nullptr,
             (void*)F.statFloat, kM_stats},
            {"_ZN6CStats12StatTypesIntE", nullptr,
             (void*)F.statInt, kM_stats},
            {"_ZN6CStats20PedsKilledOfThisTypeE", nullptr,
             (void*)F.pedsKilled, kM_stats},
            {"_ZN6CStats24FavoriteRadioStationListE", nullptr,
             (void*)F.favRadio, kM_stats},
            {"_ZN6CStats21m_ThisStatIsABarChartE", nullptr,
             (void*)&F.barChart, kM_stats},
            {"gString", "_Z7gString", (void*)F.gString, kM_stats},
            {"gString2", "_Z8gString2", (void*)F.gString2,
             kM_stats},
            {"gGxtString", "_Z10gGxtString", (void*)F.gGxt,
             kM_stats},
            {"gGxtString2", "_Z11gGxtString2", (void*)F.gGxt2,
             kM_stats},
            {"TheText", "_Z7TheText", (void*)F.theText, kM_stats},
            {"AudioEngine", "_Z11AudioEngine",
             (void*)F.audioEngine, kM_stats},
            {"_ZN6CWorld7PlayersE", nullptr, (void*)F.players,
             kM_stats},
            {"_ZN9CGangWars31TerritoryUnderControlPercentageE",
             nullptr, (void*)&F.territory, kM_stats},
            {"_ZN9CGangWars11GangRatingsE", nullptr,
             (void*)F.gangRatings, kM_stats},
            {"_ZN9CGangWars18GangRatingStrengthE", nullptr,
             (void*)F.gangStrength, kM_stats},
            {"_ZN11CTagManager12ms_numTaggedE", nullptr,
             (void*)&F.numTagged, kM_stats},
            {"_ZN11CTagManager10ms_numTagsE", nullptr,
             (void*)&F.numTags, kM_stats},
            {"_ZN17CStuntJumpManager11m_iNumJumpsE", nullptr,
             (void*)&F.numJumps, kM_stats},
        };
        for (int k = 0; k < 47; ++k)
            globals.push_back({kTcTabNames[k], nullptr,
                               (void*)F.tcTab[k], kM_tc});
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
                    (std::string("w91 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w91 GOT patch sink+global sisa-termurah");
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

} // namespace wave91

// ------------------------------------------------------------- cases
DT_TEST(wave91, w91_fx_render,
        "_ZN13FxEmitterBP_c6RenderEP8RwCamerajfh") {
    using namespace wave91;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_fx)) return;
    auto seedParticles = [&](int side, int count) {
        Fixture& F = g_fix[side]; (void)F;
        for (int i = 0; i < 4; ++i)
            wr<void*>(F.fxBp, 0x18 + i * 8, F.fxTex[i]);
        wr<void*>(F.fxBp, 0x40, count ? (void*)F.particles[0]
                                       : nullptr);
        wr<void*>(F.fxBp, 0x48,
                  count ? (void*)F.particles[count - 1] : nullptr);
        wr<int32_t>(F.fxBp, 0x50, count);
        wr<void*>(F.fxBp, 0x60, F.fxInfoPtrs);
        for (int i = 0; i < count; ++i) {
            unsigned char* p = F.particles[i];
            wr<void*>(p, 0x08,
                      i + 1 < count ? (void*)F.particles[i + 1]
                                    : nullptr);
            wr<float>(p, 0x10, 2.0f);
            wr<float>(p, 0x14, 1.0f);
            wr<float>(p, 0x18, 10.0f + i);
            wr<float>(p, 0x1C, 20.0f);
            wr<float>(p, 0x20, 30.0f);
            wr<float>(p, 0x24, 1.0f);
            wr<float>(p, 0x28, 2.0f);
            wr<float>(p, 0x2C, 0.0f);
            wr<void*>(p, 0x30, F.fxSys);
            wr<uint8_t>(p, 0x38, 0xFF);
            wr<uint8_t>(p, 0x39, 0xFF);
            wr<uint8_t>(p, 0x3A, 0xFF);
            wr<uint8_t>(p, 0x3B, 0xFF);
            wr<uint8_t>(p, 0x3C, 0xFF);
            wr<uint8_t>(p, 0x3E, 128);
            wr<uint8_t>(p, 0x3F, 255);
            wr<uint8_t>(p, 0x40, 64);
            wr<uint8_t>(p, 0x41, 200);
            wr<uint8_t>(p, 0x42, 0xFF);
            wr<uint8_t>(p, 0x43, 0);
            wr<float>(p, 0x44, 0.0f);
        }
    };
    script(c, {"RenderHeatHaze(FXBP,FXCAM,7,0.500000)",
               "foundHeat=1", "foundHeat=0"},
           {"RenderBegin", "RenderAddTri"},
           "w91 fx dispatch heat/info", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 2);
               F.fxBp[0x75] = 1;
               f.fx[side](F.fxBp, F.fxCam, 7, 0.5f, 1);
               dumpFx();
               F.fxBp[0x75] = 0;
               f.fx[side](F.fxBp, F.fxCam, 7, 0.5f, 1);
               dumpFx();
               wr<int32_t>(F.fxBp, 0x58, 2);
               wr<uint16_t>(F.fxInfos[1], 0x08, 0x4008);
               f.fx[side](F.fxBp, F.fxCam, 0, 1.0f, 0);
               dumpFx();
               seedParticles(side, 0);
               F.fxMan[0x110] = 0;
               f.fx[side](F.fxBp, F.fxCam, 0, 1.0f, 0);
               dumpFx();
           });
    script(c, {"state count=0", "RwRenderStateSet(12,imm1)",
               "RwRenderStateSet(10,imm12)",
               "RwRenderStateSet(11,imm13)",
               "RwRenderStateSet(12,imm0)",
               "RwRenderStateSet(10,imm11)",
               "RwRenderStateSet(11,imm10)", "RenderAddTri(",
               "RenderEnd()"},
           {"RenderHeatHaze", "AddParticle"},
           "w91 fx kosong + blend alpha on/off", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 0);
               f.fx[side](F.fxBp, F.fxCam, 0, 1.0f, 0);
               dumpFx();
               seedParticles(side, 1);
               F.fxBp[0x09] = 2; F.fxBp[0x0A] = 3;
               F.fxBp[0x0B] = 1;
               g_pre.infoQ.set({0});
               f.fx[side](F.fxBp, F.fxCam, 0, 1.0f, 0);
               dumpFx();
               F.fxBp[0x0B] = 0;
               g_pre.infoQ.set({0});
               f.fx[side](F.fxBp, F.fxCam, 0, 1.0f, 0);
               dumpFx();
           });
    script(c, {"RwV3dNormalize(", "RenderBegin(FXRASTER+0x48",
               "RenderBegin(FXRASTER+0x90", "currRot0=90.000000"},
           {"AddParticle", "RwV3dLength"},
           "w91 fx dir/flat/anim colId", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 3);
               F.fxBp[0x0B] = 1;
               wr<uint8_t>(F.particles[0], 0x42, 45);
               wr<uint8_t>(F.particles[0], 0x38, 128);
               wr<uint8_t>(F.particles[0], 0x3B, 128);
               wr<uint8_t>(F.particles[0], 0x3C, 128);
               g_pre.infoQ.set({1, 3, 4});
               f.fx[side](F.fxBp, F.fxCam, 0, 0.9f, 0);
               dumpFx();
               seedParticles(side, 2);
               F.fxBp[0x0B] = 1;
               g_pre.infoQ.set({5, 6});
               f.fx[side](F.fxBp, F.fxCam, 0, 0.9f, 0);
               dumpFx();
               seedParticles(side, 2);
               wr<void*>(F.fxBp, 0x20, nullptr);
               g_pre.infoQ.set({13, 4});
               f.fx[side](F.fxBp, F.fxCam, 0, 0.9f, 0);
               dumpFx();
           });
    script(c, {"RwV3dLength(", "AddParticle(SMOKESYS",
               "rand()->12345"},
           {"GetCompositeMatrix"},
           "w91 fx trail/smoke/brightness", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 3);
               F.fxBp[0x0B] = 1;
               wr<uint8_t>(F.particles[2], 0x41, 50);
               g_pre.infoQ.set({9, 10, 11});
               g_pre.randQ.set({12345});
               f.fx[side](F.fxBp, F.fxCam, 0, 0.9f, 0);
               dumpFx();
               seedParticles(side, 1);
               wr<float>(F.particles[0], 0x24, 0.0f);
               wr<float>(F.particles[0], 0x28, 0.0f);
               g_pre.infoQ.set({12});
               f.fx[side](F.fxBp, F.fxCam, 0, 0.9f, 0);
               dumpFx();
           });
    script(c, {"GetCompositeMatrix(FXSYS,",
               "RwV3dTransformPoints(1,", "currRot0=270.000000",
               "RenderBegin(null,null,1)"},
           {"AddParticle"},
           "w91 fx local/alpha negatif/tex null", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 3);
               F.fxBp[0x0B] = 1;
               wr<uint8_t>(F.particles[0], 0x43, 1);
               wr<float>(F.particles[0], 0x44, -90.0f);
               wr<void*>(F.fxTex[0], 0, nullptr);
               g_pre.infoQ.set({2, 8, 0});
               f.fx[side](F.fxBp, F.fxCam, 0, 1.0f, 0);
               dumpFx();
           });
}

DT_TEST(wave91, w91_weather_upd, "_ZN8CWeather6UpdateEv") {
    using namespace wave91;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_weather)) return;
    auto setTypes = [&](int side, int oldT, int newT) {
        Fixture& F = g_fix[side]; (void)F;
        F.oldW = (int16_t)oldT;
        F.newW = (int16_t)newT;
    };
    script(c, {"CWeather::AddRain()", "UpdateInTunnelness()",
               "CAEWeatherAudioEntity::Service(WEATHERENT)",
               "region=1", "new=2", "old=1"},
           {"AddAudioEvent", "StartShake"},
           "w91 weather baseline + rollover list", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               setTypes(side, 1, 1);
               F.frameCounter = 16;
               F.clockMin = 30;
               F.interp = 0.0f;
               g_pre.randQ.set({7, 7, 7});
               f.weather[side]();
               dumpWeather();
               F.clockMin = 0;
               F.interp = 0.9f;
               F.frameCounter = 17;
               g_pre.randQ.set({7, 7, 7});
               f.weather[side]();
               dumpWeather();
               F.clockMin = 0;
               F.interp = 0.9f;
               F.forcedW = 5;
               F.frameCounter = 18;
               g_pre.randQ.set({7, 7, 7});
               f.weather[side]();
               dumpWeather();
               F.clockMin = 0;
               F.interp = 0.9f;
               F.forcedW = -1;
               float* km = reinterpret_cast<float*>(F.camMat);
               km[14] = 1000.0f;
               wr<float>(F.camera, 0x10, 1000.0f);
               F.frameCounter = 19;
               g_pre.randQ.set({7, 7, 7});
               f.weather[side]();
               dumpWeather();
           });
    script(c, {"burst=1", "flash=1", "ldur=10",
               "CAEWeatherAudioEntity::AddAudioEvent(WEATHERENT,141)",
               "CPad::StartShake(PAD,500,100,0)", "when=0"},
           {},
           "w91 weather lightning start/burst/end/bunyi",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               setTypes(side, 8, 16);
               F.clockMin = 30;
               F.interp = 0.5f;
               F.frameCounter = 100;
               F.timerMs = 10000;
               g_pre.camNoRainQ.set({0, 0, 0, 0});
               g_pre.playerNoRainQ.set({0, 0, 0, 0});
               g_pre.randQ.set({0});
               f.weather[side]();
               dumpWeather();
               F.frameCounter = 105;
               F.timerMs = 10100;
               g_pre.randQ.set({0x100, 1});
               f.weather[side]();
               dumpWeather();
               F.frameCounter = 110;
               F.timerMs = 10200;
               g_pre.randQ.set({0x100, 0});
               f.weather[side]();
               dumpWeather();
               F.frameCounter = 110;
               F.timerMs = 10300;
               g_pre.randQ.set({0});
               f.weather[side]();
               dumpWeather();
               F.timerMs = 20000;
               g_pre.randQ.set({0x1000});
               f.weather[side]();
               dumpWeather();
               setTypes(side, 8, 16);
               F.under = 0.5f;
               g_pre.randQ.set({0});
               f.weather[side]();
               dumpWeather();
           });
    script(c, {"heat=1.000000", "waterFog=0.000000"},
           {"AddAudioEvent"},
           "w91 weather heat-haze + water-fog berurutan",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               setTypes(side, 0, 0);
               F.clockHour = 12;
               F.clockMin = 30;
               F.interp = 0.5f;
               F.frameCounter = 1;
               wr<uint16_t>(F.currentColours, 0xA0, 50);
               g_pre.randQ.set({3, 3, 3, 3, 3, 3, 3, 3});
               g_pre.camNoRainQ.set({0, 0, 0, 0, 0, 0, 0, 0});
               g_pre.playerNoRainQ.set({0, 0, 0, 0, 0, 0, 0, 0});
               f.weather[side]();
               dumpWeather();
               F.clockMin = 31;
               wr<uint16_t>(F.currentColours, 0xA0, 96);
               f.weather[side]();
               dumpWeather();
               F.clockMin = 32;
               wr<uint16_t>(F.currentColours, 0xA0, 80);
               f.weather[side]();
               dumpWeather();
               F.playerPed[0x4B] = 1;
               F.clockMin = 33;
               wr<uint16_t>(F.currentColours, 0xA0, 0);
               f.weather[side]();
               dumpWeather();
               F.playerPed[0x4B] = 0;
               F.clockHour = 5;
               F.clockMin = 34;
               f.weather[side]();
               dumpWeather();
               F.clockHour = 20;
               F.clockMin = 35;
               f.weather[side]();
               dumpWeather();
               F.currArea = 1;
               F.clockMin = 36;
               f.weather[side]();
               dumpWeather();
               setTypes(side, 1, 1);
               F.clockMin = 37;
               f.weather[side]();
               dumpWeather();
           });
    script(c, {"rainbow=1.000000", "traffic=1.000000"},
           {"StartShake"},
           "w91 weather rainbow/glare/wind/jam/task",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               setTypes(side, 4, 1);
               F.clockHour = 10;
               F.clockMin = 15;
               F.interp = 0.25f;
               F.frameCounter = 8;
               F.timerMs = 123456;
               F.vectorToSun[3][2] = 0.5f;
               g_pre.randQ.set({16, 16, 16, 16, 16, 16});
               g_pre.taskQ.set({1, 1});
               g_pre.taskTypeQ.set({100});
               f.weather[side]();
               dumpWeather();
               F.snapshot = 1;
               F.clockHour = 20;
               F.clockMin = 30;
               F.frameCounter = 9;
               f.weather[side]();
               dumpWeather();
               F.clockHour = 21;
               F.clockMin = 0;
               f.weather[side]();
               dumpWeather();
               F.clockHour = 6;
               F.clockMin = 30;
               f.weather[side]();
               dumpWeather();
               setTypes(side, 19, 19);
               F.clockHour = 12;
               F.sand = 0.0f;
               F.rain = 0.9f;
               F.under = 0.5f;
               g_pre.taskQ.set({1, 1});
               g_pre.taskTypeQ.set({254});
               F.frameCounter = 16;
               f.weather[side]();
               dumpWeather();
               F.cutscene = 1;
               g_pre.taskQ.set({0});
               f.weather[side]();
               dumpWeather();
           });
}

DT_TEST(wave91, w91_timecycle,
        "_ZN10CTimeCycle19CalcColoursForPointE7CVectorP10CColourSet") {
    using namespace wave91;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_tc)) return;
    auto seedBox = [&](int side, int i, float mnx, float mxx,
                       int farClip, int lodMult, int index,
                       float perc, float range) {
        Fixture& F = g_fix[side]; (void)F;
        unsigned char* b = F.tcBoxes + i * 0x28;
        wr<float>(b, 0x00, mnx);
        wr<float>(b, 0x04, -100.0f);
        wr<float>(b, 0x08, -100.0f);
        wr<float>(b, 0x0C, mxx);
        wr<float>(b, 0x10, 100.0f);
        wr<float>(b, 0x14, 100.0f);
        wr<int16_t>(b, 0x18, (int16_t)farClip);
        b[0x1A] = (uint8_t)lodMult;
        wr<int32_t>(b, 0x1C, index);
        wr<float>(b, 0x20, perc);
        wr<float>(b, 0x24, range);
    };
    auto call = [&](int side, Vec3 pos) {
        f.tc[side](pos, g_fix[side].coloursOut);
        dumpTimeCycle();
    };
    script(c, {"CShadows::CalcPedShadowValues(",
               "CPostEffects::IsVisionFXActive()->0", "stored=4"},
           {"FindPlayerVehicle(-1,0)->VEHENT"},
           "w91 tc tanpa box + vehicle null", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.clockHour = 12; F.clockMin = 30;
               F.oldW = 1; F.newW = 2; F.interp = 0.25f;
               float* km = reinterpret_cast<float*>(F.camMat);
               km[14] = 10.0f;
               wr<float>(F.camera, 0x10, 10.0f);
               wr<float>(F.camera, 0x988, 0.0f);
               g_pre.vehicleQ.set({0, 0, 0, 0, 0, 0});
               g_pre.playerNoRainQ.set({0});
               g_pre.camNoRainQ.set({0});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
           });
    script(c, {"FindPlayerVehicle(-1,0)->VEHENT", "stored=5"},
           {},
           "w91 tc box lod/far/blend + vehicle cap",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.clockHour = 7; F.clockMin = 30;
               F.oldW = 0; F.newW = 1; F.interp = 0.5f;
               F.numBoxes = 3;
               seedBox(side, 0, -10.0f, 10.0f, 300, 64, 10, 0.8f,
                       50.0f);
               seedBox(side, 1, -50.0f, 50.0f, 200, 32, 3, 0.5f,
                       50.0f);
               seedBox(side, 2, -5.0f, 5.0f, 100, 16, 2, 0.5f,
                       50.0f);
               // Grup blend dilewati: skyTop/water 255 di
               // [blendTime=2][blendWeather=22], far/fog -1.
               int idx = 2 * 23 + 22;
               F.tcTab[6][idx] = 255;
               F.tcTab[31][idx] = 255;
               F.tcFar[idx] = -1;
               F.tcFog[idx] = -1;
               wr<int32_t>(F.vehEnt, 0x738, 4);
               F.rqCaps[4] = 1;
               wr<int32_t>(F.mobileSettings, 0x10, 3);
               g_pre.vehicleQ.set({1, 1, 1, 1, 1, 1, 1, 1, 1});
               g_pre.playerNoRainQ.set({1});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
               // Box di luar jangkauan + blend index < 8.
               seedBox(side, 0, 1000.0f, 1100.0f, 300, 64, 10,
                       0.8f, 10.0f);
               seedBox(side, 1, -50.0f, 50.0f, 0, 32, 3, 0.5f,
                       50.0f);
               seedBox(side, 2, -5.0f, 5.0f, 100, 16, 2, 0.5f,
                       50.0f);
               wr<int32_t>(F.vehEnt, 0x738, 3);
               F.rqCaps[4] = 0;
               wr<int32_t>(F.mobileSettings, 0x10, 0);
               g_pre.vehicleQ.set({1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                   1, 1});
               g_pre.camNoRainQ.set({1});
               g_pre.playerNoRainQ.set({0});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
           });
    script(c, {"stored=6", "extraInter=1.000000"},
           {},
           "w91 tc height/extra/under/tunnel", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.clockHour = 19; F.clockMin = 30;
               F.oldW = 2; F.newW = 3; F.interp = 0.5f;
               float* km = reinterpret_cast<float*>(F.camMat);
               km[14] = 120.0f;
               wr<float>(F.camera, 0x10, 120.0f);
               F.extraOn = 1;
               F.extraColour = 1;
               F.extraWeather = 21;
               F.extraInter = 0.5f;
               F.timeStep = 60.0f;
               F.under = 0.3f;
               F.inTunnel = 0.4f;
               g_pre.vehicleQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
               g_pre.playerNoRainQ.set({0});
               g_pre.camNoRainQ.set({0});
               call(side, Vec3{10.0f, 20.0f, 30.0f});
               F.extraOn = 0;
               F.extraInter = 0.25f;
               F.timeStep = 30.0f;
               F.under = 0.0f;
               F.inTunnel = 0.0f;
               g_pre.vehicleQ.set({0, 0, 0, 0, 0, 0, 0, 0});
               F.scriptsForceRain = 1;
               call(side, Vec3{10.0f, 20.0f, 30.0f});
               F.extraInter = 0.1f;
               F.timeStep = 60.0f;
               g_pre.vehicleQ.set({0, 0, 0, 0, 0, 0});
               call(side, Vec3{10.0f, 20.0f, 30.0f});
           });
    script(c, {"fogRed=65", "fogRed=0", "stored=0"},
           {},
           "w91 tc fog-reduction cap/turun + wrap",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.clockHour = 0; F.clockMin = 0;
               F.oldW = 0; F.newW = 0; F.interp = 0.0f;
               F.storedValue = 15;
               F.fogReduction = 64;
               wr<float>(F.camera, 0x988, -1.0f);
               g_pre.vehicleQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0, 0, 0, 0, 0, 0, 0, 0});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
               F.fogReduction = 100;
               call(side, Vec3{0.0f, 0.0f, 0.0f});
               wr<float>(F.camera, 0x988, 0.0f);
               F.scriptsForceRain = 1;
               F.fogReduction = 1;
               call(side, Vec3{0.0f, 0.0f, 0.0f});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
               F.scriptsForceRain = 0;
               F.cutscene = 1;
               F.fogReduction = 10;
               g_pre.playerNoRainQ.set({0});
               g_pre.camNoRainQ.set({0});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
           });
    script(c, {"CPostEffects::IsVisionFXActive()->1"},
           {},
           "w91 tc brightness/vision/lod luar/jam batas",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.oldW = 1; F.newW = 1; F.interp = 0.0f;
               float* km = reinterpret_cast<float*>(F.camMat);
               km[14] = 600.0f;
               wr<float>(F.camera, 0x10, 600.0f);
               wr<float>(F.camera, 0x988, -1.0f);
               F.lightsMult = 0.5f;
               wr<int32_t>(F.mobileSettings, 0x290, 30);
               g_pre.vehicleQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
               F.clockHour = 5; F.clockMin = 30;
               call(side, Vec3{4000.0f, 4000.0f, 0.0f});
               wr<int32_t>(F.mobileSettings, 0x290, 100);
               F.clockHour = 23; F.clockMin = 59;
               F.clockSec = 59;
               call(side, Vec3{3500.0f, 0.0f, 0.0f});
               F.nightVis = 1;
               F.infraVis = 1;
               g_pre.visionQ.set({1});
               F.clockHour = 12; F.clockMin = 0; F.clockSec = 0;
               call(side, Vec3{0.0f, 0.0f, 0.0f});
               F.nightVis = 1;
               F.infraVis = 0;
               g_pre.visionQ.set({1});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
               km[14] = 300.0f;
               wr<float>(F.camera, 0x10, 300.0f);
               g_pre.visionQ.set({0});
               call(side, Vec3{0.0f, 0.0f, 0.0f});
           });
}

DT_TEST(wave91, w91_frontend,
        "_ZN22CAEFrontendAudioEntity13AddAudioEventEiff") {
    using namespace wave91;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_front)) return;
    auto call = [&](int side, int event) {
        f.front[side](g_fix[side].feEnt, event, 1.5f, 1.25f);
        dumpFrontend();
    };
    script(c, {"CAESound::Initialise(STACK,0,25,FEENT",
               "CAESound::~CAESound(STACK)"},
           {"LoadSoundBank", "PlayTwinLoopSound"},
           "w91 front pair/centre/unhandled/bank hilang",
           [&](int side) {
               g_pre.bankQ.set({1, 1, 1, 1, 1, 1, 1, 0});
               const int events[] = {0, 1, 2, 3, 4, 5, 11, 21,
                                     102, -1, 0};
               for (int e : events) call(side, e);
           });
    script(c, {"ResolveProbability(0.500000)->0",
               "ResolveProbability(0.500000)->1",
               "LoadSoundBank(AUDIOHW,28,42)",
               "GetRandomNumberInRange(0,2)->2"},
           {},
           "w91 front frame-gate/respray/bullet",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.frameCounter = 100;
               F.timerMs = 5000;
               g_pre.bankQ.set({1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                1, 1});
               call(side, 6);
               call(side, 6);
               F.frameCounter = 105;
               call(side, 7);
               F.frameCounter = 110;
               call(side, 12);
               F.frameCounter = 115;
               call(side, 14);
               g_pre.probQ.set({0});
               call(side, 16);
               g_pre.probQ.set({1});
               F.timerMs = 6000;
               call(side, 16);
               wr<int16_t>(F.feEnt, 0x94, 11);
               wr<int16_t>(F.feEnt, 0x96, 31);
               F.frameCounter = 120;
               g_pre.bankSlotQ.set({0});
               call(side, 27);
               F.frameCounter = 125;
               g_pre.rangeQ.set({2});
               call(side, 28);
               wr<int16_t>(F.feEnt, 0x94, 11);
               F.frameCounter = 130;
               g_pre.bankSlotQ.set({1});
               call(side, 29);
               F.frameCounter = 131;
               call(side, 30);
           });
    script(c, {"PlayTwinLoopSound(FEENT+0xb8",
               "PlayTwinLoopSound(FEENT+0x180",
               "StopSoundAndForget(FEENT+0xb8)", "wakeTrig=1"},
           {},
           "w91 front wakeup/timer/twin-loop", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.timerMs = 7000;
               g_pre.bankQ.set({1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                1, 1, 1, 1});
               g_pre.requestQ.set({1});
               call(side, 31);
               call(side, 31);
               g_pre.areSoundsQ.set({0});
               call(side, 33);
               g_pre.areSoundsQ.set({1});
               F.timerMs = 7100;
               call(side, 33);
               call(side, 34);
               wr<uint16_t>(F.feEnt, 0x158, 1);
               call(side, 34);
               call(side, 35);
               wr<uint16_t>(F.feEnt, 0x158, 0);
               F.userPause = 1;
               call(side, 34);
               wr<uint16_t>(F.feEnt, 0x220, 1);
               call(side, 35);
               F.userPause = 0;
               call(side, 37);
               call(side, 38);
               call(side, 41);
               call(side, 42);
               call(side, 44);
               call(side, 45);
               call(side, 46);
               F.feEnt[0x90] = 0;
               wr<void*>(F.feEnt, 0xB0, nullptr);
               g_pre.requestQ.set({0});
               call(side, 31);
           });
    script(c, {"CancelSoundsOfThisEventPlayingForThisEntity"
               "(SOUNDMGR,47,FEENT)",
               "CancelSoundsOfThisEventPlayingForThisEntity"
               "(SOUNDMGR,50,FEENT)",
               "IsSoundLoaded(AUDIOHW,82,4,2)->1"},
           {},
           "w91 front cancel/loading/gate event",
           [&](int side) {
               g_pre.bankQ.set({1, 1, 1, 1, 1});
               g_pre.areSoundsQ.set({0, 0, 0, 0});
               call(side, 47);
               call(side, 48);
               call(side, 49);
               g_pre.soundLoadedQ.set({1, 1});
               call(side, 50);
               call(side, 51);
               call(side, 101);
               g_pre.soundLoadedQ.set({0});
               call(side, 50);
               g_pre.soundLoadedQ.set({1, 0});
               call(side, 50);
               g_pre.soundLoadedQ.set({1, 1});
               g_pre.areSoundsQ.set({1});
               call(side, 50);
               g_pre.areSoundsQ.set({1});
               call(side, 47);
           });
}

DT_TEST(wave91, w91_stats, "_ZN6CStats17ConstructStatLineEih") {
    using namespace wave91;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_stats)) return;
    auto call = [&](int side, int line, int category) {
        int32_t ret = f.stats[side](line, (uint8_t)category);
        dumpStats(ret);
    };
    script(c, {"gxt=\"STAT021\"", "ret=0"},
           {"GermanGame()->1"},
           "w91 stats player/money", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.timerMs = 3661000;
               const int lines[] = {0, 1, 10, 11, 12, 13, 999};
               for (int line : lines) call(side, line, 0);
               call(side, 0, 1);
               call(side, 14, 1);
               call(side, 999, 1);
               call(side, 0, 7);
           });
    script(c, {"WS_PRO", "WS_STD", "WS_POOR"},
           {},
           "w91 stats weapon skill/ped null", [&](int side) {
               g_pre.skillQ.set({2, 1, 0, 2, 1, 0, 2, 1, 0, 2,
                                 1});
               call(side, 0, 2);
               call(side, 1, 2);
               call(side, 2, 2);
               call(side, 3, 2);
               call(side, 13, 2);
               call(side, 14, 2);
               call(side, 999, 2);
               g_pre.playerQ.set({0});
               call(side, 0, 2);
               g_pre.playerQ.set({0, 0});
               call(side, 1, 2);
           });
    script(c, {"ST_GNG3", "STATION3", "ret=51"},
           {},
           "w91 stats criminal/gang/achievement/misc",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.timerMs = 3661000;
               call(side, 11, 3);
               call(side, 12, 3);
               call(side, 999, 3);
               call(side, 0, 4);
               call(side, 1, 4);
               call(side, 4, 4);
               call(side, 11, 4);
               call(side, 12, 4);
               call(side, 999, 4);
               g_pre.metricQ.set({1});
               call(side, 6, 5);
               g_pre.metricQ.set({0});
               call(side, 6, 5);
               call(side, 0, 5);
               call(side, 16, 5);
               call(side, 21, 5);
               call(side, 22, 5);
               call(side, 23, 5);
               g_pre.metricQ.set({1});
               call(side, 39, 5);
               g_pre.metricQ.set({0});
               call(side, 39, 5);
               call(side, 47, 5);
               call(side, 48, 5);
               call(side, 49, 5);
               call(side, 50, 5);
               call(side, 999, 5);
               call(side, 0, 6);
               call(side, 999, 6);
               call(side, 0, 7);
               call(side, 1, 7);
               call(side, 6, 7);
               call(side, 7, 7);
               call(side, 8, 7);
               call(side, 9, 7);
               call(side, 999, 7);
           });
    script(c, {"GermanGame()->1"},
           {},
           "w91 stats german/nol/radio nol", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.timerMs = 3661000;
               g_pre.germanQ.set(std::vector<long long>(300, 1));
               call(side, 999, 6);
               for (int i = 0; i < 82; ++i) F.statFloat[i] = 0.0f;
               for (int i = 0; i < 223; ++i) F.statInt[i] = 0;
               call(side, 999, 0);
               call(side, 0, 1);
               call(side, 999, 1);
               for (int i = 0; i < 14; ++i) F.listen[i] = 0;
               F.statFloat[0] = 25.0f;
               F.statFloat[1] = 50.0f;
               call(side, 6, 7);
               call(side, 999, 7);
               call(side, 0, 200);
           });
}
