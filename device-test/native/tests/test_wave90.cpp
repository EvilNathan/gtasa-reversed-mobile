// Differential A/B wave 90: upgrade parsial gelombang 60 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 21948 byte: FxEmitterBP_c::RenderHeatHaze,
// _rwOpenGLImageSetRaster, CCarGenerator::
// DoInternalProcessing, CAEWeatherAudioEntity::
// UpdateParameters, NVHHDDSLoad, CAEGlobalWeaponAudioEntity::
// ServiceAmbientGunFire, CExplosion::AddExplosion,
// CWeaponEffects::Render).
// HEAD 46c9341 (wave89), verified 12.636/18.265.
// Ukuran: 2284+2432+2500+2564+2660+2708+3292+3508 = 21948.
//
// Asal parsial: kandidat wave89 (FxEmitterBP_c::
// RenderHeatHaze 2284) + pembanding termurah dinilai ulang
// dari ledger sesudah wave89. Yang setara/lebih kecil di
// antara anggotanya ditolak satu-satu: CTimeCycle::
// Initialise 2236 (loader Init_overlay), INT123_do_layer1
// 2280 + III_get_scale_factors_1 2372 (mpg123), CFileLoader::
// Load2dEffect 2292, png_image_write_main 2332,
// CWaterLevel::RenderWater 2344, CCam 2392/2596/2736,
// CEventDamage::ComputeDamageAnim 2408 + CEventHandler
// 2504/2732 (Events), CPad::Update 2420 (keluarga
// CPad::UpdatePads + statik fungsi tanpa GOT/seeder +
// sink input/menu/script hidup yang sangat banyak),
// CProjectileInfo 2520/3288, Interior_c 2668/2904,
// CAEVehicleAudioEntity 2756 (mahal), CPostEffects
// 2768/2824/3072, CFire 2780, CStreaming 2800, CCarCtrl
// 2912/2928/2964/2972/3336, CWorld 2920, alcOpenDevice
// 2980 + alc_initconfig 3144 + MixSource 3580 (OpenAL),
// CEntity 3008/3236, CClouds 3080, CWeapon 3084,
// CAESoundManager::Service 3092 (helper CAESound
// UpdatePlayTime/UpdateParameters/CalculateVolume/
// GetRelativePosition inlined di orig tetapi out-of-line
// di rev: perekam queue akan mengganti logika inline yang
// justru bagian badan, bukan sink jujur),
// nvGetSystemCapabilities 3100 (baca /sys+/proc+GL
// perangkat asli), InteriorGroup_c 3204, cHandlingDataMgr::
// LoadHandlingData 3424 + CTempColModels::Initialise 3956
// (Init_overlay), CAERadioTrackManager 3504, read_markers
// 3528 (jpeg), _rxChaseDependencies 3604 (p2core). Alasan
// parsial kedelapan simbol terpilih sama polanya: fx/
// raster/streaming+vehicle/audio-bank/file-DDS/ambient-
// state/gaExplosion/crosshair hidup. Semua alasan itu
// gugur dengan perekam GOT pola wave37-89: sink wajib
// diganti perekam preset/queue/model lewat slot GOT di
// kedua DSO (kandidat nama mangled ledger + awalan "rev_"
// untuk sisi rev; ctor/dtor C1/C2 dan varian nama global
// plain/mangled dicoba dua-duanya sebagai kandidat nama
// yang sama; semua slot yang ditemukan dipatch) dan global
// data dialihkan lewat slot GOT-nya ke storage fabrikasi
// per sisi. Setup per case hanya mematch sink/global mask
// case itu, jadi slot yang hilang hanya menggagalkan case
// terkait. Klaim tetap hanya simbol yang dipanggil literal
// pada cabang pembentuk badannya.
//
// Panggilan internal murni/tak-diklaim TIDAK dipatch:
// CCarGenerator::CheckForBlockage di seberang
// DoInternalProcessing (jalan asli kedua sisi, teramati
// lewat FindObjectsKindaColliding perekam + modelInfo/
// colModel fabrikasi) dan CAEGlobalWeaponAudioEntity::
// PickAmbientGunFire di seberang ServiceAmbientGunFire
// (jalan asli, teramati lewat GetRandomNumberInRange
// perekam queue + ReportWeaponEvent/delay tembakan).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// ProcessRenderInfo menulis RenderInfo_t preset per varian
// queue; FxRwMatrixCreate mengembalikan slot arena matrix
// berurutan, GetCompositeMatrix menulis matrix preset,
// RwV3dNormalize/RwV3dTransformPoints dan
// CAEAudioUtility::GetPiecewiseLinear (membaca tabel titik
// yang diteruskan badan) serta CVector::Normalise adalah
// model persis (termasuk quirk vektor nol x=1 pada
// Normalise); RwRasterLock mengembalikan queue;
// FindObjectsKindaColliding menulis count+entity preset,
// ProcessVerticalLine menulis colPoint pos/lighting preset,
// operator new kendaraan mengembalikan slot pool fabrikasi
// dan ctor kendaraan menanam vtable fabrikasi (slot 5
// SetIsStatic perekam) + mat/model/rwObject/flags preset,
// FindNodeClosestToCoors mengembalikan CNodeAddress preset,
// AddPed mengembalikan ped fabrikasi/null queue;
// ProcessLineOfSight menulis colPoint pos preset + entity
// fabrikasi pada hit dan tidak membersihkan entity pada
// miss; CAESound::Initialise menanam sentinel
// audioEvent/environment/rollOff/frequency pada scratch
// agar store sesudahnya teramati di RequestNewSound, yang
// mengembalikan sound fabrikasi pilihan queue;
// NvFRead menyalin byte stream DDS fabrikasi,
// NVHHDDSAlloc mengembalikan image fabrikasi ter-nol,
// NVHHDDSAllocData adalah model persis perhitungan
// mipSize/mipData ke arena data fabrikasi (atau gagal
// preset), operator new[] mengembalikan arena flip;
// FindGroundZFor3DCoord menulis found preset +
// mengembalikan z preset, GetWaterLevelNoWaves menulis
// level preset, CreateFxSystem mengembalikan fx fabrikasi/
// null queue, GetPad mengembalikan pad fabrikasi,
// FindPlayerPed mengembalikan ped fabrikasi/null queue;
// CalcScreenCoors menulis screen/w/h model dari titiknya
// (gagal pada titik preset), GetWeaponInfo mengembalikan
// info fabrikasi, FindNearestTargetEntityWithScreenCoors
// mengembalikan entity fabrikasi/null queue, perekam lain
// hanya mencatat/mengembalikan queue preset. Libc
// log10f/powf/sqrtf/sinf/cosf/atan2/fma yang sama di kedua
// sisi jalan apa adanya; rand() DIGANTI perekam queue
// lewat slot GOT "rand" kedua DSO agar urutan/nilai acak
// persis sama. NVLogDebug/Warn/Error adalah pointer
// fungsi global: slot GOT-nya dialihkan ke storage pointer
// fabrikasi yang menunjuk perekam variadic (tag+format
// dicatat, argumen variadic tidak diformat).
// Statik tanpa GOT dibuktikan lewat urutan skrip per sisi
// (pola wave88): tabel angin + sbWindOffset/sfOldFreqLeft/
// residue/lastEntity UpdateParameters, State/GunShots/
// Weapon/Delay/LastTime ServiceAmbientGunFire, dan
// increment/increFlag/pEntityTargetted/TimeEntityFound
// CWeaponEffects::Render berevolusi dari state awal yang
// sama karena kedua sisi menerima urutan skrip yang sama
// dalam case fork-nya; gaExplosion AddExplosion
// dibuktikan lewat seeder/probe asli tak-diklaim
// CExplosion::Initialise + GetExplosionType/Position/
// ActiveCounter/DoesExplosionMakeSound (di-pair hanya di
// setup, tidak masuk DT_TEST). Tidak ada fx/raster/
// streaming/vehicle/bank/file/state/ledakan/crosshair
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (emitter particleList +0x40/texture
// +0x18..+0x30, partikel stride 0x48 pos +0x18/vel +0x24/
// sys +0x30/multSize +0x3C/randR +0x3E/zRot +0x42/
// localToSystem +0x43/currRot +0x44, sistem currTime
// +0x6C/bp +0x10, bp length +0x14, kamera frame +0x08/
// matrix frame+0x20; image width +0x04/depth +0x0C/stride
// +0x10/pixels +0x18/palette +0x20, raster pixels +0x08/
// palette +0x10/width +0x18/stride +0x24/cFormat +0x2E/
// privateFlags +0x40; generator 0x20 di dalam array
// fabrikasi indeks 2, modelInfo colModel +0x30/plateMat
// +0x50/vehicleType +0x6C/inList +0x7D, streamingInfo
// stride 0x14 status +0x10, kendaraan pool stride 0xC68
// mat +0x18/model +0x32/info +0x5A/flags +0x568/colour
// +0x574/alarm +0x59C/extendedRange +0x618/doorLock
// +0x684, paths pNodes +0x1008/pAdjacentNodes +0x1488,
// node adjIndex +0x18/flags +0x20; sound event +0x18/
// volume +0x20/frequency +0x28/pos +0x30/environment
// +0x62, kamera mat +0x18/transform +0x08, ped vehicle
// +0x708/flag +0x585, entity type +0x5A/vel +0x68;
// global entity gunPhysical +0xB8, physical pos +0x08/
// type +0x5A; image DDS 0x7B0 mipData +0x30/mipSize
// +0x330; slot ledakan teramati lewat probe + audio pos
// fuelSpeed, owner model +0x32/type +0x5A/field +0x720,
// exploding rwObject +0x20, player stride 0x1D8 field
// +0x17C/+0x184; crosshair stride 0x2C render +0x00/timer
// +0x04/pos +0x08/rgba +0x14/scale +0x18/rotate +0x1C/
// radius +0x20/locked +0x24/type +0x28, kamera wide
// +0x43/activeCam +0x5F/cams +0x178 stride 0x228 mode
// +0x0E, ped weapon slot +0x8DC/weapons +0x730 stride
// 0x20). Perilaku di seberang sink (render/raster/
// streaming/ctor kendaraan/bank/file/fx/fire/crosshair
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op tidak lulus diam-diam.
// Cabang yang sengaja tidak dibandingkan: RenderHeatHaze
// partikel localToSystem dengan matrix komposit yang
// membuat cross dir nol persis, DoInternalProcessing
// groundPath tipe kendaraan di luar 3/4/5 (vehicle null
// dideref), UpdateParameters kamera+player sama-sama
// tanpa mat dengan heading NaN, NVHHDDSLoad dimensi
// negatif/nol yang membuat AllocData asli menulis di luar
// arena, ServiceAmbientGunFire state di luar 0..5 (tidak
// terjangkau dari state awal lewat urutan sah),
// AddExplosion slot penuh sesudah 16 ledakan aktif
// dibandingkan hanya return+probe (fuel dir/offset slot
// lama tidak teramati langsung selain fuelSpeed lewat
// audio pos), CWeaponEffects::Render mode 49 dengan
// chosen null (dideref unchecked sebelum cek null).
//
// Ditolak: seluruh daftar hindari wave39-89 tetap (CCheat,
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
// gate/skeleton kecil yang sudah ditolak wave61-89 di
// header file-file itu). Pembanding termurah dinilai ulang
// dari ledger sesudah wave89: cluster ini 8/21948 adalah 8
// simbol jujur terkecil berikutnya; penolakan setara/lebih
// kecil dirinci di paragraf asal parsial di atas.
// Berikutnya sesudah cluster ini untuk dinilai
// kejujurannya: FxEmitterBP_c::Render 3700, CWeather::
// Update 4100 (helper inlined + statik, hati-hati),
// CTimeCycle::CalcColoursForPoint 4940,
// CAEFrontendAudioEntity::AddAudioEvent 5144, lalu sisa
// >5200 di luar keluarga hindari dinilai ulang dari ledger.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.530 baris / 1.506 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.522 baris / 1.498 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w90_heat_haze    FxEmitterBP_c::RenderHeatHaze
//                    0x4383EC
//   w90_img_raster   _rwOpenGLImageSetRaster 0x23D72C
//   w90_cargen       CCarGenerator::DoInternalProcessing
//                    0x68F560
//   w90_weather_upd  CAEWeatherAudioEntity::
//                    UpdateParameters 0x499C20
//   w90_dds_load     NVHHDDSLoad 0x32B308
//   w90_ambient_gun  CAEGlobalWeaponAudioEntity::
//                    ServiceAmbientGunFire 0x472904
//   w90_explosion    CExplosion::AddExplosion 0x6FCFAC
//   w90_weapon_fx    CWeaponEffects::Render 0x708DF0
//
// Cakupan cabang:
// - HeatHaze: list kosong, kamera, dir-vel+rotasi,
//   flat+anim ganti raster, localToSystem+dirVec+rotasi
//   negatif, anim id asing + tekstur null.
// - ImgRaster: pixels null, image kekecilan, depth gate
//   nonpal/PAL8, lock gagal, 8888, 888, PAL expand
//   depth32, PAL palette+indeks depth8/4, error depth,
//   error format, privateFlags tanpa lock.
// - Cargen: gate populasi siang/malam/ignore, blockage,
//   model belum load, random inList/terlalu lebar, spawn
//   automobile+bike+boat+heli+plane, kereta misi + node
//   gagal, special588 ped, 588 pasangan belum load,
//   vertical-line gagal.
// - WeatherUpd: playPosition/event gate, thunder tiga
//   cabang ramp, wind indoor fade/stop + outdoor slew +
//   toggle offset, city indoor + LOS miss/hit/residue.
// - DdsLoad: open gagal, magic salah, cubemap/volume,
//   DXT1/3/5 + flip, fourcc asing, 32bpp swapRB, 8bpp,
//   16bpp, format tak didukung, mip kebanyakan, alloc
//   gagal, cubemap lengkap.
// - AmbientGun: waterfall start/stop, foghorn dua posisi,
//   gunfire pick + tembakan + repick/stop, gate frame/
//   region/fog/bank/pointer terisi, delay + jarak dekat.
// - Explosion: grenade/small/rocket-weak/car/boat/mine/
//   molotov air+api/tiny/default, slot penuh, owner
//   player, coop shake, damage mati.
// - WeaponFx: widescreen, tanpa ped, flight calc gagal +
//   lock-on, ped on-screen + increment, off-screen coop,
//   mode49 target + tanpa ammo/entity.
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

namespace wave90 {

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

struct Fixture {
    // HeatHaze.
    alignas(16) unsigned char fxBp[0x78];
    alignas(16) unsigned char particles[3][0x48];
    alignas(16) unsigned char fxSys[0x148];
    alignas(16) unsigned char fxSysBp[0x38];
    alignas(16) unsigned char fxTex[4][0x10];
    alignas(16) unsigned char fxRaster[4][0x48];
    alignas(16) unsigned char fxCam[0x40];
    alignas(16) unsigned char fxCamFrame[0x80];
    alignas(16) unsigned char fxMan[0x120];
    alignas(16) unsigned char matrixArena[0x40 * 8];
    float sinTable[512];
    // ImageSetRaster.
    alignas(16) unsigned char image[0x28];
    alignas(16) unsigned char raster[0x48];
    alignas(16) unsigned char imgPixels[4096];
    alignas(16) unsigned char rasPixels[4096];
    alignas(16) unsigned char imgPalette[1024];
    alignas(16) unsigned char rasPalette[1024];
    // CarGenerator.
    alignas(16) unsigned char genArray[0x20 * 6];
    void* modelInfoPtrs[1024];
    alignas(16) unsigned char modelInfo[0xA0];
    alignas(16) unsigned char modelInfo2[0xA0];
    alignas(16) unsigned char colModel[0x40];
    alignas(16) unsigned char colModel2[0x40];
    alignas(16) unsigned char streamingInfo[0x14 * 1024];
    alignas(16) unsigned char loadedCars[0x40];
    alignas(16) unsigned char poolObj[0x20];
    void* poolPtr;
    alignas(16) unsigned char vehStorage[0xC68 * 3];
    uint8_t vehFlags[16];
    alignas(16) unsigned char vehMat[0x40];
    void* vehVtable[64];
    alignas(16) unsigned char paths[0x4CA8];
    alignas(16) unsigned char pathNodes[0x28 * 4];
    alignas(16) unsigned char adjNodes[4 * 4];
    alignas(16) unsigned char scriptsBrains[0x578];
    alignas(16) unsigned char plateHandler[0x40];
    alignas(16) unsigned char spawnPed[0x100];
    uint8_t clockHour;
    int32_t numParked;
    uint32_t timerMs;
    // Weather update + ambient gunfire bersama.
    alignas(16) unsigned char weatherEnt[0x98];
    alignas(16) unsigned char sound[0xC8];
    int8_t volumes[256];
    int8_t* volumesPtr;
    alignas(16) unsigned char camera[0xC00];
    alignas(16) unsigned char camMat[0x40];
    alignas(16) unsigned char playerPed[0x900];
    alignas(16) unsigned char hitEnt[0x800];
    alignas(16) unsigned char hitMat[0x40];
    alignas(16) unsigned char vehicleEnt[0x800];
    float windClipped;
    int32_t lightningDuration;
    int32_t currArea;
    alignas(16) unsigned char globalEnt[0xC8];
    alignas(16) unsigned char gunPhysical[0x100];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char audioEngine[0x40];
    alignas(16) unsigned char fogSound[0xC8];
    alignas(16) unsigned char fallSound[3][0xC8];
    void* fogPtr;
    void* fallPtr[3];
    int16_t weatherRegion;
    float foggynessSf;
    uint32_t frameCounter;
    // DDS.
    alignas(16) unsigned char ddsImage[0x7B0];
    alignas(16) unsigned char ddsData[16384];
    alignas(16) unsigned char ddsFile[0x40];
    alignas(16) unsigned char flipArena[8192];
    void* logDebugPtr;
    void* logWarnPtr;
    void* logErrorPtr;
    // Explosion.
    alignas(16) unsigned char players[0x1D8 * 2];
    uint8_t playerInFocus;
    alignas(16) unsigned char ownerEnt[0x800];
    alignas(16) unsigned char explodingEnt[0x800];
    alignas(16) unsigned char explMat[0x40];
    alignas(16) unsigned char rwObj[0x40];
    alignas(16) unsigned char rwFrame[0x80];
    alignas(16) unsigned char modelSub[0x80];
    alignas(16) unsigned char explosionAudio[0x98];
    alignas(16) unsigned char interesting[0x40];
    alignas(16) unsigned char fireMgr[0x40];
    alignas(16) unsigned char shadowTex[0x10];
    void* shadowTexPtr;
    alignas(16) unsigned char padObj[0x40];
    alignas(16) unsigned char fxSystem[0x40];
    // WeaponEffects.
    alignas(16) unsigned char crossHair[0x58];
    alignas(16) unsigned char crossTex[0x10];
    alignas(16) unsigned char crossRaster[0x48];
    alignas(16) unsigned char flightTex[2][0x10];
    alignas(16) unsigned char flightRaster[2][0x48];
    void* crossTexPtr;
    void* flightTexPtr[2];
    alignas(16) unsigned char rsGlobal[0x20];
    alignas(16) unsigned char weaponInfo[0x40];
    alignas(16) unsigned char targetEnt[0x100];
    alignas(16) unsigned char targetMat[0x40];
    alignas(16) unsigned char other[0x100];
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
        {F.matrixArena, sizeof F.matrixArena, "MATRIXARENA"},
        {reinterpret_cast<const unsigned char*>(F.sinTable),
         sizeof F.sinTable, "SINTABLE"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.imgPixels, sizeof F.imgPixels, "IMGPIXELS"},
        {F.rasPixels, sizeof F.rasPixels, "RASPIXELS"},
        {F.imgPalette, sizeof F.imgPalette, "IMGPALETTE"},
        {F.rasPalette, sizeof F.rasPalette, "RASPALETTE"},
        {F.genArray, sizeof F.genArray, "GENARRAY"},
        {reinterpret_cast<const unsigned char*>(F.modelInfoPtrs),
         sizeof F.modelInfoPtrs, "MODELPTRS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.modelInfo2, sizeof F.modelInfo2, "MODELINFO2"},
        {F.colModel, sizeof F.colModel, "COLMODEL"},
        {F.colModel2, sizeof F.colModel2, "COLMODEL2"},
        {F.streamingInfo, sizeof F.streamingInfo, "STREAMINFO"},
        {F.loadedCars, sizeof F.loadedCars, "LOADEDCARS"},
        {F.poolObj, sizeof F.poolObj, "POOL"},
        {F.vehStorage, sizeof F.vehStorage, "VEHSTORAGE"},
        {F.vehFlags, sizeof F.vehFlags, "VEHFLAGS"},
        {F.vehMat, sizeof F.vehMat, "VEHMAT"},
        {reinterpret_cast<const unsigned char*>(F.vehVtable),
         sizeof F.vehVtable, "VEHVTABLE"},
        {F.paths, sizeof F.paths, "PATHS"},
        {F.pathNodes, sizeof F.pathNodes, "PATHNODES"},
        {F.adjNodes, sizeof F.adjNodes, "ADJNODES"},
        {F.scriptsBrains, sizeof F.scriptsBrains, "BRAINS"},
        {F.plateHandler, sizeof F.plateHandler, "PLATEHANDLER"},
        {F.spawnPed, sizeof F.spawnPed, "SPAWNPED"},
        {F.weatherEnt, sizeof F.weatherEnt, "WEATHERENT"},
        {F.sound, sizeof F.sound, "SOUND"},
        {reinterpret_cast<const unsigned char*>(F.volumes),
         sizeof F.volumes, "VOLUMES"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.camMat, sizeof F.camMat, "CAMMAT"},
        {F.playerPed, sizeof F.playerPed, "PLAYERPED"},
        {F.hitEnt, sizeof F.hitEnt, "HIT"},
        {F.hitMat, sizeof F.hitMat, "HITMAT"},
        {F.vehicleEnt, sizeof F.vehicleEnt, "VEHICLEENT"},
        {F.globalEnt, sizeof F.globalEnt, "GLOBALENT"},
        {F.gunPhysical, sizeof F.gunPhysical, "GUNPHYS"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENGINE"},
        {F.fogSound, sizeof F.fogSound, "FOGSOUND"},
        {F.fallSound[0], sizeof F.fallSound, "FALLSOUND"},
        {F.ddsImage, sizeof F.ddsImage, "DDSIMAGE"},
        {F.ddsData, sizeof F.ddsData, "DDSDATA"},
        {F.ddsFile, sizeof F.ddsFile, "DDSFILE"},
        {F.flipArena, sizeof F.flipArena, "FLIPARENA"},
        {F.players, sizeof F.players, "PLAYERS"},
        {F.ownerEnt, sizeof F.ownerEnt, "OWNER"},
        {F.explodingEnt, sizeof F.explodingEnt, "EXPLODING"},
        {F.explMat, sizeof F.explMat, "EXPLMAT"},
        {F.rwObj, sizeof F.rwObj, "RWOBJ"},
        {F.rwFrame, sizeof F.rwFrame, "RWFRAME"},
        {F.modelSub, sizeof F.modelSub, "MODELSUB"},
        {F.explosionAudio, sizeof F.explosionAudio, "EXPLAUDIO"},
        {F.interesting, sizeof F.interesting, "INTERESTING"},
        {F.fireMgr, sizeof F.fireMgr, "FIREMGR"},
        {F.shadowTex, sizeof F.shadowTex, "SHADOWTEX"},
        {F.padObj, sizeof F.padObj, "PAD"},
        {F.fxSystem, sizeof F.fxSystem, "FXSYSTEM"},
        {F.crossHair, sizeof F.crossHair, "CROSSHAIR"},
        {F.crossTex, sizeof F.crossTex, "CROSSTEX"},
        {F.crossRaster, sizeof F.crossRaster, "CROSSRASTER"},
        {F.flightTex[0], sizeof F.flightTex, "FLIGHTTEX"},
        {F.flightRaster[0], sizeof F.flightRaster, "FLIGHTRASTER"},
        {F.rsGlobal, sizeof F.rsGlobal, "RSGLOBAL"},
        {F.weaponInfo, sizeof F.weaponInfo, "WEAPONINFO"},
        {F.targetEnt, sizeof F.targetEnt, "TARGET"},
        {F.targetMat, sizeof F.targetMat, "TARGETMAT"},
        {F.other, sizeof F.other, "OTHER"},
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
    Q randQ, infoQ, lockQ, collideQ, pickQ, boatQ, vertQ,
        plateQ, distQ, nodeQ, addPedQ, probQ, losQ, playerQ,
        bankQ, requestQ, rangeQ, openQ, allocDataQ, groundQ,
        waterQ, fxQ, coopQ, calcQ, radiusQ, skillQ, nearestQ;
    std::vector<unsigned char> streamBytes;
    size_t streamPos = 0;
    size_t matrixOff = 0;
    size_t flipOff = 0;
    Vec3 colPos{5.0f, 0.0f, 0.0f};
    uint8_t colLighting = 0x21;
    Vec3 playerCoors{0.0f, 0.0f, 0.0f};
    float groundZ = 2.0f;
    float waterLevel = 9.0f;
    Vec3 screen{400.0f, 300.0f, 10.0f};
    float screenW = 40.0f;
    float screenH = 20.0f;
    int ctorMat = 1; // 0 null, 1 vehMat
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
    wr<float>(info, 0x0C, 2.0f);  // size.x
    wr<float>(info, 0x10, 3.0f);  // size.y
    wr<float>(info, 0x14, 0.5f);  // sizeBias.x
    wr<float>(info, 0x18, -0.5f); // sizeBias.y
    wr<float>(info, 0x1C, 0.25f); // spriteRect.x
    wr<float>(info, 0x20, 0.5f);  // spriteRect.y
    wr<float>(info, 0x24, 0.75f); // spriteRect.z
    wr<float>(info, 0x28, 1.0f);  // spriteRect.w
    if (variant == 1) {           // hasDir + useVel
        wr<uint8_t>(info, 0x79, 1);
        wr<uint8_t>(info, 0x7A, 1);
    } else if (variant == 2) { // hasDir + dirVec
        wr<uint8_t>(info, 0x79, 1);
        wr<float>(info, 0x7C, 0.0f);
        wr<float>(info, 0x80, 1.0f);
        wr<float>(info, 0x84, 0.0f);
    } else if (variant == 3) { // isFlat + flatMat
        wr<uint8_t>(info, 0x78, 1);
        float* fm = reinterpret_cast<float*>(
            static_cast<char*>(info) + 0x38);
        fm[0] = 0.0f; fm[1] = 1.0f; fm[2] = 0.0f;
        fm[4] = -1.0f; fm[5] = 0.0f; fm[6] = 0.0f;
        fm[8] = 0.0f; fm[9] = 0.0f; fm[10] = 1.0f;
        fm[12] = 7.0f; fm[13] = 8.0f; fm[14] = 9.0f;
    } else if (variant >= 4) { // hasAnimTextures
        wr<uint8_t>(info, 0x34, 1);
        int8_t id = variant == 4 ? 2 : variant == 5 ? 3
                    : variant == 6 ? 9 : 4;
        wr<int8_t>(info, 0x35, id);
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
uint8_t* rec_RasterLock(void* raster, uint8_t level,
                        int32_t mode) {
    std::string mark;
    long long v = nextQ(g_pre.lockQ, 1, mark);
    Fixture& F = g_fix[g_side];
    void* ret = v ? static_cast<void*>(F.rasPixels) : nullptr;
    out("RwRasterLock(" + tagPtr(raster) + "," + num(level) +
        "," + num(mode) + ")->" + tagPtr(ret) + mark);
    return static_cast<uint8_t*>(ret);
}
int32_t rec_RasterUnlock(void* raster) {
    out("RwRasterUnlock(" + tagPtr(raster) + ")");
    return 1;
}
int32_t rec_RasterUnlockPalette(void* raster) {
    out("RwRasterUnlockPalette(" + tagPtr(raster) + ")");
    return 1;
}
int32_t rec_RwError(int32_t code, ...) {
    out("_rwerror(" + num(code) + ")");
    return code;
}
void rec_RwErrorSet(void* error) {
    out("RwErrorSet(plugin=" + num(rd<int32_t>(error, 0)) +
        ",code=" + num(rd<int32_t>(error, 4)) + ")");
}
// CarGenerator sink.
void rec_FindObjects(const Vec3& pos, float radius, uint8_t dist2d,
                     int16_t* count, int16_t maxCount,
                     void** entities, uint8_t buildings,
                     uint8_t vehicles, uint8_t peds,
                     uint8_t objects, uint8_t dummies) {
    std::string mark;
    long long n = nextQ(g_pre.collideQ, 0, mark);
    Fixture& F = g_fix[g_side];
    *count = (int16_t)n;
    if (n >= 1) entities[0] = F.hitEnt;
    if (n >= 2) entities[1] = F.vehicleEnt;
    out("CWorld::FindObjectsKindaColliding(" + vnum3(pos) + "," +
        fnum(radius) + "," + num(dist2d) + "," + num(maxCount) +
        "," + num(buildings) + num(vehicles) + num(peds) +
        num(objects) + num(dummies) + ")->count=" + num(n) + mark);
}
void rec_RequestModel(int32_t model, int32_t flags) {
    out("CStreaming::RequestModel(" + num(model) + "," +
        num(flags) + ")");
}
int32_t rec_PickRandomCar(void* self, uint8_t a, uint8_t b) {
    std::string mark;
    long long v = nextQ(g_pre.pickQ, -1, mark);
    out("CLoadedCarGroup::PickRandomCar(" + tagPtr(self) + "," +
        num(a) + "," + num(b) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_GetZoneInfo(const Vec3* pos, void** zone) {
    out("CTheZones::GetZoneInfo(" + vnum3(*pos) + "," +
        tagPtr(zone) + ")");
}
Vec3 rec_FindPlayerCoors(int32_t player) {
    out("FindPlayerCoors(" + num(player) + ")->" +
        vnum3(g_pre.playerCoors));
    return g_pre.playerCoors;
}
uint8_t rec_IsBoatModel(int32_t model) {
    std::string mark;
    long long v = nextQ(g_pre.boatQ, 0, mark);
    out("CModelInfo::IsBoatModel(" + num(model) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
float rec_FindGroundZForCoord(float x, float y) {
    out("CWorld::FindGroundZForCoord(" + fnum(x) + "," + fnum(y) +
        ")->" + fnum(g_pre.groundZ));
    return g_pre.groundZ;
}
uint8_t rec_ProcessVerticalLine(const Vec3& start, float endZ,
                                void* colPoint, void** entity,
                                uint8_t b0, uint8_t b1, uint8_t b2,
                                uint8_t b3, uint8_t b4, uint8_t b5,
                                void* poly) {
    std::string mark;
    long long v = nextQ(g_pre.vertQ, 1, mark);
    if (v) {
        wr<float>(colPoint, 0x00, g_pre.colPos.x);
        wr<float>(colPoint, 0x04, g_pre.colPos.y);
        wr<float>(colPoint, 0x08, g_pre.colPos.z);
        wr<uint8_t>(colPoint, 0x25, g_pre.colLighting);
        *entity = g_fix[g_side].hitEnt;
    }
    out("CWorld::ProcessVerticalLine(" + vnum3(start) + "," +
        fnum(endZ) + "," + num(b0) + num(b1) + num(b2) + num(b3) +
        num(b4) + num(b5) + "," + tagPtr(poly) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
void rec_PlateFind(void* self, int32_t index, char* dst) {
    std::string mark;
    long long v = nextQ(g_pre.plateQ, 0, mark);
    if (v) std::strcpy(dst, "PLATE90");
    else dst[0] = '\0';
    out("CSpecialPlateHandler::Find(" + tagPtr(self) + "," +
        num(index) + ")->\"" + dst + "\"" + mark);
}
void rec_SetCustomPlate(void* self, char* text) {
    out("CVehicleModelInfo::SetCustomCarPlateText(" +
        tagPtr(self) + ",\"" + text + "\")");
}
void* rec_VehicleNew(size_t size) {
    Fixture& F = g_fix[g_side];
    void* veh = F.vehStorage + 0xC68;
    out("CVehicle::operator new(" + unum(size) + ")->" +
        tagPtr(veh));
    return veh;
}
void seedVehicle(void* veh, int32_t model) {
    Fixture& F = g_fix[g_side];
    std::memset(veh, 0, 0xC68);
    wr<void*>(veh, 0x00, F.vehVtable);
    wr<void*>(veh, 0x18, g_pre.ctorMat ? (void*)F.vehMat : nullptr);
    wr<void*>(veh, 0x20, F.rwObj);
    wr<int16_t>(veh, 0x32, (int16_t)model);
    wr<uint8_t>(veh, 0x5A, 0x03);
    wr<uint64_t>(veh, 0x568, 0xFFFFFFFFFFFFFFFFull);
    wr<uint8_t>(veh, 0x574, 11);
    wr<uint8_t>(veh, 0x575, 22);
    wr<uint8_t>(veh, 0x800, 0xA0);
    std::memset(F.vehMat, 0, sizeof F.vehMat);
}
#define VEH_CTOR(name, label)                                          \
    void rec_##name(void* self, int32_t model, uint8_t createdBy) {    \
        seedVehicle(self, model);                                      \
        out(label "(" + tagPtr(self) + "," + num(model) + "," +        \
            num(createdBy) + ")");                                     \
    }
VEH_CTOR(BoatCtor, "CBoat::CBoat")
VEH_CTOR(HeliCtor, "CHeli::CHeli")
VEH_CTOR(PlaneCtor, "CPlane::CPlane")
VEH_CTOR(BikeCtor, "CBike::CBike")
VEH_CTOR(BmxCtor, "CBmx::CBmx")
VEH_CTOR(QuadCtor, "CQuadBike::CQuadBike")
VEH_CTOR(MonsterCtor, "CMonsterTruck::CMonsterTruck")
VEH_CTOR(TrailerCtor, "CTrailer::CTrailer")
VEH_CTOR(TrainCtor, "CTrain::CTrain")
void rec_AutoCtor(void* self, int32_t model, uint8_t createdBy,
                  uint8_t unk) {
    seedVehicle(self, model);
    out("CAutomobile::CAutomobile(" + tagPtr(self) + "," +
        num(model) + "," + num(createdBy) + "," + num(unk) + ")");
}
float rec_GetDistanceBase(void* self) {
    std::string mark;
    long long v = nextQ(g_pre.distQ, 500, mark);
    float f = (float)v / 1000.0f;
    out("CEntity::GetDistanceFromCentreOfMassToBaseOfModel(" +
        tagPtr(self) + ")->" + fnum(f) + mark);
    return f;
}
void rec_SetCollisionLighting(void* self, uint8_t lighting) {
    out("CVehicle::SetCollisionLighting(" + tagPtr(self) + "," +
        num(lighting) + ")");
}
uint8_t rec_SetIsStatic(void* self, uint8_t flag) {
    out("CEntity::SetIsStatic[vtable5](" + tagPtr(self) + "," +
        num(flag) + ")");
    return 0;
}
void rec_MatrixSetRotate(void* self, float x, float y, float z) {
    out("CMatrix::SetRotate(" + tagPtr(self) + "," + fnum(x) +
        "," + fnum(y) + "," + fnum(z) + ")");
    // Model: rotasi Z saja, t dipertahankan apa adanya.
    float c = std::cos(z), s = std::sin(z);
    float* m = static_cast<float*>(self);
    m[0] = c; m[1] = s; m[2] = 0.0f;
    m[4] = -s; m[5] = c; m[6] = 0.0f;
    m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f;
}
uint32_t rec_FindNode(void* self, Vec3 pos, uint8_t type,
                      float range, uint8_t a, uint8_t b, uint8_t cc,
                      uint8_t d, uint8_t e) {
    std::string mark;
    long long v = nextQ(g_pre.nodeQ, 0xFFFF, mark);
    out("CPathFind::FindNodeClosestToCoors(" + tagPtr(self) + "," +
        vnum3(pos) + "," + num(type) + "," + fnum(range) + "," +
        num(a) + num(b) + num(cc) + num(d) + num(e) + ")->" +
        num(v) + mark);
    return (uint32_t)v; // Region | Index<<16
}
void rec_SetCreatedBy(void* self, int32_t createdBy, uint8_t unk) {
    out("CVehicle::SetVehicleCreatedBy(" + tagPtr(self) + "," +
        num(createdBy) + "," + num(unk) + ")");
}
void rec_WorldAdd(void* ent) {
    out("CWorld::Add(" + tagPtr(ent) + ")");
}
void rec_SetUpDriver(void* veh, int32_t rating, int32_t minP,
                     uint8_t male, uint8_t criminal, int32_t maxP) {
    out("CCarCtrl::SetUpDriverAndPassengersForVehicle(" +
        tagPtr(veh) + "," + num(rating) + "," + num(minP) + "," +
        num(male) + "," + num(criminal) + "," + num(maxP) + ")");
}
void* rec_AddPed(int32_t type, uint32_t model, const Vec3& pos,
                 uint8_t unk) {
    std::string mark;
    long long v = nextQ(g_pre.addPedQ, 1, mark);
    void* ped = v ? (void*)g_fix[g_side].spawnPed : nullptr;
    out("CPopulation::AddPed(" + num(type) + "," + unum(model) +
        "," + vnum3(pos) + "," + num(unk) + ")->" + tagPtr(ped) +
        mark);
    return ped;
}
void rec_AttachPed(void* self, void* ent, Vec3 offset,
                   uint16_t heading, float unk, int32_t weapon) {
    out("CPed::AttachPedToEntity(" + tagPtr(self) + "," +
        tagPtr(ent) + "," + vnum3(offset) + "," + num(heading) +
        "," + fnum(unk) + "," + num(weapon) + ")");
}
void rec_CheckScript(void* self, void* ent, int8_t a, void* gen) {
    out("CScriptsForBrains::CheckIfNewEntityNeedsScript(" +
        tagPtr(self) + "," + tagPtr(ent) + "," + num(a) + "," +
        tagPtr(gen) + ")");
}
void rec_SetClumpAlpha(void* clump, int32_t alpha) {
    out("CVisibilityPlugins::SetClumpAlpha(" + tagPtr(clump) +
        "," + num(alpha) + ")");
}
// Weather / ambient sink.
float rec_Piecewise(float x, int16_t numPoints,
                    const float (*points)[2]) {
    float r;
    if (!(points[numPoints - 1][0] >= x))
        r = points[numPoints - 1][1];
    else if (!(points[0][0] < x))
        r = points[0][1];
    else {
        int i = 1;
        while (i < numPoints && points[i][0] < x) ++i;
        r = (x - points[i - 1][0]) /
                (points[i][0] - points[i - 1][0]) *
                (points[i][1] - points[i - 1][1]) +
            points[i - 1][1];
    }
    out("CAEAudioUtility::GetPiecewiseLinear(" + fnum(x) + "," +
        num(numPoints) + ")->" + fnum(r));
    return r;
}
uint8_t rec_ResolveProb(float p) {
    std::string mark;
    long long v = nextQ(g_pre.probQ, 0, mark);
    out("CAEAudioUtility::ResolveProbability(" + fnum(p) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
void rec_SoundStopForget(void* self) {
    out("CAESound::StopSoundAndForget(" + tagPtr(self) + ")");
}
void rec_SoundStop(void* self) {
    out("CAESound::StopSound(" + tagPtr(self) + ")");
}
void* rec_FindPlayerPed(int32_t player) {
    std::string mark;
    long long v = nextQ(g_pre.playerQ, 1, mark);
    void* ped = v ? (void*)g_fix[g_side].playerPed : nullptr;
    out("FindPlayerPed(" + num(player) + ")->" + tagPtr(ped) +
        mark);
    return ped;
}
void rec_Normalise(Vec3* v) {
    float len = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len == 0.0f) {
        v->x = 1.0f;
    } else {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    }
    out("CVector::Normalise()->" + vnum3(*v));
}
uint8_t rec_ProcessLOS(const Vec3& start, const Vec3& end,
                       void* colPoint, void** entity, uint8_t b0,
                       uint8_t b1, uint8_t b2, uint8_t b3,
                       uint8_t b4, uint8_t b5, uint8_t b6,
                       uint8_t b7) {
    std::string mark;
    long long v = nextQ(g_pre.losQ, 0, mark);
    if (v) {
        wr<float>(colPoint, 0x00, g_pre.colPos.x);
        wr<float>(colPoint, 0x04, g_pre.colPos.y);
        wr<float>(colPoint, 0x08, g_pre.colPos.z);
        *entity = g_fix[g_side].hitEnt;
    }
    out("CWorld::ProcessLineOfSight(" + vnum3(start) + "," +
        vnum3(end) + "," + num(b0) + num(b1) + num(b2) + num(b3) +
        num(b4) + num(b5) + num(b6) + num(b7) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = nextQ(g_pre.bankQ, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + num(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) + "," +
        num(bank) + "," + num(slot) + ")");
}
void rec_SoundInitialise(void* self, int16_t slot, int16_t sound,
                         void* entity, Vec3 pos, float volume,
                         float rollOff, float frequency,
                         float doppler, uint8_t a, uint16_t env,
                         float b, int16_t c) {
    wr<int32_t>(self, 0x18, -1);     // sentinel audioEvent
    wr<uint16_t>(self, 0x62, 0x5A5A); // sentinel environment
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
    void* ret = v == 1 ? (void*)F.fogSound
                : v >= 2 && v <= 4 ? (void*)F.fallSound[v - 2]
                                   : nullptr;
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) + "," +
        tagStack(sound) + ",event=" +
        num(rd<int32_t>(sound, 0x18)) + ",env=" +
        num(rd<uint16_t>(sound, 0x62)) + ",vol=" +
        fnum(rd<float>(sound, 0x20)) + ",roll=" +
        fnum(rd<float>(sound, 0x24)) + ",freq=" +
        fnum(rd<float>(sound, 0x28)) + ",pos=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const char*>(sound) + 0x30)) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_SoundDtor(void* self) {
    out("CAESound::~CAESound(" + tagStack(self) + ")");
}
int32_t rec_RandomRangeI(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = nextQ(g_pre.rangeQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) + "," +
        num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_ReportWeapon(void* self, int32_t event, int32_t weapon,
                      void* physical) {
    out("CAudioEngine::ReportWeaponEvent(" + tagPtr(self) + "," +
        num(event) + "," + num(weapon) + "," + tagPtr(physical) +
        ")");
}
// DDS sink.
void rec_LogDebug(const char* tag, const char* fmt, ...) {
    out("NVLogDebug(" + cstr(tag) + ",\"" + cstr(fmt) + "\")");
}
void rec_LogWarn(const char* tag, const char* fmt, ...) {
    out("NVLogWarn(" + cstr(tag) + ",\"" + cstr(fmt) + "\")");
}
void rec_LogError(const char* tag, const char* fmt, ...) {
    out("NVLogError(" + cstr(tag) + ",\"" + cstr(fmt) + "\")");
}
void* rec_NvFOpen(const char* a, const char* b, uint8_t c,
                  uint8_t d) {
    std::string mark;
    long long v = nextQ(g_pre.openQ, 1, mark);
    void* ret = v ? (void*)g_fix[g_side].ddsFile : nullptr;
    out("NvFOpen(\"" + cstr(a) + "\",\"" + cstr(b) + "\"," + num(c) +
        "," + num(d) + ")->" + tagPtr(ret) + mark);
    return ret;
}
size_t rec_NvFRead(void* dst, size_t size, size_t count,
                   void* file) {
    size_t want = size * count;
    size_t avail = g_pre.streamBytes.size() > g_pre.streamPos
                       ? g_pre.streamBytes.size() - g_pre.streamPos
                       : 0;
    size_t got = want < avail ? want : avail;
    if (got)
        std::memcpy(dst, g_pre.streamBytes.data() + g_pre.streamPos,
                    got);
    g_pre.streamPos += got;
    out("NvFRead(" + tagStack(dst) + "," + unum(size) + "," +
        unum(count) + "," + tagPtr(file) + ")->" + unum(got) +
        " bytes=" +
        hexBytes(static_cast<const unsigned char*>(dst),
                 got < 16 ? got : 16));
    return size ? got / size : 0;
}
int32_t rec_NvFClose(void* file) {
    out("NvFClose(" + tagPtr(file) + ")");
    return 0;
}
void* rec_DdsAlloc() {
    Fixture& F = g_fix[g_side];
    std::memset(F.ddsImage, 0, sizeof F.ddsImage);
    out("NVHHDDSAlloc()->DDSIMAGE");
    return F.ddsImage;
}
void rec_DdsFree(void* image) {
    out("NVHHDDSFree(" + tagPtr(image) + ")");
}
void* rec_DdsAllocData(void* image) {
    std::string mark;
    long long fail = nextQ(g_pre.allocDataQ, 0, mark);
    Fixture& F = g_fix[g_side];
    if (fail) {
        wr<void*>(image, 0x28, nullptr);
        out("NVHHDDSAllocData(" + tagPtr(image) + ")->null" + mark);
        return nullptr;
    }
    // Model persis AllocData asli ke arena fabrikasi.
    int32_t width = rd<int32_t>(image, 0x00);
    int32_t height = rd<int32_t>(image, 0x04);
    int32_t bpp = rd<int32_t>(image, 0x10);
    int32_t compressed = rd<int32_t>(image, 0x14);
    int32_t numMips = rd<int32_t>(image, 0x18);
    int32_t cubemap = rd<int32_t>(image, 0x1C);
    int32_t format = rd<int32_t>(image, 0x20);
    int faces = cubemap ? 6 : 1;
    int total = 0, index = 0;
    for (int face = 0; face < faces; ++face) {
        int w = width, h = height;
        for (int mip = 0; mip < numMips; ++mip, ++index) {
            int size;
            if (compressed) {
                int bw = ((w < 0 ? w + 6 : w + 3) >> 2);
                int bh = ((h < 0 ? h + 6 : h + 3) >> 2);
                size = bw * bh * (format == 0x83f1 ? 8 : 16);
            } else {
                size = w * h * bpp;
            }
            wr<int32_t>(image, 0x330 + index * 4, size);
            wr<int32_t>(image, 0x4B0 + index * 4, w);
            wr<int32_t>(image, 0x630 + index * 4, h);
            total += size;
            w = (w == 1) ? 1 : w >> 1;
            h = (h == 1) ? 1 : h >> 1;
        }
    }
    std::memset(F.ddsData, 0xEE, sizeof F.ddsData);
    wr<void*>(image, 0x28, F.ddsData);
    int count = faces * numMips;
    size_t off = 0;
    for (int i = 0; i < count; ++i) {
        wr<void*>(image, 0x30 + i * 8, F.ddsData + off);
        off += (size_t)rd<int32_t>(image, 0x330 + i * 4);
    }
    out("NVHHDDSAllocData(" + tagPtr(image) + ")->DDSDATA total=" +
        num(total) + mark);
    return F.ddsData;
}
void* rec_NewArray(size_t size) {
    Fixture& F = g_fix[g_side];
    size_t off = g_pre.flipOff;
    g_pre.flipOff += (size + 15) & ~(size_t)15;
    void* ret = F.flipArena + (off % sizeof F.flipArena);
    out("operator new[](" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_DeleteArray(void* p) {
    out("operator delete[](" + tagPtr(p) + ")");
}
// Explosion sink.
void rec_RgbaCtor(void* self, uint8_t r, uint8_t g, uint8_t b,
                  uint8_t a) {
    uint8_t bytes[4] = {r, g, b, a};
    std::memcpy(self, bytes, 4);
    out("CRGBA::CRGBA(" + num(r) + "," + num(g) + "," + num(b) +
        "," + num(a) + ")");
}
void rec_RegisterRef(void* self, void** slot) {
    out("CEntity::RegisterReference(" + tagPtr(self) + "," +
        tagStack(slot) + ")");
}
void rec_CleanUpRef(void* self, void** slot) {
    out("CEntity::CleanUpOldReference(" + tagPtr(self) + "," +
        tagStack(slot) + ")");
}
void rec_TriggerExplosion(const Vec3& pos, float radius,
                          float force, void* exploding,
                          void* owner, uint8_t flag,
                          float damage) {
    out("CWorld::TriggerExplosion(" + vnum3(pos) + "," +
        fnum(radius) + "," + fnum(force) + "," +
        tagPtr(exploding) + "," + tagPtr(owner) + "," + num(flag) +
        "," + fnum(damage) + ")");
}
float rec_FindGroundZ3D(float x, float y, float z, uint8_t* found,
                        void** entity) {
    std::string mark;
    long long v = nextQ(g_pre.groundQ, 1, mark);
    if (found) *found = (uint8_t)v;
    out("CWorld::FindGroundZFor3DCoord(" + fnum(x) + "," + fnum(y) +
        "," + fnum(z) + "," + tagStack(found) + "," +
        tagStack(entity) + ")->" + fnum(g_pre.groundZ) +
        " found=" + num(v) + mark);
    return g_pre.groundZ;
}
uint8_t rec_WaterNoWaves(float x, float y, float z, float* level,
                         float*, float*) {
    std::string mark;
    long long v = nextQ(g_pre.waterQ, 0, mark);
    if (level) *level = g_pre.waterLevel;
    out("CWaterLevel::GetWaterLevelNoWaves(" + fnum(x) + "," +
        fnum(y) + "," + fnum(z) + ")->" + num(v) + " level=" +
        fnum(g_pre.waterLevel) + mark);
    return (uint8_t)v;
}
void rec_ReportCrime(int32_t crime, void* ent, void* ped) {
    out("CCrime::ReportCrime(" + num(crime) + "," + tagPtr(ent) +
        "," + tagPtr(ped) + ")");
}
void* rec_CreateFxSystem(void* self, char* name, Vec3* pos,
                         void* mat, uint8_t unk) {
    std::string mark;
    long long v = nextQ(g_pre.fxQ, 1, mark);
    void* ret = v ? (void*)g_fix[g_side].fxSystem : nullptr;
    out("FxManager_c::CreateFxSystem(" + tagPtr(self) + ",\"" +
        cstr(name) + "\"," + vnum3(*pos) + "," + tagPtr(mat) + "," +
        num(unk) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_PlayAndKill(void* self) {
    out("FxSystem_c::PlayAndKill(" + tagPtr(self) + ")");
}
void* rec_StartFire(void* self, Vec3 pos, float radius,
                    uint8_t unk, void* owner, uint32_t time,
                    int8_t a, uint8_t b) {
    out("CFireManager::StartFire(" + tagPtr(self) + "," +
        vnum3(pos) + "," + fnum(radius) + "," + num(unk) + "," +
        tagPtr(owner) + "," + unum(time) + "," + num(a) + "," +
        num(b) + ")");
    return nullptr;
}
void rec_CamShake(void* self, float force, float x, float y,
                  float z) {
    out("CCamera::CamShake(" + tagPtr(self) + "," + fnum(force) +
        "," + fnum(x) + "," + fnum(y) + "," + fnum(z) + ")");
}
void* rec_GetPad(int32_t index) {
    out("CPad::GetPad(" + num(index) + ")->PAD");
    return g_fix[g_side].padObj;
}
void rec_StartShake(void* self, int16_t a, uint8_t b, float x,
                    float y, float z) {
    out("CPad::StartShake_Distance(" + tagPtr(self) + "," + num(a) +
        "," + num(b) + "," + fnum(x) + "," + fnum(y) + "," +
        fnum(z) + ")");
}
uint8_t rec_IsCoop() {
    std::string mark;
    long long v = nextQ(g_pre.coopQ, 0, mark);
    out("CGameLogic::IsCoopGameGoingOn()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_IncrementStat(uint16_t stat, float value) {
    out("CStats::IncrementStat(" + num(stat) + "," + fnum(value) +
        ")");
}
void rec_AddShadow(uint8_t type, void* tex, Vec3* pos, float a,
                   float b, float c, float d, int16_t e, uint8_t f,
                   uint8_t g, uint8_t h, float i, uint32_t j,
                   float k) {
    out("CShadows::AddPermanentShadow(" + num(type) + "," +
        tagPtr(tex) + "," + vnum3(*pos) + "," + fnum(a) + "," +
        fnum(b) + "," + fnum(c) + "," + fnum(d) + "," + num(e) +
        "," + num(f) + "," + num(g) + "," + num(h) + "," + fnum(i) +
        "," + unum(j) + "," + fnum(k) + ")");
}
void rec_InterestingAdd(void* self, int32_t type, void* ent) {
    out("CInterestingEvents::Add(" + tagPtr(self) + "," + num(type) +
        "," + tagPtr(ent) + ")");
}
void rec_ExplosionAudio(void* self, int32_t event, Vec3& pos,
                        float volume) {
    out("CAEExplosionAudioEntity::AddAudioEvent(" + tagPtr(self) +
        "," + num(event) + "," + vnum3(pos) + "," + fnum(volume) +
        ")");
}
// WeaponEffects sink.
uint8_t rec_CalcScreen(const Vec3& pos, Vec3* screen, float* w,
                       float* h, uint8_t farFlag, uint8_t nearFlag) {
    std::string mark;
    long long v = nextQ(g_pre.calcQ, 1, mark);
    *screen = g_pre.screen;
    if (w) *w = g_pre.screenW;
    if (h) *h = g_pre.screenH;
    out("CSprite::CalcScreenCoors(" + vnum3(pos) + "," +
        num(farFlag) + "," + num(nearFlag) + ")->" + num(v) +
        " screen=" + vnum3(*screen) + " w=" + fnum(g_pre.screenW) +
        " h=" + fnum(g_pre.screenH) + mark);
    return (uint8_t)v;
}
void rec_RenderRotate(float x, float y, float z, float w, float h,
                      uint8_t r, uint8_t g, uint8_t b, int16_t a,
                      float recip, float angle, uint8_t alpha) {
    out("CSprite::RenderOneXLUSprite_Rotate_Aspect(" + fnum(x) +
        "," + fnum(y) + "," + fnum(z) + "," + fnum(w) + "," +
        fnum(h) + "," + num(r) + "," + num(g) + "," + num(b) + "," +
        num(a) + "," + fnum(recip) + "," + fnum(angle) + "," +
        num(alpha) + ")");
}
void rec_RenderTriangle(float x1, float y1, float x2, float y2,
                        float x3, float y3, float z, uint8_t r,
                        uint8_t g, uint8_t b, int16_t a,
                        float recip, uint8_t alpha) {
    out("CSprite::RenderOneXLUSprite_Triangle(" + fnum(x1) + "," +
        fnum(y1) + "," + fnum(x2) + "," + fnum(y2) + "," + fnum(x3) +
        "," + fnum(y3) + "," + fnum(z) + "," + num(r) + "," + num(g) +
        "," + num(b) + "," + num(a) + "," + fnum(recip) + "," +
        num(alpha) + ")");
}
float rec_WeaponRadius(void* ped) {
    std::string mark;
    long long v = nextQ(g_pre.radiusQ, 0, mark);
    float f = (float)v / 1000.0f;
    out("CPlayerPed::GetWeaponRadiusOnScreen(" + tagPtr(ped) +
        ")->" + fnum(f) + mark);
    return f;
}
int8_t rec_WeaponSkill(void* ped) {
    std::string mark;
    long long v = nextQ(g_pre.skillQ, 1, mark);
    out("CPed::GetWeaponSkill(" + tagPtr(ped) + ")->" + num(v) +
        mark);
    return (int8_t)v;
}
void* rec_GetWeaponInfo(int32_t type, int8_t skill) {
    out("CWeaponInfo::GetWeaponInfo(" + num(type) + "," + num(skill) +
        ")->WEAPONINFO");
    return g_fix[g_side].weaponInfo;
}
void* rec_FindNearest(float x, float y, float range, Vec3 pos,
                      float* outX, float* outY) {
    std::string mark;
    long long v = nextQ(g_pre.nearestQ, 0, mark);
    void* ret = v ? (void*)g_fix[g_side].targetEnt : nullptr;
    out("CWeapon::FindNearestTargetEntityWithScreenCoors(" +
        fnum(x) + "," + fnum(y) + "," + fnum(range) + "," +
        vnum3(pos) + "," + tagStack(outX) + "," + tagStack(outY) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_CrossHairRender(void* self, int32_t index) {
    out("CPlayerCrossHair::Render(" + tagPtr(self) + "," +
        num(index) + ")");
}

// ------------------------------------------------------------- seed
void seedBase(int side) {
    Fixture& F = g_fix[side]; (void)F;
    std::memset(&F, 0, sizeof F);
    // HeatHaze: tekstur -> raster, kamera frame matrix identitas.
    for (int i = 0; i < 4; ++i)
        wr<void*>(F.fxTex[i], 0, F.fxRaster[i]);
    wr<void*>(F.fxCam, 0x08, F.fxCamFrame);
    float* cm = reinterpret_cast<float*>(F.fxCamFrame + 0x20);
    cm[0] = 1.0f; cm[5] = 1.0f; cm[10] = 1.0f;
    cm[12] = 0.0f; cm[13] = 0.0f; cm[14] = 0.0f;
    wr<void*>(F.fxSys, 0x10, F.fxSysBp);
    wr<float>(F.fxSys, 0x6C, 1.5f);   // currTime
    wr<float>(F.fxSysBp, 0x14, 4.0f); // length
    for (int i = 0; i < 8; ++i)
        wr<uint32_t>(F.matrixArena + i * 0x40, 0x0C, 0x10000);
    for (int i = 0; i < 512; ++i)
        F.sinTable[i] =
            std::sin((float)i * 6.2831855f / 256.0f);
    // Image/raster pola byte deterministik.
    for (size_t i = 0; i < sizeof F.imgPixels; ++i) {
        F.imgPixels[i] = (uint8_t)(0xA0 + (i & 0x1F));
        F.rasPixels[i] = (uint8_t)(i * 7 + 3);
    }
    for (size_t i = 0; i < sizeof F.imgPalette; ++i) {
        F.imgPalette[i] = (uint8_t)(0x50 + (i & 0xF));
        F.rasPalette[i] = (uint8_t)(i * 3 + 1);
    }
    wr<void*>(F.image, 0x18, F.imgPixels);
    wr<void*>(F.image, 0x20, F.imgPalette);
    wr<void*>(F.raster, 0x08, F.rasPixels);
    wr<void*>(F.raster, 0x10, F.rasPalette);
    // CarGenerator: modelInfo semua menunjuk modelInfo,
    // colModel + vehicleType automobile.
    for (int i = 0; i < 1024; ++i) F.modelInfoPtrs[i] = F.modelInfo;
    wr<void*>(F.modelInfo, 0x30, F.colModel);
    wr<void*>(F.modelInfo2, 0x30, F.colModel2);
    wr<float>(F.colModel, 0x24, 2.5f);  // sphere radius
    wr<float>(F.colModel, 0x04, -1.0f); // box min y
    wr<float>(F.colModel, 0x08, -1.0f); // box min z
    wr<float>(F.colModel, 0x10, 1.0f);  // box max y
    wr<float>(F.colModel, 0x14, 1.0f);  // box max z
    wr<float>(F.colModel2, 0x08, -1.0f);
    wr<float>(F.colModel2, 0x14, 1.0f);
    F.poolPtr = F.poolObj;
    wr<void*>(F.poolObj, 0x00, F.vehStorage);
    wr<void*>(F.poolObj, 0x08, F.vehFlags);
    F.vehFlags[1] = 0x42;
    for (int i = 0; i < 64; ++i)
        F.vehVtable[i] = reinterpret_cast<void*>(&rec_SetIsStatic);
    F.clockHour = 12;
    F.timerMs = 10000;
    // Hit entity untuk blockage/LOS: model 411, pos inline.
    wr<int16_t>(F.hitEnt, 0x32, 411);
    wr<uint8_t>(F.hitEnt, 0x5A, 2);
    wr<float>(F.hitEnt, 0x08, 10.0f);
    wr<float>(F.hitEnt, 0x0C, 20.0f);
    wr<float>(F.hitEnt, 0x10, 5.0f);
    wr<float>(F.hitEnt, 0x68, 3.0f); // vel
    wr<float>(F.hitEnt, 0x6C, 4.0f);
    wr<float>(F.hitEnt, 0x70, 0.0f);
    wr<int16_t>(F.vehicleEnt, 0x32, 411);
    wr<uint8_t>(F.vehicleEnt, 0x5A, 2);
    wr<float>(F.vehicleEnt, 0x10, 5.0f);
    // Audio bersama.
    F.volumesPtr = F.volumes;
    for (int i = 0; i < 256; ++i) F.volumes[i] = -20;
    F.volumes[141] = 10;
    F.volumes[144] = -12;
    wr<void*>(F.camera, 0x18, F.camMat);
    float* km = reinterpret_cast<float*>(F.camMat);
    km[0] = 1.0f; km[5] = 1.0f; km[10] = 1.0f;
    km[12] = 100.0f; km[13] = 200.0f; km[14] = 50.0f;
    wr<void*>(F.playerPed, 0x18, nullptr);
    wr<float>(F.playerPed, 0x08, 100.0f);
    wr<float>(F.playerPed, 0x0C, 200.0f);
    wr<float>(F.playerPed, 0x10, 48.0f);
    wr<void*>(F.globalEnt, 0xB8, F.gunPhysical);
    wr<float>(F.gunPhysical, 0x08, 0.0f);
    wr<float>(F.gunPhysical, 0x0C, 0.0f);
    wr<float>(F.gunPhysical, 0x10, 10.0f);
    F.logDebugPtr = reinterpret_cast<void*>(&rec_LogDebug);
    F.logWarnPtr = reinterpret_cast<void*>(&rec_LogWarn);
    F.logErrorPtr = reinterpret_cast<void*>(&rec_LogError);
    // Explosion.
    wr<int16_t>(F.ownerEnt, 0x32, 411);
    wr<uint8_t>(F.ownerEnt, 0x5A, 3);
    wr<void*>(F.explodingEnt, 0x18, F.explMat);
    wr<void*>(F.explodingEnt, 0x20, F.rwObj);
    float* em = reinterpret_cast<float*>(F.explMat);
    em[0] = 1.0f; em[5] = 1.0f; em[10] = 1.0f;
    em[12] = 1.0f; em[13] = 2.0f; em[14] = 3.0f;
    wr<void*>(F.rwObj, 0x08, F.rwFrame);
    wr<void*>(F.modelInfo, 0x90, F.modelSub);
    wr<float>(F.modelSub, 0x54, 0.5f);
    wr<float>(F.modelSub, 0x58, 0.6f);
    wr<float>(F.modelSub, 0x5C, 0.7f);
    F.shadowTexPtr = F.shadowTex;
    // WeaponEffects.
    wr<void*>(F.crossTex, 0, F.crossRaster);
    for (int i = 0; i < 2; ++i) {
        wr<void*>(F.flightTex[i], 0, F.flightRaster[i]);
        F.flightTexPtr[i] = F.flightTex[i];
    }
    F.crossTexPtr = F.crossTex;
    wr<int32_t>(F.rsGlobal, 0x08, 800);
    wr<int32_t>(F.rsGlobal, 0x0C, 600);
    wr<float>(F.weaponInfo, 0x08, 25.0f); // range/2
    wr<void*>(F.targetEnt, 0x18, F.targetMat);
    float* tm = reinterpret_cast<float*>(F.targetMat);
    tm[12] = 10.0f; tm[13] = 20.0f; tm[14] = 30.0f;
}
void dumpHeat() {
    Fixture& F = g_fix[g_side];
    std::string s = "state count=" +
        num(rd<int32_t>(F.fxBp, 0x50));
    for (int i = 0; i < 3; ++i)
        s += " currRot" + num(i) + "=" +
             fnum(rd<float>(F.particles[i], 0x44));
    out(s);
}
void dumpImage(int32_t ret) {
    Fixture& F = g_fix[g_side];
    out("state ret=" + num(ret) + " imgpix=" +
        hexBytes(F.imgPixels, 64) + " imgpal=" +
        hexBytes(F.imgPalette, 32));
}
void dumpCargen() {
    Fixture& F = g_fix[g_side];
    unsigned char* gen = F.genArray + 0x40;
    unsigned char* veh = F.vehStorage + 0xC68;
    out("state gen model=" + num(rd<int16_t>(gen, 0x00)) +
        " remap=" + num(gen[0x02]) + "/" + num(gen[0x03]) +
        " flags=" + num(gen[0x0D]) + " nextGen=" +
        unum(rd<uint32_t>(gen, 0x14)) + " latest=" +
        num(rd<int16_t>(gen, 0x18)) + " count=" +
        num(rd<uint16_t>(gen, 0x1A)) + " vehMat=" +
        tagPtr(rd<void*>(veh, 0x18)) + " vehModel=" +
        num(rd<int16_t>(veh, 0x32)) + " vehInfo=" +
        num(veh[0x5A]) + " vehFlags=" +
        unum(rd<uint64_t>(veh, 0x568)) + " colour=" +
        num(veh[0x574]) + "/" + num(veh[0x575]) + " alarm=" +
        num(rd<uint16_t>(veh, 0x59C)) + " extRange=" +
        num(rd<int16_t>(veh, 0x618)) + " door=" +
        num(rd<int32_t>(veh, 0x684)) + " bikeFlags=" +
        num(veh[0x800]) + " cruise=" + num(veh[0x500]) +
        " mission=" + num(veh[0x4EA]) + " node=" +
        unum(rd<uint32_t>(veh, 0x4C0)) + "/" +
        unum(rd<uint32_t>(veh, 0x4C4)) + " transform=" +
        vnum(reinterpret_cast<const float*>(veh + 0x08)) +
        " heading=" + fnum(rd<float>(veh, 0x14)) + " matT=" +
        vnum(reinterpret_cast<const float*>(F.vehMat + 0x30)));
}
void dumpSound() {
    Fixture& F = g_fix[g_side];
    out("state sound event=" + num(rd<int32_t>(F.sound, 0x18)) +
        " vol=" + fnum(rd<float>(F.sound, 0x20)) + " freq=" +
        fnum(rd<float>(F.sound, 0x28)));
}
void dumpAmbient() {
    Fixture& F = g_fix[g_side];
    out("state fogPtr=" + tagPtr(F.fogPtr) + " fallPtr=" +
        tagPtr(F.fallPtr[0]) + "/" + tagPtr(F.fallPtr[1]) + "/" +
        tagPtr(F.fallPtr[2]) + " gunPos=" +
        vnum(reinterpret_cast<const float*>(F.gunPhysical + 0x08)) +
        " gunType=" + num(F.gunPhysical[0x5A] & 7));
}
void dumpDds(void* ret) {
    Fixture& F = g_fix[g_side];
    std::string s = "state ret=" + tagPtr(ret);
    if (ret) {
        s += " w=" + num(rd<int32_t>(F.ddsImage, 0x00)) +
             " h=" + num(rd<int32_t>(F.ddsImage, 0x04)) +
             " comp=" + num(rd<int32_t>(F.ddsImage, 0x08)) +
             " type=" + num(rd<int32_t>(F.ddsImage, 0x0C)) +
             " bpp=" + num(rd<int32_t>(F.ddsImage, 0x10)) +
             " compressed=" + num(rd<int32_t>(F.ddsImage, 0x14)) +
             " mips=" + num(rd<int32_t>(F.ddsImage, 0x18)) +
             " cubemap=" + num(rd<int32_t>(F.ddsImage, 0x1C)) +
             " format=" + num(rd<int32_t>(F.ddsImage, 0x20)) +
             " alpha=" + num(rd<int32_t>(F.ddsImage, 0x24)) +
             " data=" + tagPtr(rd<void*>(F.ddsImage, 0x28)) +
             " mip0=" + tagPtr(rd<void*>(F.ddsImage, 0x30)) +
             " mipSize0=" + num(rd<int32_t>(F.ddsImage, 0x330)) +
             " bytes=" + hexBytes(F.ddsData, 64);
    }
    out(s);
}
void dumpCross() {
    Fixture& F = g_fix[g_side];
    std::string s = "state";
    for (int i = 0; i < 2; ++i) {
        unsigned char* slot = F.crossHair + i * 0x2C;
        s += " slot" + num(i) + " render=" + num(slot[0x00]) +
             " timer=" + unum(rd<uint32_t>(slot, 0x04)) +
             " scale=" + fnum(rd<float>(slot, 0x18)) +
             " rotate=" + fnum(rd<float>(slot, 0x1C)) +
             " radius=" + fnum(rd<float>(slot, 0x20)) +
             " locked=" + fnum(rd<float>(slot, 0x24)) +
             " type=" + num(slot[0x28]);
    }
    out(s);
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

constexpr uint32_t kM_heat = 1u << 0;
constexpr uint32_t kM_img = 1u << 1;
constexpr uint32_t kM_cargen = 1u << 2;
constexpr uint32_t kM_weather = 1u << 3;
constexpr uint32_t kM_dds = 1u << 4;
constexpr uint32_t kM_ambient = 1u << 5;
constexpr uint32_t kM_explosion = 1u << 6;
constexpr uint32_t kM_weaponfx = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_cargen | kM_ambient | kM_explosion},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderState),
     kM_heat | kM_weaponfx},
    {"_Z11RenderBeginP8RwRasterP11RwMatrixTagj", nullptr,
     reinterpret_cast<void*>(&rec_RenderBegin), kM_heat},
    {"_Z9RenderEndv", nullptr,
     reinterpret_cast<void*>(&rec_RenderEnd), kM_heat},
    {"_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii", nullptr,
     reinterpret_cast<void*>(&rec_RenderAddTri), kM_heat},
    {"_Z14RwV3dNormalizeP5RwV3dPKS_", nullptr,
     reinterpret_cast<void*>(&rec_V3dNormalize), kM_heat},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_V3dTransformPoints), kM_heat},
    {"_ZN15FxInfoManager_c17ProcessRenderInfoEffffhP12RenderInfo_t",
     nullptr, reinterpret_cast<void*>(&rec_ProcessRenderInfo),
     kM_heat},
    {"_ZN11FxManager_c16FxRwMatrixCreateEv", nullptr,
     reinterpret_cast<void*>(&rec_FxRwMatrixCreate), kM_heat},
    {"_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_FxRwMatrixDestroy), kM_heat},
    {"_ZN10FxSystem_c18GetCompositeMatrixEP11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_GetCompositeMatrix), kM_heat},
    {"_Z12RwRasterLockP8RwRasterhi", nullptr,
     reinterpret_cast<void*>(&rec_RasterLock), kM_img},
    {"_Z14RwRasterUnlockP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_RasterUnlock), kM_img},
    {"_Z21RwRasterUnlockPaletteP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_RasterUnlockPalette), kM_img},
    {"_Z8_rwerroriz", nullptr,
     reinterpret_cast<void*>(&rec_RwError), kM_img},
    {"_Z10RwErrorSetP7RwError", nullptr,
     reinterpret_cast<void*>(&rec_RwErrorSet), kM_img},
    {"_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb",
     nullptr, reinterpret_cast<void*>(&rec_FindObjects),
     kM_cargen},
    {"_ZN10CStreaming12RequestModelEii", nullptr,
     reinterpret_cast<void*>(&rec_RequestModel), kM_cargen},
    {"_ZN15CLoadedCarGroup13PickRandomCarEbb", nullptr,
     reinterpret_cast<void*>(&rec_PickRandomCar), kM_cargen},
    {"_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone", nullptr,
     reinterpret_cast<void*>(&rec_GetZoneInfo), kM_cargen},
    {"_Z15FindPlayerCoorsi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerCoors),
     kM_cargen | kM_ambient},
    {"_ZN10CModelInfo11IsBoatModelEi", nullptr,
     reinterpret_cast<void*>(&rec_IsBoatModel), kM_cargen},
    {"_ZN6CWorld19FindGroundZForCoordEff", nullptr,
     reinterpret_cast<void*>(&rec_FindGroundZForCoord), kM_cargen},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
     nullptr, reinterpret_cast<void*>(&rec_ProcessVerticalLine),
     kM_cargen},
    {"_ZN20CSpecialPlateHandler4FindEiPc", nullptr,
     reinterpret_cast<void*>(&rec_PlateFind), kM_cargen},
    {"_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc", nullptr,
     reinterpret_cast<void*>(&rec_SetCustomPlate), kM_cargen},
    {"_ZN8CVehiclenwEm", nullptr,
     reinterpret_cast<void*>(&rec_VehicleNew), kM_cargen},
    {"_ZN11CAutomobileC1Eihh", "_ZN11CAutomobileC2Eihh",
     reinterpret_cast<void*>(&rec_AutoCtor), kM_cargen},
    {"_ZN5CBoatC1Eih", "_ZN5CBoatC2Eih",
     reinterpret_cast<void*>(&rec_BoatCtor), kM_cargen},
    {"_ZN5CHeliC1Eih", "_ZN5CHeliC2Eih",
     reinterpret_cast<void*>(&rec_HeliCtor), kM_cargen},
    {"_ZN6CPlaneC1Eih", "_ZN6CPlaneC2Eih",
     reinterpret_cast<void*>(&rec_PlaneCtor), kM_cargen},
    {"_ZN5CBikeC1Eih", "_ZN5CBikeC2Eih",
     reinterpret_cast<void*>(&rec_BikeCtor), kM_cargen},
    {"_ZN4CBmxC1Eih", "_ZN4CBmxC2Eih",
     reinterpret_cast<void*>(&rec_BmxCtor), kM_cargen},
    {"_ZN9CQuadBikeC1Eih", "_ZN9CQuadBikeC2Eih",
     reinterpret_cast<void*>(&rec_QuadCtor), kM_cargen},
    {"_ZN13CMonsterTruckC1Eih", "_ZN13CMonsterTruckC2Eih",
     reinterpret_cast<void*>(&rec_MonsterCtor), kM_cargen},
    {"_ZN8CTrailerC1Eih", "_ZN8CTrailerC2Eih",
     reinterpret_cast<void*>(&rec_TrailerCtor), kM_cargen},
    {"_ZN6CTrainC1Eih", "_ZN6CTrainC2Eih",
     reinterpret_cast<void*>(&rec_TrainCtor), kM_cargen},
    {"_ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv",
     nullptr, reinterpret_cast<void*>(&rec_GetDistanceBase),
     kM_cargen},
    {"_ZN8CVehicle20SetCollisionLightingEh", nullptr,
     reinterpret_cast<void*>(&rec_SetCollisionLighting), kM_cargen},
    {"_ZN7CMatrix9SetRotateEfff", nullptr,
     reinterpret_cast<void*>(&rec_MatrixSetRotate), kM_cargen},
    {"_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
     nullptr, reinterpret_cast<void*>(&rec_FindNode), kM_cargen},
    {"_ZN8CVehicle19SetVehicleCreatedByEib", nullptr,
     reinterpret_cast<void*>(&rec_SetCreatedBy), kM_cargen},
    {"_ZN6CWorld3AddEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_WorldAdd), kM_cargen},
    {"_ZN8CCarCtrl34SetUpDriverAndPassengersForVehicleEP8CVehicleiibbi",
     nullptr, reinterpret_cast<void*>(&rec_SetUpDriver), kM_cargen},
    {"_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb", nullptr,
     reinterpret_cast<void*>(&rec_AddPed), kM_cargen},
    {"_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf11eWeaponType",
     nullptr, reinterpret_cast<void*>(&rec_AttachPed), kM_cargen},
    {"_ZN17CScriptsForBrains27CheckIfNewEntityNeedsScriptEP7CEntityaP13CPedGenerator",
     nullptr, reinterpret_cast<void*>(&rec_CheckScript), kM_cargen},
    {"_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi", nullptr,
     reinterpret_cast<void*>(&rec_SetClumpAlpha), kM_cargen},
    {"_ZN15CAEAudioUtility18GetPiecewiseLinearEfsPA2_f", nullptr,
     reinterpret_cast<void*>(&rec_Piecewise), kM_weather},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf", nullptr,
     reinterpret_cast<void*>(&rec_ResolveProb), kM_weather},
    {"_ZN8CAESound18StopSoundAndForgetEv", nullptr,
     reinterpret_cast<void*>(&rec_SoundStopForget), kM_weather},
    {"_ZN8CAESound9StopSoundEv", nullptr,
     reinterpret_cast<void*>(&rec_SoundStop), kM_ambient},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed),
     kM_weather | kM_explosion},
    {"_ZN7CVector9NormaliseEv", nullptr,
     reinterpret_cast<void*>(&rec_Normalise), kM_weather},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb",
     nullptr, reinterpret_cast<void*>(&rec_ProcessLOS), kM_weather},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_ambient},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr,
     reinterpret_cast<void*>(&rec_LoadBank), kM_ambient},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInitialise),
     kM_ambient},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestNewSound), kM_ambient},
    {"_ZN8CAESoundD1Ev", "_ZN8CAESoundD2Ev",
     reinterpret_cast<void*>(&rec_SoundDtor), kM_ambient},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_RandomRangeI), kM_ambient},
    {"_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical",
     nullptr, reinterpret_cast<void*>(&rec_ReportWeapon),
     kM_ambient},
    {"_Z7NvFOpenPKcS0_bb", nullptr,
     reinterpret_cast<void*>(&rec_NvFOpen), kM_dds},
    {"_Z7NvFReadPvmmS_", nullptr,
     reinterpret_cast<void*>(&rec_NvFRead), kM_dds},
    {"_Z8NvFClosePv", nullptr,
     reinterpret_cast<void*>(&rec_NvFClose), kM_dds},
    {"_Z12NVHHDDSAllocv", nullptr,
     reinterpret_cast<void*>(&rec_DdsAlloc), kM_dds},
    {"_Z16NVHHDDSAllocDataP12NVHHDDSImage", nullptr,
     reinterpret_cast<void*>(&rec_DdsAllocData), kM_dds},
    {"_Z11NVHHDDSFreeP12NVHHDDSImage", nullptr,
     reinterpret_cast<void*>(&rec_DdsFree), kM_dds},
    {"_Znam", nullptr, reinterpret_cast<void*>(&rec_NewArray),
     kM_dds},
    {"_ZdaPv", nullptr,
     reinterpret_cast<void*>(&rec_DeleteArray), kM_dds},
    {"_ZN5CRGBAC1Ehhhh", "_ZN5CRGBAC2Ehhhh",
     reinterpret_cast<void*>(&rec_RgbaCtor), kM_explosion},
    {"_ZN7CEntity17RegisterReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_RegisterRef), kM_explosion},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_CleanUpRef), kM_explosion},
    {"_ZN6CWorld16TriggerExplosionERK7CVectorffP7CEntityS4_bf",
     nullptr, reinterpret_cast<void*>(&rec_TriggerExplosion),
     kM_explosion},
    {"_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_FindGroundZ3D), kM_explosion},
    {"_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_", nullptr,
     reinterpret_cast<void*>(&rec_WaterNoWaves), kM_explosion},
    {"_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_ReportCrime), kM_explosion},
    {"_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
     nullptr, reinterpret_cast<void*>(&rec_CreateFxSystem),
     kM_explosion},
    {"_ZN10FxSystem_c11PlayAndKillEv", nullptr,
     reinterpret_cast<void*>(&rec_PlayAndKill), kM_explosion},
    {"_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah", nullptr,
     reinterpret_cast<void*>(&rec_StartFire), kM_explosion},
    {"_ZN7CCamera8CamShakeEffff", nullptr,
     reinterpret_cast<void*>(&rec_CamShake), kM_explosion},
    {"_ZN4CPad6GetPadEi", nullptr,
     reinterpret_cast<void*>(&rec_GetPad), kM_explosion},
    {"_ZN4CPad19StartShake_DistanceEshfff", nullptr,
     reinterpret_cast<void*>(&rec_StartShake), kM_explosion},
    {"_ZN10CGameLogic17IsCoopGameGoingOnEv", nullptr,
     reinterpret_cast<void*>(&rec_IsCoop),
     kM_explosion | kM_weaponfx},
    {"_ZN6CStats13IncrementStatEtf", nullptr,
     reinterpret_cast<void*>(&rec_IncrementStat), kM_explosion},
    {"_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
     nullptr, reinterpret_cast<void*>(&rec_AddShadow),
     kM_explosion},
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_InterestingAdd), kM_explosion},
    {"_ZN23CAEExplosionAudioEntity13AddAudioEventEiR7CVectorf",
     nullptr, reinterpret_cast<void*>(&rec_ExplosionAudio),
     kM_explosion},
    {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb", nullptr,
     reinterpret_cast<void*>(&rec_CalcScreen), kM_weaponfx},
    {"_ZN7CSprite32RenderOneXLUSprite_Rotate_AspectEfffffhhhsffh",
     nullptr, reinterpret_cast<void*>(&rec_RenderRotate),
     kM_weaponfx},
    {"_ZN7CSprite27RenderOneXLUSprite_TriangleEfffffffhhhsfh",
     nullptr, reinterpret_cast<void*>(&rec_RenderTriangle),
     kM_weaponfx},
    {"_ZN10CPlayerPed23GetWeaponRadiusOnScreenEv", nullptr,
     reinterpret_cast<void*>(&rec_WeaponRadius), kM_weaponfx},
    {"_ZN4CPed14GetWeaponSkillEv", nullptr,
     reinterpret_cast<void*>(&rec_WeaponSkill), kM_weaponfx},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", nullptr,
     reinterpret_cast<void*>(&rec_GetWeaponInfo), kM_weaponfx},
    {"_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_",
     nullptr, reinterpret_cast<void*>(&rec_FindNearest),
     kM_weaponfx},
    {"_ZN16CPlayerCrossHair6RenderEi", nullptr,
     reinterpret_cast<void*>(&rec_CrossHairRender), kM_weaponfx},
};

using HeatFn = void (*)(void*, void*, uint32_t, float);
using ImgFn = int32_t (*)(void*, void*, int32_t);
using CargenFn = void (*)(void*);
using WeatherFn = void (*)(void*, void*, int16_t);
using DdsFn = void* (*)(const char*, int32_t);
using AmbientFn = void (*)(void*);
using ExplosionFn = uint8_t (*)(void*, void*, int32_t, Vec3,
                                uint32_t, uint8_t, float, uint8_t);
using WeaponFxFn = void (*)();
using ExplSeedFn = void (*)();
using ExplTypeFn = int32_t (*)(uint8_t);
using ExplPosFn = Vec3* (*)(uint8_t);
using ExplByteFn = uint8_t (*)(uint8_t);
struct Fns {
    HeatFn heat[2];
    ImgFn img[2];
    CargenFn cargen[2];
    WeatherFn weather[2];
    DdsFn dds[2];
    AmbientFn ambient[2];
    ExplosionFn explosion[2];
    WeaponFxFn weaponfx[2];
    ExplSeedFn explSeed[2];
    ExplTypeFn explType[2];
    ExplPosFn explPos[2];
    ExplByteFn explCounter[2];
    ExplByteFn explSound[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN13FxEmitterBP_c14RenderHeatHazeEP8RwCamerajf",
                f.heat[0], f.heat[1]) ||
        !c.pair("_Z23_rwOpenGLImageSetRasterPvS_i", f.img[0],
                f.img[1]) ||
        !c.pair("_ZN13CCarGenerator20DoInternalProcessingEv",
                f.cargen[0], f.cargen[1]) ||
        !c.pair("_ZN21CAEWeatherAudioEntity16UpdateParametersEP8CAESounds",
                f.weather[0], f.weather[1]) ||
        !c.pair("_Z11NVHHDDSLoadPKci", f.dds[0], f.dds[1]) ||
        !c.pair("_ZN26CAEGlobalWeaponAudioEntity21ServiceAmbientGunFireEv",
                f.ambient[0], f.ambient[1]) ||
        !c.pair("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh",
                f.explosion[0], f.explosion[1]) ||
        !c.pair("_ZN14CWeaponEffects6RenderEv", f.weaponfx[0],
                f.weaponfx[1]) ||
        !c.pair("_ZN10CExplosion10InitialiseEv", f.explSeed[0],
                f.explSeed[1]) ||
        !c.pair("_ZN10CExplosion16GetExplosionTypeEh", f.explType[0],
                f.explType[1]) ||
        !c.pair("_ZN10CExplosion20GetExplosionPositionEh",
                f.explPos[0], f.explPos[1]) ||
        !c.pair("_ZN10CExplosion25GetExplosionActiveCounterEh",
                f.explCounter[0], f.explCounter[1]) ||
        !c.pair("_ZN10CExplosion22DoesExplosionMakeSoundEh",
                f.explSound[0], f.explSound[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.heat[side]);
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
                    (std::string("w90 slot GOT ") +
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
        const Global globals[] = {
            {"g_fxMan", "_Z7g_fxMan", (void*)F.fxMan,
             kM_heat | kM_explosion},
            {"_ZN6CMaths11ms_SinTableE", nullptr, (void*)F.sinTable,
             kM_heat},
            {"_ZN6CClock20ms_nGameClockHoursE", nullptr,
             (void*)&F.clockHour, kM_cargen},
            {"_ZN8CCarCtrl13NumParkedCarsE", nullptr,
             (void*)&F.numParked, kM_cargen},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs,
             kM_cargen | kM_ambient | kM_explosion | kM_weaponfx},
            {"_ZN6CTimer14m_FrameCounterE", nullptr,
             (void*)&F.frameCounter, kM_ambient},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
             (void*)F.modelInfoPtrs, kM_cargen | kM_explosion},
            {"_ZN10CStreaming16ms_aInfoForModelE", nullptr,
             (void*)F.streamingInfo, kM_cargen},
            {"_ZN11CPopulation23m_AppropriateLoadedCarsE", nullptr,
             (void*)F.loadedCars, kM_cargen},
            {"_ZN6CPools15ms_pVehiclePoolE", nullptr,
             (void*)&F.poolPtr, kM_cargen},
            {"ThePaths", "_Z8ThePaths", (void*)F.paths, kM_cargen},
            {"_ZN11CTheScripts16ScriptsForBrainsE", nullptr,
             (void*)F.scriptsBrains, kM_cargen},
            {"_ZN17CTheCarGenerators17CarGeneratorArrayE", nullptr,
             (void*)F.genArray, kM_cargen},
            {"_ZN17CTheCarGenerators21m_SpecialPlateHandlerE",
             nullptr, (void*)F.plateHandler, kM_cargen},
            {"TheCamera", "_Z9TheCamera", (void*)F.camera,
             kM_weather | kM_ambient | kM_explosion | kM_weaponfx},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_weather},
            {"_ZN8CWeather11WindClippedE", nullptr,
             (void*)&F.windClipped, kM_weather},
            {"_ZN8CWeather17LightningDurationE", nullptr,
             (void*)&F.lightningDuration, kM_weather},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE", nullptr,
             (void*)&F.volumesPtr, kM_weather},
            {"AEAudioHardware", "_Z15AEAudioHardware",
             (void*)F.audioHw, kM_ambient},
            {"AESoundManager", "_Z14AESoundManager",
             (void*)F.soundMgr, kM_ambient},
            {"AudioEngine", "_Z11AudioEngine", (void*)F.audioEngine,
             kM_ambient},
            {"_ZN8CWeather13WeatherRegionE", nullptr,
             (void*)&F.weatherRegion, kM_ambient},
            {"_ZN8CWeather12Foggyness_SFE", nullptr,
             (void*)&F.foggynessSf, kM_ambient},
            {"pFogHorn", "_Z8pFogHorn", (void*)&F.fogPtr,
             kM_ambient},
            {"pWaterfall", "_Z10pWaterfall", (void*)F.fallPtr,
             kM_ambient},
            {"NVLogDebug", "_Z10NVLogDebug", (void*)&F.logDebugPtr,
             kM_dds},
            {"NVLogWarn", "_Z9NVLogWarn", (void*)&F.logWarnPtr,
             kM_dds},
            {"NVLogError", "_Z10NVLogError", (void*)&F.logErrorPtr,
             kM_dds},
            {"_ZN6CWorld7PlayersE", nullptr, (void*)F.players,
             kM_explosion | kM_weaponfx},
            {"_ZN6CWorld13PlayerInFocusE", nullptr,
             (void*)&F.playerInFocus, kM_explosion},
            {"_ZN10CExplosion22m_ExplosionAudioEntityE", nullptr,
             (void*)F.explosionAudio, kM_explosion},
            {"g_InterestingEvents", "_Z19g_InterestingEvents",
             (void*)F.interesting, kM_explosion},
            {"gFireManager", "_Z12gFireManager", (void*)F.fireMgr,
             kM_explosion},
            {"gpShadowExplosionTex", "_Z20gpShadowExplosionTex",
             (void*)&F.shadowTexPtr, kM_explosion},
            {"gCrossHair", "_Z10gCrossHair", (void*)F.crossHair,
             kM_weaponfx},
            {"gpCrossHairTex", "_Z14gpCrossHairTex",
             (void*)&F.crossTexPtr, kM_weaponfx},
            {"gpCrossHairTexFlight", "_Z20gpCrossHairTexFlight",
             (void*)F.flightTexPtr, kM_weaponfx},
            {"RsGlobal", "_Z8RsGlobal", (void*)F.rsGlobal,
             kM_weaponfx},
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
                    (std::string("w90 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w90 GOT patch sink+global sisa-kecil");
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

} // namespace wave90

// ------------------------------------------------------------- cases
DT_TEST(wave90, w90_heat_haze,
        "_ZN13FxEmitterBP_c14RenderHeatHazeEP8RwCamerajf") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_heat)) return;
    auto seedParticles = [&](int side, int count) {
        Fixture& F = g_fix[side]; (void)F;
        for (int i = 0; i < 4; ++i)
            wr<void*>(F.fxBp, 0x18 + i * 8, F.fxTex[i]);
        wr<void*>(F.fxBp, 0x40, count ? (void*)F.particles[0]
                                       : nullptr);
        wr<void*>(F.fxBp, 0x48,
                  count ? (void*)F.particles[count - 1] : nullptr);
        wr<int32_t>(F.fxBp, 0x50, count);
        for (int i = 0; i < count; ++i) {
            unsigned char* p = F.particles[i];
            wr<void*>(p, 0x08,
                      i + 1 < count ? (void*)F.particles[i + 1]
                                    : nullptr);
            wr<float>(p, 0x10, 2.0f);  // life
            wr<float>(p, 0x14, 1.0f);  // currLife
            wr<float>(p, 0x18, 10.0f + i);
            wr<float>(p, 0x1C, 20.0f);
            wr<float>(p, 0x20, 30.0f);
            wr<float>(p, 0x24, 1.0f); // vel
            wr<float>(p, 0x28, 0.0f);
            wr<float>(p, 0x2C, 0.0f);
            wr<void*>(p, 0x30, F.fxSys);
            wr<uint8_t>(p, 0x3C, 0xFF); // multSize
            wr<uint8_t>(p, 0x3E, 128);  // randR
            wr<uint8_t>(p, 0x3F, 255);  // randG
            wr<uint8_t>(p, 0x42, 0xFF); // zRot
            wr<uint8_t>(p, 0x43, 0);    // localToSystem
            wr<float>(p, 0x44, 0.0f);   // currRot
        }
    };
    script(c, {"state count=0"}, {"RenderBegin", "RenderAddTri"},
           "w90 heat list kosong", [&](int side) {
               seedParticles(side, 0);
               f.heat[side](g_fix[side].fxBp, g_fix[side].fxCam, 7,
                            0.5f);
               dumpHeat();
           });
    script(c, {"RwRenderStateSet(12,imm1)",
               "RenderBegin(FXRASTER,null,1)", "RenderAddTri(",
               "RenderEnd()"},
           {"RwV3dNormalize", "GetCompositeMatrix"},
           "w90 heat kamera", [&](int side) {
               seedParticles(side, 1);
               g_pre.infoQ.set({0});
               f.heat[side](g_fix[side].fxBp, g_fix[side].fxCam, 0,
                            1.0f);
               dumpHeat();
           });
    script(c, {"RwV3dNormalize(", "currRot0=90.000000"},
           {"GetCompositeMatrix"}, "w90 heat dir-vel rotasi",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 1);
               wr<uint8_t>(F.particles[0], 0x42, 45); // rot 90
               wr<uint8_t>(F.particles[0], 0x3C, 128);
               g_pre.infoQ.set({1});
               f.heat[side](F.fxBp, F.fxCam, 0, 1.0f);
               dumpHeat();
           });
    script(c, {"RenderBegin(FXRASTER+0x48,null,1)",
               "RenderEnd()"},
           {"RwV3dNormalize"}, "w90 heat flat anim ganti raster",
           [&](int side) {
               seedParticles(side, 2);
               g_pre.infoQ.set({3, 4});
               f.heat[side](g_fix[side].fxBp, g_fix[side].fxCam, 0,
                            1.0f);
               dumpHeat();
           });
    script(c, {"GetCompositeMatrix(FXSYS,",
               "RwV3dTransformPoints(1,", "currRot0=270.000000"},
           {}, "w90 heat local dirVec rotasi negatif",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 1);
               wr<uint8_t>(F.particles[0], 0x43, 1);
               wr<float>(F.particles[0], 0x44, -90.0f);
               g_pre.infoQ.set({2});
               f.heat[side](F.fxBp, F.fxCam, 0, 1.0f);
               dumpHeat();
           });
    script(c, {"RenderBegin(null,null,1)", "RenderAddTri("},
           {}, "w90 heat anim asing tekstur null",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedParticles(side, 2);
               wr<void*>(F.fxTex[0], 0, nullptr); // raster null
               g_pre.infoQ.set({6, 5});
               f.heat[side](F.fxBp, F.fxCam, 0, 1.0f);
               dumpHeat();
           });
    script(c, {"RenderBegin(FXRASTER+0xd8,null,1)"}, {},
           "w90 heat anim tex4", [&](int side) {
               seedParticles(side, 1);
               g_pre.infoQ.set({7});
               f.heat[side](g_fix[side].fxBp, g_fix[side].fxCam, 0,
                            1.0f);
               dumpHeat();
           });
}

