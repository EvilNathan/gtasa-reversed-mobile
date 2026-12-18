// Differential A/B wave 83: upgrade parsial gelombang 53 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 6200 byte:
// CPopulation::LoadCarGroups, CAEStreamThread::Service,
// ReadMetFile, CharsetProcessString,
// CAEWeaponAudioEntity::WeaponFire, CPlaneTrails::Update,
// CAEPedAudioEntity::HandlePedJacked,
// MarkSurroundingEntitiesForCollisionWithTrain).
// HEAD 26a98b8 (wave82), verified 12.636/18.265.
// Ukuran: 728+740+744+752+756+800+836+844 = 6200.
//
// Asal parsial: kandidat wave82 (lima pertama) + sisa
// belum-terklaim jujur berikutnya sesudah yang ditolak
// 760-840 (PlaneTrails 800, HandlePedJacked 836,
// MarkSurrounding 844). Alasan parsialnya sama: file
// CARGRP.DAT + model info hidup (LoadCarGroups), channel
// streaming + decoder MP3 + loader hidup (Service), file
// .met + tabel JMet/font hidup (ReadMetFile), kamera RW +
// raster + deskriptor charset hidup (CharsetProcessString),
// handler suara senjata hidup (WeaponFire), settings/jam/
// corona hidup (PlaneTrails), bank senjata + sound manager
// hidup (HandlePedJacked), dan repeat sectors CWorld hidup
// (MarkSurrounding). Semua alasan itu gugur dengan perekam
// GOT pola wave37-82: 38 sink wajib diganti perekam
// preset/queue/model lewat slot GOT di kedua DSO (kandidat
// nama mangled ledger + awalan "rev_" untuk sisi rev; ctor
// C1/C2 dan dtor D1/D2 dicoba dua-duanya sebagai kandidat
// nama yang sama; semua slot yang ditemukan dipatch) dan 24
// global data dialihkan lewat slot GOT-nya ke storage
// fabrikasi per sisi (m_CarGroups/m_nNumCarsInGroup,
// ForiegnCharFontStart/numOfPunctIndexes/JPNIndexPunct/
// FullWidthSpaceChar/JMet/jCount/JPNUnicodePunct/
// CFont::UsingJapaneseLanguage, RwEngineInstance (variabel
// pointer ke blok fabrikasi berisi kamera fabrikasi),
// CTimer::m_snTimeInMilliseconds, MobileSettings::settings,
// CClock::ms_nGameClockHours, CPlaneTrails::aArray,
// AEAudioHardware/AudioEngine/AESoundManager basis,
// m_pAudioEventVolumes variabel pointer + tabel int8,
// CWorld::ms_aRepeatSectors/ms_nCurrentScanCode, dan
// MI_OBJECTFORMAGNOCRANE1/2/3). Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang hilang
// hanya menggagalkan case terkait. Klaim tetap hanya
// simbol yang dipanggil literal pada cabang pembentuk
// badannya.
//
// Statik tanpa GOT: `space` di CharsetProcessString
// (sekali hideSpace==0, spasi tidak pernah disembunyikan
// lagi) dibuktikan lewat urutan skrip case itu sendiri di
// kedua sisi -- skrip hideSpace==1 pertama (spasi
// dilewati) jalan sebelum skrip hideSpace==0 mana pun, lalu
// hideSpace==1 diulang dan spasi kini digambar; statik
// tiap DSO berevolusi dengan urutan yang sama persis, jadi
// perbedaan statik tidak bisa lulus diam-diam. Decoder MP3
// di Service adalah objek virtual: perekam operator new
// memberi blok arena, perekam ctor CAEMP3Decoder menulis
// vptr fabrikasi yang SEMUA slotnya perekam berbeda nomor
// (argumen hanya dicatat di slot 4 = SetCursor +0x20
// menurut header reversed; slot lain tanpa argumen agar
// register sampah pemanggil tidak masuk log), jadi
// Initialise/GetStreamLengthMs/SetCursor/dtor virtual
// teramati nomor slot + nilai balik queue-nya, dan slot
// yang beda antara orig/rev menggagalkan log. Dtor
// eksplisit decoder juga dipatch sebagai sink GOT D1/D2:
// jalur mana pun yang dipakai tiap sisi (vtable atau
// langsung) tercatat, dan ketidakcocokan jalur adalah
// kegagalan A/B yang jujur, bukan ditutupi. Panggilan
// internal murni/tak-diklaim TIDAK dipatch: TrainHitList
// yang ter-inline di MarkSurrounding (badannya jalan dan
// teramati lewat flag fabrikasi + perekam
// SetIsStatic/AddToMovingList di seberangnya), helper
// PositionOf/EventVolume/WeaponsBankReady ter-inline di
// HandlePedJacked, dan RefreshTrackStatus/MakeDecoder
// ter-inline di Service. Sebaliknya handler
// PlayGunSounds/PlayFlameThrowerSounds/
// PlayMiniGunFireSounds/PlayWeaponLoopSound/
// PlayCameraSound/PlayGoggleSound adalah sink di seberang
// dispatcher WeaponFire yang diklaim: yang dibuktikan file
// ini pemetaan weapon->handler+argumen dan update waktu
// loop-nya, bukan badan handler itu (tidak diklaim dari
// sini). Libc strncmp/strlen/sscanf dan libm sinf/cosf/
// floor yang sama di kedua sisi jalan apa adanya. Tidak
// ada file/model/stream/decoder/kamera/raster/senjata/
// corona/bank/sektor hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi (grup mobil
// 34x23 uint16 + guard, stream thread flag +0x32..0x36/
// track +0x38/start +0x3C/next +0x40/flags +0x44/playTime
// +0x48/length +0x4C/active +0x50/playing +0x54, channel
// m_isSmallStream +0x24088, JMet entri 0x30 Index +0x00/
// unicode +0x04/tu1..tv4 +0x08..0x24/width +0x28/height
// +0x2C, kamera RW frameBuffer +0x80/nearPlane +0xA8,
// raster width +0x18/height +0x1C, vertex Im2D stride
// 0x1C x/y/z/rhw/rgba/s/t, weapon entity waktu loop
// +0x98/+0x9C/+0xA0, settings value +0x10, ped entity
// ScratchSound +0x10/parent +0xA8, CAESound bank +0x00/
// sound +0x02/entity +0x08/physical +0x10/event +0x18/
// client +0x1C/volume +0x20/rolloff +0x24/freq +0x28/var
// +0x2C/pos +0x30/env +0x62, repeat sector stride 0x18
// tiga head list, item train flag +0x64/tipe +0x5A/flag64
// +0x28/model +0x32/noStaticFrames +0xE8). Semantik
// perekam yang memutasi dinyatakan eksplisit: ReadLine
// menyalin baris preset ke buffer pemanggil, GetModelInfo
// menulis *index preset, ctor decoder menulis vptr
// fabrikasi + m_pStream, _rtCharsetAtariFontGet menulis
// deskriptor + rasSize preset, Initialise menulis field
// CAESound dari argumennya (RequestNewSound membaca field
// itu, jadi poke event/client sesudah Initialise
// teramati), RegisterWithPhysicalEntity menulis physical
// +0x10, RegisterPoint boleh memajukan timer fabrikasi
// (baca-ulang angle/corona sesudah RegisterPoint harus
// terlihat), perekam lain hanya mencatat/mengembalikan
// queue preset. Perilaku di seberang sink (file/model/
// decoder/kamera/senjata/corona/bank sungguhan) bukan
// badan fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: baris CARGRP tanpa '\n' di
// ujung (loop konversi membaca melewati NUL ke stack --
// sampah tak deterministik), grup mobil ke-35+ (menulis
// melewati m_CarGroups ke global tetangga asli), dan baris
// .met numerik rusak (sscanf <5 variabel tak terinisialisasi
// masuk entri) -- ketiganya BELUM TERBUKTI oleh file ini.
//
// Ditolak: seluruh daftar hindari wave39-82 tetap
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
// klaim, p2core, ProcObjects, MP3Bank, AEStream sebagai
// klaim selain Service yang dinilai di sini, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision, CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas sebagai klaim/InteriorOffice,
// Events/Main/Entity/Renderer/World sebagai klaim,
// HandObject/PedModelInfo/ClumpLoad/Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/Models/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon/CShadows/
// CPhysical/CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, TexelToColor8888, SecuromStateDisplay,
// gate/skeleton kecil yang sudah ditolak wave61-82 di
// header file-file itu). Pembanding termurah dinilai ulang
// dari ledger sesudah wave82: cluster ini 8/6200 adalah 8
// simbol jujur terkecil berikutnya; yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu: CCheat
// 724, GraphicsThread/CAEVehicleAudioEntity/CPlayerInfo/
// Interior_c 732, mpg123/jpeg 736, CFont 740, CIplStore
// 744, CPhysical/CMirrors 748, CVehicleModelInfo 752,
// CCollision/Interior_c 760, CAEMP3BankLoader/CPhysical/
// InteriorGroup_c 764, CVehicleModelInfo 772,
// CAEPedSpeech/CAEVehicleAudioEntity/Rs 776, CStreaming/Rs
// 784, barstate/Events/CAEVehicleAudioEntity 792,
// RQ rqInit 796, OpenAL opensl 800, DoGameState 800
// (skeleton state-machine: MobileMenu + CPad::UpdatePads +
// nested Init di seberang sink-nya, bukan badan jujur
// seukuran ini), TextureDatabaseRuntime/PlantMgr/jpeg/
// CShadows 804, baintogl/Events/CAEVehicleAudioEntity 808,
// deflate/Main/CGlass 812, CCarCtrl/InteriorOffice/CWeapon
// 820, CCarCtrl 828, ES2Shader/deflate/CStreaming/
// CAEVehicleAudioEntity/jpeg 832, CCollision/CRenderer/
// jpeg 836/840. Berikutnya sesudah cluster ini untuk
// dinilai kejujurannya: CFireManager/InteriorShop 848,
// AND_SystemInitialize 852, CWeapon 852, CObject 856,
// opengl callback/CAEPoliceScannerAudioEntity::
// PlayLoadedDialogue/CAEVehicleAudioEntity/CPhysical/
// CShinyTexts 860, mpg123/CAEVehicleAudioEntity/CPhysical
// 864, nv_load_program/baintogl 868, OpenGLLights/
// CAEVehicleAudioEntity/CSkidmarks 880,
// TextureDatabaseRuntime/CVehicle 888, mpg123/CCam/
// CLoadMonitor::EndFrame/CShadows/CWeapon 896, CStreaming/
// CPathFind/CShadows 900, ProcessEvents/CEntity 908,
// CAECollisionAudioEntity::PlayOneShotCollisionSound/
// Interior_c/WaterCreature_c::Init 912,
// CAEPoliceScannerAudioEntity::Service 920,
// CStats::BuildStatLine 924.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.586 baris / 1.562 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.578 baris / 1.554 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w83_load_car_groups CPopulation::LoadCarGroups
//                       0x56191C
//   w83_stream_service  CAEStreamThread::Service 0x486CFC
//   w83_read_met        ReadMetFile 0x6CB988
//   w83_charset_string  CharsetProcessString 0x28A478
//   w83_weapon_fire     CAEWeaponAudioEntity::WeaponFire
//                       0x497BA4
//   w83_plane_trails    CPlaneTrails::Update 0x6CA174
//   w83_ped_jacked      CAEPedAudioEntity::HandlePedJacked
//                       0x47477C
//   w83_train_mark      MarkSurroundingEntitiesFor
//                       CollisionWithTrain 0x6A26DC
//
// Cakupan cabang:
// - LoadCarGroups: file kosong, komentar/baris kosong
//   dilewati tanpa majukan grup, koma/CR jadi spasi, model
//   tak ditemukan, grup semua-gagal tidak majukan grup,
//   cap 23 token (token ke-24 tak ditanyakan), index
//   negatif/besar terpotong uint16, tab/pagar tengah baris.
// - StreamService: invalid tanpa service, shouldStop
//   menghentikan channel, refresh + small-stream lewat
//   panjang, user-track berhenti sesudah refresh, next=-1
//   decoder sukses cursor modulo/panjang nol, next valid
//   playing sama invalid/tidak, next valid playing beda,
//   decoder gagal dengan/tanpa nextDecoder, nextDecoder
//   gagal playing sama.
// - ReadMetFile: file kosong, header METRICS1/
//   JapaneseFont/RussianFont/awalan bukan-'5' dilewati,
//   baris '5' pengalih dikonsumsi tak terparse, entri
//   unicode/0x3000/>=0x80/punct Jepang nyala+mati, baris
//   pendek menghentikan baca, textureSize nol inf/nan,
//   cap 1800 entri.
// - CharsetProcessString (urutan statik space dijaga):
//   spasi disembunyikan dulu, count nol, clip kiri/atas,
//   clip kanan/bawah, sepenuhnya luar, glyph tinggi +
//   deskriptor/raster/nearPlane lain, hideSpace=0 lalu
//   spasi tak lagi disembunyikan.
// - WeaponFire: physical null, pemetaan semua weapon
//   22..45, weapon tak dikenal, loop flame/spray/ext
//   waktu nol vs bukan nol, timer nol.
// - PlaneTrails: visuals <2, jam 0/6/22/24 jendela corona
//   tiap trail, bit-9 fase Register vs Update, timer
//   dimajukan RegisterPoint (angle+corona baca ulang).
// - HandlePedJacked: bank senjata belum termuat tune
//   aktif/tidak, event 69..73, event default hanya suara
//   ketiga, bank 41 belum termuat, posisi parent inline.
// - TrainMark: satu sektor tiga list, onlyVehicles,
//   scanCode 0xFFFF clear, clamp sektor kosong, entity
//   sendiri dilewati, tipe/flag/model magnocrane cocok
//   dan tidak.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-38 sink wajib + 24 global di
// kedua DSO, nama slot rev-nya, dan jalur dtor decoder
// (vtable vs langsung) belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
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
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave83 {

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
std::string esc(const char* s) {
    std::string r;
    for (const unsigned char* p =
             reinterpret_cast<const unsigned char*>(s);
         *p; ++p) {
        if (*p == '\n') r += "\\n";
        else if (*p == '\r') r += "\\r";
        else if (*p == '\t') r += "\\t";
        else if (*p == '\\') r += "\\\\";
        else if (*p >= 0x20 && *p < 0x7F) r += (char)*p;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", *p);
            r += buf;
        }
    }
    return r;
}

