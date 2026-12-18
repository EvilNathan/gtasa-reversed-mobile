// Differential A/B wave 80: upgrade parsial gelombang 50 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 4776 byte: ImageResampleGetSpan,
// FxManager_c::LoadFxProject,
// CCarGenerator::CheckIfWithinRangeOfAnyPlayers,
// BreakableStreamRead, CCrime::ReportCrime,
// CPad::GetEnterTargeting, CIdleCam::FinaliseIdleCamera,
// CAEWeaponAudioEntity::ReportChainsawEvent).
// HEAD de082e6 (wave79), verified 12.636/18.265.
// Ukuran: 560+568+572+600+616+616+620+624 = 4776.
//
// Asal parsial: renderware/core-pipe-driver.md
// ImageResampleGetSpan P (resample CPU, statik _ZL dulu
// dianggap tak bisa diklaim -- infra alias wave24/77/78
// sudah mengklaim _ZL lain by-name, dan badannya murni
// aritmetika atas RwImage fabrikasi tanpa sink sama
// sekali, jadi A/B langsung jujur tanpa perekam),
// library2/10-fx-sisa.md LoadFxProject (jalur file-absen
// saja; parsing project + LoadTxd RW di seberang sink),
// pedvehicle/06+10 CheckIfWithinRangeOfAnyPlayers parsial
// (player centre/speed, kamera, occlusion, CurrArea
// hidup), saveloadetc/07 BreakableStreamRead parsial
// (numGroups>0 memanggil RwTextureRead butuh TXD/RW),
// ReportCrime/GetEnterTargeting/FinaliseIdleCamera/
// ReportChainsawEvent sisa belum-terklaim berikutnya
// (wanted/text/pad sentuh/hand-shaker/bank suara hidup).
// Semua alasan itu gugur dengan perekam GOT pola
// wave37-79: 53 sink wajib diganti perekam preset/queue/
// model lewat slot GOT di kedua DSO (kandidat nama mangled
// ledger + awalan "rev_" untuk sisi rev; semua slot yang
// ditemukan dipatch) dan 14 global data dialihkan lewat
// slot GOT-nya ke storage fabrikasi per sisi
// (CWorld::PlayerInFocus, TheCamera,
// CModelInfo::ms_modelInfoPtrs,
// CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter,
// CGame::currArea, g_BreakablePlugin, CWorld::Players,
// TheText, targetingTime statik pad (kandidat nama
// targetingTime/_ZL13targetingTime, wajib salah satu
// ketemu), gHandShaker, AEAudioHardware, AESoundManager,
// CAEAudioEntity::m_pAudioEventVolumes,
// CTimer::m_snTimeInMilliseconds). Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Klaim tetap
// hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya.
//
// Panggilan internal murni/tak-diklaim TIDAK dipatch:
// ctor FxSystemBP_c di dalam LoadFxProject (jalan di atas
// blok arena dari perekam operator new, teramati lewat
// m_boundingSphere=null + AddItem), FindImmediate-
// DetectionRange yang ter-inline di ReportCrime (teramati
// lewat argumen range perekam WorkOutPolicePresence),
// helper RequestScratch/EventVolume/PositionOf di dalam
// ReportChainsawEvent (badan tiap sisi jalan, sink di
// seberangnya direkam), dan libc strcpy/strlen/sscanf/
// strcmp + libm cos/sin/sqrt/fabs yang sama di kedua
// sisi. Tidak ada file/TXD/graf jalan/stream RW/wanted/
// pad/kamera/bank hidup: semua yang disentuh badan
// adalah log perekam + storage fabrikasi (RwImage
// stride+0x10/cpPixels+0x18, FxManager list+0x00/
// m_txdIndex+0x50/pool+0x100, List head/tail/numItems
// +0x00/+0x08/+0x10, ListItem prev/next +0x00/+0x08,
// FxSystemBP m_boundingSphere+0x30, CCarGenerator
// VisibleModel+0x00/nX..nZ+0x04..+0x08/flags+0x0D,
// modelInfo m_vehicleType+0x6C, TheCamera
// GenerationDistMultiplier+0xF8, BreakInfo_t 0x60
// version+0x00/numVerts+0x04/verts+0x08/texCoords+0x10/
// preLitCols+0x18/numTris+0x20/vtxIndices+0x28/groupId
// +0x30/numGroups+0x38/pTexture+0x40/texNames+0x48/
// texMaskNames+0x50/matCols+0x58, entity m_pMat+0x18/
// transform+0x08/m_info+0x5A, ped m_pPlayerData+0x540/
// m_nPedState+0x54C/m_nPedFlags+0x584 bit23/m_nPedType
// +0x720/intelligence+0x538/weapon slot+0x718/weapons
// +0x730 stride 0x1C/+0x8E0, CWanted m_fMultiplier+0x14/
// m_WantedLevel+0x2C, CPlayerInfo Score+0xF0 stride
// 0x1D8, CPad DisablePlayerControls+0x110, CIdleCam
// lastIdlePos+0x1C/degreeShakeIdleCam+0x8C/pCam+0xA0,
// CCam Front+0x168/Source+0x174/Up+0x18C, hand-shaker
// roll+0x08/matriks+0x40, weapon-audio ScratchSound
// +0x10/m_nChainsawState+0x94/m_nLastChainsawEventTimeMs
// +0xA8, CAESound bankSlot+0x00/sound+0x02/audioEntity
// +0x08/physical+0x10/audioEvent+0x18/volume+0x20/
// position+0x30/environment+0x62).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// AddTxdSlot/OpenFile/preset queue mengembalikan nilai
// preset, ReadLine bebas menulis baris preset ke buf,
// operator new/new[] memberi blok arena berpola 0x5A,
// List_c::AddItem memodelkan prepend persis aslinya,
// RwStreamRead menyalin chunk preset ke dst,
// RwTextureRead/FindPlayerPed/task/jetpack mengembalikan
// pointer fabrikasi/null preset, CText::Get memberi
// buffer GXT fabrikasi, CHandShaker::Process menulis
// faktor roll + matriks preset ke shaker fabrikasi,
// CVector::Normalise menormalisasi persis model aslinya
// (termasuk quirk vektor nol x=1), Multiply3x3/
// CrossProduct menghitung persis rumus aslinya,
// CAESound::Initialise menulis bankSlot/sound/
// audioEntity/volume/position/environment argumennya,
// RegisterWithPhysicalEntity menulis m_pPhysicalEntity,
// perekam lain hanya mencatat/mengembalikan preset.
// Perilaku di seberang sink (file/TXD/stream/texture/
// wanted/pad/kamera/suara sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-79 tetap
// (CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate/trees,
// png_image, mpg123, OpenAL/OAL sebagai klaim,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/Shader,
// CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects/WaterLevel, Grass,
// CarPlate, CFileLoader, CAEAudioHardware sebagai
// klaim, p2core, ProcObjects, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Events/Main/Entity/Renderer/
// World, HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads, gate/skeleton kecil yang sudah
// ditolak wave61-79 di header file-file itu). Pembanding
// termurah dinilai ulang dari ledger sesudah wave79:
// cluster ini 8/4776 adalah 8 simbol jujur terkecil
// berikutnya; yang setara/lebih kecil di antara
// anggotanya ditolak satu-satu: CPhysical 560,
// Interior/BreakObject/WaterLevel/CFallingGlassPane 564,
// CColStore 572, opengl skin CB/CCarCtrl/CPlayerInfo/
// CRenderer/CarPlate/CShadowCamera 580, emu_glEnd/CPed/
// CShopping/CAEStreamingChannel (AEStream)/C3dMarkers
// 584, CCamera 588, CAEVehicleAudioEntity 592,
// CRenderer/InteriorGroup/jpeg/CVehicle 596,
// TexelToColor8888 600 (statik s_srcFormat/s_srcType
// tanpa asm-label/GOT terverifikasi dan seeder-nya
// NVCompressToDXT besar -- hanya cabang default yang
// terjangkau jujur, itu gate), CustomBuilding 600,
// CCarCtrl/CObject 604, SecuromStateDisplay 604
// (keluarga CFont, daftar hindari), CCamera/Interior/
// CCoronas 608, CCollision/CAEVehicleAudioEntity/CWorld/
// CVisibilityPlugins::RenderWeaponPedsForPC 612
// (RwRenderState + panggilan vtable ped), png_image/
// jpeg 616, wrapped_glCompressedTexImage2D (RQ
// texture)/png_image/CRenderer 620, _rwOpenGLCamera-
// BeginUpdate/WorldSectorDestroyRecurse (traversal)/
// CPlantMgr/CShadows 624. Berikutnya sesudah cluster ini
// untuk dinilai kejujurannya: CBulletTraces::Render 628,
// SetLightsWithTimeOfDayColour 632,
// RpClumpGtaStreamRead2 636, FurnitureManager_c::
// LoadFurniture 640 (sesudah yang ditolak 624-640:
// CRenderer/CMirrors, Interior_c/CFileLoader,
// CAEPedSpeech, png_image/jpeg/CSpecialFX).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.610 baris / 1.586 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.602 baris / 1.578 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w80_resample_span ImageResampleGetSpan 0x273528
//   w80_load_fx       FxManager_c::LoadFxProject
//                     0x559658
//   w80_car_range     CCarGenerator::
//                     CheckIfWithinRangeOfAnyPlayers
//                     0x69021C
//   w80_break_read    BreakableStreamRead 0x53950C
//   w80_report_crime  CCrime::ReportCrime 0x4C9E00
//   w80_enter_target  CPad::GetEnterTargeting 0x4DE59C
//   w80_finalise_idle CIdleCam::FinaliseIdleCamera
//                     0x4B25D0
//   w80_chainsaw      CAEWeaponAudioEntity::
//                     ReportChainsawEvent 0x49901C
//
// Cakupan cabang:
// - ImageResampleGetSpan: span dalam satu piksel, span
//   tepat satu piksel, multi-piksel tepi berbobot +
//   piksel utuh, tepi kanan bobot 0 (piksel tetap
//   dibaca), span nol NaN, span negatif, baris y/stride
//   lain, warna stale tertimpa penuh.
// - LoadFxProject: OpenFile gagal (TXD tetap current,
//   tanpa Pop/Optimise), token pertama dibuang lalu
//   bukan FX_SYSTEM_DATA, satu sistem versi terbaca,
//   dua sistem urutan prepend list, versi non-numerik
//   jadi 0, AddTxdSlot -1, nama pendek transformasi
//   PC.txd persis.
// - CheckIfWithinRangeOfAnyPlayers: |dz|>50 dan dz NaN
//   diam, jauh membersihkan wait-flag, boat terlihat tak
//   teroklusi di luar 160x, boat teroklusi/tak terlihat
//   jauh, model bukan boat, counter paksa, wait-flag,
//   CurrArea vs genZ 950 dua arah, terlalu dekat tanpa/
//   dengan high-priority, dot kecepatan <=0/=0/>0.
// - BreakableStreamRead: slot stream 0 tanpa alokasi,
//   high-half stale membuat slot non-null (quirk baca 4
//   dari 8 byte) header nol, verts/tris/groups penuh
//   array+texture mask ada/absen, offset plugin lain,
//   padding BreakInfo stale utuh.
// - ReportCrime: committed null/tipe ped >1/negatif,
//   victim ped PoliceDontCare + CRIME_NONE, HIT_PED
//   dikejar polisi hidup GOODBOY+skor, mati diam,
//   jatuh ke registrasi, multiplier negatif/NaN,
//   presence immediate + range tabel, German mask,
//   STAB_COP/HIT_COP bump wanted, victim null/kendaraan,
//   posisi matriks vs transform.
// - GetEnterTargeting: kontrol disabled diam, lock-on
//   task aktif, senjata targeting input sentuh/gamepad
//   released menulis targetingTime, senjata 4/8, jetpack
//   + HID pressed, free-aim senjata terlarang/task/
//   input2/sentuh/released, bukan lock-on bukan
//   free-aim.
// - FinaliseIdleCamera: rotasi nol, rotX pi/2 fixZero-
//   Front, shake+degree+matriks hand-shaker memutar
//   Front, degree nol, Source/lastIdlePos persis.
// - ReportChainsawEvent: bank belum load cancel+load /
//   load saja, holding task, event 155 state 1/2 vs
//   0/3, event 154 state 4/2/suara main/request penuh,
//   event 153 state 0/4 request vs state 1, event lain,
//   posisi matriks vs transform, volume int8 negatif.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-53 sink wajib + 14 global di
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

