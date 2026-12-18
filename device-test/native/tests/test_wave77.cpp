// Differential A/B wave 77: upgrade parsial gelombang 47 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 3484 byte: CAEWeaponAudioEntity::
// PlayGoggleSound, CWeather::AddSandStormParticles,
// CRegisteredMotionBlurStreak::Render,
// NvCreateTextureFromHHDDSImage,
// CReferences::PruneAllReferencesInWorld,
// LoadTextureFromDDSData,
// CAECutsceneTrackManager::Service,
// CLines::RenderLineWithClipping).
// HEAD cbb7141 (wave76), verified 12.636/18.265.
//
// Asal parsial: worldaudio/08-audio-speech-collision-
// weapon.md PlayGoggleSound tier B, worldaudio/04-world-
// shadows-weather.md AddSandStormParticles (gate rand +
// AddParticle), worldaudio/03-world-postfx-sprite.md
// CRegisteredMotionBlurStreak::Render P (StreakVertices
// observable, RwIm3DTransform pipeline palsu), library2/
// 04-nv-libs.md NvCreateTextureFromHHDDSImage +
// LoadTextureFromDDSData Parsial (upload GL tak teramati),
// worldaudio/05-world-markers-fx.md RenderLineWithClipping
// F1; PruneAllReferencesInWorld dan CutsceneTrackManager::
// Service belum terklasifikasi proposal (pool ped/vehicle/
// object + pEmptyList hidup, hardware track hidup). Semua
// alasan itu gugur dengan perekam GOT pola wave37-76: 29
// sink wajib diganti perekam preset/queue lewat slot GOT
// di kedua DSO (kandidat nama mangled ledger + awalan
// "rev_" untuk sisi rev; rand/gl* nama libc/GL yang sama
// di kedua DSO; FxPrtMult_c ctor diterima C1 atau C2;
// semua slot yang ditemukan dipatch) dan 18 global data
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi (AEAudioHardware/AudioEngine/AESoundManager,
// m_pAudioEventVolumes pointer, MobileSettings::settings,
// TheCamera, g_fx, CWeather::WindDir, StreakVertices,
// StreakIndexList, NVLogError pointer-fungsi, 3 pool
// CPools + CReferences::pEmptyList pointer,
// CTimer::m_CodePause/m_UserPause, TempVertexBuffer).
// Setup per case hanya mematch sink/global mask case itu,
// jadi slot yang hilang hanya menggagalkan case terkait.
// Klaim tetap hanya simbol yang dipanggil literal pada
// cabang pembentuk badannya. Panggilan internal
// NvCreateTexture->LoadTextureFromDDSData dan Service->
// StartTrackPlayback/CheckForPause TIDAK dipatch: badan
// masing-masing sisi jalan (orig PLT/internal, rev satu
// TU) dan teramati lewat perekam gl*/hardware + state
// fabrikasi, jadi urutan ikut terbukti tanpa mengklaim
// ketiganya dari case pemanggil (LoadTextureFromDDSData
// diklaim case-nya sendiri, _ZL lewat infra alias
// wave24). PruneAllReferencesInWorld tanpa sink: oracle
// murni state pool/node/owner fabrikasi persis dua sisi.
// Tidak ada bank suara/kamera/particle/GL/pool/track
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (ScratchSound entity+0x10, CAESound
// bankSlot+0x00/sound+0x02/audioEvent+0x18/environment
// +0x62, settings+0x10, kamera mat+0x18/pos+0x08/
// +0x980/+0x984, g_fx+0x38, streak colour+0x08/
// aPosition1+0x0C/aPosition2+0x30/bUpdated+0x54, vertex
// stride 0x24 pos+0x00/normal+0x0C/colour+0x18/u+0x1C/
// v+0x20, NVHHDDSImage width+0x00..alpha+0x24/data
// +0x30/size+0x330, pool storage+0x00/flags+0x08/size
// +0x10 stride ped 0x9C8/vehicle 0xC68/object 0x220,
// entity pReferences+0x38, node pNext+0x00/
// ppReferenceAddress+0x08, cutscene start+0x00/manual
// +0x01/handle+0x04/status+0x08/requested+0x0C/active
// +0x20 settings TrackID+0x00/PlayingTrackID+0x04/
// PlayTime+0x08/TrackLengthMs+0x0C/TrackFlags+0x10).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CAESound::Initialise menulis pola bankSlot/sound/
// audioEvent ke scratch (membuktikan offset tulis
// environment 0x1001 sesudahnya oleh badan),
// FxPrtMult_c ctor menulis 7 float argumennya ke mult,
// glGenTextures menulis id preset, perekam lain hanya
// mencatat/mengembalikan preset queue (bank/tune/prob/
// rand/glGetError/transform, termasuk byte tinggi
// 0x100 untuk membuktikan mask &0xFF badan). Perilaku di
// seberang sink (suara/particle/GL/track sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua
// sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-76 tetap
// (CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/Close,
// RQ draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal Clump/Ped/
// Models, CustomBuilding, RwRenderState, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx -- streak di
// sini kandidat eksplisit header wave76, bukan keluarga
// CSpecialFX -- TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, Grass, CarPlate, CFileLoader,
// CAEAudioHardware sebagai klaim, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Events/Main/Entity/Renderer/
// World, HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init, gate/
// skeleton kecil yang sudah ditolak wave61-76 di header
// file-file itu). Pembanding termurah dinilai ulang dari
// ledger sesudah wave76: cluster ini 8/3484
// (416+416+432+432+436+448+452+452) adalah 8 simbol
// jujur terkecil berikutnya; yang setara/lebih kecil di
// antara anggotanya ditolak satu-satu: OAL 408/416,
// MP3Bank/CStreaming/jpeg/Rs 412, CCollision/CPhysical/
// CVehicleModelInfo/CShadowCamera 416, wrapped_gl/
// CAEPedSpeech/CMirrors 420, EmuShader/matfx/CCollision/
// CCarCtrl/CWorld/InteriorGroup/CObject/CClouds/CWeapon
// 424, global-dtor/OpenGLLights/NVEvent/CRope/C3dMarkers/
// ClumpLoad 428, CCarCtrl/CEventHandler 432, OAL/
// CIplStore/CFileLoader 436, PlantMgr/CCarCtrl 440,
// TextureDatabase/OAL/CEventHandler/DoFade/CRenderer/
// jpeg 444, global-dtor/Main/InteriorOffice 448,
// barstate/OAL/CEntity 452 dan CPad::UpdatePads 452
// (badan internal Update/CapturePad/UpdateMouse besar +
// statik bLastLock tanpa GOT, tidak jujur semurah
// ukurannya). SurfaceInfos_c::LoadAdhesiveLimits 452
// setara ukuran dengan dua anggota 452 terpilih, kalah
// seri, jadi kandidat berikutnya. Berikutnya sesudah
// cluster ini: SurfaceInfos_c::LoadAdhesiveLimits 452,
// FreeListCreate 464, CAESmoothFadeThread::Service 464
// (sesudah yang ditolak 456-460: EmuRenderTarget/
// CStreaming/CEntity, MP3Bank/PedModelInfo).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.634 baris / 1.610 nama unik
// (hitung ulang worker; selisih 1 dari angka tugas),
// klaim qualified hanya menutup baris alamatnya; sesudah
// file ini 1.626 baris / 1.602 nama), dipanggil literal
// di body case-nya pada cabang pembentuk badannya:
//   w77_goggle_sound   CAEWeaponAudioEntity::
//                      PlayGoggleSound 0x498BF0
//   w77_sand_storm     CWeather::AddSandStormParticles
//                      0x6F2668
//   w77_streak_render  CRegisteredMotionBlurStreak::
//                      Render 0x6E6790
//   w77_nv_texture     NvCreateTextureFromHHDDSImage
//                      0x32BF68
//   w77_prune_refs     CReferences::
//                      PruneAllReferencesInWorld 0x4F404C
//   w77_dds_data       LoadTextureFromDDSData 0x32BD6C
//   w77_cutscene_svc   CAECutsceneTrackManager::Service
//                      0x46FD30
//   w77_line_clip      CLines::RenderLineWithClipping
//                      0x6D2A84
//
// Cakupan cabang:
// - PlayGoggleSound: volume = eventVolumes[event]-9
//   persis, bank belum load + tune tak aktif -> LoadBank
//   tanpa request, bank byte 0x100 dianggap belum load +
//   tune 0x100 dianggap aktif -> tanpa Load/request,
//   prob byte 0 -> kiri 1.0/kanan 1.18921, prob 1 dan
//   prob 0x100 (mask) -> terbalik, dua Initialise posisi
//   (-1,0,0)/(1,0,0) slot 5 sound persis rollOff 1
//   doppler 1 environment awal 0 lalu badan menimpa
//   scratch environment 0x1001, RequestNewSound per
//   request, audioEvent pola perekam utuh.
// - AddSandStormParticles: mult ctor 7 float persis
//   sebelum gate, settings 0 + rand genap berhenti 1
//   rand, settings nonzero melewati rand pertama lalu
//   rand%3!=0 berhenti, sukses settings 0 dan nonzero
//   (mat kamera dan pos inline), posisi kamera+arah
//   *10+rand01*40-20 / z rand01*7-2 persis, vel WindDir
//   *25, AddParticle(g_fx+0x38,pos,vel,0,mult,-1,1.2,
//   0.6,0).
// - Streak Render: tak ada segmen, segmen 0 saja, 1 saja,
//   keduanya, bUpdated byte 2 nonzero, alpha colour
//   255/0/ganjil truncasi fade 170/85, rgb verbatim,
//   vertex pos urutan a1[i]/a2[i]/a1[i+1]/a2[i+1],
//   normal/uv stale utuh, LittleTest per segmen,
//   transform null melewati primitive+End, primitive
//   type 3 indeks fabrikasi 12 flags 1.
// - NvCreateTexture: glGetError buang dulu, out-param
//   width/height/alpha/cubemap truncasi nonzero->1 dan
//   null dilewati, GenTextures id return, bind 2D/cube,
//   urutan face cube NEG_X..NEG_Z stride numMipmaps+1,
//   error kedua -> NVLogError pesan persis, tanpa error
//   tanpa log.
// - PruneAllReferences: ukuran pool 0 semua, flag free
//   bit7 dilewati, pReferences null dilewati, node keep/
//   prune campur urutan indeks terbalik ped->vehicle->
//   object, node prune ppReferenceAddress null + rantai
//   pEmptyList urutan persis, owner slot tak disentuh.
// - LoadTextureFromDDSData: image null, non-POT/genMips
//   0 satu level, POT+genMips level numMipmaps,
//   numMipmaps<1 hanya parameter filter non-mip,
//   compressed vs uncompressed argumen persis, dimensi
//   mip (dim>>1)+1 dan 1 tetap 1, paramTarget 2D->cube
//   vs face apa adanya, filter mip 9985 vs 9729.
// - Cutscene Service: header Active PlayTime/Length/
//   PlayingID selalu, status 0 PlayTrack requested ->
//   1, 1 playTime -2 -> 2 selain tetap, 2 start flag ->
//   StartTrackPlayback internal (DisableBassEq/flags 39/
//   volume -3/Start) -> 3 flag dibersihkan, 2 tanpa flag
//   tetap, 3 CheckForPause internal faktor pause/manual/
//   jalan + playTime -6 -> 8, 4/6 StopTrack -> 7, 5
//   StopSound(handle,0) -> 6, 7 playTime -7/-2 StopTrack
//   tetap 7 / -6 -> 8 / lain tetap, status 8/99 diam.
// - RenderLineWithClipping: segmen dari jarak cap 7,
//   jarak pendek 1 segmen, NaN -> 7 segmen, vertex
//   TempVertexBuffer pasangan t0/t1 interpolasi posisi
//   + warna byte-terbalik persis, normal/uv stale,
//   LittleTest + transform null tanpa primitive/End,
//   primitive type 1 indeks LIndices asli 0.. count
//   segmen*2 flags 0.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-29 sink wajib + 18 global di
// kedua DSO dan nama slot rev-nya belum terverifikasi
// tanpa run. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py. Case yang
// lulus menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <limits>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave77 {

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
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.4f", (double)v);
    return buf;
}
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08x", v);
    return buf;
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
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)h);
    return buf;
}