struct Fixture {
    uint16_t carGroups[34][23];
    uint16_t carGuard[64];
    int16_t numCars[34];
    alignas(16) unsigned char streamThread[0x58];
    alignas(16) unsigned char channel[0x24090];
    alignas(16) unsigned char trackLoader[0x40];
    alignas(16) unsigned char allocArena[0x1000];
    int32_t allocOff;
    alignas(16) unsigned char jmet[1800 * 0x30];
    int16_t jpnIndex[9];
    uint16_t jpnUnicode[9];
    int32_t foreignStart;
    int32_t numPunct;
    int32_t fullWidth;
    int32_t jCount;
    uint8_t usingJap;
    void* enginePtr;
    alignas(16) unsigned char engineBlock[0x100];
    alignas(16) unsigned char rwCamera[0xC0];
    alignas(16) unsigned char frameBuf[0x40];
    alignas(16) unsigned char charSet[0x40];
    alignas(16) unsigned char vertices[64 * 0x1C];
    uint16_t indices[64 * 6];
    alignas(16) unsigned char weaponEnt[0xB0];
    alignas(16) unsigned char physical[0x100];
    alignas(16) unsigned char mobileSettings[0x300];
    uint8_t clockHours;
    uint32_t timerMs;
    alignas(16) unsigned char aArray[3 * 0x100];
    alignas(16) unsigned char pedEnt[0x1A8];
    alignas(16) unsigned char parentPed[0x900];
    alignas(16) unsigned char parentMat[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char audioEng[0x40];
    void* eventVolPtr;
    int8_t eventVols[256];
    alignas(16) unsigned char repeatSectors[256 * 0x18];
    uint16_t scanCode;
    uint16_t miCrane[3];
    alignas(16) unsigned char items[8][0x100];
    alignas(16) unsigned char nodes[12][0x10];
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
        {reinterpret_cast<const unsigned char*>(F.carGroups),
         sizeof F.carGroups, "CARGROUPS"},
        {reinterpret_cast<const unsigned char*>(F.numCars),
         sizeof F.numCars, "NUMCARS"},
        {F.streamThread, sizeof F.streamThread, "STREAMTHREAD"},
        {F.channel, sizeof F.channel, "CHANNEL"},
        {F.trackLoader, sizeof F.trackLoader, "TRACKLOADER"},
        {F.allocArena, sizeof F.allocArena, "DEC"},
        {F.jmet, sizeof F.jmet, "JMET"},
        {reinterpret_cast<const unsigned char*>(F.jpnIndex),
         sizeof F.jpnIndex, "JPNINDEX"},
        {F.engineBlock, sizeof F.engineBlock, "ENGINE"},
        {F.rwCamera, sizeof F.rwCamera, "RWCAMERA"},
        {F.frameBuf, sizeof F.frameBuf, "FRAMEBUF"},
        {F.charSet, sizeof F.charSet, "CHARSET"},
        {F.vertices, sizeof F.vertices, "VERTICES"},
        {reinterpret_cast<const unsigned char*>(F.indices),
         sizeof F.indices, "INDICES"},
        {F.weaponEnt, sizeof F.weaponEnt, "WEAPONENT"},
        {F.physical, sizeof F.physical, "PHYSICAL"},
        {F.mobileSettings, sizeof F.mobileSettings, "MOBILE"},
        {F.aArray, sizeof F.aArray, "TRAILS"},
        {F.pedEnt, sizeof F.pedEnt, "PEDENT"},
        {F.parentPed, sizeof F.parentPed, "PARENTPED"},
        {F.parentMat, sizeof F.parentMat, "PARENTMAT"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.audioEng, sizeof F.audioEng, "AUDIOENG"},
        {reinterpret_cast<const unsigned char*>(F.eventVols),
         sizeof F.eventVols, "EVENTVOLS"},
        {F.repeatSectors, sizeof F.repeatSectors, "SECTORS"},
        {F.items[0], sizeof F.items, "ITEMS"},
        {F.nodes[0], sizeof F.nodes, "NODES"},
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
struct Preset {
    std::vector<std::string> lines;
    size_t lineIdx = 0;
    Queue foundQ;
    Queue indexQ;
    Queue bankQ;
    Queue tuneQ;
    Queue randomQ;
    Queue playingQ;
    Queue playTimeQ;
    Queue activeQ;
    Queue lengthQ;
    Queue virtRetQ;
    Queue streamPickQ;
    int32_t descW = 8;
    int32_t descH = 14;
    int32_t descWI = 9;
    int32_t descHI = 15;
    int32_t descCount = 91;
    int32_t descTileW = 14;
    int32_t descTileH = 7;
    int32_t rasSize = 128;
    float nearZ = 0.5f;
    uint32_t timerDelta = 0;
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
// File + model info (LoadCarGroups / ReadMetFile).
void rec_ChangeDir(const char* dir) {
    out("CFileMgr::ChangeDir(\"" + esc(dir) + "\")");
}
unsigned long long rec_OpenFile(const char* name,
                                const char* mode) {
    out("CFileMgr::OpenFile(\"" + esc(name) + "\",\"" +
        esc(mode) + "\")->0x1234");
    return 0x1234ULL;
}
uint8_t rec_ReadLine(unsigned long long file, char* buf,
                     int32_t size) {
    if (g_pre.lineIdx >= g_pre.lines.size()) {
        out("CFileMgr::ReadLine(0x" +
            [&] {
                char b[32];
                std::snprintf(b, sizeof b, "%llx", file);
                return std::string(b);
            }() +
            "," + num(size) + ")->0");
        return 0;
    }
    const std::string& line = g_pre.lines[g_pre.lineIdx++];
    std::strncpy(buf, line.c_str(), (size_t)size - 1);
    buf[size - 1] = '\0';
    out("CFileMgr::ReadLine(0x" +
        [&] {
            char b[32];
            std::snprintf(b, sizeof b, "%llx", file);
            return std::string(b);
        }() +
        "," + num(size) + ")->1:\"" + esc(buf) + "\"");
    return 1;
}
int32_t rec_CloseFile(unsigned long long file) {
    char b[32];
    std::snprintf(b, sizeof b, "%llx", file);
    out("CFileMgr::CloseFile(0x" + std::string(b) + ")->0");
    return 0;
}
void* rec_GetModelInfo(const char* name, int32_t* index) {
    Fixture& F = g_fix[g_side];
    std::string markF, markI;
    long long found = qnext(g_pre.foundQ, 1, markF);
    long long idx = qnext(g_pre.indexQ, 0, markI);
    *index = (int32_t)idx;
    void* ret = found ? (void*)F.other : nullptr;
    out("CModelInfo::GetModelInfo(\"" + esc(name) +
        "\",index=" + num(idx) + markI + ")->" + tagPtr(ret) +
        markF);
    return ret;
}
// Stream thread / channel / decoder.
long rec_UpdatePlayTime(void* self) {
    out("CAEStreamingChannel::UpdatePlayTime(" + tagPtr(self) +
        ")->777");
    return 777;
}
void rec_ChannelStop(void* self) {
    out("CAEStreamingChannel::Stop(" + tagPtr(self) + ")");
}
int32_t rec_GetPlaying(void* self) {
    std::string mark;
    long long v = qnext(g_pre.playingQ, -1, mark);
    out("CAEStreamingChannel::GetPlayingTrackID(" +
        tagPtr(self) + ")->" + num(v) + mark);
    return (int32_t)v;
}
long rec_GetPlayTime(void* self) {
    std::string mark;
    long long v = qnext(g_pre.playTimeQ, 0, mark);
    out("CAEStreamingChannel::GetPlayTime(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (long)v;
}
int32_t rec_GetActive(void* self) {
    std::string mark;
    long long v = qnext(g_pre.activeQ, -1, mark);
    out("CAEStreamingChannel::GetActiveTrackID(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (int32_t)v;
}
long rec_GetLength(void* self) {
    std::string mark;
    long long v = qnext(g_pre.lengthQ, 0, mark);
    out("CAEStreamingChannel::GetLength(" + tagPtr(self) +
        ")->" + num(v) + mark);
    return (long)v;
}
int32_t rec_SetNextStream(void* self, void* decoder) {
    out("CAEStreamingChannel::SetNextStream(" + tagPtr(self) +
        "," + tagPtr(decoder) + ")->0");
    return 0;
}
void rec_SetReady(void* self) {
    out("CAEStreamingChannel::SetReady(" + tagPtr(self) + ")");
}
int32_t rec_PrepareStream(void* self, void* decoder,
                          int8_t flags, bool stopFirst) {
    out("CAEStreamingChannel::PrepareStream(" + tagPtr(self) +
        "," + tagPtr(decoder) + ",flags=" + num(flags) +
        ",stopFirst=" + num(stopFirst ? 1 : 0) + ")->0");
    return 0;
}
void* rec_GetDataStream(void* self, uint32_t trackID) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.streamPickQ, 1, mark);
    void* ret = pick ? (void*)F.other2 : nullptr;
    out("CAEMP3TrackLoader::GetDataStream(" + tagPtr(self) +
        "," + unum(trackID) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_OpNew(unsigned long size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.allocOff + 15) & ~15;
    void* ret = F.allocArena + off;
    std::memset(ret, 0x5A, size);
    F.allocOff = off + (int32_t)size;
    out("operator new(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
template <int N>
long rec_DecoderVirt(void* self, unsigned long arg) {
    std::string mark;
    long long v = qnext(g_pre.virtRetQ, 1, mark);
    std::string line = "DecoderVirt" + num(N) + "(" +
                       tagPtr(self);
    if (N == 4) line += ",arg=" + unum(arg);
    line += ")->" + num(v) + mark;
    out(line);
    return (long)v;
}
alignas(8) static void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&rec_DecoderVirt<0>),
    reinterpret_cast<void*>(&rec_DecoderVirt<1>),
    reinterpret_cast<void*>(&rec_DecoderVirt<2>),
    reinterpret_cast<void*>(&rec_DecoderVirt<3>),
    reinterpret_cast<void*>(&rec_DecoderVirt<4>),
    reinterpret_cast<void*>(&rec_DecoderVirt<5>),
    reinterpret_cast<void*>(&rec_DecoderVirt<6>),
    reinterpret_cast<void*>(&rec_DecoderVirt<7>),
    reinterpret_cast<void*>(&rec_DecoderVirt<8>),
    reinterpret_cast<void*>(&rec_DecoderVirt<9>),
    reinterpret_cast<void*>(&rec_DecoderVirt<10>),
    reinterpret_cast<void*>(&rec_DecoderVirt<11>),
    reinterpret_cast<void*>(&rec_DecoderVirt<12>),
    reinterpret_cast<void*>(&rec_DecoderVirt<13>),
    reinterpret_cast<void*>(&rec_DecoderVirt<14>),
    reinterpret_cast<void*>(&rec_DecoderVirt<15>),
};
// Model ctor decoder: vptr fabrikasi + m_pStream +0x08.
void rec_DecoderCtor(void* self, void* stream, bool enforce) {
    wr<void*>(self, 0x00, (void*)g_fakeVtable);
    wr<void*>(self, 0x08, stream);
    out("CAEMP3Decoder::CAEMP3Decoder(" + tagPtr(self) + "," +
        tagPtr(stream) + "," + num(enforce ? 1 : 0) + ")");
}
void rec_DecoderDtor(void* self) {
    out("CAEMP3Decoder::~CAEMP3Decoder(" + tagPtr(self) + ")");
}
// Charset.
void* rec_AtariFontGet(void* desc, int32_t* rasSize) {
    Fixture& F = g_fix[g_side];
    wr<int32_t>(desc, 0x00, g_pre.descW);
    wr<int32_t>(desc, 0x04, g_pre.descH);
    wr<int32_t>(desc, 0x08, g_pre.descWI);
    wr<int32_t>(desc, 0x0C, g_pre.descHI);
    wr<int32_t>(desc, 0x10, g_pre.descCount);
    wr<int32_t>(desc, 0x14, g_pre.descTileW);
    wr<int32_t>(desc, 0x18, g_pre.descTileH);
    *rasSize = g_pre.rasSize;
    out("_rtCharsetAtariFontGet(" + tagStack(desc) +
        ")->OTHER,desc=" + num(g_pre.descW) + "x" +
        num(g_pre.descH) + "/" + num(g_pre.descWI) + "x" +
        num(g_pre.descHI) + ",count=" + num(g_pre.descCount) +
        ",tile=" + num(g_pre.descTileW) + "x" +
        num(g_pre.descTileH) + ",ras=" + num(g_pre.rasSize));
    return F.other;
}
float rec_NearZ() {
    out("RwIm2DGetNearScreenZ()->" + fnum(g_pre.nearZ));
    return g_pre.nearZ;
}
// Weapon audio dispatcher sink.
void rec_PlayGunSounds(void* self, void* physical, int16_t a,
                       int16_t b, int16_t c, int16_t d,
                       int16_t e, int32_t event, float volOff,
                       float freq, float freq2) {
    out("CAEWeaponAudioEntity::PlayGunSounds(" + tagPtr(self) +
        "," + tagPtr(physical) + "," + num(a) + "," + num(b) +
        "," + num(c) + "," + num(d) + "," + num(e) +
        ",event=" + num(event) + ",volOff=" + fnum(volOff) +
        ",freq=" + fnum(freq) + ",freq2=" + fnum(freq2) + ")");
}
void rec_PlayFlame(void* self, void* physical, int16_t a,
                   int16_t b, int32_t event, float volOff,
                   float freq) {
    out("CAEWeaponAudioEntity::PlayFlameThrowerSounds(" +
        tagPtr(self) + "," + tagPtr(physical) + "," + num(a) +
        "," + num(b) + ",event=" + num(event) +
        ",volOff=" + fnum(volOff) + ",freq=" + fnum(freq) +
        ")");
}
void rec_PlayMiniGun(void* self, void* physical,
                     int32_t event) {
    out("CAEWeaponAudioEntity::PlayMiniGunFireSounds(" +
        tagPtr(self) + "," + tagPtr(physical) +
        ",event=" + num(event) + ")");
}
void rec_PlayLoop(void* self, void* physical, int16_t sound,
                  int32_t event, float volOff, float freq,
                  int32_t loopEvent) {
    out("CAEWeaponAudioEntity::PlayWeaponLoopSound(" +
        tagPtr(self) + "," + tagPtr(physical) + "," +
        num(sound) + ",event=" + num(event) +
        ",volOff=" + fnum(volOff) + ",freq=" + fnum(freq) +
        ",loop=" + num(loopEvent) + ")");
}
void rec_PlayCamera(void* self, void* physical, int32_t event,
                    float volOff) {
    out("CAEWeaponAudioEntity::PlayCameraSound(" +
        tagPtr(self) + "," + tagPtr(physical) +
        ",event=" + num(event) + ",volOff=" + fnum(volOff) +
        ")");
}
void rec_PlayGoggle(void* self, int16_t sound, int32_t event) {
    out("CAEWeaponAudioEntity::PlayGoggleSound(" +
        tagPtr(self) + "," + num(sound) +
        ",event=" + num(event) + ")");
}
// Plane trails.
void rec_RegisterPoint(void* self, Vec3 point) {
    Fixture& F = g_fix[g_side];
    out("CPlaneTrail::RegisterPoint(" + tagPtr(self) + "," +
        vnum3(point) + ")");
    if (g_pre.timerDelta) F.timerMs += g_pre.timerDelta;
}
void rec_RegisterCorona(unsigned long long id, void* entity,
                        uint8_t r, uint8_t g, uint8_t b,
                        uint8_t intensity, Vec3* pos, float size,
                        float range, uint8_t type, uint8_t flare,
                        uint8_t refl, uint8_t los, uint8_t unused,
                        float normalAngle, bool neonFade,
                        float pull, bool faded, float fadeSpeed,
                        bool onlyBelow, bool whiteCore) {
    out("CCoronas::RegisterCorona(id=" + unum(id) + "," +
        tagPtr(entity) + ",rgb=" + unum(r) + "," + unum(g) +
        "," + unum(b) + ",int=" + unum(intensity) + ",pos=" +
        vnum(reinterpret_cast<const float*>(pos)) +
        ",size=" + fnum(size) + ",range=" + fnum(range) +
        ",type=" + unum(type) + ",flare=" + unum(flare) +
        ",refl=" + unum(refl) + ",los=" + unum(los) +
        ",unused=" + unum(unused) +
        ",normal=" + fnum(normalAngle) +
        ",neon=" + num(neonFade ? 1 : 0) +
        ",pull=" + fnum(pull) +
        ",faded=" + num(faded ? 1 : 0) +
        ",fadeSpeed=" + fnum(fadeSpeed) +
        ",onlyBelow=" + num(onlyBelow ? 1 : 0) +
        ",white=" + num(whiteCore ? 1 : 0) + ")");
}
void rec_UpdateCoronaCoors(uint32_t id, Vec3* pos, float range,
                           float normalAngle) {
    out("CCoronas::UpdateCoronaCoors(id=" + unum(id) + ",pos=" +
        vnum(reinterpret_cast<const float*>(pos)) +
        ",range=" + fnum(range) +
        ",normal=" + fnum(normalAngle) + ")");
}
// Ped jacked.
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
int32_t rec_Random(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = qnext(g_pre.randomQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) +
        "," + num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
// Model Initialise: menulis field CAESound dari argumennya.
void rec_SoundInit(void* self, int16_t bank, int16_t sound,
                   void* entity, Vec3 pos, float volume,
                   float rollOff, float frequency, float doppler,
                   uint8_t frameDelay, uint16_t environment,
                   float freqVar, int16_t playTime) {
    out("CAESound::Initialise(" + tagStack(self) +
        ",bank=" + num(bank) + ",sound=" + num(sound) +
        ",ent=" + tagPtr(entity) + ",pos=" + vnum3(pos) +
        ",vol=" + fnum(volume) + ",roll=" + fnum(rollOff) +
        ",freq=" + fnum(frequency) + ",dopp=" + fnum(doppler) +
        ",delay=" + unum(frameDelay) +
        ",env=" + unum(environment) + ",var=" + fnum(freqVar) +
        ",play=" + num(playTime) + ")");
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
void rec_RegisterPhys(void* self, void* entity) {
    out("CAESound::RegisterWithPhysicalEntity(" +
        tagStack(self) + "," + tagPtr(entity) + ")");
    wr<void*>(self, 0x10, entity);
}
void* rec_RequestSound(void* mgr, void* sound) {
    out("CAESoundManager::RequestNewSound(" + tagPtr(mgr) +
        "," + tagStack(sound) +
        ",bank=" + num(rd<int16_t>(sound, 0x00)) +
        ",sound=" + num(rd<int16_t>(sound, 0x02)) +
        ",ent=" + tagPtr(rd<void*>(sound, 0x08)) +
        ",phys=" + tagPtr(rd<void*>(sound, 0x10)) +
        ",event=" + num(rd<int32_t>(sound, 0x18)) +
        ",client=" + fnum(rd<float>(sound, 0x1C)) +
        ",vol=" + fnum(rd<float>(sound, 0x20)) +
        ",roll=" + fnum(rd<float>(sound, 0x24)) +
        ",freq=" + fnum(rd<float>(sound, 0x28)) +
        ",var=" + fnum(rd<float>(sound, 0x2C)) + ",pos=" +
        vnum(reinterpret_cast<const float*>(
            static_cast<const unsigned char*>(sound) + 0x30)) +
        ",env=" + unum(rd<uint16_t>(sound, 0x62)) + ")->" +
        tagStack(sound));
    return sound;
}
// Train mark.
void rec_ClearScanCodes() { out("CWorld::ClearScanCodes()"); }
void rec_SetIsStatic(void* self, bool value) {
    out("CEntity::SetIsStatic(" + tagPtr(self) + "," +
        num(value ? 1 : 0) + ")");
}
void rec_AddMoving(void* self) {
    out("CPhysical::AddToMovingList(" + tagPtr(self) + ")");
}

// ------------------------------------------------------------- seed
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    for (int g = 0; g < 34; ++g) {
        for (int i = 0; i < 23; ++i) F.carGroups[g][i] = 0xAAAA;
        F.numCars[g] = 0x5555;
    }
    for (int i = 0; i < 64; ++i) F.carGuard[i] = 0xBBBB;
    // Stream thread + channel.
    wr<void*>(F.streamThread, 0x20, F.channel);
    wr<void*>(F.streamThread, 0x28, F.trackLoader);
    wr<uint32_t>(F.streamThread, 0x38, 10);  // trackID
    wr<uint32_t>(F.streamThread, 0x3C, 0);   // startOffsetMs
    wr<int32_t>(F.streamThread, 0x40, -1);   // nextTrackID
    wr<int8_t>(F.streamThread, 0x44, 3);     // trackFlags
    wr<int32_t>(F.streamThread, 0x48, -1);   // playTime
    wr<int32_t>(F.streamThread, 0x4C, -2);   // trackLengthMs
    wr<int32_t>(F.streamThread, 0x50, -3);   // activeTrackID
    wr<int32_t>(F.streamThread, 0x54, -4);   // playingTrackID
    F.allocOff = 0;
    // Font metrics.
    for (int i = 0; i < 1800; ++i) {
        unsigned char* e = F.jmet + i * 0x30;
        wr<int32_t>(e, 0x00, 1000 + i); // Index, tak ditulis
        wr<uint16_t>(e, 0x04, 0xEEEE);
        for (int o = 0x08; o <= 0x24; o += 4)
            wr<float>(e, o, -1.0f);
        wr<int32_t>(e, 0x28, -7);
        wr<int32_t>(e, 0x2C, -7);
    }
    const uint16_t punct[9] = {0x3002, 0x0141, 0x3001, 0x3002,
                               0x30FB, 0x300D, 0x003A, 0x003F,
                               0x0029};
    for (int i = 0; i < 9; ++i) {
        F.jpnUnicode[i] = punct[i];
        F.jpnIndex[i] = 777;
    }
    F.foreignStart = 128;
    F.numPunct = 9;
    F.fullWidth = 55;
    F.jCount = 999;
    F.usingJap = 0;
    // Charset kamera/raster.
    F.enginePtr = F.engineBlock;
    wr<void*>(F.engineBlock, 0x00, F.rwCamera);
    wr<void*>(F.rwCamera, 0x80, F.frameBuf);
    wr<float>(F.rwCamera, 0xA8, 2.0f); // nearPlane
    wr<int32_t>(F.frameBuf, 0x18, 100);
    wr<int32_t>(F.frameBuf, 0x1C, 50);
    wr<int32_t>(F.charSet, 0x18, 128);
    wr<int32_t>(F.charSet, 0x1C, 128);
    std::memset(F.vertices, 0xEE, sizeof F.vertices);
    for (int i = 0; i < 64 * 6; ++i) F.indices[i] = 0xEEEE;
    // Plane trails.
    wr<int32_t>(F.mobileSettings, 0x10, 2);
    F.clockHours = 0;
    F.timerMs = 0;
    std::memset(F.aArray, 0x33, sizeof F.aArray);
    // Ped jacked.
    wr<void*>(F.pedEnt, 0xA8, F.parentPed);
    wr<void*>(F.parentPed, 0x18, F.parentMat);
    wr<float>(F.parentPed, 0x08, 1.0f);
    wr<float>(F.parentPed, 0x0C, 2.0f);
    wr<float>(F.parentPed, 0x10, 3.0f);
    wr<float>(F.parentMat, 0x30, 10.0f);
    wr<float>(F.parentMat, 0x34, 20.0f);
    wr<float>(F.parentMat, 0x38, 30.0f);
    F.eventVolPtr = F.eventVols;
    for (int i = 0; i < 256; ++i)
        F.eventVols[i] = (int8_t)((i % 41) - 20);
    // Train mark.
    F.scanCode = 7;
    F.miCrane[0] = 100;
    F.miCrane[1] = 101;
    F.miCrane[2] = 102;
    std::memset(F.other, 0x44, sizeof F.other);
    std::memset(F.other2, 0x55, sizeof F.other2);
}

// ------------------------------------------------------------- dump
void dumpCar(int groups) {
    Fixture& F = g_fix[g_side];
    for (int g = 0; g < groups; ++g) {
        std::string line = "state carGroup" + num(g) + " num=" +
                           num(F.numCars[g]) + " [";
        for (int i = 0; i < 23; ++i) {
            if (i) line += ",";
            line += unum(F.carGroups[g][i]);
        }
        out(line + "]");
    }
    out("state carGuard0=" + unum(F.carGuard[0]));
}
void dumpStream() {
    Fixture& F = g_fix[g_side];
    const unsigned char* t = F.streamThread;
    out("state stream need=" + unum(rd<uint8_t>(t, 0x32)) +
        " user=" + unum(rd<uint8_t>(t, 0x33)) +
        " invalid=" + unum(rd<uint8_t>(t, 0x35)) +
        " shouldStop=" + unum(rd<uint8_t>(t, 0x36)) +
        " track=" + unum(rd<uint32_t>(t, 0x38)) +
        " start=" + unum(rd<uint32_t>(t, 0x3C)) +
        " next=" + num(rd<int32_t>(t, 0x40)) +
        " flags=" + num(rd<int8_t>(t, 0x44)) +
        " playTime=" + num(rd<int32_t>(t, 0x48)) +
        " length=" + num(rd<int32_t>(t, 0x4C)) +
        " active=" + num(rd<int32_t>(t, 0x50)) +
        " playing=" + num(rd<int32_t>(t, 0x54)) +
        " small=" + unum(rd<uint8_t>(F.channel, 0x24088)));
}
void dumpMet(int entries) {
    Fixture& F = g_fix[g_side];
    out("state met foreign=" + num(F.foreignStart) +
        " numPunct=" + num(F.numPunct) +
        " fullWidth=" + num(F.fullWidth) +
        " jCount=" + num(F.jCount) + " jpnIndex=[" +
        num(F.jpnIndex[0]) + "," + num(F.jpnIndex[1]) + "," +
        num(F.jpnIndex[2]) + "]");
    for (int i = 0; i < entries; ++i) {
        const unsigned char* e = F.jmet + i * 0x30;
        out("state jmet" + num(i) +
            " Index=" + num(rd<int32_t>(e, 0x00)) +
            " unicode=" + unum(rd<uint16_t>(e, 0x04)) +
            " tu1=" + fnum(rd<float>(e, 0x08)) +
            " tv1=" + fnum(rd<float>(e, 0x0C)) +
            " tu2=" + fnum(rd<float>(e, 0x10)) +
            " tv2=" + fnum(rd<float>(e, 0x14)) +
            " tu3=" + fnum(rd<float>(e, 0x18)) +
            " tv3=" + fnum(rd<float>(e, 0x1C)) +
            " tu4=" + fnum(rd<float>(e, 0x20)) +
            " tv4=" + fnum(rd<float>(e, 0x24)) +
            " w=" + num(rd<int32_t>(e, 0x28)) +
            " h=" + num(rd<int32_t>(e, 0x2C)));
    }
}
void dumpCharset(int32_t drawn) {
    Fixture& F = g_fix[g_side];
    out("state charset drawn=" + num(drawn));
    for (int32_t i = 0; i < drawn * 4; ++i) {
        const unsigned char* v = F.vertices + i * 0x1C;
        out("state vertex" + num(i) + " x=" +
            fnum(rd<float>(v, 0x00)) +
            " y=" + fnum(rd<float>(v, 0x04)) +
            " z=" + fnum(rd<float>(v, 0x08)) +
            " rhw=" + fnum(rd<float>(v, 0x0C)) +
            " rgba=" + unum(rd<uint8_t>(v, 0x10)) + "," +
            unum(rd<uint8_t>(v, 0x11)) + "," +
            unum(rd<uint8_t>(v, 0x12)) + "," +
            unum(rd<uint8_t>(v, 0x13)) +
            " s=" + fnum(rd<float>(v, 0x14)) +
            " t=" + fnum(rd<float>(v, 0x18)));
    }
    std::string line = "state indices [";
    for (int32_t i = 0; i < drawn * 6; ++i) {
        if (i) line += ",";
        line += unum(F.indices[i]);
    }
    out(line + "]");
}
void dumpWeapon() {
    Fixture& F = g_fix[g_side];
    out("state weapon flameTime=" +
        unum(rd<uint32_t>(F.weaponEnt, 0x98)) +
        " sprayTime=" + unum(rd<uint32_t>(F.weaponEnt, 0x9C)) +
        " extTime=" + unum(rd<uint32_t>(F.weaponEnt, 0xA0)) +
        " timer=" + unum(F.timerMs));
}
void dumpPlane() {
    Fixture& F = g_fix[g_side];
    out("state plane visuals=" +
        num(rd<int32_t>(F.mobileSettings, 0x10)) +
        " hours=" + unum(F.clockHours) +
        " timer=" + unum(F.timerMs) +
        " trail0byte=" + unum(F.aArray[0]));
}
void dumpJacked() {
    Fixture& F = g_fix[g_side];
    const unsigned char* s = F.pedEnt + 0x10;
    out("state jacked parent=" +
        tagPtr(rd<void*>(F.pedEnt, 0xA8)) +
        " scratchBank=" + num(rd<int16_t>(s, 0x00)) +
        " scratchSound=" + num(rd<int16_t>(s, 0x02)) +
        " scratchEvent=" + num(rd<int32_t>(s, 0x18)) +
        " scratchClient=" + fnum(rd<float>(s, 0x1C)));
}
void dumpTrain(int items) {
    Fixture& F = g_fix[g_side];
    out("state train scanCode=" + unum(F.scanCode));
    for (int i = 0; i < items; ++i) {
        const unsigned char* it = F.items[i];
        out("state item" + num(i) + " flags64=" +
            unum(rd<uint64_t>(it, 0x28)) +
            " model=" + num(rd<int16_t>(it, 0x32)) +
            " type=" + unum(rd<uint8_t>(it, 0x5A)) +
            " flags32=0x" +
            [&] {
                char b[16];
                std::snprintf(b, sizeof b, "%x",
                              rd<uint32_t>(it, 0x64));
                return std::string(b);
            }() +
            " noStatic=" + unum(rd<uint8_t>(it, 0xE8)));
    }
}
void seedItem(int idx, uint8_t type, uint64_t flags64,
              int16_t model) {
    Fixture& F = g_fix[g_side];
    unsigned char* it = F.items[idx];
    wr<uint64_t>(it, 0x28, flags64);
    wr<int16_t>(it, 0x32, model);
    wr<uint8_t>(it, 0x5A, type);
    wr<uint32_t>(it, 0x64, 0x10);
    wr<uint8_t>(it, 0xE8, 9);
}
void linkNode(int node, int item, int next) {
    Fixture& F = g_fix[g_side];
    wr<void*>(F.nodes[node], 0x00, F.items[item]);
    wr<void*>(F.nodes[node], 0x08,
              next >= 0 ? (void*)F.nodes[next] : nullptr);
}
void setSectorList(int repeat, int list, int node) {
    Fixture& F = g_fix[g_side];
    wr<void*>(F.repeatSectors + repeat * 0x18, list * 8,
              node >= 0 ? (void*)F.nodes[node] : nullptr);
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

constexpr uint32_t kM_car = 1u << 0;
constexpr uint32_t kM_stream = 1u << 1;
constexpr uint32_t kM_met = 1u << 2;
constexpr uint32_t kM_charset = 1u << 3;
constexpr uint32_t kM_weapon = 1u << 4;
constexpr uint32_t kM_plane = 1u << 5;
constexpr uint32_t kM_jacked = 1u << 6;
constexpr uint32_t kM_train = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN8CFileMgr9ChangeDirEPKc", nullptr,
     reinterpret_cast<void*>(&rec_ChangeDir), kM_car},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr,
     reinterpret_cast<void*>(&rec_OpenFile), kM_car | kM_met},
    {"_ZN8CFileMgr8ReadLineEyPci", nullptr,
     reinterpret_cast<void*>(&rec_ReadLine), kM_car | kM_met},
    {"_ZN8CFileMgr9CloseFileEy", nullptr,
     reinterpret_cast<void*>(&rec_CloseFile), kM_car | kM_met},
    {"_ZN10CModelInfo12GetModelInfoEPKcPi", nullptr,
     reinterpret_cast<void*>(&rec_GetModelInfo), kM_car},
    {"_ZN19CAEStreamingChannel14UpdatePlayTimeEv", nullptr,
     reinterpret_cast<void*>(&rec_UpdatePlayTime), kM_stream},
    {"_ZN19CAEStreamingChannel4StopEv", nullptr,
     reinterpret_cast<void*>(&rec_ChannelStop), kM_stream},
    {"_ZN19CAEStreamingChannel17GetPlayingTrackIDEv", nullptr,
     reinterpret_cast<void*>(&rec_GetPlaying), kM_stream},
    {"_ZN19CAEStreamingChannel11GetPlayTimeEv", nullptr,
     reinterpret_cast<void*>(&rec_GetPlayTime), kM_stream},
    {"_ZN19CAEStreamingChannel16GetActiveTrackIDEv", nullptr,
     reinterpret_cast<void*>(&rec_GetActive), kM_stream},
    {"_ZN19CAEStreamingChannel9GetLengthEv", nullptr,
     reinterpret_cast<void*>(&rec_GetLength), kM_stream},
    {"_ZN19CAEStreamingChannel13SetNextStreamEP19CAEStreamingDecoder",
     nullptr, reinterpret_cast<void*>(&rec_SetNextStream),
     kM_stream},
    {"_ZN19CAEStreamingChannel8SetReadyEv", nullptr,
     reinterpret_cast<void*>(&rec_SetReady), kM_stream},
    {"_ZN19CAEStreamingChannel13PrepareStreamEP19CAEStreamingDecoderab",
     nullptr, reinterpret_cast<void*>(&rec_PrepareStream),
     kM_stream},
    {"_ZN17CAEMP3TrackLoader13GetDataStreamEj", nullptr,
     reinterpret_cast<void*>(&rec_GetDataStream), kM_stream},
    {"_Znwm", nullptr, reinterpret_cast<void*>(&rec_OpNew),
     kM_stream},
    {"_ZN13CAEMP3DecoderC1EP13CAEDataStreamb",
     "_ZN13CAEMP3DecoderC2EP13CAEDataStreamb",
     reinterpret_cast<void*>(&rec_DecoderCtor), kM_stream},
    {"_ZN13CAEMP3DecoderD1Ev", "_ZN13CAEMP3DecoderD2Ev",
     reinterpret_cast<void*>(&rec_DecoderDtor), kM_stream},
    {"_Z22_rtCharsetAtariFontGetP13RtCharsetDescPi", nullptr,
     reinterpret_cast<void*>(&rec_AtariFontGet), kM_charset},
    {"_Z20RwIm2DGetNearScreenZv", nullptr,
     reinterpret_cast<void*>(&rec_NearZ), kM_charset},
    {"_ZN20CAEWeaponAudioEntity13PlayGunSoundsEP9CPhysicalsssssifff",
     nullptr, reinterpret_cast<void*>(&rec_PlayGunSounds),
     kM_weapon},
    {"_ZN20CAEWeaponAudioEntity22PlayFlameThrowerSoundsEP9CPhysicalssiff",
     nullptr, reinterpret_cast<void*>(&rec_PlayFlame), kM_weapon},
    {"_ZN20CAEWeaponAudioEntity21PlayMiniGunFireSoundsEP9CPhysicali",
     nullptr, reinterpret_cast<void*>(&rec_PlayMiniGun),
     kM_weapon},
    {"_ZN20CAEWeaponAudioEntity19PlayWeaponLoopSoundEP9CPhysicalsiffi",
     nullptr, reinterpret_cast<void*>(&rec_PlayLoop), kM_weapon},
    {"_ZN20CAEWeaponAudioEntity15PlayCameraSoundEP9CPhysicalif",
     nullptr, reinterpret_cast<void*>(&rec_PlayCamera),
     kM_weapon},
    {"_ZN20CAEWeaponAudioEntity15PlayGoggleSoundEsi", nullptr,
     reinterpret_cast<void*>(&rec_PlayGoggle), kM_weapon},
    {"_ZN11CPlaneTrail13RegisterPointE7CVector", nullptr,
     reinterpret_cast<void*>(&rec_RegisterPoint), kM_plane},
    {"_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb",
     nullptr, reinterpret_cast<void*>(&rec_RegisterCorona),
     kM_plane},
    {"_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff", nullptr,
     reinterpret_cast<void*>(&rec_UpdateCoronaCoors), kM_plane},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_jacked},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts", nullptr,
     reinterpret_cast<void*>(&rec_LoadBank), kM_jacked},
    {"_ZN12CAudioEngine19IsLoadingTuneActiveEv", nullptr,
     reinterpret_cast<void*>(&rec_TuneActive), kM_jacked},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_Random), kM_jacked},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInit), kM_jacked},
    {"_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity",
     nullptr, reinterpret_cast<void*>(&rec_RegisterPhys),
     kM_jacked},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestSound), kM_jacked},
    {"_ZN6CWorld14ClearScanCodesEv", nullptr,
     reinterpret_cast<void*>(&rec_ClearScanCodes), kM_train},
    {"_ZN7CEntity11SetIsStaticEb", nullptr,
     reinterpret_cast<void*>(&rec_SetIsStatic), kM_train},
    {"_ZN9CPhysical15AddToMovingListEv", nullptr,
     reinterpret_cast<void*>(&rec_AddMoving), kM_train},
};