namespace wave80 {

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
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.4f", (double)v);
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
    alignas(16) unsigned char image[0x28];
    alignas(16) unsigned char pixels[256];
    float colour[4];
    alignas(16) unsigned char fxMan[0x118];
    alignas(16) unsigned char bpArena[0x400];
    int32_t bpOff = 0;
    char nameBuf[128];
    alignas(16) unsigned char carGen[0x20];
    alignas(16) unsigned char camera[0x200];
    void* modelPtrs[512];
    alignas(16) unsigned char modelInfo[0x80];
    Vec3 centre;
    Vec3 speed;
    uint8_t playerInFocus = 0;
    uint8_t genCounter = 0;
    int32_t currArea = 0;
    alignas(16) unsigned char streamObj[0x40];
    alignas(16) unsigned char breakObj[0x80];
    alignas(16) unsigned char breakArena[0x2000];
    int32_t breakOff = 0;
    int32_t breakPlugin = 0x40;
    alignas(16) unsigned char entities[4][0x900];
    alignas(16) unsigned char entityMats[4][0x40];
    alignas(16) unsigned char playerData[4][0x40];
    alignas(16) unsigned char wanted[4][0x40];
    alignas(16) unsigned char players[2][0x1D8];
    alignas(16) unsigned char textObj[0x40];
    uint16_t gxtBuf[64];
    alignas(16) unsigned char padObj[0x200];
    alignas(16) unsigned char intel[0x40];
    alignas(16) unsigned char taskObj[0x40];
    float targetingTime = 0;
    alignas(16) unsigned char idle[0xA8];
    alignas(16) unsigned char cam[0x200];
    alignas(16) unsigned char shaker[0x100];
    alignas(16) unsigned char weapon[0xC0];
    alignas(16) unsigned char physical[0x40];
    alignas(16) unsigned char physMat[0x40];
    alignas(16) unsigned char hwObj[0x40];
    alignas(16) unsigned char mgrObj[0x40];
    int8_t volumes[1024];
    int8_t* volumesPtr = nullptr;
    uint32_t timerMs = 0;
    alignas(16) unsigned char other[0x40];
    alignas(16) unsigned char other2[0x40];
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
        {F.image, sizeof F.image, "IMAGE"},
        {F.pixels, sizeof F.pixels, "PIXELS"},
        {reinterpret_cast<const unsigned char*>(F.colour),
         sizeof F.colour, "COLOUR"},
        {F.fxMan, sizeof F.fxMan, "FXMAN"},
        {F.bpArena, sizeof F.bpArena, "BPARENA"},
        {reinterpret_cast<const unsigned char*>(F.nameBuf),
         sizeof F.nameBuf, "NAME"},
        {F.carGen, sizeof F.carGen, "CARGEN"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.modelInfo, sizeof F.modelInfo, "MODELINFO"},
        {reinterpret_cast<const unsigned char*>(&F.centre),
         sizeof F.centre, "CENTRE"},
        {reinterpret_cast<const unsigned char*>(&F.speed),
         sizeof F.speed, "SPEED"},
        {F.streamObj, sizeof F.streamObj, "STREAM"},
        {F.breakObj, sizeof F.breakObj, "BREAKOBJ"},
        {F.breakArena, sizeof F.breakArena, "BREAKARENA"},
        {F.entities[0], sizeof F.entities, "ENTITIES"},
        {F.entityMats[0], sizeof F.entityMats, "ENTITYMAT"},
        {F.playerData[0], sizeof F.playerData, "PLAYERDATA"},
        {F.wanted[0], sizeof F.wanted, "WANTED"},
        {F.players[0], sizeof F.players, "PLAYERS"},
        {F.textObj, sizeof F.textObj, "TEXT"},
        {reinterpret_cast<const unsigned char*>(F.gxtBuf),
         sizeof F.gxtBuf, "GXT"},
        {F.padObj, sizeof F.padObj, "PAD"},
        {F.intel, sizeof F.intel, "INTEL"},
        {F.taskObj, sizeof F.taskObj, "TASK"},
        {F.idle, sizeof F.idle, "IDLE"},
        {F.cam, sizeof F.cam, "CAM"},
        {F.shaker, sizeof F.shaker, "SHAKER"},
        {F.weapon, sizeof F.weapon, "WEAPON"},
        {F.physical, sizeof F.physical, "PHYSICAL"},
        {F.physMat, sizeof F.physMat, "PHYSMAT"},
        {F.hwObj, sizeof F.hwObj, "HW"},
        {F.mgrObj, sizeof F.mgrObj, "MGR"},
        {reinterpret_cast<const unsigned char*>(F.volumes),
         sizeof F.volumes, "VOLUMES"},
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
    Queue addTxd;
    Queue openFile; // 0=gagal, lain=handle
    std::vector<std::string> lines;
    size_t lineIdx = 0;
    Queue sphere;
    Queue occluded;
    std::vector<std::string> chunks;
    size_t chunkIdx = 0;
    Queue texturePick; // 0=null 1=OTHER 2=OTHER2
    Queue dontCare;
    Queue pedValid;
    Queue presence;
    Queue german;
    Queue playerPick; // 0=null, 1..4=ENTITIES[pick-1]
    Queue taskPick;   // 0=null 1=TASK
    Queue jetpackPick;
    Queue hidType;
    Queue lockOn;
    Queue freeAim;
    Queue touched;
    Queue released;
    Queue hidPressed;
    double timeAccurate = 123.5;
    FloatQueue rollFactor;
    int32_t matrixPick = 0; // 0=identitas 1=rotasi-z90 2=skala
    Queue bankLoaded;
    Queue playingSlot;
    Queue eventPlaying;
    Queue holdingPick; // 0=null 1=OTHER
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}
void* pickEntity(long long pick) {
    Fixture& F = g_fix[g_side];
    if (pick >= 1 && pick <= 4) return F.entities[pick - 1];
    return nullptr;
}

