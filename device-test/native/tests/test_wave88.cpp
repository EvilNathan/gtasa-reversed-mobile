// Differential A/B wave 88: upgrade parsial gelombang 58 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 13388 byte: RtBMPImageRead,
// CPopCycle::Initialise, CPathFind::DoPathSearch,
// CAEPedAudioEntity::HandlePedHit, RtTileRender,
// CExplosion::Update, CWeather::RenderRainStreaks,
// CAEWeaponAudioEntity::PlayGunSounds).
// HEAD 12c960f (wave87), verified 12.636/18.265.
// Ukuran: 1584+1592+1600+1640+1644+1708+1804+1816 = 13388.
//
// Asal parsial: kandidat wave87 (RtBMPImageRead 1584,
// CPopCycle::Initialise 1592, CPathFind::DoPathSearch 1600,
// CAEPedAudioEntity::HandlePedHit 1640, RtTileRender 1644
// dinilai jujur di sini; sisanya 1572-1616 keluarga hindari:
// CCarCtrl/CAERadioTrackManager/deflate_slow/
// emu_FlushAltRenderTarget/CShadows), lalu pembanding
// berikutnya CExplosion::Update 1708,
// CWeather::RenderRainStreaks 1804 dan
// CAEWeaponAudioEntity::PlayGunSounds 1816. Alasan
// parsialnya sama: file BMP + stream/image hidup
// (RtBMPImageRead), file POPCYCLE.DAT hidup (Initialise),
// graf node jalan hidup (DoPathSearch), bank/sound manager
// + ped pemain hidup (HandlePedHit), kamera/raster/render
// hidup (RtTileRender), array slot ledakan + fire/fx/light
// hidup (Explosion Update), buffer vertex/im3d hidup
// (RenderRainStreaks), dan bank/sound manager + kamera
// hidup (PlayGunSounds). Semua alasan itu gugur dengan
// perekam GOT pola wave37-87: sink wajib diganti perekam
// preset/queue/model lewat slot GOT di kedua DSO (kandidat
// nama mangled ledger + awalan "rev_" untuk sisi rev; ctor
// C1/C2 dicoba dua-duanya sebagai kandidat nama yang sama;
// semua slot yang ditemukan dipatch) dan global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi. Setup per case hanya mematch sink/global mask case
// itu, jadi slot yang hilang hanya menggagalkan case
// terkait. Klaim tetap hanya simbol yang dipanggil literal
// pada cabang pembentuk badannya.
//
// Panggilan internal murni/tak-diklaim TIDAK dipatch:
// BMPImageSetSpan statik di seberang RtBMPImageRead
// (teramati lewat pixel/palette fabrikasi),
// CPathFind::AddNodeToList/RemoveNodeFromList di seberang
// DoPathSearch (teramati lewat hash-table + DistanceToTarget
// node fabrikasi; aNodesToBeCleared statik tanpa GOT
// terbukti dari DistanceToTarget kembali 0x7FFE),
// RtTileDefaultArchive di seberang RtTileRender pada skrip
// archive bawaan (alamat fungsi per sisi diberikan sebagai
// callback, badannya jalan, teramati lewat RwStreamWrite +
// buffer band fabrikasi), dan CExplosion::Initialise/
// AddExplosion/GetExplosionType/GetExplosionPosition/
// GetExplosionActiveCounter sebagai seeder/probe asli
// tak-diklaim untuk gaExplosion file-local tanpa GOT
// (termasuk rekursi AddExplosion dari cabang heli Update;
// log fase seed dibuang, oracle fase Update adalah log sink
// + probe tipe/posisi/counter + perilaku Update berikutnya).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RwStreamRead menyalin byte stream fabrikasi dan
// mengembalikan jumlah tersedia (short-read memicu jalur
// gagal), RwStreamSkip memajukan posisi stream,
// RwImageCreate mengisi image fabrikasi (width/height/
// depth/stride/pixels/palette), RwRasterSubRaster menulis
// width/height dari rect, _rwObjectHasFrameSetFrame
// menulis parent kamera fabrikasi, malloc engine
// mengembalikan arena fabrikasi berurutan (slot
// RwEngineInstance+0x248/+0x250 diisi perekam),
// CFileLoader::LoadLine mengembalikan baris fabrikasi
// berurutan, CAESound::Initialise menanam sentinel
// audioEvent/clientVariable/relFreq/freqVar/environment
// pada scratch agar store sesudahnya teramati di
// RequestNewSound, GetPositionRelativeToCamera menulis
// vektor preset, CWorld::ProcessVerticalLine menulis
// ground-z preset, FindGroundZFor3DCoord/GetWaterLevel
// menulis preset-nya, CVector::Normalise adalah model
// persis (termasuk quirk vektor nol x=1), perekam lain
// hanya mencatat/mengembalikan queue preset. Libc
// sscanf/sqrt/log10 yang sama di kedua sisi jalan apa
// adanya; rand() DIGANTI perekam queue lewat slot GOT
// "rand" kedua DSO agar urutan/nilai acak persis sama.
// Statik tanpa GOT dibuktikan lewat urutan skrip per sisi:
// xCoor/yCoor/zCoor/rainAlpha/initialised RenderRainStreaks
// (skrip render pertama menginisialisasi, skrip berikutnya
// respawn/fade dari state itu) dan gaExplosion lewat
// seeder/probe di atas. Tidak ada file/stream/graf/bank/
// kamera/raster/fire/fx/im3d hidup: semua yang disentuh
// badan adalah log perekam + storage fabrikasi (image
// width +0x04/height +0x08/depth +0x0C/stride +0x10/
// pixels +0x18/palette +0x20; tabel PopCycle 480 entri +
// grup 480x18; CPathFind hash +0x08/pNodes +0x1008/pLinks
// +0x1248/pAdjacentNodes +0x1488/dist +0x16C8/links
// +0x1B48/NodesOnList +0x4568, node stride 0x28 dist
// +0x16/adjIdx +0x18/address +0x1A/group +0x1F/adjCount+
// water +0x20, link stride 0x0E lanes +0x0B; entity audio
// 0x1A8 scratch +0x10/parent +0xA8, ped weapon slot
// +0x8DC/slot stride 32 dari +0x730/mat +0x18, physical
// type +0x5A; kamera projection +0x28/begin+end
// +0x30/+0x38/frameBuffer +0x80/zBuffer +0x88/viewWindow
// +0x90/viewOffset +0xA0/near +0xA8/far +0xAC/parent
// +0x08, raster width +0x18/height +0x1C, frame modelling
// +0x20; kamera hujan pos +0x08/splash-dir +0x980, vertex
// stride 0x24 colour +0x18; weapon entity plane-index
// +0x92/last-fire +0xAC, gfWeaponPlaneFrequencyVariations
// fabrikasi 3 entri agar indeks 2 quirk tidak membaca
// global tetangga yang tak sebanding). Perilaku di seberang
// sink (file/graf/bank/render/fire/fx/im3d sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: BMP headSize pendek dengan
// field di luar body terbaca (stack garbage asli),
// PopCycle file terpotong (sscanf null crash quirk),
// DoPathSearch clearCount >= 4950, TileRender archive
// bawaan dengan stream gagal (buffer null dideref),
// Explosion seeder makeSound=1 (audio entity di seberang
// sink) dan radius/fuel internal yang hanya teramati lewat
// sink/Update berikutnya, RainStreaks viewWindow NaN,
// PlayGunSounds physical null (PositionOf dideref).
//
// Ditolak: seluruh daftar hindari wave39-87 tetap (CCheat,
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
// Init_overlay sebagai keluarga (CPopCycle::Initialise
// dinilai sendiri: badan file-tabel murni dengan sink
// file perekam, bukan loader overlay bersama), sisa besar
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/Models/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon/CShadows/
// CPhysical/CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, TexelToColor8888, SecuromStateDisplay,
// DoGameState, AND_SystemInitialize, CAEStreamingChannel,
// gate/skeleton kecil yang sudah ditolak wave61-87 di
// header file-file itu). Pembanding termurah dinilai ulang
// dari ledger sesudah wave87: cluster ini 8/13388 adalah 8
// simbol jujur terkecil berikutnya; yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu: CCarCtrl/
// CAERadioTrackManager 1572, deflate_slow 1576, CCarCtrl
// 1596, emu_FlushAltRenderTarget/CShadows 1612,
// CAERadioTrackManager 1616, basprigl 1652, Interior_c/
// CBrightLights specialfx 1660, CCam 1664, CClouds 1668,
// CAEAudioHardware 1676, openglSkin callback 1704,
// _rwOpenGLNativeTextureReadD3D8/CAEVehicleAudioEntity/
// CCoronas 1708, CAEVehicleAudioEntity 1712, CSpecialFX
// 1716, CShadows 1724, barstate 1728, CAEVehicleAudioEntity
// 1732, CCam 1732, CClouds 1736, emu_ResolveShadowTarget
// 1740, CEventHandler 1744, OpenAL 1772/1792, Interior_c
// 1796, CStreaming 1800, CWeaponInfo::LoadWeaponData
// Init_overlay 1812. Berikutnya sesudah cluster ini untuk
// dinilai kejujurannya: CWaterCannon::Render 1824,
// CStreaming/CCamera 1828, CAEWeatherAudioEntity::Service
// 1832, emu_ShaderListCompile/CPointLights::RenderFogEffect
// 1848, CAERadioTrackManager 1852, CPhysical 1864, CCam
// 1880, OpenAL 1884, CCollision 1892, barstate 1900,
// _rpGeometryNativeRead 1904, BMPImageSetSpan _ZL 1912,
// CBulletInfo::Update 2012, CAEAmbienceTrackManager::
// UpdateAmbienceTrackAndVolume 2076, WaterCreature_c::
// Update 2188.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.546 baris / 1.522 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.538 baris / 1.514 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w88_bmp_read     RtBMPImageRead 0x289034
//   w88_pop_init     CPopCycle::Initialise 0x55DD5C
//   w88_path_search  CPathFind::DoPathSearch 0x3DBC30
//   w88_ped_hit      CAEPedAudioEntity::HandlePedHit
//                    0x474114
//   w88_tile_render  RtTileRender 0x2B7990
//   w88_explosion    CExplosion::Update 0x6FDC88
//   w88_rain_streaks CWeather::RenderRainStreaks 0x6F2808
//   w88_gun_sounds   CAEWeaponAudioEntity::PlayGunSounds
//                    0x497E98
//
// Cakupan cabang:
// - BmpRead: open/marker/magic gagal, RLE4 ditolak, 24bpp,
//   8bpp palette, 4bpp OS/2, 1bpp, RLE8 run/absolute/end/
//   delta, create/alloc/palette/skip/malloc/row gagal,
//   compress asing.
// - PopInit: 480 baris penuh komentar/kosong tersisip,
//   normalisasi sum 0/tie/truncation, konstanta sederhana.
// - PathSearch: target/from tak ketemu, node sama, grup
//   beda, rantai lurus + truncasi maxNodes + outNodes null,
//   cabang avoid/water/one-way, tak terjangkau.
// - PedHit: bank belum load + tune, tabel weapon, ped
//   event 61-68 + quirk weapon 4/8/9/14, non-ped report
//   collision, delay.
// - TileRender: dimensi invalid, framebuffer kecil,
//   sub-raster/image/alloc/frame gagal, callback kustom
//   perspective/parallel, render/archive callback gagal,
//   archive bawaan sukses.
// - Explosion: tak aktif, aktivasi masa depan/jatuh tempo/
//   force nol, light grenade, heli rekursi, car fire+fuel
//   fx, molotov ground, kedaluwarsa.
// - RainStreaks: codePause, strength naik/turun/clamp,
//   gate cull/underwater/area/kamera tinggi, render penuh
//   step 1 dan step 2, im3d transform gagal.
// - GunSounds: bank gagal, throttle, plane cycle 149,
//   152, echo dekat/tengah/jauh, soundE probabilitas,
//   sound -1.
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