using CarFn = void (*)();
using StreamFn = void (*)(void*);
using MetFn = void (*)(char*, int32_t);
using CharsetFn = int32_t (*)(const char*, uint32_t, void*,
                              int32_t, int32_t, void*, uint16_t*,
                              uint16_t, int32_t);
using WeaponFn = void (*)(void*, int32_t, void*, int32_t);
using PlaneFn = void (*)();
using JackedFn = void (*)(void*, int32_t);
using TrainFn = void (*)(Vec3, float, void*, bool);
struct Fns {
    CarFn car[2];
    StreamFn stream[2];
    MetFn met[2];
    CharsetFn charset[2];
    WeaponFn weapon[2];
    PlaneFn plane[2];
    JackedFn jacked[2];
    TrainFn train[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN11CPopulation13LoadCarGroupsEv", f.car[0],
                f.car[1]) ||
        !c.pair("_ZN15CAEStreamThread7ServiceEv", f.stream[0],
                f.stream[1]) ||
        !c.pair("_Z11ReadMetFilePci", f.met[0], f.met[1]) ||
        !c.pair("_ZL20CharsetProcessStringPKcjP8RwRasteriiP14RwOpenGLVertexPtti",
                f.charset[0], f.charset[1]) ||
        !c.pair("_ZN20CAEWeaponAudioEntity10WeaponFireE11eWeaponTypeP9CPhysicali",
                f.weapon[0], f.weapon[1]) ||
        !c.pair("_ZN12CPlaneTrails6UpdateEv", f.plane[0],
                f.plane[1]) ||
        !c.pair("_ZN17CAEPedAudioEntity15HandlePedJackedEi",
                f.jacked[0], f.jacked[1]) ||
        !c.pair("_Z44MarkSurroundingEntitiesForCollisionWithTrain7CVectorfP7CEntityb",
                f.train[0], f.train[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.car[side]);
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
                    (std::string("w83 slot GOT ") +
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
            {"_ZN11CPopulation11m_CarGroupsE", nullptr,
             (void*)F.carGroups, kM_car},
            {"_ZN11CPopulation17m_nNumCarsInGroupE", nullptr,
             (void*)F.numCars, kM_car},
            {"ForiegnCharFontStart", nullptr,
             (void*)&F.foreignStart, kM_met},
            {"numOfPunctIndexes", nullptr, (void*)&F.numPunct,
             kM_met},
            {"JPNIndexPunct", nullptr, (void*)F.jpnIndex, kM_met},
            {"FullWidthSpaceChar", nullptr, (void*)&F.fullWidth,
             kM_met},
            {"JMet", nullptr, (void*)F.jmet, kM_met},
            {"jCount", nullptr, (void*)&F.jCount, kM_met},
            {"JPNUnicodePunct", nullptr, (void*)F.jpnUnicode,
             kM_met},
            {"_ZN5CFont21UsingJapaneseLanguageE", nullptr,
             (void*)&F.usingJap, kM_met},
            {"RwEngineInstance", nullptr, (void*)&F.enginePtr,
             kM_charset},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_weapon | kM_plane | kM_jacked},
            {"_ZN14MobileSettings8settingsE", nullptr,
             (void*)F.mobileSettings, kM_plane},
            {"_ZN6CClock18ms_nGameClockHoursE", nullptr,
             (void*)&F.clockHours, kM_plane},
            {"_ZN12CPlaneTrails6aArrayE", nullptr, (void*)F.aArray,
             kM_plane},
            {"AEAudioHardware", nullptr, (void*)F.audioHw,
             kM_jacked},
            {"AudioEngine", nullptr, (void*)F.audioEng, kM_jacked},
            {"AESoundManager", nullptr, (void*)F.soundMgr,
             kM_jacked},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE",
             "_ZN14CAEAudioEntity21m_pAudioEventVolumesE",
             (void*)&F.eventVolPtr, kM_jacked},
            {"_ZN6CWorld17ms_aRepeatSectorsE", nullptr,
             (void*)F.repeatSectors, kM_train},
            {"_ZN6CWorld19ms_nCurrentScanCodeE", nullptr,
             (void*)&F.scanCode, kM_train},
            {"MI_OBJECTFORMAGNOCRANE1", nullptr,
             (void*)&F.miCrane[0], kM_train},
            {"MI_OBJECTFORMAGNOCRANE2", nullptr,
             (void*)&F.miCrane[1], kM_train},
            {"MI_OBJECTFORMAGNOCRANE3", nullptr,
             (void*)&F.miCrane[2], kM_train},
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
                    (std::string("w83 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w83 GOT patch sink+global sisa-kecil");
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

} // namespace wave83

// ------------------------------------------------------------- cases
DT_TEST(wave83, w83_load_car_groups,
        "_ZN11CPopulation13LoadCarGroupsEv") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_car)) return;
    script(c,
           {"CFileMgr::ChangeDir(\"\\\\DATA\\\\\")",
            "CFileMgr::OpenFile(\"CARGRP.DAT\",\"r\")",
            "CFileMgr::ChangeDir(\"\\\\\")", "CFileMgr::CloseFile"},
           {"CModelInfo::GetModelInfo"}, "w83 car kosong",
           [&](int side) {
               f.car[side]();
               dumpCar(1);
           });
    script(c,
           {"CModelInfo::GetModelInfo(\"alpha\",index=10)",
            "CModelInfo::GetModelInfo(\"beta\",index=999)->null",
            "state carGroup0 num=2 [10,20,2000",
            "state carGroup1 num=2 [30,4464,2000"},
           {":EMPTY"}, "w83 car grup",
           [&](int side) {
               g_pre.lines = {"# comment\n", "\n",
                              "alpha,beta gamma\r\n", "delta\n",
                              "epsilon zeta\n", "#x\n"};
               g_pre.foundQ.set({1, 0, 1, 0, 1, 1});
               g_pre.indexQ.set({10, 999, 20, 888, 30, 70000});
               f.car[side]();
               dumpCar(2);
           });
    script(c,
           {"CModelInfo::GetModelInfo(\"t22\",index=22)",
            "state carGroup0 num=23 [0,1,2"},
           {"\"t23\"", ":EMPTY"}, "w83 car cap23",
           [&](int side) {
               std::string line;
               std::vector<long long> found, index;
               for (int i = 0; i < 25; ++i) {
                   if (i) line += " ";
                   line += "t" + num(i);
                   found.push_back(1);
                   index.push_back(i);
               }
               line += "\n";
               g_pre.lines = {line};
               g_pre.foundQ.set(found);
               g_pre.indexQ.set(index);
               f.car[side]();
               dumpCar(1);
           });
    script(c,
           {"state carGroup0 num=2 [65531,7,2000"},
           {"\"c\"", ":EMPTY"}, "w83 car tab pagar",
           [&](int side) {
               g_pre.lines = {"  a\tb  # c\n"};
               g_pre.foundQ.set({1, 1});
               g_pre.indexQ.set({-5, 7});
               f.car[side]();
               dumpCar(1);
           });
}