// ---------------------------------------------------------- perekam
int32_t rec_AddTxdSlot(const char* name, const char* db,
                       bool unknown) {
    std::string mark;
    long long v = qnext(g_pre.addTxd, 42, mark);
    out(std::string("CTxdStore::AddTxdSlot(") + name + "," + db +
        "," + num(unknown ? 1 : 0) + ")->" + num(v) + mark);
    return (int32_t)v;
}
void rec_LoadTxd(int32_t slot, const char* name) {
    out("CTxdStore::LoadTxd(" + num(slot) + "," + name + ")");
}
void rec_AddRef(int32_t slot) {
    out("CTxdStore::AddRef(" + num(slot) + ")");
}
void rec_PushTxd() { out("CTxdStore::PushCurrentTxd()"); }
void rec_SetTxd(int32_t slot, const char* name) {
    out("CTxdStore::SetCurrentTxd(" + num(slot) + "," +
        (name ? name : "null") + ")");
}
void rec_PopTxd() { out("CTxdStore::PopCurrentTxd()"); }
uint64_t rec_OpenFile(const char* name, const char* mode) {
    std::string mark;
    long long v = qnext(g_pre.openFile, 777, mark);
    out(std::string("OpenFile(") + name + "," + mode + ")->" +
        num(v) + mark);
    return (uint64_t)v;
}
uint8_t rec_ReadLineFree(uint64_t file, char* buf, int32_t size) {
    std::string mark;
    std::string line;
    if (g_pre.lineIdx < g_pre.lines.size()) {
        line = g_pre.lines[g_pre.lineIdx++];
    } else {
        mark = ":EMPTY";
    }
    if (size > 0) {
        size_t n = line.size();
        if (n > (size_t)size - 1) n = (size_t)size - 1;
        std::memcpy(buf, line.data(), n);
        buf[n] = '\0';
    }
    out("ReadLine(" + unum(file) + "," + num(size) + ",\"" + line +
        "\")->1" + mark);
    return 1;
}
int32_t rec_CloseFile(uint64_t file) {
    out("CloseFile(" + unum(file) + ")->0");
    return 0;
}
void* rec_BpNew(unsigned long size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.bpOff + 15) & ~15;
    void* ret = F.bpArena + off;
    std::memset(ret, 0x5A, size);
    F.bpOff = off + (int32_t)size;
    out("FxSystemBP_c::operator new(" + unum(size) + ")->" +
        tagPtr(ret));
    return ret;
}
uint8_t rec_BpLoad(void* bp, char* name, uint64_t file,
                   int32_t version) {
    out("FxSystemBP_c::Load(" + tagPtr(bp) + "," +
        (name ? name : "null") + "," + unum(file) + "," +
        num(version) + ",sphere=" +
        tagPtr(rd<void*>(bp, 0x30)) + ")->0");
    return 0;
}
int32_t rec_ListAddItem(void* list, void* item) {
    void* oldHead = rd<void*>(list, 0x00);
    wr<void*>(list, 0x00, item);
    wr<void*>(item, 0x00, nullptr);
    wr<void*>(item, 0x08, oldHead);
    if (oldHead)
        wr<void*>(oldHead, 0x00, item);
    else
        wr<void*>(list, 0x08, item);
    int32_t oldNum = rd<int32_t>(list, 0x10);
    wr<int32_t>(list, 0x10, oldNum + 1);
    out("List_c::AddItem(" + tagPtr(list) + "," + tagPtr(item) +
        ")->" + num(oldNum));
    return oldNum;
}
void rec_Optimise(void* pool) {
    out("FxMemoryPool_c::Optimise(" + tagPtr(pool) + ")");
}
const Vec3* rec_FindCentre(int32_t player) {
    Fixture& F = g_fix[g_side];
    out("FindPlayerCentreOfWorld(" + num(player) + ")->CENTRE" +
        vnum3(F.centre));
    return &F.centre;
}
const Vec3* rec_FindSpeed(int32_t player) {
    Fixture& F = g_fix[g_side];
    out("FindPlayerSpeed(" + num(player) + ")->SPEED" +
        vnum3(F.speed));
    return &F.speed;
}
uint8_t rec_SphereVisible(void* cam, const Vec3* pos,
                          float radius) {
    std::string mark;
    long long v = qnext(g_pre.sphere, 1, mark);
    out("CCamera::IsSphereVisible(" + tagPtr(cam) + "," +
        vnum3(*pos) + "," + fnum(radius) + ")->" + num(v) + mark);
    return (uint8_t)v;
}
bool rec_Occluded(Vec3 pos, float radius) {
    std::string mark;
    long long v = qnext(g_pre.occluded, 0, mark);
    out("COcclusion::IsPositionOccluded(" + vnum3(pos) + "," +
        fnum(radius) + ")->" + num(v) + mark);
    return v != 0;
}
uint32_t rec_StreamRead(void* stream, void* dst, uint32_t len) {
    std::string mark;
    std::string bytes;
    if (g_pre.chunkIdx < g_pre.chunks.size()) {
        bytes = g_pre.chunks[g_pre.chunkIdx++];
    } else {
        mark = ":EMPTY";
    }
    size_t n = bytes.size();
    if (n > len) n = len;
    if (n) std::memcpy(dst, bytes.data(), n);
    std::string dstTag = tagPtr(dst);
    if (dstTag == "BADPTR") dstTag = "STACK";
    out("RwStreamRead(" + tagPtr(stream) + "," + dstTag + "," +
        unum(len) + ",bytes=" +
        hexBytes(reinterpret_cast<const unsigned char*>(
                     bytes.data()),
                 bytes.size()) +
        ")->" + unum(len) + mark);
    return len;
}
void* rec_NewArray(unsigned long size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.breakOff + 15) & ~15;
    void* ret = F.breakArena + off;
    std::memset(ret, 0x5A, size);
    F.breakOff = off + (int32_t)size;
    out("operator new[](" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void* rec_TextureRead(const char* name, const char* mask) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.texturePick, 1, mark);
    void* ret = pick == 1 ? (void*)F.other
                : pick == 2 ? (void*)F.other2 : nullptr;
    out(std::string("RwTextureRead(") + name + "," +
        (mask ? mask : "null") + ")->" + tagPtr(ret) + mark);
    return ret;
}
bool rec_PoliceDontCare(int32_t type) {
    std::string mark;
    long long v = qnext(g_pre.dontCare, 0, mark);
    out("CPedType::PoliceDontCare(" + num(type) + ")->" + num(v) +
        mark);
    return v != 0;
}
bool rec_PedValid(void* ped) {
    std::string mark;
    long long v = qnext(g_pre.pedValid, 1, mark);
    out("IsPedPointerValid(" + tagPtr(ped) + ")->" + num(v) +
        mark);
    return v != 0;
}
uint16_t* rec_TextGet(void* text, const char* key) {
    Fixture& F = g_fix[g_side];
    out(std::string("CText::Get(") + tagPtr(text) + "," + key +
        ")->GXT");
    return F.gxtBuf;
}
void rec_AddBigMessage(uint16_t* text, uint32_t time,
                       uint16_t style) {
    out("CMessages::AddBigMessage(" + tagPtr(text) + "," +
        unum(time) + "," + unum(style) + ")");
}
void* rec_FindPlayerPed(int32_t idx) {
    std::string mark;
    long long pick = qnext(g_pre.playerPick, 1, mark);
    void* ret = pickEntity(pick);
    out("FindPlayerPed(" + num(idx) + ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_Presence(void* self, Vec3 pos, float radius) {
    std::string mark;
    long long v = qnext(g_pre.presence, 0, mark);
    out("CWanted::WorkOutPolicePresence(" + tagPtr(self) + "," +
        vnum3(pos) + "," + fnum(radius) + ")->" + num(v) + mark);
    return (int32_t)v;
}
uint8_t rec_GermanGame() {
    std::string mark;
    long long v = qnext(g_pre.german, 0, mark);
    out("CLocalisation::GermanGame()->" + num(v) + mark);
    return (uint8_t)v;
}
void rec_RegisterCrime(void* wanted, int32_t type,
                       const Vec3* pos, uint64_t crimeId,
                       bool dontCare) {
    out("CWanted::RegisterCrime(" + tagPtr(wanted) + "," +
        num(type) + "," + vnum3(*pos) + ",id=" +
        tagPtr(reinterpret_cast<void*>(
            static_cast<uintptr_t>(crimeId))) +
        "," + num(dontCare ? 1 : 0) + ")");
}
void rec_RegisterCrimeImm(void* wanted, int32_t type,
                          const Vec3* pos, uint64_t crimeId,
                          bool dontCare) {
    out("CWanted::RegisterCrime_Immediately(" + tagPtr(wanted) +
        "," + num(type) + "," + vnum3(*pos) + ",id=" +
        tagPtr(reinterpret_cast<void*>(
            static_cast<uintptr_t>(crimeId))) +
        "," + num(dontCare ? 1 : 0) + ")");
}
void rec_WantedNoDrop(void* wanted, int32_t level) {
    out("CWanted::SetWantedLevelNoDrop(" + tagPtr(wanted) + "," +
        num(level) + ")");
}
void rec_PlayerNoDrop(void* ped, int32_t level) {
    out("CPlayerPed::SetWantedLevelNoDrop(" + tagPtr(ped) + "," +
        num(level) + ")");
}
void* rec_FindTask(const void* tm, int32_t type) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.taskPick, 0, mark);
    void* ret = pick ? (void*)F.taskObj : nullptr;
    out("CTaskManager::FindActiveTaskByType(" + tagPtr(tm) + "," +
        num(type) + ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_HidType() {
    std::string mark;
    long long v = qnext(g_pre.hidType, 0, mark);
    out("CHID::GetInputType()->" + num(v) + mark);
    return (int32_t)v;
}
bool rec_LockOn() {
    std::string mark;
    long long v = qnext(g_pre.lockOn, 0, mark);
    out("MobileSettings::IsLockOnMode()->" + num(v) + mark);
    return v != 0;
}
bool rec_FreeAim() {
    std::string mark;
    long long v = qnext(g_pre.freeAim, 0, mark);
    out("MobileSettings::IsFreeAimMode()->" + num(v) + mark);
    return v != 0;
}
bool rec_IsTouched(int32_t id, void* v, int32_t a) {
    std::string mark;
    long long r = qnext(g_pre.touched, 0, mark);
    out("CTouchInterface::IsTouched(" + num(id) + "," +
        tagPtr(v) + "," + num(a) + ")->" + num(r) + mark);
    return r != 0;
}
bool rec_IsReleased(int32_t id, void* v, int32_t a) {
    std::string mark;
    long long r = qnext(g_pre.released, 0, mark);
    out("CTouchInterface::IsReleased(" + num(id) + "," +
        tagPtr(v) + "," + num(a) + ")->" + num(r) + mark);
    return r != 0;
}
bool rec_HidPressed(int32_t mapping, float* v) {
    std::string mark;
    long long r = qnext(g_pre.hidPressed, 0, mark);
    out("CHID::IsPressed(" + num(mapping) + "," + tagPtr(v) +
        ")->" + num(r) + mark);
    return r != 0;
}
void* rec_GetJetPack(const void* intel) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.jetpackPick, 0, mark);
    void* ret = pick ? (void*)F.taskObj : nullptr;
    out("CPedIntelligence::GetTaskJetPack(" + tagPtr(intel) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
double rec_TimeAccurate() {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", g_pre.timeAccurate);
    out(std::string("OS_TimeAccurate()->") + buf);
    return g_pre.timeAccurate;
}
void rec_Normalise(float* v) {
    float before[3] = {v[0], v[1], v[2]};
    float magSq = std::fma(v[2], v[2],
                           std::fma(v[0], v[0], v[1] * v[1]));
    if (magSq <= 0.0f) {
        v[0] = 1.0f;
    } else {
        float inv = 1.0f / std::sqrt(magSq);
        v[0] *= inv;
        v[1] *= inv;
        v[2] *= inv;
    }
    out("CVector::Normalise(" + vnum(before) + ")->" + vnum(v));
}
void rec_HandShaker(void* shaker, float arg) {
    std::string mark;
    float roll = g_pre.rollFactor.next(0.0f, mark);
    wr<float>(shaker, 0x08, roll);
    float* m = reinterpret_cast<float*>(
        static_cast<char*>(shaker) + 0x40);
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    if (g_pre.matrixPick == 1) {
        // Rotasi z +90 derajat dalam layout CMatrix.
        m[1] = 1.0f;  // yx
        m[4] = -1.0f; // xy
        m[10] = 1.0f; // zz
    } else if (g_pre.matrixPick == 2) {
        m[0] = 2.0f; m[5] = 1.0f; m[10] = 1.0f;
    } else {
        m[0] = 1.0f; m[5] = 1.0f; m[10] = 1.0f;
    }
    out("CHandShaker::Process(" + tagPtr(shaker) + "," +
        fnum(arg) + ",roll=" + fnum(roll) + ",mat=" +
        num(g_pre.matrixPick) + ")" + mark);
}
Vec3 rec_Multiply3x3(const Vec3* vec, const float* m) {
    Vec3 r{m[0] * vec->x + m[1] * vec->y + m[2] * vec->z,
           m[4] * vec->x + m[5] * vec->y + m[6] * vec->z,
           m[8] * vec->x + m[9] * vec->y + m[10] * vec->z};
    out("Multiply3x3(" + vnum3(*vec) + "," + tagPtr(m) + ")->" +
        vnum3(r));
    return r;
}
Vec3 rec_Cross(const Vec3* a, const Vec3* b) {
    Vec3 r{a->y * b->z - a->z * b->y,
           a->z * b->x - a->x * b->z,
           a->x * b->y - a->y * b->x};
    out("CrossProduct(" + vnum3(*a) + "," + vnum3(*b) + ")->" +
        vnum3(r));
    return r;
}
uint32_t rec_BankLoaded(void* self, uint16_t bank, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.bankLoaded, 1, mark);
    out("CAEAudioHardware::IsSoundBankLoaded(" + tagPtr(self) +
        "," + unum(bank) + "," + num(slot) + ")->" + num(v) + mark);
    return (uint32_t)v;
}
void rec_LoadBank(void* self, uint16_t bank, int16_t slot) {
    out("CAEAudioHardware::LoadSoundBank(" + tagPtr(self) + "," +
        unum(bank) + "," + num(slot) + ")");
}
int16_t rec_PlayingSlot(void* self, int16_t slot) {
    std::string mark;
    long long v = qnext(g_pre.playingSlot, 0, mark);
    out("CAESoundManager::AreSoundsPlayingInBankSlot(" +
        tagPtr(self) + "," + num(slot) + ")->" + num(v) + mark);
    return (int16_t)v;
}
void rec_CancelSlot(void* self, int16_t slot, uint8_t a) {
    out("CAESoundManager::CancelSoundsInBankSlot(" + tagPtr(self) +
        "," + num(slot) + "," + unum(a) + ")");
}
int16_t rec_EventPlaying(void* self, int16_t event, void* entity) {
    std::string mark;
    long long v = qnext(g_pre.eventPlaying, 0, mark);
    out("CAESoundManager::AreSoundsOfThisEventPlaying(" +
        tagPtr(self) + "," + num(event) + "," + tagPtr(entity) +
        ")->" + num(v) + mark);
    return (int16_t)v;
}
void* rec_HoldingTask(void* ped) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.holdingPick, 0, mark);
    void* ret = pick ? (void*)F.other : nullptr;
    out("CPed::GetHoldingTask(" + tagPtr(ped) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void rec_SoundInit(void* self, int16_t slot, int16_t sound,
                   void* entity, Vec3 pos, float volume,
                   float rollOff, float frequency, float doppler,
                   uint8_t frameDelay, uint16_t environment,
                   float freqVariance, int16_t playTime) {
    out("CAESound::Initialise(" + tagPtr(self) + "," + num(slot) +
        "," + num(sound) + "," + tagPtr(entity) + "," +
        vnum3(pos) + "," + fnum(volume) + "," + fnum(rollOff) +
        "," + fnum(frequency) + "," + fnum(doppler) + "," +
        unum(frameDelay) + "," + unum(environment) + "," +
        fnum(freqVariance) + "," + num(playTime) + ")");
    wr<int16_t>(self, 0x00, slot);
    wr<int16_t>(self, 0x02, sound);
    wr<void*>(self, 0x08, entity);
    wr<float>(self, 0x20, volume);
    wr<float>(self, 0x30, pos.x);
    wr<float>(self, 0x34, pos.y);
    wr<float>(self, 0x38, pos.z);
    wr<uint16_t>(self, 0x62, environment);
}
void rec_RegisterPhys(void* self, void* entity) {
    out("CAESound::RegisterWithPhysicalEntity(" + tagPtr(self) +
        "," + tagPtr(entity) + ")");
    wr<void*>(self, 0x10, entity);
}
void* rec_RequestNew(void* self, void* sound) {
    Fixture& F = g_fix[g_side];
    out("CAESoundManager::RequestNewSound(" + tagPtr(self) + "," +
        tagPtr(sound) + ",slot=" + num(rd<int16_t>(sound, 0x00)) +
        ",sound=" + num(rd<int16_t>(sound, 0x02)) +
        ",audioEvent=" + num(rd<int32_t>(sound, 0x18)) +
        ",env=" + unum(rd<uint16_t>(sound, 0x62)) + ")->OTHER");
    return F.other;
}

// ------------------------------------------------------------ seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(static_cast<unsigned char*>(
                    static_cast<void*>(&F)),
                0x5A, sizeof F);
    // Image: stride 32, 4 baris piksel pola berbeda.
    wr<int32_t>(F.image, 0x00, 0);
    wr<int32_t>(F.image, 0x04, 8);
    wr<int32_t>(F.image, 0x08, 4);
    wr<int32_t>(F.image, 0x0C, 32);
    wr<int32_t>(F.image, 0x10, 32);
    wr<void*>(F.image, 0x18, F.pixels);
    wr<void*>(F.image, 0x20, nullptr);
    for (int i = 0; i < 256; ++i)
        F.pixels[i] = (uint8_t)(i * 7 + 3);
    for (int i = 0; i < 4; ++i) F.colour[i] = -9.0f;
    // FxManager: list kosong, txd stale.
    wr<void*>(F.fxMan, 0x00, nullptr);
    wr<void*>(F.fxMan, 0x08, nullptr);
    wr<int32_t>(F.fxMan, 0x10, 0);
    wr<int32_t>(F.fxMan, 0x50, -99);
    F.bpOff = 0;
    std::strcpy(F.nameBuf, "models\\effects.fxp");
    // CarGenerator di (0,0,0), model 400 bukan boat.
    wr<int16_t>(F.carGen, 0x00, 400);
    wr<int16_t>(F.carGen, 0x04, 0);
    wr<int16_t>(F.carGen, 0x06, 0);
    wr<int16_t>(F.carGen, 0x08, 0);
    wr<uint8_t>(F.carGen, 0x0D, 0xE1); // wait + bit pad 5..7
    for (int i = 0; i < 512; ++i) F.modelPtrs[i] = nullptr;
    F.modelPtrs[400] = F.modelInfo;
    wr<int32_t>(F.modelInfo, 0x6C, 0);
    wr<float>(F.camera, 0xF8, 1.0f);
    F.centre = {100.0f, 0.0f, 0.0f};
    F.speed = {1.0f, 0.0f, 0.0f};
    F.playerInFocus = 1;
    F.genCounter = 0;
    F.currArea = 0;
    // Breakable: slot di +0x40 nol.
    F.breakPlugin = 0x40;
    wr<void*>(F.breakObj, 0x40, nullptr);
    F.breakOff = 0;
    // Entities/peds: transform (10+i,0,0), tipe objek,
    // pedType 0, playerData+wanted terhubung.
    for (int i = 0; i < 4; ++i) {
        wr<void*>(F.entities[i], 0x18, nullptr);
        wr<float>(F.entities[i], 0x08, 10.0f + i);
        wr<float>(F.entities[i], 0x0C, 0.0f);
        wr<float>(F.entities[i], 0x10, 0.0f);
        wr<uint8_t>(F.entities[i], 0x5A, 4);
        wr<void*>(F.entities[i], 0x538, F.intel);
        wr<void*>(F.entities[i], 0x540, F.playerData[i]);
        wr<int32_t>(F.entities[i], 0x54C, 0);
        wr<uint32_t>(F.entities[i], 0x584, 0);
        wr<int32_t>(F.entities[i], 0x718, 0);
        wr<int32_t>(F.entities[i], 0x720, 0);
        wr<int32_t>(F.entities[i], 0x730, 22);
        wr<void*>(F.entities[i], 0x8E0, nullptr);
        wr<void*>(F.playerData[i], 0x00, F.wanted[i]);
        wr<float>(F.wanted[i], 0x14, 1.0f);
        wr<int32_t>(F.wanted[i], 0x2C, 0);
        wr<float>(F.entityMats[i], 0x30, 20.0f + i);
        wr<float>(F.entityMats[i], 0x34, 1.0f);
        wr<float>(F.entityMats[i], 0x38, 2.0f);
    }
    wr<void*>(F.intel, 0x08, F.other2);
    for (int i = 0; i < 2; ++i)
        wr<int32_t>(F.players[i], 0xF0, 1000 + i * 100);
    for (int i = 0; i < 64; ++i) F.gxtBuf[i] = (uint16_t)(0x100 + i);
    wr<uint16_t>(F.padObj, 0x110, 0);
    F.targetingTime = -7.0f;
    // IdleCam.
    wr<float>(F.idle, 0x1C, 9.0f);
    wr<float>(F.idle, 0x20, 9.0f);
    wr<float>(F.idle, 0x24, 9.0f);
    wr<float>(F.idle, 0x8C, 1.0f);
    wr<void*>(F.idle, 0xA0, F.cam);
    wr<float>(F.cam, 0x168, 9.0f);
    wr<float>(F.cam, 0x16C, 9.0f);
    wr<float>(F.cam, 0x170, 9.0f);
    wr<float>(F.cam, 0x174, 5.0f);
    wr<float>(F.cam, 0x178, 6.0f);
    wr<float>(F.cam, 0x17C, 7.0f);
    wr<float>(F.cam, 0x18C, 9.0f);
    wr<float>(F.cam, 0x190, 9.0f);
    wr<float>(F.cam, 0x194, 9.0f);
    wr<float>(F.shaker, 0x08, -3.0f);
    // Weapon audio/chainsaw.
    wr<int8_t>(F.weapon, 0x94, 0);
    wr<uint32_t>(F.weapon, 0xA8, 111);
    wr<void*>(F.physical, 0x18, nullptr);
    wr<float>(F.physical, 0x08, 1.0f);
    wr<float>(F.physical, 0x0C, 2.0f);
    wr<float>(F.physical, 0x10, 3.0f);
    wr<float>(F.physMat, 0x30, 4.0f);
    wr<float>(F.physMat, 0x34, 5.0f);
    wr<float>(F.physMat, 0x38, 6.0f);
    F.volumesPtr = F.volumes;
    for (int i = 0; i < 1024; ++i) F.volumes[i] = 0;
    F.volumes[153] = -20;
    F.volumes[154] = 30;
    F.timerMs = 424242;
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