struct Fixture {
    alignas(16) unsigned char weaponEntity[0xA0];
    alignas(16) unsigned char audioHardware[0x40];
    alignas(16) unsigned char audioEngine[0x40];
    alignas(16) unsigned char soundManager[0x40];
    void* eventVolumesPtr = nullptr;
    int8_t eventVolumes[256];
    alignas(16) unsigned char mobileSettings[0x40];
    alignas(16) unsigned char camera[0x9A0];
    alignas(16) unsigned char cameraMat[0x60];
    alignas(16) unsigned char fx[0x60];
    alignas(16) unsigned char fxSystem[0x40];
    float windDir[3];
    alignas(16) unsigned char streak[0x58];
    alignas(16) unsigned char streakVertices[4 * 0x24];
    uint16_t streakIndices[12];
    alignas(16) unsigned char image[0x7B0];
    alignas(16) unsigned char imgData[96 * 16];
    void* nvLogPtr = nullptr;
    int32_t outW = 0;
    int32_t outH = 0;
    uint8_t outAlpha = 0;
    uint8_t outCube = 0;
    void* pedPoolPtr = nullptr;
    void* vehPoolPtr = nullptr;
    void* objPoolPtr = nullptr;
    alignas(16) unsigned char pedPool[0x20];
    alignas(16) unsigned char vehPool[0x20];
    alignas(16) unsigned char objPool[0x20];
    alignas(16) unsigned char pedStorage[3 * 0x9C8];
    alignas(16) unsigned char vehStorage[3 * 0xC68];
    alignas(16) unsigned char objStorage[3 * 0x220];
    unsigned char pedFlags[8];
    unsigned char vehFlags[8];
    unsigned char objFlags[8];
    alignas(16) unsigned char nodes[24 * 0x10];
    void* owners[24];
    void* emptyListPtr = nullptr;
    alignas(16) unsigned char cutscene[0x34];
    uint8_t codePause = 0;
    uint8_t userPause = 0;
    alignas(16) unsigned char tempVertices[14 * 0x24];
    alignas(16) unsigned char other[0x40];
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
        {F.weaponEntity, sizeof F.weaponEntity, "WEAPONENT"},
        {F.audioHardware, sizeof F.audioHardware, "AEHW"},
        {F.audioEngine, sizeof F.audioEngine, "AUDIOENGINE"},
        {F.soundManager, sizeof F.soundManager, "SOUNDMGR"},
        {reinterpret_cast<const unsigned char*>(F.eventVolumes),
         sizeof F.eventVolumes, "EVENTVOL"},
        {F.mobileSettings, sizeof F.mobileSettings, "MOBSET"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.cameraMat, sizeof F.cameraMat, "CAMMAT"},
        {F.fx, sizeof F.fx, "GFX"},
        {F.fxSystem, sizeof F.fxSystem, "FXSYS"},
        {reinterpret_cast<const unsigned char*>(F.windDir),
         sizeof F.windDir, "WINDDIR"},
        {F.streak, sizeof F.streak, "STREAK"},
        {F.streakVertices, sizeof F.streakVertices, "STREAKVTX"},
        {reinterpret_cast<const unsigned char*>(F.streakIndices),
         sizeof F.streakIndices, "STREAKIDX"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.imgData, sizeof F.imgData, "IMGDATA"},
        {F.pedPool, sizeof F.pedPool, "PEDPOOL"},
        {F.vehPool, sizeof F.vehPool, "VEHPOOL"},
        {F.objPool, sizeof F.objPool, "OBJPOOL"},
        {F.pedStorage, sizeof F.pedStorage, "PEDSTORE"},
        {F.vehStorage, sizeof F.vehStorage, "VEHSTORE"},
        {F.objStorage, sizeof F.objStorage, "OBJSTORE"},
        {F.nodes, sizeof F.nodes, "NODE"},
        {reinterpret_cast<const unsigned char*>(F.owners),
         sizeof F.owners, "OWNER"},
        {F.cutscene, sizeof F.cutscene, "CUTSCENE"},
        {F.tempVertices, sizeof F.tempVertices, "TEMPVTX"},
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
    Queue bankLoaded;
    Queue tuneActive;
    Queue prob;
    Queue randVals;
    Queue glError;
    Queue texId;
    Queue transformPick; // 0=null, 1=ptr argumen
    int64_t trackLength = 123456;
    int32_t playingId = 77;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}
