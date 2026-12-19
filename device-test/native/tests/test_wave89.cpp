// Differential A/B wave 89: upgrade parsial gelombang 59 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 15596 byte: CWaterCannon::Render,
// CAEWeatherAudioEntity::Service,
// CPointLights::RenderFogEffect, _rpGeometryNativeRead,
// BMPImageSetSpan, CBulletInfo::Update,
// CAEAmbienceTrackManager::UpdateAmbienceTrackAndVolume,
// WaterCreature_c::Update).
// HEAD 4d20ccc (wave88), verified 12.636/18.265.
// Ukuran: 1824+1832+1848+1904+1912+2012+2076+2188 = 15596.
//
// Asal parsial: kandidat wave88 persis (CWaterCannon::Render
// 1824, CAEWeatherAudioEntity::Service 1832,
// CPointLights::RenderFogEffect 1848, _rpGeometryNativeRead
// 1904, BMPImageSetSpan _ZL 1912, CBulletInfo::Update 2012,
// CAEAmbienceTrackManager::UpdateAmbienceTrackAndVolume
// 2076, WaterCreature_c::Update 2188; sisanya 1828-2184
// keluarga hindari: CStreaming/CCamera/emu_ShaderListCompile/
// CShadows/CAERadioTrackManager/CPhysical/CCam/OpenAL/
// CCollision/barstate/Reverb/CCarCtrl/EmuShader/
// RQES2ShaderBuilder/CEventHandler/CCoronas/CObject/CWeapon/
// CEscalator fluff/deflate-trees/CWorld/C3dMarkers/
// CFileLoader/Interior_c/CClouds). Alasan parsialnya sama:
// kamera/fx/im3d hidup (WaterCannon Render), bank/twin-loop
// hidup (Weather Service), sprite/kamera/cloud-tex hidup
// (RenderFogEffect), stream/emu-array hidup (NativeRead),
// image/palette hidup (BMPImageSetSpan), slot peluru +
// entity/fire/fx hidup (BulletInfo Update), zona audio/
// radio hidup (Ambience Update), dan object/leader/player/
// manager hidup (WaterCreature Update). Semua alasan itu
// gugur dengan perekam GOT pola wave37-88: sink wajib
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
// VertexAttrFormatToGL di seberang _rpGeometryNativeRead
// (teramati lewat argumen emu_ArraysVertexAttrib),
// CPointLights::ProcessVerticalLineUsingCache di seberang
// RenderFogEffect (teramati lewat cache fabrikasi +
// ProcessVerticalLine perekam; cache-hit tidak memanggil
// sink itu lagi), dan OSArray lokal NativeRead (alokasi
// lewat malloc/free perekam arena). Semantik perekam yang
// memutasi dinyatakan eksplisit: ProcessLineOfSight
// menulis colPoint pos/normal/surface/piece/lighting
// preset dan entity fabrikasi pada hit, dan TIDAK
// membersihkan entity pada miss (model quirk stale-entity
// BulletInfo); ProcessVerticalLine menulis ground-z
// preset; FxPrtMult_c ctor menulis 7 float-nya;
// CAESound::Initialise menanam sentinel audioEvent/
// environment pada scratch agar store sesudahnya teramati
// di RequestNewSound; CalcScreenCoors menulis screen/w/h
// model dari titiknya (gagal pada satu titik preset);
// RwStreamReadInt32/RwStreamRead menyalin int/byte stream
// fabrikasi; malloc mengembalikan arena fabrikasi
// berurutan; GetPositionRelativeToCamera menulis vektor
// preset, GetWaterLevel menulis level preset,
// FindPlayerPed mengembalikan ped fabrikasi,
// BlendAnimation mengembalikan association fabrikasi
// (bitsFlag preset), CVector::Normalise/NormaliseAndMag,
// CrossProduct, CGeneral::LimitRadianAngle/
// GetRadianAngleBetweenPoints dan CMatrix::SetRotateZOnly
// adalah model persis (termasuk quirk vektor nol x=1 dan
// clamp +-25 LimitRadianAngle), perekam lain hanya
// mencatat/mengembalikan queue preset. Libc
// log10f/sqrtf/asinf/sinf/cosf/atanf yang sama di kedua
// sisi jalan apa adanya; rand() DIGANTI perekam queue
// lewat slot GOT "rand" kedua DSO agar urutan/nilai acak
// persis sama. Vtable fabrikasi untuk BurstTyre (slot 45)
// dan SetIsStatic (slot 5) BulletInfo menunjuk perekam.
// Statik tanpa GOT: WaterCannonVertices/IndexList
// file-local teramati lewat argumen RwIm3DTransform/
// RenderIndexedPrimitive (index list tidak pernah ditulis
// Render; isinya dibaca perekam apa adanya per sisi).
// Tidak ada kamera/fx/im3d/bank/sprite/stream/image/
// entity/radio/object hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi (cannon
// PointClosest +0x04/aPoints +0x0C/aPointsUsed +0x30C/
// audio entity +0x330, kamera up +0x980/transform +0x08/
// m_pMat +0x18/DistanceToWater +0xE8/HeightOfNearestWater
// +0xEC, g_fx sys +0x48/+0x70; weather entity 0x98,
// twin-loop inUse +0xA0, volume event fabrikasi; light
// stride 0x38 Coors/Dir/Range/RGB/Type +0x30/FogEffect
// +0x31, cache 32 entri; geometry flags +0x10/
// numVertices +0x1C/numTexCoordSets +0x24/vertexBuffer
// +0x88; image width +0x04/depth +0x0C/stride +0x10/
// pixels +0x18/palette +0x20; bullet stride 0x38 type/
// owner +0x08/expires +0x10/active +0x14/pos +0x18/vel
// +0x24/damage +0x30, entity type +0x5A/attach +0x150/
// playerData +0x540/pedState +0x54C/pedType +0x720;
// ambience manager 0x38, sphere stride 0x1C sound +0x08/
// coors +0x0C, box stride 0x18 sound +0x08; creature
// 0x48 object +0x10/id +0x18/burstMult +0x1A/burstTime
// +0x1C/burstLength +0x1E/speed +0x20/burst +0x24/leader
// +0x28/offset +0x30/targetHeading +0x3C/processing
// +0x40, info stride 0x30 grouping/speed/turn/collCheck).
// Perilaku di seberang sink (render/bank/sprite/stream/
// fire/fx/radio/object sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: BMPImageSetSpan return
// sukses mentah (orig tidak mematerialisasi nilai, x0 =
// pointer tujuan; rev mengembalikan 1 -- oracle hanya
// kelas nonzero/nol + pixel + log error, sesuai header
// MiscFree2.h bahwa kedua caller mengabaikannya),
// NativeRead numStreams 0 (stride tak terinisialisasi di
// orig), Ambience zona box jarak 5/10/13 (zonePos tak
// terinisialisasi di orig), WaterCannon cross nol
// (scale inf/NaN), BulletInfo hit entity null sesudah
// CheckForShootingVehicleOccupant, WaterCreature
// m_pObject/leader/player null (dideref unchecked).
//
// Ditolak: seluruh daftar hindari wave39-88 tetap (CCheat,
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
// gate/skeleton kecil yang sudah ditolak wave61-88 di
// header file-file itu). Pembanding termurah dinilai ulang
// dari ledger sesudah wave88: cluster ini 8/15596 adalah 8
// simbol jujur terkecil berikutnya; yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CStreaming/CCamera 1828, emu_ShaderListCompile/CShadows
// 1848, CAERadioTrackManager 1852, CPhysical 1864, CCam
// 1880, OpenAL 1884, CCollision 1892, barstate 1900,
// ReverbUpdate OpenAL 1912, CCarCtrl 1924/1944, CCamera
// 1948, EmuShader/RQES2ShaderBuilder/CEventHandler 1956,
// CCoronas 1960, CObject 1968, CWeapon 1976, CEscalator
// fluff 1988, CEventHandler 2020/2028, CStreaming 2036,
// CCam 2048/2052/2072, CWeapon 2096, CClouds 2124,
// CCarCtrl 2160, CCam/Interior_c 2168, trees/CWorld/
// C3dMarkers 2172, CEventHandler/CFileLoader 2184.
// Berikutnya sesudah cluster ini untuk dinilai
// kejujurannya: CTimeCycle::Initialise 2236 (Init_overlay,
// hati-hati keluarga), FxEmitterBP_c::RenderHeatHaze 2284,
// CWaterLevel::RenderWater 2344 (keluarga hindari),
// CCam 2392, lalu sisa >2400 di luar keluarga hindari
// dinilai ulang dari ledger (mpg123/png_image di antaranya
// tetap hindari).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.538 baris / 1.514 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.530 baris / 1.506 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w89_water_cannon CWaterCannon::Render 0x6EFAD8
//   w89_weather_svc  CAEWeatherAudioEntity::Service
//                    0x4994F8
//   w89_fog_effect   CPointLights::RenderFogEffect
//                    0x6D6068
//   w89_native_read  _rpGeometryNativeRead 0x2CAB4C
//   w89_bmp_span     BMPImageSetSpan 0x289664
//   w89_bullet_upd   CBulletInfo::Update 0x6FC638
//   w89_ambience     CAEAmbienceTrackManager::
//                    UpdateAmbienceTrackAndVolume 0x46B2FC
//   w89_creature     WaterCreature_c::Update 0x6B74E8
//
// Cakupan cabang:
// - WaterCannon: tanpa titik, segmen berurutan + LOS
//   miss/hit splash + im3d gagal, pasangan jauh/unused
//   dilewati + wrap indeks 0/31.
// - WeatherSvc: indoor fade-stop, city/wind/rain start,
//   bank belum load, twin update + raindrop swap ID wrap,
//   PlayerNoRain stop, bank rain kiri hilang return.
// - FogEffect: cutscene, tanpa light, grid point +
//   cache-hit only-fog, tipe/fog dilewati, foggyness nol,
//   grid directional, vertical-line gagal.
// - NativeRead: tanpa flag native, stream warna +
//   night-boost, force-alpha, format header beragam,
//   read nol, numVertices nol.
// - BmpSpan: semua 12 konversi depth + bRGB dua arah,
//   error depth asing, width nol, baris y offset.
// - BulletUpd: owner ped invalid, expired tetap update,
//   out-of-bounds, tyre burst, flamethrower fire, impact
//   blend visible/invisible, ped damage/crime/blood/dead
//   anim, building model record, object damage tiga
//   jalur, sniper hit/glass, stale entity miss.
// - Ambience: special mission, sandstorm, zona sphere
//   jarak, zona box radio/favourite, sapuan tabel zona,
//   fade/stop, underwater start/playing/fade, riot/
//   no-riot, old-station/override radio.
// - Creature: follower dekat/jauh detach + burst leader,
//   leaderless turn + collision hit + burst start,
//   player dekat burst, jellyfish water snap + exit
//   group, object bermatrix.
//
// Batch34 cluster D: TryToExitGroup BUKAN sink (slot
// GOT absen di orig, direct-bl se-TU dari
// WaterCreature_c::Update) -- kedua sisi menjalankan
// aslinya atas daftar g_waterCreatureMan fabrikasi
// (fixture sebesar manager asli 0x2438, list aktif
// +0x2418 di-seed per skrip jellyfish; m_delete
// teramati di dumpCreature). gaBulletInfo tidak
// ter-ekspor + tanpa slot GOT di orig (adrp langsung
// ke base+0xD28A08, TERAMATI disasm Update +
// Initialise): sisi orig di-seed/dibaca by-address
// dari alamat itu (disimpan+dipulihkan), sisi rev
// tetap redirect GOT rev_gaBulletInfo ke fabrikasi.
// Typo panjang diperbaiki: m_sfRainVolume 13->14,
// aCachedMapReadResults 23->21 (nama benar TERAMATI
// relokasi ELF kedua DSO).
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