constexpr uint32_t kM_fx = 1u << 0;
constexpr uint32_t kM_car = 1u << 1;
constexpr uint32_t kM_break = 1u << 2;
constexpr uint32_t kM_crime = 1u << 3;
constexpr uint32_t kM_pad = 1u << 4;
constexpr uint32_t kM_idle = 1u << 5;
constexpr uint32_t kM_chain = 1u << 6;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b",
     reinterpret_cast<void*>(&rec_AddTxdSlot), kM_fx},
    {"_ZN9CTxdStore7LoadTxdEiPKc",
     reinterpret_cast<void*>(&rec_LoadTxd), kM_fx},
    {"_ZN9CTxdStore6AddRefEi",
     reinterpret_cast<void*>(&rec_AddRef), kM_fx},
    {"_ZN9CTxdStore14PushCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PushTxd), kM_fx},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
     reinterpret_cast<void*>(&rec_SetTxd), kM_fx},
    {"_ZN9CTxdStore13PopCurrentTxdEv",
     reinterpret_cast<void*>(&rec_PopTxd), kM_fx},
    {"_Z8OpenFilePKcS0_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_fx},
    {"_Z8ReadLineyPci",
     reinterpret_cast<void*>(&rec_ReadLineFree), kM_fx},
    {"_Z9CloseFiley",
     reinterpret_cast<void*>(&rec_CloseFile), kM_fx},
    {"_ZN12FxSystemBP_cnwEm",
     reinterpret_cast<void*>(&rec_BpNew), kM_fx},
    {"_ZN12FxSystemBP_c4LoadEPcyi",
     reinterpret_cast<void*>(&rec_BpLoad), kM_fx},
    {"_ZN6List_c7AddItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_ListAddItem), kM_fx},
    {"_ZN14FxMemoryPool_c8OptimiseEv",
     reinterpret_cast<void*>(&rec_Optimise), kM_fx},
    {"_Z23FindPlayerCentreOfWorldi",
     reinterpret_cast<void*>(&rec_FindCentre), kM_car},
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf",
     reinterpret_cast<void*>(&rec_SphereVisible), kM_car},
    {"_ZN10COcclusion18IsPositionOccludedE7CVectorf",
     reinterpret_cast<void*>(&rec_Occluded), kM_car},
    {"_Z15FindPlayerSpeedi",
     reinterpret_cast<void*>(&rec_FindSpeed), kM_car},
    {"_Z12RwStreamReadP8RwStreamPvj",
     reinterpret_cast<void*>(&rec_StreamRead), kM_break},
    {"_Znam", reinterpret_cast<void*>(&rec_NewArray), kM_break},
    {"_Z13RwTextureReadPKcS0_",
     reinterpret_cast<void*>(&rec_TextureRead), kM_break},
    {"_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi",
     reinterpret_cast<void*>(&rec_PoliceDontCare), kM_crime},
    {"_Z17IsPedPointerValidP4CPed",
     reinterpret_cast<void*>(&rec_PedValid), kM_crime},
    {"_ZN5CText3GetEPKc",
     reinterpret_cast<void*>(&rec_TextGet), kM_crime},
    {"_ZN9CMessages13AddBigMessageEPtjt",
     reinterpret_cast<void*>(&rec_AddBigMessage), kM_crime},
    {"_Z13FindPlayerPedi",
     reinterpret_cast<void*>(&rec_FindPlayerPed),
     kM_crime | kM_pad | kM_chain},
    {"_ZN7CWanted21WorkOutPolicePresenceE7CVectorf",
     reinterpret_cast<void*>(&rec_Presence), kM_crime},
    {"_ZN13CLocalisation10GermanGameEv",
     reinterpret_cast<void*>(&rec_GermanGame), kM_crime},
    {"_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb",
     reinterpret_cast<void*>(&rec_RegisterCrime), kM_crime},
    {"_ZN7CWanted25RegisterCrime_ImmediatelyE10eCrimeTypeRK7CVectoryb",
     reinterpret_cast<void*>(&rec_RegisterCrimeImm), kM_crime},
    {"_ZN7CWanted20SetWantedLevelNoDropEi",
     reinterpret_cast<void*>(&rec_WantedNoDrop), kM_crime},
    {"_ZN10CPlayerPed20SetWantedLevelNoDropEi",
     reinterpret_cast<void*>(&rec_PlayerNoDrop), kM_crime},
    {"_ZNK12CTaskManager20FindActiveTaskByTypeEi",
     reinterpret_cast<void*>(&rec_FindTask), kM_pad},
    {"_ZN4CHID12GetInputTypeEv",
     reinterpret_cast<void*>(&rec_HidType), kM_pad},
    {"_ZN14MobileSettings12IsLockOnModeEv",
     reinterpret_cast<void*>(&rec_LockOn), kM_pad},
    {"_ZN14MobileSettings13IsFreeAimModeEv",
     reinterpret_cast<void*>(&rec_FreeAim), kM_pad},
    {"_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di",
     reinterpret_cast<void*>(&rec_IsTouched), kM_pad},
    {"_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di",
     reinterpret_cast<void*>(&rec_IsReleased), kM_pad},
    {"_ZN4CHID9IsPressedE10HIDMappingPf",
     reinterpret_cast<void*>(&rec_HidPressed), kM_pad},
    {"_ZNK16CPedIntelligence14GetTaskJetPackEv",
     reinterpret_cast<void*>(&rec_GetJetPack), kM_pad},
    {"_Z15OS_TimeAccuratev",
     reinterpret_cast<void*>(&rec_TimeAccurate), kM_pad},
    {"_ZN7CVector9NormaliseEv",
     reinterpret_cast<void*>(&rec_Normalise), kM_idle},
    {"_ZN11CHandShaker7ProcessEf",
     reinterpret_cast<void*>(&rec_HandShaker), kM_idle},
    {"_Z11Multiply3x3RK7CVectorRK7CMatrix",
     reinterpret_cast<void*>(&rec_Multiply3x3), kM_idle},
    {"_Z12CrossProductRK7CVectorS1_",
     reinterpret_cast<void*>(&rec_Cross), kM_idle},
    {"_ZN16CAEAudioHardware17IsSoundBankLoadedEts",
     reinterpret_cast<void*>(&rec_BankLoaded), kM_chain},
    {"_ZN16CAEAudioHardware13LoadSoundBankEts",
     reinterpret_cast<void*>(&rec_LoadBank), kM_chain},
    {"_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs",
     reinterpret_cast<void*>(&rec_PlayingSlot), kM_chain},
    {"_ZN15CAESoundManager22CancelSoundsInBankSlotEsh",
     reinterpret_cast<void*>(&rec_CancelSlot), kM_chain},
    {"_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity",
     reinterpret_cast<void*>(&rec_EventPlaying), kM_chain},
    {"_ZN4CPed14GetHoldingTaskEv",
     reinterpret_cast<void*>(&rec_HoldingTask), kM_chain},
    {"_ZN8CAESound10InitialiseEssP14CAEAudioEntity7CVectorffffhtfs",
     reinterpret_cast<void*>(&rec_SoundInit), kM_chain},
    {"_ZN8CAESound26RegisterWithPhysicalEntityEP7CEntity",
     reinterpret_cast<void*>(&rec_RegisterPhys), kM_chain},
    {"_ZN15CAESoundManager15RequestNewSoundEP8CAESound",
     reinterpret_cast<void*>(&rec_RequestNew), kM_chain},
};

