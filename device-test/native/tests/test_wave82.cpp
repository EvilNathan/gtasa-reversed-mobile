// Differential A/B wave 82: upgrade parsial gelombang 52 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 5516 byte:
// CAECollisionAudioEntity::PlayBulletHitCollisionSound,
// CAEStaticChannel::SetAudioData,
// CAECollisionAudioEntity::ReportObjectDestruction,
// _rwCameraValRender, CAEPedAudioEntity::AddAudioEvent,
// RpClumpGtaStreamRead, CPlayerCrossHair::Update,
// CAEAmbienceTrackManager::Service).
// HEAD f3f823e (wave81), verified 12.636/18.265.
// Ukuran: 672+672+680+688+692+692+700+720 = 5516.
//
// Asal parsial: kandidat wave81 (tujuh pertama) + sisa
// belum-terklaim jujur berikutnya sesudah yang ditolak
// 704-716 (Service 720). Alasan parsialnya sama: surface
// infos + sound manager + tabel volume event hidup
// (bullet/report/ped), OpenAL source/buffer + malloc hidup
// (static channel), statik LogoRaster/LogoData + render
// state/Im2D hidup (camera val), handler ped + bank hidup
// (AddAudioEvent), stream RW hidup (clump), pad/kamera/
// senjata hidup (crosshair), dan hardware track + pause/
// menu/loading hidup (ambience). Semua alasan itu gugur
// dengan perekam GOT pola wave37-81: 76 sink wajib diganti
// perekam preset/queue/model lewat slot GOT di kedua DSO
// (kandidat nama mangled ledger + awalan "rev_" untuk sisi
// rev; ctor C1/C2 dicoba dua-duanya sebagai kandidat nama
// yang sama; semua slot yang ditemukan dipatch) dan 18
// global data dialihkan lewat slot GOT-nya ke storage
// fabrikasi per sisi (m_pAudioEventVolumes variabel pointer
// + tabel int8, g_surfaceInfos/AESoundManager/
// AEAudioHardware/AudioEngine/FrontEndMenuManager basis,
// CTimer::m_snTimeInMilliseconds/ms_fTimeStep/m_UserPause/
// m_CodePause, CModelInfo::ms_modelInfoPtrs, MI_GRASSHOUSE,
// g_numSoundChannelsUsed, CWorld::Players,
// MobileSettings::settings, CDraw::ms_fAspectRatio,
// TheCamera basis, CLoadingScreen::m_bActive). Setup per
// case hanya mematch sink/global mask case itu, jadi slot
// yang hilang hanya menggagalkan case terkait. Klaim tetap
// hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya.
//
// Statik tanpa GOT dibuktikan lewat seeder asli
// tak-diklaim: _rwCameraValOpen (364 byte) +
// _rwCameraValClose (44 byte), TIDAK diklaim di file ini,
// dijalankan di kedua sisi di atas perekam image/raster
// yang sama untuk mengisi/mengosongkan LogoRaster sebelum
// Render, persis pola aturan statik wave37-81; log seeder
// ikut dibandingkan, jadi seeding yang beda/gagal tidak
// lulus diam-diam. Isi piksel LogoData (aset 32 KiB yang
// sengaja tidak direproduksi di rev) berada di seberang
// sink image dan tidak diklaim: perekam hanya mencatat
// cpPixels non-null, bukan alamat/isinya. Panggilan
// internal murni/tak-diklaim TIDAK dipatch:
// ClumpAtomicGtaStreamRead + GeometryListDeinitialize di
// dalam RpClumpGtaStreamRead -- badannya jalan dan
// teramati lewat perekam sink di seberangnya + state
// fabrikasi, tanpa mengklaimnya dari case pemanggil.
// Sebaliknya handler AddAudioEvent (8 handler) dan
// UpdateAmbienceTrackAndVolume/StartTrackPlayback/
// CheckForPause adalah sink di seberang dispatcher/state-
// machine yang diklaim: yang dibuktikan file ini adalah
// pemetaan event->handler+argumen dan transisi status
// Service persisnya, bukan badan handler/update itu
// (tidak diklaim dari sini). Tidak ada audio/OpenAL/
// render/stream/pad/kamera/senjata/track hidup: semua yang
// disentuh badan adalah log perekam + storage fabrikasi
// (collision entity lastBullet+0x216/ScratchSound+0x10,
// CAESound bank+0x00/sound+0x02/entity+0x08/physical+0x10/
// event+0x18/client+0x1C/volume+0x20/rolloff+0x24/freq
// +0x28/var+0x2C/pos+0x30/delay+0x60/env+0x62/playTime
// +0x68, channel oalSource+0x08/total+0x10/bufSize+0x18/
// vol+0x20/paused+0x24/freq+0x28/origFreq+0x2C/looping
// +0x30/needData+0x33/loopStart+0x38/loopEnd+0x3C/slots
// +0x40/preLoopTime+0x48/plOffset+0x4C/loopLength+0x50/
// preLoopSlots+0x54/data+0x58/soundID+0x60/bankSlot+0x64,
// OALSource sourceId+0x0C/posOffset+0x30, RwImage width
// +0x04/height+0x08/depth+0x0C/stride+0x10/cpPixels+0x18,
// RwRaster width+0x18/height+0x1C, kamera RW frameBuffer
// +0x80/viewWindow+0x90/nearPlane+0xA8, vertex Im2D stride
// 0x1C, ped entity initialised+0x90/parent+0xA8, stream
// word+0x10, clump/atomic object.flags+0x02/parent+0x08,
// frameList frames+0x00/num+0x08, crosshair activated
// +0x00/target+0x04/+0x08, kamera matriks+0x970/m_pMat
// +0x18/transform+0x08, Players stride 0x1D8 pPed+0x00,
// ped flags+0x584, ambience status+0x08/track+0x20/
// flags+0x28/volume+0x18). Semantik perekam yang memutasi
// dinyatakan eksplisit: Initialise menulis field CAESound
// dari argumennya + phys=null/event=-1/client=-1 sesuai
// badan aslinya (RequestNewSound membaca field itu,
// jadi poke sesudah Initialise teramati), operator new/
// malloc/CMemoryMgr::Malloc memberi blok arena berpola,
// OALSource ctor memberi sourceId preset, SetData membaca
// isi buffer argumennya (checksum+ujung), RwImageCreate/
// RwRasterCreate/RpClumpCreate/RpAtomicCreate/
// RpGeometryStreamRead memberi objek fabrikasi preset,
// FindRasterFormat menulis w/h/depth/flags preset,
// RwRasterGetOffset menulis offset preset,
// RwRenderStateGet menulis nilai simpanan preset per
// state, FindChunk menulis length/version preset,
// StreamRead menyalin chunk preset, frameListStreamRead
// menulis frames/numFrames preset, FireInstantHit boleh
// menukar Players[idx].pPed (restore flag harus membaca
// ulang), UpdateAmbienceTrackAndVolume boleh memutasi
// status/track/volume preset; perekam lain hanya
// mencatat/mengembalikan queue preset. Libm tanf yang sama
// di kedua sisi jalan apa adanya. Perilaku di seberang
// sink (audio/OpenAL/render/stream/senjata/track
// sungguhan, isi LogoData) bukan badan fungsi-fungsi ini
// dan tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op/gagal seeding
// tidak lulus diam-diam. Satu cabang sengaja tidak
// dibandingkan nilainya: event 119 physical null + suara
// kedua lolos membaca z tak-terinisialisasi di asli
// (quirk TERAMATI di sumber rev); skrip physical-null di
// sini berhenti di cek suara-kedua, jadi z sampah itu
// tidak pernah masuk log -- cabang itu BELUM TERBUKTI
// oleh file ini.
//
// Ditolak: seluruh daftar hindari wave39-81 tetap
// (CCheat, NVEvent, RwIm2D/CFont sebagai klaim, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL sebagai
// klaim, NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/ES2Shader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl/basprigl, RQES2Texture/Shader, CGlass/
// C3dMarkers/CMirrors, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding, RwRenderState sebagai
// klaim, OpenGLLights, CShadowCamera/RealTimeShadow/
// specialfx sebagai klaim, TextureDatabaseRuntime/Entry,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader sebagai klaim, CAEAudioHardware sebagai
// klaim, p2core, ProcObjects, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor, CRope/
// CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World sebagai klaim,
// HandObject/PedModelInfo/ClumpLoad lain/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, TexelToColor8888, SecuromStateDisplay,
// gate/skeleton kecil yang sudah ditolak wave61-81 di
// header file-file itu). Pembanding termurah dinilai ulang
// dari ledger sesudah wave81: cluster ini 8/5516 adalah 8
// simbol jujur terkecil berikutnya; yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CAEVehicleAudioEntity 672/688/696, RQ/trees/CPhysical
// 676, RQ/RenderScene/CObject/CPopulation 680, CCarCtrl
// 684, OpenAL 688, RQ 692, mpg123 696, CStreaming 700,
// CCheat/CPlayerInfo 704, CStreaming 708, Shopping/
// CEntity/CShadows/C3dMarker 712, Events 716. Berikutnya
// sesudah cluster ini untuk dinilai kejujurannya:
// CCheat 724, CPopulation::LoadCarGroups 728,
// GraphicsThread 732, CAEVehicleAudioEntity 732,
// CPlayerInfo 732, Interior_c 732, mpg123 736, jpeg 736,
// CAEStreamThread::Service 740, CFont::LoadFontValues 740,
// CIplStore 744, ReadMetFile 744, CPhysical 748,
// CMirrors 748, CharsetProcessString 752,
// CVehicleModelInfo 752, CAEWeaponAudioEntity::
// WeaponFire 756.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.594 baris / 1.570 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.586 baris / 1.562 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w82_bullet_hit    CAECollisionAudioEntity::
//                     PlayBulletHitCollisionSound 0x46EE5C
//   w82_set_audio     CAEStaticChannel::SetAudioData
//                     0x4850C0
//   w82_report_dest   CAECollisionAudioEntity::
//                     ReportObjectDestruction 0x46F0FC
//   w82_camval_render _rwCameraValRender 0x26E458
//   w82_ped_event     CAEPedAudioEntity::AddAudioEvent
//                     0x473428
//   w82_clump_read    RpClumpGtaStreamRead 0x6F4650
//   w82_crosshair     CPlayerCrossHair::Update 0x4EFF18
//   w82_ambience      CAEAmbienceTrackManager::Service
//                     0x46B02C
//
// Cakupan cabang:
// - BulletHit: surface >194, 62 ulangan random, water/
//   wood/metal prob lolos+gagal/concrete/gravel/tile/
//   default, random negatif, volume ke probabilitas.
// - SetAudioData: size/freq nol, non-loop, loopOffset 0,
//   loop kecil ekspansi 24000, loop besar, source lama
//   dilepas, ConvertFromBytesToMS negatif terpotong.
// - ReportDestruction: null, model 344, grasshouse dua
//   suara+poke, col null, primitif kosong, surface
//   45/42/172/lain, random negatif, posisi matriks vs
//   transform.
// - CamValRender (seeder Open/Close tiap skrip): ukuran
//   cocok, mismatch format depth 8/16 resample langsung
//   (image depth tetap 32 dari create, cabang copy depth-8
//   seeder tak tercapai lewat sink ini), alloc gagal,
//   raster null, guard kecil/offset/
//   bawah, clamp tinggi fb-48, restore state termasuk
//   cull negatif zero-extend + textureAddress tak direstor.
// - AddAudioEvent: belum init, parent null, dispatch
//   54..76 semua handler, default, 119 bank mati/sudah
//   main/physical ada suara kedua/physical null berhenti
//   di cek kedua.
// - ClumpRead: chunk awal gagal, baca info pendek, clump
//   null, chunk frame hilang, frameList gagal, chunk
//   geometri hilang, numGeoms pendek/0/negatif, geometri
//   inline, chunk geometri hilang, geometri null, chunk
//   atomic hilang, atomic null, sukses 2 geometri 2 atomic.
// - CrossHair: nonaktif, steering clamp dua arah,
//   invert look, NaN ke -0.9, tanpa tembak, tembak
//   matriks/transform, flag aim set/clear, ped ditukar
//   saat tembak, FOV dibaca dua kali beda nilai.
// - Ambience: gate cutscene/pause/menu/codePause/loading,
//   status 0 post-loading/beginning/random/resume lantai/
//   resume lewat, 1, 2, 3, 4 special/normal, 5, 6, 7
//   tiga playTime, default, update memutasi status.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-76 sink wajib + 18 global di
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