namespace wave88 {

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
    std::snprintf(buf, sizeof buf, "%.5f", (double)v);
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
    // BMP / Tile engine + stream + image.
    alignas(16) unsigned char engineBlock[0x300];
    void* enginePtr;
    alignas(16) unsigned char streamObj[0x40];
    alignas(16) unsigned char imageObj[0x40];
    alignas(16) unsigned char pixels[0x4000];
    alignas(16) unsigned char palette[0x400];
    alignas(16) unsigned char mallocArena[0x4000];
    // PopCycle.
    uint8_t popPeds[480];
    uint8_t popCars[480];
    uint8_t popDealers[480];
    uint8_t popGang[480];
    uint8_t popCops[480];
    uint8_t popOther[480];
    uint8_t popGroup[480 * 18];
    int32_t popTimeIdx;
    int32_t popWeek;
    int32_t popZoneType;
    void* popCurrZoneInfo;
    void* popCurrZone;
    // PathSearch.
    alignas(16) unsigned char pathObj[0x4CA8];
    alignas(16) unsigned char pathNodes[12 * 0x28];
    alignas(16) unsigned char pathNodes1[4 * 0x28];
    uint32_t adj[64];
    uint8_t adjDist[64];
    uint16_t adjLinks[64];
    alignas(16) unsigned char pathLinks[16 * 0x0E];
    // PedHit / GunSounds shared audio.
    alignas(16) unsigned char entity[0x1A8];
    alignas(16) unsigned char parentPed[0x900];
    alignas(16) unsigned char pedMat[0x40];
    alignas(16) unsigned char physical[0x900];
    alignas(16) unsigned char physMat[0x40];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char audioEngine[0x40];
    int8_t volumes[256];
    int8_t* volumesPtr;
    uint32_t timerMs;
    // TileRender.
    alignas(16) unsigned char camera[0x1B0];
    alignas(16) unsigned char tileCam[0x1B0];
    alignas(16) unsigned char frameBuf[0x48];
    alignas(16) unsigned char zBuf[0x48];
    alignas(16) unsigned char subFrame[0x48];
    alignas(16) unsigned char subZ[0x48];
    alignas(16) unsigned char frameObj[0x80];
    alignas(16) unsigned char parentFrame[0x80];
    alignas(16) unsigned char ltm[0x40];
    // Explosion.
    alignas(16) unsigned char players[0x400];
    uint8_t playerInFocus;
    float timeStep;
    uint32_t frameCounter;
    void* modelPtrs[512];
    alignas(16) unsigned char modelInfo[0x100];
    alignas(16) unsigned char modelSub[0x80];
    alignas(16) unsigned char fxMan[0x40];
    alignas(16) unsigned char interesting[0x40];
    alignas(16) unsigned char fireManager[0x40];
    void* shadowTexPtr;
    alignas(16) unsigned char shadowTex[0x40];
    alignas(16) unsigned char fxSys[0x40];
    alignas(16) unsigned char padObj[0x40];
    alignas(16) unsigned char explodingEnt[0x900];
    alignas(16) unsigned char ownerEnt[0x900];
    alignas(16) unsigned char entMat[0x40];
    alignas(16) unsigned char rwObj[0x40];
    alignas(16) unsigned char rwFrame[0x80];
    // RainStreaks.
    float rainF;
    float windF;
    float windDir[3];
    float underWater;
    int32_t rainStrength;
    int32_t currArea;
    uint8_t codePause;
    int32_t fogReduction;
    alignas(16) unsigned char mobileSettings[0x20];
    int32_t tempIndices;
    int32_t tempVertices;
    uint16_t indexList[512];
    alignas(16) unsigned char vertexBuffer[256 * 0x24];
    // GunSounds.
    alignas(16) unsigned char weaponEntity[0xC0];
    float planeFreq[3];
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
        {F.engineBlock, sizeof F.engineBlock, "ENGINE"},
        {F.streamObj, sizeof F.streamObj, "STREAM"},
        {F.imageObj, sizeof F.imageObj, "IMAGE"},
        {F.pixels, sizeof F.pixels, "PIXELS"},
        {F.palette, sizeof F.palette, "PALETTE"},
        {F.mallocArena, sizeof F.mallocArena, "MALLOC"},
        {F.popPeds, sizeof F.popPeds, "POPPEDS"},
        {F.popGroup, sizeof F.popGroup, "POPGROUP"},
        {F.pathObj, sizeof F.pathObj, "PATHOBJ"},
        {F.pathNodes, sizeof F.pathNodes, "NODES"},
        {F.pathNodes1, sizeof F.pathNodes1, "NODES1"},
        {reinterpret_cast<const unsigned char*>(F.adj),
         sizeof F.adj, "ADJ"},
        {F.pathLinks, sizeof F.pathLinks, "PATHLINKS"},
        {F.entity, sizeof F.entity, "ENTITY"},
        {F.parentPed, sizeof F.parentPed, "PARENTPED"},
        {F.pedMat, sizeof F.pedMat, "PEDMAT"},
        {F.physical, sizeof F.physical, "PHYSICAL"},
        {F.physMat, sizeof F.physMat, "PHYSMAT"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENGINE"},
        {reinterpret_cast<const unsigned char*>(F.volumes),
         sizeof F.volumes, "VOLUMES"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.tileCam, sizeof F.tileCam, "TILECAM"},
        {F.frameBuf, sizeof F.frameBuf, "FRAMEBUF"},
        {F.zBuf, sizeof F.zBuf, "ZBUF"},
        {F.subFrame, sizeof F.subFrame, "SUBFRAME"},
        {F.subZ, sizeof F.subZ, "SUBZ"},
        {F.frameObj, sizeof F.frameObj, "FRAME"},
        {F.parentFrame, sizeof F.parentFrame, "PARENTFRAME"},
        {F.ltm, sizeof F.ltm, "LTM"},
        {F.players, sizeof F.players, "PLAYERS"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.modelSub, sizeof F.modelSub, "MODELSUB"},
        {F.fxMan, sizeof F.fxMan, "FXMAN"},
        {F.interesting, sizeof F.interesting, "INTERESTING"},
        {F.fireManager, sizeof F.fireManager, "FIREMGR"},
        {F.shadowTex, sizeof F.shadowTex, "SHADOWTEX"},
        {F.fxSys, sizeof F.fxSys, "FXSYS"},
        {F.padObj, sizeof F.padObj, "PAD"},
        {F.explodingEnt, sizeof F.explodingEnt, "EXPLODING"},
        {F.ownerEnt, sizeof F.ownerEnt, "OWNER"},
        {F.entMat, sizeof F.entMat, "ENTMAT"},
        {F.rwObj, sizeof F.rwObj, "RWOBJ"},
        {F.rwFrame, sizeof F.rwFrame, "RWFRAME"},
        {F.mobileSettings, sizeof F.mobileSettings, "MOBILE"},
        {reinterpret_cast<const unsigned char*>(F.indexList),
         sizeof F.indexList, "INDEXLIST"},
        {F.vertexBuffer, sizeof F.vertexBuffer, "VERTICES"},
        {F.weaponEntity, sizeof F.weaponEntity, "WEAPONENT"},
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
    Queue openQ;
    Queue createQ;
    Queue allocPixQ;
    Queue mallocQ;
    Queue skipQ;
    Queue bankQ;
    Queue tuneQ;
    Queue randomRangeQ;
    Queue hardnessQ;
    Queue findNodeQ;
    Queue rasterQ;
    Queue frameQ;
    Queue renderQ;
    Queue archiveQ;
    Queue findPedQ;
    Queue coopQ;
    Queue groundQ;
    Queue waterQ;
    Queue fxQ;
    Queue vertLineQ;
    Queue camNoRainQ;
    Queue playerNoRainQ;
    Queue im3dQ;
    Queue attenQ;
    Queue randFloatQ;
    Queue probQ;
    Queue randQ;
    // Stream fabrikasi.
    std::vector<unsigned char> streamBytes;
    size_t streamPos = 0;
    size_t mallocOff = 0;
    int rasterCalls = 0;
    // PopCycle baris fabrikasi.
    std::vector<std::string> lines;
    size_t linePos = 0;
    // Preset float/vektor.
    float groundZ = 3.5f;
    float waterLevel = 0.0f;
    Vec3 relative{3.0f, 4.0f, 0.0f};
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}
std::string cstr(const char* s) {
    return s ? std::string("\"") + s + "\"" : "null";
}

// ---------------------------------------------------------- perekam
// BMP / Tile bersama.
void* rec_StreamOpen(int32_t type, int32_t access,
                     const void* data) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.openQ, 1, mark);
    void* ret = v ? (void*)F.streamObj : nullptr;
    out("RwStreamOpen(" + num(type) + "," + num(access) + "," +
        cstr(static_cast<const char*>(data)) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_StreamClose(void* stream, void* data) {
    out("RwStreamClose(" + tagPtr(stream) + "," + tagPtr(data) +
        ")");
    return 1;
}
uint32_t rec_StreamRead(void* stream, void* dst, uint32_t n) {
    size_t avail = g_pre.streamPos < g_pre.streamBytes.size()
                       ? g_pre.streamBytes.size() - g_pre.streamPos
                       : 0;
    size_t take = avail < n ? avail : n;
    if (take)
        std::memcpy(dst,
                    g_pre.streamBytes.data() + g_pre.streamPos,
                    take);
    g_pre.streamPos += take;
    out("RwStreamRead(" + tagPtr(stream) + "," + tagStack(dst) +
        "," + unum(n) + ")->" + unum(take));
    return (uint32_t)take;
}
void* rec_StreamSkip(void* stream, uint32_t n) {
    std::string mark;
    long long v = qnext(g_pre.skipQ, 1, mark);
    if (v) g_pre.streamPos += n;
    out("RwStreamSkip(" + tagPtr(stream) + "," + unum(n) +
        ")->" + (v ? tagPtr(stream) : std::string("null")) +
        mark);
    return v ? stream : nullptr;
}
void* rec_StreamWrite(void* stream, const void* data,
                      uint32_t n) {
    const unsigned char* p =
        static_cast<const unsigned char*>(data);
    out("RwStreamWrite(" + tagPtr(stream) + "," + unum(n) +
        "," + hexBytes(p, n < 32 ? n : 32) + ")");
    return stream;
}
void* rec_MemNative32(void* mem, uint32_t n) {
    out("RwMemNative32(" + tagStack(mem) + "," + unum(n) +
        ")=" +
        hexBytes(static_cast<const unsigned char*>(mem),
                 n < 4 ? n : 4));
    return mem;
}
int32_t rec_RwError(int32_t code, ...) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%x", (uint32_t)code);
    out(std::string("_rwerror(0x") + buf + ")");
    return code;
}
void rec_RwErrorSet(void* error) {
    out("RwErrorSet(" + num(rd<int32_t>(error, 0)) + "," +
        num(rd<int32_t>(error, 4)) + ")");
}
void* rec_ImageCreate(int32_t w, int32_t h, int32_t depth) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.createQ, 1, mark);
    void* ret = nullptr;
    if (v) {
        std::memset(F.imageObj, 0, sizeof F.imageObj);
        wr<int32_t>(F.imageObj, 0x04, w);
        wr<int32_t>(F.imageObj, 0x08, h);
        wr<int32_t>(F.imageObj, 0x0C, depth);
        int32_t stride = depth == 32 ? w * 4 : w;
        wr<int32_t>(F.imageObj, 0x10, stride);
        wr<void*>(F.imageObj, 0x18, F.pixels);
        wr<void*>(F.imageObj, 0x20, F.palette);
        ret = F.imageObj;
    }
    out("RwImageCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_ImageAllocatePixels(void* image) {
    std::string mark;
    long long v = qnext(g_pre.allocPixQ, 1, mark);
    out("RwImageAllocatePixels(" + tagPtr(image) + ")->" +
        (v ? tagPtr(image) : std::string("null")) + mark);
    return v ? image : nullptr;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")");
    return 1;
}
void* rec_EngineMalloc(uint64_t n) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.mallocQ, 1, mark);
    void* ret = nullptr;
    if (v) {
        ret = F.mallocArena + g_pre.mallocOff;
        g_pre.mallocOff += (size_t)((n + 15) & ~uint64_t(15));
    }
    out("EngineMalloc(" + unum(n) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_EngineFree(void* p) {
    out("EngineFree(" + tagPtr(p) + ")");
}
// PopCycle.
void rec_SetDir(const char* dir) {
    out("CFileMgr::SetDir(" + cstr(dir) + ")");
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    out("CFileMgr::OpenFile(" + cstr(name) + "," + cstr(mode) +
        ")->4660");
    return 4660;
}
int32_t rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")");
    return 1;
}
char* rec_LoadLine(uint64_t file) {
    static char bufs[8][512];
    static int bufIdx = 0;
    char* ret = nullptr;
    size_t idx = g_pre.linePos;
    if (idx < g_pre.lines.size()) {
        char* buf = bufs[bufIdx++ & 7];
        std::snprintf(buf, sizeof bufs[0], "%s",
                      g_pre.lines[idx].c_str());
        ret = buf;
        ++g_pre.linePos;
    }
    out("CFileLoader::LoadLine(" + unum(file) + ")#" +
        unum(idx) + "->" +
        (ret ? cstr(ret) : std::string("null")));
    return ret;
}
// PathSearch.
uint32_t rec_FindNode(void* self, Vec3 coors, uint8_t type,
                      float maxDist, uint8_t a, uint8_t b,
                      uint8_t c, uint8_t d, uint8_t e) {
    std::string mark;
    long long v = qnext(g_pre.findNodeQ, 0xFFFF, mark);
    out("CPathFind::FindNodeClosestToCoors(" + tagPtr(self) +
        "," + vnum3(coors) + "," + unum(type) + "," +
        fnum(maxDist) + "," + unum(a) + unum(b) + unum(c) +
        unum(d) + unum(e) + ")->" + unum((uint32_t)v) + mark);
    return (uint32_t)v;
}
// PedHit / GunSounds bersama.
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankQ, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")");
}
uint8_t rec_TuneActive(void* self) {
    std::string mark;
    long long v = qnext(g_pre.tuneQ, 0, mark);
    out("CAudioEngine::IsLoadingTuneActive(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
int32_t rec_RandomRange(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = qnext(g_pre.randomRangeQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) +
        "," + num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
float rec_Hardness(uint8_t surface) {
    std::string mark;
    long long v = qnext(g_pre.hardnessQ, -250, mark);
    float r = (float)v / 100.0f;
    out("CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(" +
        unum(surface) + ")->" + fnum(r) + mark);
    return r;
}
void rec_ReportCollision(void* self, void* a, void* b,
                         uint8_t surfA, uint8_t surfB,
                         Vec3* pos, void* normal, float volume,
                         float factor, uint8_t x, uint8_t y) {
    out("CAudioEngine::ReportCollision(" + tagPtr(self) + "," +
        tagPtr(a) + "," + tagPtr(b) + "," + unum(surfA) + "," +
        unum(surfB) + "," + vnum3(*pos) + "," +
        tagPtr(normal) + "," + fnum(volume) + "," +
        fnum(factor) + "," + unum(x) + "," + unum(y) + ")");
}
void rec_SoundInitialise(void* self, int16_t slot, int16_t sound,
                         void* entity, Vec3 pos, float volume,
                         float rollOff, float frequency,
                         float doppler, uint8_t frameDelay,
                         uint16_t env, float freqVar,
                         int16_t play) {
    // Sentinel agar store sesudah Initialise teramati.
    wr<int32_t>(self, 0x18, -777);
    wr<float>(self, 0x1C, -1.0f);
    wr<float>(self, 0x28, 9.0f);
    wr<float>(self, 0x2C, 9.0f);
    wr<uint16_t>(self, 0x62, 0x7777);
    out("CAESound::Initialise(" + tagPtr(self) + "," + num(slot) +
        "," + num(sound) + "," + tagPtr(entity) + "," +
        vnum3(pos) + "," + fnum(volume) + "," + fnum(rollOff) +
        "," + fnum(frequency) + "," + fnum(doppler) + "," +
        unum(frameDelay) + "," + unum(env) + "," +
        fnum(freqVar) + "," + num(play) + ")");
}
void rec_RegisterPhysical(void* self, void* entity) {
    out("CAESound::RegisterWithPhysicalEntity(" + tagPtr(self) +
        "," + tagPtr(entity) + ")");
}
void rec_SetIndividualEnv(void* self, uint16_t a, uint16_t b) {
    out("CAESound::SetIndividualEnvironment(" + tagPtr(self) +
        "," + unum(a) + "," + unum(b) + ")");
}
void* rec_RequestNewSound(void* self, void* sound) {
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) +
        "," + tagPtr(sound) + ",event=" +
        num(rd<int32_t>(sound, 0x18)) + ",client=" +
        fnum(rd<float>(sound, 0x1C)) + ",relFreq=" +
        fnum(rd<float>(sound, 0x28)) + ",freqVar=" +
        fnum(rd<float>(sound, 0x2C)) + ",env=" +
        unum(rd<uint16_t>(sound, 0x62)) + ")");
    return sound;
}
// TileRender.
void* rec_CameraCreate() {
    Fixture& F = g_fix[g_side];
    std::memset(F.tileCam, 0, sizeof F.tileCam);
    out("RwCameraCreate()->TILECAM");
    return F.tileCam;
}
int32_t rec_CameraDestroy(void* cam) {
    out("RwCameraDestroy(" + tagPtr(cam) + ")");
    return 1;
}
void* rec_FrameGetLTM(void* frame) {
    Fixture& F = g_fix[g_side];
    out("RwFrameGetLTM(" + tagPtr(frame) + ")->LTM");
    return F.ltm;
}
void* rec_SetNear(void* cam, float v) {
    out("RwCameraSetNearClipPlane(" + tagPtr(cam) + "," +
        fnum(v) + ")");
    return cam;
}
void* rec_SetFar(void* cam, float v) {
    out("RwCameraSetFarClipPlane(" + tagPtr(cam) + "," +
        fnum(v) + ")");
    return cam;
}
void* rec_SetProjection(void* cam, int32_t proj) {
    out("RwCameraSetProjection(" + tagPtr(cam) + "," +
        num(proj) + ")");
    return cam;
}
void* rec_SetViewWindow(void* cam, const float* win) {
    out("RwCameraSetViewWindow(" + tagPtr(cam) + ",(" +
        fnum(win[0]) + "," + fnum(win[1]) + "))");
    return cam;
}
void* rec_SetViewOffset(void* cam, const float* off) {
    out("RwCameraSetViewOffset(" + tagPtr(cam) + ",(" +
        fnum(off[0]) + "," + fnum(off[1]) + "))");
    return cam;
}
void* rec_RasterCreate(int32_t w, int32_t h, int32_t depth,
                       int32_t flags) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.rasterQ, 1, mark);
    void* ret = nullptr;
    if (v) {
        ret = (g_pre.rasterCalls++ & 1) ? (void*)F.subZ
                                        : (void*)F.subFrame;
        std::memset(ret, 0, 0x48);
    } else {
        ++g_pre.rasterCalls;
    }
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + "," + num(flags) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_RasterSubRaster(void* raster, void* parent,
                          const int32_t* rect) {
    wr<int32_t>(raster, 0x18, rect[2]);
    wr<int32_t>(raster, 0x1C, rect[3]);
    wr<void*>(raster, 0x00, parent);
    out("RwRasterSubRaster(" + tagPtr(raster) + "," +
        tagPtr(parent) + ",(" + num(rect[0]) + "," +
        num(rect[1]) + "," + num(rect[2]) + "," + num(rect[3]) +
        "))");
    return raster;
}
int32_t rec_RasterDestroy(void* raster) {
    out("RwRasterDestroy(" + tagPtr(raster) + ")");
    return 1;
}
void* rec_FrameCreate() {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.frameQ, 1, mark);
    void* ret = v ? (void*)F.frameObj : nullptr;
    if (v) std::memset(F.frameObj, 0, sizeof F.frameObj);
    out("RwFrameCreate()->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_FrameDestroy(void* frame) {
    out("RwFrameDestroy(" + tagPtr(frame) + ")");
    return 1;
}
void* rec_FrameUpdateObjects(void* frame) {
    out("RwFrameUpdateObjects(" + tagPtr(frame) + ")");
    return frame;
}
void* rec_MatrixOptimize(void* mat, const void* tol) {
    out("RwMatrixOptimize(" + tagPtr(mat) + "," + tagPtr(tol) +
        ",pos=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const char*>(mat) + 0x30)) +
        ")");
    return mat;
}
void rec_SetFrame(void* object, void* frame) {
    wr<void*>(object, 0x08, frame);
    out("_rwObjectHasFrameSetFrame(" + tagPtr(object) + "," +
        tagPtr(frame) + ")");
}
void* rec_ImageSetFromRaster(void* image, void* raster) {
    Fixture& F = g_fix[g_side];
    // Isi pixel pola tetap agar archive bawaan teramati.
    for (size_t i = 0; i < 0x400; ++i)
        F.pixels[i] = (unsigned char)(i * 7 + 3);
    out("RwImageSetFromRaster(" + tagPtr(image) + "," +
        tagPtr(raster) + ")");
    return image;
}
void* rec_RenderCB(void* cam, int32_t x, int32_t y, void* data) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.renderQ, 1, mark);
    out("renderCB(" + tagPtr(cam) + "," + num(x) + "," + num(y) +
        "," + tagStack(data) + ")->" +
        (v ? tagPtr(cam) : std::string("OTHER")) + mark);
    return v ? cam : (void*)F.other;
}
void* rec_ArchiveCB(void* image, int32_t x, int32_t y,
                    void* data) {
    std::string mark;
    long long v = qnext(g_pre.archiveQ, 1, mark);
    out("archiveCB(" + tagPtr(image) + "," + num(x) + "," +
        num(y) + "," + tagStack(data) + ")->" +
        (v ? tagPtr(image) : std::string("null")) + mark);
    return v ? image : nullptr;
}
// Explosion.
void rec_RgbaCtor(void* self, uint8_t r, uint8_t g, uint8_t b,
                  uint8_t a) {
    unsigned char* p = static_cast<unsigned char*>(self);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
    out("CRGBA::CRGBA(" + tagStack(self) + "," + unum(r) + "," +
        unum(g) + "," + unum(b) + "," + unum(a) + ")");
}
void* rec_FindPlayerPed(int32_t player) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.findPedQ, 0, mark);
    void* ret = v == 1 ? (void*)F.ownerEnt
                : v == 2 ? (void*)F.explodingEnt
                         : nullptr;
    out("FindPlayerPed(" + num(player) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void rec_RegisterReference(void* self, void** slot) {
    out("CEntity::RegisterReference(" + tagPtr(self) + "," +
        tagStack(slot) + ")");
}
void rec_CleanUpReference(void* self, void** slot) {
    out("CEntity::CleanUpOldReference(" + tagPtr(self) + "," +
        tagStack(slot) + ")");
}
void rec_TriggerExplosion(const Vec3* pos, float radius,
                          float force, void* a, void* b,
                          uint8_t flag, float damage) {
    out("CWorld::TriggerExplosion(" + vnum3(*pos) + "," +
        fnum(radius) + "," + fnum(force) + "," + tagPtr(a) +
        "," + tagPtr(b) + "," + unum(flag) + "," +
        fnum(damage) + ")");
}
float rec_FindGroundZ(float x, float y, float z, uint8_t* found,
                      void** entity) {
    std::string mark;
    long long v = qnext(g_pre.groundQ, 1, mark);
    if (found) *found = (uint8_t)v;
    if (entity) *entity = nullptr;
    out("CWorld::FindGroundZFor3DCoord(" + fnum(x) + "," +
        fnum(y) + "," + fnum(z) + ")->" + fnum(g_pre.groundZ) +
        ",found=" + num(v) + mark);
    return g_pre.groundZ;
}
uint8_t rec_GetWaterLevel(float x, float y, float z, float* out0,
                          float* out1, float* out2) {
    std::string mark;
    long long v = qnext(g_pre.waterQ, 0, mark);
    if (out0) *out0 = g_pre.waterLevel;
    if (out1) *out1 = g_pre.waterLevel;
    if (out2) *out2 = g_pre.waterLevel;
    out("CWaterLevel::GetWaterLevelNoWaves(" + fnum(x) + "," +
        fnum(y) + "," + fnum(z) + ")->" + num(v) + ",level=" +
        fnum(g_pre.waterLevel) + mark);
    return (uint8_t)v;
}
void rec_ReportCrime(int32_t type, void* a, void* b) {
    out("CCrime::ReportCrime(" + num(type) + "," + tagPtr(a) +
        "," + tagPtr(b) + ")");
}
void* rec_CreateFxSystem(void* self, char* name, Vec3* pos,
                         void* mat, uint8_t flag) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.fxQ, 0, mark);
    void* ret = v ? (void*)F.fxSys : nullptr;
    out("FxManager_c::CreateFxSystem(" + tagPtr(self) + "," +
        cstr(name) + "," + (pos ? vnum3(*pos) : std::string("null")) +
        "," + tagPtr(mat) + "," + unum(flag) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void rec_FxPlayAndKill(void* self) {
    out("FxSystem_c::PlayAndKill(" + tagPtr(self) + ")");
}
void* rec_StartFire(void* self, Vec3 pos, float radius,
                    uint8_t a, void* owner, uint32_t time,
                    int8_t b, uint8_t c) {
    Fixture& F = g_fix[g_side];
    out("CFireManager::StartFire(" + tagPtr(self) + "," +
        vnum3(pos) + "," + fnum(radius) + "," + unum(a) + "," +
        tagPtr(owner) + "," + unum(time) + "," + num(b) + "," +
        unum(c) + ")");
    return F.other;
}
void rec_CamShake(void* self, float force, float x, float y,
                  float z) {
    out("CCamera::CamShake(" + tagPtr(self) + "," + fnum(force) +
        "," + fnum(x) + "," + fnum(y) + "," + fnum(z) + ")");
}
void* rec_GetPad(int32_t idx) {
    Fixture& F = g_fix[g_side];
    out("CPad::GetPad(" + num(idx) + ")->PAD");
    return F.padObj;
}
void rec_StartShakeDistance(void* self, int16_t a, uint8_t b,
                            float x, float y, float z) {
    out("CPad::StartShake_Distance(" + tagPtr(self) + "," +
        num(a) + "," + unum(b) + "," + fnum(x) + "," + fnum(y) +
        "," + fnum(z) + ")");
}
uint8_t rec_IsCoop() {
    std::string mark;
    long long v = qnext(g_pre.coopQ, 0, mark);
    out("CGameLogic::IsCoopGameGoingOn()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_IncrementStat(uint16_t stat, float v) {
    out("CStats::IncrementStat(" + unum(stat) + "," + fnum(v) +
        ")");
}
void rec_AddPermanentShadow(uint8_t type, void* tex, Vec3* pos,
                            float a, float b, float c, float d,
                            int16_t e, uint8_t f, uint8_t g,
                            uint8_t h, float i, uint32_t j,
                            float k) {
    out("CShadows::AddPermanentShadow(" + unum(type) + "," +
        tagPtr(tex) + "," + vnum3(*pos) + "," + fnum(a) + "," +
        fnum(b) + "," + fnum(c) + "," + fnum(d) + "," + num(e) +
        "," + unum(f) + unum(g) + unum(h) + "," + fnum(i) +
        "," + unum(j) + "," + fnum(k) + ")");
}
void rec_AddLight(uint8_t type, Vec3 pos, Vec3 dir, float radius,
                  float r, float g, float b, uint8_t a,
                  uint8_t shadow, void* entity) {
    out("CPointLights::AddLight(" + unum(type) + "," +
        vnum3(pos) + "," + vnum3(dir) + "," + fnum(radius) +
        "," + fnum(r) + "," + fnum(g) + "," + fnum(b) + "," +
        unum(a) + "," + unum(shadow) + "," + tagPtr(entity) +
        ")");
}
void rec_TryStartFire(Vec3 pos, int8_t a, uint8_t b, uint8_t c,
                      float radius) {
    out("CCreepingFire::TryToStartFireAtCoors(" + vnum3(pos) +
        "," + num(a) + "," + unum(b) + "," + unum(c) + "," +
        fnum(radius) + ")");
}
void rec_InterestingAdd(void* self, int32_t type, void* entity) {
    out("CInterestingEvents::Add(" + tagPtr(self) + "," +
        num(type) + "," + tagPtr(entity) + ")");
}
void fireCommon(const char* name, float x, float y, float z,
                float radius, void* owner) {
    out(std::string("CWorld::") + name + "(" + fnum(x) + "," +
        fnum(y) + "," + fnum(z) + "," + fnum(radius) + "," +
        tagPtr(owner) + ")");
}
void rec_SetPedsOnFire(float x, float y, float z, float r,
                       void* o) {
    fireCommon("SetPedsOnFire", x, y, z, r, o);
}
void rec_SetCarsOnFire(float x, float y, float z, float r,
                       void* o) {
    fireCommon("SetCarsOnFire", x, y, z, r, o);
}
void rec_SetWorldOnFire(float x, float y, float z, float r,
                        void* o) {
    fireCommon("SetWorldOnFire", x, y, z, r, o);
}
uint8_t rec_VertLine(const Vec3* start, float dist, void* col,
                     void** entity, uint8_t a, uint8_t b,
                     uint8_t c, uint8_t d, uint8_t e, uint8_t f,
                     void* poly) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.vertLineQ, 0, mark);
    wr<float>(col, 0x08, g_pre.groundZ);
    *entity = F.other;
    out("CWorld::ProcessVerticalLine(" + vnum3(*start) + "," +
        fnum(dist) + "," + tagStack(col) + "," + unum(a) +
        unum(b) + unum(c) + unum(d) + unum(e) + unum(f) + "," +
        tagPtr(poly) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_Normalise(Vec3* v) {
    float mag = std::sqrt(v->x * v->x + v->y * v->y +
                          v->z * v->z);
    std::string before = vnum3(*v);
    if (mag == 0.0f) {
        v->x = 1.0f;
    } else {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    }
    out("CVector::Normalise(" + before + ")->" + vnum3(*v));
}
int32_t rec_Rand() {
    std::string mark;
    long long v = qnext(g_pre.randQ, 0, mark);
    out("rand()->" + num(v) + mark);
    return (int32_t)v;
}
// RainStreaks.
uint8_t rec_CamNoRain() {
    std::string mark;
    long long v = qnext(g_pre.camNoRainQ, 0, mark);
    out("CCullZones::CamNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_PlayerNoRain() {
    std::string mark;
    long long v = qnext(g_pre.playerNoRainQ, 0, mark);
    out("CCullZones::PlayerNoRain()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_RenderState(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," +
        tagSmall(value) + ")");
}
void* rec_Im3DTransform(void* verts, uint32_t count, void* mat,
                        uint32_t flags) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.im3dQ, 1, mark);
    void* ret = v ? (void*)F.vertexBuffer : nullptr;
    out("RwIm3DTransform(" + tagPtr(verts) + "," + unum(count) +
        "," + tagPtr(mat) + "," + unum(flags) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void rec_Im3DRender(int32_t prim, uint16_t* indices,
                    int32_t count) {
    out("RwIm3DRenderIndexedPrimitive(" + num(prim) + "," +
        tagPtr(indices) + "," + num(count) + ")");
}
void rec_Im3DEnd() { out("RwIm3DEnd()"); }
// GunSounds.
void rec_RelativeToCamera(Vec3* pos, void* placeable) {
    *pos = g_pre.relative;
    out("CAEAudioEnvironment::GetPositionRelativeToCamera(" +
        tagStack(pos) + "," + tagPtr(placeable) + ")->" +
        vnum3(*pos));
}
float rec_DistanceAttenuation(float dist) {
    std::string mark;
    long long v = qnext(g_pre.attenQ, -600, mark);
    float r = (float)v / 100.0f;
    out("CAEAudioEnvironment::GetDistanceAttenuation(" +
        fnum(dist) + ")->" + fnum(r) + mark);
    return r;
}
float rec_RandomRangeF(float lo, float hi) {
    std::string mark;
    long long v = qnext(g_pre.randFloatQ, 100, mark);
    float r = (float)v / 10000.0f;
    out("CAEAudioUtility::GetRandomNumberInRange(" + fnum(lo) +
        "," + fnum(hi) + ")->" + fnum(r) + mark);
    return r;
}
uint8_t rec_ResolveProbability(float p) {
    std::string mark;
    long long v = qnext(g_pre.probQ, 0, mark);
    out("CAEAudioUtility::ResolveProbability(" + fnum(p) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}

// ------------------------------------------------------------- seed
void seedMat(unsigned char* mat, Vec3 trans) {
    std::memset(mat, 0, 0x40);
    wr<float>(mat, 0x00, 1.0f);
    wr<float>(mat, 0x14, 1.0f);
    wr<float>(mat, 0x28, 1.0f);
    wr<float>(mat, 0x30, trans.x);
    wr<float>(mat, 0x34, trans.y);
    wr<float>(mat, 0x38, trans.z);
}
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(F.engineBlock, 0, sizeof F.engineBlock);
    F.enginePtr = F.engineBlock;
    wr<void*>(F.engineBlock, 0x248,
              reinterpret_cast<void*>(&rec_EngineMalloc));
    wr<void*>(F.engineBlock, 0x250,
              reinterpret_cast<void*>(&rec_EngineFree));
    std::memset(F.pixels, 0xA5, sizeof F.pixels);
    std::memset(F.palette, 0xA5, sizeof F.palette);
    std::memset(F.mallocArena, 0xA5, sizeof F.mallocArena);
    std::memset(F.popPeds, 0xA5, sizeof F.popPeds);
    std::memset(F.popCars, 0xA5, sizeof F.popCars);
    std::memset(F.popDealers, 0xA5, sizeof F.popDealers);
    std::memset(F.popGang, 0xA5, sizeof F.popGang);
    std::memset(F.popCops, 0xA5, sizeof F.popCops);
    std::memset(F.popOther, 0xA5, sizeof F.popOther);
    std::memset(F.popGroup, 0xA5, sizeof F.popGroup);
    F.popTimeIdx = 77;
    F.popWeek = 78;
    F.popZoneType = 79;
    F.popCurrZoneInfo = F.other;
    F.popCurrZone = F.other + 0x10;
    std::memset(F.pathObj, 0, sizeof F.pathObj);
    std::memset(F.pathNodes, 0, sizeof F.pathNodes);
    std::memset(F.pathNodes1, 0, sizeof F.pathNodes1);
    std::memset(F.adj, 0, sizeof F.adj);
    std::memset(F.adjDist, 0, sizeof F.adjDist);
    std::memset(F.adjLinks, 0, sizeof F.adjLinks);
    std::memset(F.pathLinks, 0, sizeof F.pathLinks);
    std::memset(F.entity, 0xA5, sizeof F.entity);
    std::memset(F.parentPed, 0, sizeof F.parentPed);
    std::memset(F.physical, 0, sizeof F.physical);
    seedMat(F.pedMat, {10.0f, 20.0f, 30.0f});
    seedMat(F.physMat, {1.0f, 2.0f, 3.0f});
    wr<void*>(F.parentPed, 0x18, F.pedMat);
    wr<void*>(F.physical, 0x18, F.physMat);
    wr<void*>(F.entity, 0xA8, F.parentPed);
    std::memset(F.volumes, 0, sizeof F.volumes);
    for (int i = 0; i < 256; ++i) F.volumes[i] = (int8_t)-5;
    F.volumes[61] = -10;
    F.volumes[62] = -11;
    F.volumes[63] = -12;
    F.volumes[64] = -13;
    F.volumes[65] = -14;
    F.volumes[66] = -15;
    F.volumes[67] = -16;
    F.volumes[68] = -17;
    F.volumes[100] = -20;
    F.volumes[149] = -21;
    F.volumes[150] = -22;
    F.volumes[152] = -23;
    F.volumesPtr = F.volumes;
    F.timerMs = 10000;
    std::memset(F.camera, 0, sizeof F.camera);
    std::memset(F.tileCam, 0xA5, sizeof F.tileCam);
    std::memset(F.frameBuf, 0, sizeof F.frameBuf);
    std::memset(F.zBuf, 0, sizeof F.zBuf);
    wr<void*>(F.camera, 0x08, F.parentFrame);
    wr<int32_t>(F.camera, 0x28, 1);
    wr<void*>(F.camera, 0x30,
              reinterpret_cast<void*>((uintptr_t)0x1111));
    wr<void*>(F.camera, 0x38,
              reinterpret_cast<void*>((uintptr_t)0x2222));
    wr<void*>(F.camera, 0x80, F.frameBuf);
    wr<void*>(F.camera, 0x88, F.zBuf);
    wr<float>(F.camera, 0x90, 0.5f);
    wr<float>(F.camera, 0x94, 0.5f);
    wr<float>(F.camera, 0xA0, 0.01f);
    wr<float>(F.camera, 0xA4, -0.02f);
    wr<float>(F.camera, 0xA8, 0.1f);
    wr<float>(F.camera, 0xAC, 100.0f);
    wr<int32_t>(F.frameBuf, 0x18, 64);
    wr<int32_t>(F.frameBuf, 0x1C, 64);
    wr<int32_t>(F.zBuf, 0x18, 64);
    wr<int32_t>(F.zBuf, 0x1C, 64);
    seedMat(F.ltm, {5.0f, 6.0f, 7.0f});
    std::memset(F.players, 0, sizeof F.players);
    F.playerInFocus = 0;
    F.timeStep = 1.0f;
    F.frameCounter = 1;
    for (int i = 0; i < 512; ++i) F.modelPtrs[i] = F.modelInfo;
    std::memset(F.modelInfo, 0, sizeof F.modelInfo);
    std::memset(F.modelSub, 0, sizeof F.modelSub);
    wr<void*>(F.modelInfo, 0x90, F.modelSub);
    wr<float>(F.modelSub, 0x54, 0.25f);
    wr<float>(F.modelSub, 0x58, -0.5f);
    wr<float>(F.modelSub, 0x5C, 0.75f);
    F.shadowTexPtr = F.shadowTex;
    std::memset(F.explodingEnt, 0, sizeof F.explodingEnt);
    std::memset(F.ownerEnt, 0, sizeof F.ownerEnt);
    seedMat(F.entMat, {100.0f, 200.0f, 30.0f});
    wr<void*>(F.explodingEnt, 0x18, F.entMat);
    wr<void*>(F.ownerEnt, 0x18, F.entMat);
    wr<int16_t>(F.explodingEnt, 0x32, 411);
    wr<int16_t>(F.ownerEnt, 0x32, 412);
    std::memset(F.rwObj, 0, sizeof F.rwObj);
    wr<void*>(F.rwObj, 0x08, F.rwFrame);
    F.rainF = 0.0f;
    F.windF = 2.0f;
    F.windDir[0] = 0.25f;
    F.windDir[1] = -0.5f;
    F.windDir[2] = 0.75f;
    F.underWater = 0.0f;
    F.rainStrength = 0;
    F.currArea = 0;
    F.codePause = 0;
    F.fogReduction = 0;
    std::memset(F.mobileSettings, 0, sizeof F.mobileSettings);
    wr<int32_t>(F.mobileSettings, 0x10, 1);
    F.tempIndices = 9;
    F.tempVertices = 9;
    std::memset(F.indexList, 0xA5, sizeof F.indexList);
    std::memset(F.vertexBuffer, 0xA5, sizeof F.vertexBuffer);
    // Kamera hujan: posisi inline +0x08 (mat null di skrip
    // hujan; TileRender memakai parent +0x08 yang sama).
    wr<float>(F.camera, 0x980, 0.1f);
    wr<float>(F.camera, 0x984, -0.2f);
    wr<float>(F.camera, 0x988, 0.3f);
    std::memset(F.weaponEntity, 0, sizeof F.weaponEntity);
    F.planeFreq[0] = 1.08f;
    F.planeFreq[1] = 1.0f;
    F.planeFreq[2] = 0.5f;
    std::memset(F.other, 0xA5, sizeof F.other);
}

// ------------------------------------------------------------- dump
void dumpBmp(void* ret) {
    Fixture& F = g_fix[g_side];
    std::string line = "state ret=" + tagPtr(ret) +
                       " streamPos=" + unum(g_pre.streamPos);
    if (ret) {
        line += " w=" + num(rd<int32_t>(F.imageObj, 0x04)) +
                " h=" + num(rd<int32_t>(F.imageObj, 0x08)) +
                " depth=" + num(rd<int32_t>(F.imageObj, 0x0C)) +
                " stride=" + num(rd<int32_t>(F.imageObj, 0x10)) +
                " pixels=" + hexBytes(F.pixels, 64) +
                " palette=" + hexBytes(F.palette, 32);
    }
    out(line);
}
uint32_t fnv(const uint8_t* p, size_t n, uint32_t h) {
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}
void dumpPop() {
    Fixture& F = g_fix[g_side];
    uint32_t h = 2166136261u;
    h = fnv(F.popPeds, sizeof F.popPeds, h);
    h = fnv(F.popCars, sizeof F.popCars, h);
    h = fnv(F.popDealers, sizeof F.popDealers, h);
    h = fnv(F.popGang, sizeof F.popGang, h);
    h = fnv(F.popCops, sizeof F.popCops, h);
    h = fnv(F.popOther, sizeof F.popOther, h);
    h = fnv(F.popGroup, sizeof F.popGroup, h);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%08x", h);
    out(std::string("state hash=") + buf +
        " timeIdx=" + num(F.popTimeIdx) +
        " week=" + num(F.popWeek) +
        " zoneType=" + num(F.popZoneType) +
        " currZoneInfo=" + tagPtr(F.popCurrZoneInfo) +
        " currZone=" + tagPtr(F.popCurrZone) +
        " first=" + unum(F.popPeds[0]) + "," + unum(F.popCars[0]) +
        "," + unum(F.popGroup[0]) + "," + unum(F.popGroup[17]) +
        " last=" + unum(F.popPeds[479]) + "," +
        unum(F.popOther[479]) + "," +
        unum(F.popGroup[479 * 18]) + "," +
        unum(F.popGroup[479 * 18 + 17]));
}
void dumpPath(const uint32_t* outNodes, int16_t count,
              float dist) {
    Fixture& F = g_fix[g_side];
    std::string line = "state count=" + num(count) +
                       " dist=" + fnum(dist) + " nodes=";
    for (int i = 0; i < 8; ++i) {
        if (i) line += ",";
        line += unum(outNodes[i]);
    }
    line += " nodeDist=";
    for (int i = 0; i < 8; ++i) {
        if (i) line += ",";
        line += num(rd<int16_t>(F.pathNodes + i * 0x28, 0x16));
    }
    line += " onList=" +
            num(rd<int32_t>(F.pathObj, 0x4568)) + " hash=";
    bool first = true;
    for (int b = 0; b < 512; ++b) {
        void* node = rd<void*>(F.pathObj, 0x08 + b * 8);
        if (!node) continue;
        if (!first) line += ";";
        first = false;
        line += num(b) + ":";
        int guard = 0;
        while (node && guard++ < 16) {
            const unsigned char* np =
                static_cast<const unsigned char*>(node);
            if (np >= F.pathNodes &&
                np < F.pathNodes + sizeof F.pathNodes)
                line += "n" +
                        unum((size_t)(np - F.pathNodes) / 0x28);
            else if (np >= F.pathNodes1 &&
                     np < F.pathNodes1 + sizeof F.pathNodes1)
                line += "m" +
                        unum((size_t)(np - F.pathNodes1) / 0x28);
            else
                line += "BAD";
            node = rd<void*>(np, 0x00);
            if (node) line += ">";
        }
    }
    if (first) line += "empty";
    out(line);
}
void dumpTile(void* ret) {
    Fixture& F = g_fix[g_side];
    out("state ret=" + tagPtr(ret) +
        " tileParent=" + tagPtr(rd<void*>(F.tileCam, 0x08)) +
        " tileFrameBuf=" + tagPtr(rd<void*>(F.tileCam, 0x80)) +
        " tileZBuf=" + tagPtr(rd<void*>(F.tileCam, 0x88)) +
        " begin=" + tagSmall(rd<void*>(F.tileCam, 0x30)) +
        " end=" + tagSmall(rd<void*>(F.tileCam, 0x38)) +
        " subFrame=" + num(rd<int32_t>(F.subFrame, 0x18)) + "x" +
        num(rd<int32_t>(F.subFrame, 0x1C)) +
        " framePos=" +
        vnum(reinterpret_cast<const float*>(F.frameObj + 0x50)) +
        " pixels=" + hexBytes(F.pixels, 24));
}
void dumpRain() {
    Fixture& F = g_fix[g_side];
    std::string line = "state strength=" + num(F.rainStrength) +
                       " indices=" + num(F.tempIndices) +
                       " vertices=" + num(F.tempVertices) +
                       " verts=";
    for (int i = 0; i < 6; ++i) {
        const unsigned char* v = F.vertexBuffer + i * 0x24;
        char buf[32];
        std::snprintf(buf, sizeof buf, "%x",
                      rd<uint32_t>(v, 0x18));
        if (i) line += ";";
        line += vnum(reinterpret_cast<const float*>(v)) + "/" +
                buf;
    }
    line += " idx=";
    for (int i = 0; i < 8; ++i) {
        if (i) line += ",";
        line += unum(F.indexList[i]);
    }
    out(line);
}
void dumpGun() {
    Fixture& F = g_fix[g_side];
    out("state planeIdx=" +
        num(rd<int8_t>(F.weaponEntity, 0x92)) +
        " lastFire=" + unum(rd<uint32_t>(F.weaponEntity, 0xAC)));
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

constexpr uint32_t kM_bmp = 1u << 0;
constexpr uint32_t kM_pop = 1u << 1;
constexpr uint32_t kM_path = 1u << 2;
constexpr uint32_t kM_pedhit = 1u << 3;
constexpr uint32_t kM_tile = 1u << 4;
constexpr uint32_t kM_expl = 1u << 5;
constexpr uint32_t kM_rain = 1u << 6;
constexpr uint32_t kM_gun = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv",
     nullptr, reinterpret_cast<void*>(&rec_StreamOpen),
     kM_bmp | kM_tile},
    {"_Z13RwStreamCloseP8RwStreamPv", nullptr,
     reinterpret_cast<void*>(&rec_StreamClose),
     kM_bmp | kM_tile},
    {"_Z12RwStreamReadP8RwStreamPvj", nullptr,
     reinterpret_cast<void*>(&rec_StreamRead), kM_bmp},
    {"_Z12RwStreamSkipP8RwStreamj", nullptr,
     reinterpret_cast<void*>(&rec_StreamSkip), kM_bmp},
    {"_Z13RwStreamWriteP8RwStreamPKvj", nullptr,
     reinterpret_cast<void*>(&rec_StreamWrite), kM_tile},
    {"_Z13RwMemNative32Pvj", nullptr,
     reinterpret_cast<void*>(&rec_MemNative32), kM_bmp},
    {"_Z8_rwerroriz", nullptr,
     reinterpret_cast<void*>(&rec_RwError), kM_bmp},
    {"_Z10RwErrorSetP7RwError", nullptr,
     reinterpret_cast<void*>(&rec_RwErrorSet), kM_bmp},
    {"_Z13RwImageCreateiii", nullptr,
     reinterpret_cast<void*>(&rec_ImageCreate),
     kM_bmp | kM_tile},
    {"_Z21RwImageAllocatePixelsP7RwImage", nullptr,
     reinterpret_cast<void*>(&rec_ImageAllocatePixels),
     kM_bmp | kM_tile},
    {"_Z14RwImageDestroyP7RwImage", nullptr,
     reinterpret_cast<void*>(&rec_ImageDestroy),
     kM_bmp | kM_tile},
    {"_ZN8CFileMgr6SetDirEPKc", nullptr,
     reinterpret_cast<void*>(&rec_SetDir), kM_pop},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr,
     reinterpret_cast<void*>(&rec_OpenFile), kM_pop},
    {"_ZN8CFileMgr9CloseFileEy", nullptr,
     reinterpret_cast<void*>(&rec_CloseFile), kM_pop},
    {"_ZN11CFileLoader8LoadLineEy", nullptr,
     reinterpret_cast<void*>(&rec_LoadLine), kM_pop},
    {"_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
     nullptr, reinterpret_cast<void*>(&rec_FindNode), kM_path},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded),
     kM_pedhit | kM_gun},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr,
     reinterpret_cast<void*>(&rec_LoadBank),
     kM_pedhit | kM_gun},
    {"_ZN12CAudioEngine19IsLoadingTuneActiveEv", nullptr,
     reinterpret_cast<void*>(&rec_TuneActive),
     kM_pedhit | kM_gun},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_RandomRange), kM_pedhit},
    {"_ZN23CAECollisionAudioEntity30GetSurfaceHardnessVolumeOffsetEh",
     nullptr, reinterpret_cast<void*>(&rec_Hardness), kM_pedhit},
    {"_ZN12CAudioEngine15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh",
     nullptr, reinterpret_cast<void*>(&rec_ReportCollision),
     kM_pedhit},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInitialise),
     kM_pedhit | kM_gun},
    {"_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_RegisterPhysical),
     kM_pedhit | kM_gun},
    {"_ZN8CAESound24SetIndividualEnvironmentEtt", nullptr,
     reinterpret_cast<void*>(&rec_SetIndividualEnv), kM_pedhit},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestNewSound),
     kM_pedhit | kM_gun},
    {"_Z14RwCameraCreatev", nullptr,
     reinterpret_cast<void*>(&rec_CameraCreate), kM_tile},
    {"_Z15RwCameraDestroyP8RwCamera", nullptr,
     reinterpret_cast<void*>(&rec_CameraDestroy), kM_tile},
    {"_Z13RwFrameGetLTMP7RwFrame", nullptr,
     reinterpret_cast<void*>(&rec_FrameGetLTM), kM_tile},
    {"_Z24RwCameraSetNearClipPlaneP8RwCameraf", nullptr,
     reinterpret_cast<void*>(&rec_SetNear), kM_tile},
    {"_Z23RwCameraSetFarClipPlaneP8RwCameraf", nullptr,
     reinterpret_cast<void*>(&rec_SetFar), kM_tile},
    {"_Z21RwCameraSetProjectionP8RwCamera18RwCameraProjection",
     nullptr, reinterpret_cast<void*>(&rec_SetProjection),
     kM_tile},
    {"_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d", nullptr,
     reinterpret_cast<void*>(&rec_SetViewWindow), kM_tile},
    {"_Z21RwCameraSetViewOffsetP8RwCameraPK5RwV2d", nullptr,
     reinterpret_cast<void*>(&rec_SetViewOffset), kM_tile},
    {"_Z14RwRasterCreateiiii", nullptr,
     reinterpret_cast<void*>(&rec_RasterCreate), kM_tile},
    {"_Z17RwRasterSubRasterP8RwRasterS0_P6RwRect", nullptr,
     reinterpret_cast<void*>(&rec_RasterSubRaster), kM_tile},
    {"_Z15RwRasterDestroyP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_RasterDestroy), kM_tile},
    {"_Z13RwFrameCreatev", nullptr,
     reinterpret_cast<void*>(&rec_FrameCreate), kM_tile},
    {"_Z14RwFrameDestroyP7RwFrame", nullptr,
     reinterpret_cast<void*>(&rec_FrameDestroy), kM_tile},
    {"_Z20RwFrameUpdateObjectsP7RwFrame", nullptr,
     reinterpret_cast<void*>(&rec_FrameUpdateObjects), kM_tile},
    {"_Z16RwMatrixOptimizeP11RwMatrixTagPK17RwMatrixTolerance",
     nullptr, reinterpret_cast<void*>(&rec_MatrixOptimize),
     kM_tile},
    {"_Z25_rwObjectHasFrameSetFramePvP7RwFrame", nullptr,
     reinterpret_cast<void*>(&rec_SetFrame), kM_tile},
    {"_Z20RwImageSetFromRasterP7RwImageP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_ImageSetFromRaster), kM_tile},
    {"_ZN5CRGBAC1Ehhhh", "_ZN5CRGBAC2Ehhhh",
     reinterpret_cast<void*>(&rec_RgbaCtor), kM_expl},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_expl},
    {"_ZN7CEntity17RegisterReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_RegisterReference), kM_expl},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_CleanUpReference), kM_expl},
    {"_ZN6CWorld16TriggerExplosionERK7CVectorffP7CEntityS4_bf",
     nullptr, reinterpret_cast<void*>(&rec_TriggerExplosion),
     kM_expl},
    {"_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_FindGroundZ), kM_expl},
    {"_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_", nullptr,
     reinterpret_cast<void*>(&rec_GetWaterLevel), kM_expl},
    {"_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed",
     nullptr, reinterpret_cast<void*>(&rec_ReportCrime),
     kM_expl},
    {"_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
     nullptr, reinterpret_cast<void*>(&rec_CreateFxSystem),
     kM_expl},
    {"_ZN10FxSystem_c11PlayAndKillEv", nullptr,
     reinterpret_cast<void*>(&rec_FxPlayAndKill), kM_expl},
    {"_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah", nullptr,
     reinterpret_cast<void*>(&rec_StartFire), kM_expl},
    {"_ZN7CCamera8CamShakeEffff", nullptr,
     reinterpret_cast<void*>(&rec_CamShake), kM_expl},
    {"_ZN4CPad6GetPadEi", nullptr,
     reinterpret_cast<void*>(&rec_GetPad), kM_expl},
    {"_ZN4CPad19StartShake_DistanceEshfff", nullptr,
     reinterpret_cast<void*>(&rec_StartShakeDistance), kM_expl},
    {"_ZN10CGameLogic17IsCoopGameGoingOnEv", nullptr,
     reinterpret_cast<void*>(&rec_IsCoop), kM_expl},
    {"_ZN6CStats13IncrementStatEtf", nullptr,
     reinterpret_cast<void*>(&rec_IncrementStat), kM_expl},
    {"_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
     nullptr, reinterpret_cast<void*>(&rec_AddPermanentShadow),
     kM_expl},
    {"_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
     nullptr, reinterpret_cast<void*>(&rec_AddLight), kM_expl},
    {"_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf",
     nullptr, reinterpret_cast<void*>(&rec_TryStartFire),
     kM_expl},
    {"_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_InterestingAdd), kM_expl},
    {"_ZN6CWorld13SetPedsOnFireEffffP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_SetPedsOnFire), kM_expl},
    {"_ZN6CWorld13SetCarsOnFireEffffP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_SetCarsOnFire), kM_expl},
    {"_ZN6CWorld14SetWorldOnFireEffffP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_SetWorldOnFire), kM_expl},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
     nullptr, reinterpret_cast<void*>(&rec_VertLine), kM_expl},
    {"_ZN7CVector9NormaliseEv", nullptr,
     reinterpret_cast<void*>(&rec_Normalise), kM_expl},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_expl | kM_rain},
    {"_ZN10CCullZones9CamNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_CamNoRain), kM_rain},
    {"_ZN10CCullZones12PlayerNoRainEv", nullptr,
     reinterpret_cast<void*>(&rec_PlayerNoRain), kM_rain},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderState), kM_rain},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     nullptr, reinterpret_cast<void*>(&rec_Im3DTransform),
     kM_rain},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
     nullptr, reinterpret_cast<void*>(&rec_Im3DRender), kM_rain},
    {"_Z9RwIm3DEndv", nullptr,
     reinterpret_cast<void*>(&rec_Im3DEnd), kM_rain},
    {"_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorP10CPlaceable",
     nullptr, reinterpret_cast<void*>(&rec_RelativeToCamera),
     kM_gun},
    {"_ZN19CAEAudioEnvironment22GetDistanceAttenuationEf", nullptr,
     reinterpret_cast<void*>(&rec_DistanceAttenuation), kM_gun},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEff", nullptr,
     reinterpret_cast<void*>(&rec_RandomRangeF), kM_gun},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf", nullptr,
     reinterpret_cast<void*>(&rec_ResolveProbability), kM_gun},
};

