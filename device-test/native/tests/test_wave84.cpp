// Differential A/B wave 84: upgrade parsial gelombang 54 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 7264 byte:
// CAEPoliceScannerAudioEntity::PlayLoadedDialogue,
// CShinyTexts::Render, CSkidmarks::Render,
// CLoadMonitor::EndFrame,
// CAECollisionAudioEntity::PlayOneShotCollisionSound,
// WaterCreature_c::Init,
// CAEPoliceScannerAudioEntity::Service,
// CStats::BuildStatLine).
// HEAD 2e4121f (wave83), verified 12.636/18.265.
// Ukuran: 860+860+880+896+912+912+920+924 = 7264.
//
// Asal parsial: kandidat wave83 sesudah AND_SystemInitialize
// 852 yang ditolak di bawah. Alasan parsialnya sama: bank/
// sound manager + slot scanner hidup (PlayLoadedDialogue/
// Service), buffer geometri + tekstur RW hidup (Shiny/
// Skid Render), ped pemain + jam hidup (EndFrame), bank
// suara + tabel collision hidup (PlayOneShot), pool objek
// + dunia + rand hidup (WaterCreature Init), dan tabel
// teks GXT hidup (BuildStatLine). Semua alasan itu gugur
// dengan perekam GOT pola wave37-83: 29 sink wajib diganti
// perekam preset/queue/model lewat slot GOT di kedua DSO
// (kandidat nama mangled ledger + awalan "rev_" untuk sisi
// rev; ctor C1/C2 dan dtor D1/D2 dicoba dua-duanya sebagai
// kandidat nama yang sama; semua slot yang ditemukan
// dipatch) dan 41 global data dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi (15 statik scanner,
// AudioEngine/AEAudioHardware/AESoundManager basis,
// m_pAudioEventVolumes variabel pointer + tabel int8,
// TheCamera, s_pPlayerAttachedForRadio, aShinyTexts/
// NumShinyTexts/gpHandManTex, TempVertexBuffer/
// TempBufferRenderIndexList/kedua counter Temp,
// aSkidmarks/_ZL gpSkidTex/_ZL SkidmarkIndexList,
// m_fDNBalanceParam, CTimer::m_snTimeInMilliseconds,
// gCollisionLookup, CObject::nNoTempObjects,
// ms_waterCreatureInfos, CPools::ms_pObjectPool variabel
// pointer, CGame::currArea, TheText/gString2/gGxtString/
// gGxtString2). Setup per case hanya mematch sink/global
// mask case itu, jadi slot yang hilang hanya menggagalkan
// case terkait. Klaim tetap hanya simbol yang dipanggil
// literal pada cabang pembentuk badannya.
//
// Pengecualian storage: tabel pointer warna skidmark
// (kSkidColours) di .rodata menunjuk storage asli
// SKID_COLOR_DEFAULT/MUD/SAND/BLOOD, bukan lewat GOT, jadi
// keempat storage asli itu di-resolve per sisi (plain orig,
// rev_ rev; gagal resolve = setup case skid gagal
// eksplisit) dan di-seed nilai fabrikasi berbeda per warna
// sebelum tiap skrip skid -- urutan tabel DEFAULT/MUD/
// SAND/BLOOD ikut teramati dari warna vertex. Panggilan
// internal murni/tak-diklaim TIDAK dipatch:
// FinishedPlayingScannerDialogue + LoadSlots di seberang
// PlayLoadedDialogue/Service (badannya jalan dan teramati
// lewat perekam ReportFrontend/IsSoundLoaded/LoadSound/
// IsVeryBusy + state scanner fabrikasi),
// ChooseCollisionSoundID/AddCollisionSoundIDToHistory/
// AddCollisionSoundToList di seberang PlayOneShot (teramati
// lewat perekam GetRandomNumberInRange + history/list
// fabrikasi; scan 301 entri AddToList dijaga entri guard
// sesudah list 300), FlushGeometryBuffer ter-inline di
// Shiny Render, dan FinishLine ter-inline di BuildStatLine
// (teramati lewat perekam TextGet/GxtCharStrcpy/
// FilterOutTokens/AsciiToGxtChar). Sebaliknya SetIsStatic
// WaterCreature adalah virtual slot 5: perekam ctor
// CObject menulis vptr fabrikasi yang SEMUA slotnya
// perekam berbeda nomor (argumen hanya dicatat di slot 5),
// jadi slot yang beda antara orig/rev menggagalkan log.
// CAESound lokal PlayLoaded/PlayOneShot: ctor default
// tanpa simbol, dtor eksplisit dipatch sebagai sink GOT
// D1/D2 dan tercatat di tiap jalur. Libc sprintf/log10/
// floor/sqrt/atan2f yang sama di kedua sisi jalan apa
// adanya; rand() DIGANTI perekam queue lewat slot GOT
// "rand" kedua DSO agar urutan/nilai acak persis sama.
// Tidak ada bank/sound/tekstur/buffer RW/ped/pool/dunia/
// teks hidup: semua yang disentuh badan adalah log
// perekam + storage fabrikasi (slot scanner stride 4
// BankID/SoundID + state int16[5], entri shiny stride
// 0x58 Type +0x54/RGB +0x55..0x57, vertex Im3D stride
// 0x24 pos/normal-tak-ditulis/colour +0x18/u +0x1C/v
// +0x20, skidmark stride 0x158 points +0x00/SidesX +0xC0/
// SidesY +0x100/FadeOut +0x148/Remove +0x14C/Type +0x150/
// NumPoints +0x154/Status +0x156, LoadMonitor 0x2B0
// procLevel +0x14/LastTime +0x20/frames +0x24/FPS +0x28/
// cycles +0x3C/max +0x4C/smoothed +0x5C/peak +0x6C/
// normalized +0x7C/averaged +0x8C/history +0x9C, ped
// bInVehicle byte +0x585/m_pMyVehicle +0x708/moveSpeed
// +0x68, entitas collision history +0x90/active +0x218/
// list +0x220 stride 0x20, creature 0x48 m_pObject +0x10/
// m_id +0x18/m_delete +0x19/m_speed +0x20/m_pLeader +0x28/
// offset +0x30/heading +0x3C/processing +0x40, info
// creature stride 0x30 pModelIndex +0x00/minDepth +0x0C/
// grouping +0x14/+0x18/speed +0x1C/+0x20, objek m_pMat
// +0x18/m_pRwObject +0x20/flags +0x28/areaCode +0x4B/
// physicalFlags +0x64/ObjectCreatedBy +0x1A0, CAESound
// bank +0x00/sound +0x02/entity +0x08/physical +0x10/
// event +0x18/client +0x1C/volume +0x20/rolloff +0x24/
// freq +0x28/var +0x2C/pos +0x30/env +0x62). Semantik
// perekam yang memutasi dinyatakan eksplisit: Initialise
// menulis field CAESound dari argumennya (RequestNewSound
// membaca field itu, jadi poke env/event/client sesudah
// Initialise teramati), ctor CObject menulis vptr
// fabrikasi + m_pMat null + m_pRwObject preset + flag
// sentinel (ctor null hanya mencatat, quirk Init),
// operator new CObject mencatat byte m_bDealWithNoMemory
// pool fabrikasi saat dipanggil, TextGet menulis string
// GXT fabrikasi "TXT:<key>", GxtCharToAscii mengonversi
// ke buffer ASCII fabrikasi, GxtCharStrcpy menyalin,
// AsciiToGxtChar mengonversi, perekam lain hanya
// mencatat/mengembalikan queue preset. Perilaku di
// seberang sink (bank/tekstur/ped/pool/teks sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: flush Shiny karena tekstur
// berubah di tengah loop (gpHandManTex tidak bisa berubah
// di antara entri tanpa sink di antaranya -- SetState(1)
// sendiri yang membaca ulang pointer itu sesudah perekam,
// jadi perubahan di perekam justru menyamakan currentTex;
// flush kapasitas + flush akhir tetap dibandingkan),
// NumShinyTexts di luar fixture 720 entri, surface
// collision yang membuat ChooseCollisionSoundID berputar
// selamanya (queue random habis tercatat :EMPTY), dan
// id WaterCreature di luar 0..6 (info di luar tabel).
//
// Ditolak: AND_SystemInitialize 852 (kandidat termurah
// wave83) -- wave36 mengecualikannya eksplisit: orig
// membaca caps perangkat asli lewat nvGetSystemCapabilities
// queryGL=true + forward JNI, rev lewat hook host L41;
// struktur sink orig-nya (inline JNI vs AND_GetAndroid-
// Buildinfo/AND_DeviceType) BELUM TERBUKTI dari source
// rev, jadi normalisasi log-nya bisa menutupi perbedaan
// jalur yang sebenarnya -- tidak jujur seukuran ini.
// Seluruh daftar hindari wave39-83 tetap (CCheat, NVEvent,
// RwIm2D/CFont sebagai klaim, jpeg, deflate/trees,
// png_image, mpg123, OpenAL/OAL sebagai klaim,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/ES2Shader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl/basprigl, RQES2Texture/Shader, CGlass/
// C3dMarkers/CMirrors, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding, RwRenderState sebagai
// klaim, OpenGLLights, CShadowCamera/RealTimeShadow/
// specialfx sebagai klaim selain CShinyTexts::Render yang
// dinilai di sini, TextureDatabaseRuntime/Entry,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader sebagai klaim, CAEAudioHardware sebagai
// klaim, p2core, ProcObjects, MP3Bank, AEStream sebagai
// klaim, ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/
// Group, CPlayerInfo, Fire/Projectile/Coronas sebagai
// klaim/InteriorOffice, Events/Main/Entity/Renderer/World
// sebagai klaim, HandObject/PedModelInfo/ClumpLoad/
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, TexelToColor8888, SecuromStateDisplay,
// DoGameState, gate/skeleton kecil yang sudah ditolak
// wave61-83 di header file-file itu). Pembanding termurah
// dinilai ulang dari ledger sesudah wave83: cluster ini
// 8/7264 adalah 8 simbol jujur terkecil berikutnya sesudah
// AND 852 ditolak; yang setara/lebih kecil di antara
// anggotanya ditolak satu-satu: jpeg 840, MP3Bank/Fire/
// InteriorShop 848, CWeapon 852, CObject 856, opengl
// callback/CAEVehicleAudioEntity/CPhysical 860,
// mpg123/CAEVehicleAudioEntity/CPhysical 864,
// _rwOpenGLCameraClear/nv_load_program 868,
// OpenGLLights/CAEVehicleAudioEntity 880,
// TextureDatabaseRuntime/CVehicle 888, _rwOpenGLNative-
// TextureReadXBOX/mpg123/CCam/CShadows/CWeapon 896,
// CStreaming/CPathFind/CShadows 900, ProcessEvents/
// CEntity 908, Interior_c 912. Berikutnya sesudah cluster
// ini untuk dinilai kejujurannya:
// CAECollisionAudioEntity::PlayLoopingCollisionSound 980,
// CWaterCannon::PushPeds 988, WaterCreatureManager_c::
// Update 1000, CPlayerCrossHair::Render 1040,
// CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker
// 1060, CAECollisionAudioEntity::ReportCollision 1084,
// CEventKnockOffBike::SetPedSafePosition 1092 (yang lain
// 928-1092 keluarga hindari: CCarCtrl, RtPNG/jpeg,
// MP3Bank, CCamera, CWeapon, ColStore, global-ctor,
// deflate, CAEVehicleAudioEntity, TextureDatabase,
// CFileLoader, mpg123, Shopping, png_image, im3dpipe,
// CCollision, PlantMgr, WaterLevel, C3dMarkers, Grass,
// Fire, CCheat, PostEffects, Radio, CRenderer,
// CStreaming, CObject, Coronas, OpenGL, Idle/Main,
// Roadsign, thread, OS_FileOpen, OpenAL).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.578 baris / 1.554 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.570 baris / 1.546 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w84_scanner_play    CAEPoliceScannerAudioEntity::
//                       PlayLoadedDialogue 0x47A618
//   w84_shiny_render    CShinyTexts::Render 0x6E54E8
//   w84_skid_render     CSkidmarks::Render 0x6E2FB4
//   w84_load_endframe   CLoadMonitor::EndFrame 0x4D7400
//   w84_collision_oneshot CAECollisionAudioEntity::
//                       PlayOneShotCollisionSound 0x46E370
//   w84_water_init      WaterCreature_c::Init 0x6B70E0
//   w84_scanner_service CAEPoliceScannerAudioEntity::
//                       Service 0x47A974
//   w84_build_stat_line CStats::BuildStatLine 0x4FDB7C
//
// Cakupan cabang:
// - PlayLoadedDialogue: tak ada slot loaded seksi 0
//   (pindah seksi kedua) + seksi 1 (Finished), loaded
//   sukses, state 5 menggeser awal scan + request null,
//   semua state 5 jatuh ke jalur tak-loaded.
// - ShinyRender: count 0 (counter utuh), count negatif,
//   campuran WINDOW/HANDMAN/NONE transform sukses/gagal,
//   flush kapasitas 700 entri + flush akhir.
// - SkidRender: semua EMPTY, ACTIVE/INACTIVE fade +
//   sebelum fade, tipe 0..3 + tipe >=4 hitam, NumPoints
//   0 dilewati, transform gagal, skala warna DN.
// - EndFrame: ped null, kecepatan ped vs kendaraan,
//   elapsed <=999/1000..2000/>2000 + batas 999/2000,
//   FPS 0 clamp, history geser, smoothed NaN max 0,
//   rasio med/high, level paksa menang semua jalur.
// - PlayOneShot: surface >194, 192/192 bank mati/hidup
//   (volume x5 persisten), 192 sebelah return, 194/193
//   bank khusus + threshold log10, request null, playTime
//   >99 + volDb <=-100 dilewati, 188/62 x10, random
//   history berulang, list scan entri terisi.
// - WaterInit: nNoTempObjects >149, gerbang kedalaman
//   gagal, leaderless jellyfish sukses, follower heading
//   matriks leader, operator new null ctor tetap jalan,
//   batas 149 + tanpa RwObject.
// - Service: state 0/default, widescreen memaksa stopping,
//   state 5 stopping/belum waktunya/controlling null/
//   main, state 4 stopping/belum waktunya/radio nempel/
//   tidak, state 2 abort/stopping/LoadSlots sibuk/
//   muat/semua loaded.
// - BuildStatLine: label null, time=1 detik 1/2 digit,
//   value2 tipe 0/1/3/default, value1 tipe 0..9 +
//   default, Metric nyala/mati, kedua value null.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-29 sink wajib + 41 global di
// kedua DSO, nama slot rev-nya, storage SKID_COLOR asli,
// dan slot virtual SetIsStatic belum terverifikasi tanpa
// run. Integrator: regen cases.inc/ledger.inc lewat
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