namespace wave82 {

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
    std::snprintf(buf, sizeof buf, "%.4f", (double)v);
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

struct Fixture {
    alignas(16) unsigned char collEnt[0x27A0];
    alignas(16) unsigned char pedEnt[0x1A8];
    alignas(16) unsigned char parentPed[0x900];
    alignas(16) unsigned char otherPed[0x900];
    alignas(16) unsigned char physical[0x100];
    alignas(16) unsigned char entity[0x600];
    alignas(16) unsigned char entityMat[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char audioEng[0x40];
    alignas(16) unsigned char surfaceInfos[0x40];
    void* eventVolPtr;
    int8_t eventVols[256];
    uint32_t timerMs;
    void* modelPtrs[512];
    alignas(16) unsigned char modelInfo[0x80];
    alignas(16) unsigned char colHolder[0x80];
    alignas(16) unsigned char colModel[0x80];
    alignas(16) unsigned char primA[0x40];
    alignas(16) unsigned char primB[0x40];
    alignas(16) unsigned char primC[0x40];
    int16_t miGrass;
    alignas(16) unsigned char channel[0x68];
    alignas(16) unsigned char oalOld[0x40];
    alignas(16) unsigned char oalNew[0x40];
    alignas(16) unsigned char allocArena[0x20000];
    int32_t allocOff;
    int32_t numChannels;
    alignas(16) unsigned char dataBuf[0x8000];
    alignas(16) unsigned char imageObjs[4][0x40];
    alignas(16) unsigned char rasterObj[0x80];
    alignas(16) unsigned char rwCamera[0xC0];
    alignas(16) unsigned char frameBuf[0x80];
    alignas(16) unsigned char streamObj[0x40];
    alignas(16) unsigned char clumpObj[0x80];
    alignas(16) unsigned char atomicObjs[4][0x80];
    alignas(16) unsigned char geomObjs[6][0x40];
    alignas(16) unsigned char frameObjs[4][0x40];
    void* framePtrs[4];
    alignas(16) unsigned char clumpArena[0x1000];
    int32_t clumpOff;
    alignas(16) unsigned char crossHair[0xC];
    alignas(16) unsigned char pad[0x40];
    alignas(16) unsigned char camera[0xA00];
    alignas(16) unsigned char camMat[0x40];
    float timeStep;
    float aspect;
    alignas(16) unsigned char mobileSettings[0x300];
    alignas(16) unsigned char players[2 * 0x1D8];
    alignas(16) unsigned char ambience[0x38];
    alignas(16) unsigned char menuMgr[0xC0];
    uint8_t userPause;
    uint8_t codePause;
    uint8_t loadingActive;
    Vec3 pos;
    alignas(16) unsigned char other[0x80];
    alignas(16) unsigned char other2[0x80];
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
        {F.collEnt, sizeof F.collEnt, "COLLENT"},
        {F.pedEnt, sizeof F.pedEnt, "PEDENT"},
        {F.parentPed, sizeof F.parentPed, "PARENTPED"},
        {F.otherPed, sizeof F.otherPed, "OTHERPED"},
        {F.physical, sizeof F.physical, "PHYSICAL"},
        {F.entity, sizeof F.entity, "ENTITY"},
        {F.entityMat, sizeof F.entityMat, "ENTITYMAT"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.audioEng, sizeof F.audioEng, "AUDIOENG"},
        {F.surfaceInfos, sizeof F.surfaceInfos, "SURFACEINFOS"},
        {reinterpret_cast<const unsigned char*>(F.eventVols),
         sizeof F.eventVols, "EVENTVOLS"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {F.colHolder, sizeof F.colHolder, "COLHOLDER"},
        {F.colModel, sizeof F.colModel, "COLMODEL"},
        {F.primA, sizeof F.primA, "PRIMA"},
        {F.primB, sizeof F.primB, "PRIMB"},
        {F.primC, sizeof F.primC, "PRIMC"},
        {F.channel, sizeof F.channel, "CHANNEL"},
        {F.oalOld, sizeof F.oalOld, "OALOLD"},
        {F.oalNew, sizeof F.oalNew, "OALNEW"},
        {F.allocArena, sizeof F.allocArena, "ALLOCARENA"},
        {F.dataBuf, sizeof F.dataBuf, "DATA"},
        {F.imageObjs[0], sizeof F.imageObjs, "IMAGES"},
        {F.rasterObj, sizeof F.rasterObj, "RASTER"},
        {F.rwCamera, sizeof F.rwCamera, "RWCAMERA"},
        {F.frameBuf, sizeof F.frameBuf, "FRAMEBUF"},
        {F.streamObj, sizeof F.streamObj, "STREAM"},
        {F.clumpObj, sizeof F.clumpObj, "CLUMP"},
        {F.atomicObjs[0], sizeof F.atomicObjs, "ATOMICS"},
        {F.geomObjs[0], sizeof F.geomObjs, "GEOMS"},
        {F.frameObjs[0], sizeof F.frameObjs, "FRAMES"},
        {reinterpret_cast<const unsigned char*>(F.framePtrs),
         sizeof F.framePtrs, "FRAMEPTRS"},
        {F.clumpArena, sizeof F.clumpArena, "CLUMPARENA"},
        {F.crossHair, sizeof F.crossHair, "CROSSHAIR"},
        {F.pad, sizeof F.pad, "PAD"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.camMat, sizeof F.camMat, "CAMMAT"},
        {F.mobileSettings, sizeof F.mobileSettings, "MOBILE"},
        {F.players, sizeof F.players, "PLAYERS"},
        {F.ambience, sizeof F.ambience, "AMBIENCE"},
        {F.menuMgr, sizeof F.menuMgr, "MENU"},
        {reinterpret_cast<const unsigned char*>(&F.pos),
         sizeof F.pos, "POS"},
        {F.other, sizeof F.other, "OTHER"},
        {F.other2, sizeof F.other2, "OTHER2"},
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
struct FloatQueue {
    std::vector<float> v;
    size_t i = 0;
    float next(float def, std::string& mark) {
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue surfaceQ;
    Queue probQ;
    Queue randomQ;
    Queue bankQ;
    Queue playingQ;
    Queue convertQ;
    Queue imagePick; // 0=null 1..4=IMAGES[pick-1]
    int32_t fmtW = 128;
    int32_t fmtH = 64;
    int32_t fmtDepth = 32;
    int32_t fmtFlags = 7;
    Queue allocPixQ;
    Queue rasterPick; // 0=null 1=RASTER
    int32_t offsetX = 0;
    int32_t offsetY = 0;
    float nearZ = 0.5f;
    Queue clumpPick; // 0=null 1=CLUMP
    Queue findChunk;
    Queue chunkLen;
    std::vector<std::string> chunks;
    size_t chunkIdx = 0;
    Queue readRet; // -1=len penuh, lain=ret itu
    Queue frameListResult;
    int32_t frameNum = 2;
    Queue geomPick;   // 0=null 1..6=GEOMS[pick-1]
    Queue atomicPick; // 0=null 1..4=ATOMICS[pick-1]
    Queue steerLR;
    Queue steerUD;
    Queue carGunQ;
    FloatQueue fovQ;
    bool swapPed = false;
    Queue fireRet;
    Queue cutsceneQ;
    Queue postLoadingQ;
    bool updateMutate = false;
    int32_t updateStatus = 8;
    int32_t updateTrack = -1;
    float updateVolume = -6.0f;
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
const char* kSurfaceNames[6] = {"IsAudioWater", "IsAudioWood",
                                "IsAudioMetal", "IsAudioConcrete",
                                "IsAudioGravel", "IsAudioTile"};
template <int N>
uint8_t rec_Surface(void* self, uint32_t surface) {
    std::string mark;
    long long v = qnext(g_pre.surfaceQ, 0, mark);
    out(std::string("SurfaceInfos_c::") + kSurfaceNames[N] + "(" +
        tagPtr(self) + "," + unum(surface) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
uint8_t rec_Prob(float p) {
    std::string mark;
    long long v = qnext(g_pre.probQ, 1, mark);
    out("CAEAudioUtility::ResolveProbability(" + fnum(p) + ")->" +
        num(v) + mark);
    return (uint8_t)v;
}
int32_t rec_Random(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = qnext(g_pre.randomQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) + "," +
        num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
// Model Initialise: menulis field CAESound dari argumennya.
void rec_SoundInit(void* self, int16_t bank, int16_t sound,
                   void* entity, Vec3 pos, float volume,
                   float rollOff, float frequency, float doppler,
                   uint8_t frameDelay, uint16_t environment,
                   float freqVar, int16_t playTime) {
    out("CAESound::Initialise(" + tagStack(self) + ",bank=" +
        num(bank) + ",sound=" + num(sound) + ",ent=" +
        tagPtr(entity) + ",pos=" + vnum3(pos) +
        ",vol=" + fnum(volume) + ",roll=" + fnum(rollOff) +
        ",freq=" + fnum(frequency) + ",dopp=" + fnum(doppler) +
        ",delay=" + unum(frameDelay) + ",env=" + unum(environment) +
        ",var=" + fnum(freqVar) + ",play=" + num(playTime) + ")");
    wr<int16_t>(self, 0x00, bank);
    wr<int16_t>(self, 0x02, sound);
    wr<void*>(self, 0x08, entity);
    wr<void*>(self, 0x10, nullptr);
    wr<int32_t>(self, 0x18, -1);
    wr<float>(self, 0x1C, -1.0f);
    wr<float>(self, 0x20, volume);
    wr<float>(self, 0x24, rollOff);
    wr<float>(self, 0x28, frequency);
    wr<float>(self, 0x2C, freqVar);
    wr<float>(self, 0x30, pos.x);
    wr<float>(self, 0x34, pos.y);
    wr<float>(self, 0x38, pos.z);
    wr<float>(self, 0x5C, doppler);
    wr<uint8_t>(self, 0x60, frameDelay);
    wr<uint16_t>(self, 0x62, environment);
    wr<int16_t>(self, 0x68, playTime);
}
void* rec_RequestSound(void* mgr, void* sound) {
    out("CAESoundManager::RequestNewSound(" + tagPtr(mgr) + "," +
        tagStack(sound) + ",bank=" + num(rd<int16_t>(sound, 0x00)) +
        ",sound=" + num(rd<int16_t>(sound, 0x02)) + ",ent=" +
        tagPtr(rd<void*>(sound, 0x08)) + ",phys=" +
        tagPtr(rd<void*>(sound, 0x10)) + ",event=" +
        num(rd<int32_t>(sound, 0x18)) + ",client=" +
        fnum(rd<float>(sound, 0x1C)) + ",vol=" +
        fnum(rd<float>(sound, 0x20)) + ",roll=" +
        fnum(rd<float>(sound, 0x24)) + ",freq=" +
        fnum(rd<float>(sound, 0x28)) + ",var=" +
        fnum(rd<float>(sound, 0x2C)) + ",pos=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const unsigned char*>(sound) + 0x30)) +
        ",delay=" + unum(rd<uint8_t>(sound, 0x60)) + ",env=" +
        unum(rd<uint16_t>(sound, 0x62)) + ",play=" +
        num(rd<int16_t>(sound, 0x68)) + ")->" + tagStack(sound));
    return sound;
}
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankQ, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
int16_t rec_PlayingForEntity(void* self, int16_t event,
                             void* entity) {
    std::string mark;
    long long v = qnext(g_pre.playingQ, 0, mark);
    out("CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(" +
        tagPtr(self) + "," + num(event) + "," + tagPtr(entity) +
        ")->" + num(v) + mark);
    return (int16_t)v;
}
// Static channel / OAL.
void rec_OalRelease(void* self) {
    out("OALBase::Release(" + tagPtr(self) + ")");
}
void* rec_OpNew(unsigned long size) {
    Fixture& F = g_fix[g_side];
    std::memset(F.oalNew, 0x5A, sizeof F.oalNew);
    out("operator new(" + unum(size) + ")->OALNEW");
    return F.oalNew;
}
void rec_OalCtor(void* self) {
    wr<uint32_t>(self, 0x0C, 55); // sourceId preset
    wr<uint32_t>(self, 0x30, 999); // posOffset pola awal
    out("OALSource::OALSource(" + tagPtr(self) + ",sourceId=55)");
}
void* rec_Malloc(unsigned long size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.allocOff + 15) & ~15;
    void* ret = F.allocArena + off;
    std::memset(ret, 0x5A, size);
    F.allocOff = off + (int32_t)size;
    out("malloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_Free(void* p) { out("free(" + tagPtr(p) + ")"); }
void rec_OalSetData(void* self, void* data, uint32_t size,
                    uint32_t frequency, uint32_t channels) {
    const unsigned char* b = static_cast<const unsigned char*>(data);
    unsigned long long sum = 0;
    for (uint32_t i = 0; i < size; ++i) sum += b[i];
    auto hexAt = [&](uint32_t at) {
        std::string h;
        for (uint32_t i = 0; i < 8 && at + i < size; ++i) {
            char buf[4];
            std::snprintf(buf, sizeof buf, "%02x", b[at + i]);
            h += buf;
        }
        return h;
    };
    out("OALSource::SetData(" + tagPtr(self) + "," + tagPtr(data) +
        ",size=" + unum(size) + ",freq=" + unum(frequency) +
        ",chan=" + unum(channels) + ",sum=" + unum(sum) +
        ",head=" + hexAt(0) + ",tail=" +
        hexAt(size >= 8 ? size - 8 : 0) + ")");
}
void rec_OalObtain(void* self) {
    out("OALSource::ObtainSource(" + tagPtr(self) + ",sourceId=" +
        unum(rd<uint32_t>(self, 0x0C)) + ")");
}
void rec_AlSourcei(uint32_t source, int32_t param, int32_t value) {
    out("alSourcei(" + unum(source) + ",0x" +
        [&] {
            char buf[16];
            std::snprintf(buf, sizeof buf, "%x", (uint32_t)param);
            return std::string(buf);
        }() +
        "," + num(value) + ")");
}
void rec_OalSetVolume(void* self, float volume) {
    out("OALSource::SetVolume(" + tagPtr(self) + "," +
        fnum(volume) + ")");
}
int16_t rec_ConvertMs(void* self, uint32_t bytes) {
    std::string mark;
    long long v = qnext(g_pre.convertQ, 1234, mark);
    out("CAEAudioChannel::ConvertFromBytesToMS(" + tagPtr(self) +
        "," + unum(bytes) + ")->" + num(v) + mark);
    return (int16_t)v;
}
// Camera val / seeder Open+Close.
void* rec_ImageCreate(int32_t w, int32_t h, int32_t depth) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.imagePick, 1, mark);
    void* ret = (pick >= 1 && pick <= 4)
                    ? (void*)F.imageObjs[pick - 1]
                    : nullptr;
    if (ret) {
        wr<int32_t>(ret, 0x04, w);
        wr<int32_t>(ret, 0x08, h);
        wr<int32_t>(ret, 0x0C, depth);
        wr<int32_t>(ret, 0x10, 0);
        wr<void*>(ret, 0x18, nullptr);
    }
    out("RwImageCreate(" + num(w) + "," + num(h) + "," + num(depth) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_FindFormat(void* image, int32_t type, int32_t* w,
                       int32_t* h, int32_t* depth, int32_t* flags) {
    *w = g_pre.fmtW;
    *h = g_pre.fmtH;
    *depth = g_pre.fmtDepth;
    *flags = g_pre.fmtFlags;
    out("RwImageFindRasterFormat(" + tagPtr(image) + "," + num(type) +
        ",img=" + num(rd<int32_t>(image, 0x04)) + "x" +
        num(rd<int32_t>(image, 0x08)) + "x" +
        num(rd<int32_t>(image, 0x0C)) + ",stride=" +
        num(rd<int32_t>(image, 0x10)) + ",cpPixels=" +
        std::string(rd<void*>(image, 0x18) ? "nonnull" : "null") +
        ")->" + num(*w) + "x" + num(*h) + "x" + num(*depth) +
        ",flags=" + num(*flags));
    return 1;
}
void* rec_AllocPixels(void* image) {
    std::string mark;
    long long v = qnext(g_pre.allocPixQ, 1, mark);
    out("RwImageAllocatePixels(" + tagPtr(image) + ")->" +
        std::string(v ? tagPtr(image) : "null") + mark);
    return v ? image : nullptr;
}
void* rec_ImageCopy(void* dst, const void* src) {
    out("RwImageCopy(" + tagPtr(dst) + "," + tagPtr(src) + ")->" +
        tagPtr(dst));
    return dst;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")->1");
    return 1;
}
void* rec_ImageResample(void* dst, const void* src) {
    out("RwImageResample(" + tagPtr(dst) + "," + tagPtr(src) +
        ")->" + tagPtr(dst));
    return dst;
}
void* rec_ImageGamma(void* image) {
    out("RwImageGammaCorrect(" + tagPtr(image) + ")->" +
        tagPtr(image));
    return image;
}
void* rec_RasterCreate(int32_t w, int32_t h, int32_t depth,
                       int32_t flags) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.rasterPick, 1, mark);
    void* ret = pick ? (void*)F.rasterObj : nullptr;
    if (ret) {
        wr<int32_t>(ret, 0x18, w);
        wr<int32_t>(ret, 0x1C, h);
    }
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," + num(depth) +
        "," + num(flags) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_RasterSetFromImage(void* raster, void* image) {
    out("RwRasterSetFromImage(" + tagPtr(raster) + "," +
        tagPtr(image) + ")->" + tagPtr(raster));
    return raster;
}
int32_t rec_RasterDestroy(void* raster) {
    out("RwRasterDestroy(" + tagPtr(raster) + ")->1");
    return 1;
}
void* rec_RasterGetOffset(void* raster, int16_t* x, int16_t* y) {
    *x = (int16_t)g_pre.offsetX;
    *y = (int16_t)g_pre.offsetY;
    out("RwRasterGetOffset(" + tagPtr(raster) + ")->(" +
        num(g_pre.offsetX) + "," + num(g_pre.offsetY) + ")");
    return raster;
}
float rec_NearZ() {
    out("RwIm2DGetNearScreenZ()->" + fnum(g_pre.nearZ));
    return g_pre.nearZ;
}
int32_t rec_RenderStateGet(int32_t state, void* outPtr) {
    Fixture& F = g_fix[g_side];
    if (state == 1) {
        wr<void*>(outPtr, 0, F.other2);
        out("RwRenderStateGet(1)->OTHER2");
    } else {
        int32_t v = state == 20 ? -254 : state * 10 + 3;
        wr<int32_t>(outPtr, 0, v);
        out("RwRenderStateGet(" + num(state) + ")->" + num(v));
    }
    return 1;
}
int32_t rec_RenderStateSet(int32_t state, void* value) {
    std::string v = tagPtr(value);
    if (v == "BADPTR") v = num((long long)(intptr_t)value);
    out("RwRenderStateSet(" + num(state) + "," + v + ")->1");
    return 1;
}
int32_t rec_Im2DRenderPrim(int32_t type, void* verts, int32_t n) {
    std::string s = "RwIm2DRenderPrimitive(" + num(type) + ",verts=";
    for (int32_t i = 0; i < n; ++i) {
        const unsigned char* v =
            static_cast<const unsigned char*>(verts) + i * 0x1C;
        char buf[16];
        std::snprintf(buf, sizeof buf, "%08x", rd<uint32_t>(v, 0x10));
        s += "(" + fnum(rd<float>(v, 0x00)) + "," +
             fnum(rd<float>(v, 0x04)) + "," +
             fnum(rd<float>(v, 0x08)) + "," +
             fnum(rd<float>(v, 0x0C)) + "/" + buf + "," +
             fnum(rd<float>(v, 0x14)) + "," +
             (i < 3 ? fnum(rd<float>(v, 0x18))
                    : std::string("t3-uninit")) +
             ");";
    }
    out(s + "," + num(n) + ")->1");
    return 1;
}
// Handler ped (sink di seberang dispatcher).
void rec_Footstep(void* self, int32_t event, float volume,
                  float frequency, uint8_t surface) {
    out("HandleFootstepEvent(" + tagPtr(self) + "," + num(event) +
        "," + fnum(volume) + "," + fnum(frequency) + "," +
        unum(surface) + ")");
}
void rec_Skate(void* self, int32_t event, float volume,
               float frequency) {
    out("HandleSkateEvent(" + tagPtr(self) + "," + num(event) + "," +
        fnum(volume) + "," + fnum(frequency) + ")");
}
void rec_Landing(void* self, int32_t event) {
    out("HandleLandingEvent(" + tagPtr(self) + "," + num(event) +
        ")");
}
void rec_Swing(void* self, int32_t event, int32_t weaponEvent,
               uint32_t delay) {
    out("HandlePedSwing(" + tagPtr(self) + "," + num(event) + "," +
        num(weaponEvent) + "," + unum(delay) + ")");
}
void rec_Hit(void* self, int32_t event, void* physical,
             uint8_t surface, float volume, uint32_t delay) {
    out("HandlePedHit(" + tagPtr(self) + "," + num(event) + "," +
        tagPtr(physical) + "," + unum(surface) + "," + fnum(volume) +
        "," + unum(delay) + ")");
}
void rec_Jacked(void* self, int32_t event) {
    out("HandlePedJacked(" + tagPtr(self) + "," + num(event) + ")");
}
void rec_SwimSplash(void* self, int32_t event) {
    out("HandleSwimSplash(" + tagPtr(self) + "," + num(event) + ")");
}
void rec_SwimWake(void* self, int32_t event) {
    out("HandleSwimWake(" + tagPtr(self) + "," + num(event) + ")");
}
// Clump stream.
void* rec_ClumpCreate() {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.clumpPick, 1, mark);
    void* ret = pick ? (void*)F.clumpObj : nullptr;
    out("RpClumpCreate()->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_FindChunk(void* stream, uint32_t type, uint32_t* length,
                      uint32_t* version) {
    std::string mark;
    long long v = qnext(g_pre.findChunk, 1, mark);
    long long len = qnext(g_pre.chunkLen, 12, mark);
    if (length) *length = (uint32_t)len;
    if (version) *version = 0x1234;
    out("RwStreamFindChunk(" + tagPtr(stream) + "," + unum(type) +
        ",len=" + (length ? num(len) : std::string("null")) +
        ",ver=" + (version ? "0x1234" : "null") + ")->" + num(v) +
        mark);
    return (int32_t)v;
}
uint32_t rec_StreamRead(void* stream, void* dst, uint32_t len) {
    std::string mark;
    std::string bytes;
    if (g_pre.chunkIdx < g_pre.chunks.size()) {
        bytes = g_pre.chunks[g_pre.chunkIdx++];
    } else {
        mark = ":EMPTY";
    }
    long long retPick = qnext(g_pre.readRet, -1, mark);
    uint32_t ret = retPick < 0 ? len : (uint32_t)retPick;
    size_t n = bytes.size();
    if (n > len) n = len;
    if (n) std::memcpy(dst, bytes.data(), n);
    std::string hex;
    for (size_t i = 0; i < bytes.size(); ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x",
                      (unsigned char)bytes[i]);
        hex += buf;
    }
    out("RwStreamRead(" + tagPtr(stream) + "," + tagStack(dst) +
        "," + unum(len) + ",bytes=" + hex + ")->" + unum(ret) +
        mark);
    return ret;
}
int32_t rec_FrameListRead(void* stream, void* list) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.frameListResult, 1, mark);
    wr<void*>(list, 0x00, F.framePtrs);
    wr<int32_t>(list, 0x08, g_pre.frameNum);
    out("rwFrameListStreamRead(" + tagPtr(stream) + "," +
        tagStack(list) + ",frames=FRAMEPTRS,num=" +
        num(g_pre.frameNum) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_FrameListDeinit(void* list) {
    out("rwFrameListDeinitialize(" + tagStack(list) + ",frames=" +
        tagPtr(rd<void*>(list, 0x00)) + ",num=" +
        num(rd<int32_t>(list, 0x08)) + ")");
}
void* rec_MemMalloc(unsigned long size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.clumpOff + 15) & ~15;
    void* ret = F.clumpArena + off;
    std::memset(ret, 0x5A, size);
    F.clumpOff = off + (int32_t)size;
    out("CMemoryMgr::Malloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_MemFree(void* p) {
    out("CMemoryMgr::Free(" + tagPtr(p) + ")");
}
void* rec_GeomStreamRead(void* stream) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.geomPick, 1, mark);
    void* ret = (pick >= 1 && pick <= 6)
                    ? (void*)F.geomObjs[pick - 1]
                    : nullptr;
    out("RpGeometryStreamRead(" + tagPtr(stream) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_GeomDestroy(void* geom) {
    out("RpGeometryDestroy(" + tagPtr(geom) + ")->1");
    return 1;
}
int32_t rec_ClumpDestroy(void* clump) {
    out("RpClumpDestroy(" + tagPtr(clump) + ",parent=" +
        tagPtr(rd<void*>(clump, 0x08)) + ")->1");
    return 1;
}
void* rec_ClumpAddAtomic(void* clump, void* atomic) {
    out("RpClumpAddAtomic(" + tagPtr(clump) + "," +
        tagPtr(atomic) + ",flags=" +
        unum(rd<uint8_t>(atomic, 0x02)) + ")->" + tagPtr(clump));
    return clump;
}
void* rec_AtomicCreate() {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.atomicPick, 1, mark);
    void* ret = (pick >= 1 && pick <= 4)
                    ? (void*)F.atomicObjs[pick - 1]
                    : nullptr;
    out("RpAtomicCreate()->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_AtomicDestroy(void* atomic) {
    out("RpAtomicDestroy(" + tagPtr(atomic) + ")->1");
    return 1;
}
void* rec_AtomicSetFrame(void* atomic, void* frame) {
    out("RpAtomicSetFrame(" + tagPtr(atomic) + "," +
        tagPtr(frame) + ")->" + tagPtr(atomic));
    return atomic;
}
void* rec_AtomicSetGeometry(void* atomic, void* geom,
                            uint32_t flags) {
    out("RpAtomicSetGeometry(" + tagPtr(atomic) + "," +
        tagPtr(geom) + "," + unum(flags) + ")->" +
        tagPtr(atomic));
    return atomic;
}
// Crosshair.
int32_t rec_SteerLR(void* self) {
    std::string mark;
    long long v = qnext(g_pre.steerLR, 0, mark);
    out("CPad::GetSteeringLeftRight(" + tagPtr(self) + ")->" +
        num(v) + mark);
    return (int32_t)v;
}
int32_t rec_SteerUD(void* self) {
    std::string mark;
    long long v = qnext(g_pre.steerUD, 0, mark);
    out("CPad::GetSteeringUpDown(" + tagPtr(self) + ")->" + num(v) +
        mark);
    return (int32_t)v;
}
int32_t rec_CarGun(void* self, bool a, bool b) {
    std::string mark;
    long long v = qnext(g_pre.carGunQ, 0, mark);
    out("CPad::GetCarGunFired(" + tagPtr(self) + "," +
        num(a ? 1 : 0) + "," + num(b ? 1 : 0) + ")->" + num(v) +
        mark);
    return (int32_t)v;
}
void rec_CamShake(void* camera, float amount) {
    out("CamShakeNoPos(" + tagPtr(camera) + "," + fnum(amount) +
        ")");
}
float rec_FindFOV(void* self) {
    std::string mark;
    float v = g_pre.fovQ.next(70.0f, mark);
    out("CCamera::FindCamFOV(" + tagPtr(self) + ")->" + fnum(v) +
        mark);
    return v;
}
void rec_WeaponCtor(void* self, int32_t type, int32_t ammo) {
    std::memset(self, 0x5A, 0x40);
    out("CWeapon::CWeapon(" + tagStack(self) + "," + num(type) +
        "," + num(ammo) + ")");
}
bool rec_FireInstantHit(void* self, void* ped, Vec3* origin,
                        Vec3* muzzle, void* entity, Vec3* target,
                        Vec3* extra, bool a, bool b) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.fireRet, 1, mark);
    out("CWeapon::FireInstantHit(" + tagStack(self) + "," +
        tagPtr(ped) + ",origin=" + tagStack(origin) + vnum3(*origin) +
        ",muzzle=" + tagStack(muzzle) + vnum3(*muzzle) + ",ent=" +
        tagPtr(entity) + ",target=" + tagStack(target) +
        vnum3(*target) + ",extra=" + tagPtr(extra) + "," +
        num(a ? 1 : 0) + "," + num(b ? 1 : 0) + ",pedFlags=0x" +
        [&] {
            char buf[32];
            std::snprintf(buf, sizeof buf, "%llx",
                          (unsigned long long)rd<uint64_t>(ped, 0x584));
            return std::string(buf);
        }() +
        ")->" + num(v) + mark);
    if (g_pre.swapPed) {
        // Tukar ped aktif + nyalakan flag aim di ped baru:
        // restore sesudah tembak harus membaca ulang Players.
        wr<void*>(F.players, 0x00, F.otherPed);
        wr<uint64_t>(F.otherPed, 0x584,
                     rd<uint64_t>(F.otherPed, 0x584) |
                         (1ULL << 57));
        out("  fire menukar Players[0].pPed->OTHERPED");
    }
    return v != 0;
}
// Ambience.
uint8_t rec_Cutscene(void* self) {
    std::string mark;
    long long v = qnext(g_pre.cutsceneQ, 0, mark);
    out("CAudioEngine::IsCutsceneTrackActive(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_UpdateAmbience(void* self) {
    out("CAEAmbienceTrackManager::UpdateAmbienceTrackAndVolume(" +
        tagPtr(self) + ",status=" + num(rd<int32_t>(self, 0x08)) +
        ")");
    if (g_pre.updateMutate) {
        wr<int32_t>(self, 0x08, g_pre.updateStatus);
        wr<int32_t>(self, 0x20, g_pre.updateTrack);
        wr<float>(self, 0x18, g_pre.updateVolume);
        out("  update memutasi status=" + num(g_pre.updateStatus) +
            ",track=" + num(g_pre.updateTrack) + ",vol=" +
            fnum(g_pre.updateVolume));
    }
}
bool rec_PostLoading() {
    std::string mark;
    long long v = qnext(g_pre.postLoadingQ, 0, mark);
    out("IsPostLoading()->" + num(v) + mark);
    return v != 0;
}
void rec_PlayTrack(void* self, uint32_t track, int32_t next,
                   uint32_t offset, int8_t flags, bool a, bool b) {
    out("CAEAudioHardware::PlayTrack(" + tagPtr(self) + "," +
        unum(track) + "," + num(next) + "," + unum(offset) + "," +
        num(flags) + "," + num(a ? 1 : 0) + "," + num(b ? 1 : 0) +
        ")");
}
void rec_StartPlayback(void* self) {
    out("CAEAmbienceTrackManager::StartTrackPlayback(" +
        tagPtr(self) + ")");
}
void rec_CheckPause(void* self) {
    out("CAEAmbienceTrackManager::CheckForPause(" + tagPtr(self) +
        ")");
}
void rec_SetChannelVolume(void* self, int16_t channel,
                          uint16_t sub, float volume, uint8_t a) {
    out("CAEAudioHardware::SetChannelVolume(" + tagPtr(self) + "," +
        num(channel) + "," + unum(sub) + "," + fnum(volume) + "," +
        unum(a) + ")");
}
void rec_StopTrack(void* self) {
    out("CAEAudioHardware::StopTrack(" + tagPtr(self) + ")");
}
void rec_StopSound(void* self, int16_t channel, uint16_t sub) {
    out("CAEAudioHardware::StopSound(" + tagPtr(self) + "," +
        num(channel) + "," + unum(sub) + ")");
}

// ------------------------------------------------------------ seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0x5A, sizeof F);
    // Audio bersama.
    F.eventVolPtr = F.eventVols;
    for (int i = 0; i < 256; ++i) F.eventVols[i] = (int8_t)-20;
    F.eventVols[116] = -11;
    F.eventVols[117] = -12;
    F.eventVols[119] = -13;
    F.eventVols[125] = -14;
    F.eventVols[128] = -15;
    F.timerMs = 10000;
    wr<int16_t>(F.collEnt, 0x216, 2); // m_nLastBulletHitSoundID
    wr<void*>(F.collEnt, 0x10 + 0x10, F.other); // Scratch phys pola
    F.pos = {1.0f, 2.0f, 3.0f};
    // Report: entity model 7, posisi transform.
    wr<int16_t>(F.entity, 0x32, 7);
    wr<void*>(F.entity, 0x18, nullptr);
    wr<float>(F.entity, 0x08, 4.0f);
    wr<float>(F.entity, 0x0C, 5.0f);
    wr<float>(F.entity, 0x10, 6.0f);
    wr<float>(F.entityMat, 0x30, 40.0f);
    wr<float>(F.entityMat, 0x34, 50.0f);
    wr<float>(F.entityMat, 0x38, 60.0f);
    for (int i = 0; i < 512; ++i) F.modelPtrs[i] = F.other;
    F.modelPtrs[7] = F.modelInfo;
    wr<void*>(F.modelInfo, 0x30, F.colHolder);
    wr<void*>(F.colHolder, 0x30, F.colModel);
    wr<int16_t>(F.colModel, 0x00, 0);
    wr<int16_t>(F.colModel, 0x02, 0);
    wr<int16_t>(F.colModel, 0x04, 0);
    wr<void*>(F.colModel, 0x08, F.primA);
    wr<void*>(F.colModel, 0x10, F.primB);
    wr<void*>(F.colModel, 0x28, F.primC);
    F.miGrass = 999;
    // Static channel: tanpa source lama, pola stale jelas.
    wr<void*>(F.channel, 0x08, nullptr);
    wr<uint32_t>(F.channel, 0x10, 111); // total
    wr<uint32_t>(F.channel, 0x18, 222); // bufSize
    wr<float>(F.channel, 0x20, -3.0f);  // vol
    wr<uint8_t>(F.channel, 0x24, 1);    // paused
    wr<uint32_t>(F.channel, 0x28, 8000);
    wr<uint32_t>(F.channel, 0x2C, 9000);
    wr<uint8_t>(F.channel, 0x30, 1);    // looping stale
    wr<uint8_t>(F.channel, 0x33, 1);    // needData stale
    wr<uint32_t>(F.channel, 0x38, 333); // loopStart
    wr<uint32_t>(F.channel, 0x3C, 444); // loopEnd
    wr<uint32_t>(F.channel, 0x40, 555); // slots
    wr<uint32_t>(F.channel, 0x44, 666); // playStart (tak disentuh)
    wr<uint32_t>(F.channel, 0x48, 777); // preLoopTime
    wr<uint32_t>(F.channel, 0x4C, 888); // plOffset
    wr<uint32_t>(F.channel, 0x50, 999); // loopLength stale
    wr<uint16_t>(F.channel, 0x54, 44);  // preLoopSlots
    wr<void*>(F.channel, 0x58, F.other);
    wr<uint16_t>(F.channel, 0x60, 66);
    wr<int16_t>(F.channel, 0x64, 77);
    wr<uint32_t>(F.oalOld, 0x0C, 44);
    F.allocOff = 0;
    F.numChannels = 3;
    for (size_t i = 0; i < sizeof F.dataBuf; ++i)
        F.dataBuf[i] = (unsigned char)(i % 251);
    // Camera val.
    wr<void*>(F.rwCamera, 0x80, F.frameBuf);
    wr<float>(F.rwCamera, 0x90, 0.5f);  // viewWindow.x
    wr<float>(F.rwCamera, 0x94, 0.5f);  // viewWindow.y
    wr<float>(F.rwCamera, 0xA8, 2.0f);  // nearPlane
    wr<int32_t>(F.frameBuf, 0x18, 1000);
    wr<int32_t>(F.frameBuf, 0x1C, 500);
    // Ped event.
    wr<uint8_t>(F.pedEnt, 0x90, 1); // m_bInitialised
    wr<void*>(F.pedEnt, 0xA8, F.parentPed);
    wr<void*>(F.physical, 0x18, nullptr);
    wr<float>(F.physical, 0x08, 7.0f);
    wr<float>(F.physical, 0x0C, 8.0f);
    wr<float>(F.physical, 0x10, 9.0f);
    // Clump.
    wr<uint32_t>(F.streamObj, 0x10, 1000);
    wr<void*>(F.clumpObj, 0x08, F.other);
    for (int i = 0; i < 4; ++i) {
        F.framePtrs[i] = F.frameObjs[i];
        wr<uint8_t>(F.atomicObjs[i], 0x02, 0xEE);
    }
    F.clumpOff = 0;
    // Crosshair.
    wr<uint8_t>(F.crossHair, 0x00, 1);
    wr<float>(F.crossHair, 0x04, 0.0f);
    wr<float>(F.crossHair, 0x08, 0.0f);
    F.timeStep = 1.0f;
    F.aspect = 2.0f;
    wr<int32_t>(F.mobileSettings, 0x268, 0); // InvertLook
    wr<void*>(F.players, 0x00, F.parentPed);
    wr<void*>(F.players + 0x1D8, 0x00, F.otherPed);
    wr<uint64_t>(F.parentPed, 0x584, 0x1234ULL);
    wr<uint64_t>(F.otherPed, 0x584, 0x5678ULL);
    // Kamera: matriks identitas-ish + posisi.
    wr<void*>(F.camera, 0x18, F.camMat);
    wr<float>(F.camera, 0x08, 10.0f);
    wr<float>(F.camera, 0x0C, 20.0f);
    wr<float>(F.camera, 0x10, 30.0f);
    wr<float>(F.camMat, 0x30, 100.0f);
    wr<float>(F.camMat, 0x34, 200.0f);
    wr<float>(F.camMat, 0x38, 300.0f);
    unsigned char* m = F.camera + 0x970; // m_cameraMatrix
    const float basis[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    const int basisOff[12] = {0x00, 0x04, 0x08, 0x0C, 0x10, 0x14,
                              0x18, 0x1C, 0x20, 0x24, 0x28, 0x2C};
    for (int i = 0; i < 12; ++i)
        wr<float>(m, basisOff[i], basis[i]);
    wr<float>(m, 0x30, 11.0f);
    wr<float>(m, 0x34, 22.0f);
    wr<float>(m, 0x38, 33.0f);
    // Ambience.
    std::memset(F.ambience, 0, sizeof F.ambience);
    wr<int32_t>(F.ambience, 0x04, 9);    // hardware handle
    wr<int32_t>(F.ambience, 0x08, 8);    // status idle
    wr<int32_t>(F.ambience, 0x0C, -1);   // special track
    wr<int32_t>(F.ambience, 0x10, -1);   // prev play
    wr<uint32_t>(F.ambience, 0x14, 0);   // prev stop
    wr<float>(F.ambience, 0x18, -6.0f);  // volume
    wr<float>(F.ambience, 0x1C, 1.0f);   // freq scale
    wr<int32_t>(F.ambience, 0x20, 42);   // requested track
    wr<int32_t>(F.ambience, 0x24, -1);   // playing track
    wr<int8_t>(F.ambience, 0x28, 3);     // track flags
    F.menuMgr[0xB9] = 0;
    F.userPause = 0;
    F.codePause = 0;
    F.loadingActive = 0;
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

constexpr uint32_t kM_bullet = 1u << 0;
constexpr uint32_t kM_static = 1u << 1;
constexpr uint32_t kM_report = 1u << 2;
constexpr uint32_t kM_camval = 1u << 3;
constexpr uint32_t kM_ped = 1u << 4;
constexpr uint32_t kM_clump = 1u << 5;
constexpr uint32_t kM_cross = 1u << 6;
constexpr uint32_t kM_amb = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN14SurfaceInfos_c12IsAudioWaterEj", nullptr,
     reinterpret_cast<void*>(&rec_Surface<0>), kM_bullet},
    {"_ZN14SurfaceInfos_c11IsAudioWoodEj", nullptr,
     reinterpret_cast<void*>(&rec_Surface<1>), kM_bullet},
    {"_ZN14SurfaceInfos_c12IsAudioMetalEj", nullptr,
     reinterpret_cast<void*>(&rec_Surface<2>), kM_bullet},
    {"_ZN14SurfaceInfos_c15IsAudioConcreteEj", nullptr,
     reinterpret_cast<void*>(&rec_Surface<3>), kM_bullet},
    {"_ZN14SurfaceInfos_c13IsAudioGravelEj", nullptr,
     reinterpret_cast<void*>(&rec_Surface<4>), kM_bullet},
    {"_ZN14SurfaceInfos_c11IsAudioTileEj", nullptr,
     reinterpret_cast<void*>(&rec_Surface<5>), kM_bullet},
    {"_ZN15CAEAudioUtility18ResolveProbabilityEf", nullptr,
     reinterpret_cast<void*>(&rec_Prob), kM_bullet},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_Random),
     kM_bullet | kM_report | kM_ped | kM_amb},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInit),
     kM_bullet | kM_report | kM_ped},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestSound),
     kM_bullet | kM_report | kM_ped},
    {"_ZN7OALBase7ReleaseEv", nullptr,
     reinterpret_cast<void*>(&rec_OalRelease), kM_static},
    {"_Znwm", nullptr, reinterpret_cast<void*>(&rec_OpNew),
     kM_static},
    {"_ZN9OALSourceC1Ev", "_ZN9OALSourceC2Ev",
     reinterpret_cast<void*>(&rec_OalCtor), kM_static},
    {"malloc", nullptr, reinterpret_cast<void*>(&rec_Malloc),
     kM_static},
    {"free", nullptr, reinterpret_cast<void*>(&rec_Free), kM_static},
    {"_ZN9OALSource7SetDataEPvjjj", nullptr,
     reinterpret_cast<void*>(&rec_OalSetData), kM_static},
    {"_ZN9OALSource12ObtainSourceEv", nullptr,
     reinterpret_cast<void*>(&rec_OalObtain), kM_static},
    {"alSourcei", nullptr, reinterpret_cast<void*>(&rec_AlSourcei),
     kM_static},
    {"_ZN9OALSource9SetVolumeEf", nullptr,
     reinterpret_cast<void*>(&rec_OalSetVolume), kM_static},
    {"_ZN15CAEAudioChannel20ConvertFromBytesToMSEj", nullptr,
     reinterpret_cast<void*>(&rec_ConvertMs), kM_static},
    {"_Z13RwImageCreateiii", nullptr,
     reinterpret_cast<void*>(&rec_ImageCreate), kM_camval},
    {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_", nullptr,
     reinterpret_cast<void*>(&rec_FindFormat), kM_camval},
    {"_Z21RwImageAllocatePixelsP7RwImage", nullptr,
     reinterpret_cast<void*>(&rec_AllocPixels), kM_camval},
    {"_Z11RwImageCopyP7RwImagePKS_", nullptr,
     reinterpret_cast<void*>(&rec_ImageCopy), kM_camval},
    {"_Z14RwImageDestroyP7RwImage", nullptr,
     reinterpret_cast<void*>(&rec_ImageDestroy), kM_camval},
    {"_Z15RwImageResampleP7RwImagePKS_", nullptr,
     reinterpret_cast<void*>(&rec_ImageResample), kM_camval},
    {"_Z19RwImageGammaCorrectP7RwImage", nullptr,
     reinterpret_cast<void*>(&rec_ImageGamma), kM_camval},
    {"_Z14RwRasterCreateiiii", nullptr,
     reinterpret_cast<void*>(&rec_RasterCreate), kM_camval},
    {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage", nullptr,
     reinterpret_cast<void*>(&rec_RasterSetFromImage), kM_camval},
    {"_Z15RwRasterDestroyP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_RasterDestroy), kM_camval},
    {"_Z17RwRasterGetOffsetP8RwRasterPsS1_", nullptr,
     reinterpret_cast<void*>(&rec_RasterGetOffset), kM_camval},
    {"_Z20RwIm2DGetNearScreenZv", nullptr,
     reinterpret_cast<void*>(&rec_NearZ), kM_camval},
    {"_Z16RwRenderStateGet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderStateGet), kM_camval},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderStateSet), kM_camval},
    {"_Z21RwIm2DRenderPrimitive15RwPrimitiveTypeP14RwOpenGLVertexi",
     nullptr, reinterpret_cast<void*>(&rec_Im2DRenderPrim),
     kM_camval},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_ped},
    {"_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity",
     nullptr, reinterpret_cast<void*>(&rec_PlayingForEntity),
     kM_ped},
    {"_ZN17CAEPedAudioEntity19HandleFootstepEventEiffh", nullptr,
     reinterpret_cast<void*>(&rec_Footstep), kM_ped},
    {"_ZN17CAEPedAudioEntity16HandleSkateEventEiff", nullptr,
     reinterpret_cast<void*>(&rec_Skate), kM_ped},
    {"_ZN17CAEPedAudioEntity18HandleLandingEventEi", nullptr,
     reinterpret_cast<void*>(&rec_Landing), kM_ped},
    {"_ZN17CAEPedAudioEntity14HandlePedSwingEiij", nullptr,
     reinterpret_cast<void*>(&rec_Swing), kM_ped},
    {"_ZN17CAEPedAudioEntity12HandlePedHitEiP9CPhysicalhfj",
     nullptr, reinterpret_cast<void*>(&rec_Hit), kM_ped},
    {"_ZN17CAEPedAudioEntity15HandlePedJackedEi", nullptr,
     reinterpret_cast<void*>(&rec_Jacked), kM_ped},
    {"_ZN17CAEPedAudioEntity16HandleSwimSplashEi", nullptr,
     reinterpret_cast<void*>(&rec_SwimSplash), kM_ped},
    {"_ZN17CAEPedAudioEntity14HandleSwimWakeEi", nullptr,
     reinterpret_cast<void*>(&rec_SwimWake), kM_ped},
    {"_Z13RpClumpCreatev", nullptr,
     reinterpret_cast<void*>(&rec_ClumpCreate), kM_clump},
    {"_Z17RwStreamFindChunkP8RwStreamjPjS1_", nullptr,
     reinterpret_cast<void*>(&rec_FindChunk), kM_clump},
    {"_Z12RwStreamReadP8RwStreamPvj", nullptr,
     reinterpret_cast<void*>(&rec_StreamRead), kM_clump},
    {"_Z22_rwFrameListStreamReadP8RwStreamP11rwFrameList", nullptr,
     reinterpret_cast<void*>(&rec_FrameListRead), kM_clump},
    {"_Z24_rwFrameListDeinitializeP11rwFrameList", nullptr,
     reinterpret_cast<void*>(&rec_FrameListDeinit), kM_clump},
    {"_ZN10CMemoryMgr6MallocEm", nullptr,
     reinterpret_cast<void*>(&rec_MemMalloc), kM_clump},
    {"_ZN10CMemoryMgr4FreeEPv", nullptr,
     reinterpret_cast<void*>(&rec_MemFree), kM_clump},
    {"_Z20RpGeometryStreamReadP8RwStream", nullptr,
     reinterpret_cast<void*>(&rec_GeomStreamRead), kM_clump},
    {"_Z17RpGeometryDestroyP10RpGeometry", nullptr,
     reinterpret_cast<void*>(&rec_GeomDestroy), kM_clump},
    {"_Z14RpClumpDestroyP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_ClumpDestroy), kM_clump},
    {"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic", nullptr,
     reinterpret_cast<void*>(&rec_ClumpAddAtomic), kM_clump},
    {"_Z14RpAtomicCreatev", nullptr,
     reinterpret_cast<void*>(&rec_AtomicCreate), kM_clump},
    {"_Z15RpAtomicDestroyP8RpAtomic", nullptr,
     reinterpret_cast<void*>(&rec_AtomicDestroy), kM_clump},
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", nullptr,
     reinterpret_cast<void*>(&rec_AtomicSetFrame), kM_clump},
    {"_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj", nullptr,
     reinterpret_cast<void*>(&rec_AtomicSetGeometry), kM_clump},
    {"_ZN4CPad20GetSteeringLeftRightEv", nullptr,
     reinterpret_cast<void*>(&rec_SteerLR), kM_cross},
    {"_ZN4CPad17GetSteeringUpDownEv", nullptr,
     reinterpret_cast<void*>(&rec_SteerUD), kM_cross},
    {"_ZN4CPad14GetCarGunFiredEbb", nullptr,
     reinterpret_cast<void*>(&rec_CarGun), kM_cross},
    {"_Z13CamShakeNoPosP7CCameraf", nullptr,
     reinterpret_cast<void*>(&rec_CamShake), kM_cross},
    {"_ZN7CCamera10FindCamFOVEv", nullptr,
     reinterpret_cast<void*>(&rec_FindFOV), kM_cross},
    {"_ZN7CWeaponC1E11eWeaponTypei", "_ZN7CWeaponC2E11eWeaponTypei",
     reinterpret_cast<void*>(&rec_WeaponCtor), kM_cross},
    {"_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb",
     nullptr, reinterpret_cast<void*>(&rec_FireInstantHit),
     kM_cross},
    {"_ZN12CAudioEngine21IsCutsceneTrackActiveEv", nullptr,
     reinterpret_cast<void*>(&rec_Cutscene), kM_amb},
    {"_ZN23CAEAmbienceTrackManager28UpdateAmbienceTrackAndVolumeEv",
     nullptr, reinterpret_cast<void*>(&rec_UpdateAmbience), kM_amb},
    {"_Z13IsPostLoadingv", nullptr,
     reinterpret_cast<void*>(&rec_PostLoading), kM_amb},
    {"_ZN16CAEAudioHardware9PlayTrackEjijcbb", nullptr,
     reinterpret_cast<void*>(&rec_PlayTrack), kM_amb},
    {"_ZN23CAEAmbienceTrackManager18StartTrackPlaybackEv", nullptr,
     reinterpret_cast<void*>(&rec_StartPlayback), kM_amb},
    {"_ZN23CAEAmbienceTrackManager13CheckForPauseEv", nullptr,
     reinterpret_cast<void*>(&rec_CheckPause), kM_amb},
    {"_ZN16CAEAudioHardware16SetChannelVolumeEstfh", nullptr,
     reinterpret_cast<void*>(&rec_SetChannelVolume), kM_amb},
    {"_ZN16CAEAudioHardware9StopTrackEv", nullptr,
     reinterpret_cast<void*>(&rec_StopTrack), kM_amb},
    {"_ZN16CAEAudioHardware9StopSoundEst", nullptr,
     reinterpret_cast<void*>(&rec_StopSound), kM_amb},
};