std::string strArg(const char* s) {
    if (!s) return "null";
    return std::string("\"") + s + "\"";
}

// ---------------------------------------------------------- perekam
int32_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankLoaded, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) + "," +
        unum(bank) + "," + num(slot) + ")");
}
int32_t rec_TuneActive(void* self) {
    std::string mark;
    long long v = qnext(g_pre.tuneActive, 0, mark);
    out("CAudioEngine::IsLoadingTuneActive(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (int32_t)v;
}
int32_t rec_ResolveProb(float p) {
    std::string mark;
    long long v = qnext(g_pre.prob, 0, mark);
    out("CAEAudioUtility::ResolveProbability(" + fnum(p) + ")->" +
        num(v) + mark);
    return (int32_t)v;
}
void rec_SoundInit(void* scratch, int16_t slot, int16_t sound,
                   void* entity, float px, float py, float pz,
                   float volume, float rollOff, float frequency,
                   float doppler, uint8_t frameDelay,
                   uint16_t environment, float variance,
                   int16_t playTime) {
    out("CAESound::Initialise(" + tagPtr(scratch) + "," +
        num(slot) + "," + num(sound) + "," + tagPtr(entity) +
        ",pos=(" + fnum(px) + "," + fnum(py) + "," + fnum(pz) +
        "),vol=" + fnum(volume) + ",roll=" + fnum(rollOff) +
        ",freq=" + fnum(frequency) + ",dop=" + fnum(doppler) +
        ",delay=" + unum(frameDelay) + ",env=" +
        unum(environment) + ",var=" + fnum(variance) +
        ",play=" + num(playTime) + ")");
    wr<int16_t>(scratch, 0x00, slot);
    wr<int16_t>(scratch, 0x02, sound);
    wr<int32_t>(scratch, 0x18, 0x5A5A);
    wr<uint16_t>(scratch, 0x62, environment);
}
void* rec_RequestSound(void* self, void* scratch) {
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) + "," +
        tagPtr(scratch) + ",slot=" +
        num(rd<int16_t>(scratch, 0x00)) + ",sound=" +
        num(rd<int16_t>(scratch, 0x02)) + ",event=" +
        num(rd<int32_t>(scratch, 0x18)) + ",env=" +
        unum(rd<uint16_t>(scratch, 0x62)) + ")->null");
    return nullptr;
}
int32_t rec_Rand() {
    std::string mark;
    long long v = qnext(g_pre.randVals, 0, mark);
    out("rand()->" + num(v) + mark);
    return (int32_t)v;
}
void rec_MultCtor(void* self, float a, float b, float cc, float d,
                  float e, float f, float g) {
    const float vals[7] = {a, b, cc, d, e, f, g};
    std::string s = "FxPrtMult_c::FxPrtMult_c(";
    for (int i = 0; i < 7; ++i) {
        if (i) s += ",";
        s += fnum(vals[i]);
        wr<float>(self, (size_t)i * 4, vals[i]);
    }
    out(s + ")");
}
void rec_AddParticle(void* self, const float* pos,
                     const float* vel, float a, const void* mult,
                     float b, float cc, float d, uint8_t e) {
    std::string m = "[";
    for (int i = 0; i < 7; ++i) {
        if (i) m += ",";
        m += fnum(rd<float>(mult, (size_t)i * 4));
    }
    m += "]";
    out("FxSystem_c::AddParticle(" + tagPtr(self) + ",pos=(" +
        fnum(pos[0]) + "," + fnum(pos[1]) + "," + fnum(pos[2]) +
        "),vel=(" + fnum(vel[0]) + "," + fnum(vel[1]) + "," +
        fnum(vel[2]) + ")," + fnum(a) + ",mult=" + m + "," +
        fnum(b) + "," + fnum(cc) + "," + fnum(d) + "," +
        unum(e) + ")");
}
void rec_LittleTest() { out("LittleTest()"); }
void* rec_Transform(void* vertices, uint32_t count, void* matrix,
                    uint32_t flags) {
    std::string mark;
    long long pick = qnext(g_pre.transformPick, 1, mark);
    void* ret = pick ? vertices : nullptr;
    out("RwIm3DTransform(" + tagPtr(vertices) + "," + unum(count) +
        "," + tagPtr(matrix) + "," + unum(flags) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_RenderIndexed(int32_t type, const uint16_t* indices,
                          int32_t count) {
    std::string idx = "[";
    int32_t shown = count < 0 ? 0 : (count > 16 ? 16 : count);
    for (int32_t i = 0; i < shown; ++i) {
        if (i) idx += ",";
        idx += unum(indices[i]);
    }
    idx += "]";
    out("RwIm3DRenderIndexedPrimitive(" + num(type) + "," +
        tagPtr(indices) + "=" + idx + "," + num(count) + ")->1");
    return 1;
}
int32_t rec_Im3DEnd() {
    out("RwIm3DEnd()->1");
    return 1;
}
uint32_t rec_GlGetError() {
    std::string mark;
    long long v = qnext(g_pre.glError, 0, mark);
    out("glGetError()->" + num(v) + mark);
    return (uint32_t)v;
}
void rec_GlGenTextures(int32_t n, uint32_t* textures) {
    std::string mark;
    long long v = qnext(g_pre.texId, 4242, mark);
    if (textures && n > 0) textures[0] = (uint32_t)v;
    out("glGenTextures(" + num(n) + ")->" + num(v) + mark);
}
void rec_GlBindTexture(uint32_t target, uint32_t texture) {
    out("glBindTexture(" + unum(target) + "," + unum(texture) +
        ")");
}
void rec_GlCompressed(uint32_t target, int32_t level,
                      int32_t format, int32_t w, int32_t h,
                      int32_t border, int32_t size,
                      const void* data) {
    out("glCompressedTexImage2D(" + unum(target) + "," +
        num(level) + "," + num(format) + "," + num(w) + "," +
        num(h) + "," + num(border) + "," + num(size) + "," +
        tagPtr(data) + ")");
}
void rec_GlTexImage(uint32_t target, int32_t level,
                    int32_t internal, int32_t w, int32_t h,
                    int32_t border, uint32_t format, uint32_t type,
                    const void* data) {
    out("glTexImage2D(" + unum(target) + "," + num(level) + "," +
        num(internal) + "," + num(w) + "," + num(h) + "," +
        num(border) + "," + unum(format) + "," + unum(type) +
        "," + tagPtr(data) + ")");
}
void rec_GlTexParam(uint32_t target, uint32_t pname, float value) {
    out("glTexParameterf(" + unum(target) + "," + unum(pname) +
        "," + fnum(value) + ")");
}
void rec_NvLogError(const char* msg, const char* extra) {
    out("NVLogError(" + strArg(msg) + "," + strArg(extra) + ")");
}
int64_t rec_TrackLength(void* self) {
    out("CAEAudioHardware::GetTrackLengthMs(" + tagPtr(self) +
        ")->" + num((long long)g_pre.trackLength));
    return g_pre.trackLength;
}
int32_t rec_PlayingId(void* self) {
    out("CAEAudioHardware::GetPlayingTrackID(" + tagPtr(self) +
        ")->" + num(g_pre.playingId));
    return g_pre.playingId;
}
void rec_PlayTrack(void* self, uint32_t track, int32_t next,
                   uint32_t start, int8_t flags, bool user,
                   bool userNext) {
    out("CAEAudioHardware::PlayTrack(" + tagPtr(self) + "," +
        unum(track) + "," + num(next) + "," + unum(start) + "," +
        num(flags) + "," + num(user ? 1 : 0) + "," +
        num(userNext ? 1 : 0) + ")");
}
void rec_StopTrack(void* self) {
    out("CAEAudioHardware::StopTrack(" + tagPtr(self) + ")");
}
void rec_StopSound(void* self, int16_t channel, uint16_t offset) {
    out("CAEAudioHardware::StopSound(" + tagPtr(self) + "," +
        num(channel) + "," + unum(offset) + ")");
}
void rec_DisableBassEq(void* self) {
    out("CAEAudioHardware::DisableBassEq(" + tagPtr(self) + ")");
}
void rec_SetChannelFlags(void* self, int16_t channel,
                         uint16_t offset, int16_t flags) {
    out("CAEAudioHardware::SetChannelFlags(" + tagPtr(self) +
        "," + num(channel) + "," + unum(offset) + "," +
        num(flags) + ")");
}
void rec_SetChannelVolume(void* self, int16_t channel,
                          uint16_t offset, float volume,
                          uint8_t a) {
    out("CAEAudioHardware::SetChannelVolume(" + tagPtr(self) +
        "," + num(channel) + "," + unum(offset) + "," +
        fnum(volume) + "," + unum(a) + ")");
}
void rec_StartPlayback(void* self) {
    out("CAEAudioHardware::StartTrackPlayback(" + tagPtr(self) +
        ")");
}
void rec_SetFreqScale(void* self, int16_t channel,
                      uint16_t offset, float factor) {
    out("CAEAudioHardware::SetChannelFrequencyScalingFactor(" +
        tagPtr(self) + "," + num(channel) + "," + unum(offset) +
        "," + fnum(factor) + ")");
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.eventVolumesPtr = F.eventVolumes;
    for (int i = 0; i < 256; ++i)
        F.eventVolumes[i] = (int8_t)(i - 100);
    wr<int32_t>(F.mobileSettings, 0x10, 0);
    wr<void*>(F.camera, 0x18, nullptr);
    wr<float>(F.camera, 0x08, 100.0f);
    wr<float>(F.camera, 0x0C, 200.0f);
    wr<float>(F.camera, 0x10, 30.0f);
    wr<float>(F.camera, 0x980, 0.5f);
    wr<float>(F.camera, 0x984, -0.25f);
    wr<float>(F.cameraMat, 0x30, 1000.0f);
    wr<float>(F.cameraMat, 0x34, 2000.0f);
    wr<float>(F.cameraMat, 0x38, 300.0f);
    wr<void*>(F.fx, 0x38, F.fxSystem);
    F.windDir[0] = 0.4f;
    F.windDir[1] = -0.2f;
    F.windDir[2] = 0.1f;
    for (int i = 0; i < 12; ++i)
        F.streakIndices[i] = (uint16_t)(100 + i);
    for (int i = 0; i < 96; ++i) {
        wr<void*>(F.image, 0x30 + (size_t)i * 8,
                  F.imgData + i * 16);
        wr<int32_t>(F.image, 0x330 + (size_t)i * 4, 1000 + i);
    }
    F.nvLogPtr = reinterpret_cast<void*>(&rec_NvLogError);
    F.outW = -11;
    F.outH = -22;
    F.outAlpha = 0xEE;
    F.outCube = 0xDD;
    auto seedPool = [](unsigned char* pool, unsigned char* storage,
                       unsigned char* flags) {
        wr<void*>(pool, 0x00, storage);
        wr<void*>(pool, 0x08, flags);
        wr<int32_t>(pool, 0x10, 0);
        for (int i = 0; i < 8; ++i) flags[i] = 0;
    };
    F.pedPoolPtr = F.pedPool;
    F.vehPoolPtr = F.vehPool;
    F.objPoolPtr = F.objPool;
    seedPool(F.pedPool, F.pedStorage, F.pedFlags);
    seedPool(F.vehPool, F.vehStorage, F.vehFlags);
    seedPool(F.objPool, F.objStorage, F.objFlags);
    for (int i = 0; i < 24; ++i) F.owners[i] = nullptr;
    F.emptyListPtr = nullptr;
    F.codePause = 0;
    F.userPause = 0;
}
void seedImage(int side, int32_t w, int32_t h, int32_t compressed,
               int32_t numMipmaps, int32_t cubemap,
               int32_t format, int32_t alpha) {
    Fixture& F = g_fix[side];
    wr<int32_t>(F.image, 0x00, w);
    wr<int32_t>(F.image, 0x04, h);
    wr<int32_t>(F.image, 0x08, 4);
    wr<int32_t>(F.image, 0x0C, 0x1401);
    wr<int32_t>(F.image, 0x10, 4);
    wr<int32_t>(F.image, 0x14, compressed);
    wr<int32_t>(F.image, 0x18, numMipmaps);
    wr<int32_t>(F.image, 0x1C, cubemap);
    wr<int32_t>(F.image, 0x20, format);
    wr<int32_t>(F.image, 0x24, alpha);
}
std::string vertexState(const unsigned char* base, int idx) {
    const unsigned char* v = base + idx * 0x24;
    return "vtx" + num(idx) + "(pos=(" +
           fnum(rd<float>(v, 0x00)) + "," +
           fnum(rd<float>(v, 0x04)) + "," +
           fnum(rd<float>(v, 0x08)) + "),colour=" +
           hex32(rd<uint32_t>(v, 0x18)) + ",stale=" +
           hexBytes(v + 0x0C, 0x0C) + "/" +
           hexBytes(v + 0x1C, 8) + ")";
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

constexpr uint32_t kM_goggle = 1u << 0;
constexpr uint32_t kM_sand = 1u << 1;
constexpr uint32_t kM_streak = 1u << 2;
constexpr uint32_t kM_nvtex = 1u << 3;
constexpr uint32_t kM_prune = 1u << 4;
constexpr uint32_t kM_dds = 1u << 5;
constexpr uint32_t kM_cutscene = 1u << 6;
constexpr uint32_t kM_line = 1u << 7;
constexpr uint32_t kM_im3d = kM_streak | kM_line;
constexpr uint32_t kM_gl = kM_nvtex | kM_dds;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_goggle},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr,
     reinterpret_cast<void*>(&rec_LoadBank), kM_goggle},
    {"_ZN12CAudioEngine19IsLoadingTuneActiveEv", nullptr,
     reinterpret_cast<void*>(&rec_TuneActive), kM_goggle},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf", nullptr,
     reinterpret_cast<void*>(&rec_ResolveProb), kM_goggle},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVector"
     "ffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInit),
     kM_goggle},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestSound), kM_goggle},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_sand},
    {"_ZN11FxPrtMult_cC1Efffffff",
     "_ZN11FxPrtMult_cC2Efffffff",
     reinterpret_cast<void*>(&rec_MultCtor), kM_sand},
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_c"
     "fffh",
     nullptr, reinterpret_cast<void*>(&rec_AddParticle), kM_sand},
    {"_Z10LittleTestv", nullptr,
     reinterpret_cast<void*>(&rec_LittleTest), kM_im3d},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     nullptr, reinterpret_cast<void*>(&rec_Transform), kM_im3d},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
     nullptr, reinterpret_cast<void*>(&rec_RenderIndexed),
     kM_im3d},
    {"_Z9RwIm3DEndv", nullptr,
     reinterpret_cast<void*>(&rec_Im3DEnd), kM_im3d},
    {"glGetError", nullptr,
     reinterpret_cast<void*>(&rec_GlGetError), kM_nvtex},
    {"glGenTextures", nullptr,
     reinterpret_cast<void*>(&rec_GlGenTextures), kM_nvtex},
    {"glBindTexture", nullptr,
     reinterpret_cast<void*>(&rec_GlBindTexture), kM_nvtex},
    {"glCompressedTexImage2D", nullptr,
     reinterpret_cast<void*>(&rec_GlCompressed), kM_gl},
    {"glTexImage2D", nullptr,
     reinterpret_cast<void*>(&rec_GlTexImage), kM_gl},
    {"glTexParameterf", nullptr,
     reinterpret_cast<void*>(&rec_GlTexParam), kM_gl},
    {"_ZN16CAEAudioHardware16GetTrackLengthMsEv", nullptr,
     reinterpret_cast<void*>(&rec_TrackLength), kM_cutscene},
    {"_ZN16CAEAudioHardware17GetPlayingTrackIDEv", nullptr,
     reinterpret_cast<void*>(&rec_PlayingId), kM_cutscene},
    {"_ZN16CAEAudioHardware9PlayTrackEjijcbb", nullptr,
     reinterpret_cast<void*>(&rec_PlayTrack), kM_cutscene},
    {"_ZN16CAEAudioHardware9StopTrackEv", nullptr,
     reinterpret_cast<void*>(&rec_StopTrack), kM_cutscene},
    {"_ZN16CAEAudioHardware9StopSoundEst", nullptr,
     reinterpret_cast<void*>(&rec_StopSound), kM_cutscene},
    {"_ZN16CAEAudioHardware13DisableBassEqEv", nullptr,
     reinterpret_cast<void*>(&rec_DisableBassEq), kM_cutscene},
    {"_ZN16CAEAudioHardware15SetChannelFlagsEsts", nullptr,
     reinterpret_cast<void*>(&rec_SetChannelFlags), kM_cutscene},
    {"_ZN16CAEAudioHardware16SetChannelVolumeEstfh", nullptr,
     reinterpret_cast<void*>(&rec_SetChannelVolume),
     kM_cutscene},
    {"_ZN16CAEAudioHardware18StartTrackPlaybackEv", nullptr,
     reinterpret_cast<void*>(&rec_StartPlayback), kM_cutscene},
    {"_ZN16CAEAudioHardware32SetChannelFrequencyScalingFactor"
     "Estf",
     nullptr, reinterpret_cast<void*>(&rec_SetFreqScale),
     kM_cutscene},
};