namespace wave84 {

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
std::string gxtStr(const uint16_t* s) {
    std::string r;
    for (int i = 0; i < 200 && s[i]; ++i)
        r += s[i] < 0x80 ? (char)s[i] : '?';
    return r;
}

struct Fixture {
    // Scanner.
    alignas(16) unsigned char scannerEnt[0x90];
    int16_t slotsFirst[5][2];
    int16_t slotsSecond[5][2];
    int16_t slotState[5];
    void* currentSlots;
    int16_t playbackState;
    int16_t sectionPlaying;
    void* pSound;
    void* pControlling;
    uint8_t stopping;
    uint8_t disabled;
    float volumeOffset;
    uint32_t nextTime;
    uint32_t playbackStart;
    uint32_t abortTime;
    alignas(16) unsigned char audioEng[0x40];
    alignas(16) unsigned char audioHw[0x40];
    alignas(16) unsigned char soundMgr[0x40];
    void* eventVolPtr;
    int8_t eventVols[256];
    alignas(16) unsigned char camera[0x80];
    void* playerAttached;
    // Shiny + skid (buffer geometri bersama).
    alignas(16) unsigned char shinyTexts[720 * 0x58];
    int32_t numShiny;
    void* handTexVar;
    alignas(16) unsigned char handTex[0x40];
    alignas(16) unsigned char tempVerts[2800 * 0x24];
    uint16_t tempIndices[4200];
    int32_t tempIdxStored;
    int32_t tempVertStored;
    alignas(16) unsigned char skidmarks[32 * 0x158];
    void* skidTexVar;
    alignas(16) unsigned char skidTex[0x40];
    uint16_t skidIndices[96];
    float dnBalance;
    uint32_t timerMs;
    // LoadMonitor.
    alignas(16) unsigned char loadMon[0x2B0];
    alignas(16) unsigned char ped[0x720];
    alignas(16) unsigned char vehicle[0x100];
    // Collision.
    alignas(16) unsigned char collisionEnt[0x27C0];
    int32_t collisionLookup[195][4];
    // WaterCreature.
    alignas(16) unsigned char creature[0x48];
    alignas(16) unsigned char leader[0x48];
    alignas(16) unsigned char leaderObject[0x1F8];
    alignas(16) unsigned char leaderMat[0x40];
    alignas(16) unsigned char objectArena[0x1F8];
    alignas(16) unsigned char objectPool[0x40];
    void* objectPoolPtr;
    alignas(16) unsigned char infos[7 * 0x30];
    uint16_t modelIndex[7];
    uint16_t noTemp;
    int32_t currArea;
    alignas(16) unsigned char rwObject[0x40];
    alignas(16) unsigned char rwFrame[0x60];
    // Stats.
    alignas(16) unsigned char theText[0x40];
    char gString2[512];
    uint16_t gGxtString[512];
    uint16_t gGxtString2[512];
    uint16_t gxtTmp[512];
    char asciiTmp[512];
    alignas(16) unsigned char other[0x80];
    alignas(16) unsigned char other2[0x80];
};
Fixture g_fix[2];
int g_side = 0;
uint32_t* g_skidCol[2][4] = {};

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
        {F.scannerEnt, sizeof F.scannerEnt, "SCANNERENT"},
        {reinterpret_cast<const unsigned char*>(F.slotsFirst),
         sizeof F.slotsFirst, "SLOTS1"},
        {reinterpret_cast<const unsigned char*>(F.slotsSecond),
         sizeof F.slotsSecond, "SLOTS2"},
        {F.audioEng, sizeof F.audioEng, "AUDIOENG"},
        {F.audioHw, sizeof F.audioHw, "AUDIOHW"},
        {F.soundMgr, sizeof F.soundMgr, "SOUNDMGR"},
        {reinterpret_cast<const unsigned char*>(F.eventVols),
         sizeof F.eventVols, "EVENTVOLS"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.shinyTexts, sizeof F.shinyTexts, "SHINY"},
        {F.handTex, sizeof F.handTex, "HANDTEX"},
        {F.tempVerts, sizeof F.tempVerts, "TEMPVERTS"},
        {reinterpret_cast<const unsigned char*>(F.tempIndices),
         sizeof F.tempIndices, "TEMPINDICES"},
        {F.skidmarks, sizeof F.skidmarks, "SKIDMARKS"},
        {F.skidTex, sizeof F.skidTex, "SKIDTEX"},
        {reinterpret_cast<const unsigned char*>(F.skidIndices),
         sizeof F.skidIndices, "SKIDINDICES"},
        {F.loadMon, sizeof F.loadMon, "LOADMON"},
        {F.ped, sizeof F.ped, "PED"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.collisionEnt, sizeof F.collisionEnt, "COLLENT"},
        {F.creature, sizeof F.creature, "CREATURE"},
        {F.leader, sizeof F.leader, "LEADER"},
        {F.leaderObject, sizeof F.leaderObject, "LEADEROBJ"},
        {F.leaderMat, sizeof F.leaderMat, "LEADERMAT"},
        {F.objectArena, sizeof F.objectArena, "OBJECT"},
        {F.objectPool, sizeof F.objectPool, "OBJPOOL"},
        {F.infos, sizeof F.infos, "INFOS"},
        {F.rwObject, sizeof F.rwObject, "RWOBJECT"},
        {F.rwFrame, sizeof F.rwFrame, "RWFRAME"},
        {F.theText, sizeof F.theText, "THETEXT"},
        {reinterpret_cast<const unsigned char*>(F.gString2),
         sizeof F.gString2, "GSTRING2"},
        {reinterpret_cast<const unsigned char*>(F.gGxtString),
         sizeof F.gGxtString, "GGXT"},
        {reinterpret_cast<const unsigned char*>(F.gGxtString2),
         sizeof F.gGxtString2, "GGXT2"},
        {reinterpret_cast<const unsigned char*>(F.gxtTmp),
         sizeof F.gxtTmp, "GXTTMP"},
        {reinterpret_cast<const unsigned char*>(F.asciiTmp),
         sizeof F.asciiTmp, "ASCIITMP"},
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
    Queue bankQ;
    Queue requestQ;
    Queue soundLoadedQ;
    Queue veryBusyQ;
    Queue transformQ;
    Queue pedQ;
    Queue cyclesQ;
    Queue randomQ;
    Queue metricQ;
    Queue randQ;
    Queue allocQ;
    int32_t rwObj = 1;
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
// Scanner / collision audio bersama.
void rec_ReportFrontend(void* self, int32_t event, float a,
                        float b) {
    out("CAudioEngine::ReportFrontendAudioEvent(" + tagPtr(self) +
        ",event=" + num(event) + ",a=" + fnum(a) +
        ",b=" + fnum(b) + ")");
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
void rec_SoundDtor(void* self) {
    out("CAESound::~CAESound(" + tagStack(self) + ")");
}
void* rec_RequestSound(void* mgr, void* sound) {
    std::string mark;
    long long ok = qnext(g_pre.requestQ, 1, mark);
    void* ret = ok ? sound : nullptr;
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
        tagStack(ret) + mark);
    return ret;
}
uint8_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankQ, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) +
        mark);
    return (uint8_t)v;
}
uint8_t rec_SoundLoaded(void* self, uint16_t bank, uint16_t sound,
                        int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.soundLoadedQ, 1, mark);
    out("CAEAudioHardware::IsSoundLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + unum(sound) + "," + num(slot) +
        ")->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_LoadSound(void* self, uint16_t bank, uint16_t sound,
                   int16_t slot) {
    out("CAEAudioHardware::LoadSound(" + tagPtr(self) + "," +
        unum(bank) + "," + unum(sound) + "," + num(slot) + ")");
}
uint8_t rec_VeryBusy() {
    std::string mark;
    long long v = qnext(g_pre.veryBusyQ, 0, mark);
    out("CStreaming::IsVeryBusy()->" + num(v) + mark);
    return (uint8_t)v;
}
int32_t rec_Random(int32_t lo, int32_t hi) {
    std::string mark;
    long long v = qnext(g_pre.randomQ, lo, mark);
    out("CAEAudioUtility::GetRandomNumberInRange(" + num(lo) +
        "," + num(hi) + ")->" + num(v) + mark);
    return (int32_t)v;
}
// RenderWare im3d / render state (shiny + skid).
void rec_LittleTest() { out("LittleTest()"); }
int32_t rec_RenderStateSet(int32_t state, void* value) {
    uintptr_t v = reinterpret_cast<uintptr_t>(value);
    std::string vs = v < 0x100 ? num((long long)v) : tagPtr(value);
    out("RwRenderStateSet(" + num(state) + "," + vs + ")->1");
    return 1;
}
void* rec_Im3DTransform(void* verts, uint32_t numVerts, void* mat,
                        uint32_t flags) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long ok = qnext(g_pre.transformQ, 1, mark);
    void* ret = ok ? (void*)F.other : nullptr;
    out("RwIm3DTransform(" + tagPtr(verts) +
        ",num=" + unum(numVerts) + "," + tagPtr(mat) +
        ",flags=" + unum(flags) + ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_Im3DRenderIndexed(int32_t type, uint16_t* indices,
                              int32_t numIndices) {
    std::string line = "RwIm3DRenderIndexedPrimitive(" + num(type) +
                       "," + tagPtr(indices) +
                       ",num=" + num(numIndices) + ",idx=[";
    int32_t show = numIndices < 12 ? numIndices : 12;
    for (int32_t i = 0; i < show; ++i) {
        if (i) line += ",";
        line += unum(indices[i]);
    }
    if (numIndices > show)
        line += ",...," + unum(indices[numIndices - 1]);
    out(line + "])->1");
    return 1;
}
int32_t rec_Im3DEnd() {
    out("RwIm3DEnd()->1");
    return 1;
}
// LoadMonitor.
void* rec_FindPlayerPed(int32_t player) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long v = qnext(g_pre.pedQ, 1, mark);
    void* ret = v ? (void*)F.ped : nullptr;
    out("FindPlayerPed(" + num(player) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
uint32_t rec_CyclesPerMs() {
    std::string mark;
    long long v = qnext(g_pre.cyclesQ, 1000, mark);
    out("CTimer::GetCyclesPerMillisecond()->" + num(v) + mark);
    return (uint32_t)v;
}
// WaterCreature.
int32_t rec_Rand() {
    std::string mark;
    long long v = qnext(g_pre.randQ, 0, mark);
    out("rand()->" + num(v) + mark);
    return (int32_t)v;
}
void* rec_ObjectNew(unsigned long size) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long ok = qnext(g_pre.allocQ, 1, mark);
    void* ret = ok ? (void*)F.objectArena : nullptr;
    out("CObject::operator new(" + unum(size) +
        ",dealNoMem=" + unum(F.objectPool[0x19]) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
template <int N>
void rec_ObjectVirt(void* self, long arg) {
    std::string line = "ObjectVirt" + num(N) + "(" + tagPtr(self);
    if (N == 5) line += ",arg=" + num(arg & 0xFF);
    out(line + ")");
}
alignas(8) static void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&rec_ObjectVirt<0>),
    reinterpret_cast<void*>(&rec_ObjectVirt<1>),
    reinterpret_cast<void*>(&rec_ObjectVirt<2>),
    reinterpret_cast<void*>(&rec_ObjectVirt<3>),
    reinterpret_cast<void*>(&rec_ObjectVirt<4>),
    reinterpret_cast<void*>(&rec_ObjectVirt<5>),
    reinterpret_cast<void*>(&rec_ObjectVirt<6>),
    reinterpret_cast<void*>(&rec_ObjectVirt<7>),
    reinterpret_cast<void*>(&rec_ObjectVirt<8>),
    reinterpret_cast<void*>(&rec_ObjectVirt<9>),
    reinterpret_cast<void*>(&rec_ObjectVirt<10>),
    reinterpret_cast<void*>(&rec_ObjectVirt<11>),
    reinterpret_cast<void*>(&rec_ObjectVirt<12>),
    reinterpret_cast<void*>(&rec_ObjectVirt<13>),
    reinterpret_cast<void*>(&rec_ObjectVirt<14>),
    reinterpret_cast<void*>(&rec_ObjectVirt<15>),
};
// Model ctor CObject: vptr fabrikasi + field sentinel.
void rec_ObjectCtor(void* self, int32_t model, bool createRw) {
    Fixture& F = g_fix[g_side];
    out("CObject::CObject(" + tagPtr(self) +
        ",model=" + num(model) +
        ",createRw=" + num(createRw ? 1 : 0) + ")");
    if (!self) return;
    std::memset(self, 0x5A, 0x1F8);
    wr<void*>(self, 0x00, (void*)g_fakeVtable);
    wr<float>(self, 0x08, 91.0f);  // transform translate
    wr<float>(self, 0x0C, 92.0f);
    wr<float>(self, 0x10, 93.0f);
    wr<float>(self, 0x14, 0.25f);  // heading
    wr<void*>(self, 0x18, nullptr); // m_pMat
    wr<void*>(self, 0x20,
              g_pre.rwObj ? (void*)F.rwObject : nullptr);
    wr<uint32_t>(self, 0x28, 0x1); // flags: bUsesCollision
    wr<uint32_t>(self, 0x2C, 0xABCD1234u);
    wr<int16_t>(self, 0x32, (int16_t)model);
    wr<uint8_t>(self, 0x4B, 0xEE); // areaCode
    wr<uint32_t>(self, 0x64, 0x6); // physicalFlags bDoGravity+
    wr<uint8_t>(self, 0x1A0, 0xEE); // ObjectCreatedBy
}
void rec_UpdateRwFrame(void* self) {
    out("CEntity::UpdateRwFrame(" + tagPtr(self) + ")");
}
void rec_WorldAdd(void* entity) {
    out("CWorld::Add(" + tagPtr(entity) + ")");
}
void rec_SimpleUpdateRwMatrix(void* self, void* matrix) {
    out("CSimpleTransform::UpdateRwMatrix(" + tagPtr(self) +
        "," + tagPtr(matrix) + ")");
}
void rec_MatrixUpdateRwMatrix(void* self, void* matrix) {
    out("CMatrix::UpdateRwMatrix(" + tagPtr(self) + "," +
        tagPtr(matrix) + ")");
}
// Stats / teks GXT.
uint16_t* rec_TextGet(void* self, const char* key) {
    Fixture& F = g_fix[g_side];
    std::string s = "TXT:" + std::string(key);
    for (size_t i = 0; i < s.size() && i < 500; ++i)
        F.gxtTmp[i] = (uint16_t)s[i];
    F.gxtTmp[s.size() < 500 ? s.size() : 500] = 0;
    out("CText::Get(" + tagPtr(self) + ",\"" + esc(key) +
        "\")->GXTTMP:\"" + s + "\"");
    return F.gxtTmp;
}
char* rec_GxtToAscii(uint16_t* src, uint32_t arg) {
    Fixture& F = g_fix[g_side];
    std::string s = gxtStr(src);
    std::strncpy(F.asciiTmp, s.c_str(), sizeof F.asciiTmp - 1);
    F.asciiTmp[sizeof F.asciiTmp - 1] = '\0';
    out("GxtCharToAscii(" + tagPtr(src) + ":\"" + s +
        "\",arg=" + unum(arg & 0xFF) + ")->ASCIITMP");
    return F.asciiTmp;
}
uint8_t rec_Metric() {
    std::string mark;
    long long v = qnext(g_pre.metricQ, 0, mark);
    out("CLocalisation::Metric()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_GxtStrcpy(uint16_t* dst, const uint16_t* src) {
    out("GxtCharStrcpy(" + tagPtr(dst) + "," + tagPtr(src) +
        ":\"" + gxtStr(src) + "\")");
    int i = 0;
    while (src[i] && i < 500) { dst[i] = src[i]; ++i; }
    dst[i] = 0;
}
void rec_FilterTokens(uint16_t* s) {
    out("CFont::FilterOutTokensFromString(" + tagPtr(s) +
        ":\"" + gxtStr(s) + "\")");
}
void rec_AsciiToGxt(const char* src, uint16_t* dst) {
    out("AsciiToGxtChar(\"" + esc(src) + "\"," + tagPtr(dst) +
        ")");
    int i = 0;
    while (src[i] && i < 500) {
        dst[i] = (uint16_t)(unsigned char)src[i];
        ++i;
    }
    dst[i] = 0;
}

// ------------------------------------------------------------- seed
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    // Scanner: slot pertama/second berbeda, state skip.
    for (int i = 0; i < 5; ++i) {
        F.slotsFirst[i][0] = (int16_t)(100 + i);
        F.slotsFirst[i][1] = (int16_t)(200 + i);
        F.slotsSecond[i][0] = (int16_t)(300 + i);
        F.slotsSecond[i][1] = (int16_t)(400 + i);
        F.slotState[i] = 1;
    }
    F.currentSlots = F.slotsFirst;
    F.playbackState = 7;
    F.sectionPlaying = 0;
    F.pSound = F.other;
    F.pControlling = F.scannerEnt;
    F.stopping = 0;
    F.disabled = 0;
    F.volumeOffset = -2.5f;
    F.nextTime = 111;
    F.playbackStart = 222;
    F.abortTime = 333;
    F.eventVolPtr = F.eventVols;
    for (int i = 0; i < 256; ++i)
        F.eventVols[i] = (int8_t)((i % 41) - 20);
    F.eventVols[164] = -6;
    F.eventVols[116] = -10;
    F.playerAttached = nullptr;
    // Shiny/skid.
    F.numShiny = 0;
    F.handTexVar = F.handTex;
    wr<void*>(F.handTex, 0x00, F.other);
    std::memset(F.tempVerts, 0xEE, sizeof F.tempVerts);
    for (int i = 0; i < 4200; ++i) F.tempIndices[i] = 0xEEEE;
    F.tempIdxStored = 7;
    F.tempVertStored = 9;
    F.skidTexVar = F.skidTex;
    wr<void*>(F.skidTex, 0x00, F.other2);
    for (int i = 0; i < 96; ++i) F.skidIndices[i] = (uint16_t)i;
    F.dnBalance = 0.5f;
    F.timerMs = 1000;
    // LoadMonitor.
    wr<uint32_t>(F.loadMon, 0x00, 1);   // bInFrame
    wr<uint32_t>(F.loadMon, 0x04, 1);
    wr<uint32_t>(F.loadMon, 0x08, 0);   // force off
    wr<int32_t>(F.loadMon, 0x14, 1);    // procLevel med
    wr<int32_t>(F.loadMon, 0x18, 2);    // level to force
    wr<uint32_t>(F.loadMon, 0x20, 1000); // LastTime
    wr<uint32_t>(F.loadMon, 0x24, 3);   // frames
    wr<uint32_t>(F.loadMon, 0x28, 44);  // FPS
    const float peaks[4] = {15.0f, 20.0f, 10.0f, 50.0f};
    for (int i = 0; i < 4; ++i) {
        wr<uint32_t>(F.loadMon, 0x3C + i * 4, 10 + i);
        wr<uint32_t>(F.loadMon, 0x4C + i * 4, 100 + i);
        wr<float>(F.loadMon, 0x5C + i * 4, -1.0f);
        wr<float>(F.loadMon, 0x6C + i * 4, peaks[i]);
        wr<float>(F.loadMon, 0x7C + i * 4, -2.0f);
        wr<float>(F.loadMon, 0x8C + i * 4, 40.0f);
        for (int j = 0; j < 8; ++j)
            wr<uint32_t>(F.loadMon, 0x9C + (i * 8 + j) * 4,
                         (uint32_t)(i * 10 + j));
    }
    wr<float>(F.ped, 0x68, 3.0f);
    wr<float>(F.ped, 0x6C, 4.0f);
    wr<float>(F.ped, 0x70, 0.0f);
    wr<float>(F.vehicle, 0x68, 0.0f);
    wr<float>(F.vehicle, 0x6C, 0.0f);
    wr<float>(F.vehicle, 0x70, 2.0f);
    wr<void*>(F.ped, 0x708, F.vehicle);
    // Collision: lookup netral, history -1, list kosong+guard.
    for (int s = 0; s < 195; ++s) {
        F.collisionLookup[s][0] = s;
        F.collisionLookup[s][1] = s;
        F.collisionLookup[s][2] = 50;
        F.collisionLookup[s][3] = 100;
    }
    for (int i = 0; i < 195; ++i)
        wr<int16_t>(F.collisionEnt, 0x90 + i * 2, -1);
    wr<int32_t>(F.collisionEnt, 0x218, 0);
    unsigned char* guard = F.collisionEnt + 0x220 + 300 * 0x20;
    wr<void*>(guard, 0x10, F.other); // guard terisi: scan berhenti
    wr<uint8_t>(guard, 0x1D, 0xEE);
    // WaterCreature.
    F.objectPoolPtr = F.objectPool;
    F.objectPool[0x19] = 0;
    for (int id = 0; id < 7; ++id) {
        unsigned char* info = F.infos + id * 0x30;
        F.modelIndex[id] = (uint16_t)(500 + id);
        wr<void*>(info, 0x00, &F.modelIndex[id]);
        wr<float>(info, 0x0C, 5.0f);  // minDepth
        wr<float>(info, 0x14, 2.0f);  // minGrouping
        wr<float>(info, 0x18, 6.0f);  // maxGrouping
        wr<float>(info, 0x1C, 1.0f);  // minSpeed
        wr<float>(info, 0x20, 3.0f);  // maxSpeed
    }
    F.noTemp = 10;
    F.currArea = 0x123;
    wr<void*>(F.rwObject, 0x08, F.rwFrame);
    // Creature/leader stale sentinel.
    std::memset(F.creature, 0x5A, sizeof F.creature);
    wr<void*>(F.creature, 0x10, F.other);
    wr<uint8_t>(F.creature, 0x18, 0xEE);
    wr<float>(F.creature, 0x20, -9.0f);
    wr<void*>(F.leader, 0x10, F.leaderObject);
    wr<float>(F.leader, 0x20, 2.5f); // leader m_speed
    wr<void*>(F.leaderObject, 0x18, nullptr);
    wr<float>(F.leaderObject, 0x08, 10.0f);
    wr<float>(F.leaderObject, 0x0C, 20.0f);
    wr<float>(F.leaderObject, 0x10, 30.0f);
    wr<float>(F.leaderObject, 0x14, 0.5f); // heading
    // Stats.
    std::strcpy(F.gString2, "STALE");
    F.gGxtString[0] = 'O'; F.gGxtString[1] = 0;
    F.gGxtString2[0] = 'P'; F.gGxtString2[1] = 0;
    std::memset(F.other, 0x44, sizeof F.other);
    std::memset(F.other2, 0x55, sizeof F.other2);
}

// ------------------------------------------------------------- dump
void dumpScanner() {
    Fixture& F = g_fix[g_side];
    std::string states = "[";
    for (int i = 0; i < 5; ++i) {
        if (i) states += ",";
        states += num(F.slotState[i]);
    }
    out("state scanner playback=" + num(F.playbackState) +
        " section=" + num(F.sectionPlaying) +
        " stopping=" + unum(F.stopping) +
        " disabled=" + unum(F.disabled) +
        " volOff=" + fnum(F.volumeOffset) +
        " next=" + unum(F.nextTime) +
        " start=" + unum(F.playbackStart) +
        " abort=" + unum(F.abortTime) +
        " current=" + tagPtr(F.currentSlots) +
        " controlling=" + tagPtr(F.pControlling) +
        " pSound=" + tagStack(F.pSound) +
        " states=" + states + "]" +
        " slot1_0=" + num(F.slotsFirst[0][0]) + "/" +
        num(F.slotsFirst[0][1]) +
        " slot2_4=" + num(F.slotsSecond[4][0]) + "/" +
        num(F.slotsSecond[4][1]));
}
void dumpVertex(int idx) {
    Fixture& F = g_fix[g_side];
    const unsigned char* v = F.tempVerts + idx * 0x24;
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", rd<uint32_t>(v, 0x18));
    out("state vertex" + num(idx) + " pos=" +
        vnum(reinterpret_cast<const float*>(v)) +
        " normal0=" + fnum(rd<float>(v, 0x0C)) +
        " colour=0x" + buf +
        " u=" + fnum(rd<float>(v, 0x1C)) +
        " v=" + fnum(rd<float>(v, 0x20)));
}
void dumpShiny(int verts) {
    Fixture& F = g_fix[g_side];
    out("state shiny num=" + num(F.numShiny) +
        " idxStored=" + num(F.tempIdxStored) +
        " vertStored=" + num(F.tempVertStored) +
        " handTex=" + tagPtr(F.handTexVar));
    for (int i = 0; i < verts; ++i) dumpVertex(i);
    std::string line = "state tempIndices [";
    int show = verts * 6 / 4;
    if (show > 24) show = 24;
    for (int i = 0; i < show; ++i) {
        if (i) line += ",";
        line += unum(F.tempIndices[i]);
    }
    out(line + "]");
}
void dumpSkid(int verts) {
    Fixture& F = g_fix[g_side];
    out("state skid dn=" + fnum(F.dnBalance) +
        " timer=" + unum(F.timerMs) +
        " skidTex=" + tagPtr(F.skidTexVar));
    for (int i = 0; i < verts; ++i) dumpVertex(i);
}
void dumpLoad() {
    Fixture& F = g_fix[g_side];
    const unsigned char* m = F.loadMon;
    out("state load proc=" + num(rd<int32_t>(m, 0x14)) +
        " force=" + unum(rd<uint32_t>(m, 0x08)) +
        " last=" + unum(rd<uint32_t>(m, 0x20)) +
        " frames=" + unum(rd<uint32_t>(m, 0x24)) +
        " fps=" + unum(rd<uint32_t>(m, 0x28)) +
        " inFrame=" + unum(rd<uint32_t>(m, 0x00)));
    for (int i = 0; i < 4; ++i) {
        std::string hist = "[";
        for (int j = 0; j < 8; ++j) {
            if (j) hist += ",";
            hist += unum(rd<uint32_t>(m, 0x9C + (i * 8 + j) * 4));
        }
        out("state loadType" + num(i) +
            " cycles=" + unum(rd<uint32_t>(m, 0x3C + i * 4)) +
            " max=" + unum(rd<uint32_t>(m, 0x4C + i * 4)) +
            " smoothed=" + fnum(rd<float>(m, 0x5C + i * 4)) +
            " normalized=" + fnum(rd<float>(m, 0x7C + i * 4)) +
            " averaged=" + fnum(rd<float>(m, 0x8C + i * 4)) +
            " history=" + hist + "]");
    }
}
void dumpCollision(int entries) {
    Fixture& F = g_fix[g_side];
    out("state collision active=" +
        num(rd<int32_t>(F.collisionEnt, 0x218)) +
        " hist10=" + num(rd<int16_t>(F.collisionEnt, 0x90 + 20)) +
        " hist62=" + num(rd<int16_t>(F.collisionEnt, 0x90 + 124)) +
        " hist188=" +
        num(rd<int16_t>(F.collisionEnt, 0x90 + 376)) +
        " hist192=" +
        num(rd<int16_t>(F.collisionEnt, 0x90 + 384)) +
        " hist193=" +
        num(rd<int16_t>(F.collisionEnt, 0x90 + 386)) +
        " hist194=" +
        num(rd<int16_t>(F.collisionEnt, 0x90 + 388)));
    for (int i = 0; i < entries; ++i) {
        const unsigned char* e =
            F.collisionEnt + 0x220 + i * 0x20;
        out("state collEntry" + num(i) +
            " a=" + tagPtr(rd<void*>(e, 0x00)) +
            " b=" + tagPtr(rd<void*>(e, 0x08)) +
            " sound=" + tagStack(rd<void*>(e, 0x10)) +
            " loopStop=" + unum(rd<uint32_t>(e, 0x18)) +
            " status=" + num(rd<int8_t>(e, 0x1C)) +
            " surf=" + unum(rd<uint8_t>(e, 0x1D)) + "/" +
            unum(rd<uint8_t>(e, 0x1E)));
    }
    const unsigned char* guard =
        F.collisionEnt + 0x220 + 300 * 0x20;
    out("state collGuard sound=" +
        tagPtr(rd<void*>(guard, 0x10)) +
        " surfA=" + unum(rd<uint8_t>(guard, 0x1D)));
}
void dumpWater(Vec3 pos, uint8_t ret) {
    Fixture& F = g_fix[g_side];
    const unsigned char* cr = F.creature;
    out("state water ret=" + unum(ret) +
        " pos=" + vnum3(pos) +
        " noTemp=" + unum(F.noTemp) +
        " dealNoMem=" + unum(F.objectPool[0x19]) +
        " creatureObj=" + tagPtr(rd<void*>(cr, 0x10)) +
        " id=" + unum(rd<uint8_t>(cr, 0x18)) +
        " delete=" + unum(rd<uint8_t>(cr, 0x19)) +
        " burstMult=" + num(rd<int8_t>(cr, 0x1A)) +
        " speed=" + fnum(rd<float>(cr, 0x20)) +
        " leader=" + tagPtr(rd<void*>(cr, 0x28)) +
        " offset=" +
        vnum(reinterpret_cast<const float*>(cr + 0x30)) +
        " heading=" + fnum(rd<float>(cr, 0x3C)) +
        " processing=" + unum(rd<uint8_t>(cr, 0x40)));
    void* obj = rd<void*>(cr, 0x10);
    if (obj == F.objectArena) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "%08x",
                      rd<uint32_t>(obj, 0x28));
        out("state object pos=" +
            vnum(reinterpret_cast<const float*>(
                static_cast<const unsigned char*>(obj) + 0x08)) +
            " heading=" + fnum(rd<float>(obj, 0x14)) +
            " mat=" + tagPtr(rd<void*>(obj, 0x18)) +
            " rw=" + tagPtr(rd<void*>(obj, 0x20)) +
            " flags=0x" + buf +
            " model=" + num(rd<int16_t>(obj, 0x32)) +
            " area=" + unum(rd<uint8_t>(obj, 0x4B)) +
            " physFlags=" + unum(rd<uint32_t>(obj, 0x64)) +
            " createdBy=" + unum(rd<uint8_t>(obj, 0x1A0)));
    }
}
void dumpStats() {
    Fixture& F = g_fix[g_side];
    out("state stats gString2=\"" + esc(F.gString2) +
        "\" gGxt=\"" + gxtStr(F.gGxtString) +
        "\" gGxt2=\"" + gxtStr(F.gGxtString2) + "\"");
}
void seedShinyEntry(int idx, uint8_t type, uint8_t r, uint8_t g,
                    uint8_t b, float base) {
    Fixture& F = g_fix[g_side];
    unsigned char* e = F.shinyTexts + idx * 0x58;
    for (int v = 0; v < 4; ++v) {
        wr<float>(e, v * 0x0C + 0x00, base + v);
        wr<float>(e, v * 0x0C + 0x04, base + 10 + v);
        wr<float>(e, v * 0x0C + 0x08, base + 20 + v);
        wr<float>(e, 0x30 + v * 8, 0.1f * (v + 1));
        wr<float>(e, 0x34 + v * 8, 0.2f * (v + 1));
    }
    wr<float>(e, 0x50, 99.0f);
    wr<uint8_t>(e, 0x54, type);
    wr<uint8_t>(e, 0x55, r);
    wr<uint8_t>(e, 0x56, g);
    wr<uint8_t>(e, 0x57, b);
}
void seedSkidSlot(int idx, uint8_t status, int32_t type,
                  int16_t numPoints, uint32_t fade, uint32_t remove) {
    Fixture& F = g_fix[g_side];
    unsigned char* s = F.skidmarks + idx * 0x158;
    for (int p = 0; p < 16; ++p) {
        wr<float>(s, p * 0x0C + 0x00, 10.0f * idx + p);
        wr<float>(s, p * 0x0C + 0x04, 100.0f + p);
        wr<float>(s, p * 0x0C + 0x08, 5.0f + p);
        wr<float>(s, 0xC0 + p * 4, 0.5f);
        wr<float>(s, 0x100 + p * 4, -0.25f);
    }
    wr<uint32_t>(s, 0x148, fade);
    wr<uint32_t>(s, 0x14C, remove);
    wr<int32_t>(s, 0x150, type);
    wr<int16_t>(s, 0x154, numPoints);
    wr<uint8_t>(s, 0x156, status);
}
void seedSkidColours(int side) {
    // DEFAULT/MUD/SAND/BLOOD berbeda agar urutan tabel terlihat.
    const uint32_t cols[4] = {0xC81E140A, 0xC83C3228, 0xC85A5046,
                              0xC8786E64};
    for (int i = 0; i < 4; ++i)
        if (g_skidCol[side][i]) *g_skidCol[side][i] = cols[i];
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

constexpr uint32_t kM_play = 1u << 0;
constexpr uint32_t kM_shiny = 1u << 1;
constexpr uint32_t kM_skid = 1u << 2;
constexpr uint32_t kM_load = 1u << 3;
constexpr uint32_t kM_coll = 1u << 4;
constexpr uint32_t kM_water = 1u << 5;
constexpr uint32_t kM_service = 1u << 6;
constexpr uint32_t kM_stats = 1u << 7;
constexpr uint32_t kM_scanner = kM_play | kM_service;
constexpr uint32_t kM_render = kM_shiny | kM_skid;
constexpr uint32_t kM_sound = kM_play | kM_coll;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN12CAudioEngine24ReportFrontendAudioEventEiff", nullptr,
     reinterpret_cast<void*>(&rec_ReportFrontend), kM_scanner},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     nullptr, reinterpret_cast<void*>(&rec_SoundInit), kM_sound},
    {"_ZN8CAESoundD1Ev", "_ZN8CAESoundD2Ev",
     reinterpret_cast<void*>(&rec_SoundDtor), kM_sound},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound", nullptr,
     reinterpret_cast<void*>(&rec_RequestSound), kM_sound},
    {"_ZN16CAEAudioHardware13IsSoundLoadedEtts", nullptr,
     reinterpret_cast<void*>(&rec_SoundLoaded), kM_service},
    {"_ZN16CAEAudioHardware9LoadSoundEtts", nullptr,
     reinterpret_cast<void*>(&rec_LoadSound), kM_service},
    {"_ZN10CStreaming10IsVeryBusyEv", nullptr,
     reinterpret_cast<void*>(&rec_VeryBusy), kM_service},
    {"_Z10LittleTestv", nullptr,
     reinterpret_cast<void*>(&rec_LittleTest), kM_render},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderStateSet), kM_render},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     nullptr, reinterpret_cast<void*>(&rec_Im3DTransform),
     kM_render},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
     nullptr, reinterpret_cast<void*>(&rec_Im3DRenderIndexed),
     kM_render},
    {"_Z9RwIm3DEndv", nullptr,
     reinterpret_cast<void*>(&rec_Im3DEnd), kM_render},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_load},
    {"_ZN6CTimer23GetCyclesPerMillisecondEv", nullptr,
     reinterpret_cast<void*>(&rec_CyclesPerMs), kM_load},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts", nullptr,
     reinterpret_cast<void*>(&rec_BankLoaded), kM_coll},
    {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", nullptr,
     reinterpret_cast<void*>(&rec_Random), kM_coll},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     kM_water},
    {"_ZN7CObjectnwEm", nullptr,
     reinterpret_cast<void*>(&rec_ObjectNew), kM_water},
    {"_ZN7CObjectC1Eib", "_ZN7CObjectC2Eib",
     reinterpret_cast<void*>(&rec_ObjectCtor), kM_water},
    {"_ZN7CEntity13UpdateRwFrameEv", nullptr,
     reinterpret_cast<void*>(&rec_UpdateRwFrame), kM_water},
    {"_ZN6CWorld3AddEP7CEntity", nullptr,
     reinterpret_cast<void*>(&rec_WorldAdd), kM_water},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
     nullptr, reinterpret_cast<void*>(&rec_SimpleUpdateRwMatrix),
     kM_water},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", nullptr,
     reinterpret_cast<void*>(&rec_MatrixUpdateRwMatrix),
     kM_water},
    {"_ZN5CText3GetEPKc", nullptr,
     reinterpret_cast<void*>(&rec_TextGet), kM_stats},
    {"_Z14GxtCharToAsciiPth", "_Z14GxtCharToAsciiPtt",
     reinterpret_cast<void*>(&rec_GxtToAscii), kM_stats},
    {"_ZN13CLocalisation6MetricEv", nullptr,
     reinterpret_cast<void*>(&rec_Metric), kM_stats},
    {"_Z13GxtCharStrcpyPtPKt", "_Z12GxtCharStrcpyPtPKt",
     reinterpret_cast<void*>(&rec_GxtStrcpy), kM_stats},
    {"_ZN5CFont25FilterOutTokensFromStringEPt",
     "_ZN5CFont26FilterOutTokensFromStringEPt",
     reinterpret_cast<void*>(&rec_FilterTokens), kM_stats},
    {"_Z14AsciiToGxtCharPKcPt", nullptr,
     reinterpret_cast<void*>(&rec_AsciiToGxt), kM_stats},
};