using BulletFn = void (*)(void*, uint8_t, Vec3*, float);
using StaticFn = uint8_t (*)(void*, void*, uint32_t, uint16_t,
                             int16_t, int16_t, uint16_t);
using ReportFn = void (*)(void*, void*);
using CamValFn = void (*)(void*);
using CamOpenFn = void (*)();
using PedFn = void (*)(void*, int32_t, float, float, void*,
                       uint8_t, int32_t, uint32_t);
using ClumpFn = void* (*)(void*);
using CrossFn = void (*)(void*, int32_t, void*);
using AmbFn = void (*)(void*, int32_t);
struct Fns {
    BulletFn bullet[2];
    StaticFn staticCh[2];
    ReportFn report[2];
    CamValFn camval[2];
    CamOpenFn camOpen[2];
    CamOpenFn camClose[2];
    PedFn ped[2];
    ClumpFn clump[2];
    CrossFn cross[2];
    AmbFn amb[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN23CAECollisionAudioEntity27PlayBulletHitCollisionSoundEhR7CVectorf",
                f.bullet[0], f.bullet[1]) ||
        !c.pair("_ZN16CAEStaticChannel12SetAudioDataEPvjtsst",
                f.staticCh[0], f.staticCh[1]) ||
        !c.pair("_ZN23CAECollisionAudioEntity23ReportObjectDestructionEP7CEntity",
                f.report[0], f.report[1]) ||
        !c.pair("_Z18_rwCameraValRenderP8RwCamera", f.camval[0],
                f.camval[1]) ||
        !c.pair("_Z16_rwCameraValOpenv", f.camOpen[0],
                f.camOpen[1]) ||
        !c.pair("_Z17_rwCameraValClosev", f.camClose[0],
                f.camClose[1]) ||
        !c.pair("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij",
                f.ped[0], f.ped[1]) ||
        !c.pair("_Z20RpClumpGtaStreamReadP8RwStream", f.clump[0],
                f.clump[1]) ||
        !c.pair("_ZN16CPlayerCrossHair6UpdateEiP4CPad", f.cross[0],
                f.cross[1]) ||
        !c.pair("_ZN23CAEAmbienceTrackManager7ServiceEi", f.amb[0],
                f.amb[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.bullet[side]);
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
                    (std::string("w82 slot GOT ") +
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
            {"_ZN14CAEAudioEntity21m_pAudioEventVolumesE", nullptr,
             (void*)&F.eventVolPtr, kM_bullet | kM_report | kM_ped},
            {"g_surfaceInfos", nullptr, (void*)F.surfaceInfos,
             kM_bullet},
            {"AESoundManager", nullptr, (void*)F.soundMgr,
             kM_bullet | kM_report | kM_ped},
            {"AEAudioHardware", nullptr, (void*)F.audioHw,
             kM_ped | kM_amb},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_report | kM_amb},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
             (void*)F.modelPtrs, kM_report},
            {"MI_GRASSHOUSE", nullptr, (void*)&F.miGrass, kM_report},
            {"g_numSoundChannelsUsed", nullptr,
             (void*)&F.numChannels, kM_static},
            {"_ZN6CWorld7PlayersE", nullptr, (void*)F.players,
             kM_cross},
            {"_ZN6CTimer12ms_fTimeStepE", nullptr,
             (void*)&F.timeStep, kM_cross},
            {"_ZN14MobileSettings8settingsE", nullptr,
             (void*)F.mobileSettings, kM_cross},
            {"_ZN5CDraw15ms_fAspectRatioE", nullptr,
             (void*)&F.aspect, kM_cross},
            {"TheCamera", nullptr, (void*)F.camera, kM_cross},
            {"AudioEngine", nullptr, (void*)F.audioEng, kM_amb},
            {"FrontEndMenuManager", nullptr, (void*)F.menuMgr,
             kM_amb},
            {"_ZN6CTimer11m_UserPauseE", nullptr,
             (void*)&F.userPause, kM_amb},
            {"_ZN6CTimer11m_CodePauseE", nullptr,
             (void*)&F.codePause, kM_amb},
            {"_ZN14CLoadingScreen9m_bActiveE", nullptr,
             (void*)&F.loadingActive, kM_amb},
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
                    (std::string("w82 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w82 GOT patch sink+global sisa-kecil");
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

} // namespace wave82

// ------------------------------------------------------------- cases
DT_TEST(wave82, w82_bullet_hit,
        "_ZN23CAECollisionAudioEntity27PlayBulletHitCollisionSoundEhR7CVectorf") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_bullet)) return;
    auto run = [&](int side, uint8_t surface, float volume) {
        Fixture& F = g_fix[side];
        f.bullet[side](F.collEnt, surface, &F.pos, volume);
        out("state last=" + num(rd<int16_t>(F.collEnt, 0x216)));
    };
    script(c, {"state last=2"}, {"Initialise", "IsAudio"},
           "w82 bullet surface di atas 194", [&](int side) {
               run(side, 195, 10.0f);
           });
    script(c, {"bank=3,sound=8", "state last=8"}, {"IsAudio"},
           "w82 bullet surface 62 ulangan random", [&](int side) {
               g_pre.randomQ.set({2, 8});
               run(side, 62, 10.0f);
           });
    script(c, {"IsAudioWater", "vol=-6.0000,roll=2.0000"},
           {"IsAudioWood"},
           "w82 bullet water", [&](int side) {
               g_pre.surfaceQ.set({1});
               g_pre.randomQ.set({17});
               run(side, 10, 10.0f);
           });
    script(c, {"IsAudioWood", "sound=20"}, {"IsAudioMetal"},
           "w82 bullet wood", [&](int side) {
               g_pre.surfaceQ.set({0, 1});
               g_pre.randomQ.set({20});
               run(side, 10, 10.0f);
           });
    script(c, {"ResolveProbability(0.5000)->1", "sound=11"}, {},
           "w82 bullet metal prob lolos", [&](int side) {
               g_pre.surfaceQ.set({0, 0, 1});
               g_pre.probQ.set({1});
               g_pre.randomQ.set({11});
               run(side, 10, 0.0f);
           });
    script(c, {"ResolveProbability(0.0000)->0", "sound=5"}, {},
           "w82 bullet metal prob gagal", [&](int side) {
               g_pre.surfaceQ.set({0, 0, 1});
               g_pre.probQ.set({0});
               g_pre.randomQ.set({5});
               run(side, 10, 90.0f);
           });
    script(c, {"IsAudioConcrete", "sound=14"},
           {"IsAudioGravel", "IsAudioTile"},
           "w82 bullet concrete short-circuit", [&](int side) {
               g_pre.surfaceQ.set({0, 0, 0, 1});
               g_pre.randomQ.set({14});
               run(side, 10, 10.0f);
           });
    script(c, {"IsAudioGravel", "sound=13"}, {"IsAudioTile"},
           "w82 bullet gravel", [&](int side) {
               g_pre.surfaceQ.set({0, 0, 0, 0, 1});
               g_pre.randomQ.set({13});
               run(side, 10, 10.0f);
           });
    script(c, {"IsAudioTile", "sound=15"}, {},
           "w82 bullet tile", [&](int side) {
               g_pre.surfaceQ.set({0, 0, 0, 0, 0, 1});
               g_pre.randomQ.set({15});
               run(side, 10, 10.0f);
           });
    script(c, {"sound=3", "state last=3"}, {},
           "w82 bullet default", [&](int side) {
               g_pre.surfaceQ.set({0, 0, 0, 0, 0, 0});
               g_pre.randomQ.set({3});
               run(side, 10, 10.0f);
           });
    script(c, {"state last=2"}, {"Initialise", "RequestNewSound"},
           "w82 bullet random negatif", [&](int side) {
               g_pre.surfaceQ.set({0, 0, 0, 0, 0, 0});
               g_pre.randomQ.set({-4});
               run(side, 10, 10.0f);
           });
}