DT_TEST(wave90, w90_img_raster, "_Z23_rwOpenGLImageSetRasterPvS_i") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_img)) return;
    auto seedImg = [&](int side, int32_t iw, int32_t ih,
                       int32_t depth, int32_t rw, int32_t rh,
                       uint8_t cFormat, uint16_t priv) {
        Fixture& F = g_fix[side]; (void)F;
        wr<int32_t>(F.image, 0x04, iw);
        wr<int32_t>(F.image, 0x08, ih);
        wr<int32_t>(F.image, 0x0C, depth);
        wr<int32_t>(F.image, 0x10, 64); // stride
        wr<int32_t>(F.raster, 0x18, rw);
        wr<int32_t>(F.raster, 0x1C, rh);
        wr<int32_t>(F.raster, 0x20, depth);
        wr<int32_t>(F.raster, 0x24, 64);
        F.raster[0x2E] = cFormat;
        wr<uint16_t>(F.raster, 0x40, priv);
    };
    script(c, {"state ret=0"}, {"RwRasterLock"},
           "w90 img pixels null", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 32, 4, 2, 0x05, 0);
               wr<void*>(F.image, 0x18, nullptr);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"state ret=0"}, {"RwRasterLock"},
           "w90 img kekecilan", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 2, 2, 32, 4, 2, 0x05, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"state ret=0"}, {"RwRasterLock"},
           "w90 img depth gate", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 8, 4, 2, 0x05, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
               seedImg(side, 4, 2, 4, 4, 2, 0x25, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"RwRasterLock(RASTER,0,2)->null", "state ret=0"},
           {"RwRasterUnlock"}, "w90 img lock gagal",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 32, 4, 2, 0x05, 0);
               g_pre.lockQ.set({0});
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"RwRasterLock(RASTER,0,2)->RASPIXELS",
               "RwRasterUnlock(RASTER)", "state ret=1"},
           {"RwRasterUnlockPalette", "_rwerror"}, "w90 img 8888",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 32, 4, 2, 0x05, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"state ret=1"}, {"_rwerror"}, "w90 img 888",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 32, 4, 2, 0x06, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"RwRasterUnlockPalette(RASTER)", "state ret=1"},
           {"_rwerror"}, "w90 img pal8 expand depth32",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 32, 4, 2, 0x25, 0);
               for (int i = 0; i < 8; ++i) F.rasPixels[i] = (uint8_t)i;
               dumpImage(f.img[side](F.image, F.raster, 0));
               seedImg(side, 4, 2, 32, 4, 2, 0x46, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"state ret=1"}, {"_rwerror"},
           "w90 img pal palette indeks", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 8, 4, 2, 0x26, 0);
               for (int i = 0; i < 8; ++i)
                   F.rasPixels[i] = (uint8_t)(i + 2);
               dumpImage(f.img[side](F.image, F.raster, 0));
               seedImg(side, 4, 2, 4, 4, 2, 0x45, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"_rwerror(-2147483640)", "RwErrorSet(plugin=0",
               "state ret=1"},
           {}, "w90 img error depth", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 16, 4, 2, 0x25, 0);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
    script(c, {"_rwerror(-2147483635)", "state ret=1"}, {},
           "w90 img error format priv tanpa lock",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedImg(side, 4, 2, 32, 4, 2, 0x07, 0x2);
               dumpImage(f.img[side](F.image, F.raster, 0));
               seedImg(side, 4, 2, 8, 4, 2, 0x25, 0x2);
               dumpImage(f.img[side](F.image, F.raster, 0));
           });
}