using GoggleFn = void (*)(void*, int16_t, int32_t);
using VoidFn = void (*)();
using StreakFn = void (*)(void*);
using NvTexFn = uint32_t (*)(void*, uint8_t, int32_t*, int32_t*,
                             uint8_t*, uint8_t*);
using DdsFn = void (*)(uint32_t, int32_t, void*, uint8_t);
using CutsceneFn = void (*)(void*, int32_t);
using LineFn = void (*)(float, float, float, float, float, float,
                        uint32_t, uint32_t);
struct Fns {
    GoggleFn goggle[2];
    VoidFn sand[2];
    StreakFn streak[2];
    NvTexFn nvtex[2];
    VoidFn prune[2];
    DdsFn dds[2];
    CutsceneFn cutscene[2];
    LineFn line[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN20CAEWeaponAudioEntity15PlayGoggleSoundEsi",
                f.goggle[0], f.goggle[1]) ||
        !c.pair("_ZN8CWeather21AddSandStormParticlesEv",
                f.sand[0], f.sand[1]) ||
        !c.pair("_ZN27CRegisteredMotionBlurStreak6RenderEv",
                f.streak[0], f.streak[1]) ||
        !c.pair("_Z29NvCreateTextureFromHHDDSImageRK12NVHHDDSImage"
                "hPiS2_PhS3_",
                f.nvtex[0], f.nvtex[1]) ||
        !c.pair("_ZN11CReferences25PruneAllReferencesInWorldEv",
                f.prune[0], f.prune[1]) ||
        !c.pair("_ZL22LoadTextureFromDDSDatajiPK12NVHHDDSImageh",
                f.dds[0], f.dds[1]) ||
        !c.pair("_ZN23CAECutsceneTrackManager7ServiceEi",
                f.cutscene[0], f.cutscene[1]) ||
        !c.pair("_ZN6CLines22RenderLineWithClippingEffffffjj",
                f.line[0], f.line[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.goggle[side]);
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
            const char* names[2] = {sink.name, sink.alt};
            for (const char* nm : names) {
                if (!nm) continue;
                if (side)
                    patchSlots(side, std::string("rev_") + nm,
                               sink.fn, found);
                patchSlots(side, nm, sink.fn, found);
            }
            c.check(found,
                    (std::string("w77 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"AEAudioHardware", (void*)F.audioHardware,
             kM_goggle | kM_cutscene},
            {"AudioEngine", (void*)F.audioEngine, kM_goggle},
            {"AESoundManager", (void*)F.soundManager, kM_goggle},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE",
             (void*)&F.eventVolumesPtr, kM_goggle},
            {"_ZN14MobileSettings8settingsE",
             (void*)F.mobileSettings, kM_sand},
            {"TheCamera", (void*)F.camera, kM_sand},
            {"g_fx", (void*)F.fx, kM_sand},
            {"_ZN8CWeather7WindDirE", (void*)F.windDir, kM_sand},
            {"StreakVertices", (void*)F.streakVertices,
             kM_streak},
            {"StreakIndexList", (void*)F.streakIndices,
             kM_streak},
            {"NVLogError", (void*)&F.nvLogPtr, kM_nvtex},
            {"_ZN6CPools11ms_pPedPoolE", (void*)&F.pedPoolPtr,
             kM_prune},
            {"_ZN6CPools15ms_pVehiclePoolE", (void*)&F.vehPoolPtr,
             kM_prune},
            {"_ZN6CPools14ms_pObjectPoolE", (void*)&F.objPoolPtr,
             kM_prune},
            {"_ZN11CReferences10pEmptyListE",
             (void*)&F.emptyListPtr, kM_prune},
            {"_ZN6CTimer11m_CodePauseE", (void*)&F.codePause,
             kM_cutscene},
            {"_ZN6CTimer11m_UserPauseE", (void*)&F.userPause,
             kM_cutscene},
            {"TempVertexBuffer", (void*)F.tempVertices, kM_line},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w77 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w77 GOT patch sink+global sisa-kecil");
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

} // namespace wave77

// ------------------------------------------------------------- cases
DT_TEST(wave77, w77_goggle_sound,
        "_ZN20CAEWeaponAudioEntity15PlayGoggleSoundEsi") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_goggle)) return;
    script(c,
           {"CAEAudioHardware::IsSoundBankLoaded(AEHW,143,5)->1",
            "CAEAudioUtility::ResolveProbability(0.5000)->0",
            "CAESound::Initialise(WEAPONENT+0x10,5,64,WEAPONENT,"
            "pos=(-1.0000,0.0000,0.0000),vol=41.0000,roll="
            "1.0000,freq=1.0000,dop=1.0000,delay=0,env=0,var="
            "0.0000,play=0)",
            "freq=1.1892",
            "CAESoundManager::RequestNewSound(SOUNDMGR,"
            "WEAPONENT+0x10,slot=5,sound=64,event=23130,env="
            "4097)->null",
            "scratchHash="},
           {"LoadSoundBank", "IsLoadingTuneActive", "BADPTR",
            ":EMPTY"},
           "w77 goggle prob0 kiri pelan kanan tinggi",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({1});
               g_pre.prob.set({0});
               // event 150: volume seed 50, dikurangi 9.
               f.goggle[side](F.weaponEntity, 64, 150);
               out("scratchHash=" +
                   hashBytes(F.weaponEntity + 0x10, 0x80));
           });
    script(c,
           {"CAEAudioUtility::ResolveProbability(0.5000)->1",
            "pos=(-1.0000,0.0000,0.0000),vol=51.0000",
            "freq=1.1892", "env=4097"},
           {"LoadSoundBank", "BADPTR", ":EMPTY"},
           "w77 goggle prob1 terbalik event lain",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({7});
               g_pre.prob.set({1});
               f.goggle[side](F.weaponEntity, -3, 160);
           });
    script(c,
           {"IsSoundBankLoaded(AEHW,143,5)->256",
            "IsLoadingTuneActive(AUDIOENGINE)->256"},
           {"LoadSoundBank", "ResolveProbability",
            "CAESound::Initialise", "RequestNewSound", "BADPTR",
            ":EMPTY"},
           "w77 goggle bank byte tinggi tune aktif diam",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({0x100});
               g_pre.tuneActive.set({0x100});
               f.goggle[side](F.weaponEntity, 64, 150);
           });
    script(c,
           {"IsSoundBankLoaded(AEHW,143,5)->0",
            "IsLoadingTuneActive(AUDIOENGINE)->0",
            "CAEAudioHardware::LoadSoundBank(AEHW,143,5)"},
           {"ResolveProbability", "CAESound::Initialise",
            "RequestNewSound", "BADPTR", ":EMPTY"},
           "w77 goggle bank belum load minta load",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({0});
               g_pre.tuneActive.set({0});
               f.goggle[side](F.weaponEntity, 64, 150);
           });
    script(c,
           {"CAEAudioUtility::ResolveProbability(0.5000)->256",
            "freq=1.1892"},
           {"LoadSoundBank", "BADPTR", ":EMPTY"},
           "w77 goggle prob byte tinggi mask nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.bankLoaded.set({1});
               g_pre.prob.set({0x100});
               f.goggle[side](F.weaponEntity, 64, 150);
           });
}