namespace wave89 {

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

struct Fixture {
    // WaterCannon / kamera / fx bersama.
    alignas(16) unsigned char cannon[0x3F8];
    alignas(16) unsigned char camera[0xA00];
    alignas(16) unsigned char fxStorage[0x80];
    alignas(16) unsigned char fxSysA[0x40];
    alignas(16) unsigned char fxSysB[0x40];
    float timeStep;
    uint32_t timerMs;
    // Weather service.
    alignas(16) unsigned char weatherEnt[0x98];
    alignas(16) unsigned char rainL[0xC8];
    alignas(16) unsigned char rainR[0xC8];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char audioEngine[0x40];
    int8_t volumes[256];
    int8_t* volumesPtr;
    float rainVol;
    int16_t lastDrop;
    int32_t currArea;
    float rainF;
    float sandstorm;
    float underWater;
    float foggyness;
    // PointLights fog.
    alignas(16) unsigned char lights[32 * 0x38];
    int32_t numLights;
    alignas(16) unsigned char cacheReads[32 * 12];
    float cacheResults[32];
    int32_t nextCached;
    uint8_t cutsceneRunning;
    alignas(16) unsigned char cloudTex[0x68];
    alignas(16) unsigned char cloudRaster[0x48];
    void* cloudTexPtrs[2];
    // NativeRead / BmpSpan.
    alignas(16) unsigned char streamObj[0x40];
    alignas(16) unsigned char geometry[0xA8];
    alignas(16) unsigned char mallocArena[0x8000];
    uint8_t nightBoost;
    uint8_t forceAlpha;
    alignas(16) unsigned char image[0x40];
    alignas(16) unsigned char pixels[0x1000];
    alignas(16) unsigned char palette[0x400];
    unsigned char span[256];
    // BulletInfo.
    alignas(16) unsigned char bullets[8 * 0x38];
    alignas(16) unsigned char ownerEnt[0x800];
    alignas(16) unsigned char hitEnt[0x800];
    alignas(16) unsigned char hitEnt2[0x800];
    alignas(16) unsigned char ownerMat[0x50];
    alignas(16) unsigned char hitMat[0x50];
    alignas(16) unsigned char playerData[0x100];
    alignas(16) unsigned char objectInfo[0x80];
    alignas(16) unsigned char assoc[0x80];
    alignas(16) unsigned char clump[0x40];
    alignas(16) unsigned char fireMgr[0x40];
    uint8_t incDead;
    uint8_t incTyres;
    uint8_t incBikers;
    void* ignoreEnt;
    float dnParam;
    Vec3 sniperStart;
    Vec3 sniperEnd;
    void* vtable[64];
    // Ambience.
    alignas(16) unsigned char ambMgr[0x38];
    alignas(16) unsigned char spheres[3 * 0x1C];
    alignas(16) unsigned char boxes[158 * 0x18];
    int32_t numSpheres;
    int32_t numBoxes;
    int32_t activeSpheres[10];
    int32_t activeBoxes[10];
    // WaterCreature.
    alignas(16) unsigned char creature[0x48];
    alignas(16) unsigned char leader[0x48];
    alignas(16) unsigned char obj[0x220];
    alignas(16) unsigned char leaderObj[0x220];
    alignas(16) unsigned char objMat[0x50];
    alignas(16) unsigned char leaderMat[0x50];
    alignas(16) unsigned char rwObj[0x40];
    alignas(16) unsigned char rwFrame[0x80];
    alignas(16) unsigned char player[0x100];
    alignas(16) unsigned char infos[7 * 0x30];
    alignas(16) unsigned char creatureMgr[0x2438]; // manager asli
    alignas(16) unsigned char other[0x80];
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
        {F.cannon, sizeof F.cannon, "CANNON"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.fxStorage, sizeof F.fxStorage, "FX"},
        {F.fxSysA, sizeof F.fxSysA, "FXSYSA"},
        {F.fxSysB, sizeof F.fxSysB, "FXSYSB"},
        {F.weatherEnt, sizeof F.weatherEnt, "WEATHERENT"},
        {F.rainL, sizeof F.rainL, "RAINL"},
        {F.rainR, sizeof F.rainR, "RAINR"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENGINE"},
        {reinterpret_cast<const unsigned char*>(F.volumes),
         sizeof F.volumes, "VOLUMES"},
        {F.lights, sizeof F.lights, "LIGHTS"},
        {F.cacheReads, sizeof F.cacheReads, "CACHEREADS"},
        {F.cloudTex, sizeof F.cloudTex, "CLOUDTEX"},
        {F.cloudRaster, sizeof F.cloudRaster, "CLOUDRASTER"},
        {F.streamObj, sizeof F.streamObj, "STREAM"},
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.mallocArena, sizeof F.mallocArena, "MALLOC"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.pixels, sizeof F.pixels, "PIXELS"},
        {F.palette, sizeof F.palette, "PALETTE"},
        {F.span, sizeof F.span, "SPAN"},
        {F.bullets, sizeof F.bullets, "BULLETS"},
        {F.ownerEnt, sizeof F.ownerEnt, "OWNER"},
        {F.hitEnt, sizeof F.hitEnt, "HIT"},
        {F.hitEnt2, sizeof F.hitEnt2, "HIT2"},
        {F.ownerMat, sizeof F.ownerMat, "OWNERMAT"},
        {F.hitMat, sizeof F.hitMat, "HITMAT"},
        {F.playerData, sizeof F.playerData, "PLAYERDATA"},
        {F.objectInfo, sizeof F.objectInfo, "OBJINFO"},
        {F.assoc, sizeof F.assoc, "ASSOC"},
        {F.clump, sizeof F.clump, "CLUMP"},
        {F.fireMgr, sizeof F.fireMgr, "FIREMGR"},
        {reinterpret_cast<const unsigned char*>(&F.sniperStart),
         sizeof F.sniperStart, "SNIPERSTART"},
        {reinterpret_cast<const unsigned char*>(&F.sniperEnd),
         sizeof F.sniperEnd, "SNIPEREND"},
        {F.ambMgr, sizeof F.ambMgr, "AMBMGR"},
        {F.spheres, sizeof F.spheres, "SPHERES"},
        {F.boxes, sizeof F.boxes, "BOXES"},
        {F.creature, sizeof F.creature, "CREATURE"},
        {F.leader, sizeof F.leader, "LEADER"},
        {F.obj, sizeof F.obj, "OBJ"},
        {F.leaderObj, sizeof F.leaderObj, "LEADEROBJ"},
        {F.objMat, sizeof F.objMat, "OBJMAT"},
        {F.leaderMat, sizeof F.leaderMat, "LEADERMAT"},
        {F.rwObj, sizeof F.rwObj, "RWOBJ"},
        {F.rwFrame, sizeof F.rwFrame, "RWFRAME"},
        {F.player, sizeof F.player, "PLAYER"},
        {F.infos, sizeof F.infos, "INFOS"},
        {F.creatureMgr, sizeof F.creatureMgr, "CREATUREMGR"},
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
enum QId {
    qRand, qLos, qIm3d, qAreSounds, qBank, qNoRainP, qNoRainC,
    qRandRangeF, qProb, qTwinSwitch, qVertLine, qStreamInt,
    qPedValid, qSphereVis, qBlood, qAssoc, qFirstAssoc,
    qLocalDir, qSwapEnt, qRadioOn, qStation, qVehRadio,
    qPostLoad, qRiot, qFavourite, qAtten, qWaterLevel, qCount
};
struct Preset {
    std::vector<long long> vals[qCount];
    size_t idx[qCount] = {};
    bool armed[qCount] = {};
    std::vector<unsigned char> streamBytes;
    size_t streamPos = 0;
    size_t mallocOff = 0;
    Vec3 colPos{5.0f, 0.0f, 0.0f};
    Vec3 colNormal{-1.0f, 0.0f, 0.0f};
    uint8_t colSurface = 7;
    uint8_t colPiece = 0;
    uint8_t colLighting = 0x21;
    float groundZ = 2.0f;
    Vec3 relPos{3.0f, 4.0f, 0.0f};
    float waterLevel = 9.0f;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
void setQ(QId id, std::vector<long long> v) {
    g_pre.vals[id] = v;
    g_pre.idx[id] = 0;
    g_pre.armed[id] = true;
}
long long nextQ(QId id, long long def, std::string& mark) {
    if (!g_pre.armed[id]) return def;
    if (g_pre.idx[id] >= g_pre.vals[id].size()) {
        mark = ":EMPTY";
        return def;
    }
    return g_pre.vals[id][g_pre.idx[id]++];
}

// ---------------------------------------------------------- perekam
int32_t rec_Rand() {
    std::string mark;
    long long v = nextQ(qRand, 0, mark);
    out("rand()->" + num(v) + mark);
    return (int32_t)v;
}
void rec_RenderState(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," + tagSmall(value) +
        ")");
}
uint8_t rec_ProcessLineOfSight(const Vec3& start, const Vec3& end,
                               void* colPoint, void** entity,
                               uint8_t b0, uint8_t b1, uint8_t b2,
                               uint8_t b3, uint8_t b4, uint8_t b5,
                               uint8_t b6, uint8_t b7) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long hit = nextQ(qLos, 0, mark);
    if (hit) {
        wr<Vec3>(colPoint, 0x00, g_pre.colPos);
        wr<Vec3>(colPoint, 0x10, g_pre.colNormal);
        wr<uint8_t>(colPoint, 0x23, g_pre.colSurface);
        wr<uint8_t>(colPoint, 0x24, g_pre.colPiece);
        wr<uint8_t>(colPoint, 0x25, g_pre.colLighting);
        *entity = F.hitEnt;
    }
    // Miss TIDAK membersihkan entity (model quirk stale), tapi
    // ent miss tidak dilog: orig membiarkannya uninit di stack
    // (BADPTR) sedangkan rev menginisialisasi nullptr; itu
    // bukan perilaku yang sah dibandingkan (batch35 wave89).
    out("CWorld::ProcessLineOfSight(" + vnum3(start) + "," +
        vnum3(end) + "," + unum(b0) + unum(b1) + unum(b2) +
        unum(b3) + unum(b4) + unum(b5) + unum(b6) + unum(b7) +
        ")->" + num(hit) + ",ent=" +
        (hit ? tagPtr(*entity) : std::string("miss")) + mark);
    return (uint8_t)hit;
}
void rec_Normalise(Vec3* v) {
    float magSq = std::fma(v->z, v->z,
                           std::fma(v->x, v->x, v->y * v->y));
    std::string before = vnum3(*v);
    if (magSq <= 0.0f) {
        v->x = 1.0f;
    } else {
        float inv = 1.0f / std::sqrt(magSq);
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
    out("CVector::Normalise(" + before + ")->" + vnum3(*v));
}
float rec_NormaliseAndMag(Vec3* v) {
    float magSq = std::fma(v->z, v->z,
                           std::fma(v->x, v->x, v->y * v->y));
    std::string before = vnum3(*v);
    float ret;
    if (magSq <= 0.0f) {
        v->x = 1.0f;
        ret = 1.0f;
    } else {
        float inv = 1.0f / std::sqrt(magSq);
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
        ret = 1.0f / inv;
    }
    out("CVector::NormaliseAndMag(" + before + ")->" + vnum3(*v) +
        "," + fnum(ret));
    return ret;
}
Vec3 rec_CrossProduct(const Vec3& a, const Vec3& b) {
    Vec3 r{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
           a.x * b.y - a.y * b.x};
    out("CrossProduct(" + vnum3(a) + "," + vnum3(b) + ")->" +
        vnum3(r));
    return r;
}
void rec_FxPrtMultCtor(void* self, float r, float g, float b,
                       float a, float size, float rot, float life) {
    float vals[7] = {r, g, b, a, size, rot, life};
    std::memcpy(self, vals, sizeof vals);
    out("FxPrtMult_c::ctor(" + fnum(r) + "," + fnum(g) + "," +
        fnum(b) + "," + fnum(a) + "," + fnum(size) + "," +
        fnum(rot) + "," + fnum(life) + ")");
}
void rec_FxAddParticle(void* system, const Vec3* pos,
                       const Vec3* vel, float rate, void* prtMult,
                       float a, float b, float c, uint8_t d) {
    const float* m = static_cast<const float*>(prtMult);
    out("FxSystem_c::AddParticle(" + tagPtr(system) + "," +
        vnum3(*pos) + "," + vnum3(*vel) + "," + fnum(rate) +
        ",mult=(" + fnum(m[0]) + "," + fnum(m[3]) + "," +
        fnum(m[4]) + "," + fnum(m[5]) + "," + fnum(m[6]) + ")," +
        fnum(a) + "," + fnum(b) + "," + fnum(c) + "," + unum(d) +
        ")");
}
// WaterCannon.
void rec_ClearSplash(void* self) {
    out("CAEWaterCannonAudioEntity::ClearSplashInfo(" +
        tagPtr(self) + ")");
}
void rec_SetSplash(void* self, Vec3 pos, float strength) {
    out("CAEWaterCannonAudioEntity::SetSplashInfo(" + tagPtr(self) +
        "," + vnum3(pos) + "," + fnum(strength) + ")");
}
void* rec_Im3DTransform(void* vertices, uint32_t count, void* mat,
                        uint32_t flags) {
    std::string mark;
    long long v = nextQ(qIm3d, 1, mark);
    std::string line = "RwIm3DTransform(" + unum(count) + "," +
                       tagPtr(mat) + "," + unum(flags) + ",verts=";
    const unsigned char* p =
        static_cast<const unsigned char*>(vertices);
    for (uint32_t i = 0; i < count; ++i) {
        const unsigned char* vtx = p + i * 0x24;
        char buf[16];
        std::snprintf(buf, sizeof buf, "%08x",
                      rd<uint32_t>(vtx, 0x18));
        if (i) line += ";";
        line += vnum(reinterpret_cast<const float*>(vtx)) + "/" +
                buf;
    }
    line += ")->" + std::string(v ? "VERTS" : "null") + mark;
    out(line);
    return v ? vertices : nullptr;
}
void rec_Im3DRender(int32_t type, const uint16_t* indices,
                    int32_t count) {
    std::string line = "RwIm3DRenderIndexedPrimitive(" + num(type) +
                       "," + num(count) + ",idx=";
    for (int32_t i = 0; i < count; ++i) {
        if (i) line += ",";
        line += unum(indices[i]);
    }
    out(line + ")");
}
void rec_Im3DEnd() { out("RwIm3DEnd()"); }
// Weather service / audio bersama.
uint8_t rec_AreSounds(void* self, int16_t event, void* entity) {
    std::string mark;
    long long v = nextQ(qAreSounds, 0, mark);
    out("CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(" +
        tagPtr(self) + "," + num(event) + "," + tagPtr(entity) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = nextQ(qBank, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) + "," +
        unum(bank) + "," + num(slot) + ")");
}
void rec_SoundInitialise(void* self, int16_t slot, int16_t sound,
                         void* entity, Vec3 pos, float volume,
                         float rollOff, float frequency,
                         float doppler, uint8_t frameDelay,
                         uint16_t env, float freqVar, int16_t play) {
    wr<int32_t>(self, 0x18, -777);
    wr<uint16_t>(self, 0x62, 0x7777);
    out("CAESound::Initialise(" + tagStack(self) + "," + num(slot) +
        "," + num(sound) + "," + tagPtr(entity) + "," + vnum3(pos) +
        "," + fnum(volume) + "," + fnum(rollOff) + "," +
        fnum(frequency) + "," + fnum(doppler) + "," +
        unum(frameDelay) + "," + unum(env) + "," + fnum(freqVar) +
        "," + num(play) + ")");
}
void* rec_RequestNewSound(void* self, void* sound) {
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) + "," +
        tagStack(sound) + ",event=" + num(rd<int32_t>(sound, 0x18)) +
        ",env=" + unum(rd<uint16_t>(sound, 0x62)) + ")");
    return sound;
}
void rec_SoundDtor(void* self) {
    out("CAESound::~CAESound(" + tagStack(self) + ")");
}
uint8_t rec_PlayerNoRain() {
    std::string mark;
    long long v = nextQ(qNoRainP, 0, mark);
    out("CCullZones::PlayerNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_CamNoRain() {
    std::string mark;
    long long v = nextQ(qNoRainC, 0, mark);
    out("CCullZones::CamNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
float rec_RandomRangeF(float lo, float hi) {
    std::string mark;
    long long v = nextQ(qRandRangeF, 0, mark);
    float r = (float)v / 100.0f;
    out("CAEAudioUtility::GetRandomNumberInRange(" + fnum(lo) + "," +
        fnum(hi) + ")->" + fnum(r) + mark);
    return r;
}
uint8_t rec_ResolveProbability(float p) {
    std::string mark;
    long long v = nextQ(qProb, 0, mark);
    out("CAEAudioUtility::ResolveProbability(" + fnum(p) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
void rec_TwinStop(void* self) {
    out("CAETwinLoopSoundEntity::StopSoundAndForget(" + tagPtr(self) +
        ")");
}
void rec_TwinUpdate(void* self, Vec3 pos, float volume, float freq) {
    out("CAETwinLoopSoundEntity::UpdateTwinLoopSound(" +
        tagPtr(self) + "," + vnum3(pos) + "," + fnum(volume) + "," +
        fnum(freq) + ")");
}
uint8_t rec_TwinSwitch(void* self) {
    std::string mark;
    long long v = nextQ(qTwinSwitch, 0, mark);
    out("CAETwinLoopSoundEntity::DoSoundsSwitchThisFrame(" +
        tagPtr(self) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_TwinInitialise(void* self, int16_t bankSlot,
                        int16_t first, int16_t second, void* entity,
                        uint16_t minSwap, uint16_t maxSwap,
                        int16_t startFirst, int16_t startSecond) {
    out("CAETwinLoopSoundEntity::Initialise(" + tagPtr(self) + "," +
        num(bankSlot) + "," + num(first) + "," + num(second) + "," +
        tagPtr(entity) + "," + unum(minSwap) + "," + unum(maxSwap) +
        "," + num(startFirst) + "," + num(startSecond) + ")");
}
void rec_TwinPlay(void* self, Vec3 pos, float volume, float freq,
                  float rollOff, float doppler, uint16_t env) {
    out("CAETwinLoopSoundEntity::PlayTwinLoopSound(" + tagPtr(self) +
        "," + vnum3(pos) + "," + fnum(volume) + "," + fnum(freq) +
        "," + fnum(rollOff) + "," + fnum(doppler) + "," + unum(env) +
        ")");
}
// Fog effect.
void rec_InitSpriteBuffer() { out("CSprite::InitSpriteBuffer()"); }
void rec_FlushSpriteBuffer() { out("CSprite::FlushSpriteBuffer()"); }
uint8_t rec_CalcScreenCoors(const Vec3& point, Vec3* screen,
                            float* w, float* h, uint8_t a, uint8_t b) {
    bool fail = (int)point.x == 2 && (int)point.y == 0;
    if (!fail) {
        *screen = Vec3{point.x * 10.0f, point.y * 10.0f, 2.0f};
        *w = 3.0f;
        *h = 4.0f;
    }
    out("CSprite::CalcScreenCoors(" + vnum3(point) + "," + unum(a) +
        unum(b) + ")->" + (fail ? "0" : "1"));
    return fail ? 0 : 1;
}
void rec_RenderBuffered(float x, float y, float z, float w, float h,
                        uint8_t r, uint8_t g, uint8_t b, int16_t alpha,
                        float recipZ, float angle, uint8_t flag) {
    out("CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(" +
        fnum(x) + "," + fnum(y) + "," + fnum(z) + "," + fnum(w) +
        "," + fnum(h) + "," + unum(r) + "," + unum(g) + "," +
        unum(b) + "," + num(alpha) + "," + fnum(recipZ) + "," +
        fnum(angle) + "," + unum(flag) + ")");
}
uint8_t rec_ProcessVerticalLine(const Vec3& pos, float distZ,
                                void* colPoint, void** entity,
                                uint8_t b0, uint8_t b1, uint8_t b2,
                                uint8_t b3, uint8_t b4, uint8_t b5,
                                void* stored) {
    std::string mark;
    long long v = nextQ(qVertLine, 1, mark);
    if (v) {
        wr<Vec3>(colPoint, 0x00,
                 Vec3{pos.x, pos.y, g_pre.groundZ});
        *entity = nullptr;
    }
    out("CWorld::ProcessVerticalLine(" + vnum3(pos) + "," +
        fnum(distZ) + "," + unum(b0) + unum(b1) + unum(b2) +
        unum(b3) + unum(b4) + unum(b5) + "," + tagPtr(stored) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
// NativeRead.
void rec_ArraysReset() { out("emu_ArraysReset()"); }
void* rec_StreamReadInt32(void* stream, int32_t* dst, uint32_t n) {
    std::string mark;
    long long v = nextQ(qStreamInt, 0, mark);
    *dst = (int32_t)v;
    out("RwStreamReadInt32(" + tagPtr(stream) + "," + unum(n) +
        ")->" + num(v) + mark);
    return stream;
}
uint32_t rec_StreamRead(void* stream, void* dst, uint32_t n) {
    size_t avail = g_pre.streamPos < g_pre.streamBytes.size()
                       ? g_pre.streamBytes.size() - g_pre.streamPos
                       : 0;
    size_t take = avail < n ? avail : n;
    if (take)
        std::memcpy(dst, g_pre.streamBytes.data() + g_pre.streamPos,
                    take);
    g_pre.streamPos += take;
    out("RwStreamRead(" + tagPtr(stream) + "," + tagPtr(dst) + "," +
        unum(n) + ")->" + unum(take));
    return (uint32_t)take;
}
void rec_ArraysVertexAttrib(uint32_t index, int32_t size,
                            uint32_t type, uint8_t normalized,
                            int32_t offset) {
    out("emu_ArraysVertexAttrib(" + unum(index) + "," + num(size) +
        "," + unum(type) + "," + unum(normalized) + "," +
        num(offset) + ")");
}
void rec_ArraysVertex(void* vertices, uint32_t buffSize,
                      uint32_t count, uint32_t stride) {
    const unsigned char* p =
        static_cast<const unsigned char*>(vertices);
    out("emu_ArraysVertex(" + tagPtr(vertices) + "," + unum(buffSize) +
        "," + unum(count) + "," + unum(stride) + ",bytes=" +
        hexBytes(p, buffSize < 80 ? buffSize : 80) + ")");
}
uint64_t rec_ArraysStore(uint8_t skip, uint8_t share) {
    out("emu_ArraysStore(" + unum(skip) + "," + unum(share) +
        ")->4660");
    return 4660;
}
void* rec_Malloc(uint64_t n) {
    Fixture& F = g_fix[g_side];
    void* ret = F.mallocArena + g_pre.mallocOff;
    g_pre.mallocOff += (size_t)((n + 15) & ~uint64_t(15));
    out("malloc(" + unum(n) + ")->" + tagPtr(ret));
    return ret;
}
void rec_Free(void* p) { out("free(" + tagPtr(p) + ")"); }
// BmpSpan.
int32_t rec_RwError(int32_t code, ...) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%x", (uint32_t)code);
    out(std::string("_rwerror(0x") + buf + ")");
    return code;
}
void* rec_RwErrorSet(void* error) {
    out("RwErrorSet(" + num(rd<int32_t>(error, 0)) + "," +
        num(rd<int32_t>(error, 4)) + ")->null");
    return nullptr;
}
// BulletInfo.
uint8_t rec_PedValid(void* self) {
    std::string mark;
    long long v = nextQ(qPedValid, 1, mark);
    out("CPed::IsPointerValid(" + tagPtr(self) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
void rec_CheckShooting(void** entity, void* colPoint, int32_t type,
                       const Vec3& start, const Vec3& end) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long swap = nextQ(qSwapEnt, 0, mark);
    if (swap) *entity = F.hitEnt2;
    out("CWeapon::CheckForShootingVehicleOccupant(ent=" +
        tagPtr(*entity) + ",col=" + tagStack(colPoint) + "," +
        num(type) + "," + vnum3(start) + "," + vnum3(end) + ")" +
        mark);
}
uint8_t rec_BurstTyre(void* self, uint8_t piece, uint8_t flag) {
    out("CVehicle::BurstTyre[vtable45](" + tagPtr(self) + "," +
        unum(piece) + "," + unum(flag) + ")");
    return 1;
}
uint8_t rec_SetIsStatic(void* self, uint8_t flag) {
    out("CEntity::SetIsStatic[vtable5](" + tagPtr(self) + "," +
        unum(flag) + ")");
    return 1;
}
void rec_AddTyreBurst(void* self, Vec3* pos, Vec3* normal) {
    out("Fx_c::AddTyreBurst(" + tagPtr(self) + "," +
        vnum3(*pos) + "," + vnum3(*normal) + ")");
}
void rec_VehicleDamage(void* self, void* damager, int32_t type,
                       float damage, Vec3 pos) {
    out("CVehicle::InflictDamage(" + tagPtr(self) + "," +
        tagPtr(damager) + "," + num(type) + "," + fnum(damage) +
        "," + vnum3(pos) + ")");
}
void rec_StartFireEnt(void* self, void* ent, void* owner, float a,
                      uint8_t b, uint32_t c, int8_t d) {
    out("CFireManager::StartFire(" + tagPtr(self) + "," +
        tagPtr(ent) + "," + tagPtr(owner) + "," + fnum(a) + "," +
        unum(b) + "," + unum(c) + "," + num(d) + ")");
}
uint8_t rec_IsSphereVisible(void* self, const Vec3& pos, float r) {
    std::string mark;
    long long v = nextQ(qSphereVis, 1, mark);
    out("CCamera::IsSphereVisible(" + tagPtr(self) + "," +
        vnum3(pos) + "," + fnum(r) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_AddBulletImpact(void* self, Vec3* pos, Vec3* normal,
                         int32_t surface, int32_t count,
                         float blend) {
    out("Fx_c::AddBulletImpact(" + tagPtr(self) + "," +
        vnum3(*pos) + "," + vnum3(*normal) + "," + num(surface) +
        "," + num(count) + "," + fnum(blend) + ")");
}
int32_t rec_GetLocalDirection(void* self, const float* dir) {
    std::string mark;
    long long v = nextQ(qLocalDir, 0, mark);
    out("CPed::GetLocalDirection(" + tagPtr(self) + ",(" +
        fnum(dir[0]) + "," + fnum(dir[1]) + "))->" + num(v) + mark);
    return (int32_t)v;
}
void rec_GenerateDamage(void* ped, void* owner, int32_t type,
                        int32_t damage, int32_t piece, int32_t dir) {
    out("CWeapon::GenerateDamageEvent(" + tagPtr(ped) + "," +
        tagPtr(owner) + "," + num(type) + "," + num(damage) + "," +
        num(piece) + "," + num(dir) + ")");
}
void rec_ReportCrime(int32_t crime, void* ent, void* ped) {
    out("CCrime::ReportCrime(" + num(crime) + "," + tagPtr(ent) +
        "," + tagPtr(ped) + ")");
}
uint8_t rec_Blood() {
    std::string mark;
    long long v = nextQ(qBlood, 1, mark);
    out("CLocalisation::Blood()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_AddBlood(void* self, Vec3* pos, Vec3* normal,
                  int32_t count, float lighting) {
    out("Fx_c::AddBlood(" + tagPtr(self) + "," + vnum3(*pos) +
        "," + vnum3(*normal) + "," + num(count) + "," +
        fnum(lighting) + ")");
}
void* rec_FirstAssoc(void* clump, uint32_t flags) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = nextQ(qFirstAssoc, 0, mark);
    void* ret = v ? (void*)F.assoc : nullptr;
    out("RpAnimBlendClumpGetFirstAssociation(" + tagPtr(clump) + "," +
        unum(flags) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_BlendAnimation(void* clump, int32_t group, int32_t anim,
                         float blend) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = nextQ(qAssoc, 1, mark);
    void* ret = v ? (void*)F.assoc : nullptr;
    if (v) wr<uint16_t>(F.assoc, 0x46, 0xFFFF);
    out("CAnimManager::BlendAnimation(" + tagPtr(clump) + "," +
        num(group) + "," + num(anim) + "," + fnum(blend) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void rec_SetCurrentTime(void* self, float t) {
    out("CAnimBlendAssociation::SetCurrentTime(" + tagPtr(self) +
        "," + fnum(t) + ")");
}
void rec_ObjectDamage(void* self, float damage, Vec3* pos,
                      Vec3* normal, void* owner, int32_t type) {
    out("CObject::ObjectDamage(" + tagPtr(self) + "," + fnum(damage) +
        "," + vnum3(*pos) + "," + vnum3(*normal) + "," +
        tagPtr(owner) + "," + num(type) + ")");
}
void rec_AddToMovingList(void* self) {
    out("CPhysical::AddToMovingList(" + tagPtr(self) + ")");
}
void rec_ApplyMoveForce(void* self, Vec3 force) {
    out("CPhysical::ApplyMoveForce(" + tagPtr(self) + "," +
        vnum3(force) + ")");
}
void rec_ReportBulletHit(void* self, void* ent, uint8_t surface,
                         Vec3* pos, float angle) {
    out("CAudioEngine::ReportBulletHit(" + tagPtr(self) + "," +
        tagPtr(ent) + "," + unum(surface) + "," + vnum3(*pos) + "," +
        fnum(angle) + ")");
}
void rec_WasGlass(void* ent, Vec3 pos) {
    out("CGlass::WasGlassHitByBullet(" + tagPtr(ent) + "," +
        vnum3(pos) + ")");
}
uint8_t rec_TestSniper(Vec3* start, Vec3* end) {
    out("CHeli::TestSniperCollision(" + tagPtr(start) + "=" +
        vnum3(*start) + "," + tagPtr(end) + "=" + vnum3(*end) + ")");
    return 0;
}
// Ambience.
void rec_RelativeToCamera(Vec3* dst, Vec3* src) {
    *dst = g_pre.relPos;
    out("CAEAudioEnvironment::GetPositionRelativeToCamera(" +
        vnum3(*src) + ")->" + vnum3(*dst));
}
float rec_DistanceAttenuation(float dist) {
    std::string mark;
    long long v = nextQ(qAtten, -600, mark);
    float r = (float)v / 100.0f;
    out("CAEAudioEnvironment::GetDistanceAttenuation(" + fnum(dist) +
        ")->" + fnum(r) + mark);
    return r;
}
int32_t rec_FavouriteStation() {
    std::string mark;
    long long v = nextQ(qFavourite, 0, mark);
    out("CStats::FindMostFavoriteRadioStation()->" + num(v) + mark);
    return (int32_t)v;
}
uint8_t rec_IsRadioOn(void* self) {
    std::string mark;
    long long v = nextQ(qRadioOn, 0, mark);
    out("CAudioEngine::IsRadioOn(" + tagPtr(self) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
void rec_StartRadio(void* self, int8_t station, int8_t a) {
    out("CAudioEngine::StartRadio(" + tagPtr(self) + "," +
        num(station) + "," + num(a) + ")");
}
void rec_StopRadio(void* self, void* settings, uint8_t a) {
    out("CAudioEngine::StopRadio(" + tagPtr(self) + "," +
        tagPtr(settings) + "," + unum(a) + ")");
}
int8_t rec_CurrentStation(void* self) {
    std::string mark;
    long long v = nextQ(qStation, 0, mark);
    out("CAudioEngine::GetCurrentRadioStationID(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (int8_t)v;
}
uint8_t rec_VehicleRadioActive(void* self) {
    std::string mark;
    long long v = nextQ(qVehRadio, 0, mark);
    out("CAudioEngine::IsVehicleRadioActive(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_ReportFrontend(void* self, int32_t event, float a, float b) {
    out("CAudioEngine::ReportFrontendAudioEvent(" + tagPtr(self) +
        "," + num(event) + "," + fnum(a) + "," + fnum(b) + ")");
}
uint8_t rec_IsPostLoading() {
    std::string mark;
    long long v = nextQ(qPostLoad, 0, mark);
    out("IsPostLoading()->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_LaRiots() {
    std::string mark;
    long long v = nextQ(qRiot, 0, mark);
    out("CGameLogic::LaRiotsActiveHere()->" + num(v) + mark);
    return (uint8_t)v;
}
// WaterCreature.
float rec_LimitRadianAngle(float angle) {
    const float kPi = 3.1415927f;
    const float kTwoPi = 6.2831855f;
    float a = std::fmax(angle, -25.0f);
    a = std::fmin(a, 25.0f);
    while (a >= kPi) a += -kTwoPi;
    while (a < -kPi) a += kTwoPi;
    out("CGeneral::LimitRadianAngle(" + fnum(angle) + ")->" +
        fnum(a));
    return a;
}
float rec_GetRadianAngle(float x1, float y1, float x2, float y2) {
    const float kHalfPi = 1.5707964f;
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dySafe = dy == 0.0f ? 0.0001f : dy;
    float a = std::atan(dx / dySafe);
    float r;
    if (dx > 0.0f)
        r = dySafe > 0.0f ? (kHalfPi - a) + kHalfPi
                          : kHalfPi - (a + kHalfPi);
    else
        r = dySafe > 0.0f ? -kHalfPi - (a + kHalfPi)
                          : (kHalfPi - a) + -kHalfPi;
    out("CGeneral::GetRadianAngleBetweenPoints(" + fnum(x1) + "," +
        fnum(y1) + "," + fnum(x2) + "," + fnum(y2) + ")->" +
        fnum(r));
    return r;
}
void* rec_FindPlayerPed(int32_t player) {
    Fixture& F = g_fix[g_side];
    out("FindPlayerPed(" + num(player) + ")->PLAYER");
    return F.player;
}
uint8_t rec_GetWaterLevel(float x, float y, float z, float* level,
                          uint8_t a, void* b) {
    std::string mark;
    long long v = nextQ(qWaterLevel, 1, mark);
    if (v) *level = g_pre.waterLevel;
    out("CWaterLevel::GetWaterLevel(" + fnum(x) + "," + fnum(y) +
        "," + fnum(z) + "," + unum(a) + "," + tagPtr(b) + ")->" +
        num(v) + ",level=" + fnum(*level) + mark);
    return (uint8_t)v;
}
void rec_SetRotateZOnly(void* mat, float angle) {
    float c = std::cos(angle);
    float s = std::sin(angle);
    wr<float>(mat, 0x00, c);
    wr<float>(mat, 0x04, s);
    wr<float>(mat, 0x08, 0.0f);
    wr<float>(mat, 0x10, -s);
    wr<float>(mat, 0x14, c);
    wr<float>(mat, 0x18, 0.0f);
    wr<float>(mat, 0x20, 0.0f);
    wr<float>(mat, 0x24, 0.0f);
    wr<float>(mat, 0x28, 1.0f);
    out("CMatrix::SetRotateZOnly(" + tagPtr(mat) + "," + fnum(angle) +
        ")");
}
void rec_MatrixUpdateRw(void* self, void* rwMat) {
    out("CMatrix::UpdateRwMatrix(" + tagPtr(self) + "," +
        tagPtr(rwMat) + ")");
}
void rec_TransformUpdateRw(void* self, void* rwMat) {
    out("CSimpleTransform::UpdateRwMatrix(" + tagPtr(self) + "," +
        tagPtr(rwMat) + ")");
}
void rec_UpdateRwFrame(void* self) {
    out("CEntity::UpdateRwFrame(" + tagPtr(self) + ")");
}
void rec_WorldAdd(void* ent) {
    out("CWorld::Add(" + tagPtr(ent) + ")");
}
void rec_WorldRemove(void* ent) {
    out("CWorld::Remove(" + tagPtr(ent) + ")");
}

// ------------------------------------------------------------- seed
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    F.timeStep = 1.0f;
    F.timerMs = 10000;
    F.volumesPtr = F.volumes;
    F.volumes[143] = -3;
    F.rainVol = -100.0f;
    F.lastDrop = 2;
    F.foggyness = 0.5f;
    F.cloudTexPtrs[0] = F.cloudTex;
    wr<void*>(F.cloudTex, 0x00, F.cloudRaster);
    wr<void*>(F.fxStorage, 0x48, F.fxSysA);
    wr<void*>(F.fxStorage, 0x70, F.fxSysB);
    // Kamera: transform sederhana di origin, up (0,1,0).
    wr<float>(F.camera, 0x980, 0.0f);
    wr<float>(F.camera, 0x984, 1.0f);
    wr<float>(F.camera, 0x988, 0.0f);
    // Vtable fabrikasi BulletInfo.
    for (int i = 0; i < 64; ++i)
        F.vtable[i] = reinterpret_cast<void*>(&rec_SetIsStatic);
    F.vtable[45] = reinterpret_cast<void*>(&rec_BurstTyre);
    wr<void*>(F.hitEnt, 0x00, F.vtable);
    wr<void*>(F.hitEnt2, 0x00, F.vtable);
    wr<void*>(F.ownerEnt, 0x00, F.vtable);
    F.dnParam = 0.25f;
    // Creature: object + rw frame.
    wr<void*>(F.obj, 0x10, F.creature);
    wr<void*>(F.creature, 0x10, F.obj);
    wr<void*>(F.leader, 0x10, F.leaderObj);
    wr<void*>(F.obj, 0x20, F.rwObj);
    wr<void*>(F.rwObj, 0x08, F.rwFrame);
}
void dumpCannon() {
    Fixture& F = g_fix[g_side];
    std::string used;
    for (int i = 0; i < 32; ++i)
        used += F.cannon[0x30C + i] ? '1' : '0';
    out("state closest=" + num(rd<int16_t>(F.cannon, 0x04)) +
        " used=" + used);
}
void dumpWeather() {
    Fixture& F = g_fix[g_side];
    out("state rainVol=" + fnum(F.rainVol) +
        " lastDrop=" + num(F.lastDrop) +
        " inUseL=" + unum(rd<uint16_t>(F.rainL, 0xA0)) +
        " inUseR=" + unum(rd<uint16_t>(F.rainR, 0xA0)));
}
void dumpFog() {
    Fixture& F = g_fix[g_side];
    out("state numLights=" + num(F.numLights) +
        " nextCached=" + num(F.nextCached) + " cache0=" +
        vnum(reinterpret_cast<const float*>(F.cacheReads)) +
        " result0=" + fnum(F.cacheResults[0]));
}
void dumpNative(void* ret) {
    Fixture& F = g_fix[g_side];
    out("state ret=" + tagSmall(ret) +
        " flags=" + unum(rd<uint32_t>(F.geometry, 0x10)) +
        " numTex=" + num(rd<int32_t>(F.geometry, 0x24)) +
        " vertexBuffer=" +
        tagSmall(rd<void*>(F.geometry, 0x88)));
}
void dumpBullets() {
    Fixture& F = g_fix[g_side];
    std::string line = "state flags=" + unum(F.incDead) +
                       unum(F.incTyres) + unum(F.incBikers) +
                       " ignore=" + tagPtr(F.ignoreEnt) +
                       " sniper=" + vnum3(F.sniperStart) + "->" +
                       vnum3(F.sniperEnd) + " assocBits=";
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04x",
                  rd<uint16_t>(F.assoc, 0x46));
    line += buf;
    line += " playerDataC0=" +
            num(rd<int32_t>(F.playerData, 0xC0));
    for (int i = 0; i < 8; ++i) {
        const unsigned char* b = F.bullets + i * 0x38;
        line += " b" + num(i) + "[type=" +
                num(rd<int32_t>(b, 0x00)) + ",owner=" +
                tagPtr(rd<void*>(b, 0x08)) + ",exp=" +
                fnum(rd<float>(b, 0x10)) + ",act=" +
                unum(b[0x14]) + ",pos=" +
                vnum(reinterpret_cast<const float*>(b + 0x18)) +
                "]";
    }
    out(line);
}
void dumpAmbience() {
    Fixture& F = g_fix[g_side];
    const unsigned char* m = F.ambMgr;
    out("state override=" + unum(m[0x00]) +
        " lastOverride=" + unum(m[0x01]) +
        " startBegin=" + unum(m[0x02]) +
        " station=" + num(rd<int8_t>(m, 0x03)) +
        " status=" + num(rd<int32_t>(m, 0x08)) +
        " special=" + num(rd<int32_t>(m, 0x0C)) +
        " volume=" + fnum(rd<float>(m, 0x18)) +
        " freq=" + fnum(rd<float>(m, 0x1C)) +
        " reqTrack=" + num(rd<int32_t>(m, 0x20)));
}
void dumpCreature() {
    Fixture& F = g_fix[g_side];
    const unsigned char* c = F.creature;
    const float* pos =
        rd<void*>(F.obj, 0x18)
            ? reinterpret_cast<const float*>(F.objMat + 0x30)
            : reinterpret_cast<const float*>(F.obj + 0x08);
    out("state id=" + unum(c[0x18]) +
        " delete=" + unum(c[0x19]) +
        "/" + unum(F.leader[0x19]) +
        " burstMult=" + num(rd<int8_t>(c, 0x1A)) +
        " burstTime=" + unum(rd<uint16_t>(c, 0x1C)) +
        " burstLen=" + unum(rd<uint16_t>(c, 0x1E)) +
        " speed=" + fnum(rd<float>(c, 0x20)) +
        " burst=" + fnum(rd<float>(c, 0x24)) +
        " leader=" + tagPtr(rd<void*>(c, 0x28)) +
        " targetHeading=" + fnum(rd<float>(c, 0x3C)) +
        " processing=" + unum(c[0x40]) + " objPos=" + vnum(pos) +
        " heading=" + fnum(rd<float>(F.obj, 0x14)) +
        " matXY=" + fnum(rd<float>(F.objMat, 0x10)) +
        " matYY=" + fnum(rd<float>(F.objMat, 0x14)));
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
// gaBulletInfo asli orig (base+0xD28A08): di-seed dari
// fabrikasi sebelum Update orig, dibaca balik sesudahnya.
unsigned char* g_origBullets = nullptr;
struct Sides {
    std::vector<GotPatch> patches;
    unsigned char savedBullets[8 * 0x38] = {};
    bool bulletsSaved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (bulletsSaved && g_origBullets)
            std::memcpy(g_origBullets, savedBullets,
                        sizeof savedBullets);
        g_origBullets = nullptr;
    }
};
void runBulletUpdate(void (*fn)(void), int side) {
    if (side == 0 && g_origBullets)
        std::memcpy(g_origBullets, g_fix[0].bullets,
                    sizeof g_fix[0].bullets);
    fn();
    if (side == 0 && g_origBullets)
        std::memcpy(g_fix[0].bullets, g_origBullets,
                    sizeof g_fix[0].bullets);
}

constexpr uint32_t kM_cannon = 1u << 0;
constexpr uint32_t kM_weather = 1u << 1;
constexpr uint32_t kM_fog = 1u << 2;
constexpr uint32_t kM_native = 1u << 3;
constexpr uint32_t kM_bmp = 1u << 4;
constexpr uint32_t kM_bullet = 1u << 5;
constexpr uint32_t kM_amb = 1u << 6;
constexpr uint32_t kM_creature = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_cannon | kM_creature},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderState),
     kM_cannon | kM_fog},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb",
     nullptr, reinterpret_cast<void*>(&rec_ProcessLineOfSight),
     kM_cannon | kM_bullet | kM_creature},
    {"_ZN7CVector9NormaliseEv", nullptr,
     reinterpret_cast<void*>(&rec_Normalise),
     kM_cannon | kM_bullet},
    {"_Z12CrossProductRK7CVectorS1_", nullptr,
     reinterpret_cast<void*>(&rec_CrossProduct), kM_cannon},
    {"_ZN11FxPrtMult_cC1Efffffff", "_ZN11FxPrtMult_cC2Efffffff",
     reinterpret_cast<void*>(&rec_FxPrtMultCtor), kM_cannon},
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
     nullptr, reinterpret_cast<void*>(&rec_FxAddParticle),
     kM_cannon},
    {"_ZN25CAEWaterCannonAudioEntity15ClearSplashInfoEv", nullptr,
     reinterpret_cast<void*>(&rec_ClearSplash), kM_cannon},
    {"_ZN25CAEWaterCannonAudioEntity13SetSplashInfoE7CVectorf",
     nullptr, reinterpret_cast<void*>(&rec_SetSplash), kM_cannon},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     nullptr, reinterpret_cast<void*>(&rec_Im3DTransform),
     kM_cannon},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti", nullptr,
     reinterpret_cast<void*>(&rec_Im3DRender), kM_cannon},
    {"_Z9RwIm3DEndv", nullptr,
     reinterpret_cast<void*>(&rec_Im3DEnd), kM_cannon},
    {"_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity",
     nullptr, reinterpret_cast<void*>(&rec_AreSounds), kM_weather},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_weather},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr,
     reinterpret_cast<void*>(&rec_LoadBank), kM_weather},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInitialise),
     kM_weather},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestNewSound), kM_weather},
    {"_ZN8CAESoundD1Ev", "_ZN8CAESoundD2Ev",
     reinterpret_cast<void*>(&rec_SoundDtor), kM_weather},
    {"_ZN10CCullZones12PlayerNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_PlayerNoRain),
     kM_weather | kM_amb},
    {"_ZN10CCullZones9CamNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_CamNoRain), kM_weather | kM_amb},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEff", nullptr,
     reinterpret_cast<void*>(&rec_RandomRangeF), kM_weather},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf", nullptr,
     reinterpret_cast<void*>(&rec_ResolveProbability), kM_weather},
    {"_ZN22CAETwinLoopSoundEntity18StopSoundAndForgetEv", nullptr,
     reinterpret_cast<void*>(&rec_TwinStop), kM_weather},
    {"_ZN22CAETwinLoopSoundEntity19UpdateTwinLoopSoundE7CVectorff",
     nullptr, reinterpret_cast<void*>(&rec_TwinUpdate), kM_weather},
    {"_ZN22CAETwinLoopSoundEntity23DoSoundsSwitchThisFrameEv",
     nullptr, reinterpret_cast<void*>(&rec_TwinSwitch), kM_weather},
    {"_ZN22CAETwinLoopSoundEntity10InitialiseEsssP14CAEAudioEntityttss",
     nullptr, reinterpret_cast<void*>(&rec_TwinInitialise),
     kM_weather},
    {"_ZN22CAETwinLoopSoundEntity17PlayTwinLoopSoundE7CVectorfffft",
     nullptr, reinterpret_cast<void*>(&rec_TwinPlay), kM_weather},
    {"_ZN7CSprite16InitSpriteBufferEv", nullptr,
     reinterpret_cast<void*>(&rec_InitSpriteBuffer), kM_fog},
    {"_ZN7CSprite17FlushSpriteBufferEv", nullptr,
     reinterpret_cast<void*>(&rec_FlushSpriteBuffer), kM_fog},
    {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb", nullptr,
     reinterpret_cast<void*>(&rec_CalcScreenCoors), kM_fog},
    {"_ZN7CSprite40RenderBufferedOneXLUSprite_Rotate_AspectEfffffhhhsffh",
     nullptr, reinterpret_cast<void*>(&rec_RenderBuffered), kM_fog},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
     nullptr, reinterpret_cast<void*>(&rec_ProcessVerticalLine),
     kM_fog},
    {"_Z15emu_ArraysResetv", nullptr,
     reinterpret_cast<void*>(&rec_ArraysReset), kM_native},
    {"_Z17RwStreamReadInt32P8RwStreamPij", nullptr,
     reinterpret_cast<void*>(&rec_StreamReadInt32), kM_native},
    {"_Z12RwStreamReadP8RwStreamPvj", nullptr,
     reinterpret_cast<void*>(&rec_StreamRead), kM_native},
    {"_Z22emu_ArraysVertexAttribjijhi", nullptr,
     reinterpret_cast<void*>(&rec_ArraysVertexAttrib), kM_native},
    {"_Z16emu_ArraysVertexPvjjj", nullptr,
     reinterpret_cast<void*>(&rec_ArraysVertex), kM_native},
    {"_Z15emu_ArraysStorehh", nullptr,
     reinterpret_cast<void*>(&rec_ArraysStore), kM_native},
    {"malloc", nullptr, reinterpret_cast<void*>(&rec_Malloc),
     kM_native},
    {"free", nullptr, reinterpret_cast<void*>(&rec_Free), kM_native},
    {"_Z8_rwerroriz", nullptr,
     reinterpret_cast<void*>(&rec_RwError), kM_bmp},
    {"_Z10RwErrorSetP7RwError", nullptr,
     reinterpret_cast<void*>(&rec_RwErrorSet), kM_bmp},
    {"_ZN4CPed14IsPointerValidEv", nullptr,
     reinterpret_cast<void*>(&rec_PedValid), kM_bullet},
    {"_ZN7CWeapon31CheckForShootingVehicleOccupantEPP7CEntityP9CColPoint11eWeaponTypeRK7CVectorS8_",
     nullptr, reinterpret_cast<void*>(&rec_CheckShooting),
     kM_bullet},
    {"_ZN4Fx_c12AddTyreBurstER7CVectorS1_", nullptr,
     reinterpret_cast<void*>(&rec_AddTyreBurst), kM_bullet},
    {"_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector",
     nullptr, reinterpret_cast<void*>(&rec_VehicleDamage),
     kM_bullet},
    {"_ZN12CFireManager9StartFireEP7CEntityS1_fhja", nullptr,
     reinterpret_cast<void*>(&rec_StartFireEnt), kM_bullet},
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf", nullptr,
     reinterpret_cast<void*>(&rec_IsSphereVisible), kM_bullet},
    {"_ZN4Fx_c15AddBulletImpactER7CVectorS1_iif", nullptr,
     reinterpret_cast<void*>(&rec_AddBulletImpact), kM_bullet},
    {"_ZN4CPed17GetLocalDirectionERK9CVector2D", nullptr,
     reinterpret_cast<void*>(&rec_GetLocalDirection), kM_bullet},
    {"_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi",
     nullptr, reinterpret_cast<void*>(&rec_GenerateDamage),
     kM_bullet},
    {"_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed", nullptr,
     reinterpret_cast<void*>(&rec_ReportCrime), kM_bullet},
    {"_ZN13CLocalisation5BloodEv", nullptr,
     reinterpret_cast<void*>(&rec_Blood), kM_bullet},
    {"_ZN4Fx_c8AddBloodER7CVectorS1_if", nullptr,
     reinterpret_cast<void*>(&rec_AddBlood), kM_bullet},
    {"_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj", nullptr,
     reinterpret_cast<void*>(&rec_FirstAssoc), kM_bullet},
    {"_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf",
     nullptr, reinterpret_cast<void*>(&rec_BlendAnimation),
     kM_bullet},
    {"_ZN21CAnimBlendAssociation14SetCurrentTimeEf", nullptr,
     reinterpret_cast<void*>(&rec_SetCurrentTime), kM_bullet},
    {"_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType",
     nullptr, reinterpret_cast<void*>(&rec_ObjectDamage), kM_bullet},
    {"_ZN9CPhysical15AddToMovingListEv", nullptr,
     reinterpret_cast<void*>(&rec_AddToMovingList), kM_bullet},
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_ApplyMoveForce), kM_bullet},
    {"_ZN12CAudioEngine15ReportBulletHitEP7CEntityhR7CVectorf",
     nullptr, reinterpret_cast<void*>(&rec_ReportBulletHit),
     kM_bullet},
    {"_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector", nullptr,
     reinterpret_cast<void*>(&rec_WasGlass), kM_bullet},
    {"_ZN5CHeli19TestSniperCollisionEP7CVectorS1_", nullptr,
     reinterpret_cast<void*>(&rec_TestSniper), kM_bullet},
    {"_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorS1_",
     nullptr, reinterpret_cast<void*>(&rec_RelativeToCamera),
     kM_amb},
    {"_ZN19CAEAudioEnvironment22GetDistanceAttenuationEf", nullptr,
     reinterpret_cast<void*>(&rec_DistanceAttenuation), kM_amb},
    {"_ZN6CStats28FindMostFavoriteRadioStationEv", nullptr,
     reinterpret_cast<void*>(&rec_FavouriteStation), kM_amb},
    {"_ZN12CAudioEngine9IsRadioOnEv", nullptr,
     reinterpret_cast<void*>(&rec_IsRadioOn), kM_amb},
    {"_ZN12CAudioEngine10StartRadioEaa", nullptr,
     reinterpret_cast<void*>(&rec_StartRadio), kM_amb},
    {"_ZN12CAudioEngine9StopRadioEP21tVehicleAudioSettingsh",
     nullptr, reinterpret_cast<void*>(&rec_StopRadio), kM_amb},
    {"_ZN12CAudioEngine24GetCurrentRadioStationIDEv", nullptr,
     reinterpret_cast<void*>(&rec_CurrentStation), kM_amb},
    {"_ZN12CAudioEngine20IsVehicleRadioActiveEv", nullptr,
     reinterpret_cast<void*>(&rec_VehicleRadioActive), kM_amb},
    {"_ZN12CAudioEngine24ReportFrontendAudioEventEiff", nullptr,
     reinterpret_cast<void*>(&rec_ReportFrontend), kM_amb},
    {"_Z13IsPostLoadingv", nullptr,
     reinterpret_cast<void*>(&rec_IsPostLoading), kM_amb},
    {"_ZN10CGameLogic17LaRiotsActiveHereEv", nullptr,
     reinterpret_cast<void*>(&rec_LaRiots), kM_amb},
    {"_ZN7CVector15NormaliseAndMagEv", nullptr,
     reinterpret_cast<void*>(&rec_NormaliseAndMag), kM_creature},
    {"_ZN8CGeneral16LimitRadianAngleEf", nullptr,
     reinterpret_cast<void*>(&rec_LimitRadianAngle), kM_creature},
    {"_ZN8CGeneral27GetRadianAngleBetweenPointsEffff", nullptr,
     reinterpret_cast<void*>(&rec_GetRadianAngle), kM_creature},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_creature},
    {"_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector", nullptr,
     reinterpret_cast<void*>(&rec_GetWaterLevel), kM_creature},
    {"_ZN7CMatrix14SetRotateZOnlyEf", nullptr,
     reinterpret_cast<void*>(&rec_SetRotateZOnly), kM_creature},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_MatrixUpdateRw), kM_creature},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
     nullptr, reinterpret_cast<void*>(&rec_TransformUpdateRw),
     kM_creature},
    {"_ZN7CEntity13UpdateRwFrameEv", nullptr,
     reinterpret_cast<void*>(&rec_UpdateRwFrame), kM_creature},
    {"_ZN6CWorld3AddEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_WorldAdd), kM_creature},
    {"_ZN6CWorld6RemoveEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_WorldRemove), kM_creature},
};

using CannonFn = void (*)(void*);
using WeatherFn = void (*)(void*);
using FogFn = void (*)();
using NativeFn = void* (*)(void*, void*);
using BmpSpanFn = int32_t (*)(void*, int32_t, unsigned char*,
                              int32_t, int32_t);
using BulletFn = void (*)();
using AmbFn = void (*)(void*);
using CreatureFn = void (*)(void*, float);
struct Fns {
    CannonFn cannon[2];
    WeatherFn weather[2];
    FogFn fog[2];
    NativeFn native[2];
    BmpSpanFn bmpSpan[2];
    BulletFn bullet[2];
    AmbFn amb[2];
    CreatureFn creature[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN12CWaterCannon6RenderEv", f.cannon[0],
                f.cannon[1]) ||
        !c.pair("_ZN21CAEWeatherAudioEntity7ServiceEv", f.weather[0],
                f.weather[1]) ||
        !c.pair("_ZN12CPointLights15RenderFogEffectEv", f.fog[0],
                f.fog[1]) ||
        !c.pair("_Z21_rpGeometryNativeReadP8RwStreamP10RpGeometry",
                f.native[0], f.native[1]) ||
        !c.pair("_ZL15BMPImageSetSpanP7RwImageiPhii", f.bmpSpan[0],
                f.bmpSpan[1]) ||
        !c.pair("_ZN11CBulletInfo6UpdateEv", f.bullet[0],
                f.bullet[1]) ||
        !c.pair("_ZN23CAEAmbienceTrackManager28UpdateAmbienceTrackAndVolumeEv",
                f.amb[0], f.amb[1]) ||
        !c.pair("_ZN15WaterCreature_c6UpdateEf", f.creature[0],
                f.creature[1]))
        return false;
    bool ok = true;
    if (want & kM_bullet) {
        Dl_info info{};
        if (dladdr(reinterpret_cast<void*>(f.bullet[0]),
                   &info) &&
            info.dli_fbase) {
            g_origBullets =
                static_cast<unsigned char*>(info.dli_fbase) +
                0xD28A08;
            std::memcpy(s.savedBullets, g_origBullets,
                        sizeof s.savedBullets);
            s.bulletsSaved = true;
        }
        c.check(g_origBullets != nullptr,
                "w89 gaBulletInfo orig by-address");
        if (!g_origBullets) ok = false;
    }
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.cannon[side]);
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
                    (std::string("w89 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            const char* alt;
            void* value;
            uint32_t mask;
            bool revOnly = false; // orig by-address, tanpa GOT
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"TheCamera", "_Z9TheCamera", (void*)F.camera,
             kM_cannon | kM_fog | kM_bullet | kM_amb | kM_creature},
            {"g_fx", "_Z4g_fx", (void*)F.fxStorage,
             kM_cannon | kM_bullet},
            {"_ZN6CTimer12ms_fTimeStepE", nullptr,
             (void*)&F.timeStep, kM_cannon | kM_bullet},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_fog | kM_bullet},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_weather | kM_amb},
            {"_ZN8CWeather4RainE", nullptr, (void*)&F.rainF,
             kM_weather},
            {"_ZN8CWeather9SandstormE", nullptr,
             (void*)&F.sandstorm, kM_amb},
            {"_ZN8CWeather14UnderWaternessE", nullptr,
             (void*)&F.underWater, kM_amb},
            {"_ZN8CWeather9FoggynessE", nullptr,
             (void*)&F.foggyness, kM_fog},
            {"AEAudioHardware", nullptr, (void*)F.audioHw,
             kM_weather},
            {"AESoundManager", nullptr, (void*)F.soundMgr,
             kM_weather},
            {"AudioEngine", "_Z11AudioEngine", (void*)F.audioEngine,
             kM_bullet | kM_amb},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE", nullptr,
             (void*)&F.volumesPtr, kM_weather},
            {"_ZN21CAEWeatherAudioEntity14m_sfRainVolumeE", nullptr,
             (void*)&F.rainVol, kM_weather},
            {"_ZN21CAEWeatherAudioEntity23m_snLastRainDropSoundIDE",
             nullptr, (void*)&F.lastDrop, kM_weather},
            {"_ZN21CAEWeatherAudioEntity13m_sRainSoundLE", nullptr,
             (void*)F.rainL, kM_weather},
            {"_ZN21CAEWeatherAudioEntity13m_sRainSoundRE", nullptr,
             (void*)F.rainR, kM_weather},
            {"_ZN12CCutsceneMgr10ms_runningE", nullptr,
             (void*)&F.cutsceneRunning, kM_fog},
            {"gpCloudTex", "_Z10gpCloudTex", (void*)F.cloudTexPtrs,
             kM_fog},
            {"_ZN12CPointLights7aLightsE", nullptr, (void*)F.lights,
             kM_fog},
            {"_ZN12CPointLights9NumLightsE", nullptr,
             (void*)&F.numLights, kM_fog},
            {"_ZN12CPointLights15aCachedMapReadsE", nullptr,
             (void*)F.cacheReads, kM_fog},
            {"_ZN12CPointLights21aCachedMapReadResultsE", nullptr,
             (void*)F.cacheResults, kM_fog},
            {"_ZN12CPointLights15NextCachedValueE", nullptr,
             (void*)&F.nextCached, kM_fog},
            {"_Z15modelNightBoost", "modelNightBoost",
             (void*)&F.nightBoost, kM_native},
            {"_Z20modelForceColorAlpha", "modelForceColorAlpha",
             (void*)&F.forceAlpha, kM_native},
            {"_Z12gaBulletInfo", "gaBulletInfo", (void*)F.bullets,
             kM_bullet, true},
            {"_ZN6CWorld16bIncludeDeadPedsE", nullptr,
             (void*)&F.incDead, kM_bullet},
            {"_ZN6CWorld16bIncludeCarTyresE", nullptr,
             (void*)&F.incTyres, kM_bullet},
            {"_ZN6CWorld14bIncludeBikersE", nullptr,
             (void*)&F.incBikers, kM_bullet},
            {"_ZN6CWorld13pIgnoreEntityE", nullptr,
             (void*)&F.ignoreEnt, kM_bullet},
            {"gFireManager", "_Z12gFireManager", (void*)F.fireMgr,
             kM_bullet},
            {"_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE",
             nullptr, (void*)&F.dnParam, kM_bullet},
            {"PlayerSniperBulletStart",
             "_Z23PlayerSniperBulletStart", (void*)&F.sniperStart,
             kM_bullet},
            {"PlayerSniperBulletEnd", "_Z21PlayerSniperBulletEnd",
             (void*)&F.sniperEnd, kM_bullet},
            {"_ZN11CAudioZones10m_aSpheresE", nullptr,
             (void*)F.spheres, kM_amb},
            {"_ZN11CAudioZones8m_aBoxesE", nullptr, (void*)F.boxes,
             kM_amb},
            {"_ZN11CAudioZones18m_NumActiveSpheresE", nullptr,
             (void*)&F.numSpheres, kM_amb},
            {"_ZN11CAudioZones16m_NumActiveBoxesE", nullptr,
             (void*)&F.numBoxes, kM_amb},
            {"_ZN11CAudioZones16m_aActiveSpheresE", nullptr,
             (void*)F.activeSpheres, kM_amb},
            {"_ZN11CAudioZones14m_aActiveBoxesE", nullptr,
             (void*)F.activeBoxes, kM_amb},
            {"_ZN22WaterCreatureManager_c21ms_waterCreatureInfosE",
             nullptr, (void*)F.infos, kM_creature},
            {"_Z18g_waterCreatureMan", "g_waterCreatureMan",
             (void*)F.creatureMgr, kM_creature},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            if (g.revOnly && side == 0) continue;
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
                    (std::string("w89 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w89 GOT patch sink+global sisa-kecil");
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

} // namespace wave89