DT_TEST(wave82, w82_set_audio,
        "_ZN16CAEStaticChannel12SetAudioDataEPvjtsst") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_static)) return;
    auto state = [](Fixture& F) {
        out("state src=" + tagPtr(rd<void*>(F.channel, 0x08)) +
            ",total=" + unum(rd<uint32_t>(F.channel, 0x10)) +
            ",buf=" + unum(rd<uint32_t>(F.channel, 0x18)) +
            ",vol=" + fnum(rd<float>(F.channel, 0x20)) +
            ",paused=" + unum(rd<uint8_t>(F.channel, 0x24)) +
            ",freq=" + unum(rd<uint32_t>(F.channel, 0x28)) + "/" +
            unum(rd<uint32_t>(F.channel, 0x2C)) +
            ",looping=" + unum(rd<uint8_t>(F.channel, 0x30)) +
            ",need=" + unum(rd<uint8_t>(F.channel, 0x33)) +
            ",loopStart=" + unum(rd<uint32_t>(F.channel, 0x38)) +
            ",loopEnd=" + unum(rd<uint32_t>(F.channel, 0x3C)) +
            ",slots=" + unum(rd<uint32_t>(F.channel, 0x40)) +
            ",playStart=" + unum(rd<uint32_t>(F.channel, 0x44)) +
            ",preTime=" + unum(rd<uint32_t>(F.channel, 0x48)) +
            ",plOff=" + unum(rd<uint32_t>(F.channel, 0x4C)) +
            ",loopLen=" + unum(rd<uint32_t>(F.channel, 0x50)) +
            ",preSlots=" + unum(rd<uint16_t>(F.channel, 0x54)) +
            ",data=" + tagPtr(rd<void*>(F.channel, 0x58)) +
            ",soundID=" + unum(rd<uint16_t>(F.channel, 0x60)) +
            ",bankSlot=" + num(rd<int16_t>(F.channel, 0x64)) +
            ",posOff=" + unum(rd<uint32_t>(F.oalNew, 0x30)) +
            ",num=" + num(F.numChannels));
    };
    auto run = [&](int side, uint32_t size, uint16_t bank,
                   int16_t sound, int16_t loop, uint16_t freq) {
        Fixture& F = g_fix[side];
        uint8_t r = f.staticCh[side](F.channel, F.dataBuf, size, bank,
                                     sound, loop, freq);
        out("ret=" + unum(r));
        state(F);
    };
    script(c, {"ret=0", "src=null"}, {"malloc", "Release"},
           "w82 static size nol", [&](int side) {
               run(side, 0, 5, 6, -1, 22050);
           });
    script(c, {"ret=0", "src=OALOLD"}, {"malloc", "Release"},
           "w82 static freq nol source lama utuh", [&](int side) {
               wr<void*>(g_fix[side].channel, 0x08,
                         g_fix[side].oalOld);
               run(side, 100, 5, 6, -1, 0);
           });
    script(c, {"SetData", "size=100", "looping=0", "need=0",
               "soundID=5,bankSlot=6", "num=4"},
           {"ConvertFromBytesToMS"},
           "w82 static non-loop", [&](int side) {
               run(side, 100, 5, 6, -1, 22050);
           });
    script(c, {"looping=1", "loopStart=0", "loopLen=999",
               "need=0", "size=100"},
           {"ConvertFromBytesToMS"},
           "w82 static loopOffset nol loopLength stale",
           [&](int side) { run(side, 100, 5, 6, 0, 22050); });
    script(c, {"size=24080", "slots=301", "preSlots=1",
               "plOff=24000", "need=1", "posOff=24060",
               "ConvertFromBytesToMS(CHANNEL,20)->1234"},
           {},
           "w82 static loop kecil ekspansi", [&](int side) {
               run(side, 100, 5, 6, 10, 22050);
           });
    script(c, {"OALBase::Release(OALOLD)", "num=3",
               "size=36000", "slots=6", "preSlots=5"},
           {},
           "w82 static loop besar source lama dilepas",
           [&](int side) {
               wr<void*>(g_fix[side].channel, 0x08,
                         g_fix[side].oalOld);
               run(side, 30000, 7, 8, 12000, 44100);
           });
    script(c, {"preTime=4294967291"}, {},
           "w82 static convert negatif terpotong", [&](int side) {
               g_pre.convertQ.set({-5});
               run(side, 100, 5, 6, 10, 22050);
           });
}