DT_TEST(wave83, w83_stream_service,
        "_ZN15CAEStreamThread7ServiceEv") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_stream)) return;
    auto seedThread = [](int need, int invalid, int user,
                         int shouldStop, int small) {
        Fixture& F = g_fix[g_side];
        wr<uint8_t>(F.streamThread, 0x32, (uint8_t)need);
        wr<uint8_t>(F.streamThread, 0x33, (uint8_t)user);
        wr<uint8_t>(F.streamThread, 0x35, (uint8_t)invalid);
        wr<uint8_t>(F.streamThread, 0x36, (uint8_t)shouldStop);
        wr<uint8_t>(F.channel, 0x24088, (uint8_t)small);
    };
    script(c,
           {"CAEStreamingChannel::UpdatePlayTime(CHANNEL)",
            "CAEStreamingChannel::Stop(CHANNEL)",
            "state stream need=0 user=0 invalid=1 shouldStop=0"},
           {"GetPlayingTrackID", "PrepareStream"},
           "w83 stream invalid stop", [&](int side) {
               seedThread(0, 1, 0, 1, 0);
               f.stream[side](g_fix[side].streamThread);
               dumpStream();
           });
    script(c,
           {"state stream need=0 user=0 invalid=0 shouldStop=1",
            "playTime=5000 length=4000 active=10 playing=10"},
           {":EMPTY", "PrepareStream"}, "w83 stream small stop",
           [&](int side) {
               seedThread(0, 0, 0, 0, 1);
               g_pre.playingQ.set({10});
               g_pre.playTimeQ.set({5000});
               g_pre.activeQ.set({10});
               g_pre.lengthQ.set({4000, 4000});
               f.stream[side](g_fix[side].streamThread);
               dumpStream();
           });
    script(c,
           {"state stream need=0 user=0 invalid=0 shouldStop=0",
            "playTime=5000 length=6000"},
           {":EMPTY"}, "w83 stream refresh aman",
           [&](int side) {
               seedThread(0, 0, 0, 0, 1);
               g_pre.playingQ.set({10});
               g_pre.playTimeQ.set({5000});
               g_pre.activeQ.set({10});
               g_pre.lengthQ.set({6000, 6000});
               f.stream[side](g_fix[side].streamThread);
               dumpStream();
           });
    script(c,
           {"playTime=5000 length=4000 active=10 playing=10"},
           {":EMPTY"}, "w83 stream user track",
           [&](int side) {
               seedThread(0, 0, 1, 0, 1);
               g_pre.playingQ.set({10});
               g_pre.playTimeQ.set({5000});
               g_pre.activeQ.set({10});
               g_pre.lengthQ.set({4000});
               f.stream[side](g_fix[side].streamThread);
               dumpStream();
           });
    script(c,
           {"CAEMP3TrackLoader::GetDataStream(TRACKLOADER,10)",
            "operator new(128)->DEC",
            "CAEMP3Decoder::CAEMP3Decoder(DEC,OTHER2,0)",
            ",arg=500)",
            "CAEStreamingChannel::SetNextStream(CHANNEL,null)",
            "CAEStreamingChannel::PrepareStream(CHANNEL,DEC,"
            "flags=-5,stopFirst=1)",
            "state stream need=0"},
           {":EMPTY", "SetReady"}, "w83 stream decoder cursor",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 0, 0, 0, 0);
               wr<uint32_t>(F.streamThread, 0x3C, 2500);
               wr<int8_t>(F.streamThread, 0x44, -5);
               g_pre.virtRetQ.set({1, 1000});
               g_pre.playingQ.set({10});
               g_pre.playTimeQ.set({100});
               g_pre.activeQ.set({10});
               g_pre.lengthQ.set({9000});
               f.stream[side](F.streamThread);
               dumpStream();
           });
    script(c, {",arg=1234)", "PrepareStream(CHANNEL,DEC"},
           {":EMPTY"}, "w83 stream panjang nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 0, 0, 0, 0);
               wr<uint32_t>(F.streamThread, 0x3C, 1234);
               g_pre.virtRetQ.set({1, 0});
               g_pre.playingQ.set({10});
               g_pre.playTimeQ.set({100});
               g_pre.activeQ.set({10});
               g_pre.lengthQ.set({9000});
               f.stream[side](F.streamThread);
               dumpStream();
           });
    script(c,
           {"CAEStreamingChannel::SetNextStream(CHANNEL,DEC)",
            "CAEStreamingChannel::SetReady(CHANNEL)",
            "playing=11"},
           {":EMPTY", "PrepareStream"},
           "w83 stream next playing sama", [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 0, 0, 0, 0);
               wr<int32_t>(F.streamThread, 0x40, 11);
               g_pre.virtRetQ.set({1});
               g_pre.playingQ.set({10, 11});
               g_pre.playTimeQ.set({100});
               g_pre.activeQ.set({11});
               g_pre.lengthQ.set({9000});
               f.stream[side](F.streamThread);
               dumpStream();
           });
    script(c,
           {"CAEStreamingChannel::SetReady(CHANNEL)",
            "invalid=1", "active=11 playing=11"},
           {":EMPTY", "GetPlayTime", "PrepareStream"},
           "w83 stream next invalid", [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 1, 0, 0, 0);
               wr<int32_t>(F.streamThread, 0x40, 11);
               g_pre.virtRetQ.set({1});
               g_pre.playingQ.set({10});
               f.stream[side](F.streamThread);
               dumpStream();
           });
    script(c,
           {"CAEStreamingChannel::SetNextStream(CHANNEL,DEC)",
            "CAEStreamingChannel::PrepareStream(CHANNEL,"
            "DEC+0x80,flags=3,stopFirst=1)",
            ",arg=500)"},
           {":EMPTY", "SetReady"},
           "w83 stream next playing beda", [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 0, 0, 0, 0);
               wr<int32_t>(F.streamThread, 0x40, 11);
               wr<uint32_t>(F.streamThread, 0x3C, 500);
               g_pre.virtRetQ.set({1, 1, 2000});
               g_pre.playingQ.set({99, 10});
               g_pre.playTimeQ.set({100});
               g_pre.activeQ.set({10});
               g_pre.lengthQ.set({9000});
               f.stream[side](F.streamThread);
               dumpStream();
           });
    script(c,
           {"CAEStreamingChannel::SetNextStream(CHANNEL,null)",
            "invalid=1", "active=10 playing=10"},
           {"PrepareStream", "SetReady"},
           "w83 stream decoder gagal", [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 0, 0, 0, 0);
               g_pre.virtRetQ.set({0, 0});
               f.stream[side](F.streamThread);
               dumpStream();
           });
    script(c,
           {"CAEStreamingChannel::PrepareStream(CHANNEL,DEC,"
            "flags=3,stopFirst=1)",
            "invalid=0"},
           {"SetReady"}, "w83 stream decoder gagal next ok",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 0, 0, 0, 0);
               wr<int32_t>(F.streamThread, 0x40, 11);
               g_pre.virtRetQ.set({1, 0, 0});
               g_pre.playingQ.set({99, 11});
               g_pre.playTimeQ.set({100});
               g_pre.activeQ.set({11});
               g_pre.lengthQ.set({9000});
               f.stream[side](F.streamThread);
               dumpStream();
           });
    script(c,
           {"CAEStreamingChannel::SetReady(CHANNEL)",
            "playing=11"},
           {"SetNextStream", "PrepareStream"},
           "w83 stream next decoder gagal", [&](int side) {
               Fixture& F = g_fix[side];
               seedThread(1, 0, 0, 0, 0);
               wr<int32_t>(F.streamThread, 0x40, 11);
               g_pre.virtRetQ.set({0, 0});
               g_pre.playingQ.set({10, 11});
               g_pre.playTimeQ.set({100});
               g_pre.activeQ.set({11});
               g_pre.lengthQ.set({9000});
               f.stream[side](F.streamThread);
               dumpStream();
           });
}