// ------------------------------------------------------------- cases
DT_TEST(wave89, w89_water_cannon, "_ZN12CWaterCannon6RenderEv") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_cannon)) return;
    auto setPoint = [](Fixture& F, int idx, Vec3 pos) {
        wr<Vec3>(F.cannon, 0x0C + idx * 12, pos);
        F.cannon[0x30C + idx] = 1;
    };
    script(c, {"RwRenderStateSet(8,imm0)",
               "CAEWaterCannonAudioEntity::ClearSplashInfo(CANNON+0x330)",
               "RwRenderStateSet(14,imm0)"},
           {"RwIm3DTransform", "FxSystem_c::AddParticle"},
           "w89 cannon tanpa titik", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.cannon, 0x04, 5);
               setQ(qRand, {7});
               f.cannon[side](F.cannon);
               dumpCannon();
           });
    script(c, {"CrossProduct((-1.000000,0.000000,0.000000)",
               "FxSystem_c::AddParticle(FXSYSB",
               "CAEWaterCannonAudioEntity::SetSplashInfo(CANNON+0x330",
               "RwIm3DRenderIndexedPrimitive(3,18"},
           {}, "w89 cannon segmen + splash", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.cannon, 0x04, 5);
               setPoint(F, 5, Vec3{5.0f, 0.0f, 0.0f});
               setPoint(F, 4, Vec3{4.0f, 0.0f, 0.0f});
               setPoint(F, 3, Vec3{3.0f, 0.0f, 0.0f});
               setPoint(F, 2, Vec3{2.0f, 0.0f, 0.0f});
               // rand: buang 1, side[1..2] 6, splash vel 3.
               setQ(qRand, {11, 1073741824, 0, 0, 0, 1073741824,
                            0, 536870912, 1073741824, 0});
               setQ(qLos, {0, 0, 1});
               setQ(qIm3d, {1, 0, 1});
               g_pre.colPos = Vec3{2.5f, 0.0f, 0.0f};
               g_pre.colNormal = Vec3{0.0f, 0.0f, 1.0f};
               f.cannon[side](F.cannon);
               dumpCannon();
           });
    script(c, {"RwIm3DTransform(12"},
           {"SetSplashInfo"},
           "w89 cannon jauh + wrap", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.cannon, 0x04, 0);
               setPoint(F, 0, Vec3{100.0f, 0.0f, 0.0f});
               setPoint(F, 31, Vec3{31.0f, 0.0f, 0.0f});
               setPoint(F, 30, Vec3{30.0f, 0.0f, 0.0f});
               setQ(qRand, {3, 0, 1073741824, 0, 1073741824, 0,
                            0});
               setQ(qLos, {0});
               setQ(qIm3d, {1});
               f.cannon[side](F.cannon);
               dumpCannon();
           });
}