DT_TEST(wave82, w82_report_dest,
        "_ZN23CAECollisionAudioEntity23ReportObjectDestructionEP7CEntity") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_report)) return;
    auto run = [&](int side, bool nullEntity) {
        Fixture& F = g_fix[side];
        f.report[side](F.collEnt, nullEntity ? nullptr : F.entity);
        out("state scratchBank=" +
            num(rd<int16_t>(F.collEnt, 0x10)) +
            ",scratchSound=" + num(rd<int16_t>(F.collEnt, 0x12)));
    };
    script(c, {"state scratchBank="}, {"Initialise"},
           "w82 report entity null", [&](int side) {
               run(side, true);
           });
    script(c, {"bank=2,sound=11", "pos=(4.0000,5.0000,6.0000)",
               "vol=-11.0000,roll=2.0000"},
           {"GetRandomNumberInRange"},
           "w82 report model 344", [&](int side) {
               wr<int16_t>(g_fix[side].entity, 0x32, 344);
               run(side, false);
           });
    script(c, {"sound=56", "sound=17", "event=128",
               "client=10600.0000", "freq=0.0000", "env=4",
               "pos=(40.0000,50.0000,60.0000)"},
           {},
           "w82 report grasshouse dua suara poke", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.entity, 0x32, 999);
               wr<void*>(F.entity, 0x18, F.entityMat);
               g_pre.randomQ.set({17});
               run(side, false);
           });
    script(c, {"state scratchBank="}, {"Initialise"},
           "w82 report col null", [&](int side) {
               wr<void*>(g_fix[side].colHolder, 0x30, nullptr);
               run(side, false);
           });
    script(c, {"state scratchBank="}, {"Initialise"},
           "w82 report primitif kosong", [&](int side) {
               run(side, false);
           });
    script(c, {"sound=11"}, {"GetRandomNumberInRange"},
           "w82 report sphere surface 45", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.colModel, 0x00, 1);
               F.primA[0x10] = 45;
               run(side, false);
           });
    script(c, {"sound=43", "GetRandomNumberInRange(41,44)->43"},
           {},
           "w82 report box surface 42 random", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.colModel, 0x02, 2);
               F.primB[0x18] = 42;
               g_pre.randomQ.set({43});
               run(side, false);
           });
    script(c, {"sound=41"}, {},
           "w82 report tri surface 172", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.colModel, 0x04, 1);
               F.primC[0x0C] = 172;
               g_pre.randomQ.set({41});
               run(side, false);
           });
    script(c, {"state scratchBank="}, {"Initialise"},
           "w82 report surface lain diam", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.colModel, 0x00, 1);
               F.primA[0x10] = 46;
               run(side, false);
           });
    script(c, {"GetRandomNumberInRange(41,44)->-2"},
           {"Initialise"},
           "w82 report random negatif", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.colModel, 0x00, 1);
               F.primA[0x10] = 70;
               g_pre.randomQ.set({-2});
               run(side, false);
           });
}