DT_TEST(wave77, w77_sand_storm,
        "_ZN8CWeather21AddSandStormParticlesEv") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_sand)) return;
    script(c,
           {"FxPrtMult_c::FxPrtMult_c(0.6700,0.6500,0.5500,"
            "0.2500,1.0000,0.0000,0.2000)",
            "rand()->4"},
           {"FxSystem_c::AddParticle", "BADPTR", ":EMPTY"},
           "w77 sand settings0 rand genap berhenti",
           [&](int side) {
               (void)side;
               g_pre.randVals.set({4});
               f.sand[side]();
           });
    script(c,
           {"rand()->7"},
           {"FxSystem_c::AddParticle", "BADPTR", ":EMPTY"},
           "w77 sand settings nonzero rand persen tiga",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.mobileSettings, 0x10, 2);
               g_pre.randVals.set({7});
               f.sand[side]();
           });
    script(c,
           {"rand()->5", "rand()->9",
            "FxSystem_c::AddParticle(FXSYS,pos=(105.0000,"
            "197.5000,31.5000),vel=(10.0000,-5.0000,2.5000),"
            "0.0000,mult=[0.6700,0.6500,0.5500,0.2500,1.0000,"
            "0.0000,0.2000],-1.0000,1.2000,0.6000,0)"},
           {"BADPTR", ":EMPTY"},
           "w77 sand sukses pos inline kamera",
           [&](int side) {
               (void)side;
               // rand01: 2^30 -> 0.5 persis.
               g_pre.randVals.set({5, 9, 1 << 30, 1 << 30,
                                   1 << 30});
               f.sand[side]();
           });
    script(c,
           {"FxSystem_c::AddParticle(FXSYS,pos=(985.0000,"
            "1977.5000,301.5000)"},
           {"BADPTR", ":EMPTY"},
           "w77 sand sukses mat kamera settings nonzero",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.mobileSettings, 0x10, 1);
               wr<void*>(F.camera, 0x18, F.cameraMat);
               // rand01: 0 -> -20/-20/-2; 2^30 -> z +1.5.
               g_pre.randVals.set({6, 0, 0, 1 << 30});
               f.sand[side]();
           });
}