DT_TEST(wave89, w89_weather_svc,
        "_ZN21CAEWeatherAudioEntity7ServiceEv") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_weather)) return;
    script(c, {"CAETwinLoopSoundEntity::StopSoundAndForget(RAINL)",
               "CAETwinLoopSoundEntity::StopSoundAndForget(RAINR)",
               "state rainVol=-100.000000"},
           {"AreSoundsOfThisEventPlaying"},
           "w89 weather indoor fade-stop", [&](int side) {
               Fixture& F = g_fix[side];
               F.currArea = 1;
               F.rainVol = -49.8f;
               wr<uint16_t>(F.rainL, 0xA0, 1);
               wr<uint16_t>(F.rainR, 0xA0, 1);
               f.weather[side](F.weatherEnt);
               dumpWeather();
           });
    script(c, {"CAESound::Initialise(STACK,0,0,WEATHERENT",
               "event=3", "event=4", "event=5",
               "CAETwinLoopSoundEntity::Initialise(RAINL,6,1,0",
               "CAETwinLoopSoundEntity::PlayTwinLoopSound(RAINR",
               "state rainVol=-19.500000"},
           {"LoadSoundBank"},
           "w89 weather city wind rain start", [&](int side) {
               Fixture& F = g_fix[side];
               F.rainF = 0.6f;
               F.rainVol = -20.0f;
               setQ(qAreSounds, {0, 0, 0});
               setQ(qBank, {1, 1, 1, 1, 1});
               setQ(qNoRainP, {0});
               setQ(qNoRainC, {0});
               f.weather[side](F.weatherEnt);
               dumpWeather();
           });
    script(c, {"CAEAudioHardware::LoadSoundBank(AUDIOHW,59,0)",
               "CAETwinLoopSoundEntity::UpdateTwinLoopSound(RAINL",
               "event=-777,env=3", "state rainVol=-30.500000",
               "lastDrop=3"},
           {"CAETwinLoopSoundEntity::Initialise"},
           "w89 weather bank hilang + raindrop", [&](int side) {
               Fixture& F = g_fix[side];
               F.rainVol = -30.0f;
               F.lastDrop = 11;
               wr<uint16_t>(F.rainL, 0xA0, 1);
               wr<uint16_t>(F.rainR, 0xA0, 1);
               setQ(qAreSounds, {0, 1, 0});
               setQ(qBank, {0, 0});
               setQ(qTwinSwitch, {1, 0});
               setQ(qRandRangeF, {-200});
               setQ(qProb, {1});
               f.weather[side](F.weatherEnt);
               dumpWeather();
           });
    script(c, {"CCullZones::PlayerNoRain()->1",
               "state rainVol=-100.000000"},
           {"CCullZones::CamNoRain"},
           "w89 weather player-no-rain stop", [&](int side) {
               Fixture& F = g_fix[side];
               F.rainF = 1.0f;
               F.rainVol = -60.0f;
               wr<uint16_t>(F.rainL, 0xA0, 1);
               setQ(qAreSounds, {1, 1, 1});
               setQ(qNoRainP, {1});
               f.weather[side](F.weatherEnt);
               dumpWeather();
           });
    script(c, {"CAEAudioHardware::LoadSoundBank(AUDIOHW,105,6)",
               "state rainVol=-10.500000"},
           {"PlayTwinLoopSound", "RAINR"},
           "w89 weather bank rain kiri hilang", [&](int side) {
               Fixture& F = g_fix[side];
               F.rainF = 0.21f;
               F.rainVol = -10.0f;
               F.volumes[143] = 0;
               setQ(qAreSounds, {1, 1, 1});
               setQ(qNoRainP, {0});
               setQ(qNoRainC, {0});
               setQ(qBank, {0});
               f.weather[side](F.weatherEnt);
               dumpWeather();
           });
}