DT_TEST(wave82, w82_camval_render, "_Z18_rwCameraValRenderP8RwCamera") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_camval)) return;
    // Seeder asli tak-diklaim: Close (reset statik) -> Open ->
    // Render -> Close, log seeder ikut dibandingkan.
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        f.camClose[side]();
        f.camOpen[side]();
        f.camval[side](F.rwCamera);
        f.camClose[side]();
    };
    script(c, {"RwImageCreate(128,64,32)",
               "RwRasterCreate(128,64,32,7)",
               "RwRenderStateSet(1,RASTER)",
               "RwIm2DRenderPrimitive(5",
               "RwRenderStateSet(20,4294967042)",
               "RwRasterDestroy(RASTER)"},
           {"RwImageResample", "RwRenderStateSet(2,OTHER2)"},
           "w82 camval ukuran cocok", [&](int side) { run(side); });
    script(c, {"RwImageResample", "RwRasterCreate(64,32,8,7)"},
           {"RwImageCopy"},
           "w82 camval mismatch format depth 8 resample langsung",
           [&](int side) {
               g_pre.fmtW = 64;
               g_pre.fmtH = 32;
               g_pre.fmtDepth = 8;
               g_pre.imagePick.set({1, 2});
               run(side);
           });
    script(c, {"RwImageResample"}, {"RwImageCopy"},
           "w82 camval mismatch depth lain resample langsung",
           [&](int side) {
               g_pre.fmtW = 64;
               g_pre.fmtH = 32;
               g_pre.fmtDepth = 16;
               g_pre.imagePick.set({1, 2});
               run(side);
           });
    script(c, {"RwImageAllocatePixels(IMAGES+0x40)->null",
               "RwImageGammaCorrect(null)",
               "RwRasterSetFromImage(RASTER,null)"},
           {"RwImageResample"},
           "w82 camval alloc gagal image null lanjut",
           [&](int side) {
               g_pre.fmtW = 64;
               g_pre.fmtH = 32;
               g_pre.allocPixQ.set({0});
               g_pre.imagePick.set({1, 2});
               run(side);
           });
    script(c, {"RwRasterCreate(128,64,32,7)->null",
               "RwRenderStateSet(1,null)", "RwIm2DRenderPrimitive(5"},
           {"RwRasterDestroy"},
           "w82 camval raster null tetap render", [&](int side) {
               g_pre.rasterPick.set({0});
               run(side);
           });
    script(c, {"RwRasterGetOffset"}, {"RwIm2DRenderPrimitive"},
           "w82 camval guard framebuffer kecil", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.frameBuf, 0x18, 5);
               wr<int32_t>(F.frameBuf, 0x1C, 500);
               run(side);
           });
    script(c, {"RwRasterGetOffset(FRAMEBUF)->(-16,0)"},
           {"RwIm2DRenderPrimitive"},
           "w82 camval guard offset kiri", [&](int side) {
               g_pre.offsetX = -16;
               run(side);
           });
    script(c, {"RwRasterGetOffset(FRAMEBUF)->(0,-476)"},
           {"RwIm2DRenderPrimitive"},
           "w82 camval guard bawah", [&](int side) {
               g_pre.offsetY = -476;
               run(side);
           });
    script(c, {"RwIm2DRenderPrimitive(5"}, {},
           "w82 camval clamp tinggi fb-48", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.frameBuf, 0x18, 1000);
               wr<int32_t>(F.frameBuf, 0x1C, 100);
               wr<float>(F.rwCamera, 0x90, 2.0f);
               wr<float>(F.rwCamera, 0x94, 0.1f);
               run(side);
           });
}