DT_TEST(wave83, w83_read_met, "_Z11ReadMetFilePci") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_met)) return;
    script(c,
           {"CFileMgr::OpenFile(\"test.met\",\"r\")",
            "state met foreign=0 numPunct=0 fullWidth=0 "
            "jCount=0",
            "CFileMgr::CloseFile"},
           {"state jmet0 Index=1000 unicode=60960"},
           "w83 met kosong", [&](int side) {
               char name[] = "test.met";
               f.met[side](name, 256);
               dumpMet(0);
           });
    script(c,
           {"state met foreign=1 numPunct=1 fullWidth=1 "
            "jCount=4 jpnIndex=[3,777,777]",
            "state jmet0 Index=1000 unicode=12345",
            "state jmet1 Index=1001 unicode=12288",
            "state jmet3 Index=1003 unicode=58"},
           {"9999 1 1 2 2"}, "w83 met entri jepang",
           [&](int side) {
               g_fix[side].usingJap = 1;
               g_pre.lines = {"METRICS1 junk\n",
                              "JapaneseFont junk\n",
                              "RussianFont junk\n", "4skip me\n",
                              "5header consumed\n",
                              "12345 10 20 30 45\n",
                              "12288 0 0 16 16\n",
                              "65 5 5 15 25\n", "58 1 2 3 4\n",
                              "12 3\n", "9999 1 1 2 2\n"};
               char name[] = "test.met";
               f.met[side](name, 256);
               dumpMet(4);
           });
    script(c,
           {"state met foreign=0 numPunct=0 fullWidth=0 "
            "jCount=2",
            "tu1=nan", "tu2=inf"},
           {"jpnIndex=[0"}, "w83 met ukuran nol",
           [&](int side) {
               g_pre.lines = {"5x\n", "58 0 0 10 10\n",
                              "65 0 0 8 8\n"};
               char name[] = "test.met";
               f.met[side](name, 0);
               dumpMet(2);
           });
    script(c, {"jCount=1800", "state jmet1799"},
           {}, "w83 met cap1800", [&](int side) {
               g_pre.lines.push_back("5x\n");
               for (int i = 0; i < 1805; ++i)
                   g_pre.lines.push_back("65 0 0 8 8\n");
               char name[] = "test.met";
               f.met[side](name, 256);
               dumpMet(1);
               Fixture& F = g_fix[side];
               const unsigned char* e = F.jmet + 1799 * 0x30;
               out("state jmet1799 Index=" +
                   num(rd<int32_t>(e, 0x00)) +
                   " unicode=" + unum(rd<uint16_t>(e, 0x04)) +
                   " w=" + num(rd<int32_t>(e, 0x28)));
           });
}