DT_TEST(wave77, w77_streak_render,
        "_ZN27CRegisteredMotionBlurStreak6RenderEv") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_streak)) return;
    auto seedStreak = [](Fixture& F, uint8_t alpha, uint8_t u0,
                         uint8_t u1, uint8_t u2) {
        F.streak[0x08] = 10;
        F.streak[0x09] = 20;
        F.streak[0x0A] = 30;
        F.streak[0x0B] = alpha;
        for (int i = 0; i < 3; ++i) {
            wr<float>(F.streak, 0x0C + i * 0x0C, 1.0f + i);
            wr<float>(F.streak, 0x10 + i * 0x0C, 2.0f + i);
            wr<float>(F.streak, 0x14 + i * 0x0C, 3.0f + i);
            wr<float>(F.streak, 0x30 + i * 0x0C, 11.0f + i);
            wr<float>(F.streak, 0x34 + i * 0x0C, 12.0f + i);
            wr<float>(F.streak, 0x38 + i * 0x0C, 13.0f + i);
        }
        F.streak[0x54] = u0;
        F.streak[0x55] = u1;
        F.streak[0x56] = u2;
    };
    script(c, {"hash="},
           {"LittleTest", "RwIm3DTransform", "BADPTR", ":EMPTY"},
           "w77 streak tak ada segmen updated",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedStreak(F, 255, 0, 1, 0);
               f.streak[side](F.streak);
               out("hash=" + hashBytes(F.streakVertices,
                                       sizeof F.streakVertices));
           });
    script(c,
           {"LittleTest()",
            "RwIm3DTransform(STREAKVTX,4,null,1)->STREAKVTX",
            "RwIm3DRenderIndexedPrimitive(3,STREAKIDX=[100,101,"
            "102,103,104,105,106,107,108,109,110,111],12)->1",
            "RwIm3DEnd()->1",
            "vtx0(pos=(1.0000,2.0000,3.0000),colour=0x551e140a",
            "vtx2(pos=(2.0000,3.0000,4.0000),colour=0x381e140a",
            "vtx3(pos=(12.0000,13.0000,14.0000)"},
           {"BADPTR", ":EMPTY"},
           "w77 streak segmen0 alpha255",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedStreak(F, 255, 1, 1, 0);
               g_pre.transformPick.set({1});
               f.streak[side](F.streak);
               for (int i = 0; i < 4; ++i)
                   out(vertexState(F.streakVertices, i));
           });
    script(c,
           {"vtx0(pos=(2.0000,3.0000,4.0000),colour=0x381e140a",
            "vtx2(pos=(3.0000,4.0000,5.0000),colour=0x1c1e140a"},
           {"BADPTR", ":EMPTY"},
           "w77 streak segmen1 saja fade turun",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedStreak(F, 255, 0, 1, 1);
               g_pre.transformPick.set({1});
               f.streak[side](F.streak);
               for (int i = 0; i < 4; ++i)
                   out(vertexState(F.streakVertices, i));
           });
    script(c,
           {"RwIm3DTransform(STREAKVTX,4,null,1)->null",
            "vtx0(pos=(2.0000,3.0000,4.0000),colour=0x001e140a"},
           {"RwIm3DRenderIndexedPrimitive", "RwIm3DEnd", "BADPTR",
            ":EMPTY"},
           "w77 streak dua segmen transform null alpha0",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedStreak(F, 0, 2, 1, 1);
               g_pre.transformPick.set({0, 0});
               f.streak[side](F.streak);
               for (int i = 0; i < 4; ++i)
                   out(vertexState(F.streakVertices, i));
           });
    script(c,
           {"vtx0(pos=(1.0000,2.0000,3.0000),colour=0x021e140a"},
           {"BADPTR", ":EMPTY"},
           "w77 streak alpha ganjil truncasi",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedStreak(F, 7, 1, 1, 0);
               g_pre.transformPick.set({1});
               f.streak[side](F.streak);
               out(vertexState(F.streakVertices, 0));
               out(vertexState(F.streakVertices, 2));
           });
}

DT_TEST(wave77, w77_nv_texture,
        "_Z29NvCreateTextureFromHHDDSImageRK12NVHHDDSImagehPiS2_"
        "PhS3_") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_nvtex)) return;
    script(c,
           {"glGetError()->0", "glGenTextures(1)->4242",
            "glBindTexture(3553,4242)",
            "glCompressedTexImage2D(3553,0,33776,256,128,0,"
            "1000,IMGDATA)",
            "glCompressedTexImage2D(3553,1,33776,129,65,0,"
            "1001,IMGDATA+0x10)",
            "glTexParameterf(34067,10241,9985.0000)",
            "ret=4242 out=(256,128,1,0)"},
           {"NVLogError", "glTexImage2D", "BADPTR", ":EMPTY"},
           "w77 nvtex 2d compressed mip",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 256, 128, 1, 2, 0, 33776, 5);
               g_pre.glError.set({0, 0});
               g_pre.texId.set({4242});
               uint32_t ret = f.nvtex[side](F.image, 1, &F.outW,
                                            &F.outH, &F.outAlpha,
                                            &F.outCube);
               out("ret=" + unum(ret) + " out=(" + num(F.outW) +
                   "," + num(F.outH) + "," + unum(F.outAlpha) +
                   "," + unum(F.outCube) + ")");
           });
    script(c,
           {"glBindTexture(34067,99)",
            "glTexImage2D(34070,0,6408,64,64,0,6408,5121,"
            "IMGDATA)",
            "glTexImage2D(34069,0,6408,64,64,0,6408,5121,"
            "IMGDATA+0x20)",
            "glTexParameterf(34070,10241,9729.0000)",
            "ret=99 out=(64,64,0,1)"},
           {"NVLogError", "glCompressedTexImage2D", "BADPTR",
            ":EMPTY"},
           "w77 nvtex cube uncompressed urutan face",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 64, 64, 0, 1, 3, 6408, 0);
               g_pre.glError.set({0, 0});
               g_pre.texId.set({99});
               uint32_t ret = f.nvtex[side](F.image, 0, &F.outW,
                                            &F.outH, &F.outAlpha,
                                            &F.outCube);
               out("ret=" + unum(ret) + " out=(" + num(F.outW) +
                   "," + num(F.outH) + "," + unum(F.outAlpha) +
                   "," + unum(F.outCube) + ")");
           });
    script(c,
           {"glGetError()->1280", "glGetError()->1281",
            "NVLogError(\"NvCreateTextureFromHHDDSImage error\","
            "\"\")",
            "ret=7"},
           {"BADPTR", ":EMPTY"},
           "w77 nvtex error log out null",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 16, 16, 1, 1, 0, 33776, 0);
               g_pre.glError.set({1280, 1281});
               g_pre.texId.set({7});
               uint32_t ret =
                   f.nvtex[side](F.image, 0, nullptr, nullptr,
                                 nullptr, nullptr);
               out("ret=" + unum(ret));
           });
}