DT_TEST(wave90, w90_cargen,
        "_ZN13CCarGenerator20DoInternalProcessingEv") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_cargen)) return;
    auto genPtr = [&](int side) {
        return g_fix[side].genArray + 0x40;
    };
    auto seedGen = [&](int side, int16_t model, int32_t vehType) {
        Fixture& F = g_fix[side]; (void)F;
        unsigned char* gen = genPtr(side);
        wr<int16_t>(gen, 0x00, model);
        gen[0x02] = 0xFF;
        gen[0x03] = 0xFF;
        wr<int16_t>(gen, 0x04, 80);  // x=10
        wr<int16_t>(gen, 0x06, 160); // y=20
        wr<int16_t>(gen, 0x08, 40);  // z=5
        gen[0x0A] = 64;              // rot
        gen[0x0B] = 50;              // alarm %
        gen[0x0C] = 50;              // locked %
        gen[0x0D] = 0;
        wr<uint32_t>(gen, 0x14, 9000);
        wr<int16_t>(gen, 0x18, -1);
        wr<uint16_t>(gen, 0x1A, 3);
        wr<int32_t>(F.modelInfo, 0x6C, vehType);
        F.modelInfo[0x7D] = 0;
        wr<void*>(F.modelInfo, 0x50, nullptr);
        for (int i = 0; i < 1024; ++i)
            F.streamingInfo[i * 0x14 + 0x10] = 1;
    };
    script(c, {"state gen model=411"}, {"RequestModel"},
           "w90 cargen gate populasi", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 411, 0);
               F.clockHour = 12;
               F.numParked = 5;
               f.cargen[side](genPtr(side));
               F.clockHour = 2;
               F.numParked = 10;
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"FindObjectsKindaColliding(", "nextGen=9004"},
           {"RequestModel"}, "w90 cargen blockage",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 411, 0);
               g_pre.collideQ.set({1});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CStreaming::RequestModel(411,8)"},
           {"CVehicle::operator new"}, "w90 cargen belum load",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 411, 0);
               F.streamingInfo[411 * 0x14 + 0x10] = 0;
               g_pre.collideQ.set({0});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"PickRandomCar(LOADEDCARS,1,1)->412",
               "state gen model=-1"},
           {"CVehicle::operator new"},
           "w90 cargen random inList lebar", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, -1, 0);
               F.modelInfo[0x7D] = 5;
               g_pre.pickQ.set({412});
               f.cargen[side](genPtr(side));
               // Terlalu lebar: box y span > 8.
               seedGen(side, -1, 0);
               wr<float>(F.colModel, 0x10, 20.0f);
               g_pre.pickQ.set({412});
               f.cargen[side](genPtr(side));
               // Pick gagal.
               seedGen(side, -1, 0);
               g_pre.pickQ.set({-1});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CSpecialPlateHandler::Find(PLATEHANDLER,2)",
               "CVehicleModelInfo::SetCustomCarPlateText(MODELINFO,"
               "\"PLATE90\")",
               "CAutomobile::CAutomobile(VEHSTORAGE+0xc68,411,3,1)",
               "CEntity::SetIsStatic[vtable5](VEHSTORAGE+0xc68,0)",
               "CWorld::Add(VEHSTORAGE+0xc68)", "latest=322",
               "count=2"},
           {"FindNodeClosestToCoors"}, "w90 cargen spawn automobile",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 411, 0);
               unsigned char* gen = genPtr(side);
               gen[0x02] = 7;
               gen[0x03] = 8;
               wr<void*>(F.modelInfo, 0x50, F.other);
               g_pre.collideQ.set({0});
               g_pre.vertQ.set({1});
               g_pre.plateQ.set({1});
               g_pre.distQ.set({500, 500});
               g_pre.randQ.set({0, 0xFFFF});
               f.cargen[side](gen);
               dumpCargen();
           });
    script(c, {"CBike::CBike(VEHSTORAGE+0xc68,463,3)",
               "bikeFlags=176", "remap=11/22"},
           {}, "w90 cargen spawn bike mat null remap baca",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, -463, 9);
               g_pre.ctorMat = 0;
               g_pre.collideQ.set({0});
               g_pre.vertQ.set({1});
               g_pre.plateQ.set({0});
               g_pre.distQ.set({250, 250});
               g_pre.randQ.set({0xFFFF, 0xFFFF});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CBoat::CBoat(VEHSTORAGE+0xc68,430,3)",
               "CWorld::FindGroundZForCoord(10.000000,20.000000)"},
           {"ProcessVerticalLine"}, "w90 cargen boat ground",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 430, 5);
               wr<int16_t>(genPtr(side), 0x08, -1600); // z=-200
               g_pre.collideQ.set({0});
               g_pre.boatQ.set({1});
               g_pre.distQ.set({100});
               g_pre.randQ.set({0xFFFF, 0xFFFF});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CHeli::CHeli(VEHSTORAGE+0xc68,447,3)",
               "CPlane::CPlane(VEHSTORAGE+0xc68,460,3)"},
           {"ProcessVerticalLine"}, "w90 cargen heli plane",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 447, 3);
               g_pre.collideQ.set({0});
               g_pre.boatQ.set({0});
               g_pre.distQ.set({100});
               g_pre.randQ.set({0xFFFF, 0xFFFF});
               f.cargen[side](genPtr(side));
               seedGen(side, 460, 4);
               g_pre.collideQ.set({0});
               g_pre.boatQ.set({0});
               g_pre.distQ.set({100});
               g_pre.randQ.set({0xFFFF, 0xFFFF});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CTrain::CTrain(VEHSTORAGE+0xc68,531,3)",
               "CVehicle::SetVehicleCreatedBy(VEHSTORAGE+0xc68,1,0)",
               "CCarCtrl::SetUpDriverAndPassengersForVehicle(",
               "cruise=7", "mission=1"},
           {}, "w90 cargen kereta misi", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 531, 6);
               // Node region 3 index 2, link 1 -> adj region 4.
               wr<void*>(F.paths, 0x1008 + 3 * 8, F.pathNodes);
               wr<void*>(F.paths, 0x1008 + 4 * 8, F.pathNodes);
               wr<void*>(F.paths, 0x1488 + 3 * 8, F.adjNodes);
               unsigned char* node = F.pathNodes + 2 * 0x28;
               wr<int16_t>(node, 0x18, 1);
               node[0x20] = 1;
               wr<uint16_t>(F.adjNodes, 4, 4);
               wr<uint16_t>(F.adjNodes, 6, 0);
               g_pre.collideQ.set({0});
               g_pre.boatQ.set({0});
               g_pre.vertQ.set({1});
               g_pre.plateQ.set({0});
               g_pre.distQ.set({500, 500});
               g_pre.nodeQ.set({3 | (2 << 16)});
               g_pre.randQ.set({0xFFFF, 0xFFFF});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CWorld::Add(VEHSTORAGE+0xc68)", "cruise=0"},
           {"SetVehicleCreatedBy"}, "w90 cargen kereta node gagal",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 532, 6);
               g_pre.collideQ.set({0});
               g_pre.boatQ.set({0});
               g_pre.vertQ.set({1});
               g_pre.plateQ.set({0});
               g_pre.distQ.set({500, 500});
               g_pre.nodeQ.set({0xFFFF});
               g_pre.randQ.set({0xFFFF, 0xFFFF});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CStreaming::RequestModel(588,8)",
               "CStreaming::RequestModel(168,8)",
               "CPopulation::AddPed(4,168,",
               "CPed::AttachPedToEntity(SPAWNPED,",
               "CScriptsForBrains::CheckIfNewEntityNeedsScript("},
           {}, "w90 cargen special588", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 588, 0);
               g_pre.collideQ.set({0});
               g_pre.boatQ.set({0});
               g_pre.vertQ.set({1});
               g_pre.plateQ.set({0});
               g_pre.distQ.set({500, 500});
               g_pre.addPedQ.set({1});
               g_pre.randQ.set({0xFFFF, 0xFFFF});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CStreaming::RequestModel(168,8)"},
           {"CVehicle::operator new"},
           "w90 cargen 588 pasangan belum load", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 588, 0);
               F.streamingInfo[168 * 0x14 + 0x10] = 0;
               g_pre.collideQ.set({0});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
    script(c, {"CWorld::ProcessVerticalLine("},
           {"CVehicle::operator new"}, "w90 cargen vertical gagal",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedGen(side, 411, 0);
               genPtr(side)[0x0D] = 0x10; // ignore population
               F.numParked = 99;
               g_pre.collideQ.set({0});
               g_pre.boatQ.set({0});
               g_pre.vertQ.set({0});
               f.cargen[side](genPtr(side));
               dumpCargen();
           });
}