DT_TEST(wave83, w83_charset_string,
        "_ZL20CharsetProcessStringPKcjP8RwRasteriiP14RwOpenGLVertexPtti") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_charset)) return;
    // Urutan skrip menjaga statik `space`: hideSpace==1
    // pertama harus jalan sebelum hideSpace==0 mana pun.
    script(c,
           {"_rtCharsetAtariFontGet", "RwIm2DGetNearScreenZ",
            "state charset drawn=2", "state indices [0,1,2,0,2,3,"
            "4,5,6,4,6,7]"},
           {":EMPTY"}, "w83 charset spasi disembunyikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               int32_t drawn = f.charset[side](
                   "A B", 3, F.charSet, 0, 0, F.vertices,
                   F.indices, 0, 1);
               dumpCharset(drawn);
           });
    script(c, {"state charset drawn=0"}, {"state vertex0"},
           "w83 charset count nol", [&](int side) {
               Fixture& F = g_fix[side];
               int32_t drawn = f.charset[side](
                   "ABC", 0, F.charSet, 0, 0, F.vertices,
                   F.indices, 0, 1);
               dumpCharset(drawn);
           });
    script(c, {"state charset drawn=4"}, {":EMPTY"},
           "w83 charset clip kiri atas", [&](int side) {
               Fixture& F = g_fix[side];
               int32_t drawn = f.charset[side](
                   "ABCD", 4, F.charSet, -4, -7, F.vertices,
                   F.indices, 10, 1);
               dumpCharset(drawn);
           });
    script(c, {"state charset drawn=1"}, {":EMPTY"},
           "w83 charset clip kanan bawah", [&](int side) {
               Fixture& F = g_fix[side];
               int32_t drawn = f.charset[side](
                   "AB", 2, F.charSet, 92, 44, F.vertices,
                   F.indices, 0, 1);
               dumpCharset(drawn);
           });
    script(c, {"state charset drawn=0"}, {"state vertex0"},
           "w83 charset luar", [&](int side) {
               Fixture& F = g_fix[side];
               int32_t drawn = 0;
               drawn += f.charset[side]("A", 1, F.charSet, 200,
                                        0, F.vertices, F.indices,
                                        0, 1);
               drawn += f.charset[side]("A", 1, F.charSet, 0,
                                        100, F.vertices, F.indices,
                                        0, 1);
               drawn += f.charset[side]("A", 1, F.charSet, -20,
                                        0, F.vertices, F.indices,
                                        0, 1);
               drawn += f.charset[side]("A", 1, F.charSet, 0,
                                        -20, F.vertices, F.indices,
                                        0, 1);
               dumpCharset(drawn);
           });
    script(c,
           {"desc=10x20/11x21,count=91,tile=16x7,ras=64",
            "RwIm2DGetNearScreenZ()->0.25000",
            "state charset drawn=2"},
           {":EMPTY"}, "w83 charset glyph tinggi",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.descW = 10;
               g_pre.descH = 20;
               g_pre.descWI = 11;
               g_pre.descHI = 21;
               g_pre.descTileW = 16;
               g_pre.rasSize = 64;
               g_pre.nearZ = 0.25f;
               wr<int32_t>(F.charSet, 0x18, 64);
               wr<int32_t>(F.charSet, 0x1C, 32);
               wr<float>(F.rwCamera, 0xA8, 4.0f);
               const char text[3] = {(char)0xFF, (char)0x01, 0};
               int32_t drawn = f.charset[side](
                   text, 2, F.charSet, 0, 0, F.vertices,
                   F.indices, 100, 1);
               dumpCharset(drawn);
           });
    script(c, {"state charset drawn=3"}, {":EMPTY"},
           "w83 charset hideSpace nol", [&](int side) {
               Fixture& F = g_fix[side];
               int32_t drawn = f.charset[side](
                   "A B", 3, F.charSet, 0, 0, F.vertices,
                   F.indices, 0, 0);
               dumpCharset(drawn);
           });
    script(c, {"state charset drawn=3"}, {":EMPTY"},
           "w83 charset spasi tak lagi disembunyikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               int32_t drawn = f.charset[side](
                   "A B", 3, F.charSet, 0, 0, F.vertices,
                   F.indices, 0, 1);
               dumpCharset(drawn);
           });
}