DT_TEST(wave82, w82_ped_event,
        "_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_ped)) return;
    auto run = [&](int side, int32_t event, bool physical) {
        Fixture& F = g_fix[side];
        f.ped[side](F.pedEnt, event, -2.0f, 1.25f,
                    physical ? F.physical : nullptr, 33, 777, 555);
    };
    script(c, {"state"}, {"Handle", "Initialise"},
           "w82 ped belum init", [&](int side) {
               wr<uint8_t>(g_fix[side].pedEnt, 0x90, 0);
               run(side, 54, true);
               out("state diam");
           });
    script(c, {"state"}, {"Handle", "Initialise"},
           "w82 ped parent null", [&](int side) {
               wr<void*>(g_fix[side].pedEnt, 0xA8, nullptr);
               run(side, 54, true);
               out("state diam");
           });
    script(c, {"HandleFootstepEvent(PEDENT,54,-2.0000,1.2500,33)",
               "HandleSkateEvent(PEDENT,57",
               "HandleLandingEvent(PEDENT,59)",
               "HandlePedSwing(PEDENT,60,777,555)",
               "HandlePedHit(PEDENT,68,PHYSICAL,33,-2.0000,555)",
               "HandlePedJacked(PEDENT,73)",
               "HandleSwimSplash(PEDENT,75)",
               "HandleSwimWake(PEDENT,76)"},
           {"Initialise"},
           "w82 ped dispatch 54 sampai 76", [&](int side) {
               for (int32_t event = 54; event <= 76; ++event)
                   run(side, event, true);
           });
    script(c, {"state"}, {"Handle", "Initialise"},
           "w82 ped event default", [&](int side) {
               run(side, 53, true);
               run(side, 77, true);
               run(side, 118, true);
               run(side, 120, true);
               out("state diam");
           });
    script(c, {"IsSoundBankLoaded(AUDIOHW,39,2)->0"},
           {"Initialise", "AreSounds"},
           "w82 ped 119 bank mati", [&](int side) {
               g_pre.bankQ.set({0});
               run(side, 119, true);
           });
    script(c, {"AreSoundsOfThisEventPlayingForThisEntity(SOUNDMGR,119,PEDENT)->3"},
           {"Initialise"},
           "w82 ped 119 sudah main", [&](int side) {
               g_pre.playingQ.set({3});
               run(side, 119, true);
           });
    script(c, {"bank=2,sound=29", "pos=(7.0000,8.0000,9.0000)",
               "vol=-15.0000,roll=0.7500", "event=119",
               "bank=2,sound=48", "event=121"},
           {},
           "w82 ped 119 physical dua suara", [&](int side) {
               g_pre.playingQ.set({0, 0});
               g_pre.randomQ.set({48});
               run(side, 119, true);
           });
    script(c, {"pos=(0.0000,0.0000,0.0000)", "event=119",
               "AreSoundsOfThisEventPlayingForThisEntity(SOUNDMGR,121,PEDENT)->2"},
           {"event=121,"},
           "w82 ped 119 physical null berhenti cek kedua",
           [&](int side) {
               g_pre.playingQ.set({0, 2});
               run(side, 119, false);
           });
}

DT_TEST(wave82, w82_clump_read, "_Z20RpClumpGtaStreamReadP8RwStream") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_clump)) return;
    auto chunk12 = [](int32_t a, int32_t b, int32_t cc) {
        std::string bytes(12, '\0');
        std::memcpy(&bytes[0], &a, 4);
        std::memcpy(&bytes[4], &b, 4);
        std::memcpy(&bytes[8], &cc, 4);
        return bytes;
    };
    auto chunk4 = [](int32_t a) {
        std::string bytes(4, '\0');
        std::memcpy(&bytes[0], &a, 4);
        return bytes;
    };
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        void* r = f.clump[side](F.streamObj);
        out("ret=" + tagPtr(r) + ",parent=" +
            (r ? tagPtr(rd<void*>(r, 0x08)) : std::string("null")));
    };
    script(c, {"ret=null"}, {"RpClumpCreate", "RwStreamRead"},
           "w82 clump chunk awal gagal", [&](int side) {
               g_pre.findChunk.set({0});
               run(side);
           });
    script(c, {"ret=null"}, {"RpClumpCreate"},
           "w82 clump baca info pendek", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0)};
               g_pre.readRet.set({8});
               run(side);
           });
    script(c, {"RpClumpCreate()->null", "ret=null"},
           {"rwFrameListStreamRead"},
           "w82 clump create null", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0)};
               g_pre.clumpPick.set({0});
               run(side);
           });
    script(c, {"ret=null"}, {"rwFrameListStreamRead",
                              "RpClumpDestroy"},
           "w82 clump chunk frame hilang leak", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0)};
               g_pre.findChunk.set({1, 0});
               run(side);
           });
    script(c, {"RpClumpDestroy(CLUMP"}, {"CMemoryMgr::Malloc"},
           "w82 clump frameList gagal", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0)};
               g_pre.frameListResult.set({0});
               run(side);
           });
    script(c, {"rwFrameListDeinitialize", "RpClumpDestroy(CLUMP"},
           {"CMemoryMgr::Malloc"},
           "w82 clump chunk geometri hilang", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0)};
               g_pre.findChunk.set({1, 1, 0});
               run(side);
           });
    script(c, {"rwFrameListDeinitialize"}, {"CMemoryMgr::Malloc"},
           "w82 clump chunk struct geometri hilang",
           [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0)};
               g_pre.findChunk.set({1, 1, 1, 0});
               run(side);
           });
    script(c, {"rwFrameListDeinitialize"}, {"CMemoryMgr::Malloc"},
           "w82 clump numGeoms baca pendek", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(2)};
               g_pre.readRet.set({-1, 2});
               run(side);
           });
    script(c, {"RpAtomicSetGeometry(ATOMICS,GEOMS,0)",
               "RpGeometryDestroy(GEOMS)",
               "RpClumpAddAtomic(CLUMP,ATOMICS,flags=65)",
               "ret=CLUMP,parent=FRAMES"},
           {"CMemoryMgr::Malloc"},
           "w82 clump numGeoms nol geometri inline",
           [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(0),
                               chunk12(1, 0, 0x141)};
               run(side);
           });
    script(c, {"ret=CLUMP,parent=FRAMES"},
           {"CMemoryMgr::Malloc", "RpAtomicCreate"},
           "w82 clump numGeoms negatif tanpa atomic",
           [&](int side) {
               g_pre.chunks = {chunk12(0, 0, 0), chunk4(-3)};
               run(side);
           });
    script(c, {"CMemoryMgr::Malloc(16)", "ret=null"},
           {"RpGeometryStreamRead", "CMemoryMgr::Free"},
           "w82 clump chunk geometri kedua hilang leak",
           [&](int side) {
               g_pre.chunks = {chunk12(0, 0, 0), chunk4(2)};
               g_pre.findChunk.set({1, 1, 1, 1, 1, 0});
               run(side);
           });
    script(c, {"RpGeometryStreamRead(STREAM)->null", "ret=null"},
           {"CMemoryMgr::Free"},
           "w82 clump geometri null leak", [&](int side) {
               g_pre.chunks = {chunk12(0, 0, 0), chunk4(1)};
               g_pre.geomPick.set({0});
               run(side);
           });
    script(c, {"RpGeometryDestroy(GEOMS)", "CMemoryMgr::Free",
               "rwFrameListDeinitialize", "RpClumpDestroy(CLUMP"},
           {"RpAtomicCreate"},
           "w82 clump chunk atomic hilang cleanup", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(1)};
               g_pre.findChunk.set({1, 1, 1, 1, 1, 0});
               run(side);
           });
    script(c, {"RpAtomicCreate()->null", "CMemoryMgr::Free"},
           {"RpClumpAddAtomic"},
           "w82 clump atomic create null cleanup", [&](int side) {
               g_pre.chunks = {chunk12(1, 0, 0), chunk4(1),
                               chunk12(0, 0, 7)};
               g_pre.atomicPick.set({0});
               run(side);
           });
    script(c, {"RpClumpAddAtomic(CLUMP,ATOMICS,flags=66)",
               "RpClumpAddAtomic(CLUMP,ATOMICS+0x80,flags=67)",
               "RpAtomicSetFrame(ATOMICS,FRAMES+0x40)",
               "RpGeometryDestroy(GEOMS)",
               "RpGeometryDestroy(GEOMS+0x40)",
               "ret=CLUMP,parent=FRAMES"},
           {},
           "w82 clump sukses dua geometri dua atomic",
           [&](int side) {
               g_pre.chunks = {chunk12(2, 0, 0), chunk4(2),
                               chunk12(1, 1, 0x142),
                               chunk12(0, 0, 0x243)};
               g_pre.geomPick.set({1, 2});
               g_pre.atomicPick.set({1, 2});
               run(side);
           });
}