using PlayFn = void (*)(void*);
using RenderFn = void (*)();
using LoadFn = void (*)(void*);
using CollFn = void (*)(void*, void*, void*, uint8_t, uint8_t,
                        float, Vec3*);
using WaterFn = uint8_t (*)(void*, int32_t, Vec3*, void*, float,
                            float);
using ServiceFn = void (*)();
using StatsFn = void (*)(char*, void*, int32_t, void*, int32_t);
struct Fns {
    PlayFn play[2];
    RenderFn shiny[2];
    RenderFn skid[2];
    LoadFn load[2];
    CollFn coll[2];
    WaterFn water[2];
    ServiceFn service[2];
    StatsFn stats[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN27CAEPoliceScannerAudioEntity18PlayLoadedDialogueEv",
                f.play[0], f.play[1]) ||
        !c.pair("_ZN11CShinyTexts6RenderEv", f.shiny[0],
                f.shiny[1]) ||
        !c.pair("_ZN10CSkidmarks6RenderEv", f.skid[0],
                f.skid[1]) ||
        !c.pair("_ZN12CLoadMonitor8EndFrameEv", f.load[0],
                f.load[1]) ||
        !c.pair("_ZN23CAECollisionAudioEntity25PlayOneShotCollisionSoundEP7CEntityS1_hhfR7CVector",
                f.coll[0], f.coll[1]) ||
        !c.pair("_ZN15WaterCreature_c4InitEiP7CVectorPS_ff",
                f.water[0], f.water[1]) ||
        !c.pair("_ZN27CAEPoliceScannerAudioEntity7ServiceEv",
                f.service[0], f.service[1]) ||
        !c.pair("_ZN6CStats13BuildStatLineEPcPviS1_i",
                f.stats[0], f.stats[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.play[side]);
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
                    (std::string("w84 slot GOT ") +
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
            {"_ZN27CAEPoliceScannerAudioEntity28s_NextNewScannerDialogueTimeE",
             nullptr, (void*)&F.nextTime, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity18s_bScannerDisabledE",
             "_ZN27CAEPoliceScannerAudioEntity17s_bScannerDisabledE",
             (void*)&F.disabled, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity23s_nScannerPlaybackStateE",
             "_ZN27CAEPoliceScannerAudioEntity21s_nScannerPlaybackStateE",
             (void*)&F.playbackState, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity16s_pPSControllingE",
             nullptr, (void*)&F.pControlling, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity18s_ScannerSlotFirstE",
             nullptr, (void*)F.slotsFirst, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity19s_ScannerSlotSecondE",
             nullptr, (void*)F.slotsSecond, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity11s_SlotStateE",
             nullptr, (void*)F.slotState, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity15s_pCurrentSlotsE",
             nullptr, (void*)&F.currentSlots, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity20s_nPlaybackStartTimeE",
             nullptr, (void*)&F.playbackStart, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity20s_nAbortPlaybackTimeE",
             nullptr, (void*)&F.abortTime, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity17s_nSectionPlayingE",
             nullptr, (void*)&F.sectionPlaying, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity8s_pSoundE", nullptr,
             (void*)&F.pSound, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity18s_bStoppingScannerE",
             nullptr, (void*)&F.stopping, kM_scanner},
            {"_ZN27CAEPoliceScannerAudioEntity15s_fVolumeOffsetE",
             nullptr, (void*)&F.volumeOffset, kM_scanner},
            {"AudioEngine", nullptr, (void*)F.audioEng,
             kM_scanner},
            {"AEAudioHardware", nullptr, (void*)F.audioHw,
             kM_service | kM_coll},
            {"AESoundManager", nullptr, (void*)F.soundMgr,
             kM_sound},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE",
             "_ZN14CAEAudioEntity21m_pAudioEventVolumesE",
             (void*)&F.eventVolPtr, kM_play | kM_coll},
            {"TheCamera", nullptr, (void*)F.camera, kM_service},
            {"_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE",
             "_ZN21CAEVehicleAudioEntity24s_pPlayerAttachedForRadioE",
             (void*)&F.playerAttached, kM_service},
            {"_ZN11CShinyTexts11aShinyTextsE", nullptr,
             (void*)F.shinyTexts, kM_shiny},
            {"_ZN11CShinyTexts13NumShinyTextsE", nullptr,
             (void*)&F.numShiny, kM_shiny},
            {"gpHandManTex", nullptr, (void*)&F.handTexVar,
             kM_shiny},
            {"TempVertexBuffer", nullptr, (void*)F.tempVerts,
             kM_render},
            {"TempBufferRenderIndexList", nullptr,
             (void*)F.tempIndices, kM_shiny},
            {"TempBufferIndicesStored", nullptr,
             (void*)&F.tempIdxStored, kM_shiny},
            {"TempBufferVerticesStored", nullptr,
             (void*)&F.tempVertStored, kM_shiny},
            {"_ZN10CSkidmarks10aSkidmarksE", nullptr,
             (void*)F.skidmarks, kM_skid},
            {"_ZL9gpSkidTex", nullptr, (void*)&F.skidTexVar,
             kM_skid},
            {"_ZL17SkidmarkIndexList", nullptr,
             (void*)F.skidIndices, kM_skid},
            {"_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE",
             nullptr, (void*)&F.dnBalance, kM_skid},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs,
             kM_scanner | kM_skid | kM_load},
            {"gCollisionLookup", nullptr,
             (void*)F.collisionLookup, kM_coll},
            {"_ZN7CObject14nNoTempObjectsE", nullptr,
             (void*)&F.noTemp, kM_water},
            {"_ZN22WaterCreatureManager_c21ms_waterCreatureInfosE",
             nullptr, (void*)F.infos, kM_water},
            {"_ZN6CPools14ms_pObjectPoolE", nullptr,
             (void*)&F.objectPoolPtr, kM_water},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_water},
            {"TheText", nullptr, (void*)F.theText, kM_stats},
            {"gString2", nullptr, (void*)F.gString2, kM_stats},
            {"gGxtString", nullptr, (void*)F.gGxtString,
             kM_stats},
            {"gGxtString2", nullptr, (void*)F.gGxtString2,
             kM_stats},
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
                    (std::string("w84 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    if (want & kM_skid) {
        // Storage warna asli (tabel pointer .rodata, bukan GOT).
        const char* names[4] = {"SKID_COLOR_DEFAULT",
                                "SKID_COLOR_MUD",
                                "SKID_COLOR_SAND",
                                "SKID_COLOR_BLOOD"};
        for (int i = 0; i < 4; ++i) {
            g_skidCol[0][i] = c.orig<uint32_t*>(names[i]);
            g_skidCol[1][i] = c.rev<uint32_t*>(names[i]);
            bool found = g_skidCol[0][i] && g_skidCol[1][i];
            c.check(found,
                    (std::string("w84 storage ") + names[i])
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w84 GOT patch sink+global sisa-kecil");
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

} // namespace wave84

// ------------------------------------------------------------- cases
DT_TEST(wave84, w84_scanner_play,
        "_ZN27CAEPoliceScannerAudioEntity18PlayLoadedDialogueEv") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_play)) return;
    script(c,
           {"ReportFrontendAudioEvent(AUDIOENG,event=49,a=-2.50000",
            "ReportFrontendAudioEvent(AUDIOENG,event=48,a=0.00000",
            "state scanner playback=2 section=1",
            "abort=6000 current=SLOTS2",
            "states=[1,1,1,2,1]"},
           {"CAESound::Initialise", ":EMPTY"},
           "w84 play seksi0 tak-loaded",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.slotsSecond[2][0] = -1; // PlayState -> 1
               F.slotsSecond[3][1] = -1; // PlayState -> 2
               f.play[side](F.scannerEnt);
               dumpScanner();
           });
    script(c,
           {"event=49", "event=48",
            "state scanner playback=0 section=1",
            "next=11000", "current=null controlling=null",
            "slot1_0=-1/-1 slot2_4=-1/-1"},
           {"CAESound::Initialise", ":EMPTY"},
           "w84 play seksi1 finished",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.sectionPlaying = 1;
               F.stopping = 1;
               f.play[side](F.scannerEnt);
               dumpScanner();
           });
    script(c,
           {"CAESound::Initialise(STACK,bank=35,sound=202",
            "vol=-8.50000", "env=263",
            "RequestNewSound(SOUNDMGR,STACK,bank=35",
            "event=164,client=2.00000",
            "state scanner playback=7", "pSound=STACK",
            "states=[1,1,5,3,3]"},
           {"ReportFrontendAudioEvent", ":EMPTY"},
           "w84 play loaded sukses",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.slotState[2] = 3;
               F.slotState[3] = 3;
               F.slotState[4] = 3;
               g_pre.requestQ.set({1});
               f.play[side](F.scannerEnt);
               dumpScanner();
           });
    script(c,
           {"CAESound::Initialise(STACK,bank=36,sound=203",
            "client=3.00000", ")->null",
            "states=[3,5,1,3,1]", "playback=7"},
           {"bank=33", "ReportFrontendAudioEvent", ":EMPTY"},
           "w84 play state5 geser request null",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.slotState[0] = 3;
               F.slotState[1] = 5;
               F.slotState[3] = 3;
               g_pre.requestQ.set({0});
               f.play[side](F.scannerEnt);
               dumpScanner();
           });
    script(c,
           {"event=49", "state scanner playback=2 section=1",
            "states=[1,1,1,1,1]"},
           {"CAESound::Initialise", ":EMPTY"},
           "w84 play semua state5",
           [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 5; ++i) F.slotState[i] = 5;
               f.play[side](F.scannerEnt);
               dumpScanner();
           });
}