using SpanFn = void (*)(const void*, long, long, long, float*);
using LoadFxFn = uint8_t (*)(void*, char*);
using CarFn = uint8_t (*)(void*);
using BreakFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using CrimeFn = void (*)(int32_t, void*, void*);
using PadFn = int32_t (*)(void*);
using IdleFn = void (*)(void*, float, float, float);
using ChainFn = void (*)(void*, void*, int32_t);
struct Fns {
    SpanFn span[2];
    LoadFxFn loadFx[2];
    CarFn car[2];
    BreakFn breakRead[2];
    CrimeFn crime[2];
    PadFn pad[2];
    IdleFn idle[2];
    ChainFn chain[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZL20ImageResampleGetSpanPK7RwImagelllP10RwRGBAReal",
                f.span[0], f.span[1]) ||
        !c.pair("_ZN11FxManager_c13LoadFxProjectEPc", f.loadFx[0],
                f.loadFx[1]) ||
        !c.pair("_ZN13CCarGenerator30CheckIfWithinRangeOfAnyPlayersEv",
                f.car[0], f.car[1]) ||
        !c.pair("_Z19BreakableStreamReadP8RwStreamiPvii",
                f.breakRead[0], f.breakRead[1]) ||
        !c.pair("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed",
                f.crime[0], f.crime[1]) ||
        !c.pair("_ZN4CPad17GetEnterTargetingEv", f.pad[0],
                f.pad[1]) ||
        !c.pair("_ZN8CIdleCam18FinaliseIdleCameraEfff", f.idle[0],
                f.idle[1]) ||
        !c.pair("_ZN20CAEWeaponAudioEntity19ReportChainsawEventEP9CPhysicali",
                f.chain[0], f.chain[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.span[side]);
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
            c.check(found,
                    (std::string("w80 slot GOT ") +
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
            {"_ZN6CWorld13PlayerInFocusE", nullptr,
             (void*)&F.playerInFocus, kM_car | kM_crime},
            {"TheCamera", nullptr, (void*)F.camera, kM_car},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
             (void*)F.modelPtrs, kM_car},
            {"_ZN17CTheCarGenerators34GenerateEvenIfPlayerIsCloseCounterE",
             nullptr, (void*)&F.genCounter, kM_car},
            {"_ZN5CGame8currAreaE", nullptr, (void*)&F.currArea,
             kM_car},
            {"g_BreakablePlugin", nullptr, (void*)&F.breakPlugin,
             kM_break},
            {"_ZN6CWorld7PlayersE", nullptr, (void*)F.players,
             kM_crime},
            {"TheText", nullptr, (void*)F.textObj, kM_crime},
            {"targetingTime", "_ZL13targetingTime",
             (void*)&F.targetingTime, kM_pad},
            {"gHandShaker", nullptr, (void*)F.shaker, kM_idle},
            {"AEAudioHardware", nullptr, (void*)F.hwObj, kM_chain},
            {"AESoundManager", nullptr, (void*)F.mgrObj, kM_chain},
            {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE", nullptr,
             (void*)&F.volumesPtr, kM_chain},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             (void*)&F.timerMs, kM_chain},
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
                    (std::string("w80 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w80 GOT patch sink+global sisa-kecil");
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

} // namespace wave80

// ------------------------------------------------------------- cases
DT_TEST(wave80, w80_resample_span,
        "_ZL20ImageResampleGetSpanPK7RwImagelllP10RwRGBAReal") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, 0)) return;
    auto run = [&](int side, long x0, long x1, long y) {
        Fixture& F = g_fix[side];
        f.span[side](F.image, x0, x1, y, F.colour);
        out("span(" + num(x0) + "," + num(x1) + "," + num(y) +
            ")->" + vnum(F.colour) + "," + fnum(F.colour[3]) +
            ",img=" +
            hexBytes(F.image, 0x18) +
            ",px0=" + hexBytes(F.pixels, 8));
    };
    script(c, {"span(65536,98304,0)->"}, {"nan"},
           "w80 span satu piksel sebagian", [&](int side) {
               run(side, 1 << 16, 1 << 16 | 1 << 15, 0);
           });
    script(c, {"span(131072,196608,65536)->"}, {"nan"},
           "w80 span tepat satu piksel baris1", [&](int side) {
               run(side, 2 << 16, 3 << 16, 1 << 16);
           });
    script(c, {"span(32768,229376,131072)->"}, {"nan"},
           "w80 span multi tepi berbobot", [&](int side) {
               // 0.5 .. 3.5 di baris 2: tepi 0.5+utuh+utuh+0.5.
               run(side, 1 << 15, 3 << 16 | 1 << 15, 2 << 16);
           });
    script(c, {"span(0,262144,0)->"}, {"nan"},
           "w80 span tepi kanan bobot nol", [&](int side) {
               run(side, 0, 4 << 16, 0);
           });
    script(c, {"nan"}, {},
           "w80 span nol NaN", [&](int side) {
               run(side, 2 << 16, 2 << 16, 0);
           });
    script(c, {"span(163840,98304,196608)->"}, {"nan"},
           "w80 span negatif baris3", [&](int side) {
               run(side, 2 << 16 | 1 << 15, 1 << 16 | 1 << 15,
                   3 << 16);
           });
    script(c, {"span(458752,524288,0)->"}, {"nan"},
           "w80 span piksel terakhir", [&](int side) {
               run(side, 7 << 16, 8 << 16, 0);
           });
}