DT_TEST(wave90, w90_weather_upd,
        "_ZN21CAEWeatherAudioEntity16UpdateParametersEP8CAESounds") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_weather)) return;
    auto seedSound = [&](int side, int32_t event, float vol,
                         float freq) {
        Fixture& F = g_fix[side]; (void)F;
        wr<int32_t>(F.sound, 0x18, event);
        wr<float>(F.sound, 0x20, vol);
        wr<float>(F.sound, 0x28, freq);
        wr<float>(F.sound, 0x30, -0.906f);
        wr<float>(F.sound, 0x34, 0.423f);
        wr<float>(F.sound, 0x38, 0.0f);
    };
    // Urutan skrip = urutan statik angin/residue kedua sisi.
    script(c, {"state sound event=99"}, {"GetPiecewiseLinear"},
           "w90 weather gate", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedSound(side, 1, -10.0f, 1.0f);
               f.weather[side](F.weatherEnt, F.sound, 0);
               seedSound(side, 99, -10.0f, 1.0f);
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
           });
    script(c, {"state sound event=1"}, {"StopSoundAndForget"},
           "w90 weather thunder ramp", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.lightningDuration = 0; // ramp 500, rampEnd 600
               seedSound(side, 1, -10.0f, 1.0f);
               f.weather[side](F.weatherEnt, F.sound, 300);
               dumpSound();
               F.lightningDuration = 20; // ramp 0, rampEnd 100
               seedSound(side, 1, -10.0f, 1.0f);
               f.weather[side](F.weatherEnt, F.sound, 300);
               dumpSound();
               seedSound(side, 1, -10.0f, 1.0f);
               f.weather[side](F.weatherEnt, F.sound, 301);
               dumpSound();
           });
    script(c, {"GetPiecewiseLinear(0.100000,3)",
               "ResolveProbability(0.070000)->0"},
           {"StopSoundAndForget"}, "w90 weather wind outdoor",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.windClipped = 0.5f;
               seedSound(side, 4, -40.0f, 1.0f);
               g_pre.probQ.set({0});
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
               seedSound(side, 5, -20.0f, 1.0f);
               g_pre.probQ.set({1}); // toggle sbWindOffset
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
           });
    script(c, {"CAESound::StopSoundAndForget(SOUND)"}, {},
           "w90 weather wind indoor", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.currArea = 1;
               F.windClipped = 1.0f;
               seedSound(side, 4, -49.8f, 1.0f);
               g_pre.probQ.set({0});
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
               seedSound(side, 4, -50.0f, 1.0f);
               g_pre.probQ.set({0});
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
               F.currArea = 0;
           });
    script(c, {"CAESound::StopSoundAndForget(SOUND)"},
           {"ProcessLineOfSight"}, "w90 weather city indoor",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.currArea = 1;
               seedSound(side, 3, -50.0f, 1.0f);
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
               F.currArea = 0;
           });
    script(c, {"CWorld::ProcessLineOfSight(", "freq=1.000000"},
           {}, "w90 weather city los miss", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedSound(side, 3, -20.0f, 1.0f);
               g_pre.playerQ.set({1});
               g_pre.losQ.set({0});
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
           });
    script(c, {"CVector::Normalise()->"}, {},
           "w90 weather city los hit boost residue",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               // Kamera tanpa mat: heading 0, pos inline.
               wr<void*>(F.camera, 0x18, nullptr);
               wr<float>(F.camera, 0x08, 100.0f);
               wr<float>(F.camera, 0x0C, 200.0f);
               wr<float>(F.camera, 0x10, 50.0f);
               wr<float>(F.camera, 0x14, 0.0f);
               g_pre.colPos = Vec3{103.0f, 200.0f, 48.0f};
               seedSound(side, 3, -20.0f, 1.0f);
               g_pre.playerQ.set({1});
               g_pre.losQ.set({1});
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
               // Hit entity sama: boost 0, residue memudar.
               seedSound(side, 3, -5.0f, 1.0f);
               g_pre.playerQ.set({1});
               g_pre.losQ.set({1});
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
               // Sisi kanan (pos bukan kiri), player null.
               wr<float>(F.sound, 0x30, 0.906f);
               seedSound(side, 3, -20.0f, 1.0f);
               wr<float>(F.sound, 0x30, 0.906f);
               g_pre.playerQ.set({0});
               g_pre.losQ.set({0});
               f.weather[side](F.weatherEnt, F.sound, 100);
               dumpSound();
           });
}