using BmpFn = void* (*)(const char*);
using PopFn = void (*)();
using PathFn = void (*)(void*, uint8_t, Vec3, uint32_t, Vec3,
                        void*, int16_t*, int32_t, float*, float,
                        void*, float, uint8_t, uint32_t, uint8_t,
                        uint8_t);
using PedHitFn = void (*)(void*, int32_t, void*, uint8_t, float,
                          uint32_t);
using TileFn = void* (*)(void*, int32_t, int32_t, int32_t,
                         int32_t, void*, void*, void*);
using ArchiveFn = void* (*)(void*, int32_t, int32_t, void*);
using ExplFn = void (*)();
using AddExplFn = uint8_t (*)(void*, void*, int32_t, Vec3,
                              uint32_t, uint8_t, float, uint8_t);
using ProbeTypeFn = int32_t (*)(uint8_t);
using ProbePosFn = Vec3* (*)(uint8_t);
using ProbeCounterFn = uint8_t (*)(uint8_t);
using RainFn = void (*)();
using GunFn = void (*)(void*, void*, int16_t, int16_t, int16_t,
                       int16_t, int16_t, int32_t, float, float,
                       float);
struct Fns {
    BmpFn bmp[2];
    PopFn pop[2];
    PathFn path[2];
    PedHitFn pedhit[2];
    TileFn tile[2];
    ArchiveFn tileArchive[2];
    ExplFn expl[2];
    ExplFn explInit[2];
    AddExplFn addExpl[2];
    ProbeTypeFn probeType[2];
    ProbePosFn probePos[2];
    ProbeCounterFn probeCounter[2];
    RainFn rain[2];
    GunFn gun[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_Z14RtBMPImageReadPKc", f.bmp[0], f.bmp[1]) ||
        !c.pair("_ZN9CPopCycle10InitialiseEv", f.pop[0],
                f.pop[1]) ||
        !c.pair("_ZN9CPathFind12DoPathSearchEh7CVector12CNodeAddressS0_PS1_PsiPffS2_fbS1_bb",
                f.path[0], f.path[1]) ||
        !c.pair("_ZN17CAEPedAudioEntity12HandlePedHitEiP9CPhysicalhfj",
                f.pedhit[0], f.pedhit[1]) ||
        !c.pair("_Z12RtTileRenderP8RwCameraiiiiPFS0_S0_iiPvEPFP7RwImageS5_iiS1_ES1_",
                f.tile[0], f.tile[1]) ||
        !c.pair("_Z20RtTileDefaultArchiveP7RwImageiiPv",
                f.tileArchive[0], f.tileArchive[1]) ||
        !c.pair("_ZN10CExplosion6UpdateEv", f.expl[0],
                f.expl[1]) ||
        !c.pair("_ZN10CExplosion10InitialiseEv", f.explInit[0],
                f.explInit[1]) ||
        !c.pair("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh",
                f.addExpl[0], f.addExpl[1]) ||
        !c.pair("_ZN10CExplosion16GetExplosionTypeEh",
                f.probeType[0], f.probeType[1]) ||
        !c.pair("_ZN10CExplosion20GetExplosionPositionEh",
                f.probePos[0], f.probePos[1]) ||
        !c.pair("_ZN10CExplosion25GetExplosionActiveCounterEh",
                f.probeCounter[0], f.probeCounter[1]) ||
        !c.pair("_ZN8CWeather17RenderRainStreaksEv", f.rain[0],
                f.rain[1]) ||
        !c.pair("_ZN20CAEWeaponAudioEntity13PlayGunSoundsEP9CPhysicalsssssifff",
                f.gun[0], f.gun[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.bmp[side]);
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
                    (std::string("w88 slot GOT ") +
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
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"RwEngineInstance", nullptr, (void*)&F.enginePtr,
             kM_bmp | kM_tile},
            {"_ZN9CPopCycle13m_nMaxNumPedsE", nullptr,
             (void*)F.popPeds, kM_pop},
            {"_ZN9CPopCycle13m_nMaxNumCarsE", nullptr,
             (void*)F.popCars, kM_pop},
            {"_ZN9CPopCycle14m_nPercDealersE", nullptr,
             (void*)F.popDealers, kM_pop},
            {"_ZN9CPopCycle11m_nPercGangE", nullptr,
             (void*)F.popGang, kM_pop},
            {"_ZN9CPopCycle11m_nPercCopsE", nullptr,
             (void*)F.popCops, kM_pop},
            {"_ZN9CPopCycle12m_nPercOtherE", nullptr,
             (void*)F.popOther, kM_pop},
            {"_ZN9CPopCycle16m_nPercTypeGroupE", nullptr,
             (void*)F.popGroup, kM_pop},
            {"_ZN9CPopCycle19m_nCurrentTimeIndexE", nullptr,
             (void*)&F.popTimeIdx, kM_pop},
            {"_ZN9CPopCycle20m_nCurrentTimeOfWeekE", nullptr,
             (void*)&F.popWeek, kM_pop},
            {"_ZN9CPopCycle18m_nCurrentZoneTypeE", nullptr,
             (void*)&F.popZoneType, kM_pop},
            {"_ZN9CPopCycle15m_pCurrZoneInfoE", nullptr,
             (void*)&F.popCurrZoneInfo, kM_pop},
            {"_ZN9CPopCycle11m_pCurrZoneE", nullptr,
             (void*)&F.popCurrZone, kM_pop},
            {"AEAudioHardware", nullptr, (void*)F.audioHw,
             kM_pedhit | kM_gun},
            {"AESoundManager", nullptr, (void*)F.soundMgr,
             kM_pedhit | kM_gun},
            {"AudioEngine", nullptr, (void*)F.audioEngine,
             kM_pedhit | kM_gun},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE", nullptr,
             (void*)&F.volumesPtr, kM_pedhit | kM_gun},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_pedhit | kM_expl | kM_gun},
            {"_ZN6CWorld7PlayersE", nullptr, (void*)F.players,
             kM_expl},
            {"_ZN6CWorld13PlayerInFocusE", nullptr,
             (void*)&F.playerInFocus, kM_expl},
            {"_ZN6CTimer12ms_fTimeStepE", nullptr,
             (void*)&F.timeStep, kM_expl},
            {"_ZN6CTimer14m_FrameCounterE", nullptr,
             (void*)&F.frameCounter, kM_expl},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
             (void*)F.modelPtrs, kM_expl},
            {"g_fxMan", nullptr, (void*)F.fxMan, kM_expl},
            {"g_InterestingEvents", nullptr, (void*)F.interesting,
             kM_expl},
            {"TheCamera", nullptr, (void*)F.camera,
             kM_expl | kM_rain},
            {"gFireManager", nullptr, (void*)F.fireManager,
             kM_expl},
            {"gpShadowExplosionTex", nullptr,
             (void*)&F.shadowTexPtr, kM_expl},
            {"_ZN8CWeather4RainE", nullptr, (void*)&F.rainF,
             kM_rain},
            {"_ZN8CWeather4WindE", nullptr, (void*)&F.windF,
             kM_rain},
            {"_ZN8CWeather7WindDirE", nullptr, (void*)F.windDir,
             kM_rain},
            {"_ZN8CWeather14UnderWaternessE", nullptr,
             (void*)&F.underWater, kM_rain},
            {"_ZN8CWeather27CurrentRainParticleStrengthE", nullptr,
             (void*)&F.rainStrength, kM_rain},
            {"_ZN14MobileSettings8settingsE", nullptr,
             (void*)F.mobileSettings, kM_rain},
            {"TempBufferIndicesStored", nullptr,
             (void*)&F.tempIndices, kM_rain},
            {"TempBufferVerticesStored", nullptr,
             (void*)&F.tempVertices, kM_rain},
            {"TempBufferRenderIndexList", nullptr,
             (void*)F.indexList, kM_rain},
            {"TempVertexBuffer", nullptr, (void*)F.vertexBuffer,
             kM_rain},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_rain},
            {"_ZN6CTimer11m_CodePauseE", nullptr,
             (void*)&F.codePause, kM_rain},
            {"_ZN10CTimeCycle14m_FogReductionE", nullptr,
             (void*)&F.fogReduction, kM_rain},
            {"gfWeaponPlaneFrequencyVariations", nullptr,
             (void*)F.planeFreq, kM_gun},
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
                    (std::string("w88 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w88 GOT patch sink+global sisa-kecil");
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

} // namespace wave88