DT_TEST(wave83, w83_weapon_fire,
        "_ZN20CAEWeaponAudioEntity10WeaponFireE11eWeaponTypeP9CPhysicali") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_weapon)) return;
    script(c, {"state weapon flameTime=0"}, {"Play"},
           "w83 weapon physical null", [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 1000;
               const int32_t weapons[] = {22, 37, 38, 41, 44};
               for (int32_t w : weapons)
                   f.weapon[side](F.weaponEnt, w, nullptr, 7);
               dumpWeapon();
           });
    script(c,
           {"PlayGunSounds(WEAPONENT,PHYSICAL,52,53,6,7,8,"
            "event=7,volOff=0.00000,freq=1.41421",
            "PlayGunSounds(WEAPONENT,PHYSICAL,76,77,24,24,-1",
            "PlayGunSounds(WEAPONENT,PHYSICAL,73,74,21,22,23",
            "PlayGunSounds(WEAPONENT,PHYSICAL,29,30,0,1,2",
            "PlayGunSounds(WEAPONENT,PHYSICAL,33,53,3,4,5",
            "PlayFlameThrowerSounds(WEAPONENT,PHYSICAL,83,26",
            "PlayMiniGunFireSounds(WEAPONENT,PHYSICAL,event=7)",
            "PlayGunSounds(WEAPONENT,PHYSICAL,49,-1,-1,-1,-1",
            "PlayWeaponLoopSound(WEAPONENT,PHYSICAL,28,event=7",
            "PlayWeaponLoopSound(WEAPONENT,PHYSICAL,9,event=7",
            "PlayCameraSound(WEAPONENT,PHYSICAL,event=7",
            "PlayGoggleSound(WEAPONENT,64,event=7)",
            "state weapon flameTime=1000 sprayTime=1000 "
            "extTime=1000"},
           {":EMPTY"}, "w83 weapon pemetaan", [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 1000;
               for (int32_t w = 22; w <= 45; ++w)
                   f.weapon[side](F.weaponEnt, w, F.physical, 7);
               dumpWeapon();
           });
    script(c, {"state weapon flameTime=0"}, {"Play"},
           "w83 weapon tak dikenal", [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 1000;
               const int32_t weapons[] = {0, 21, 46, -1, 100};
               for (int32_t w : weapons)
                   f.weapon[side](F.weaponEnt, w, F.physical, 7);
               dumpWeapon();
           });
    script(c,
           {"state weapon flameTime=2000 sprayTime=2000 "
            "extTime=2000"},
           {"PlayFlameThrowerSounds", "PlayWeaponLoopSound"},
           "w83 weapon loop waktu bukan nol", [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 2000;
               wr<uint32_t>(F.weaponEnt, 0x98, 1500);
               wr<uint32_t>(F.weaponEnt, 0x9C, 1500);
               wr<uint32_t>(F.weaponEnt, 0xA0, 1500);
               f.weapon[side](F.weaponEnt, 37, F.physical, 7);
               f.weapon[side](F.weaponEnt, 41, F.physical, 7);
               f.weapon[side](F.weaponEnt, 42, F.physical, 7);
               dumpWeapon();
           });
    script(c,
           {"PlayFlameThrowerSounds", "PlayWeaponLoopSound",
            "state weapon flameTime=0 sprayTime=0 extTime=0"},
           {}, "w83 weapon timer nol", [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 0;
               f.weapon[side](F.weaponEnt, 37, F.physical, 7);
               f.weapon[side](F.weaponEnt, 41, F.physical, 7);
               f.weapon[side](F.weaponEnt, 42, F.physical, 7);
               dumpWeapon();
           });
}