DT_TEST(wave90, w90_ambient_gun,
        "_ZN26CAEGlobalWeaponAudioEntity21ServiceAmbientGunFireEv") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_ambient)) return;
    auto camPos = [&](int side, float x, float y, float z) {
        float* km = reinterpret_cast<float*>(g_fix[side].camMat);
        km[12] = x; km[13] = y; km[14] = z;
    };
    // Urutan skrip = urutan State statik kedua sisi.
    script(c, {"CAESoundManager::RequestNewSound(SOUNDMGR,STACK",
               "fallPtr=FALLSOUND/FALLSOUND+0xc8/FALLSOUND+0x190"},
           {"ReportWeaponEvent"}, "w90 ambient waterfall start",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.weatherRegion = 3;
               camPos(side, 0.0f, 0.0f, 0.0f);
               f.ambient[side](F.globalEnt); // jauh
               camPos(side, 2085.8f, 1905.5f, 11.3f);
               g_pre.bankQ.set({0});
               f.ambient[side](F.globalEnt); // bank belum load
               F.fallPtr[0] = F.fallSound[0];
               g_pre.bankQ.set({1});
               f.ambient[side](F.globalEnt); // pointer terisi
               F.fallPtr[0] = nullptr;
               g_pre.bankQ.set({1});
               g_pre.requestQ.set({2, 3, 4});
               f.ambient[side](F.globalEnt); // -> State 5
               dumpAmbient();
           });
    script(c, {"CAESound::StopSound(FALLSOUND)",
               "CAESound::StopSound(FALLSOUND+0x190)"},
           {"RequestNewSound"}, "w90 ambient waterfall stop",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.weatherRegion = 3;
               camPos(side, 2085.8f, 1905.5f, 11.3f);
               F.fallPtr[0] = F.fallSound[0];
               F.fallPtr[1] = F.fallSound[1];
               F.fallPtr[2] = F.fallSound[2];
               f.ambient[side](F.globalEnt); // dekat, tetap
               F.weatherRegion = 1;
               f.ambient[side](F.globalEnt); // stop -> State 0
               dumpAmbient();
           });
    script(c, {"fogPtr=FOGSOUND"}, {"ReportWeaponEvent"},
           "w90 ambient foghorn start", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.weatherRegion = 4;
               f.ambient[side](F.globalEnt);
               F.weatherRegion = 2;
               F.foggynessSf = 0.4f;
               f.ambient[side](F.globalEnt);
               F.foggynessSf = 1.0f;
               F.frameCounter = 1;
               f.ambient[side](F.globalEnt);
               F.frameCounter = 0;
               camPos(side, 0.0f, 0.0f, 0.0f);
               f.ambient[side](F.globalEnt); // jauh
               camPos(side, -2683.0f, 1445.0f, 37.0f);
               g_pre.bankQ.set({0});
               f.ambient[side](F.globalEnt);
               F.fogPtr = F.fogSound;
               g_pre.bankQ.set({1});
               f.ambient[side](F.globalEnt);
               F.fogPtr = nullptr;
               F.timerMs = 10000;
               g_pre.bankQ.set({1});
               g_pre.requestQ.set({1});
               f.ambient[side](F.globalEnt); // -> State 2
               dumpAmbient();
           });
    script(c, {"CAESound::StopSound(FOGSOUND)"},
           {"RequestNewSound"}, "w90 ambient foghorn jeda",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.fogPtr = F.fogSound;
               F.timerMs = 15000;
               f.ambient[side](F.globalEnt); // belum lewat
               F.timerMs = 15001;
               f.ambient[side](F.globalEnt); // stop -> State 3
               dumpAmbient();
           });
    script(c, {"fogPtr=FOGSOUND"}, {}, "w90 ambient foghorn kedua",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.timerMs = 16500;
               f.ambient[side](F.globalEnt); // belum lewat
               F.timerMs = 16501;
               g_pre.bankQ.set({1});
               g_pre.requestQ.set({1});
               f.ambient[side](F.globalEnt); // -> State 4
               dumpAmbient();
           });
    script(c, {"CAESound::StopSound(FOGSOUND)"}, {},
           "w90 ambient foghorn selesai", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.fogPtr = F.fogSound;
               F.timerMs = 21501;
               f.ambient[side](F.globalEnt);
               F.timerMs = 21502;
               f.ambient[side](F.globalEnt); // -> State 0
               dumpAmbient();
           });
    script(c, {"GetRandomNumberInRange(0,1)->0",
               "GetRandomNumberInRange(4,14)->4",
               "GetRandomNumberInRange(90,350)->90"},
           {"ReportWeaponEvent"}, "w90 ambient gunfire pick",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.weatherRegion = 1;
               F.frameCounter = 1;
               f.ambient[side](F.globalEnt); // gate frame
               F.frameCounter = 0;
               camPos(side, 0.0f, 0.0f, 10.0f);
               g_pre.randQ.set({0, 0});
               g_pre.rangeQ.set({0, 4, 90});
               f.ambient[side](F.globalEnt); // -> State 1
               dumpAmbient();
           });
    script(c, {"CAudioEngine::ReportWeaponEvent(AUDIOENGINE,145,30,"
               "GUNPHYS)"},
           {}, "w90 ambient gunfire tembakan repick",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               wr<float>(F.gunPhysical, 0x08, 40.0f);
               wr<float>(F.gunPhysical, 0x0C, 0.0f);
               wr<float>(F.gunPhysical, 0x10, 10.0f);
               g_pre.playerCoors = Vec3{0.0f, 0.0f, 0.0f};
               F.timerMs = 16550; // LastTime 16501 + delay 90
               f.ambient[side](F.globalEnt);
               F.timerMs = 16600;
               g_pre.rangeQ.set({100});
               f.ambient[side](F.globalEnt); // shots 4->3
               F.timerMs = 16701;
               g_pre.rangeQ.set({100, 100});
               f.ambient[side](F.globalEnt); // shots 3->2
               F.timerMs = 16802;
               f.ambient[side](F.globalEnt); // shots 2->1
               F.timerMs = 16903;
               g_pre.randQ.set({0});
               g_pre.rangeQ.set({1, 2, 500});
               f.ambient[side](F.globalEnt); // shots 0, repick
               dumpAmbient();
           });
    script(c, {"CAudioEngine::ReportWeaponEvent(AUDIOENGINE,145,22,"
               "GUNPHYS)"},
           {}, "w90 ambient gunfire dekat berhenti",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               wr<float>(F.gunPhysical, 0x08, 40.0f);
               wr<float>(F.gunPhysical, 0x0C, 0.0f);
               wr<float>(F.gunPhysical, 0x10, 10.0f);
               g_pre.playerCoors = Vec3{0.0f, 0.0f, 0.0f};
               F.timerMs = 17404; // 16903 + 500
               g_pre.rangeQ.set({600});
               f.ambient[side](F.globalEnt); // shots 2->1
               F.timerMs = 18005;
               g_pre.playerCoors = Vec3{40.0f, 0.0f, 10.0f};
               f.ambient[side](F.globalEnt); // dekat -> State 0
               dumpAmbient();
           });
    script(c, {"GetRandomNumberInRange(0,1)->1"}, {},
           "w90 ambient gunfire siklus persen stop",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.weatherRegion = 1;
               F.frameCounter = 0;
               camPos(side, 0.0f, 0.0f, 10.0f);
               g_pre.randQ.set({0, 0});
               g_pre.rangeQ.set({1, 2, 500});
               f.ambient[side](F.globalEnt); // -> State 1
               wr<float>(F.gunPhysical, 0x08, 40.0f);
               wr<float>(F.gunPhysical, 0x0C, 0.0f);
               wr<float>(F.gunPhysical, 0x10, 10.0f);
               g_pre.playerCoors = Vec3{0.0f, 0.0f, 0.0f};
               F.timerMs = 18506; // 18005 + 500
               g_pre.rangeQ.set({600});
               f.ambient[side](F.globalEnt); // shots 2->1
               F.timerMs = 19107;
               g_pre.randQ.set({0xFFFF});
               f.ambient[side](F.globalEnt); // persen 100 -> 0
               dumpAmbient();
           });
}