DT_TEST(wave77, w77_prune_refs,
        "_ZN11CReferences25PruneAllReferencesInWorldEv") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_prune)) return;
    auto chain = [](Fixture& F, void* head) {
        std::string s2 = "[";
        void* node = head;
        for (int guard = 0; node && guard < 30; ++guard) {
            if (guard) s2 += ",";
            s2 += tagPtr(node);
            node = rd<void*>(node, 0x00);
        }
        (void)F;
        return s2 + "]";
    };
    script(c, {"empty=[]", "ped2=[]"},
           {"BADPTR", ":EMPTY"},
           "w77 prune semua pool ukuran nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.prune[side]();
               out("empty=" + chain(F, F.emptyListPtr));
               out("ped2=" +
                   chain(F, rd<void*>(F.pedStorage + 2 * 0x9C8,
                                      0x38)));
           });
    script(c,
           {"empty=[NODE+0x90,NODE+0x80,NODE+0x70,NODE+0x40,"
            "NODE+0x10,NODE+0xa0]",
            "ped2=[NODE,NODE+0x20]", "ped1=[NODE+0x30]",
            "veh1=[NODE+0x50]", "veh0=[NODE+0x60]",
            "obj2=[]", "obj0=[]",
            "prunedPP=null,null,null,null,null",
            "owners=OTHER,OTHER"},
           {"BADPTR", ":EMPTY"},
           "w77 prune campur urutan pool indeks terbalik",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto entity = [&](unsigned char* storage,
                                 size_t stride, int idx) {
                   return storage + idx * stride;
               };
               auto node = [&](int idx, int next, void* owner) {
                   unsigned char* n = F.nodes + idx * 0x10;
                   wr<void*>(n, 0x00,
                             next >= 0 ? (void*)(F.nodes +
                                                 next * 0x10)
                                       : nullptr);
                   wr<void*>(n, 0x08, &F.owners[idx]);
                   F.owners[idx] = owner;
                   return (void*)n;
               };
               unsigned char* ped2 =
                   entity(F.pedStorage, 0x9C8, 2);
               unsigned char* ped1 =
                   entity(F.pedStorage, 0x9C8, 1);
               unsigned char* ped0 =
                   entity(F.pedStorage, 0x9C8, 0);
               unsigned char* veh1 =
                   entity(F.vehStorage, 0xC68, 1);
               unsigned char* veh0 =
                   entity(F.vehStorage, 0xC68, 0);
               unsigned char* obj2 =
                   entity(F.objStorage, 0x220, 2);
               unsigned char* obj1 =
                   entity(F.objStorage, 0x220, 1);
               unsigned char* obj0 =
                   entity(F.objStorage, 0x220, 0);
               wr<int32_t>(F.pedPool, 0x10, 3);
               wr<int32_t>(F.vehPool, 0x10, 2);
               wr<int32_t>(F.objPool, 0x10, 3);
               F.pedFlags[1] = 0x80;
               wr<void*>(ped2, 0x38, node(0, 1, ped2));
               node(1, 2, F.other);
               node(2, -1, ped2);
               wr<void*>(ped1, 0x38, node(3, -1, F.other));
               wr<void*>(ped0, 0x38, nullptr);
               wr<void*>(veh1, 0x38, node(4, 5, F.other));
               node(5, -1, veh1);
               wr<void*>(veh0, 0x38, node(6, -1, veh0));
               wr<void*>(obj2, 0x38, node(7, -1, F.other));
               wr<void*>(obj1, 0x38, nullptr);
               wr<void*>(obj0, 0x38, node(8, 9, F.other));
               node(9, -1, F.other);
               F.emptyListPtr = node(10, -1, F.other);
               f.prune[side]();
               out("empty=" + chain(F, F.emptyListPtr));
               out("ped2=" + chain(F, rd<void*>(ped2, 0x38)));
               out("ped1=" + chain(F, rd<void*>(ped1, 0x38)));
               out("veh1=" + chain(F, rd<void*>(veh1, 0x38)));
               out("veh0=" + chain(F, rd<void*>(veh0, 0x38)));
               out("obj2=" + chain(F, rd<void*>(obj2, 0x38)));
               out("obj0=" + chain(F, rd<void*>(obj0, 0x38)));
               std::string pp = "prunedPP=";
               const int pruned[5] = {1, 4, 7, 8, 9};
               for (int i = 0; i < 5; ++i) {
                   if (i) pp += ",";
                   pp += tagPtr(rd<void*>(
                       F.nodes + pruned[i] * 0x10, 0x08));
               }
               out(pp);
               out("owners=" + tagPtr(F.owners[1]) + "," +
                   tagPtr(F.owners[9]));
               out("keepPP=" +
                   tagPtr(rd<void*>(F.nodes, 0x08)));
           });
}

DT_TEST(wave77, w77_dds_data,
        "_ZL22LoadTextureFromDDSDatajiPK12NVHHDDSImageh") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_dds)) return;
    script(c, {"selesai"},
           {"glTexImage2D", "glCompressedTexImage2D",
            "glTexParameterf", "BADPTR", ":EMPTY"},
           "w77 dds image null diam",
           [&](int side) {
               f.dds[side](0x0DE1, 0, nullptr, 1);
               out("selesai");
           });
    script(c,
           {"glTexImage2D(3553,0,6408,100,50,0,6408,5121,"
            "IMGDATA+0x30)",
            "glTexParameterf(34067,10241,9729.0000)",
            "glTexParameterf(34067,10240,9729.0000)",
            "glTexParameterf(34067,10242,33071.0000)",
            "glTexParameterf(34067,10243,33071.0000)"},
           {"glCompressedTexImage2D", "BADPTR", ":EMPTY"},
           "w77 dds nonpot satu level faceindex",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 100, 50, 0, 4, 0, 6408, 0);
               f.dds[side](0x0DE1, 3, F.image, 1);
           });
    script(c,
           {"glCompressedTexImage2D(34070,0,33776,8,4,0,1002,"
            "IMGDATA+0x20)",
            "glCompressedTexImage2D(34070,1,33776,5,3,0,1003,"
            "IMGDATA+0x30)",
            "glCompressedTexImage2D(34070,2,33776,3,2,0,1004,"
            "IMGDATA+0x40)",
            "glTexParameterf(34070,10241,9985.0000)"},
           {"glTexImage2D", "BADPTR", ":EMPTY"},
           "w77 dds pot mip dimensi plus satu",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 8, 4, 1, 3, 1, 33776, 0);
               f.dds[side](0x8516, 2, F.image, 1);
           });
    script(c,
           {"glTexParameterf(34067,10241,9729.0000)",
            "glTexParameterf(34067,10243,33071.0000)"},
           {"glTexImage2D", "glCompressedTexImage2D", "BADPTR",
            ":EMPTY"},
           "w77 dds nummipmaps nol hanya parameter",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 64, 64, 0, 0, 0, 6408, 0);
               f.dds[side](0x0DE1, 0, F.image, 1);
           });
    script(c,
           {"glCompressedTexImage2D(3553,0,33776,1,1,0,1000,"
            "IMGDATA)",
            "glCompressedTexImage2D(3553,1,33776,1,1,0,1001,"
            "IMGDATA+0x10)",
            "glTexParameterf(34067,10241,9985.0000)"},
           {"BADPTR", ":EMPTY"},
           "w77 dds dimensi satu tetap satu",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 1, 1, 1, 2, 0, 33776, 0);
               f.dds[side](0x0DE1, 0, F.image, 1);
           });
    script(c,
           {"glTexImage2D(3553,0,6408,64,64,0,6408,5121,"
            "IMGDATA)",
            "glTexParameterf(34067,10241,9729.0000)"},
           {"BADPTR", ":EMPTY"},
           "w77 dds genmips nol satu level",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 64, 64, 0, 5, 0, 6408, 0);
               f.dds[side](0x0DE1, 0, F.image, 0);
           });
}