// ------------------------------------------------------------- cases
DT_TEST(wave88, w88_bmp_read, "_Z14RtBMPImageReadPKc") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_bmp)) return;
    auto put = [](const std::vector<unsigned char>& b) {
        g_pre.streamBytes.insert(g_pre.streamBytes.end(),
                                 b.begin(), b.end());
    };
    auto put32 = [&](uint32_t v) {
        unsigned char b[4];
        std::memcpy(b, &v, 4);
        put({b[0], b[1], b[2], b[3]});
    };
    auto put16 = [&](uint16_t v) {
        put({(unsigned char)(v & 0xFF),
             (unsigned char)(v >> 8)});
    };
    // Header file 14 byte + headSize; offset di +6 fileHeader.
    auto fileHeader = [&](uint32_t offset, int32_t headSize) {
        put32(0x00004D42u); // 'BM' + fileSize low
        put32(0);           // fileSize high + resv1
        put16(0);           // resv2
        put32(offset);
        put32((uint32_t)headSize);
    };
    auto info40 = [&](int32_t w, int32_t h, int16_t bits,
                      int32_t compress, int32_t colsUsed) {
        put32((uint32_t)w);
        put32((uint32_t)h);
        put16(1); // planes
        put16((uint16_t)bits);
        put32((uint32_t)compress);
        put32(0); put32(0); put32(0);
        put32((uint32_t)colsUsed);
        put32(0);
    };
    script(c, {"RwStreamOpen(2,1,\"x.bmp\")->null", "state ret=null"},
           {"RwStreamRead", "RwImageCreate"},
           "w88 bmp open gagal", [&](int side) {
               g_pre.openQ.set({0});
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwStreamRead(STREAM,STACK,4)->2", "state ret=null"},
           {"RwImageCreate"}, "w88 bmp marker pendek",
           [&](int side) {
               put({0x42, 0x4D});
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwMemNative32(STACK,4)=5a5a0000", "state ret=null"},
           {"RwImageCreate"}, "w88 bmp magic salah",
           [&](int side) {
               put32(0x00005A5Au);
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"_rwerror(0x80000009)", "RwErrorSet(0,",
               "state ret=null"},
           {"RwImageCreate"}, "w88 bmp RLE4 ditolak",
           [&](int side) {
               fileHeader(54, 40);
               info40(2, 2, 4, 2, 0);
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageCreate(2,2,32)->IMAGE",
               "RwStreamSkip(STREAM,0)->STREAM",
               "EngineMalloc(24)->MALLOC", "state ret=IMAGE"},
           {"_rwerror", "RwImageDestroy"},
           "w88 bmp 24bpp sukses", [&](int side) {
               fileHeader(54, 40);
               info40(2, 2, 24, 0, 0);
               // Dua baris stride 8, bottom-up BGR.
               put({10, 20, 30, 40, 50, 60, 0, 0});
               put({70, 80, 90, 100, 110, 120, 0, 0});
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageCreate(3,2,8)->IMAGE", "state ret=IMAGE"},
           {"_rwerror"}, "w88 bmp 8bpp palette", [&](int side) {
               fileHeader(54 + 16, 40);
               info40(3, 2, 8, 0, 4);
               for (int i = 0; i < 4; ++i)
                   put({(unsigned char)(i * 10),
                        (unsigned char)(i * 10 + 1),
                        (unsigned char)(i * 10 + 2), 0xEE});
               put({0, 1, 2, 0}); // baris bawah stride 4
               put({3, 2, 1, 0});
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageCreate(4,1,4)->IMAGE", "state ret=IMAGE"},
           {"_rwerror"}, "w88 bmp 4bpp OS2", [&](int side) {
               fileHeader(14 + 12 + 48, 12);
               put16(4); put16(1); put16(1); put16(4);
               for (int i = 0; i < 16; ++i)
                   put({(unsigned char)i, (unsigned char)(i + 1),
                        (unsigned char)(i + 2)});
               put({0x01, 0x23, 0, 0}); // stride 4
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageCreate(8,1,4)->IMAGE", "state ret=IMAGE"},
           {"_rwerror"}, "w88 bmp 1bpp palette", [&](int side) {
               fileHeader(54 + 8, 40);
               info40(8, 1, 1, 0, 2);
               put({0, 0, 0, 0, 255, 255, 255, 0});
               put({0xA5, 0, 0, 0}); // stride 4
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"state ret=IMAGE"}, {"_rwerror", "RwImageDestroy"},
           "w88 bmp RLE8 run absolute end", [&](int side) {
               fileHeader(54 + 16, 40);
               info40(4, 2, 8, 1, 4);
               for (int i = 0; i < 4; ++i)
                   put({(unsigned char)i, 0, 0, 0});
               // Baris 0: run 4x idx2, end of line.
               put({4, 2, 0, 0});
               // Baris 1: absolute 3 + pad, run 1, end bitmap.
               put({0, 3, 1, 2, 3, 0, 1, 0, 0, 1});
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageDestroy(IMAGE)", "state ret=null"},
           {}, "w88 bmp RLE8 delta gagal", [&](int side) {
               fileHeader(54 + 16, 40);
               info40(4, 1, 8, 1, 4);
               for (int i = 0; i < 4; ++i)
                   put({(unsigned char)i, 0, 0, 0});
               put({0, 2, 1, 1}); // delta: tidak didukung
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageCreate(2,2,32)->null", "state ret=null"},
           {"EngineMalloc"}, "w88 bmp create gagal",
           [&](int side) {
               g_pre.createQ.set({0});
               fileHeader(54, 40);
               info40(2, 2, 24, 0, 0);
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageAllocatePixels(IMAGE)->null",
               "RwImageDestroy(IMAGE)", "state ret=null"},
           {"EngineMalloc"}, "w88 bmp alloc pixels gagal",
           [&](int side) {
               g_pre.allocPixQ.set({0});
               fileHeader(54, 40);
               info40(2, 2, 24, 0, 0);
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"state ret=null"}, {"RwImageDestroy"},
           "w88 bmp palette pendek bocor", [&](int side) {
               fileHeader(54 + 16, 40);
               info40(3, 2, 8, 0, 4);
               put({1, 2, 3}); // palette terpotong
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwStreamSkip(STREAM,0)->null",
               "RwImageDestroy(IMAGE)", "state ret=null"},
           {"EngineMalloc"}, "w88 bmp skip gagal",
           [&](int side) {
               g_pre.skipQ.set({0});
               fileHeader(54, 40);
               info40(2, 2, 24, 0, 0);
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"EngineMalloc(24)->null", "_rwerror(0x80000013)",
               "RwImageDestroy(IMAGE)", "state ret=null"},
           {}, "w88 bmp malloc gagal", [&](int side) {
               g_pre.mallocQ.set({0});
               fileHeader(54, 40);
               info40(2, 2, 24, 0, 0);
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"RwImageDestroy(IMAGE)", "state ret=null"},
           {}, "w88 bmp baris pendek", [&](int side) {
               fileHeader(54, 40);
               info40(2, 2, 24, 0, 0);
               put({1, 2, 3}); // baris pertama terpotong
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
    script(c, {"_rwerror(0x80000009)", "EngineFree(MALLOC)",
               "RwImageDestroy(IMAGE)", "state ret=null"},
           {}, "w88 bmp compress asing", [&](int side) {
               fileHeader(54, 40);
               info40(2, 2, 8, 3, 0);
               // depth 8 palette 256 entri: sediakan penuh.
               for (int i = 0; i < 256; ++i)
                   put({(unsigned char)i, 0, 0, 0});
               void* ret = f.bmp[side]("x.bmp");
               dumpBmp(ret);
           });
}

DT_TEST(wave88, w88_pop_init, "_ZN9CPopCycle10InitialiseEv") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pop)) return;
    auto lineFor = [](int idx, int mode) {
        std::string s;
        int vals[24];
        if (mode == 0) {
            vals[0] = 10 + (idx % 7);
            vals[1] = 20 + (idx % 5);
            vals[2] = idx % 11;
            vals[3] = idx % 13;
            vals[4] = idx % 3;
            vals[5] = 50;
            for (int i = 0; i < 18; ++i)
                vals[6 + i] = (idx + i) % 9;
            if (idx == 0)
                for (int i = 0; i < 18; ++i) vals[6 + i] = 0;
            if (idx == 1) {
                for (int i = 0; i < 18; ++i) vals[6 + i] = 10;
                vals[6] = 300; // truncation uint8
                vals[0] = 261;
            }
            if (idx == 2)
                for (int i = 0; i < 18; ++i) vals[6 + i] = 5;
        } else {
            vals[0] = 1; vals[1] = 2; vals[2] = 3;
            vals[3] = 4; vals[4] = 5; vals[5] = 6;
            for (int i = 0; i < 18; ++i)
                vals[6 + i] = i == 0 ? 100 : 0;
        }
        for (int i = 0; i < 24; ++i) {
            if (i) s += " ";
            s += num(vals[i]);
        }
        return s;
    };
    script(c, {"CFileMgr::SetDir(\"DATA\")",
               "CFileMgr::OpenFile(\"POPCYCLE.DAT\",\"rb\")->4660",
               "CFileMgr::SetDir(\"\")", "CFileMgr::CloseFile(4660)",
               "timeIdx=0", "week=0", "zoneType=-1",
               "currZoneInfo=null", "currZone=OTHER+0x10"},
           {}, "w88 pop 480 baris bervariasi", [&](int side) {
               g_pre.lines.push_back("// komentar");
               g_pre.lines.push_back("");
               for (int i = 0; i < 480; ++i) {
                   if (i == 240) g_pre.lines.push_back("/ tengah");
                   g_pre.lines.push_back(lineFor(i, 0));
               }
               f.pop[side]();
               dumpPop();
           });
    script(c, {"timeIdx=0", "first=1,2,100,0"},
           {}, "w88 pop konstanta sederhana", [&](int side) {
               for (int i = 0; i < 480; ++i)
                   g_pre.lines.push_back(lineFor(i, 1));
               f.pop[side]();
               dumpPop();
           });
}

DT_TEST(wave88, w88_path_search,
        "_ZN9CPathFind12DoPathSearchEh7CVector12CNodeAddressS0_PS1_PsiPffS2_fbS1_bb") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_path)) return;
    auto nodeAddr = [](int region, int idx) {
        return (uint32_t)(region | (idx << 16));
    };
    // Graf rantai 0-1-2-3 (+ cabang 1-4, node 5 terisolasi,
    // node 6 water, node 7 one-way) region 0.
    auto seedGraph = [&](int side) {
        Fixture& F = g_fix[side];
        wr<void*>(F.pathObj, 0x1008, F.pathNodes);
        wr<void*>(F.pathObj, 0x1248, F.pathLinks);
        wr<void*>(F.pathObj, 0x1488, F.adj);
        wr<void*>(F.pathObj, 0x16C8, F.adjDist);
        wr<void*>(F.pathObj, 0x1B48, F.adjLinks);
        // Adjacency: [node][tetangga...] indeks global adj.
        struct Edge { int from, to, dist, link; };
        const Edge edges[] = {
            {0, 1, 2, 0}, {1, 0, 2, 0}, {1, 2, 3, 1},
            {2, 1, 3, 1}, {2, 3, 2, 2}, {3, 2, 2, 2},
            {1, 4, 1, 3}, {4, 1, 1, 3}, {4, 3, 10, 4},
            {3, 4, 10, 4}, {2, 6, 1, 5}, {6, 2, 1, 5},
            {3, 7, 1, 6}, {7, 3, 1, 6},
        };
        int adjIdx[8] = {};
        int adjCount[8] = {};
        int pos = 0;
        for (int n = 0; n < 8; ++n) {
            adjIdx[n] = pos;
            for (const Edge& e : edges) {
                if (e.from != n) continue;
                F.adj[pos] = nodeAddr(0, e.to);
                F.adjDist[pos] = (uint8_t)e.dist;
                F.adjLinks[pos] = (uint16_t)e.link;
                ++pos;
                ++adjCount[n];
            }
        }
        for (int n = 0; n < 8; ++n) {
            unsigned char* node = F.pathNodes + n * 0x28;
            wr<int16_t>(node, 0x16, 0x7FFE);
            wr<int16_t>(node, 0x18, (int16_t)adjIdx[n]);
            wr<uint32_t>(node, 0x1A, nodeAddr(0, n));
            node[0x1F] = 1; // group
            node[0x20] = (unsigned char)adjCount[n];
            if (n == 6) node[0x20] |= 0x80; // water
        }
        // Link: Node1 +0x04, lanes byte +0x0B (to bits0-2,
        // fro bits3-5). Link 6: lanes ke node7 = 0.
        for (int l = 0; l < 7; ++l) {
            unsigned char* link = F.pathLinks + l * 0x0E;
            wr<uint32_t>(link, 0x04, nodeAddr(0, 0));
            link[0x0B] = 0x09; // lanesTo=1, lanesFro=1
        }
        F.pathLinks[6 * 0x0E + 0x0B] = 0x08; // to=0, fro=1
    };
    auto runSearch = [&](int side, uint32_t fromNode,
                         uint32_t* targetPtr, int32_t maxNodes,
                         bool outNull, float targetDist,
                         uint8_t oneWay, uint32_t avoid,
                         uint8_t allowWater) {
        Fixture& F = g_fix[side];
        uint32_t outNodes[8];
        for (int i = 0; i < 8; ++i) outNodes[i] = 0xDEAD;
        int16_t count = 77;
        float dist = -55.0f;
        f.path[side](F.pathObj, 0, Vec3{0, 0, 0}, fromNode,
                     Vec3{10, 0, 0},
                     outNull ? nullptr : (void*)outNodes,
                     &count, maxNodes, &dist, 999999.875f,
                     targetPtr, targetDist, oneWay, avoid,
                     allowWater, 0);
        dumpPath(outNodes, count, dist);
    };
    script(c, {"FindNodeClosestToCoors", "count=0",
               "dist=100000.00000"},
           {}, "w88 path target tak ketemu", [&](int side) {
               seedGraph(side);
               g_pre.findNodeQ.set({0xFFFF});
               runSearch(side, nodeAddr(0, 0), nullptr, 8, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=0", "dist=100000.00000"}, {},
           "w88 path from tak ketemu", [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 3);
               g_pre.findNodeQ.set({0xFFFF});
               runSearch(side, 0xFFFF, &target, 8, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=0", "dist=0.00000", "hash=empty"}, {},
           "w88 path node sama", [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 2);
               runSearch(side, nodeAddr(0, 2), &target, 8, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=0", "dist=100000.00000"}, {},
           "w88 path grup beda", [&](int side) {
               seedGraph(side);
               Fixture& F = g_fix[side];
               F.pathNodes[3 * 0x28 + 0x1F] = 2;
               uint32_t target = nodeAddr(0, 3);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=4", "dist=7.00000"}, {},
           "w88 path rantai lurus", [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 3);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=2"}, {}, "w88 path truncasi maxNodes",
           [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 3);
               runSearch(side, nodeAddr(0, 0), &target, 2, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=4", "dist=7.00000"}, {},
           "w88 path outNodes null", [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 3);
               runSearch(side, nodeAddr(0, 0), &target, 8, true,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=0", "dist=-55.00000"}, {},
           "w88 path tak terjangkau dist utuh", [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 5);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=0"}, {}, "w88 path avoid node cabang",
           [&](int side) {
               seedGraph(side);
               // Target 4: langsung 0-1-4; hindari 1 -> gagal
               // lewat 3 (0-1 terblokir di 1? avoid hanya
               // node adj; 1 dihindari jadi tak terjangkau).
               uint32_t target = nodeAddr(0, 4);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         999999.875f, 0, nodeAddr(0, 1), 0);
           });
    script(c, {"count=0"}, {}, "w88 path water ditolak",
           [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 6);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         999999.875f, 0, 0xFFFF, 0);
           });
    script(c, {"count=4"}, {}, "w88 path water diizinkan",
           [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 6);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         999999.875f, 0, 0xFFFF, 1);
           });
    script(c, {"count=0"}, {}, "w88 path one-way lanes nol",
           [&](int side) {
               seedGraph(side);
               // Dari 0 ke 7: ekspansi dari target 7 ke 3
               // memakai link 6; Node1 link = node0 != adj 3
               // jadi lanes = LanesTo = 0 -> terblokir.
               uint32_t target = nodeAddr(0, 7);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         999999.875f, 1, 0xFFFF, 0);
           });
    script(c, {"count=0", "dist=-55.00000"}, {},
           "w88 path targetDist kecil gagal", [&](int side) {
               seedGraph(side);
               uint32_t target = nodeAddr(0, 3);
               runSearch(side, nodeAddr(0, 0), &target, 8, false,
                         1.0f, 0, 0xFFFF, 0);
           });
}

DT_TEST(wave88, w88_ped_hit,
        "_ZN17CAEPedAudioEntity12HandlePedHitEiP9CPhysicalhfj") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pedhit)) return;
    auto setWeapon = [&](int side, int32_t weapon) {
        Fixture& F = g_fix[side];
        F.parentPed[0x8DC] = 1; // slot senjata
        wr<int32_t>(F.parentPed, 0x730 + 32, weapon);
    };
    auto setPhysicalPed = [&](int side, bool ped) {
        Fixture& F = g_fix[side];
        F.physical[0x5A] = ped ? 3 : 1;
    };
    script(c, {"IsSoundBankLoaded(AUDIOHW,143,5)->0",
               "IsLoadingTuneActive(AUDIOENGINE)->0",
               "LoadSoundBank(AUDIOHW,143,5)"},
           {"CAESound::Initialise"},
           "w88 pedhit bank belum load", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 0);
               setPhysicalPed(side, true);
               g_pre.bankQ.set({0});
               g_pre.tuneQ.set({0});
               f.pedhit[side](F.entity, 61, F.physical, 10,
                              0.0f, 0);
           });
    script(c, {"IsLoadingTuneActive(AUDIOENGINE)->1"},
           {"LoadSoundBank", "CAESound::Initialise"},
           "w88 pedhit bank belum load tune aktif",
           [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 0);
               setPhysicalPed(side, true);
               g_pre.bankQ.set({0});
               g_pre.tuneQ.set({1});
               f.pedhit[side](F.entity, 61, F.physical, 10,
                              0.0f, 0);
           });
    script(c, {"CAESound::Initialise(ENTITY+0x10,5,58,ENTITY",
               "RequestNewSound(SOUNDMGR,ENTITY+0x10,event=-777"},
           {"ReportCollision"},
           "w88 pedhit tabel weapon event61 ped", [&](int side) {
               Fixture& F = g_fix[side];
               setPhysicalPed(side, true);
               const int weapons[] = {0, 44, 45, 2, 3, 5, 6, 7,
                                      10, 14, 19, 1, 43, 100};
               // Random untuk event61 non-14/9: satu per call
               // kecuali weapon14 (sound2=-1).
               g_pre.randomRangeQ.set(
                   {41, 41, 41, 41, 41, 41, 41, 41, 41, 41,
                    41, 41, 41});
               for (int w : weapons) {
                   setWeapon(side, w);
                   out("weapon=" + num(w));
                   f.pedhit[side](F.entity, 61, F.physical, 10,
                                  1.0f, 0);
               }
           });
    script(c, {"weapon=4", "weapon=8"}, {"CAESound::Initialise"},
           "w88 pedhit quirk weapon 4 8 diam", [&](int side) {
               Fixture& F = g_fix[side];
               setPhysicalPed(side, true);
               for (int w : {4, 8}) {
                   setWeapon(side, w);
                   out("weapon=" + num(w));
                   f.pedhit[side](F.entity, 62, F.physical, 10,
                                  0.0f, 0);
               }
           });
    script(c, {"IsSoundBankLoaded(AUDIOHW,27,3)->1",
               "GetRandomNumberInRange(7,9)->8",
               "CAESound::Initialise(ENTITY+0x10,3,8,ENTITY"},
           {}, "w88 pedhit weapon9 slot3", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 9);
               setPhysicalPed(side, true);
               g_pre.bankQ.set({1, 1});
               g_pre.randomRangeQ.set({8});
               f.pedhit[side](F.entity, 61, F.physical, 10,
                              0.0f, 0);
           });
    script(c, {"IsSoundBankLoaded(AUDIOHW,27,3)->0"},
           {"CAESound::Initialise"},
           "w88 pedhit weapon9 bank27 kosong", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 9);
               setPhysicalPed(side, true);
               g_pre.bankQ.set({1, 0});
               f.pedhit[side](F.entity, 61, F.physical, 10,
                              0.0f, 0);
           });
    script(c, {"CAESound::Initialise(ENTITY+0x10,5,82,ENTITY"},
           {}, "w88 pedhit event63 ped", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 5);
               setPhysicalPed(side, true);
               f.pedhit[side](F.entity, 63, F.physical, 10,
                              0.0f, 0);
           });
    script(c, {"event=64", "event=65", "event=66", "event=68",
               "event=70"},
           {"ReportCollision"},
           "w88 pedhit event ped lain", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 0);
               setPhysicalPed(side, true);
               g_pre.randomRangeQ.set({42, 38, 61});
               for (int ev : {64, 65, 66, 68, 70}) {
                   out("event=" + num(ev));
                   f.pedhit[side](F.entity, ev, F.physical, 12,
                                  0.0f, 0);
               }
           });
    script(c, {"GetSurfaceHardnessVolumeOffset(10)->-2.50000",
               "ReportCollision(AUDIOENGINE,PARENTPED,PHYSICAL,62,10",
               "CAESound::Initialise(ENTITY+0x10,5,58,ENTITY"},
           {}, "w88 pedhit non-ped report", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 0);
               setPhysicalPed(side, false);
               g_pre.hardnessQ.set({-250});
               f.pedhit[side](F.entity, 65, F.physical, 10,
                              0.0f, 0);
           });
    script(c, {"ReportCollision(AUDIOENGINE,PARENTPED,null,62,10"},
           {"CAESound::Initialise", "GetSurfaceHardness"},
           "w88 pedhit event68 non-ped return", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 0);
               f.pedhit[side](F.entity, 68, nullptr, 10, 0.0f,
                              0);
           });
    script(c, {"CAESound::Initialise(ENTITY+0x10,5,58,ENTITY"},
           {"ReportCollision"},
           "w88 pedhit event70 non-ped", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 0);
               setPhysicalPed(side, false);
               f.pedhit[side](F.entity, 70, F.physical, 10,
                              0.0f, 0);
           });
    script(c, {"SetIndividualEnvironment(ENTITY+0x10,4,1)",
               "event=61,client=10500.00000,relFreq=0.00000,"
               "freqVar=0.00000"},
           {}, "w88 pedhit delay", [&](int side) {
               Fixture& F = g_fix[side];
               setWeapon(side, 0);
               setPhysicalPed(side, true);
               g_pre.randomRangeQ.set({40});
               f.pedhit[side](F.entity, 61, F.physical, 10,
                              0.0f, 500);
           });
}