DT_TEST(wave90, w90_dds_load, "_Z11NVHHDDSLoadPKci") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_dds)) return;
    auto buildDds = [&](uint32_t flags, uint32_t height,
                        uint32_t width, uint32_t pitch,
                        uint32_t depth, uint32_t mips,
                        uint32_t pfFlags, uint32_t fourcc,
                        uint32_t bitCount, uint32_t maskR,
                        uint32_t maskG, uint32_t maskB,
                        uint32_t maskA, uint32_t caps2,
                        size_t dataBytes) {
        std::vector<unsigned char> bytes(128 + dataBytes, 0);
        auto put32 = [&](size_t off, uint32_t v) {
            std::memcpy(bytes.data() + off, &v, 4);
        };
        std::memcpy(bytes.data(), "DDS ", 4);
        // header[124] mulai offset 4; field header+X = file 4+X.
        put32(4 + 4, flags);
        put32(4 + 8, height);
        put32(4 + 12, width);
        put32(4 + 16, pitch);
        put32(4 + 20, depth);
        put32(4 + 24, mips);
        put32(4 + 76, pfFlags);
        put32(4 + 80, fourcc);
        put32(4 + 84, bitCount);
        put32(4 + 88, maskR);
        put32(4 + 92, maskG);
        put32(4 + 96, maskB);
        put32(4 + 100, maskA);
        put32(4 + 108, caps2);
        for (size_t i = 0; i < dataBytes; ++i)
            bytes[128 + i] = (unsigned char)(i * 5 + 1);
        g_pre.streamBytes = bytes;
    };
    script(c, {"NVLogWarn(\"NVHHDDSLoad\"", "state ret=null"},
           {"NvFRead"}, "w90 dds open gagal", [&](int side) {
               g_pre.openQ.set({0});
               dumpDds(f.dds[side]("missing.dds", 0));
           });
    script(c, {"NVLogError(\"NVHHDDSLoad\"", "state ret=null"},
           {"NVHHDDSAlloc"}, "w90 dds magic salah",
           [&](int side) {
               buildDds(0, 4, 4, 0, 0, 1, 0x4, 0x31545844, 0, 0, 0,
                        0, 0, 0, 64);
               g_pre.streamBytes[0] = 'X';
               dumpDds(f.dds[side]("bad.dds", 0));
           });
    script(c, {"NVHHDDSFree(DDSIMAGE)", "state ret=null"}, {},
           "w90 dds cubemap volume fourcc", [&](int side) {
               buildDds(0, 4, 4, 0, 0, 1, 0x4, 0x31545844, 0, 0, 0,
                        0, 0, 0x200, 64);
               dumpDds(f.dds[side]("cube.dds", 0));
               buildDds(0, 4, 4, 0, 2, 1, 0x4, 0x31545844, 0, 0, 0,
                        0, 0, 0x200000, 64);
               dumpDds(f.dds[side]("vol.dds", 0));
               buildDds(0, 4, 4, 0, 0, 1, 0x4, 0x12345678, 0, 0, 0,
                        0, 0, 0, 64);
               dumpDds(f.dds[side]("fourcc.dds", 0));
           });
    script(c, {"state ret=DDSIMAGE", "format=33777"},
           {"NVHHDDSFree"}, "w90 dds dxt1 flip",
           [&](int side) {
               // flags tanpa mip/pitch: originFlag=1, flip=0
               // memicu flipVertical.
               buildDds(0, 8, 8, 0, 0, 1, 0x4, 0x31545844, 0, 0, 0,
                        0, 0, 0, 64);
               dumpDds(f.dds[side]("dxt1.dds", 0));
               buildDds(0x80000, 4, 4, 0, 0, 1, 0x4, 0x33545844, 0,
                        0, 0, 0, 0, 0, 64);
               dumpDds(f.dds[side]("dxt3.dds", 1));
               buildDds(0x80000, 4, 4, 0, 0, 1, 0x4, 0x35545844, 0,
                        0, 0, 0, 0, 0, 64);
               dumpDds(f.dds[side]("dxt5.dds", 0));
           });
    script(c, {"state ret=DDSIMAGE", "bpp=4"}, {"NVHHDDSFree"},
           "w90 dds 32bpp swapRB", [&](int side) {
               buildDds(0x80000, 2, 4, 0, 0, 1, 0, 0, 32, 0xff0000,
                        0xff00, 0xff, 0xff000000u, 0, 64);
               dumpDds(f.dds[side]("rgba.dds", 0));
               buildDds(0x80000, 2, 4, 0, 0, 1, 0, 0, 32, 0xff,
                        0xff00, 0xff0000, 0xff000000u, 0, 64);
               dumpDds(f.dds[side]("bgra.dds", 0));
           });
    script(c, {"state ret=DDSIMAGE"}, {"NVHHDDSFree"},
           "w90 dds 8bpp 16bpp", [&](int side) {
               buildDds(0x80000, 2, 4, 0, 0, 1, 0, 0, 8, 0xff, 0, 0,
                        0, 0, 64);
               dumpDds(f.dds[side]("lum.dds", 0));
               buildDds(0x80000, 2, 4, 0, 0, 1, 0, 0, 8, 0, 0, 0,
                        0xff, 0, 64);
               dumpDds(f.dds[side]("alpha.dds", 0));
               buildDds(0x80000, 2, 4, 0, 0, 1, 0, 0, 16, 0xf800,
                        0x7e0, 0x1f, 0, 0, 64);
               dumpDds(f.dds[side]("565.dds", 0));
               buildDds(0x80000, 2, 4, 0, 0, 1, 0, 0, 16, 0xff,
                        0xff, 0xff, 0xff00, 0, 64);
               dumpDds(f.dds[side]("la.dds", 0));
           });
    script(c, {"state ret=null", "NVHHDDSFree(DDSIMAGE)"}, {},
           "w90 dds tak didukung mip alloc gagal",
           [&](int side) {
               buildDds(0x80000, 2, 4, 0, 0, 1, 0, 0, 24, 0, 0, 0,
                        0, 0, 64);
               dumpDds(f.dds[side]("24.dds", 0));
               buildDds(0x80000 | 0x20000, 4, 4, 0, 0, 17, 0x4,
                        0x31545844, 0, 0, 0, 0, 0, 0, 64);
               dumpDds(f.dds[side]("mips.dds", 0));
               buildDds(0x80000, 4, 4, 0, 0, 1, 0x4, 0x31545844, 0,
                        0, 0, 0, 0, 0, 64);
               g_pre.allocDataQ.set({1});
               dumpDds(f.dds[side]("alloc.dds", 0));
           });
    script(c, {"state ret=DDSIMAGE", "cubemap=1", "mips=2"}, {},
           "w90 dds cubemap lengkap mip", [&](int side) {
               buildDds(0x80000 | 0x20000, 4, 4, 0, 0, 2, 0x4,
                        0x31545844, 0, 0, 0, 0, 0, 0x200 | 0xfc00,
                        512);
               dumpDds(f.dds[side]("cube6.dds", 1));
           });
}