DT_TEST(wave82, w82_crosshair, "_ZN16CPlayerCrossHair6UpdateEiP4CPad") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_cross)) return;
    auto state = [](Fixture& F) {
        char buf[96];
        std::snprintf(buf, sizeof buf,
                      "state target=(%.4f,%.4f) parentFlags=0x%llx "
                      "otherFlags=0x%llx player=%s",
                      (double)rd<float>(F.crossHair, 0x04),
                      (double)rd<float>(F.crossHair, 0x08),
                      (unsigned long long)rd<uint64_t>(F.parentPed,
                                                        0x584),
                      (unsigned long long)rd<uint64_t>(F.otherPed,
                                                        0x584),
                      tagPtr(rd<void*>(F.players, 0x00)).c_str());
        out(buf);
    };
    auto run = [&](int side, int32_t index) {
        Fixture& F = g_fix[side];
        f.cross[side](F.crossHair, index, F.pad);
        state(F);
    };
    script(c, {"state target=(0.0000,0.0000)"},
           {"GetSteering", "GetCarGunFired"},
           "w82 cross nonaktif", [&](int side) {
               wr<uint8_t>(g_fix[side].crossHair, 0x00, 0);
               run(side, 0);
           });
    script(c, {"state target=(0.9000,-0.9000)"},
           {"CamShakeNoPos", "FireInstantHit"},
           "w82 cross steering clamp tanpa tembak", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.crossHair, 0x04, 0.8f);
               wr<float>(F.crossHair, 0x08, -0.8f);
               g_pre.steerLR.set({6000});
               g_pre.steerUD.set({-6000});
               run(side, 0);
           });
    script(c, {"state target=(0.1000,0.8000)"}, {"FireInstantHit"},
           "w82 cross invert look", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.crossHair, 0x04, 0.0f);
               wr<float>(F.crossHair, 0x08, 0.5f);
               wr<int32_t>(F.mobileSettings, 0x268, 1);
               F.timeStep = 2.0f;
               g_pre.steerLR.set({150});
               g_pre.steerUD.set({-450});
               run(side, 0);
           });
    script(c, {"state target=(-0.9000,-0.9000)"},
           {"FireInstantHit"},
           "w82 cross NaN ke minus 0.9", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.crossHair, 0x04,
                         std::numeric_limits<float>::quiet_NaN());
               wr<float>(F.crossHair, 0x08,
                         std::numeric_limits<float>::quiet_NaN());
               run(side, 0);
           });
    script(c, {"CamShakeNoPos(CAMERA,0.2000)",
               "CWeapon::CWeapon(STACK,31,5000)",
               "origin=STACK(100.0000,200.0000,300.0000)",
               "FindCamFOV(CAMERA)->70.0000",
               "FindCamFOV(CAMERA)->35.0000"},
           {},
           "w82 cross tembak matriks flag aim set", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint64_t>(F.parentPed, 0x584,
                            0x1234ULL | (1ULL << 57));
               g_pre.carGunQ.set({1});
               g_pre.fovQ.v = {70.0f, 35.0f};
               run(side, 0);
           });
    script(c, {"origin=STACK(10.0000,20.0000,30.0000)",
               "player=PARENTPED"},
           {},
           "w82 cross tembak transform flag aim clear",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.camera, 0x18, nullptr);
               g_pre.carGunQ.set({1});
               run(side, 0);
           });
    script(c, {"fire menukar Players[0].pPed->OTHERPED",
               "player=OTHERPED"},
           {},
           "w82 cross ped ditukar saat tembak restore baca ulang",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint64_t>(F.parentPed, 0x584, 0x1234ULL);
               g_pre.carGunQ.set({1});
               g_pre.swapPed = true;
               run(side, 0);
           });
}

DT_TEST(wave82, w82_ambience,
        "_ZN23CAEAmbienceTrackManager7ServiceEi") {
    using namespace wave82;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_amb)) return;
    auto state = [](Fixture& F) {
        out("state status=" + num(rd<int32_t>(F.ambience, 0x08)) +
            ",special=" + num(rd<int32_t>(F.ambience, 0x0C)) +
            ",prevPlay=" + num(rd<int32_t>(F.ambience, 0x10)) +
            ",prevStop=" + unum(rd<uint32_t>(F.ambience, 0x14)) +
            ",vol=" + fnum(rd<float>(F.ambience, 0x18)) +
            ",track=" + num(rd<int32_t>(F.ambience, 0x20)) +
            ",flags=" + num(rd<int8_t>(F.ambience, 0x28)));
    };
    auto run = [&](int side, int32_t playTime) {
        Fixture& F = g_fix[side];
        f.amb[side](F.ambience, playTime);
        state(F);
    };
    auto setStatus = [](Fixture& F, int32_t status) {
        wr<int32_t>(F.ambience, 0x08, status);
    };
    script(c, {"UpdateAmbienceTrackAndVolume", "state status=8"},
           {"PlayTrack", "StopTrack"},
           "w82 amb gate terbuka status idle", [&](int side) {
               run(side, 0);
           });
    script(c, {"state status=8"},
           {"UpdateAmbienceTrackAndVolume"},
           "w82 amb gate cutscene", [&](int side) {
               g_pre.cutsceneQ.set({1});
               run(side, 0);
           });
    script(c, {"state status=8"},
           {"UpdateAmbienceTrackAndVolume"},
           "w82 amb gate user pause", [&](int side) {
               g_fix[side].userPause = 1;
               run(side, 0);
           });
    script(c, {"state status=8"},
           {"UpdateAmbienceTrackAndVolume"},
           "w82 amb gate menu utama", [&](int side) {
               g_fix[side].menuMgr[0xB9] = 1;
               run(side, 0);
           });
    script(c, {"state status=8"},
           {"UpdateAmbienceTrackAndVolume"},
           "w82 amb gate code pause", [&](int side) {
               g_fix[side].codePause = 1;
               run(side, 0);
           });
    script(c, {"state status=8"},
           {"UpdateAmbienceTrackAndVolume"},
           "w82 amb gate loading", [&](int side) {
               g_fix[side].loadingActive = 1;
               run(side, 0);
           });
    script(c, {"IsPostLoading()->1", "state status=0"},
           {"PlayTrack"},
           "w82 amb status nol post loading", [&](int side) {
               setStatus(g_fix[side], 0);
               g_pre.postLoadingQ.set({1});
               run(side, 0);
           });
    script(c, {"PlayTrack(AUDIOHW,42,-1,0,3,0,0)",
               "state status=1"},
           {"GetRandomNumberInRange"},
           "w82 amb status nol dari awal", [&](int side) {
               Fixture& F = g_fix[side];
               setStatus(F, 0);
               wr<uint8_t>(F.ambience, 0x02, 1);
               run(side, 0);
           });
    script(c, {"GetRandomNumberInRange(0,600000)->123456",
               "PlayTrack(AUDIOHW,42,-1,123456,3,0,0)"},
           {},
           "w82 amb status nol random prev negatif",
           [&](int side) {
               setStatus(g_fix[side], 0);
               g_pre.randomQ.set({123456});
               run(side, 0);
           });
    script(c, {"PlayTrack(AUDIOHW,42,-1,17000,3,0,0)"}, {},
           "w82 amb status nol resume lantai", [&](int side) {
               Fixture& F = g_fix[side];
               setStatus(F, 0);
               wr<int32_t>(F.ambience, 0x10, 10000);
               wr<uint32_t>(F.ambience, 0x14, 0);
               run(side, 0);
           });
    script(c, {"PlayTrack(AUDIOHW,42,-1,30000,3,0,0)"}, {},
           "w82 amb status nol resume lewat lantai", [&](int side) {
               Fixture& F = g_fix[side];
               setStatus(F, 0);
               wr<int32_t>(F.ambience, 0x10, 10000);
               wr<uint32_t>(F.ambience, 0x14, 1000);
               F.timerMs = 21000;
               run(side, 0);
           });
    script(c, {"state status=2"}, {"PlayTrack"},
           "w82 amb status satu playTime minus dua", [&](int side) {
               setStatus(g_fix[side], 1);
               run(side, -2);
           });
    script(c, {"state status=1"}, {"PlayTrack"},
           "w82 amb status satu playTime lain", [&](int side) {
               setStatus(g_fix[side], 1);
               run(side, 500);
           });
    script(c, {"StartTrackPlayback(AMBIENCE)", "state status=3"},
           {},
           "w82 amb status dua start playback", [&](int side) {
               setStatus(g_fix[side], 2);
               run(side, 0);
           });
    script(c, {"CheckForPause(AMBIENCE)",
               "SetChannelVolume(AUDIOHW,9,0,-6.0000,0)",
               "state status=3"},
           {},
           "w82 amb status tiga pause dan volume", [&](int side) {
               setStatus(g_fix[side], 3);
               run(side, 0);
           });
    script(c, {"StopTrack(AUDIOHW)", "prevPlay=-1,prevStop=0",
               "vol=-100.0000", "state status=7"},
           {},
           "w82 amb status empat track special", [&](int side) {
               Fixture& F = g_fix[side];
               setStatus(F, 4);
               wr<int32_t>(F.ambience, 0x0C, 42);
               run(side, 7777);
           });
    script(c, {"prevPlay=7777,prevStop=10000", "state status=7"},
           {},
           "w82 amb status empat track normal", [&](int side) {
               setStatus(g_fix[side], 4);
               run(side, 7777);
           });
    script(c, {"StopSound(AUDIOHW,9,0)", "state status=6"}, {},
           "w82 amb status lima stop sound", [&](int side) {
               setStatus(g_fix[side], 5);
               run(side, 0);
           });
    script(c, {"StopTrack(AUDIOHW)", "state status=7"}, {},
           "w82 amb status enam stop track", [&](int side) {
               setStatus(g_fix[side], 6);
               run(side, 0);
           });
    script(c, {"StopTrack(AUDIOHW)", "state status=7"}, {},
           "w82 amb status tujuh playTime minus tujuh",
           [&](int side) {
               setStatus(g_fix[side], 7);
               run(side, -7);
           });
    script(c, {"state status=8"}, {"StopTrack"},
           "w82 amb status tujuh playTime minus enam",
           [&](int side) {
               setStatus(g_fix[side], 7);
               run(side, -6);
           });
    script(c, {"state status=7"}, {"StopTrack"},
           "w82 amb status tujuh playTime lain", [&](int side) {
               setStatus(g_fix[side], 7);
               run(side, 100);
           });
    script(c, {"state status=99"}, {"PlayTrack", "StopTrack"},
           "w82 amb status default", [&](int side) {
               setStatus(g_fix[side], 99);
               run(side, 0);
           });
    script(c, {"update memutasi status=4",
               "prevPlay=3333,prevStop=10000", "state status=7"},
           {},
           "w82 amb update memutasi status sebelum switch",
           [&](int side) {
               g_pre.updateMutate = true;
               g_pre.updateStatus = 4;
               g_pre.updateTrack = 42;
               g_pre.updateVolume = -9.0f;
               run(side, 3333);
           });
}