DT_TEST(wave89, w89_fog_effect,
        "_ZN12CPointLights15RenderFogEffectEv") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_fog)) return;
    auto setLight = [](Fixture& F, int idx, Vec3 coors, Vec3 dir,
                       float r, float g, float b, uint8_t type,
                       uint8_t fog) {
        unsigned char* l = F.lights + idx * 0x38;
        wr<Vec3>(l, 0x00, coors);
        wr<Vec3>(l, 0x0C, dir);
        wr<float>(l, 0x18, 10.0f);
        wr<float>(l, 0x1C, r);
        wr<float>(l, 0x20, g);
        wr<float>(l, 0x24, b);
        l[0x30] = type;
        l[0x31] = fog;
    };
    script(c, {"state numLights=1"}, {"RwRenderStateSet"},
           "w89 fog cutscene", [&](int side) {
               Fixture& F = g_fix[side];
               F.cutsceneRunning = 1;
               F.numLights = 1;
               f.fog[side]();
               dumpFog();
           });
    script(c, {"RwRenderStateSet(1,CLOUDRASTER)",
               "CSprite::InitSpriteBuffer()",
               "CSprite::FlushSpriteBuffer()"},
           {"RenderBufferedOneXLUSprite"},
           "w89 fog tanpa light", [&](int side) {
               f.fog[side]();
               dumpFog();
           });
    script(c, {"CWorld::ProcessVerticalLine((0.000000,0.000000,5.000000)",
               "CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(",
               "nextCached=1"},
           {}, "w89 fog grid point + cache", [&](int side) {
               Fixture& F = g_fix[side];
               F.numLights = 4;
               setLight(F, 0, Vec3{0.0f, 0.0f, 5.0f},
                        Vec3{0.0f, 0.0f, 0.0f}, 1.0f, 0.5f, 0.25f,
                        0, 1);
               // Cache-hit: coors sama, only-fog always.
               setLight(F, 1, Vec3{0.0f, 0.0f, 5.0f},
                        Vec3{0.0f, 0.0f, 0.0f}, 0.5f, 0.5f, 0.5f,
                        3, 2);
               setLight(F, 2, Vec3{0.0f, 0.0f, 5.0f},
                        Vec3{0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                        2, 1);
               setLight(F, 3, Vec3{0.0f, 0.0f, 5.0f},
                        Vec3{0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                        0, 0);
               setQ(qVertLine, {1});
               g_pre.groundZ = 2.0f;
               f.fog[side]();
               dumpFog();
           });
    script(c, {"CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect("},
           {}, "w89 fog directional + foggyness nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.foggyness = 0.0f;
               F.numLights = 2;
               setLight(F, 0, Vec3{0.0f, 0.0f, 5.0f},
                        Vec3{0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                        0, 1);
               setLight(F, 1, Vec3{0.0f, 0.0f, 5.0f},
                        Vec3{1.0f, 0.0f, 0.0f}, 1.0f, 0.5f, 0.25f,
                        1, 2);
               g_pre.groundZ = 3.0f;
               f.fog[side]();
               dumpFog();
           });
    script(c, {"CWorld::ProcessVerticalLine", "nextCached=0"},
           {"RenderBufferedOneXLUSprite"},
           "w89 fog vertical-line gagal", [&](int side) {
               Fixture& F = g_fix[side];
               F.numLights = 1;
               setLight(F, 0, Vec3{0.0f, 0.0f, 5.0f},
                        Vec3{0.0f, 0.0f, 0.0f}, 1.0f, 1.0f, 1.0f,
                        0, 1);
               setQ(qVertLine, {0});
               f.fog[side]();
               dumpFog();
           });
}

DT_TEST(wave89, w89_native_read,
        "_Z21_rpGeometryNativeReadP8RwStreamP10RpGeometry") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_native)) return;
    auto seedGeom = [](Fixture& F, uint32_t flags, int32_t verts,
                       int32_t texSets) {
        wr<uint32_t>(F.geometry, 0x10, flags);
        wr<int32_t>(F.geometry, 0x1C, verts);
        wr<int32_t>(F.geometry, 0x24, texSets);
    };
    script(c, {"state ret=GEOMETRY"}, {"emu_ArraysReset"},
           "w89 native tanpa flag", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(F, 0x8, 3, 1);
               void* ret = f.native[side](F.streamObj, F.geometry);
               dumpNative(ret);
           });
    script(c, {"emu_ArraysVertexAttrib(3,4,5121,1,12)",
               "emu_ArraysVertexAttrib(6,4,5121,1,16)",
               "emu_ArraysStore(0,1)->4660",
               "state ret=GEOMETRY", "numTex=1"},
           {}, "w89 native warna night-boost", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(F, 0x1000000u | 0x84u, 3, 2);
               F.nightBoost = 1;
               setQ(qStreamInt,
                    {3, 0, 0, 0, 3, 20, 0, 3, 2, 1, 4, 20, 12,
                     6, 2, 1, 4, 20, 16});
               g_pre.streamBytes.assign(60, 0);
               for (int i = 0; i < 60; ++i)
                   g_pre.streamBytes[i] =
                       (unsigned char)(i * 37 + 250);
               void* ret = f.native[side](F.streamObj, F.geometry);
               dumpNative(ret);
           });
    script(c, {"emu_ArraysVertex(MALLOC"},
           {}, "w89 native force-alpha", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(F, 0x1000000u, 2, 1);
               F.forceAlpha = 1;
               setQ(qStreamInt,
                    {2, 3, 2, 1, 4, 8, 0, 6, 2, 1, 4, 8, 4});
               g_pre.streamBytes.assign(16, 0x11);
               void* ret = f.native[side](F.streamObj, F.geometry);
               dumpNative(ret);
           });
    script(c, {"emu_ArraysVertexAttrib(1,2,5122,0,0)",
               "emu_ArraysVertexAttrib(2,2,5123,1,2)",
               "emu_ArraysVertexAttrib(4,4,5120,0,4)",
               "emu_ArraysVertexAttrib(5,4,0,0,6)",
               "emu_ArraysVertexAttrib(7,1,0,1,7)"},
           {}, "w89 native format beragam", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(F, 0x1000000u, 2, 0);
               setQ(qStreamInt,
                    {5, 1, 3, 0, 2, 8, 0, 2, 4, 1, 2, 8, 2,
                     4, 1, 0, 4, 8, 4, 5, 5, 0, 4, 8, 6,
                     7, 9, 1, 1, 8, 7});
               g_pre.streamBytes.assign(16, 0x22);
               void* ret = f.native[side](F.streamObj, F.geometry);
               dumpNative(ret);
           });
    script(c, {"state ret=imm0"}, {"emu_ArraysVertex("},
           "w89 native read nol", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(F, 0x1000000u, 3, 1);
               setQ(qStreamInt, {1, 0, 0, 0, 3, 12, 0});
               void* ret = f.native[side](F.streamObj, F.geometry);
               dumpNative(ret);
           });
    script(c, {"malloc(0)", "state ret=imm0"},
           {"emu_ArraysStore"},
           "w89 native numVertices nol", [&](int side) {
               Fixture& F = g_fix[side];
               seedGeom(F, 0x1000000u, 0, 1);
               setQ(qStreamInt, {1, 0, 0, 0, 3, 12, 0});
               void* ret = f.native[side](F.streamObj, F.geometry);
               dumpNative(ret);
           });
}