DT_TEST(wave90, w90_explosion,
        "_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_explosion)) return;
    auto dumpSlots = [&](int side) {
        std::string s = "slots";
        for (int i = 0; i < 16; ++i) {
            Vec3* pos = f.explPos[side]((uint8_t)i);
            s += " [" + num(i) + " type=" +
                 num(f.explType[side]((uint8_t)i)) + " pos=" +
                 vnum3(*pos) + " counter=" +
                 num(f.explCounter[side]((uint8_t)i)) + " sound=" +
                 num(f.explSound[side]((uint8_t)i)) + "]";
        }
        Fixture& F = g_fix[side]; (void)F;
        s += " playerField=" +
             num(rd<int32_t>(F.players, 0x17C)) + "/" +
             fnum(rd<float>(F.players, 0x184));
        out(s);
    };
    auto randPattern = [&](int n) {
        std::vector<long long> v;
        for (int i = 0; i < n; ++i)
            v.push_back((i * 2654435761ll) & 0x3FFFFFFF);
        g_pre.randQ.set(v);
    };
    script(c, {"FxManager_c::CreateFxSystem(FXMAN,"
               "\"explosion_small\"",
               "CAEExplosionAudioEntity::AddAudioEvent(EXPLAUDIO,"
               "129,",
               "CWorld::TriggerExplosion(", "ret=1"},
           {"ReportCrime"}, "w90 explosion grenade creator",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               randPattern(64);
               g_pre.playerQ.set({0});
               g_pre.fxQ.set({1});
               g_pre.coopQ.set({0});
               uint8_t ret = f.explosion[side](
                   F.explodingEnt, F.ownerEnt, 0,
                   Vec3{10.0f, 20.0f, 5.0f}, 0, 1, -1.0f, 1);
               out("ret=" + num(ret));
               dumpSlots(side);
           });
    script(c, {"\"explosion_small\"", "ret=1"},
           {"TriggerExplosion"}, "w90 explosion small tanpa creator",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               randPattern(64);
               g_pre.playerQ.set({0});
               g_pre.fxQ.set({0}); // fx gagal: tanpa audio
               g_pre.coopQ.set({1});
               uint8_t ret = f.explosion[side](
                   nullptr, nullptr, 11, Vec3{1.0f, 2.0f, 3.0f},
                   500, 1, 2.0f, 1);
               out("ret=" + num(ret));
               dumpSlots(side);
           });
    script(c, {"CWorld::TriggerExplosion(", "ret=1"}, {},
           "w90 explosion rocket weak damage mati",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               wr<void*>(F.explodingEnt, 0x20, nullptr);
               randPattern(64);
               g_pre.playerQ.set({0});
               g_pre.coopQ.set({0});
               g_pre.groundQ.set({0, 0, 0, 0});
               uint8_t ret = f.explosion[side](
                   F.explodingEnt, F.ownerEnt, 3,
                   Vec3{10.0f, 20.0f, 5.0f}, 0, 0, -1.0f, 0);
               out("ret=" + num(ret));
               dumpSlots(side);
           });
    script(c, {"CCrime::ReportCrime(17,OWNER,null)",
               "\"explosion_medium\"", "ret=1"},
           {}, "w90 explosion car", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               randPattern(64);
               g_pre.playerQ.set({0});
               g_pre.fxQ.set({1});
               g_pre.coopQ.set({0});
               uint8_t ret = f.explosion[side](
                   F.explodingEnt, F.ownerEnt, 4,
                   Vec3{10.0f, 20.0f, 5.0f}, 0, 1, -1.0f, 1);
               out("ret=" + num(ret));
               dumpSlots(side);
           });
    script(c, {"\"explosion_large\"", "ret=1"}, {},
           "w90 explosion boat mine object tiny default",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               randPattern(256);
               for (int type : {6, 8, 9, 12, 13}) {
                   g_pre.playerQ.set({0});
                   g_pre.fxQ.set({1});
                   g_pre.coopQ.set({0});
                   g_pre.groundQ.set({0, 0, 0, 0});
                   uint8_t ret = f.explosion[side](
                       nullptr, nullptr, type,
                       Vec3{10.0f, 20.0f, 5.0f}, 0, 1, -1.0f, 1);
                   out("ret=" + num(ret));
               }
               dumpSlots(side);
           });
    script(c, {"CWaterLevel::GetWaterLevelNoWaves(", "ret=0"},
           {"TriggerExplosion", "CamShake"},
           "w90 explosion molotov air", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               randPattern(64);
               g_pre.playerQ.set({0});
               g_pre.groundQ.set({1});
               g_pre.groundZ = 8.0f;
               g_pre.waterQ.set({1});
               g_pre.waterLevel = 20.0f;
               uint8_t ret = f.explosion[side](
                   nullptr, nullptr, 1, Vec3{10.0f, 20.0f, 5.0f},
                   0, 1, -1.0f, 1);
               out("ret=" + num(ret));
               dumpSlots(side);
           });
    script(c, {"CFireManager::StartFire(FIREMGR,",
               "CCamera::CamShake(CAMERA,5.000000", "ret=1"},
           {"StartShake_Distance"}, "w90 explosion molotov api",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               g_pre.randQ.set(std::vector<long long>(256, 0x2FFFFFFF));
               g_pre.playerQ.set({0});
               g_pre.fxQ.set({1});
               g_pre.groundQ.set({1, 1, 1, 1});
               g_pre.groundZ = 6.0f;
               g_pre.waterQ.set({0});
               uint8_t ret = f.explosion[side](
                   nullptr, nullptr, 1, Vec3{10.0f, 20.0f, 5.0f},
                   0, 1, -1.0f, 1);
               out("ret=" + num(ret));
               dumpSlots(side);
           });
    script(c, {"playerField=5/7.000000",
               "CStats::IncrementStat(216,1.000000)", "ret=1"},
           {}, "w90 explosion owner player stat",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               randPattern(64);
               g_pre.playerQ.set({1});
               // FindPlayerPed mengembalikan playerPed; jadikan
               // owner = playerPed agar field player naik.
               wr<uint8_t>(F.playerPed, 0x5A, 3);
               wr<int32_t>(F.playerPed, 0x720, 0);
               g_pre.fxQ.set({1});
               g_pre.coopQ.set({0});
               uint8_t ret = f.explosion[side](
                   nullptr, F.playerPed, 10,
                   Vec3{10.0f, 20.0f, 5.0f}, 0, 1, -1.0f, 1);
               out("ret=" + num(ret));
               dumpSlots(side);
           });
    script(c, {"ret=0"}, {}, "w90 explosion slot penuh",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               f.explSeed[side]();
               randPattern(4096);
               for (int i = 0; i < 17; ++i) {
                   g_pre.playerQ.set({0});
                   g_pre.fxQ.set({1});
                   g_pre.coopQ.set({0});
                   uint8_t ret = f.explosion[side](
                       nullptr, nullptr, 11,
                       Vec3{(float)i, 0.0f, 0.0f}, 0, 1, -1.0f, 1);
                   out("ret=" + num(ret));
               }
               dumpSlots(side);
           });
}