DT_TEST(wave84, w84_shiny_render, "_ZN11CShinyTexts6RenderEv") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_shiny)) return;
    script(c,
           {"state shiny num=0 idxStored=7 vertStored=9"},
           {"RwRenderStateSet", "LittleTest"},
           "w84 shiny count0",
           [&](int side) {
               (void)side;
               f.shiny[side]();
               dumpShiny(0);
           });
    script(c,
           {"RwRenderStateSet(20,1)", "RwRenderStateSet(8,0)",
            "RwRenderStateSet(10,2)", "RwRenderStateSet(11,2)",
            "RwRenderStateSet(12,0)", "RwRenderStateSet(8,1)",
            "RwRenderStateSet(10,5)", "RwRenderStateSet(11,6)",
            "state shiny num=0 idxStored=0 vertStored=0"},
           {"LittleTest", "RwIm3DTransform"},
           "w84 shiny count negatif",
           [&](int side) {
               g_fix[side].numShiny = -3;
               f.shiny[side]();
               dumpShiny(0);
           });
    script(c,
           {"RwRenderStateSet(1,OTHER)",
            "LittleTest()",
            "RwIm3DTransform(TEMPVERTS,num=8,null,flags=1)->OTHER",
            "RwIm3DRenderIndexedPrimitive(3,TEMPINDICES,num=12",
            "idx=[0,1,2,2,1,3,4,5,6,6,5,7]",
            "RwIm3DEnd()",
            "state vertex0 pos=(1.00000,11.00000,21.00000)",
            "colour=0xff1e140a",
            "state shiny num=0 idxStored=0 vertStored=0"},
           {":EMPTY"},
           "w84 shiny campuran sukses",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numShiny = 4;
               seedShinyEntry(0, 2, 1, 2, 3, 100.0f); // WINDOW
               seedShinyEntry(1, 1, 10, 20, 30, 1.0f);
               seedShinyEntry(2, 0, 4, 5, 6, 200.0f); // NONE
               seedShinyEntry(3, 1, 40, 50, 60, 50.0f);
               g_pre.transformQ.set({1});
               f.shiny[side]();
               dumpShiny(8);
           });
    script(c,
           {"RwIm3DTransform(TEMPVERTS,num=4,null,flags=1)->null",
            "state shiny num=0 idxStored=0 vertStored=0"},
           {"RwIm3DRenderIndexedPrimitive", "RwIm3DEnd", ":EMPTY"},
           "w84 shiny transform gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numShiny = 1;
               seedShinyEntry(0, 1, 7, 8, 9, 3.0f);
               g_pre.transformQ.set({0});
               f.shiny[side]();
               dumpShiny(4);
           });
    script(c,
           {"RwIm3DTransform(TEMPVERTS,num=1988,null,flags=1)",
            "RwIm3DRenderIndexedPrimitive(3,TEMPINDICES,num=2982",
            "RwIm3DTransform(TEMPVERTS,num=812,null,flags=1)",
            "num=1218",
            "state shiny num=0 idxStored=0 vertStored=0"},
           {":EMPTY"},
           "w84 shiny flush kapasitas",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numShiny = 700;
               for (int i = 0; i < 700; ++i)
                   seedShinyEntry(i, 1, 1, 2, 3, (float)i);
               g_pre.transformQ.set({1, 1});
               f.shiny[side]();
               dumpShiny(4);
           });
}