DT_TEST(wave89, w89_bmp_span, "_ZL15BMPImageSetSpanP7RwImageiPhii") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_bmp)) return;
    script(c, {"span img=4 src=1 bRGB=0 ret=nonzero",
               "span img=32 src=24 bRGB=1 ret=nonzero",
               "_rwerror(0x80000008)",
               "span img=8 src=24 bRGB=0 ret=zero"},
           {}, "w89 bmp span semua konversi", [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 256; ++i) {
                   F.span[i] = (unsigned char)(i * 29 + 7);
                   F.palette[i * 4 + 0] = (unsigned char)i;
                   F.palette[i * 4 + 1] = (unsigned char)(255 - i);
                   F.palette[i * 4 + 2] = (unsigned char)(i * 3);
                   F.palette[i * 4 + 3] = 0x55;
               }
               wr<int32_t>(F.image, 0x04, 10);
               wr<int32_t>(F.image, 0x10, 64);
               wr<void*>(F.image, 0x18, F.pixels);
               wr<void*>(F.image, 0x20, F.palette);
               const int combos[][3] = {
                   {4, 1, 0}, {8, 1, 0}, {32, 1, 0}, {4, 4, 0},
                   {8, 4, 0}, {32, 4, 0}, {8, 8, 0}, {32, 8, 0},
                   {32, 15, 0}, {32, 16, 0}, {32, 24, 1},
                   {32, 24, 0}, {32, 32, 0}, {8, 24, 0},
               };
               for (const auto& combo : combos) {
                   std::memset(F.pixels, 0xAA, sizeof F.pixels);
                   wr<int32_t>(F.image, 0x0C, combo[0]);
                   int32_t ret = f.bmpSpan[side](
                       F.image, 2, F.span, combo[1], combo[2]);
                   out("span img=" + num(combo[0]) +
                       " src=" + num(combo[1]) +
                       " bRGB=" + num(combo[2]) + " ret=" +
                       (ret ? "nonzero" : "zero") + " pixels=" +
                       hexBytes(F.pixels + 128, 48));
               }
               // Width nol: sukses tanpa menulis.
               std::memset(F.pixels, 0xAA, sizeof F.pixels);
               wr<int32_t>(F.image, 0x04, 0);
               wr<int32_t>(F.image, 0x0C, 8);
               int32_t ret = f.bmpSpan[side](F.image, 0, F.span, 8, 0);
               out("span width0 ret=" +
                   std::string(ret ? "nonzero" : "zero") +
                   " pixels=" + hexBytes(F.pixels, 8));
           });
}