DT_TEST(wave88, w88_tile_render,
        "_Z12RtTileRenderP8RwCameraiiiiPFS0_S0_iiPvEPFP7RwImageS5_iiS1_ES1_") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_tile)) return;
    auto renderCB = reinterpret_cast<void*>(&rec_RenderCB);
    auto archiveCB = reinterpret_cast<void*>(&rec_ArchiveCB);
    script(c, {"state ret=null"}, {"RwCameraCreate"},
           "w88 tile dimensi invalid", [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.tile[side](F.camera, 8, 8, 16, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
               ret = f.tile[side](F.camera, 10, 8, 4, 8,
                                  renderCB, archiveCB, F.other);
               dumpTile(ret);
               ret = f.tile[side](nullptr, 8, 8, 4, 4, renderCB,
                                  archiveCB, F.other);
               dumpTile(ret);
           });
    script(c, {"RwCameraCreate()->TILECAM",
               "RwCameraDestroy(TILECAM)", "state ret=null"},
           {"RwRasterCreate"}, "w88 tile framebuffer kecil",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.frameBuf, 0x18, 4);
               void* ret = f.tile[side](F.camera, 16, 16, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"RwRasterCreate(0,0,0,2)->null",
               "RwRasterCreate(0,0,0,1)->SUBZ",
               "RwRasterDestroy(SUBZ)", "state ret=null"},
           {"RwImageCreate"}, "w88 tile subframe gagal z tetap",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.rasterQ.set({0, 1});
               void* ret = f.tile[side](F.camera, 16, 16, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"RwImageCreate(8,8,32)->null", "state ret=null"},
           {"RwFrameCreate"}, "w88 tile image gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.createQ.set({0});
               void* ret = f.tile[side](F.camera, 16, 16, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"RwImageAllocatePixels(IMAGE)->null",
               "state ret=null"},
           {"RwFrameCreate"}, "w88 tile alloc pixels gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.allocPixQ.set({0});
               void* ret = f.tile[side](F.camera, 16, 16, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"RwFrameCreate()->null", "state ret=null"},
           {"renderCB"}, "w88 tile frame gagal", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.frameQ.set({0});
               void* ret = f.tile[side](F.camera, 16, 16, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"renderCB(TILECAM,0,0,OTHER)->TILECAM",
               "renderCB(TILECAM,1,1,OTHER)->TILECAM",
               "archiveCB(IMAGE,1,1,OTHER)->IMAGE",
               "RwCameraSetViewOffset(TILECAM,",
               "state ret=CAMERA"},
           {"RwStreamOpen"}, "w88 tile callback kustom 2x2",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.tile[side](F.camera, 16, 16, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"state ret=CAMERA"}, {"RwCameraSetViewOffset"},
           "w88 tile parallel tanpa view offset",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.camera, 0x28, 2);
               void* ret = f.tile[side](F.camera, 8, 16, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"renderCB(TILECAM,1,0,OTHER)->OTHER",
               "state ret=null"},
           {}, "w88 tile render callback gagal", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.renderQ.set({1, 0});
               void* ret = f.tile[side](F.camera, 16, 8, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"archiveCB(IMAGE,0,0,OTHER)->null",
               "state ret=null"},
           {}, "w88 tile archive callback gagal", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.archiveQ.set({0});
               void* ret = f.tile[side](F.camera, 16, 8, 8, 8,
                                        renderCB, archiveCB,
                                        F.other);
               dumpTile(ret);
           });
    script(c, {"RwStreamOpen(2,2,\"tile.raw\")->STREAM",
               "RwStreamWrite(STREAM,32,59a66a95",
               "EngineMalloc(384)->MALLOC",
               "RwStreamWrite(STREAM,384,",
               "EngineFree(MALLOC)", "state ret=CAMERA"},
           {"archiveCB("}, "w88 tile archive bawaan",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* ret = f.tile[side](
                   F.camera, 16, 8, 8, 8, renderCB,
                   reinterpret_cast<void*>(f.tileArchive[side]),
                   (void*)"tile.raw");
               dumpTile(ret);
           });
}