DT_TEST(wave83, w83_plane_trails,
        "_ZN12CPlaneTrails6UpdateEv") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_plane)) return;
    script(c, {"state plane visuals=1"}, {"RegisterPoint"},
           "w83 plane visuals kecil", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.mobileSettings, 0x10, 1);
               f.plane[side]();
               wr<int32_t>(F.mobileSettings, 0x10, -3);
               f.plane[side]();
               wr<int32_t>(F.mobileSettings, 0x10, 1);
               dumpPlane();
           });
    script(c,
           {"CPlaneTrail::RegisterPoint(TRAILS,",
            "CPlaneTrail::RegisterPoint(TRAILS+0x100,",
            "CPlaneTrail::RegisterPoint(TRAILS+0x200,",
            "CCoronas::UpdateCoronaCoors(id=101",
            "CCoronas::UpdateCoronaCoors(id=102",
            "CCoronas::UpdateCoronaCoors(id=103"},
           {"RegisterCorona"}, "w83 plane jam nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.clockHours = 0;
               F.timerMs = 0;
               f.plane[side]();
               dumpPlane();
           });
    script(c,
           {"CCoronas::RegisterCorona(id=101",
            "CCoronas::RegisterCorona(id=102"},
           {"id=103", "UpdateCoronaCoors"},
           "w83 plane jam enam", [&](int side) {
               Fixture& F = g_fix[side];
               F.clockHours = 6;
               F.timerMs = 512;
               f.plane[side]();
               dumpPlane();
           });
    script(c, {"CCoronas::UpdateCoronaCoors(id=103"},
           {"RegisterCorona", "id=101", "id=102"},
           "w83 plane jam dua dua", [&](int side) {
               Fixture& F = g_fix[side];
               F.clockHours = 22;
               F.timerMs = 200;
               f.plane[side]();
               dumpPlane();
           });
    script(c,
           {"CCoronas::RegisterCorona(id=101",
            "state plane visuals=2 hours=24 timer=1400"},
           {}, "w83 plane timer baca ulang", [&](int side) {
               Fixture& F = g_fix[side];
               F.clockHours = 24;
               F.timerMs = 200;
               g_pre.timerDelta = 400;
               f.plane[side]();
               dumpPlane();
           });
}

DT_TEST(wave83, w83_ped_jacked,
        "_ZN17CAEPedAudioEntity15HandlePedJackedEi") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_jacked)) return;
    script(c,
           {"CAEAudioHardware::IsSoundBankLoaded(AUDIOHW,143,5)"
            "->0",
            "CAudioEngine::IsLoadingTuneActive(AUDIOENG)->1"},
           {"LoadSoundBank", "CAESound::Initialise"},
           "w83 jacked bank tune aktif", [&](int side) {
               g_pre.bankQ.set({0});
               g_pre.tuneQ.set({1});
               f.jacked[side](g_fix[side].pedEnt, 69);
               dumpJacked();
           });
    script(c,
           {"CAEAudioHardware::LoadSoundBank(AUDIOHW,143,5)"},
           {"CAESound::Initialise"},
           "w83 jacked bank tune mati", [&](int side) {
               g_pre.bankQ.set({0});
               g_pre.tuneQ.set({0});
               f.jacked[side](g_fix[side].pedEnt, 69);
               dumpJacked();
           });
    script(c,
           {"CAESound::Initialise(PEDENT+0x10,bank=5,sound=58",
            "client=10500.00000", "client=12133.00000",
            "client=10933.00000", "client=12633.00000",
            "client=10900.00000", "client=12800.00000",
            "client=10033.00000", "client=10366.00000",
            "client=10266.00000", "client=10833.00000",
            "bank=41,sound=0"},
           {":EMPTY", "LoadSoundBank"}, "w83 jacked event",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 10000;
               g_pre.bankQ.set({1, 1, 1, 1, 1, 1, 1, 1, 1, 1});
               g_pre.randomQ.set({41, 37, 42, 40, 38});
               for (int32_t event = 69; event <= 73; ++event)
                   f.jacked[side](F.pedEnt, event);
               dumpJacked();
           });
    script(c,
           {"bank=41,sound=0", "client=10000.00000",
            "state jacked parent=PARENTPED scratchBank=41 "
            "scratchSound=0 scratchEvent=68"},
           {"sound=58", "LoadSoundBank"},
           "w83 jacked event default", [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 10000;
               g_pre.bankQ.set({1, 1});
               f.jacked[side](F.pedEnt, 68);
               dumpJacked();
           });
    script(c,
           {"CAEAudioHardware::LoadSoundBank(AUDIOHW,0,41)"},
           {"bank=41", ":EMPTY"}, "w83 jacked bank41 mati",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 10000;
               g_pre.bankQ.set({1, 0});
               g_pre.randomQ.set({42});
               f.jacked[side](F.pedEnt, 71);
               dumpJacked();
           });
    script(c,
           {"pos=(1.00000,2.00000,3.00000)",
            "phys=PARENTPED"},
           {":EMPTY"}, "w83 jacked posisi inline",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 10000;
               wr<void*>(F.parentPed, 0x18, nullptr);
               g_pre.bankQ.set({1, 1});
               g_pre.randomQ.set({40});
               f.jacked[side](F.pedEnt, 72);
               dumpJacked();
           });
}

DT_TEST(wave83, w83_train_mark,
        "_Z44MarkSurroundingEntitiesForCollisionWithTrain7CVectorfP7CEntityb") {
    using namespace wave83;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_train)) return;
    auto seedSector = []() {
        // Sektor (60,60): repeat ((60&15)<<4)|(60&15) = 204.
        seedItem(0, 4, 0x40004, 100);
        seedItem(1, 4, 0x40004, 100);
        seedItem(2, 3, 0x40004, 100);
        seedItem(3, 4, 0, 101);
        seedItem(4, 4, 0x4, 102);
        linkNode(0, 0, 1);
        linkNode(1, 1, -1);
        linkNode(2, 2, -1);
        linkNode(3, 3, 4);
        linkNode(4, 4, -1);
        setSectorList(204, 0, 0);
        setSectorList(204, 1, 2);
        setSectorList(204, 2, 3);
    };
    script(c,
           {"CEntity::SetIsStatic(ITEMS,0)",
            "CPhysical::AddToMovingList(ITEMS)",
            "CEntity::SetIsStatic(ITEMS+0x400,0)",
            "state train scanCode=8",
            "state item0", "flags32=0x810", "noStatic=0"},
           {"ClearScanCodes", "SetIsStatic(ITEMS+0x100",
            "SetIsStatic(ITEMS+0x200", "SetIsStatic(ITEMS+0x300"},
           "w83 train tiga list", [&](int side) {
               Fixture& F = g_fix[side];
               seedSector();
               f.train[side](Vec3{25.0f, 25.0f, 0.0f}, 10.0f,
                             F.items[1], false);
               dumpTrain(5);
           });
    script(c,
           {"CPhysical::AddToMovingList(ITEMS)",
            "state train scanCode=8"},
           {"ITEMS+0x400", "state item2 flags64=262148 "
            "model=100 type=3 flags32=0x810"},
           "w83 train only vehicles", [&](int side) {
               Fixture& F = g_fix[side];
               seedSector();
               f.train[side](Vec3{25.0f, 25.0f, 0.0f}, 10.0f,
                             F.items[1], true);
               dumpTrain(5);
           });
    script(c,
           {"CWorld::ClearScanCodes()", "state train scanCode=1"},
           {"SetIsStatic"}, "w83 train scanCode penuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.scanCode = 0xFFFF;
               f.train[side](Vec3{25.0f, 25.0f, 0.0f}, 10.0f,
                             F.other, false);
               dumpTrain(0);
           });
    script(c, {"state train scanCode=8"},
           {"ClearScanCodes", "SetIsStatic"},
           "w83 train clamp kosong", [&](int side) {
               Fixture& F = g_fix[side];
               f.train[side](Vec3{0.0f, 0.0f, 0.0f}, 10000.0f,
                             F.other, false);
               dumpTrain(0);
           });
    script(c,
           {"state item0", "flags32=0x810", "noStatic=9"},
           {"SetIsStatic", "AddToMovingList"},
           "w83 train model bukan crane", [&](int side) {
               Fixture& F = g_fix[side];
               seedItem(0, 4, 0x40004, 999);
               linkNode(0, 0, -1);
               setSectorList(204, 0, 0);
               f.train[side](Vec3{25.0f, 25.0f, 0.0f}, 10.0f,
                             F.other, false);
               dumpTrain(1);
           });
}