DT_TEST(wave90, w90_weapon_fx, "_ZN14CWeaponEffects6RenderEv") {
    using namespace wave90;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_weaponfx)) return;
    auto seedSlot = [&](int side, int index, uint8_t type,
                        uint32_t timer) {
        Fixture& F = g_fix[side]; (void)F;
        unsigned char* slot = F.crossHair + index * 0x2C;
        slot[0x00] = 1;
        wr<uint32_t>(slot, 0x04, timer);
        wr<float>(slot, 0x08, 10.0f);
        wr<float>(slot, 0x0C, 20.0f);
        wr<float>(slot, 0x10, 30.0f);
        slot[0x14] = 255;
        slot[0x15] = 0;
        slot[0x16] = 0;
        slot[0x17] = 127;
        wr<float>(slot, 0x18, 1.0f);
        wr<float>(slot, 0x1C, 0.0f);
        wr<float>(slot, 0x20, 10.0f);
        wr<float>(slot, 0x24, 0.0f);
        slot[0x28] = type;
        wr<void*>(F.players, index * 0x1D8, F.playerPed);
    };
    // Urutan skrip = urutan increment/increFlag/pEntity statik.
    script(c, {"state slot0 render=1"}, {"CalcScreenCoors"},
           "w90 weaponfx widescreen", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedSlot(side, 0, 0, 0);
               F.camera[0x43] = 1;
               f.weaponfx[side]();
               dumpCross();
           });
    script(c, {"CPlayerCrossHair::Render(PLAYERS+0x194,0)",
               "slot0 render=0"},
           {"CalcScreenCoors"}, "w90 weaponfx tanpa ped",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedSlot(side, 0, 0, 0);
               wr<void*>(F.players, 0, nullptr);
               f.weaponfx[side]();
               dumpCross();
           });
    script(c, {"RwRenderStateSet(8,imm1)"},
           {"RenderOneXLUSprite_Rotate_Aspect"},
           "w90 weaponfx flight calc gagal", [&](int side) {
               seedSlot(side, 0, 1, 0);
               g_pre.calcQ.set({0});
               f.weaponfx[side]();
               dumpCross();
           });
    script(c, {"RenderOneXLUSprite_Rotate_Aspect(",
               "locked=0.000000"},
           {}, "w90 weaponfx flight lock-on", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedSlot(side, 0, 1, 0xFFFFFFFFu);
               F.timerMs = 0;
               g_pre.calcQ.set({1});
               f.weaponfx[side]();
               dumpCross();
               // Radius habis -> locked.
               seedSlot(side, 0, 1, 0xFFFFFFFFu);
               F.timerMs = 1000;
               wr<float>(F.crossHair, 0x20, 1.0f);
               g_pre.calcQ.set({1});
               f.weaponfx[side]();
               dumpCross();
           });
    script(c, {"RenderOneXLUSprite_Triangle(",
               "CPlayerPed::GetWeaponRadiusOnScreen(PLAYERPED)"},
           {}, "w90 weaponfx ped on-screen increment",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedSlot(side, 0, 0, 0);
               g_pre.coopQ.set({0, 0});
               g_pre.calcQ.set({1});
               g_pre.radiusQ.set({500});
               f.weaponfx[side]();
               dumpCross();
               seedSlot(side, 0, 0, 0);
               g_pre.coopQ.set({0, 0});
               g_pre.calcQ.set({1});
               g_pre.radiusQ.set({0});
               f.weaponfx[side]();
               dumpCross();
           });
    script(c, {"RenderOneXLUSprite_Triangle("}, {},
           "w90 weaponfx off-screen coop", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               seedSlot(side, 0, 0, 0);
               float* km = reinterpret_cast<float*>(F.camMat);
               km[12] = 0.0f; km[13] = 0.0f; km[14] = 0.0f;
               // Matrix kamera +0x970: right/at/pos.
               float* cm = reinterpret_cast<float*>(F.camera + 0x970);
               cm[0] = 1.0f; cm[8] = 1.0f;
               g_pre.screen = Vec3{-50.0f, 700.0f, 10.0f};
               g_pre.coopQ.set({1, 1, 1});
               g_pre.calcQ.set({1});
               f.weaponfx[side]();
               dumpCross();
           });
    script(c, {"CWeapon::FindNearestTargetEntityWithScreenCoors(",
               "RenderOneXLUSprite_Rotate_Aspect("},
           {}, "w90 weaponfx mode49 target", [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.camera[0x5F] = 0;
               wr<int16_t>(F.camera, 0x178 + 0x0E, 49);
               wr<float>(F.camera, 0x178 + 0xE0, 0.0f);
               wr<float>(F.camera, 0x178 + 0xE4, 0.0f);
               wr<void*>(F.players, 0, F.playerPed);
               wr<void*>(F.players, 0x1D8, F.vehicleEnt);
               wr<void*>(F.playerPed, 0x708, nullptr);
               // chosen = players[1] ped (vehicleEnt storage):
               // weapon slot 0, ammo 10, type 30.
               wr<int8_t>(F.vehicleEnt, 0x8DC, 0);
               wr<int32_t>(F.vehicleEnt, 0x730, 30);
               wr<int32_t>(F.vehicleEnt, 0x730 + 0x0C, 10);
               F.timerMs = 20000;
               g_pre.skillQ.set({1});
               g_pre.nearestQ.set({1});
               g_pre.calcQ.set({1});
               f.weaponfx[side]();
               dumpCross();
               // Entity sama, waktu maju: fade berubah.
               F.timerMs = 21000;
               g_pre.skillQ.set({1});
               g_pre.nearestQ.set({1});
               g_pre.calcQ.set({1});
               f.weaponfx[side]();
               dumpCross();
           });
    script(c, {"CPlayerCrossHair::Render(PLAYERS+0x36c,1)",
               "FindNearestTargetEntityWithScreenCoors("},
           {"RenderOneXLUSprite_Rotate_Aspect"},
           "w90 weaponfx mode49 tanpa ammo entity",
           [&](int side) {
               Fixture& F = g_fix[side]; (void)F;
               F.camera[0x5F] = 0;
               wr<int16_t>(F.camera, 0x178 + 0x0E, 49);
               wr<void*>(F.players, 0, F.playerPed);
               wr<void*>(F.players, 0x1D8, F.vehicleEnt);
               wr<void*>(F.playerPed, 0x708, F.other);
               wr<void*>(F.other, 0x5A0, F.playerPed);
               // chosen = ped0: ammo 0.
               wr<int8_t>(F.playerPed, 0x8DC, 0);
               wr<int32_t>(F.playerPed, 0x730, 30);
               wr<int32_t>(F.playerPed, 0x730 + 0x0C, 0);
               g_pre.skillQ.set({2});
               g_pre.nearestQ.set({0});
               f.weaponfx[side]();
               dumpCross();
           });
}