DT_TEST(wave88, w88_explosion, "_ZN10CExplosion6UpdateEv") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_expl)) return;
    // Fase seed memakai AddExplosion/Initialise asli
    // tak-diklaim; log + queue seed dibuang sebelum Update.
    auto beginUpdate = [&](int side) {
        (void)side;
        g_out.clear();
        g_pre = Preset{};
    };
    auto probe = [&](int side) {
        for (int i = 0; i < 3; ++i) {
            Vec3* pos = f.probePos[side]((uint8_t)i);
            out("probe" + num(i) + " type=" +
                num(f.probeType[side]((uint8_t)i)) + " pos=" +
                vnum3(*pos) + " counter=" +
                unum(f.probeCounter[side]((uint8_t)i)));
        }
    };
    auto seed = [&](int side, void* exploding, void* owner,
                    int32_t type, Vec3 pos, uint32_t time,
                    float shake, uint8_t damage) {
        f.explInit[side]();
        uint8_t ret = f.addExpl[side](exploding, owner, type, pos,
                                      time, 0, shake, damage);
        out("seedRet=" + unum(ret));
        beginUpdate(side);
    };
    script(c, {"probe0 type=0"}, {"AddLight", "TriggerExplosion"},
           "w88 explosion tak aktif", [&](int side) {
               f.explInit[side]();
               beginUpdate(side);
               f.expl[side]();
               probe(side);
           });
    script(c, {"probe0 type=2"}, {"TriggerExplosion", "AddLight"},
           "w88 explosion aktivasi masa depan", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0});
               g_pre.groundQ.set({0, 0, 0});
               seed(side, nullptr, nullptr, 2,
                    Vec3{10, 20, 30}, 5000, -1.0f, 1);
               F.timerMs = 12000; // aktivasi 15000 belum jatuh
               f.expl[side]();
               probe(side);
           });
    script(c, {"CWorld::TriggerExplosion((10.00000,20.00000,"
               "30.00000),10.00000,300.00000,null,null,1,1.00000)"},
           {"AddLight"}, "w88 explosion aktivasi jatuh tempo",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0});
               g_pre.groundQ.set({0, 0, 0});
               seed(side, nullptr, nullptr, 2,
                    Vec3{10, 20, 30}, 5000, -1.0f, 1);
               F.timerMs = 16000;
               f.expl[side]();
               probe(side);
           });
    script(c, {"probe0 type=0"}, {"TriggerExplosion"},
           "w88 explosion aktivasi force nol", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0});
               g_pre.groundQ.set({0, 0, 0});
               seed(side, nullptr, nullptr, 0,
                    Vec3{1, 2, 3}, 1000, -1.0f, 0);
               F.timerMs = 12000;
               f.expl[side]();
               probe(side);
           });
    script(c, {"CPointLights::AddLight(0,(10.00000,20.00000,"
               "30.00000),(0.00000,0.00000,0.00000),20.00000"},
           {"SetPedsOnFire"}, "w88 explosion grenade light",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0});
               g_pre.groundQ.set({0, 0, 0});
               seed(side, nullptr, nullptr, 0,
                    Vec3{10, 20, 30}, 0, -1.0f, 1);
               F.frameCounter = 1;
               F.timerMs = 10100;
               f.expl[side]();
               F.frameCounter = 2; // frame genap: tanpa light
               f.expl[side]();
               probe(side);
           });
    script(c, {"rand()->100", "probe1 type=2"},
           {}, "w88 explosion heli rekursi", [&](int side) {
               Fixture& F = g_fix[side];
               // Seed heli: fuel rand + fire-table rand.
               g_pre.randQ.set({1, 100, 200, 300, 400, 500,
                                1, 600, 700, 800, 900, 1000,
                                0, 0});
               g_pre.fxQ.set({0});
               seed(side, F.explodingEnt, nullptr, 7,
                    Vec3{10, 20, 30}, 0, -1.0f, 1);
               // Update: roll heli kecil -> AddExplosion
               // rekursif (rand fuel + fire di dalamnya).
               g_pre.randQ.set({100, 1, 110, 210, 310, 410, 510,
                                0, 0, 0, 0, 0, 0, 0, 0, 0});
               g_pre.groundQ.set({0, 0, 0});
               g_pre.fxQ.set({0});
               F.frameCounter = 1;
               F.timerMs = 10100;
               f.expl[side]();
               probe(side);
           });
    script(c, {"CCreepingFire::TryToStartFireAtCoors(",
               "CPointLights::AddLight(0,",
               "FxManager_c::CreateFxSystem(FXMAN,"
               "\"explosion_fuel_car\"",
               "FxSystem_c::PlayAndKill(FXSYS)"},
           {}, "w88 explosion car fire fuel fx", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.explodingEnt, 0x20, F.rwObj);
               F.ownerEnt[0x5A] = 3;
               wr<int32_t>(F.ownerEnt, 0x720, 0);
               g_pre.findPedQ.set({1});
               g_pre.randQ.set({1, 1000, 2000, 3000, 4000,
                                5000, 1, 6000, 7000, 8000, 9000,
                                10000, 0});
               g_pre.fxQ.set({1});
               seed(side, F.explodingEnt, F.ownerEnt, 4,
                    Vec3{10, 20, 30}, 0, -1.0f, 1);
               g_pre.randQ.set({32, 100000, 200000, 300000});
               g_pre.fxQ.set({1, 1, 1});
               F.frameCounter = 1;
               F.timerMs = 10100;
               F.timeStep = 1.0f;
               f.expl[side]();
               probe(side);
           });
    script(c, {"CWorld::SetPedsOnFire(10.00000,20.00000,"
               "30.00000,6.00000,null)",
               "CWorld::SetCarsOnFire(", "CWorld::SetWorldOnFire(",
               "CWorld::ProcessVerticalLine((10.00000,20.00000,"
               "35.00000),-1000.00000"},
           {"AddLight"}, "w88 explosion molotov ground",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0});
               g_pre.groundQ.set({1, 0, 0, 0});
               g_pre.waterQ.set({0});
               g_pre.fxQ.set({0});
               seed(side, nullptr, nullptr, 1,
                    Vec3{10, 20, 30}, 0, -1.0f, 1);
               g_pre.vertLineQ.set({1});
               g_pre.groundZ = 25.0f;
               F.timerMs = 10100;
               f.expl[side]();
               // Update kedua: active counter 2, tanpa
               // vertical line lagi.
               f.expl[side]();
               probe(side);
           });
    script(c, {"probe0 type=0"}, {"AddLight"},
           "w88 explosion kedaluwarsa", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randQ.set({0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0});
               g_pre.groundQ.set({0, 0, 0});
               seed(side, nullptr, nullptr, 0,
                    Vec3{10, 20, 30}, 0, -1.0f, 1);
               F.frameCounter = 0; // tanpa light
               F.timerMs = 20000;  // lewat TimeExpires
               f.expl[side]();
               F.frameCounter = 1;
               f.expl[side](); // sudah nonaktif: diam
               probe(side);
           });
}