DT_TEST(wave84, w84_skid_render, "_ZN10CSkidmarks6RenderEv") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_skid)) return;
    script(c,
           {"RwRenderStateSet(8,0)", "RwRenderStateSet(12,1)",
            "RwRenderStateSet(10,5)", "RwRenderStateSet(11,6)",
            "RwRenderStateSet(14,1)",
            "RwRenderStateSet(1,OTHER2)",
            "RwRenderStateSet(12,0)", "RwRenderStateSet(8,1)",
            "RwRenderStateSet(6,1)"},
           {"LittleTest", "RwIm3DTransform"},
           "w84 skid semua empty",
           [&](int side) {
               seedSkidColours(side);
               f.skid[side]();
               dumpSkid(0);
           });
    script(c,
           {"RwIm3DTransform(TEMPVERTS,num=6,null,flags=1)->OTHER",
            "RwIm3DRenderIndexedPrimitive(3,SKIDINDICES,num=12",
            "RwIm3DTransform(TEMPVERTS,num=4,null,flags=1)->OTHER",
            "state vertex0 pos=(10.50000,100.25000,5.10000)"},
           {":EMPTY"},
           "w84 skid active inactive fade",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSkidColours(side);
               // ACTIVE tipe0 DEFAULT, 2 titik.
               seedSkidSlot(0, 1, 0, 2, 2000, 4000);
               // INACTIVE tipe1 MUD, lewat fade: alpha parsial.
               seedSkidSlot(1, 2, 1, 1, 500, 1500);
               // ACTIVE tipe4 (>=4 hitam), NumPoints 0 dilewati.
               seedSkidSlot(2, 1, 4, 0, 2000, 4000);
               g_pre.transformQ.set({1, 1});
               f.skid[side]();
               dumpSkid(6);
               (void)F;
           });
    script(c,
           {"RwIm3DTransform(TEMPVERTS,num=4,null,flags=1)->null",
            "state vertex2"},
           {"RwIm3DRenderIndexedPrimitive", "RwIm3DEnd", ":EMPTY"},
           "w84 skid transform gagal tipe2",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSkidColours(side);
               F.dnBalance = 1.0f; // skala 0.4
               // INACTIVE tipe2 SAND sebelum fade: alpha 255.
               seedSkidSlot(0, 2, 2, 1, 2000, 4000);
               // ACTIVE tipe3 BLOOD sesudahnya tidak digambar
               // karena transform pertama gagal? Tidak: loop
               // lanjut; beri transform kedua sukses.
               seedSkidSlot(1, 1, 3, 1, 2000, 4000);
               g_pre.transformQ.set({0, 1});
               f.skid[side]();
               dumpSkid(4);
           });
}