DT_TEST(wave89, w89_bullet_upd, "_ZN11CBulletInfo6UpdateEv") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_bullet)) return;
    auto setBullet = [](Fixture& F, int idx, int32_t type, void* owner,
                        float expires, bool active, Vec3 pos, Vec3 vel,
                        int16_t damage) {
        unsigned char* b = F.bullets + idx * 0x38;
        wr<int32_t>(b, 0x00, type);
        wr<void*>(b, 0x08, owner);
        wr<float>(b, 0x10, expires);
        b[0x14] = active ? 1 : 0;
        wr<Vec3>(b, 0x18, pos);
        wr<Vec3>(b, 0x24, vel);
        wr<int16_t>(b, 0x30, damage);
    };
    auto setEntType = [](unsigned char* e, uint8_t type) {
        e[0x5A] = type;
    };
    script(c, {"CPed::IsPointerValid(OWNER)->0",
               "b0[type=22,owner=null", "b1[type=22,owner=null",
               "act=0,pos=(1.000000,0.000000,0.000000)]",
               "b2[type=22,owner=null,exp=20000.000000,act=0"},
           {"CheckForShootingVehicleOccupant"},
           "w89 bullet invalid expired oob", [&](int side) {
               Fixture& F = g_fix[side];
               F.timeStep = 2.0f;
               setEntType(F.ownerEnt, 3);
               setBullet(F, 0, 22, F.ownerEnt, 20000.0f, false,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{0.0f, 0.0f, 0.0f}, 10);
               setBullet(F, 1, 22, nullptr, 5000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{1.0f, 0.0f, 0.0f}, 10);
               setBullet(F, 2, 22, nullptr, 20000.0f, true,
                         Vec3{2999.5f, 0.0f, 0.0f},
                         Vec3{2.0f, 0.0f, 0.0f}, 10);
               setQ(qPedValid, {0});
               setQ(qLos, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CVehicle::BurstTyre[vtable45](HIT,13,1)",
               "Fx_c::AddTyreBurst(FX,"},
           {"InflictDamage"},
           "w89 bullet tyre burst", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 2);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               g_pre.colPiece = 13;
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CVehicle::InflictDamage(HIT,OWNER,37,25.000000",
               "CFireManager::StartFire(FIREMGR,HIT,OWNER"},
           {"AddBulletImpact"},
           "w89 bullet flamethrower vehicle", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 2);
               setEntType(F.ownerEnt, 3);
               setBullet(F, 0, 37, F.ownerEnt, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qPedValid, {1});
               setQ(qLos, {1});
               g_pre.colPiece = 0;
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"Fx_c::AddBulletImpact(FX,"},
           {"StartFire"},
           "w89 bullet vehicle impact visible", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 2);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSphereVis, {1});
               g_pre.colPiece = 0;
               g_pre.colLighting = 0x21;
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CCamera::IsSphereVisible(CAMERA"},
           {"AddBulletImpact"},
           "w89 bullet vehicle impact invisible", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 2);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSphereVis, {0});
               g_pre.colPiece = 0;
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CWeapon::GenerateDamageEvent(HIT,OWNER,22,25,9,2)",
               "CCrime::ReportCrime(5,HIT,OWNER)",
               "Fx_c::AddBlood(FX,"},
           {}, "w89 bullet ped damage crime blood", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 3);
               setEntType(F.ownerEnt, 3);
               wr<int32_t>(F.hitEnt, 0x54C, 10);
               wr<int32_t>(F.hitEnt, 0x720, 6);
               wr<float>(F.hitEnt, 0x188, 0.75f);
               wr<void*>(F.hitEnt, 0x18, F.hitMat);
               wr<Vec3>(F.hitMat, 0x30, Vec3{6.0f, 1.0f, 0.0f});
               setBullet(F, 0, 22, F.ownerEnt, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qPedValid, {1});
               setQ(qLos, {1});
               setQ(qLocalDir, {258});
               setQ(qBlood, {1});
               g_pre.colPiece = 9;
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CAnimManager::BlendAnimation(CLUMP",
               "CAnimBlendAssociation::SetCurrentTime(ASSOC",
               "assocBits=fff7"},
           {"GenerateDamageEvent"},
           "w89 bullet ped dead anim", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 3);
               wr<int32_t>(F.hitEnt, 0x54C, 55);
               wr<void*>(F.hitEnt, 0x20, F.clump);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qBlood, {1});
               setQ(qFirstAssoc, {1});
               setQ(qAssoc, {1});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"playerDataC0=123"},
           {"ObjectDamage"},
           "w89 bullet building record", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 1);
               setEntType(F.ownerEnt, 3);
               wr<int16_t>(F.hitEnt, 0x32, 123);
               wr<void*>(F.ownerEnt, 0x540, F.playerData);
               setBullet(F, 0, 22, F.ownerEnt, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qPedValid, {1});
               setQ(qLos, {1});
               setQ(qSphereVis, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CObject::ObjectDamage(HIT,302.000000",
               "CObject::ObjectDamage(HIT,50.000000"},
           {}, "w89 bullet object break threshold", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 4);
               F.hitEnt[0x1A8] = 200;
               wr<void*>(F.hitEnt, 0x1C4, F.objectInfo);
               wr<int32_t>(F.objectInfo, 0x4C, 2);
               wr<float>(F.objectInfo, 0x38, 2.0f);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSphereVis, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CObject::ObjectDamage(HIT,151.000000"},
           {}, "w89 bullet object break info1", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 4);
               F.hitEnt[0x1A8] = 255;
               wr<void*>(F.hitEnt, 0x1C4, F.objectInfo);
               wr<int32_t>(F.objectInfo, 0x4C, 1);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSphereVis, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CEntity::SetIsStatic[vtable5](HIT,0)",
               "CPhysical::AddToMovingList(HIT)",
               "CObject::ObjectDamage(HIT,50.000000"},
           {"ApplyMoveForce"},
           "w89 bullet object static unfreeze", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 4);
               F.hitEnt[0x1A8] = 10;
               wr<void*>(F.hitEnt, 0x1C4, F.objectInfo);
               wr<float>(F.objectInfo, 0x18, 1.0f);
               wr<float>(F.objectInfo, 0x14, 0.0f);
               wr<uint64_t>(F.hitEnt, 0x28, 0x40004u);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSphereVis, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CPhysical::ApplyMoveForce(HIT,(7.500000,0.000000,0.000000))"},
           {"SetIsStatic"},
           "w89 bullet object move force", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 4);
               F.hitEnt[0x1A8] = 10;
               wr<void*>(F.hitEnt, 0x1C4, F.objectInfo);
               wr<float>(F.objectInfo, 0x18, 1.0f);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSphereVis, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CAudioEngine::ReportBulletHit(AUDIOENGINE,HIT,7",
               "CGlass::WasGlassHitByBullet(HIT",
               "CHeli::TestSniperCollision(SNIPERSTART="},
           {}, "w89 bullet sniper hit", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 1);
               setBullet(F, 0, 34, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSphereVis, {0});
               g_pre.colNormal = Vec3{-1.0f, 0.0f, 0.0f};
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"b1[type=22,owner=null,exp=20000.000000,act=0"},
           {}, "w89 bullet stale entity miss", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 1);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setBullet(F, 1, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 5.0f, 0.0f},
                         Vec3{1.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1, 0});
               setQ(qSphereVis, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
    script(c, {"CheckForShootingVehicleOccupant(ent=HIT2"},
           {}, "w89 bullet occupant swap", [&](int side) {
               Fixture& F = g_fix[side];
               setEntType(F.hitEnt, 2);
               setEntType(F.hitEnt2, 1);
               setBullet(F, 0, 22, nullptr, 20000.0f, true,
                         Vec3{0.0f, 0.0f, 0.0f},
                         Vec3{10.0f, 0.0f, 0.0f}, 25);
               setQ(qLos, {1});
               setQ(qSwapEnt, {1});
               setQ(qSphereVis, {0});
               runBulletUpdate(f.bullet[side], side);
               dumpBullets();
           });
}