DT_TEST(wave88, w88_rain_streaks,
        "_ZN8CWeather17RenderRainStreaksEv") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_rain)) return;
    auto seedRain = [&](int side, float rain, int32_t strength) {
        Fixture& F = g_fix[side];
        // Posisi kamera inline (mat null).
        wr<void*>(F.camera, 0x18, nullptr);
        wr<float>(F.camera, 0x08, 0.0f);
        wr<float>(F.camera, 0x0C, 0.0f);
        wr<float>(F.camera, 0x10, 10.0f);
        F.rainF = rain;
        F.rainStrength = strength;
    };
    auto randPattern = [&](int n, int base) {
        std::vector<long long> v;
        for (int i = 0; i < n; ++i)
            v.push_back((base + i * 12345) & 0x3FFFFFFF);
        g_pre.randQ.set(v);
    };
    script(c, {"state strength=5"}, {"CCullZones::CamNoRain"},
           "w88 rain codePause", [&](int side) {
               Fixture& F = g_fix[side];
               seedRain(side, 1.0f, 5);
               F.codePause = 1;
               f.rain[side]();
               dumpRain();
           });
    script(c, {"state strength=1"}, {"RwIm3DTransform"},
           "w88 rain strength naik gate cull", [&](int side) {
               seedRain(side, 0.5f, 0);
               g_pre.camNoRainQ.set({1});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"state strength=4"}, {"RwIm3DTransform"},
           "w88 rain strength turun underwater", [&](int side) {
               Fixture& F = g_fix[side];
               seedRain(side, 0.0f, 5);
               F.underWater = 1.0f;
               g_pre.camNoRainQ.set({0});
               g_pre.playerNoRainQ.set({0});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"state strength=0"}, {"CCullZones::CamNoRain"},
           "w88 rain strength clamp nol", [&](int side) {
               seedRain(side, 0.0f, 0);
               f.rain[side]();
               dumpRain();
           });
    script(c, {"state strength=3"}, {"RwIm3DTransform"},
           "w88 rain gate area kamera tinggi", [&](int side) {
               Fixture& F = g_fix[side];
               seedRain(side, 1.0f, 2);
               F.currArea = 1;
               g_pre.camNoRainQ.set({0});
               g_pre.playerNoRainQ.set({0});
               f.rain[side]();
               wr<float>(F.camera, 0x10, 1000.0f);
               F.currArea = 0;
               g_pre.camNoRainQ.set({0});
               g_pre.playerNoRainQ.set({0});
               f.rain[side]();
               dumpRain();
           });
    script(c, {"RwRenderStateSet(8,imm0)",
               "RwIm3DTransform(VERTICES,256,null,8)->VERTICES",
               "RwIm3DRenderIndexedPrimitive(1,INDEXLIST,256)",
               "RwIm3DEnd()", "RwRenderStateSet(12,imm0)",
               "state strength=64"},
           {}, "w88 rain render penuh step1", [&](int side) {
               seedRain(side, 1.0f, 63);
               randPattern(3000, 1000);
               f.rain[side]();
               dumpRain();
           });
    script(c, {"RwIm3DTransform(VERTICES,128,null,8)->VERTICES",
               "state strength=64"},
           {}, "w88 rain render step2 evolusi statik",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedRain(side, 1.0f, 64);
               wr<int32_t>(F.mobileSettings, 0x10, 0);
               randPattern(3000, 777000);
               f.rain[side]();
               dumpRain();
           });
    script(c, {"RwIm3DTransform(VERTICES,256,null,8)->null"},
           {"RwIm3DRenderIndexedPrimitive", "RwIm3DEnd"},
           "w88 rain im3d transform gagal", [&](int side) {
               seedRain(side, 1.0f, 64);
               randPattern(3000, 424242);
               g_pre.im3dQ.set({0});
               f.rain[side]();
               dumpRain();
           });
}