DT_TEST(wave84, w84_load_endframe,
        "_ZN12CLoadMonitor8EndFrameEv") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_load)) return;
    script(c,
           {"FindPlayerPed(-1)->null",
            "state load proc=1", "frames=4", "fps=44",
            "state loadType3 cycles=13 max=103"},
           {"GetCyclesPerMillisecond", ":EMPTY"},
           "w84 load ped null tengah detik",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 1500; // elapsed 500
               g_pre.pedQ.set({0});
               f.load[side](F.loadMon);
               dumpLoad();
           });
    script(c,
           {"FindPlayerPed(-1)->PED",
            "state loadType3 cycles=250 max=250",
            "last=4000 frames=0 fps=44"},
           {"GetCyclesPerMillisecond", ":EMPTY"},
           "w84 load kecepatan ped stall",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 4000; // elapsed 3000 > 2000
               g_pre.pedQ.set({1});
               f.load[side](F.loadMon);
               dumpLoad();
           });
    script(c,
           {"state loadType3 cycles=100 max=103",
            "state load proc=2", "frames=0 fps=0",
            "GetCyclesPerMillisecond()->1000"},
           {":EMPTY"},
           "w84 load kendaraan rollover fps0",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 2000; // elapsed 1000
               F.ped[0x585] = 1; // bInVehicle
               wr<uint32_t>(F.loadMon, 0x24, 0); // frames 0
               // cycles besar tipe0 agar rasio high.
               wr<uint32_t>(F.loadMon, 0x3C, 9000);
               wr<float>(F.loadMon, 0x8C, 9000.0f);
               g_pre.pedQ.set({1});
               g_pre.cyclesQ.set({1000, 1000, 1000, 1000});
               f.load[side](F.loadMon);
               dumpLoad();
           });
    script(c,
           {"state load proc=2", "frames=0 fps=3",
            "smoothed=nan"},
           {":EMPTY"},
           "w84 load rollover max0 paksa",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 3000; // elapsed 2000 batas rollover
               wr<uint32_t>(F.loadMon, 0x08, 1); // force
               wr<uint32_t>(F.loadMon, 0x4C, 0); // max tipe0 = 0
               wr<uint32_t>(F.loadMon, 0x3C, 0);
               g_pre.pedQ.set({0});
               g_pre.cyclesQ.set({500, 500, 500, 500});
               f.load[side](F.loadMon);
               dumpLoad();
           });
    script(c,
           {"state load proc=2", "frames=4"},
           {"GetCyclesPerMillisecond", ":EMPTY"},
           "w84 load elapsed999 paksa tengah",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timerMs = 1999; // elapsed 999
               wr<uint32_t>(F.loadMon, 0x08, 1);
               g_pre.pedQ.set({0});
               f.load[side](F.loadMon);
               dumpLoad();
           });
}