DT_TEST(wave80, w80_load_fx, "_ZN11FxManager_c13LoadFxProjectEPc") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_fx)) return;
    auto state = [&](int side, uint8_t ret) {
        Fixture& F = g_fix[side];
        out("state ret=" + unum(ret) +
            ",txd=" + num(rd<int32_t>(F.fxMan, 0x50)) +
            ",head=" + tagPtr(rd<void*>(F.fxMan, 0x00)) +
            ",tail=" + tagPtr(rd<void*>(F.fxMan, 0x08)) +
            ",num=" + num(rd<int32_t>(F.fxMan, 0x10)) +
            ",name=" + F.nameBuf);
        void* item = rd<void*>(F.fxMan, 0x00);
        while (item) {
            out("bp " + tagPtr(item) +
                ",prev=" + tagPtr(rd<void*>(item, 0x00)) +
                ",next=" + tagPtr(rd<void*>(item, 0x08)) +
                ",sphere=" + tagPtr(rd<void*>(item, 0x30)));
            item = rd<void*>(item, 0x08);
        }
    };
    script(c,
           {"CTxdStore::LoadTxd(42,models\\effectsPC.txd)",
            "OpenFile(models\\effects.fxp,r)->0", "state ret=0"},
           {"PopCurrentTxd", "Optimise", "CloseFile"},
           "w80 fx open gagal txd tetap current",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.openFile.set({0});
               state(side, f.loadFx[side](F.fxMan, F.nameBuf));
           });
    script(c,
           {"ReadLine(777,256,\"HEADER token\")",
            "CloseFile(777)", "PopCurrentTxd", "Optimise",
            "state ret=1", "num=0"},
           {"FxSystemBP_c::Load", "operator new"},
           "w80 fx bukan sistem", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {"HEADER token", "junk1",
                              "OTHER_DATA: x"};
               state(side, f.loadFx[side](F.fxMan, F.nameBuf));
           });
    script(c,
           {"FxSystemBP_c::Load(BPARENA,null,777,3",
            "List_c::AddItem(FXMAN,BPARENA)->0", "num=1"},
           {},
           "w80 fx satu sistem", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {"HEADER", "junk", "FX_SYSTEM_DATA:",
                              "3", "junk", "END"};
               state(side, f.loadFx[side](F.fxMan, F.nameBuf));
           });
    script(c,
           {"FxSystemBP_c::Load(BPARENA,null,777,1",
            ",777,2", "num=2"},
           {},
           "w80 fx dua sistem prepend", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {"HEADER", "j", "FX_SYSTEM_DATA: x",
                              "1", "j", "FX_SYSTEM_DATA:", "2",
                              "j", "END"};
               state(side, f.loadFx[side](F.fxMan, F.nameBuf));
           });
    script(c,
           {"CTxdStore::AddTxdSlot(fx,txd,0)->-1",
            "CTxdStore::LoadTxd(-1,aPC.txd)",
            "FxSystemBP_c::Load(BPARENA,null,777,0"},
           {},
           "w80 fx slot -1 nama pendek versi non-numerik",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.addTxd.set({-1});
               std::strcpy(F.nameBuf, "a.fxp");
               g_pre.lines = {"H", "j", "FX_SYSTEM_DATA:",
                              "abc", "j", "END"};
               state(side, f.loadFx[side](F.fxMan, F.nameBuf));
           });
}

DT_TEST(wave80, w80_car_range,
        "_ZN13CCarGenerator30CheckIfWithinRangeOfAnyPlayersEv") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_car)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        uint8_t ret = f.car[side](F.carGen);
        out("state ret=" + unum(ret) + ",gen=" +
            hexBytes(F.carGen, 0x20));
    };
    script(c, {"FindPlayerCentreOfWorld(1)", "state ret=0"},
           {"IsSphereVisible", "FindPlayerSpeed"},
           "w80 car dz terlalu besar", [&](int side) {
               g_fix[side].centre = {0.0f, 0.0f, 60.0f};
               run(side);
           });
    script(c, {"state ret=0"}, {"FindPlayerSpeed"},
           "w80 car dz NaN", [&](int side) {
               g_fix[side].centre = {0.0f, 0.0f,
                                     std::numeric_limits<float>::
                                         quiet_NaN()};
               run(side);
           });
    script(c, {"state ret=0"}, {"FindPlayerSpeed"},
           "w80 car jauh wait dibersihkan", [&](int side) {
               // dist 200 >= 160, wait bit0 awal 1 -> 0,
               // bit pad 5..7 tetap.
               g_fix[side].centre = {200.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c,
           {"CCamera::IsSphereVisible(CAMERA,(0.0000,0.0000,"
            "0.0000),0.0000)->1",
            "COcclusion::IsPositionOccluded", "state ret=1"},
           {},
           "w80 car boat terlihat luar 160x counter paksa",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.modelInfo, 0x6C, 5);
               F.centre = {200.0f, 0.0f, 0.0f};
               F.genCounter = 3;
               g_pre.sphere.set({1});
               g_pre.occluded.set({0});
               run(side);
           });
    script(c, {"state ret=0"}, {"FindPlayerSpeed"},
           "w80 car boat teroklusi jauh", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.modelInfo, 0x6C, 5);
               F.centre = {200.0f, 0.0f, 0.0f};
               g_pre.sphere.set({1});
               g_pre.occluded.set({1});
               run(side);
           });
    script(c, {"state ret=0"}, {"IsPositionOccluded"},
           "w80 car boat tak terlihat jauh", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.modelInfo, 0x6C, 5);
               F.centre = {200.0f, 0.0f, 0.0f};
               g_pre.sphere.set({0});
               run(side);
           });
    script(c, {"state ret=1"}, {"IsSphereVisible"},
           "w80 car annulus bergerak menjauh", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.carGen, 0x0D, 0xE0);
               F.centre = {150.0f, 0.0f, 0.0f};
               // dx=150, speed x negatif: dot<0, menjauh.
               F.speed = {-1.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=0"}, {},
           "w80 car annulus mendekat", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.carGen, 0x0D, 0xE0);
               F.centre = {150.0f, 0.0f, 0.0f};
               F.speed = {1.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=1"}, {},
           "w80 car dot nol", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.carGen, 0x0D, 0xE0);
               F.centre = {150.0f, 0.0f, 0.0f};
               F.speed = {0.0f, 5.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=0"}, {"FindPlayerSpeed"},
           "w80 car wait-flag menahan", [&](int side) {
               g_fix[side].centre = {150.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=0"}, {"FindPlayerSpeed"},
           "w80 car terlalu dekat tanpa prioritas",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.carGen, 0x0D, 0xE0);
               F.centre = {100.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=1"}, {},
           "w80 car terlalu dekat high-priority menjauh",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.carGen, 0x0D, 0xE2);
               F.centre = {100.0f, 0.0f, 0.0f};
               F.speed = {-1.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=0"}, {"FindPlayerSpeed"},
           "w80 car currArea0 genZ tinggi", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.carGen, 0x0D, 0xE0);
               wr<int16_t>(F.carGen, 0x08, 8000); // z=1000
               F.centre = {150.0f, 0.0f, 1000.0f};
               F.currArea = 0;
               run(side);
           });
    script(c, {"state ret=1"}, {},
           "w80 car currArea1 genZ tinggi menjauh",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.carGen, 0x0D, 0xE0);
               wr<int16_t>(F.carGen, 0x08, 8000);
               F.centre = {150.0f, 0.0f, 1000.0f};
               F.currArea = 1;
               F.speed = {-1.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=0"}, {"FindPlayerSpeed"},
           "w80 car multiplier kecil jauh", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.camera, 0xF8, 0.5f);
               F.centre = {100.0f, 0.0f, 0.0f};
               run(side);
           });
    script(c, {"state ret=0"}, {"IsSphereVisible"},
           "w80 car model negatif bukan boat", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.carGen, 0x00, -5);
               F.centre = {200.0f, 0.0f, 0.0f};
               run(side);
           });
}

DT_TEST(wave80, w80_break_read,
        "_Z19BreakableStreamReadP8RwStreamiPvii") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_break)) return;
    auto header = [](uint32_t version, uint16_t verts,
                     uint16_t tris, uint16_t groups) {
        std::string h(0x34, '\0');
        std::memcpy(&h[0x00], &version, 4);
        std::memcpy(&h[0x04], &verts, 2);
        std::memcpy(&h[0x14], &tris, 2);
        std::memcpy(&h[0x20], &groups, 2);
        return h;
    };
    auto pattern = [](int seed, size_t n) {
        std::string p(n, '\0');
        for (size_t i = 0; i < n; ++i)
            p[i] = (char)(seed + (int)i * 3);
        return p;
    };
    auto name32 = [](const char* name) {
        std::string p(32, '\0');
        std::memcpy(&p[0], name, std::strlen(name));
        return p;
    };
    auto state = [&](int side, void* ret, int32_t slotOff) {
        Fixture& F = g_fix[side];
        void* slot = rd<void*>(F.breakObj, slotOff);
        out("state ret=" + tagPtr(ret) +
            ",slot=" + tagPtr(slot) +
            ",slotBytes=" +
            hexBytes(F.breakObj + slotOff, 8));
        if (slot && tagPtr(slot).rfind("BREAKARENA", 0) == 0) {
            const unsigned char* info =
                static_cast<const unsigned char*>(slot);
            auto rel = [&](size_t off) {
                const unsigned char* p = rd<const unsigned char*>(
                    info, off);
                return p ? num((long long)(p - info))
                         : std::string("null");
            };
            out("info version=" + unum(rd<uint32_t>(info, 0x00)) +
                ",verts=" + unum(rd<uint16_t>(info, 0x04)) +
                ",tris=" + unum(rd<uint16_t>(info, 0x20)) +
                ",groups=" + unum(rd<uint16_t>(info, 0x38)) +
                ",pad=" + hexBytes(info + 0x06, 2) + "/" +
                hexBytes(info + 0x22, 6) + "/" +
                hexBytes(info + 0x3A, 6) +
                ",rel v=" + rel(0x08) + ",t=" + rel(0x10) +
                ",c=" + rel(0x18) + ",i=" + rel(0x28) +
                ",g=" + rel(0x30) + ",p=" + rel(0x40) +
                ",n=" + rel(0x48) + ",m=" + rel(0x50) +
                ",mc=" + rel(0x58));
            void** textures = rd<void**>(info, 0x40);
            for (int i = 0; i < rd<uint16_t>(info, 0x38); ++i)
                out("texture[" + num(i) +
                    "]=" + tagPtr(textures[i]));
        }
    };
    script(c,
           {"RwStreamRead(STREAM,BREAKOBJ+0x40,4",
            "state ret=STREAM,slot=null"},
           {"operator new[]", "RwTextureRead"},
           "w80 break slot nol", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.chunks = {std::string(4, '\0')};
               state(side,
                     f.breakRead[side](F.streamObj, 7, F.breakObj,
                                       8, 9),
                     0x40);
           });
    script(c,
           {"operator new[](96)->BREAKARENA", "groups=0",
            "slot=BREAKARENA"},
           {"RwTextureRead"},
           "w80 break high-half stale header nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint64_t>(F.breakObj, 0x40,
                            0xFFFFFFFF00000000ULL);
               g_pre.chunks = {std::string(4, '\0'),
                               header(9, 0, 0, 0),
                               "", "", "", "", "", "", "", ""};
               state(side,
                     f.breakRead[side](F.streamObj, 0, F.breakObj,
                                       0, 0),
                     0x40);
           });
    script(c,
           {"RwTextureRead(texA,null)->OTHER",
            "RwTextureRead(texB,maskB)->OTHER2",
            "verts=2,tris=1,groups=2"},
           {},
           "w80 break penuh dua grup", [&](int side) {
               Fixture& F = g_fix[side];
               std::string slotChunk(4, '\0');
               slotChunk[0] = 1;
               g_pre.chunks = {slotChunk, header(3, 2, 1, 2),
                               pattern(10, 24), pattern(40, 16),
                               pattern(70, 8), pattern(90, 6),
                               pattern(100, 2),
                               name32("texA") + name32("texB"),
                               name32("") + name32("maskB"),
                               pattern(120, 24)};
               g_pre.texturePick.set({1, 2});
               state(side,
                     f.breakRead[side](F.streamObj, 1, F.breakObj,
                                       2, 3),
                     0x40);
           });
    script(c,
           {"RwStreamRead(STREAM,BREAKOBJ+0x18,4",
            "RwTextureRead(only,m)->null", "groups=1"},
           {},
           "w80 break offset plugin lain texture null",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.breakPlugin = 0x18;
               wr<void*>(F.breakObj, 0x18, nullptr);
               std::string slotChunk(4, '\0');
               slotChunk[0] = 1;
               g_pre.chunks = {slotChunk, header(1, 0, 0, 1),
                               "", "", "", "", "",
                               name32("only"), name32("m"),
                               pattern(5, 12)};
               g_pre.texturePick.set({0});
               state(side,
                     f.breakRead[side](F.streamObj, 0, F.breakObj,
                                       0, 0),
                     0x18);
           });
}