DT_TEST(wave89, w89_ambience,
        "_ZN23CAEAmbienceTrackManager28UpdateAmbienceTrackAndVolumeEv") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_amb)) return;
    auto setMgr = [](Fixture& F, int32_t status, int32_t reqTrack,
                     int32_t special, int8_t station, float volume,
                     float freq) {
        unsigned char* m = F.ambMgr;
        m[0x00] = 0;
        m[0x01] = 0;
        m[0x02] = 0;
        wr<int8_t>(m, 0x03, station);
        wr<int32_t>(m, 0x08, status);
        wr<int32_t>(m, 0x0C, special);
        wr<float>(m, 0x18, volume);
        wr<float>(m, 0x1C, freq);
        wr<int32_t>(m, 0x20, reqTrack);
    };
    auto setSphere = [](Fixture& F, int16_t sound, Vec3 coors) {
        F.numSpheres = 1;
        F.activeSpheres[0] = 0;
        wr<int16_t>(F.spheres, 0x08, sound);
        wr<Vec3>(F.spheres, 0x0C, coors);
    };
    script(c, {"state override=1", "startBegin=1", "status=0",
               "volume=-2.000000", "reqTrack=42"},
           {"StartRadio"},
           "w89 ambience special mission", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, 42, -1, -100.0f, 1.0f);
               setQ(qRadioOn, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"status=0", "reqTrack=167", "volume=-34.000000"},
           {}, "w89 ambience sandstorm", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, -1, -1, -100.0f, 1.0f);
               F.sandstorm = 0.1f;
               setQ(qNoRainP, {0});
               setQ(qNoRainC, {0});
               setQ(qRadioOn, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"CAEAudioEnvironment::GetPositionRelativeToCamera(",
               "volume=-9.000000", "reqTrack=140"},
           {}, "w89 ambience zona sphere jarak", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 3, 140, -1, -1, -10.0f, 1.0f);
               setSphere(F, 5, Vec3{3.0f, 4.0f, 0.0f});
               setQ(qRadioOn, {0});
               setQ(qAtten, {-200});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"CAudioEngine::StartRadio(AUDIOENGINE,1,2)"},
           {"StopRadio"},
           "w89 ambience zona box radio start", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, -1, -1, -100.0f, 1.0f);
               F.numBoxes = 1;
               F.activeBoxes[0] = 0;
               wr<int16_t>(F.boxes, 0x08, 52);
               setQ(qRadioOn, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"CAudioEngine::StopRadio(AUDIOENGINE,null,0)"},
           {"StartRadio"},
           "w89 ambience zona radio ganti", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, -1, -1, -100.0f, 1.0f);
               setSphere(F, 53, Vec3{0.0f, 0.0f, 0.0f});
               setQ(qRadioOn, {1});
               setQ(qStation, {3});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"CStats::FindMostFavoriteRadioStation()->7",
               "station=7"},
           {"StartRadio", "StopRadio"},
           "w89 ambience favourite station", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, -1, -1, -100.0f, 1.0f);
               setSphere(F, 30, Vec3{0.0f, 0.0f, 0.0f});
               setQ(qFavourite, {7});
               setQ(qRadioOn, {1});
               setQ(qStation, {7});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"zone sound=4", "zone sound=67", "zone sound=99",
               "reqTrack=171"},
           {}, "w89 ambience sapuan tabel zona", [&](int side) {
               Fixture& F = g_fix[side];
               const int sounds[] = {4, 8, 12, 15, 17, 19, 20, 21,
                                     23, 24, 25, 26, 28, 34, 36, 37,
                                     39, 41, 44, 48, 50, 51, 64, 66,
                                     67, 99, -1};
               std::vector<long long> radio(64, 0);
               setQ(qRadioOn, radio);
               // Kamera z=1000 untuk zona 4.
               wr<float>(F.camera, 0x0C, 1000.0f);
               for (int sound : sounds) {
                   setMgr(F, 8, -1, -1, -1, -100.0f, 1.0f);
                   setSphere(F, (int16_t)sound,
                             Vec3{0.0f, 0.0f, 0.0f});
                   out("zone sound=" + num(sound));
                   f.amb[side](F.ambMgr);
                   dumpAmbience();
               }
           });
    script(c, {"volume=-20.400000"}, {},
           "w89 ambience fade track beda", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 3, 999, -1, -1, -20.0f, 1.0f);
               setSphere(F, 8, Vec3{0.0f, 0.0f, 0.0f});
               setQ(qRadioOn, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"status=4", "override=0"}, {},
           "w89 ambience fade stop", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 3, 999, -1, -1, -41.0f, 1.0f);
               setSphere(F, 41, Vec3{0.0f, 0.0f, 0.0f});
               setQ(qRadioOn, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"reqTrack=174", "freq=0.062500"}, {},
           "w89 ambience underwater start", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, -1, -1, -100.0f, 1.0f);
               F.underWater = 1.0f;
               setQ(qRadioOn, {0});
               setQ(qPostLoad, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"volume=-19.000000", "freq=0.500000"}, {},
           "w89 ambience underwater playing", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 3, 174, -1, -1, -20.0f, 0.75f);
               F.underWater = 1.0f;
               setQ(qRadioOn, {0});
               setQ(qPostLoad, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"volume=-20.400000", "freq=0.750000"}, {},
           "w89 ambience underwater fade", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 3, 999, -1, -1, -20.0f, 1.0f);
               F.underWater = 1.0f;
               setQ(qRadioOn, {0});
               setQ(qPostLoad, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"reqTrack=166", "status=0"}, {},
           "w89 ambience riot", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, -1, -1, -100.0f, 1.0f);
               wr<float>(F.camera, 0xE8, 100.0f);
               setQ(qRadioOn, {0});
               setQ(qAtten, {-5000});
               setQ(qRiot, {1});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"status=4", "volume=-100.000000", "freq=1.000000"},
           {}, "w89 ambience no-riot stop underwater",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 3, 174, -1, -1, -20.0f, 0.5f);
               wr<float>(F.camera, 0xE8, 100.0f);
               setQ(qRadioOn, {0});
               setQ(qAtten, {-5000});
               setQ(qRiot, {0});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"CAudioEngine::StopRadio(AUDIOENGINE,null,0)",
               "station=-1"},
           {}, "w89 ambience old station", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, -1, 3, -100.0f, 1.0f);
               setQ(qRadioOn, {1});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"CAudioEngine::ReportFrontendAudioEvent(AUDIOENGINE,35",
               "lastOverride=1"},
           {}, "w89 ambience override radio", [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 8, -1, 42, -1, -100.0f, 1.0f);
               setQ(qRadioOn, {1});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
    script(c, {"CAudioEngine::StartRadio(AUDIOENGINE,2,0)",
               "status=4"},
           {}, "w89 ambience no-riot vehicle radio",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMgr(F, 3, 999, -1, -1, -20.0f, 0.5f);
               wr<float>(F.camera, 0xE8, 100.0f);
               setQ(qRadioOn, {0});
               setQ(qAtten, {-5000});
               setQ(qRiot, {0});
               setQ(qVehRadio, {1});
               setQ(qStation, {2});
               f.amb[side](F.ambMgr);
               dumpAmbience();
           });
}

DT_TEST(wave89, w89_creature, "_ZN15WaterCreature_c6UpdateEf") {
    using namespace wave89;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_creature)) return;
    auto setInfo = [](Fixture& F, int id, float minGrouping,
                      float maxGrouping, float minSpeed,
                      float maxTurn, float turnFreq, float collDist) {
        unsigned char* info = F.infos + id * 0x30;
        wr<float>(info, 0x14, minGrouping);
        wr<float>(info, 0x18, maxGrouping);
        wr<float>(info, 0x1C, minSpeed);
        wr<float>(info, 0x20, 3.0f);
        wr<float>(info, 0x24, maxTurn);
        wr<float>(info, 0x28, turnFreq);
        wr<float>(info, 0x2C, collDist);
    };
    auto setCreature = [](Fixture& F, uint8_t id, float speed,
                          float targetHeading, uint8_t processing) {
        unsigned char* cr = F.creature;
        cr[0x18] = id;
        wr<float>(cr, 0x20, speed);
        wr<float>(cr, 0x3C, targetHeading);
        cr[0x40] = processing;
    };
    script(c, {"CVector::NormaliseAndMag((3.000000,4.000000,0.000000))",
               "speed=1.500000", "leader=LEADER",
               "CWorld::Remove(OBJ)", "CWorld::Add(OBJ)"},
           {"delete=1"},
           "w89 creature follower dekat", [&](int side) {
               Fixture& F = g_fix[side];
               setInfo(F, 0, 1.0f, 2.0f, 1.0f, 0.1f, 0.5f, 5.0f);
               setCreature(F, 0, 1.0f, 0.0f, 0);
               wr<void*>(F.creature, 0x28, F.leader);
               wr<float>(F.leader, 0x20, 2.0f);
               wr<Vec3>(F.leaderObj, 0x08, Vec3{3.0f, 4.0f, 0.0f});
               wr<Vec3>(F.obj, 0x08, Vec3{0.0f, 0.0f, 0.0f});
               setQ(qRand, {0, 1073741824});
               f.creature[side](F.creature, 0.1f);
               dumpCreature();
           });
    script(c, {"leader=null"}, {},
           "w89 creature follower jauh detach", [&](int side) {
               Fixture& F = g_fix[side];
               setInfo(F, 1, 1.0f, 2.0f, 1.0f, 0.1f, 0.5f, 5.0f);
               setCreature(F, 1, 1.0f, 0.0f, 0);
               wr<void*>(F.creature, 0x28, F.leader);
               wr<float>(F.leader, 0x20, 2.0f);
               F.leader[0x1A] = 2;
               wr<float>(F.leader, 0x24, 7.0f);
               wr<Vec3>(F.leaderObj, 0x08,
                        Vec3{30.0f, 40.0f, 0.0f});
               wr<Vec3>(F.obj, 0x08, Vec3{0.0f, 0.0f, 0.0f});
               setQ(qRand, {60000});
               f.creature[side](F.creature, 0.1f);
               dumpCreature();
           });
    script(c, {"CWorld::ProcessLineOfSight(",
               "processing=1", "burstMult="},
           {}, "w89 creature leaderless turn collision",
           [&](int side) {
               Fixture& F = g_fix[side];
               setInfo(F, 0, 1.0f, 2.0f, 1.0f, 0.1f, 0.5f, 5.0f);
               setCreature(F, 0, 2.0f, 0.0f, 0);
               wr<Vec3>(F.obj, 0x08, Vec3{0.0f, 0.0f, 0.0f});
               // rand: turn gate, heading, roll100, burst
               // roll1000, mult roll10, length roll1500.
               setQ(qRand, {0, 1073741824, 60000, 0, 32768,
                            16384});
               setQ(qLos, {1});
               g_pre.colNormal = Vec3{0.0f, 1.0f, 0.0f};
               f.creature[side](F.creature, 0.1f);
               dumpCreature();
           });
    script(c, {"FindPlayerPed(0)->PLAYER", "burstMult=42"},
           {"ProcessLineOfSight"},
           "w89 creature player dekat burst", [&](int side) {
               Fixture& F = g_fix[side];
               setInfo(F, 2, 1.0f, 2.0f, 1.0f, 0.1f, 0.0f, 0.0f);
               setCreature(F, 2, 2.0f, 0.0f, 0);
               wr<Vec3>(F.obj, 0x08, Vec3{0.0f, 0.0f, 0.0f});
               wr<Vec3>(F.player, 0x08, Vec3{1.0f, 0.0f, 0.0f});
               // rand: turn gate (turnFreq 0 gagal), roll100,
               // burst mult/length.
               setQ(qRand, {0, 60000, 32768, 16384});
               f.creature[side](F.creature, 0.1f);
               dumpCreature();
           });
    script(c, {"CWaterLevel::GetWaterLevel(",
               "objPos=(100.000000,0.200000,8.800000)",
               "delete=1/1"},
           {}, "w89 creature jellyfish exit", [&](int side) {
               Fixture& F = g_fix[side];
               setInfo(F, 3, 1.0f, 2.0f, 1.0f, 0.1f, 0.0f, 5.0f);
               setCreature(F, 3, 2.0f, 0.0f, 1);
               // Grup asli untuk TryToExitGroup (bukan
               // sink): creature (leaderless) + leader
               // pengikutnya di list aktif manager
               // +0x2418, keduanya jauh dari kamera
               // origin -> m_delete=1 kedua sisi.
               wr<void*>(F.creatureMgr, 0x2418, F.creature);
               wr<void*>(F.creature, 0x08, F.leader);
               wr<void*>(F.leader, 0x00, F.creature);
               wr<void*>(F.leader, 0x08, nullptr);
               wr<void*>(F.leader, 0x28, F.creature);
               wr<Vec3>(F.leaderObj, 0x08,
                        Vec3{100.0f, 0.0f, 0.0f});
               F.creature[0x1A] = 5;
               wr<uint16_t>(F.creature, 0x1C, 900);
               wr<uint16_t>(F.creature, 0x1E, 1000);
               wr<Vec3>(F.obj, 0x08, Vec3{100.0f, 0.0f, 0.0f});
               setQ(qRand, {60000});
               setQ(qLos, {0});
               setQ(qWaterLevel, {1});
               g_pre.waterLevel = 9.0f;
               f.creature[side](F.creature, 0.1f);
               dumpCreature();
           });
    script(c, {"CMatrix::SetRotateZOnly(OBJMAT",
               "CMatrix::UpdateRwMatrix(OBJMAT,RWFRAME+0x20)"},
           {"CSimpleTransform::UpdateRwMatrix"},
           "w89 creature object bermatrix", [&](int side) {
               Fixture& F = g_fix[side];
               setInfo(F, 0, 1.0f, 2.0f, 1.0f, 0.5f, 0.0f, 0.0f);
               setCreature(F, 0, 2.0f, 0.5f, 0);
               wr<void*>(F.obj, 0x18, F.objMat);
               wr<float>(F.objMat, 0x10, 0.0f);
               wr<float>(F.objMat, 0x14, 1.0f);
               wr<Vec3>(F.objMat, 0x30, Vec3{0.0f, 0.0f, 0.0f});
               wr<Vec3>(F.player, 0x08,
                        Vec3{50.0f, 0.0f, 0.0f});
               setQ(qRand, {0, 60000});
               f.creature[side](F.creature, 0.1f);
               dumpCreature();
           });
}