DT_TEST(wave84, w84_collision_oneshot,
        "_ZN23CAECollisionAudioEntity25PlayOneShotCollisionSoundEP7CEntityS1_hhfR7CVector") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_coll)) return;
    script(c,
           {"CAESound::~CAESound(STACK)",
            "state collision active=0"},
           {"CAESound::Initialise", "IsSoundBankLoaded", ":EMPTY"},
           "w84 coll surface lewat 194",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            200, 201, 1.0f, &pos);
               dumpCollision(1);
           });
    script(c,
           {"IsSoundBankLoaded(AUDIOHW,296,29)->0",
            "state collision active=0"},
           {"CAESound::Initialise", ":EMPTY"},
           "w84 coll 192 bank mati",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({0});
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            192, 192, 0.5f, &pos);
               dumpCollision(1);
           });
    script(c,
           {"IsSoundBankLoaded(AUDIOHW,296,29)->1",
            "CAESound::Initialise(STACK,bank=29,sound=192",
            "env=1060", "hist192=192",
            "state collision active=2",
            "state collEntry0 a=OTHER b=OTHER2 sound=STACK",
            "status=1 surf=192/192"},
           {":EMPTY"},
           "w84 coll 192 pasangan volume x5",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               g_pre.bankQ.set({1, 1});
               g_pre.requestQ.set({1, 1});
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            192, 192, 0.5f, &pos);
               dumpCollision(2);
           });
    script(c,
           {"state collision active=0"},
           {"CAESound::Initialise", "IsSoundBankLoaded", ":EMPTY"},
           "w84 coll 192 sebelah return",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, 3.0f};
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            192, 10, 1.0f, &pos);
               dumpCollision(1);
           });
    script(c,
           {"IsSoundBankLoaded(AUDIOHW,226,29)->1",
            "IsSoundBankLoaded(AUDIOHW,160,29)->1",
            "sound=194", "sound=193", "hist194=194",
            "hist193=193", "state collision active=1"},
           {":EMPTY"},
           "w84 coll 194 193 request null",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{4.0f, 5.0f, 6.0f};
               // Threshold kecil: playTime dipotong + vol log10.
               F.collisionLookup[194][2] = 10;
               F.collisionLookup[193][2] = 20;
               g_pre.bankQ.set({1, 1});
               g_pre.requestQ.set({1, 0});
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            194, 193, 0.1f, &pos);
               dumpCollision(2);
           });
    script(c,
           {"sound=188", "hist188=188", "hist62=62",
            "state collision active=3"},
           {":EMPTY"},
           "w84 coll 188 62 kali10 random",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{7.0f, 8.0f, 9.0f};
               // Choose 62: min!=max, history awal 63 memaksa
               // random pertama (63) diulang.
               F.collisionLookup[62][0] = 60;
               F.collisionLookup[62][1] = 65;
               wr<int16_t>(F.collisionEnt, 0x90 + 124, 63);
               // Entri0 terisi: AddToList mulai entri1.
               wr<void*>(F.collisionEnt + 0x220, 0x10, F.other);
               wr<int32_t>(F.collisionEnt, 0x218, 1);
               g_pre.randomQ.set({63, 62});
               g_pre.requestQ.set({1, 1});
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            188, 62, 0.5f, &pos);
               dumpCollision(3);
           });
    script(c,
           {"state collision active=0", "hist10=-1"},
           {"CAESound::Initialise", ":EMPTY"},
           "w84 coll playtime lewat dan vol rendah",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 1.0f, 1.0f};
               // Volume nol: playTime=100 >99 dilewati dua sisi.
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            10, 11, 0.0f, &pos);
               // Event volume sangat rendah: volDb <= -100.
               F.eventVols[116] = -100;
               f.coll[side](F.collisionEnt, F.other, F.other2,
                            10, 11, 0.5f, &pos);
               dumpCollision(1);
           });
}

DT_TEST(wave84, w84_water_init,
        "_ZN15WaterCreature_c4InitEiP7CVectorPS_ff") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_water)) return;
    script(c,
           {"state water ret=0", "noTemp=150"},
           {"rand()", "CObject::operator new", ":EMPTY"},
           "w84 water temp penuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.noTemp = 150;
               Vec3 pos{1.0f, 2.0f, -10.0f};
               uint8_t ret = f.water[side](F.creature, 1, &pos,
                                           nullptr, 0.0f, 10.0f);
               dumpWater(pos, ret);
           });
    script(c,
           {"state water ret=0 pos=(1.00000,2.00000,-10.00000)"},
           {"rand()", "CObject::operator new", ":EMPTY"},
           "w84 water gerbang kedalaman gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, -10.0f};
               // high=0-5=-5, low=max(0-100+2,-50)=-50: lolos.
               // depth kecil: low=max(-8,-50)=-8, high=-5 lolos.
               // minDepth besar yang menggagalkan:
               wr<float>(F.infos + 1 * 0x30, 0x0C, 100.0f);
               uint8_t ret = f.water[side](F.creature, 1, &pos,
                                           nullptr, 0.0f, 10.0f);
               dumpWater(pos, ret);
           });
    script(c,
           {"rand()->1073741824",
            "CObject::operator new(504,dealNoMem=1)->OBJECT",
            "CObject::CObject(OBJECT,model=503,createRw=0)",
            "ObjectVirt5(OBJECT,arg=1)",
            "CSimpleTransform::UpdateRwMatrix(OBJECT+0x08,RWFRAME+0x20)",
            "CEntity::UpdateRwFrame(OBJECT)",
            "CWorld::Add(OBJECT)",
            "state water ret=1", "noTemp=11", "id=3",
            "area=35", "createdBy=5"},
           {":EMPTY", "ObjectVirt4", "ObjectVirt6"},
           "w84 water leaderless jellyfish",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, -10.0f};
               // rand: kedalaman, heading, speed (setengah skala).
               g_pre.randQ.set({1073741824, 1073741824,
                                1073741824});
               g_pre.allocQ.set({1});
               uint8_t ret = f.water[side](F.creature, 3, &pos,
                                           nullptr, 0.0f, 10.0f);
               dumpWater(pos, ret);
           });
    script(c,
           {"CObject::CObject(OBJECT,model=501,createRw=0)",
            "state water ret=1", "leader=LEADER",
            "heading=0.50000"},
           {":EMPTY"},
           "w84 water follower leader",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{10.0f, 20.0f, -5.0f};
               // a,b,c,dist,speed.
               g_pre.randQ.set({1073741824, 1073741824,
                                1073741824, 1073741824,
                                1073741824});
               g_pre.allocQ.set({1});
               uint8_t ret = f.water[side](F.creature, 1, &pos,
                                           F.leader, 0.0f, 10.0f);
               dumpWater(pos, ret);
           });
    script(c,
           {"CObject::operator new(504,dealNoMem=1)->null",
            "CObject::CObject(null,model=500,createRw=0)",
            "state water ret=0", "noTemp=10", "dealNoMem=0",
            "creatureObj=null", "id=238"},
           {"CWorld::Add", ":EMPTY"},
           "w84 water alloc null ctor jalan",
           [&](int side) {
               Fixture& F = g_fix[side];
               Vec3 pos{1.0f, 2.0f, -10.0f};
               g_pre.randQ.set({0});
               g_pre.allocQ.set({0});
               uint8_t ret = f.water[side](F.creature, 0, &pos,
                                           nullptr, 0.0f, 10.0f);
               dumpWater(pos, ret);
           });
    script(c,
           {"state water ret=1", "noTemp=150", "rw=null"},
           {"UpdateRwMatrix", ":EMPTY"},
           "w84 water batas149 tanpa rwobject",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.noTemp = 149;
               g_pre.rwObj = 0;
               Vec3 pos{1.0f, 2.0f, -10.0f};
               g_pre.randQ.set({0, 0, 0});
               g_pre.allocQ.set({1});
               uint8_t ret = f.water[side](F.creature, 2, &pos,
                                           nullptr, 0.0f, 10.0f);
               dumpWater(pos, ret);
           });
}