DT_TEST(wave77, w77_cutscene_svc,
        "_ZN23CAECutsceneTrackManager7ServiceEi") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_cutscene)) return;
    auto seedCut = [](Fixture& F, int32_t status, uint8_t start,
                      uint8_t manual) {
        F.cutscene[0x00] = start;
        F.cutscene[0x01] = manual;
        wr<int32_t>(F.cutscene, 0x04, 9);
        wr<int32_t>(F.cutscene, 0x08, status);
        wr<int32_t>(F.cutscene, 0x0C, 123);
        wr<int32_t>(F.cutscene, 0x10, -5);
        wr<int32_t>(F.cutscene, 0x14, 456);
        wr<int32_t>(F.cutscene, 0x18, -6);
        F.cutscene[0x1C] = 5;
        wr<int32_t>(F.cutscene, 0x20, -7);
        wr<int32_t>(F.cutscene, 0x24, -8);
        wr<int32_t>(F.cutscene, 0x28, -9);
        wr<int32_t>(F.cutscene, 0x2C, -10);
        F.cutscene[0x30] = 0x77;
    };
    auto state = [](Fixture& F) {
        return "state(status=" +
               num(rd<int32_t>(F.cutscene, 0x08)) + ",start=" +
               unum(F.cutscene[0x00]) + ",manual=" +
               unum(F.cutscene[0x01]) + ",active=(" +
               num(rd<int32_t>(F.cutscene, 0x20)) + "," +
               num(rd<int32_t>(F.cutscene, 0x24)) + "," +
               num(rd<int32_t>(F.cutscene, 0x28)) + "," +
               num(rd<int32_t>(F.cutscene, 0x2C)) + "," +
               hexBytes(F.cutscene + 0x30, 1) + "))";
    };
    script(c,
           {"CAEAudioHardware::GetTrackLengthMs(AEHW)->123456",
            "CAEAudioHardware::GetPlayingTrackID(AEHW)->77",
            "CAEAudioHardware::PlayTrack(AEHW,123,-1,456,5,0,0)",
            "state(status=1,start=0,manual=0,active=(-7,77,"
            "1000,123456,77))"},
           {"StopTrack", "BADPTR", ":EMPTY"},
           "w77 cutscene status0 play requested",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCut(F, 0, 0, 0);
               f.cutscene[side](F.cutscene, 1000);
               out(state(F));
           });
    script(c,
           {"state(status=2", "state(status=1"},
           {"PlayTrack", "StopTrack", "BADPTR", ":EMPTY"},
           "w77 cutscene status1 minus dua",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCut(F, 1, 0, 0);
               f.cutscene[side](F.cutscene, -2);
               out(state(F));
               seedCut(F, 1, 0, 0);
               f.cutscene[side](F.cutscene, 5);
               out(state(F));
           });
    script(c,
           {"CAEAudioHardware::DisableBassEq(AEHW)",
            "CAEAudioHardware::SetChannelFlags(AEHW,9,0,39)",
            "CAEAudioHardware::SetChannelVolume(AEHW,9,0,"
            "-3.0000,0)",
            "CAEAudioHardware::StartTrackPlayback(AEHW)",
            "state(status=3,start=0,manual=1"},
           {"BADPTR", ":EMPTY"},
           "w77 cutscene status2 start playback internal",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCut(F, 2, 1, 1);
               f.cutscene[side](F.cutscene, 2000);
               out(state(F));
               seedCut(F, 2, 0, 0);
               f.cutscene[side](F.cutscene, 2000);
               out(state(F));
           });
    script(c,
           {"SetChannelFrequencyScalingFactor(AEHW,9,0,1.0000)",
            "state(status=8", "state(status=3"},
           {"BADPTR", ":EMPTY"},
           "w77 cutscene status3 pause faktor",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCut(F, 3, 0, 0);
               f.cutscene[side](F.cutscene, -6);
               out(state(F));
               seedCut(F, 3, 0, 1);
               f.cutscene[side](F.cutscene, 3000);
               out(state(F));
               F.codePause = 2;
               seedCut(F, 3, 0, 0);
               f.cutscene[side](F.cutscene, 3000);
               out(state(F));
           });
    script(c,
           {"CAEAudioHardware::StopTrack(AEHW)",
            "CAEAudioHardware::StopSound(AEHW,9,0)",
            "state(status=7", "state(status=6"},
           {"BADPTR", ":EMPTY"},
           "w77 cutscene status456 stop",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedCut(F, 4, 0, 0);
               f.cutscene[side](F.cutscene, 0);
               out(state(F));
               seedCut(F, 6, 0, 0);
               f.cutscene[side](F.cutscene, 0);
               out(state(F));
               seedCut(F, 5, 0, 0);
               f.cutscene[side](F.cutscene, 0);
               out(state(F));
           });
    script(c,
           {"state(status=7", "state(status=8"},
           {"PlayTrack", "BADPTR", ":EMPTY"},
           "w77 cutscene status7 menunggu",
           [&](int side) {
               Fixture& F = g_fix[side];
               const int times[4] = {-7, -2, -6, 0};
               for (int t : times) {
                   seedCut(F, 7, 0, 0);
                   f.cutscene[side](F.cutscene, t);
                   out(state(F));
               }
           });
    script(c,
           {"state(status=8", "state(status=99",
            "state(status=-1"},
           {"PlayTrack", "StopTrack", "StopSound", "BADPTR",
            ":EMPTY"},
           "w77 cutscene status idle invalid diam",
           [&](int side) {
               Fixture& F = g_fix[side];
               const int statuses[3] = {8, 99, -1};
               for (int st : statuses) {
                   seedCut(F, st, 0, 0);
                   f.cutscene[side](F.cutscene, -6);
                   out(state(F));
               }
           });
}

DT_TEST(wave77, w77_line_clip,
        "_ZN6CLines22RenderLineWithClippingEffffffjj") {
    using namespace wave77;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_line)) return;
    script(c,
           {"LittleTest()",
            "RwIm3DTransform(TEMPVTX,2,null,0)->TEMPVTX",
            "RwIm3DRenderIndexedPrimitive(1,BADPTR=[0,1],2)->1",
            "RwIm3DEnd()->1",
            "vtx0(pos=(1.0000,2.0000,3.0000),colour=0x44332211",
            "vtx1(pos=(1.0000,2.0000,3.0000),colour=0x204080ff"},
           {":EMPTY"},
           "w77 line jarak nol satu segmen",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.transformPick.set({1});
               f.line[side](1.0f, 2.0f, 3.0f, 1.0f, 2.0f, 3.0f,
                            0x11223344u, 0xFF804020u);
               out(vertexState(F.tempVertices, 0));
               out(vertexState(F.tempVertices, 1));
           });
    script(c,
           {"RwIm3DTransform(TEMPVTX,10,null,0)->TEMPVTX",
            "RwIm3DRenderIndexedPrimitive(1,BADPTR=[0,1,2,3,4,"
            "5,6,7,8,9],10)->1",
            "vtx2(pos=(2.0000,0.0000,0.0000)",
            "vtx9(pos=(10.0000,0.0000,0.0000),colour="
            "0x204080ff"},
           {":EMPTY"},
           "w77 line jarak sepuluh lima segmen",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.transformPick.set({1});
               f.line[side](0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f,
                            0x11223344u, 0xFF804020u);
               out(vertexState(F.tempVertices, 2));
               out(vertexState(F.tempVertices, 9));
           });
    script(c,
           {"RwIm3DTransform(TEMPVTX,14,null,0)->TEMPVTX",
            "vtx13(pos=(100.0000,0.0000,0.0000)"},
           {":EMPTY"},
           "w77 line jarak jauh cap tujuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.transformPick.set({1});
               f.line[side](0.0f, 0.0f, 0.0f, 100.0f, 0.0f,
                            0.0f, 0x11223344u, 0xFF804020u);
               out(vertexState(F.tempVertices, 13));
               out("hash=" + hashBytes(F.tempVertices,
                                       sizeof F.tempVertices));
           });
    script(c,
           {"RwIm3DTransform(TEMPVTX,14,null,0)->null"},
           {"RwIm3DRenderIndexedPrimitive", "RwIm3DEnd",
            ":EMPTY"},
           "w77 line nan tujuh segmen transform null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.transformPick.set({0});
               float nan = std::numeric_limits<float>::
                   quiet_NaN();
               f.line[side](nan, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f,
                            0x11223344u, 0xFF804020u);
               out("hash=" + hashBytes(F.tempVertices,
                                       sizeof F.tempVertices));
           });
}