DT_TEST(wave88, w88_gun_sounds,
        "_ZN20CAEWeaponAudioEntity13PlayGunSoundsEP9CPhysicalsssssifff") {
    using namespace wave88;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_gun)) return;
    auto call = [&](int side, int16_t a, int16_t b, int16_t cc,
                    int16_t d, int16_t e, int32_t event,
                    float volOff, float freq, float freq2) {
        Fixture& F = g_fix[side];
        f.gun[side](F.weaponEntity, F.physical, a, b, cc, d, e,
                    event, volOff, freq, freq2);
    };
    script(c, {"IsSoundBankLoaded(AUDIOHW,143,5)->0",
               "LoadSoundBank(AUDIOHW,143,5)", "lastFire=0"},
           {"CAESound::Initialise"}, "w88 gun bank gagal",
           [&](int side) {
               g_pre.bankQ.set({0});
               g_pre.tuneQ.set({0});
               call(side, 1, 2, 3, 4, 5, 100, 0.0f, 1.0f, 1.0f);
               dumpGun();
           });
    script(c, {"lastFire=9990"}, {"CAESound::Initialise"},
           "w88 gun throttle 25ms", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.weaponEntity, 0xAC, 9990);
               call(side, 1, 2, 3, 4, 5, 100, 0.0f, 1.0f, 1.0f);
               dumpGun();
           });
    script(c, {"planeIdx=1", "planeIdx=2"},
           {"GetPositionRelativeToCamera"},
           "w88 gun plane cycle 149", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.randFloatQ.set({100, 100, 100, 100});
               for (int i = 0; i < 4; ++i) {
                   F.timerMs = 10000 + (uint32_t)i * 100;
                   call(side, 15, 16, 11, 12, 13, 149, 0.0f,
                        1.0f, 1.0f);
                   dumpGun();
               }
           });
    script(c, {"CAESound::Initialise(WEAPONENT+0x10,5,15,"
               "WEAPONENT", "event=6"},
           {"GetPositionRelativeToCamera"}, "w88 gun event152",
           [&](int side) {
               g_pre.randFloatQ.set({-100});
               call(side, 15, -1, 11, -1, 13, 152, 0.0f, 1.0f,
                    1.0f);
               dumpGun();
           });
    script(c, {"GetPositionRelativeToCamera(STACK,PHYSICAL)",
               "GetDistanceAttenuation(4.00000)->-6.00000",
               "ResolveProbability(0.50000)->0"},
           {}, "w88 gun echo dekat soundE", [&](int side) {
               g_pre.relative = Vec3{3.0f, 4.0f, 0.0f};
               g_pre.attenQ.set({-600, -800});
               g_pre.randFloatQ.set({100});
               g_pre.probQ.set({0});
               call(side, 1, 2, 3, 4, 5, 100, 0.0f, 1.0f, 1.0f);
               dumpGun();
           });
    script(c, {"GetDistanceAttenuation(8.00000)->-6.00000",
               "ResolveProbability(0.50000)->1"},
           {}, "w88 gun echo tengah soundE", [&](int side) {
               g_pre.relative = Vec3{8.0f, 0.0f, 0.0f};
               g_pre.attenQ.set({-600, -800});
               g_pre.randFloatQ.set({0});
               g_pre.probQ.set({1});
               call(side, 1, 2, 3, 4, 5, 150, 0.0f, 1.0f, 1.0f);
               dumpGun();
           });
    script(c, {"GetPositionRelativeToCamera(STACK,PHYSICAL)"},
           {"GetDistanceAttenuation"},
           "w88 gun echo jauh tanpa soundE", [&](int side) {
               g_pre.relative = Vec3{100.0f, 0.0f, 0.0f};
               g_pre.randFloatQ.set({50});
               call(side, 1, -1, 3, -1, -1, 100, -7.0f, 1.0f,
                    1.0f);
               dumpGun();
           });
    script(c, {"lastFire=10000"}, {"CAESound::Initialise"},
           "w88 gun semua sound -1", [&](int side) {
               g_pre.relative = Vec3{100.0f, 0.0f, 0.0f};
               g_pre.randFloatQ.set({0});
               call(side, -1, -1, -1, -1, -1, 100, 0.0f, 1.0f,
                    1.0f);
               dumpGun();
           });
}