DT_TEST(wave84, w84_scanner_service,
        "_ZN27CAEPoliceScannerAudioEntity7ServiceEv") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_service)) return;
    script(c,
           {"state scanner playback=0", "stopping=0"},
           {"ReportFrontendAudioEvent", "LoadSound", ":EMPTY"},
           "w84 service state0 widescreen",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 0;
               F.camera[0x43] = 1;
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"event=48", "state scanner playback=0",
            "next=11000"},
           {":EMPTY"},
           "w84 service state5 stopping finished",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 5;
               F.stopping = 1;
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"state scanner playback=5", "stopping=1"},
           {"ReportFrontendAudioEvent", "CAESound::Initialise",
            ":EMPTY"},
           "w84 service state5 belum waktu widescreen",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 5;
               F.playbackStart = 2000; // now 1000
               F.camera[0x43] = 1;
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"state scanner playback=5"},
           {"CAESound::Initialise", ":EMPTY"},
           "w84 service state5 controlling null",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 5;
               F.playbackStart = 500;
               F.pControlling = nullptr;
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"CAESound::Initialise(STACK,bank=34,sound=201",
            "state scanner playback=7",
            "states=[1,5,1,1,1]"},
           {":EMPTY"},
           "w84 service state5 main",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 5;
               F.playbackStart = 500;
               F.slotState[1] = 3;
               g_pre.requestQ.set({1});
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"ReportFrontendAudioEvent(AUDIOENG,event=49,a=0.00000",
            "event=47,a=-6.00000",
            "state scanner playback=5", "start=1300",
            "volOff=0.00000"},
           {":EMPTY"},
           "w84 service state4 radio nempel",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 4;
               F.playbackStart = 500;
               F.playerAttached = F.other;
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"event=49,a=-8.00000", "event=47,a=-14.00000",
            "state scanner playback=5", "volOff=-8.00000"},
           {":EMPTY"},
           "w84 service state4 radio lepas",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 4;
               F.playbackStart = 500;
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"state scanner playback=4", "start=2000"},
           {"ReportFrontendAudioEvent", ":EMPTY"},
           "w84 service state4 belum waktu",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 4;
               F.playbackStart = 2000;
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"event=48", "state scanner playback=0"},
           {"LoadSound", "IsSoundLoaded", ":EMPTY"},
           "w84 service state2 abort lewat",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 2;
               F.abortTime = 500; // now 1000 > abort
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"IsSoundLoaded(AUDIOHW,101,201,34)->1",
            "CStreaming::IsVeryBusy()->1",
            "CAEAudioHardware::LoadSound(AUDIOHW,103,203,36)",
            "states=[0,3,1,2,1]",
            "state scanner playback=2"},
           {":EMPTY"},
           "w84 service state2 loadslots campur",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 2;
               F.abortTime = 5000;
               F.slotState[0] = 0; // valid, busy -> tunggu
               F.slotState[1] = 2; // loaded -> 3
               F.slotState[2] = 0; // invalid di bawah
               F.slotsFirst[2][0] = -1;
               F.slotState[3] = 0; // valid, muat -> 2
               F.slotState[4] = 1;
               g_pre.soundLoadedQ.set({1});
               g_pre.veryBusyQ.set({1, 0});
               f.service[side]();
               dumpScanner();
           });
    script(c,
           {"states=[3,1,1,1,1]",
            "state scanner playback=4"},
           {":EMPTY"},
           "w84 service state2 semua loaded",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.playbackState = 2;
               F.abortTime = 5000;
               F.slotState[0] = 2;
               g_pre.soundLoadedQ.set({1});
               f.service[side]();
               dumpScanner();
           });
}

DT_TEST(wave84, w84_build_stat_line,
        "_ZN6CStats13BuildStatLineEPcPviS1_i") {
    using namespace wave84;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_stats)) return;
    script(c,
           {"state stats gString2=\"STALE\" gGxt=\"O\""},
           {"CText::Get", ":EMPTY"},
           "w84 stats label null",
           [&](int side) {
               (void)side;
               int32_t v = 5;
               f.stats[side](nullptr, &v, 0, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"3:05\"",
            "CText::Get(THETEXT,\"LBL\")",
            "GxtCharStrcpy(GGXT,GXTTMP:\"TXT:LBL\")",
            "AsciiToGxtChar(\"3:05\",GGXT2)",
            "gGxt=\"TXT:LBL\" gGxt2=\"3:05\""},
           {":EMPTY"},
           "w84 stats time detik satu digit",
           [&](int side) {
               int32_t mins = 3, secs = 5;
               char label[] = "LBL";
               f.stats[side](label, &mins, 0, &secs, 1);
               dumpStats();
           });
    script(c,
           {"gString2=\"3:15\""},
           {":EMPTY"},
           "w84 stats time detik dua digit",
           [&](int side) {
               int32_t mins = 3, secs = 15;
               char label[] = "LBL";
               f.stats[side](label, &mins, 9, &secs, 1);
               dumpStats();
           });
    script(c,
           {"CText::Get(THETEXT,\"FEST_OO\")",
            "GxtCharToAscii(GXTTMP:\"TXT:FEST_OO\",arg=0)",
            "gString2=\" 7 TXT:FEST_OO 9\""},
           {":EMPTY"},
           "w84 stats value2 int",
           [&](int side) {
               int32_t a = 7, b = 9;
               char label[] = "LBL";
               f.stats[side](label, &a, 0, &b, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"1.50 TXT:FEST_OO 2.25\""},
           {":EMPTY"},
           "w84 stats value2 float",
           [&](int side) {
               float a = 1.5f, b = 2.25f;
               char label[] = "LBL";
               f.stats[side](label, &a, 1, &b, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"$1.50 TXT:FEST_OO $2.25\""},
           {":EMPTY"},
           "w84 stats value2 uang",
           [&](int side) {
               float a = 1.5f, b = 2.25f;
               char label[] = "LBL";
               f.stats[side](label, &a, 3, &b, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"\" gGxt=\"TXT:LBL\""},
           {":EMPTY"},
           "w84 stats value2 tipe default",
           [&](int side) {
               int32_t a = 7, b = 9;
               char label[] = "LBL";
               f.stats[side](label, &a, 2, &b, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"42\""},
           {":EMPTY"},
           "w84 stats tipe0 int",
           [&](int side) {
               int32_t a = 42;
               char label[] = "LBL";
               f.stats[side](label, &a, 0, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"1.50\""},
           {":EMPTY"},
           "w84 stats tipe1 float",
           [&](int side) {
               float a = 1.5f;
               char label[] = "LBL";
               f.stats[side](label, &a, 1, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"12.50%\""},
           {":EMPTY"},
           "w84 stats tipe2 persen",
           [&](int side) {
               float a = 12.5f;
               char label[] = "LBL";
               f.stats[side](label, &a, 2, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"$9.75\""},
           {":EMPTY"},
           "w84 stats tipe3 uang",
           [&](int side) {
               float a = 9.75f;
               char label[] = "LBL";
               f.stats[side](label, &a, 3, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"42|\""},
           {":EMPTY"},
           "w84 stats tipe4 pipa",
           [&](int side) {
               int32_t a = 42;
               char label[] = "LBL";
               f.stats[side](label, &a, 4, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"CLocalisation::Metric()->1",
            "gString2=\"45kgs\""},
           {":EMPTY"},
           "w84 stats tipe5 metric",
           [&](int side) {
               float a = 100.0f;
               char label[] = "LBL";
               g_pre.metricQ.set({1});
               f.stats[side](label, &a, 5, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"CLocalisation::Metric()->0",
            "gString2=\"100lbs\""},
           {":EMPTY"},
           "w84 stats tipe5 imperial",
           [&](int side) {
               // ivalue dibaca dari bit float 100.0f; pakai
               // union agar lbs = 100 persis.
               union { float f; int32_t i; } a;
               a.i = 100;
               // fvalue kecil: metric mati memakai ivalue.
               char label[] = "LBL";
               g_pre.metricQ.set({0});
               f.stats[side](label, &a.f, 5, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"CText::Get(THETEXT,\"ST_MILE\")",
            "gString2=\"2.50 TXT:ST_MILE\""},
           {":EMPTY"},
           "w84 stats tipe6 mil",
           [&](int side) {
               float a = 2.5f;
               char label[] = "LBL";
               f.stats[side](label, &a, 6, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"2.50 m\""},
           {":EMPTY"},
           "w84 stats tipe7 meter",
           [&](int side) {
               float a = 2.5f;
               char label[] = "LBL";
               f.stats[side](label, &a, 7, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"10.00 ft\""},
           {":EMPTY"},
           "w84 stats tipe8 kaki",
           [&](int side) {
               float a = 3.0f;
               char label[] = "LBL";
               f.stats[side](label, &a, 8, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"CText::Get(THETEXT,\"ST_SECS\")",
            "gString2=\"42 TXT:ST_SECS\""},
           {":EMPTY"},
           "w84 stats tipe9 detik",
           [&](int side) {
               int32_t a = 42;
               char label[] = "LBL";
               f.stats[side](label, &a, 9, nullptr, 0);
               dumpStats();
           });
    script(c,
           {"gString2=\"\""},
           {"CText::Get(THETEXT,\"ST_MILE\")", ":EMPTY"},
           "w84 stats tipe default value null",
           [&](int side) {
               char label[] = "LBL";
               f.stats[side](label, nullptr, 0, nullptr, 0);
               int32_t a = 42;
               f.stats[side](label, &a, 99, nullptr, 0);
               dumpStats();
           });
}