DT_TEST(wave80, w80_report_crime,
        "_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_crime)) return;
    // committed=ENTITIES[2], victim=ENTITIES[3],
    // player=ENTITIES[0] (playerPick 1).
    auto state = [&](int side) {
        Fixture& F = g_fix[side];
        out("state score0=" + num(rd<int32_t>(F.players[0], 0xF0)) +
            ",score1=" + num(rd<int32_t>(F.players[1], 0xF0)));
    };
    auto victimPed = [&](int side, int32_t pedType) {
        Fixture& F = g_fix[side];
        wr<uint8_t>(F.entities[3], 0x5A, 3);
        wr<int32_t>(F.entities[3], 0x720, pedType);
    };
    script(c, {"state score0=1000"}, {"FindPlayerPed"},
           "w80 crime committed null", [&](int side) {
               Fixture& F = g_fix[side];
               f.crime[side](2, F.entities[3], nullptr);
               state(side);
           });
    script(c, {"state"}, {"PoliceDontCare", "FindPlayerPed"},
           "w80 crime tipe ped bukan player", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.entities[2], 0x720, 2);
               f.crime[side](2, F.entities[3], F.entities[2]);
               wr<int32_t>(F.entities[2], 0x720, -1);
               f.crime[side](2, F.entities[3], F.entities[2]);
               state(side);
           });
    script(c,
           {"CPedType::PoliceDontCare(7)->1", "state"},
           {"FindPlayerPed", "RegisterCrime"},
           "w80 crime none victim ped", [&](int side) {
               Fixture& F = g_fix[side];
               victimPed(side, 7);
               g_pre.dontCare.set({1});
               f.crime[side](0, F.entities[3], F.entities[2]);
               state(side);
           });
    script(c,
           {"CText::Get(TEXT,GOODBOY)->GXT",
            "CMessages::AddBigMessage(GXT,5000,0)",
            "score1=1150"},
           {"RegisterCrime", "WorkOutPolicePresence"},
           "w80 crime hit ped dikejar hidup", [&](int side) {
               Fixture& F = g_fix[side];
               victimPed(side, 7);
               wr<uint32_t>(F.entities[3], 0x584, 1u << 23);
               wr<int32_t>(F.entities[3], 0x54C, 10);
               g_pre.dontCare.set({0});
               g_pre.pedValid.set({1});
               f.crime[side](2, F.entities[3], F.entities[2]);
               state(side);
           });
    script(c, {"state score1=1100"},
           {"AddBigMessage", "RegisterCrime"},
           "w80 crime hit ped dikejar mati", [&](int side) {
               Fixture& F = g_fix[side];
               victimPed(side, 7);
               wr<uint32_t>(F.entities[3], 0x584, 1u << 23);
               wr<int32_t>(F.entities[3], 0x54C, 55);
               g_pre.dontCare.set({0});
               g_pre.pedValid.set({1});
               f.crime[side](2, F.entities[3], F.entities[2]);
               state(side);
           });
    script(c,
           {"CWanted::WorkOutPolicePresence(ENTITIES,"
            "(12.0000,0.0000,0.0000),14.0000)->0",
            "CWanted::RegisterCrime(WANTED,2,"},
           {"RegisterCrime_Immediately", "GermanGame"},
           "w80 crime hit ped tak dikejar registrasi",
           [&](int side) {
               Fixture& F = g_fix[side];
               victimPed(side, 7);
               g_pre.dontCare.set({1});
               g_pre.pedValid.set({1});
               g_pre.playerPick.set({1, 1});
               g_pre.presence.set({0});
               f.crime[side](2, F.entities[3], F.entities[2]);
               state(side);
           });
    script(c,
           {"CPlayerPed::SetWantedLevelNoDrop(ENTITIES,2)"},
           {"WorkOutPolicePresence", "RegisterCrime"},
           "w80 crime multiplier negatif stab cop",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.wanted[0], 0x14, -1.0f);
               g_pre.playerPick.set({1, 1});
               f.crime[side](19, nullptr, F.entities[2]);
               state(side);
           });
    script(c,
           {"WorkOutPolicePresence", ",60.0000)->1",
            "RegisterCrime_Immediately(WANTED,12,",
            "CWanted::SetWantedLevelNoDrop(WANTED,1)"},
           {"GermanGame"},
           "w80 crime presence immediate range heli",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.wanted[0], 0x14,
                         std::numeric_limits<float>::quiet_NaN());
               g_pre.playerPick.set({1, 1, 1});
               g_pre.presence.set({1});
               f.crime[side](12, nullptr, F.entities[2]);
               state(side);
           });
    script(c,
           {"CLocalisation::GermanGame()->1",
            "RegisterCrime_Immediately(WANTED,4,"},
           {},
           "w80 crime german shoot ped", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick.set({1, 1, 1});
               g_pre.presence.set({0});
               g_pre.german.set({1});
               f.crime[side](4, nullptr, F.entities[2]);
               state(side);
           });
    script(c,
           {"CLocalisation::GermanGame()->0",
            "CWanted::RegisterCrime(WANTED,5,",
            "CPlayerPed::SetWantedLevelNoDrop(ENTITIES,2)"},
           {"RegisterCrime_Immediately"},
           "w80 crime bukan german shoot cop bump",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick.set({1, 1, 1});
               g_pre.presence.set({0});
               g_pre.german.set({0});
               f.crime[side](5, nullptr, F.entities[2]);
               state(side);
           });
    script(c,
           {"CWanted::RegisterCrime(WANTED,3,",
            "CPlayerPed::SetWantedLevelNoDrop(ENTITIES,1)"},
           {"PoliceDontCare"},
           "w80 crime hit cop victim kendaraan posisi matriks",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.entities[3], 0x5A, 2);
               wr<void*>(F.entities[2], 0x18, F.entityMats[2]);
               g_pre.playerPick.set({1, 1, 1});
               g_pre.presence.set({0});
               f.crime[side](3, F.entities[3], F.entities[2]);
               state(side);
           });
    script(c,
           {",30.0000)->0", "RegisterCrime(WANTED,20,"},
           {"GermanGame", "SetWantedLevelNoDrop"},
           "w80 crime range destroy vehicle", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick.set({1, 1});
               g_pre.presence.set({0});
               f.crime[side](20, nullptr, F.entities[2]);
               state(side);
           });
}

DT_TEST(wave80, w80_enter_target, "_ZN4CPad17GetEnterTargetingEv") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_pad)) return;
    auto run = [&](int side) {
        Fixture& F = g_fix[side];
        int32_t ret = f.pad[side](F.padObj);
        out("state ret=" + num(ret) +
            ",targetingTime=" + fnum(F.targetingTime));
    };
    auto weapon = [&](int side, int32_t type) {
        wr<int32_t>(g_fix[side].entities[0], 0x730, type);
    };
    script(c, {"state ret=0"}, {"FindPlayerPed"},
           "w80 pad disabled", [&](int side) {
               wr<uint16_t>(g_fix[side].padObj, 0x110, 1);
               run(side);
           });
    script(c,
           {"CTaskManager::FindActiveTaskByType(OTHER2,307)->TASK",
            "state ret=0"},
           {"IsTouched", "IsFreeAimMode"},
           "w80 pad lock-on task aktif", [&](int side) {
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({1});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({1});
               run(side);
           });
    script(c,
           {"CTouchInterface::IsTouched(19,null,1)->1",
            "state ret=1"},
           {"IsReleased", "OS_TimeAccurate"},
           "w80 pad lock-on senjata targeting sentuh",
           [&](int side) {
               weapon(side, 33);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({1});
               g_pre.lockOn.set({0});
               g_pre.touched.set({1});
               run(side);
           });
    script(c,
           {"CTouchInterface::IsReleased(19,null,1)->1",
            "OS_TimeAccurate()->123.500",
            "targetingTime=123.5000"},
           {},
           "w80 pad lock-on released menulis waktu",
           [&](int side) {
               weapon(side, 34);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({1});
               g_pre.released.set({1});
               run(side);
           });
    script(c, {"state ret=0,targetingTime=-7.0000"},
           {"OS_TimeAccurate"},
           "w80 pad lock-on tak released", [&](int side) {
               weapon(side, 35);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({2});
               g_pre.lockOn.set({1});
               g_pre.released.set({0});
               run(side);
           });
    script(c, {"state ret=0"}, {"GetTaskJetPack", "IsTouched"},
           "w80 pad lock-on senjata 4 dan 8", [&](int side) {
               g_pre.playerPick.set({1, 1});
               g_pre.taskPick.set({0, 0});
               g_pre.hidType.set({0, 0});
               g_pre.lockOn.set({1, 1});
               weapon(side, 4);
               run(side);
               weapon(side, 8);
               run(side);
           });
    script(c,
           {"CPedIntelligence::GetTaskJetPack(INTEL)->TASK",
            "CTouchInterface::IsTouched(22,null,1)->1",
            "state ret=1"},
           {"IsTouched(1,"},
           "w80 pad jetpack sentuh short-circuit",
           [&](int side) {
               weapon(side, 22);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({1});
               g_pre.jetpackPick.set({1});
               g_pre.touched.set({1});
               g_pre.hidPressed.set({0});
               run(side);
           });
    script(c,
           {"CHID::IsPressed(36,null)->1", "state ret=1"},
           {"IsTouched"},
           "w80 pad hid pressed langsung", [&](int side) {
               weapon(side, 22);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({1});
               g_pre.jetpackPick.set({0});
               g_pre.hidPressed.set({1});
               run(side);
           });
    script(c,
           {"CHID::IsPressed(36,null)->1",
            "CTouchInterface::IsTouched(1,null,1)->0",
            "state ret=0"},
           {},
           "w80 pad hid pressed jetpack input1 sentuh",
           [&](int side) {
               weapon(side, 22);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({1});
               g_pre.lockOn.set({0});
               g_pre.jetpackPick.set({1});
               // r=IsTouched(22) dulu, lalu IsTouched(1).
               g_pre.touched.set({0, 0});
               g_pre.hidPressed.set({1});
               run(side);
           });
    script(c, {"state ret=0"}, {"FindActiveTaskByType(OTHER2,307)->TASK"},
           "w80 pad free-aim senjata terlarang", [&](int side) {
               weapon(side, 37);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({0});
               g_pre.freeAim.set({1});
               run(side);
           });
    script(c, {"state ret=0"}, {"IsTouched"},
           "w80 pad free-aim task aktif", [&](int side) {
               weapon(side, 22);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({1});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({0});
               g_pre.freeAim.set({1});
               run(side);
           });
    script(c,
           {"CTouchInterface::IsTouched(1,null,1)->0",
            "CTouchInterface::IsTouched(19,null,1)->1",
            "state ret=1"},
           {"IsReleased"},
           "w80 pad free-aim input2 sentuh kedua",
           [&](int side) {
               weapon(side, 22);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({2});
               g_pre.lockOn.set({0});
               g_pre.freeAim.set({1});
               g_pre.touched.set({0, 1});
               run(side);
           });
    script(c,
           {"CTouchInterface::IsReleased(19,null,1)->1",
            "targetingTime=123.5000", "state ret=1"},
           {},
           "w80 pad free-aim released", [&](int side) {
               weapon(side, 22);
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({0});
               g_pre.freeAim.set({1});
               g_pre.released.set({1});
               run(side);
           });
    script(c, {"MobileSettings::IsFreeAimMode()->0", "state ret=0"},
           {"IsTouched", "IsReleased"},
           "w80 pad bukan lock-on bukan free-aim",
           [&](int side) {
               g_pre.playerPick.set({1});
               g_pre.taskPick.set({0});
               g_pre.hidType.set({0});
               g_pre.lockOn.set({0});
               g_pre.freeAim.set({0});
               run(side);
           });
}

DT_TEST(wave80, w80_finalise_idle,
        "_ZN8CIdleCam18FinaliseIdleCameraEfff") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_idle)) return;
    auto run = [&](int side, float rotX, float rotZ, float shake) {
        Fixture& F = g_fix[side];
        f.idle[side](F.idle, rotX, rotZ, shake);
        out("state front=" +
            vnum(reinterpret_cast<float*>(F.cam + 0x168)) +
            ",source=" +
            vnum(reinterpret_cast<float*>(F.cam + 0x174)) +
            ",up=" + vnum(reinterpret_cast<float*>(F.cam + 0x18C)) +
            ",lastIdle=" +
            vnum(reinterpret_cast<float*>(F.idle + 0x1C)) +
            ",degree=" + fnum(rd<float>(F.idle, 0x8C)));
    };
    script(c,
           {"CHandShaker::Process(SHAKER,0.0000,roll=0.0000,mat=0)",
            "Multiply3x3(", "CrossProduct(", "state front="},
           {},
           "w80 idle rotasi nol", [&](int side) {
               g_pre.rollFactor.v = {0.0f};
               run(side, 0.0f, 0.0f, 0.0f);
           });
    script(c, {"state front="}, {},
           "w80 idle rotX pi/2 fixZeroFront", [&](int side) {
               g_pre.rollFactor.v = {0.0f};
               run(side, 1.5707963f, 0.0f, 0.0f);
           });
    script(c,
           {"CHandShaker::Process(SHAKER,1.0000,roll=0.5000,mat=1)",
            "state front="},
           {},
           "w80 idle shake matriks rotasi", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.idle, 0x8C, 2.0f);
               g_pre.rollFactor.v = {0.5f};
               g_pre.matrixPick = 1;
               run(side, 0.0f, 0.0f, 0.5f);
           });
    script(c,
           {"CHandShaker::Process(SHAKER,0.0000,roll=2.0000,mat=2)"},
           {},
           "w80 idle degree nol matriks skala", [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.idle, 0x8C, 0.0f);
               g_pre.rollFactor.v = {2.0f};
               g_pre.matrixPick = 2;
               run(side, 0.5f, 0.25f, 5.0f);
           });
    script(c, {"state front="}, {},
           "w80 idle rotZ pi", [&](int side) {
               g_pre.rollFactor.v = {0.0f};
               run(side, 0.0f, 3.1415927f, 0.0f);
           });
}

DT_TEST(wave80, w80_chainsaw,
        "_ZN20CAEWeaponAudioEntity19ReportChainsawEventEP9CPhysicali") {
    using namespace wave80;
    Sides s;
    Fns f;
    if (!setup(c, s, f, kM_chain)) return;
    auto run = [&](int side, int32_t event) {
        Fixture& F = g_fix[side];
        f.chain[side](F.weapon, F.physical, event);
        unsigned char* scratch = F.weapon + 0x10;
        out("state chainsaw=" +
            num(rd<int8_t>(F.weapon, 0x94)) +
            ",time=" + unum(rd<uint32_t>(F.weapon, 0xA8)) +
            ",scratchSlot=" + num(rd<int16_t>(scratch, 0x00)) +
            ",scratchSound=" + num(rd<int16_t>(scratch, 0x02)) +
            ",scratchEvent=" + num(rd<int32_t>(scratch, 0x18)) +
            ",scratchEnv=" + unum(rd<uint16_t>(scratch, 0x62)));
    };
    script(c,
           {"CAEAudioHardware::IsSoundBankLoaded(HW,36,40)->0",
            "AreSoundsPlayingInBankSlot(MGR,40)->1",
            "CancelSoundsInBankSlot(MGR,40,0)",
            "CAEAudioHardware::LoadSoundBank(HW,36,40)",
            "state chainsaw=0,time=111"},
           {"FindPlayerPed", "RequestNewSound"},
           "w80 chainsaw bank belum load cancel",
           [&](int side) {
               g_pre.bankLoaded.set({0});
               g_pre.playingSlot.set({1});
               run(side, 154);
           });
    script(c,
           {"AreSoundsPlayingInBankSlot(MGR,40)->0",
            "LoadSoundBank(HW,36,40)"},
           {"CancelSoundsInBankSlot"},
           "w80 chainsaw bank belum load tanpa cancel",
           [&](int side) {
               g_pre.bankLoaded.set({0});
               g_pre.playingSlot.set({0});
               run(side, 153);
           });
    script(c,
           {"FindPlayerPed(-1)->ENTITIES",
            "CPed::GetHoldingTask(ENTITIES)->OTHER",
            "state chainsaw=1,time=111"},
           {"RequestNewSound"},
           "w80 chainsaw holding task", [&](int side) {
               wr<int8_t>(g_fix[side].weapon, 0x94, 1);
               g_pre.bankLoaded.set({1});
               g_pre.playerPick.set({1, 1});
               g_pre.holdingPick.set({1});
               run(side, 155);
           });
    script(c, {"state chainsaw=2,time=424242"},
           {"GetHoldingTask", "RequestNewSound"},
           "w80 chainsaw event155 player null state1",
           [&](int side) {
               wr<int8_t>(g_fix[side].weapon, 0x94, 1);
               g_pre.bankLoaded.set({1});
               g_pre.playerPick.set({0});
               run(side, 155);
           });
    script(c, {"state chainsaw=0,time=111",
               "state chainsaw=3,time=111"},
           {"RequestNewSound"},
           "w80 chainsaw event155 state salah", [&](int side) {
               g_pre.bankLoaded.set({1, 1});
               g_pre.playerPick.set({1, 1, 1, 1});
               g_pre.holdingPick.set({0, 0});
               wr<int8_t>(g_fix[side].weapon, 0x94, 0);
               run(side, 155);
               wr<int8_t>(g_fix[side].weapon, 0x94, 3);
               run(side, 155);
           });
    script(c,
           {"CAESound::Initialise(WEAPON+0x10,40,0,WEAPON,"
            "(1.0000,2.0000,3.0000),30.0000,1.2500,1.0000,"
            "0.0000,0,132,0.0000,0)",
            "RegisterWithPhysicalEntity(WEAPON+0x10,PHYSICAL)",
            "RequestNewSound(MGR,WEAPON+0x10,slot=40,sound=0,"
            "audioEvent=10,env=132)",
            "state chainsaw=1,time=424242"},
           {},
           "w80 chainsaw event154 request penuh",
           [&](int side) {
               wr<int8_t>(g_fix[side].weapon, 0x94, 3);
               g_pre.bankLoaded.set({1});
               g_pre.playerPick.set({1, 1});
               g_pre.holdingPick.set({0});
               g_pre.eventPlaying.set({0});
               run(side, 154);
           });
    script(c, {"state chainsaw=1,time=424242"},
           {"RequestNewSound", "CAESound::Initialise"},
           "w80 chainsaw event154 suara sudah main",
           [&](int side) {
               wr<int8_t>(g_fix[side].weapon, 0x94, 0);
               g_pre.bankLoaded.set({1});
               g_pre.playerPick.set({1, 1});
               g_pre.holdingPick.set({0});
               g_pre.eventPlaying.set({1});
               run(side, 154);
           });
    script(c, {"state chainsaw=4,time=111",
               "state chainsaw=2,time=111"},
           {"AreSoundsOfThisEventPlaying", "RequestNewSound"},
           "w80 chainsaw event154 state salah", [&](int side) {
               g_pre.bankLoaded.set({1, 1});
               g_pre.playerPick.set({1, 1, 1, 1});
               g_pre.holdingPick.set({0, 0});
               wr<int8_t>(g_fix[side].weapon, 0x94, 4);
               run(side, 154);
               wr<int8_t>(g_fix[side].weapon, 0x94, 2);
               run(side, 154);
           });
    script(c,
           {"CAESound::Initialise(WEAPON+0x10,40,1,WEAPON,"
            "(4.0000,5.0000,6.0000),-20.0000,0.6600,1.0000,"
            "0.0000,0,132,0.0000,0)",
            "audioEvent=9", "state chainsaw=0,time=424242"},
           {},
           "w80 chainsaw event153 state4 posisi matriks",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int8_t>(F.weapon, 0x94, 4);
               wr<void*>(F.physical, 0x18, F.physMat);
               g_pre.bankLoaded.set({1});
               g_pre.playerPick.set({1, 1});
               g_pre.holdingPick.set({0});
               g_pre.eventPlaying.set({0});
               run(side, 153);
           });
    script(c, {"state chainsaw=1,time=111"},
           {"AreSoundsOfThisEventPlaying", "RequestNewSound"},
           "w80 chainsaw event153 state1 ditolak",
           [&](int side) {
               wr<int8_t>(g_fix[side].weapon, 0x94, 1);
               g_pre.bankLoaded.set({1});
               g_pre.playerPick.set({1, 1});
               g_pre.holdingPick.set({0});
               run(side, 153);
           });
    script(c, {"state chainsaw=0,time=111"},
           {"RequestNewSound", "AreSoundsOfThisEventPlaying"},
           "w80 chainsaw event lain", [&](int side) {
               g_pre.bankLoaded.set({1});
               g_pre.playerPick.set({1, 1});
               g_pre.holdingPick.set({0});
               run(side, 100);
           });
}
