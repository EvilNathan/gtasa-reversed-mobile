// Differential A/B wave 73: upgrade parsial gelombang 43 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 2152 byte: CVehicleRecording::Load,
// CIniFile::LoadIniFile, RwRasterRead,
// CVehicleAnimGroup::ComputeAnimDoorOffsets,
// RpGeometry2dEffectDestructor, CCarGenerator::Process,
// CCarFXRenderer::Shutdown,
// CPointLights::ProcessVerticalLineUsingCache).
// HEAD f784cf2 (wave72), verified 12.636/18.265.
//
// Asal parsial: proposals/platform/06-pathfind-vehrec.md
// (CVehicleRecording statics/stream), coremath/
// g06-ccamera.md LoadIniFile P (jalur file-absen saja bukan
// bukti parser), renderware/core-pipe-driver.md RwRasterRead
// P (pencarian file + raster-create dispatch), pedvehicle/
// 06-bikes-special.md ComputeAnimDoorOffsets parsial (cache
// nol butuh assoc/hierarchy/sequence) + CCarGenerator::
// Process parsial (gate timer/count + fake vehicle-pool,
// spawn delegasi DoInternalProcessing), worldaudio/
// 01-world-streaming.md RpGeometry2dEffectDestructor B
// (count 0 aman saja) + 05-world-markers-fx.md
// ProcessVerticalLineUsingCache (hit bisa, miss butuh
// collision), renderware/pipes-custom.md CCarFXRenderer::
// Shutdown B (subset dirt null saja). Semua alasan itu
// gugur dengan perekam GOT pola wave37-72: 23 sink wajib
// diganti perekam preset/queue lewat slot GOT di kedua DSO
// (kandidat nama mangled ledger + awalan "rev_" untuk sisi
// rev; semua slot yang ditemukan dipatch), tabel fungsi
// RwEngineInstance fabrikasi (+0xB8 setFromImage, +0xC8
// findRasterFormat) dan 15 global data dialihkan lewat
// slot GOT-nya ke storage fabrikasi per sisi (StreamingArray,
// gString, dua multiplier CIniFile, MaxNumberOfPedsInUse,
// MaxNumberOfCarsInUse, RwEngineInstance pointer,
// g2dEffectPluginOffset, GenerateEvenIfPlayerIsCloseCounter,
// CTimer::m_snTimeInMilliseconds, CPools::ms_pVehiclePool
// pointer, ms_aDirtTextures, aCachedMapReads,
// aCachedMapReadResults, NextCachedValue). Setup per case
// hanya mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Klaim tetap hanya
// simbol yang dipanggil literal pada cabang pembentuk
// badannya; SmoothRecording/CheckIfWithinRangeOfAnyPlayers/
// DoInternalProcessing/DestroyPipe yang didelegasikan TIDAK
// diklaim terpisah di file ini. GetGroup yang di-inline
// ComputeAnimDoorOffsets di orig dan dipanggil rev TIDAK
// dipatch/direkam: badan rev-nya deterministik dari field
// object yang sama (m_firstGroup/m_secondGroup/m_flags),
// jadi grup yang teramati di argumen GetAnimAssociation
// adalah bukti kedua sisi. sscanf LoadIniFile juga tidak
// dipatch: libc yang sama di kedua sisi, hasil parse +
// clamp teramati di multiplier fabrikasi. Tidak ada file/
// stream/texture/anim/vehicle/collision hidup: semua yang
// disentuh badan adalah log perekam + storage fabrikasi
// (entry FileNameNumber+0x00/pRecordingData+0x08/
// RecordingDataSize+0x10, frame TimeInRecording+0x00 stride
// 0x20, image width+0x04/height+0x08, raster width+0x18/
// height+0x1C/depth+0x20/ctype+0x2C/cformat+0x2E, animGroup
// first+0x00/second+0x01/flags+0x04/offsets+0x40, assoc
// hierarchy+0x18, hierarchy sequences+0x08, sequence
// bitsFlag+0x04/numKeyFrames+0x06/keyFrames+0x08, effect
// type+0x0C/attr+0x10, roadsign textTab+0x28/rsAtomic+0x30,
// light corona+0x30/shadow+0x38, atomic frame+0x08,
// generator VisibleModel+0x00/flags+0x0D/NextGen+0x14/
// LatestCarID+0x18/GenerateCount+0x1A, pool storage+0x00/
// flags+0x08 stride kendaraan 0xC68, vehicle info+0x5A/
// ExtendedRemovalRange+0x618, colpoint position.z+0x08).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// CMemoryMgr::Malloc mengembalikan buffer fabrikasi,
// RwStreamRead menulis TimeInRecording preset per frame,
// SmoothRecording menjalankan semantik rata-rata tetangga
// reversed-nya pada entry fabrikasi, ReadLine menulis baris
// preset ke gString, engine findRasterFormat menulis
// dimensi/ctype/cformat preset ke raster stack, resample
// mengembalikan image fabrikasi kedua (atau null),
// UncompressAnimation boleh menukar pointer sequence
// hierarchy (membuktikan pointer sequence dimuat sebelum
// panggilan itu), DoInternalProcessing boleh memasang
// LatestCarID preset (simulasi spawn), ProcessVerticalLine
// menulis groundZ preset ke colpoint; perekam lain hanya
// mencatat / mengembalikan queue preset. Perilaku di
// seberang sink (isi file/stream/texture/anim/spawn/
// collision sungguhan) bukan badan fungsi-fungsi ini dan
// tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op/gagal seeding
// tidak lulus diam-diam. Satu cabang RwRasterRead sengaja
// tidak diskrip: format-query gagal membuat orig membaca
// register tak terinisialisasi untuk dimensi raster (rev
// memakai nol, quirk tercatat di RwImRaster.cpp) sehingga
// tidak ada oracle deterministik untuk cabang itu; semua
// cabang deterministiknya (image null, format cocok,
// resample, resample null, raster-create null) diskrip.
//
// Ditolak: seluruh daftar hindari wave39-72 tetap
// (CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, Emu/Impl/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl,
// RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal, CustomBuilding, RwRenderState, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx, TextureDatabase,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope, CCollision, CAEPedSpeech, Interior, CPlayerInfo,
// Fire/Projectile/Coronas, Events/Main/Entity/Renderer/
// World, HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/ModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/CPhysical
// mahal, CopyObjectsCB, gate/skeleton kecil yang sudah
// ditolak wave61-72 di header file-file itu).
// Pembanding termurah dinilai ulang dari ledger: sesudah
// wave72 tidak ada class >=8 sisa di luar daftar hindari,
// jadi cluster lintas slice 8 simbol terkecil yang jujur
// adalah cluster ini 8/2152
// (252+256+256+260+268+284+288+288). Yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CFileLoader/Interior/deflate-init_block/jpeg 252,
// BreakObject/Audio/EventHandler/CdStream/ES2/Interior/
// OAL 256, AEStream/Shopping/CStreaming/OAL/ES2Shader 260,
// CFileLoader/CObject/CPhysical/Interior/jpeg 264,
// CAEPedSpeech/CEntity/CMemoryMgr::InternalRealloc (heap
// statik TU tanpa slot GOT untuk dialihkan)/CPhysical/
// ClumpLoad/p2core 268, PlantMgr/ClumpCollision/OAL/
// ProcObjects/Rs 272, Audio/Events/CGlass 276,
// CEntity/CFileLoader/CGridRef::Init (nested Init +
// CFileLoader)/CStreaming/CWorld/NVEvent/OpenGLLights 280,
// CCarCtrl/CPlayerSkin/CRenderer/CdStream/TextureDatabase
// 284, Audio/Fire/loader-Init_overlay/Events/CStreaming/
// ES2/TextureDatabase/jpeg 288. Berikutnya sesudah cluster
// ini: CLines::ImmediateLine2D 312, CPlaceName::Process
// 312, CWeather::SetWeatherToAppropriateTypeNow 320
// (sesudah yang ditolak 292-308: Audio/Interior/NVEvent/
// OAL/TextureDatabase/CStreaming/WaterLevel/RealTimeShadow/
// jpeg, Audio/Events/CPlayerInfo/CWorld/Main/OAL,
// CEntity/CFileLoader/WaterLevel/Main, CIplStore/
// VehicleModelInfo/Main/ImplShaderCache/callback
// traversal/RwRenderState/OAL, D0/ProcObjects/Emu/Audio).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.665 baris / 1.641 nama unik,
// klaim qualified hanya menutup baris alamatnya; sesudah
// file ini 1.657 baris / 1.633 nama), dipanggil literal
// di body case-nya pada cabang pembentuk badannya:
//   w73_vehrec_load  CVehicleRecording::Load 0x3EC6EC
//   w73_ini_load     CIniFile::LoadIniFile 0x4D70FC
//   w73_raster_read  RwRasterRead 0x27275C
//   w73_door_offsets CVehicleAnimGroup::
//                    ComputeAnimDoorOffsets 0x6B6FB4
//   w73_2d_dtor      RpGeometry2dEffectDestructor 0x6C0CF8
//   w73_cargen_proc  CCarGenerator::Process 0x690100
//   w73_carfx_shut   CCarFXRenderer::Shutdown 0x38B09C
//   w73_point_cache  CPointLights::
//                    ProcessVerticalLineUsingCache 0x6D67A0
//
// Cakupan cabang:
// - Load: Malloc(size) disimpan ke entry, RwStreamRead
//   (stream,data,9999999) tetap, RwStreamClose(stream,null),
//   RecordingDataSize=hasil read, frame bukan-pertama
//   TimeInRecording 0 memotong size di offset itu (loop
//   berhenti sesudah potong), SmoothRecording(index) selalu;
//   smoothing interior rata-rata tetangga sekuensial
//   terbukti lewat perekam semantiknya; size 0 tetap
//   alloc+read+close+smooth.
// - LoadIniFile: SetDir("") selalu, OpenFile("gta3.ini",
//   "r") gagal -> multiplier utuh tanpa clamp, Max* tetap
//   25/12; sukses dua ReadLine(file,gString,200) + sscanf
//   "%f" + clamp [0.5,3.0] per multiplier, baris tak
//   terparse/EOF membiarkan nilai lama lalu tetap di-clamp,
//   CloseFile(file) hanya jalur sukses.
// - RwRasterRead: RwImageRead null -> null tanpa sink lain;
//   format cocok dimensi -> RasterCreate(w,h,depth,
//   ctype|cformat<<8), engine setFromImage(raster,image,0),
//   RwImageDestroy(image), return raster; dimensi beda ->
//   RwImageCreateResample(image,w,h), destroy lama, image
//   hasil (termasuk null) diteruskan tanpa cek; RasterCreate
//   null -> tanpa setFromImage, image tetap di-destroy,
//   return null. Cabang format-gagal tak deterministik
//   (register tak terinisialisasi di orig) tidak diskrip.
// - ComputeAnimDoorOffsets: cache offset tak-nol (termasuk
//   NaN) return apa adanya tanpa sink; cache nol door
//   0..6+default memetakan anim 359/361/363/373/375/378/
//   379, grup dari flag bit exponent anim itu,
//   GetAnimAssociation(grup,anim), sequence dimuat sebelum
//   UncompressAnimation(hierarchy), numKeyFrames 0 ->
//   return nol dan cache tetap kosong (panggilan berikut
//   mengulang sink), frame terakhir stride 32 (flag 0x2)
//   atau 20, vec di frame+0x14 disimpan ke cache + return,
//   panggilan berikut hit cache tanpa sink.
// - RpGeometry2dEffectDestructor: block null / count 0 ->
//   hanya free block bila ada, return geometry, slot plugin
//   tidak di-nol-kan; per effect type 7 roadsign free
//   textTab + null, atomic frame ada -> SetFrame(atomic,
//   null)+FrameDestroy(frame), AtomicDestroy + null (frame
//   null melewati dua sink pertama); type 0 light destroy
//   corona/shadow + null; type lain utuh; count+block
//   dibaca ulang tiap iterasi; argumen offset/size diabaikan.
// - CCarGenerator::Process: gate spawn LatestCarID==-1 &&
//   (counter!=0 || timer>=NextGen) && GenerateCount!=0 &&
//   CheckIfWithinRangeOfAnyPlayers()!=0 -> DoInternal-
//   Processing, tiap short-circuit terbukti absen sink
//   berikutnya; LatestCarID<-1 -> -1; handle flag pool tak
//   cocok -> -1; vehicle info byte >7 -> utuh; hidup ->
//   NextGen+=60000, bWaitUntilFarFromPlayer=1, LatestCarID
//   =-1, ExtendedRemovalRange=0, VisibleModel negatif ->
//   -1 (positif utuh); spawn yang memasang LatestCarID
//   lanjut ke jalur vehicle pada panggilan yang sama.
// - CCarFXRenderer::Shutdown: 16 slot dirt, yang non-null
//   RwTextureDestroy berurutan + di-nol-kan, lalu
//   DestroyPipe selalu (termasuk semua null dan panggilan
//   kedua).
// - ProcessVerticalLineUsingCache: hit cache persis
//   (termasuk bukan NaN) -> *result dari cache, return 1,
//   tanpa sink/advance; miss -> ProcessVerticalLine(pos,
//   pos.z-20,col,entity,1,0,0,0,1,0,null), gagal -> return
//   0, *result+cache+NextCachedValue utuh; sukses -> cache
//   [NextCachedValue]=pos, hasil=colpoint.z, advance
//   (i+1)%32 termasuk wrap 31->0, *result=groundZ, return 1.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-23 sink wajib + 17 global di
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
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave73 {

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
    std::snprintf(buf, sizeof buf, "%.1f", (double)v);
    return buf;
}
std::string fnum2(float v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.2f", (double)v);
    return buf;
}

struct Fixture {
    alignas(16) unsigned char stream[0x40];
    alignas(16) unsigned char recData[512];
    alignas(16) unsigned char streaming[4 * 0x18];
    char gstring[0x160];
    float pedMult = 0.0f;
    float carMult = 0.0f;
    int32_t maxPeds = 0;
    int32_t maxCars = 0;
    alignas(16) unsigned char image[0x28];
    alignas(16) unsigned char image2[0x28];
    alignas(16) unsigned char raster[0x48];
    alignas(16) unsigned char engine[0x600];
    void* enginePtr = nullptr;
    alignas(16) unsigned char animGroup[0x40 + 7 * 12];
    alignas(16) unsigned char assoc[0x30];
    alignas(16) unsigned char hierarchy[0x20];
    alignas(16) unsigned char sequence[0x20];
    alignas(16) unsigned char sequence2[0x20];
    alignas(16) unsigned char keyframes[256];
    alignas(16) unsigned char geometry[0x80];
    alignas(16) unsigned char block[4 + 4 * 0x40];
    alignas(16) unsigned char textTab[16];
    alignas(16) unsigned char atomic[0x20];
    alignas(16) unsigned char frame[0x20];
    alignas(16) unsigned char texA[8];
    alignas(16) unsigned char texB[8];
    alignas(16) unsigned char texC[8];
    int32_t pluginOffset = 0;
    alignas(16) unsigned char gen[0x20];
    alignas(16) unsigned char pool[0x20];
    alignas(16) unsigned char poolStorage[2 * 0xC68];
    uint8_t poolFlags[16];
    void* poolPtr = nullptr;
    uint32_t timer = 0;
    uint8_t genCounter = 0;
    void* dirt[16];
    alignas(16) unsigned char cacheReads[32 * 12];
    float cacheResults[32];
    int32_t nextCached = 0;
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
        {F.stream, sizeof F.stream, "STREAM"},
        {F.recData, sizeof F.recData, "RECDATA"},
        {F.streaming, sizeof F.streaming, "STREAMING"},
        {reinterpret_cast<const unsigned char*>(F.gstring),
         sizeof F.gstring, "GSTRING"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.image2, sizeof F.image2, "IMAGE2"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {F.animGroup, sizeof F.animGroup, "ANIMGROUP"},
        {F.assoc, sizeof F.assoc, "ASSOC"},
        {F.hierarchy, sizeof F.hierarchy, "HIERARCHY"},
        {F.sequence, sizeof F.sequence, "SEQUENCE"},
        {F.sequence2, sizeof F.sequence2, "SEQUENCE2"},
        {F.keyframes, sizeof F.keyframes, "KEYFRAMES"},
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.block, sizeof F.block, "BLOCK"},
        {F.textTab, sizeof F.textTab, "TEXTTAB"},
        {F.atomic, sizeof F.atomic, "ATOMIC"},
        {F.frame, sizeof F.frame, "FRAME"},
        {F.texA, sizeof F.texA, "TEXA"},
        {F.texB, sizeof F.texB, "TEXB"},
        {F.texC, sizeof F.texC, "TEXC"},
        {F.gen, sizeof F.gen, "GEN"},
        {F.pool, sizeof F.pool, "POOL"},
        {F.poolStorage, sizeof F.poolStorage, "POOLSTORAGE"},
        {F.poolFlags, sizeof F.poolFlags, "POOLFLAGS"},
        {reinterpret_cast<const unsigned char*>(F.dirt),
         sizeof F.dirt, "DIRT"},
        {F.cacheReads, sizeof F.cacheReads, "CACHEREADS"},
        {reinterpret_cast<const unsigned char*>(F.cacheResults),
         sizeof F.cacheResults, "CACHERESULTS"},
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
    Queue readRet;
    std::vector<uint32_t> frameTimes;
    Queue openHandle;
    std::vector<std::string> lines;
    size_t lineIdx = 0;
    Queue imagePick;    // 0=null, 1=IMAGE
    Queue formatResult; // 0/1
    Queue formatDims;   // w,h,depth,ctype,cformat per call
    Queue resamplePick; // 0=null, 1=IMAGE2
    Queue rasterPick;   // 0=null, 1=RASTER
    Queue swapSequence; // 0/1
    Queue checkResult;
    Queue doLatest;     // -999=keep, else LatestCarID preset
    Queue vertResult;
    Queue vertGround;   // groundZ * 10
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
void* rec_MemMalloc(unsigned long long size) {
    void* ret = g_fix[g_side].recData;
    out("CMemoryMgr::Malloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
uint32_t rec_StreamRead(void* stream, void* buf, uint32_t len) {
    std::string mark;
    long long ret = qnext(g_pre.readRet, 0, mark);
    if (buf) {
        for (size_t i = 0; i < g_pre.frameTimes.size(); ++i)
            wr<uint32_t>(buf, i * 0x20, g_pre.frameTimes[i]);
    }
    out("RwStreamRead(" + tagPtr(stream) + "," + tagPtr(buf) +
        "," + unum(len) + ")->" + num(ret) + mark);
    return (uint32_t)ret;
}
int32_t rec_StreamClose(void* stream, void* data) {
    out("RwStreamClose(" + tagPtr(stream) + "," + tagPtr(data) +
        ")->1");
    return 1;
}
void rec_Smooth(int32_t index) {
    Fixture& F = g_fix[g_side];
    unsigned char* entry = F.streaming + index * 0x18;
    unsigned char* data = rd<unsigned char*>(entry, 0x08);
    int32_t size = rd<int32_t>(entry, 0x10);
    if (data) {
        for (int32_t off = 0x20;
             (uint32_t)off < (uint32_t)(size - 0x20); off += 0x20) {
            uint32_t sum = rd<uint32_t>(data, off - 0x20) +
                           rd<uint32_t>(data, off + 0x20);
            wr<uint32_t>(data, off,
                         (uint32_t)((float)sum * 0.5f));
        }
    }
    out("CVehicleRecording::SmoothRecording(" + num(index) + ")");
}
void rec_SetDir(const char* dir) {
    out(std::string("CFileMgr::SetDir(\"") + (dir ? dir : "null") +
        "\")");
}
unsigned long long rec_OpenFile(const char* name,
                                const char* mode) {
    std::string mark;
    long long ret = qnext(g_pre.openHandle, 0, mark);
    out(std::string("CFileMgr::OpenFile(\"") +
        (name ? name : "null") + "\",\"" + (mode ? mode : "null") +
        "\")->" + num(ret) + mark);
    return (unsigned long long)ret;
}
int32_t rec_ReadLine(unsigned long long file, char* buf,
                     int32_t size) {
    std::string line;
    int32_t ret = 0;
    if (g_pre.lineIdx < g_pre.lines.size()) {
        line = g_pre.lines[g_pre.lineIdx++];
        ret = 1;
    }
    if (buf && size > 0) {
        std::strncpy(buf, line.c_str(), (size_t)size - 1);
        buf[size - 1] = '\0';
    }
    out("CFileMgr::ReadLine(" + unum(file) + "," + tagPtr(buf) +
        "," + num(size) + ")->" + num(ret) + " \"" + line + "\"");
    return ret;
}
int32_t rec_CloseFile(unsigned long long file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")->0");
    return 0;
}
void* rec_ImageRead(const char* name) {
    std::string mark;
    long long pick = qnext(g_pre.imagePick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].image : nullptr;
    out(std::string("RwImageRead(\"") + (name ? name : "null") +
        "\")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_FindFormat(void* raster, void* image, int32_t type) {
    std::string mark;
    long long result = qnext(g_pre.formatResult, 1, mark);
    long long w = 0, h = 0, depth = 0, ctype = 0, cformat = 0;
    if (result) {
        std::string m2;
        w = qnext(g_pre.formatDims, 0, m2);
        h = qnext(g_pre.formatDims, 0, m2);
        depth = qnext(g_pre.formatDims, 0, m2);
        ctype = qnext(g_pre.formatDims, 0, m2);
        cformat = qnext(g_pre.formatDims, 0, m2);
        mark += m2;
        wr<int32_t>(raster, 0x18, (int32_t)w);
        wr<int32_t>(raster, 0x1C, (int32_t)h);
        wr<int32_t>(raster, 0x20, (int32_t)depth);
        static_cast<unsigned char*>(raster)[0x2C] = (uint8_t)ctype;
        static_cast<unsigned char*>(raster)[0x2E] =
            (uint8_t)cformat;
    }
    out("engineFindRasterFormat(" + tagPtr(raster) + "," +
        tagPtr(image) + "," + num(type) + ")->" + num(result) +
        " " + num(w) + "x" + num(h) + "x" + num(depth) +
        " flags=" + num(ctype | (cformat << 8)) + mark);
    // Raster stack tidak punya tag fabrikasi; normalkan.
    g_out.back().replace(g_out.back().find("BADPTR"), 6, "STACK");
    return (int32_t)result;
}
void* rec_Resample(void* image, int32_t w, int32_t h) {
    std::string mark;
    long long pick = qnext(g_pre.resamplePick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].image2 : nullptr;
    out("RwImageCreateResample(" + tagPtr(image) + "," + num(w) +
        "," + num(h) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_RasterCreate(int32_t w, int32_t h, int32_t depth,
                       int32_t flags) {
    std::string mark;
    long long pick = qnext(g_pre.rasterPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].raster : nullptr;
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + "," + num(flags) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
int32_t rec_SetFromImage(void* raster, void* image, int32_t arg) {
    out("engineSetFromImage(" + tagPtr(raster) + "," +
        tagPtr(image) + "," + num(arg) + ")->1");
    return 1;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")->1");
    return 1;
}
void* rec_GetAssoc(int32_t group, int32_t anim) {
    void* ret = g_fix[g_side].assoc;
    out("CAnimManager::GetAnimAssociation(" + num(group) + "," +
        num(anim) + ")->" + tagPtr(ret));
    return ret;
}
void rec_Uncompress(void* hierarchy) {
    std::string mark;
    long long swap = qnext(g_pre.swapSequence, 0, mark);
    if (swap && hierarchy)
        wr<void*>(hierarchy, 0x08, g_fix[g_side].sequence2);
    out("CAnimManager::UncompressAnimation(" +
        tagPtr(hierarchy) + ")" + mark);
}
void rec_MemFree(void* p) {
    out("CMemoryMgr::Free(" + tagPtr(p) + ")");
}
void* rec_AtomicSetFrame(void* atomic, void* frame) {
    out("RpAtomicSetFrame(" + tagPtr(atomic) + "," +
        tagPtr(frame) + ")->" + tagPtr(atomic));
    return atomic;
}
int32_t rec_FrameDestroy(void* frame) {
    out("RwFrameDestroy(" + tagPtr(frame) + ")->1");
    return 1;
}
int32_t rec_AtomicDestroy(void* atomic) {
    out("RpAtomicDestroy(" + tagPtr(atomic) + ")->1");
    return 1;
}
int32_t rec_TextureDestroy(void* tex) {
    out("RwTextureDestroy(" + tagPtr(tex) + ")->1");
    return 1;
}
uint8_t rec_CheckRange(void* gen) {
    std::string mark;
    long long ret = qnext(g_pre.checkResult, 0, mark);
    out("CCarGenerator::CheckIfWithinRangeOfAnyPlayers(" +
        tagPtr(gen) + ")->" + num(ret) + mark);
    return (uint8_t)ret;
}
void rec_DoInternal(void* gen) {
    std::string mark;
    long long latest = qnext(g_pre.doLatest, -999, mark);
    if (latest != -999)
        wr<int16_t>(gen, 0x18, (int16_t)latest);
    out("CCarGenerator::DoInternalProcessing(" + tagPtr(gen) +
        ")" + mark);
}
void rec_DestroyPipe() {
    out("CCustomCarEnvMapPipeline::DestroyPipe()");
}
int32_t rec_VerticalLine(const float* pos, float distZ, void* col,
                         void** entity, int32_t b0, int32_t b1,
                         int32_t b2, int32_t b3, int32_t b4,
                         int32_t b5, void* stored) {
    std::string mark, mark2;
    long long result = qnext(g_pre.vertResult, 0, mark);
    long long ground10 = qnext(g_pre.vertGround, 0, mark2);
    if (col) wr<float>(col, 0x08, (float)ground10 * 0.1f);
    if (entity) *entity = g_fix[g_side].other;
    out("CWorld::ProcessVerticalLine(pos=" + fnum(pos[0]) + "," +
        fnum(pos[1]) + "," + fnum(pos[2]) + ",dist=" +
        fnum(distZ) + ",flags=" + num(b0 & 1) + num(b1 & 1) +
        num(b2 & 1) + num(b3 & 1) + num(b4 & 1) + num(b5 & 1) +
        ",stored=" + tagPtr(stored) + ")->" + num(result) +
        " ground=" + fnum((float)ground10 * 0.1f) + mark + mark2);
    return (int32_t)result;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (int i = 0; i < 16; ++i) F.dirt[i] = nullptr;
    F.enginePtr = F.engine;
    wr<void*>(F.engine, 0xB8,
             reinterpret_cast<void*>(&rec_SetFromImage));
    wr<void*>(F.engine, 0xC8,
             reinterpret_cast<void*>(&rec_FindFormat));
    wr<void*>(F.assoc, 0x18, F.hierarchy);
    wr<void*>(F.hierarchy, 0x08, F.sequence);
    wr<void*>(F.sequence, 0x08, F.keyframes);
    wr<void*>(F.sequence2, 0x08, F.keyframes);
    F.pluginOffset = 0x40;
    wr<void*>(F.geometry, 0x40, F.block);
    wr<uint32_t>(F.block, 0, 0);
    F.poolPtr = F.pool;
    wr<void*>(F.pool, 0x00, F.poolStorage);
    wr<void*>(F.pool, 0x08, F.poolFlags);
    std::memset(F.poolFlags, 0, sizeof F.poolFlags);
}
std::string vehrecState(int side, int index, int frames) {
    Fixture& F = g_fix[side];
    unsigned char* entry = F.streaming + index * 0x18;
    std::string s = "entry(data=" +
        tagPtr(rd<void*>(entry, 0x08)) +
        ",size=" + num(rd<int32_t>(entry, 0x10)) + ",times=[";
    for (int i = 0; i < frames; ++i) {
        if (i) s += ";";
        s += num(rd<uint32_t>(F.recData, i * 0x20));
    }
    return s + "])";
}
std::string iniState(int side) {
    Fixture& F = g_fix[side];
    return "ini(ped=" + fnum2(F.pedMult) +
           ",car=" + fnum2(F.carMult) +
           ",maxPeds=" + num(F.maxPeds) +
           ",maxCars=" + num(F.maxCars) + ",gstring=\"" +
           std::string(F.gstring) + "\")";
}
std::string doorState(int side, int door) {
    Fixture& F = g_fix[side];
    unsigned char* off = F.animGroup + 0x40 + door * 12;
    return "cache=(" + fnum(rd<float>(off, 0)) + "," +
           fnum(rd<float>(off, 4)) + "," + fnum(rd<float>(off, 8)) +
           ")";
}
std::string genState(int side) {
    Fixture& F = g_fix[side];
    return "gen(visible=" + num(rd<int16_t>(F.gen, 0x00)) +
           ",flags=" + num(F.gen[0x0D]) +
           ",nextGen=" + num(rd<uint32_t>(F.gen, 0x14)) +
           ",latest=" + num(rd<int16_t>(F.gen, 0x18)) +
           ",count=" + num(rd<uint16_t>(F.gen, 0x1A)) + ")";
}
std::string dirtState(int side) {
    Fixture& F = g_fix[side];
    std::string s = "dirt=[";
    for (int i = 0; i < 16; ++i) {
        if (i) s += ";";
        s += tagPtr(F.dirt[i]);
    }
    return s + "]";
}
std::string cacheState(int side, int idx) {
    Fixture& F = g_fix[side];
    unsigned char* pos = F.cacheReads + idx * 12;
    return "cache(idx=" + num(idx) + ",pos=" +
           fnum(rd<float>(pos, 0)) + "," + fnum(rd<float>(pos, 4)) +
           "," + fnum(rd<float>(pos, 8)) +
           ",result=" + fnum(F.cacheResults[idx]) +
           ",next=" + num(F.nextCached) + ")";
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

constexpr uint32_t kM_vehrec = 1u << 0;
constexpr uint32_t kM_ini = 1u << 1;
constexpr uint32_t kM_raster = 1u << 2;
constexpr uint32_t kM_door = 1u << 3;
constexpr uint32_t kM_2d = 1u << 4;
constexpr uint32_t kM_cargen = 1u << 5;
constexpr uint32_t kM_carfx = 1u << 6;
constexpr uint32_t kM_point = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN10CMemoryMgr6MallocEm",
     reinterpret_cast<void*>(&rec_MemMalloc), kM_vehrec},
    {"_Z12RwStreamReadP8RwStreamPvj",
     reinterpret_cast<void*>(&rec_StreamRead), kM_vehrec},
    {"_Z13RwStreamCloseP8RwStreamPv",
     reinterpret_cast<void*>(&rec_StreamClose), kM_vehrec},
    {"_ZN17CVehicleRecording15SmoothRecordingEi",
     reinterpret_cast<void*>(&rec_Smooth), kM_vehrec},
    {"_ZN8CFileMgr6SetDirEPKc",
     reinterpret_cast<void*>(&rec_SetDir), kM_ini},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_ini},
    {"_ZN8CFileMgr8ReadLineEyPci",
     reinterpret_cast<void*>(&rec_ReadLine), kM_ini},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_CloseFile), kM_ini},
    {"_Z11RwImageReadPKc",
     reinterpret_cast<void*>(&rec_ImageRead), kM_raster},
    {"_Z21RwImageCreateResamplePK7RwImageii",
     reinterpret_cast<void*>(&rec_Resample), kM_raster},
    {"_Z14RwRasterCreateiiii",
     reinterpret_cast<void*>(&rec_RasterCreate), kM_raster},
    {"_Z14RwImageDestroyP7RwImage",
     reinterpret_cast<void*>(&rec_ImageDestroy), kM_raster},
    {"_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId"
     "11AnimationId",
     reinterpret_cast<void*>(&rec_GetAssoc), kM_door},
    {"_ZN12CAnimManager19UncompressAnimationEP19CAnimBlend"
     "Hierarchy",
     reinterpret_cast<void*>(&rec_Uncompress), kM_door},
    {"_ZN10CMemoryMgr4FreeEPv",
     reinterpret_cast<void*>(&rec_MemFree), kM_2d},
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame",
     reinterpret_cast<void*>(&rec_AtomicSetFrame), kM_2d},
    {"_Z14RwFrameDestroyP7RwFrame",
     reinterpret_cast<void*>(&rec_FrameDestroy), kM_2d},
    {"_Z15RpAtomicDestroyP8RpAtomic",
     reinterpret_cast<void*>(&rec_AtomicDestroy), kM_2d},
    {"_Z16RwTextureDestroyP9RwTexture",
     reinterpret_cast<void*>(&rec_TextureDestroy),
     kM_2d | kM_carfx},
    {"_ZN13CCarGenerator30CheckIfWithinRangeOfAnyPlayersEv",
     reinterpret_cast<void*>(&rec_CheckRange), kM_cargen},
    {"_ZN13CCarGenerator20DoInternalProcessingEv",
     reinterpret_cast<void*>(&rec_DoInternal), kM_cargen},
    {"_ZN24CCustomCarEnvMapPipeline11DestroyPipeEv",
     reinterpret_cast<void*>(&rec_DestroyPipe), kM_carfx},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
     "RP7CEntitybbbbbbP15CStoredCollPoly",
     reinterpret_cast<void*>(&rec_VerticalLine), kM_point},
};

struct Vec { float x, y, z; };
using VehrecFn = void (*)(void*, int32_t, int32_t);
using IniFn = void (*)();
using RasterFn = void* (*)(const char*);
using DoorFn = Vec (*)(void*, int32_t);
using Dtor2dFn = void* (*)(void*, int32_t, int32_t);
using CargenFn = void (*)(void*);
using CarfxFn = void (*)();
using PointFn = int32_t (*)(float, float, float, float*);
struct Fns {
    VehrecFn vehrec[2];
    IniFn ini[2];
    RasterFn raster[2];
    DoorFn door[2];
    Dtor2dFn dtor2d[2];
    CargenFn cargen[2];
    CarfxFn carfx[2];
    PointFn point[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN17CVehicleRecording4LoadEP8RwStreamii",
                f.vehrec[0], f.vehrec[1]) ||
        !c.pair("_ZN8CIniFile11LoadIniFileEv", f.ini[0], f.ini[1]) ||
        !c.pair("_Z12RwRasterReadPKc", f.raster[0], f.raster[1]) ||
        !c.pair("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi",
                f.door[0], f.door[1]) ||
        !c.pair("_ZL28RpGeometry2dEffectDestructorPvii",
                f.dtor2d[0], f.dtor2d[1]) ||
        !c.pair("_ZN13CCarGenerator7ProcessEv", f.cargen[0],
                f.cargen[1]) ||
        !c.pair("_ZN14CCarFXRenderer8ShutdownEv", f.carfx[0],
                f.carfx[1]) ||
        !c.pair("_ZN12CPointLights29ProcessVerticalLineUsing"
                "CacheE7CVectorPf",
                f.point[0], f.point[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.vehrec[side]);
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
                    (std::string("w73 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        const Global globals[] = {
            {"_ZN17CVehicleRecording14StreamingArrayE",
             (void*)g_fix[side].streaming, kM_vehrec},
            {"gString", (void*)g_fix[side].gstring, kM_ini},
            {"_ZN8CIniFile19PedNumberMultiplierE",
             (void*)&g_fix[side].pedMult, kM_ini},
            {"_ZN8CIniFile19CarNumberMultiplierE",
             (void*)&g_fix[side].carMult, kM_ini},
            {"_ZN11CPopulation22MaxNumberOfPedsInUseE",
             (void*)&g_fix[side].maxPeds, kM_ini},
            {"_ZN8CCarCtrl19MaxNumberOfCarsInUseE",
             (void*)&g_fix[side].maxCars, kM_ini},
            {"RwEngineInstance", (void*)&g_fix[side].enginePtr,
             kM_raster},
            {"g2dEffectPluginOffset",
             (void*)&g_fix[side].pluginOffset, kM_2d},
            {"_ZN17CTheCarGenerators34GenerateEvenIfPlayerIs"
             "CloseCounterE",
             (void*)&g_fix[side].genCounter, kM_cargen},
            {"_ZN6CTimer22m_snTimeInMillisecondsE",
             (void*)&g_fix[side].timer, kM_cargen},
            {"_ZN6CPools15ms_pVehiclePoolE",
             (void*)&g_fix[side].poolPtr, kM_cargen},
            {"_ZN14CCarFXRenderer16ms_aDirtTexturesE",
             (void*)g_fix[side].dirt, kM_carfx},
            {"_ZN12CPointLights15aCachedMapReadsE",
             (void*)g_fix[side].cacheReads, kM_point},
            {"_ZN12CPointLights23aCachedMapReadResultsE",
             (void*)g_fix[side].cacheResults, kM_point},
            {"_ZN12CPointLights15NextCachedValueE",
             (void*)&g_fix[side].nextCached, kM_point},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w73 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w73 GOT patch sink+global sisa-kecil");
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

} // namespace wave73

// ------------------------------------------------------------- cases
DT_TEST(wave73, w73_vehrec_load,
        "_ZN17CVehicleRecording4LoadEP8RwStreamii") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_vehrec)) return;
    script(c,
           {"CMemoryMgr::Malloc(128)->RECDATA",
            "RwStreamRead(STREAM,RECDATA,9999999)->96",
            "RwStreamClose(STREAM,null)->1",
            "CVehicleRecording::SmoothRecording(2)",
            "entry(data=RECDATA,size=64,times=[100;200;0;400])"},
           {"BADPTR", ":EMPTY"},
           "w73 vehrec frame nol memotong size",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readRet.set({96});
               g_pre.frameTimes = {100, 200, 0, 400};
               f.vehrec[side](F.stream, 2, 128);
               out(vehrecState(side, 2, 4));
           });
    script(c,
           {"CMemoryMgr::Malloc(64)->RECDATA",
            "RwStreamRead(STREAM,RECDATA,9999999)->128",
            "entry(data=RECDATA,size=128,times=[0;150;325;500])"},
           {"BADPTR", ":EMPTY"},
           "w73 vehrec smoothing interior sekuensial",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readRet.set({128});
               g_pre.frameTimes = {0, 100, 300, 500};
               f.vehrec[side](F.stream, 1, 64);
               out(vehrecState(side, 1, 4));
           });
    script(c,
           {"CMemoryMgr::Malloc(0)->RECDATA",
            "RwStreamRead(STREAM,RECDATA,9999999)->32",
            "CVehicleRecording::SmoothRecording(3)",
            "entry(data=RECDATA,size=32,times=[0])"},
           {"BADPTR", ":EMPTY"},
           "w73 vehrec size nol tetap alloc read smooth",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readRet.set({32});
               g_pre.frameTimes = {0};
               f.vehrec[side](F.stream, 3, 0);
               out(vehrecState(side, 3, 1));
           });
}

DT_TEST(wave73, w73_ini_load, "_ZN8CIniFile11LoadIniFileEv") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_ini)) return;
    auto seedIni = [](int side, float ped, float car) {
        Fixture& F = g_fix[side];
        F.pedMult = ped;
        F.carMult = car;
        F.maxPeds = 77;
        F.maxCars = 88;
        std::strcpy(F.gstring, "sisa");
    };
    script(c,
           {"CFileMgr::SetDir(\"\")",
            "CFileMgr::OpenFile(\"gta3.ini\",\"r\")->0",
            "ini(ped=9.00,car=9.00,maxPeds=25,maxCars=12,"
            "gstring=\"sisa\")"},
           {"ReadLine", "CloseFile", "BADPTR", ":EMPTY"},
           "w73 ini file gagal multiplier utuh max tetap",
           [&](int side) {
               seedIni(side, 9.0f, 9.0f);
               g_pre.openHandle.set({0});
               f.ini[side]();
               out(iniState(side));
           });
    script(c,
           {"CFileMgr::OpenFile(\"gta3.ini\",\"r\")->4242",
            "CFileMgr::ReadLine(4242,GSTRING,200)->1 \"2.5\"",
            "CFileMgr::ReadLine(4242,GSTRING,200)->1 \"0.25 x\"",
            "CFileMgr::CloseFile(4242)->0",
            "ini(ped=2.50,car=0.50,maxPeds=25,maxCars=12,"
            "gstring=\"0.25 x\")"},
           {"BADPTR", ":EMPTY"},
           "w73 ini parse dua baris clamp bawah",
           [&](int side) {
               seedIni(side, 1.0f, 1.0f);
               g_pre.openHandle.set({4242});
               g_pre.lines = {"2.5", "0.25 x"};
               f.ini[side]();
               out(iniState(side));
           });
    script(c,
           {"ini(ped=1.75,car=3.00,maxPeds=25,maxCars=12,"
            "gstring=\"99\")"},
           {"BADPTR", ":EMPTY"},
           "w73 ini baris junk nilai lama clamp atas",
           [&](int side) {
               seedIni(side, 1.75f, 1.0f);
               g_pre.openHandle.set({7});
               g_pre.lines = {"junk", "99"};
               f.ini[side]();
               out(iniState(side));
           });
    script(c,
           {"CFileMgr::ReadLine(7,GSTRING,200)->0 \"\"",
            "ini(ped=3.00,car=0.75,maxPeds=25,maxCars=12,"
            "gstring=\"\")"},
           {"BADPTR", ":EMPTY"},
           "w73 ini satu baris eof baris kedua",
           [&](int side) {
               seedIni(side, 1.0f, 0.75f);
               g_pre.openHandle.set({7});
               g_pre.lines = {"4"};
               f.ini[side]();
               out(iniState(side));
           });
}

DT_TEST(wave73, w73_raster_read, "_Z12RwRasterReadPKc") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_raster)) return;
    auto seedImage = [](int side, int32_t w, int32_t h) {
        Fixture& F = g_fix[side];
        wr<int32_t>(F.image, 0x04, w);
        wr<int32_t>(F.image, 0x08, h);
    };
    script(c, {"RwImageRead(\"nope\")->null", "ret=null"},
           {"RwRasterCreate", "engineFindRasterFormat", "BADPTR",
            ":EMPTY"},
           "w73 rasterread image null tanpa sink lain",
           [&](int side) {
               g_pre.imagePick.set({0});
               out("ret=" + tagPtr(f.raster[side]("nope")));
           });
    script(c,
           {"RwImageRead(\"tex\")->IMAGE",
            "engineFindRasterFormat(STACK,IMAGE,0)->1 64x32x32 "
            "flags=517",
            "RwRasterCreate(64,32,32,517)->RASTER",
            "engineSetFromImage(RASTER,IMAGE,0)->1",
            "RwImageDestroy(IMAGE)->1", "ret=RASTER"},
           {"Resample", "BADPTR", ":EMPTY"},
           "w73 rasterread format cocok tanpa resample",
           [&](int side) {
               seedImage(side, 64, 32);
               g_pre.imagePick.set({1});
               g_pre.formatResult.set({1});
               g_pre.formatDims.set({64, 32, 32, 5, 2});
               g_pre.rasterPick.set({1});
               out("ret=" + tagPtr(f.raster[side]("tex")));
           });
    script(c,
           {"RwImageCreateResample(IMAGE,128,64)->IMAGE2",
            "RwImageDestroy(IMAGE)->1",
            "RwRasterCreate(128,64,16,258)->RASTER",
            "engineSetFromImage(RASTER,IMAGE2,0)->1",
            "RwImageDestroy(IMAGE2)->1", "ret=RASTER"},
           {"BADPTR", ":EMPTY"},
           "w73 rasterread dimensi beda resample",
           [&](int side) {
               seedImage(side, 64, 32);
               g_pre.imagePick.set({1});
               g_pre.formatResult.set({1});
               g_pre.formatDims.set({128, 64, 16, 2, 1});
               g_pre.resamplePick.set({1});
               g_pre.rasterPick.set({1});
               out("ret=" + tagPtr(f.raster[side]("tex")));
           });
    script(c,
           {"RwImageCreateResample(IMAGE,128,64)->null",
            "engineSetFromImage(RASTER,null,0)->1",
            "RwImageDestroy(null)->1", "ret=RASTER"},
           {"BADPTR", ":EMPTY"},
           "w73 rasterread resample null diteruskan",
           [&](int side) {
               seedImage(side, 64, 32);
               g_pre.imagePick.set({1});
               g_pre.formatResult.set({1});
               g_pre.formatDims.set({128, 64, 16, 2, 1});
               g_pre.resamplePick.set({0});
               g_pre.rasterPick.set({1});
               out("ret=" + tagPtr(f.raster[side]("tex")));
           });
    script(c,
           {"RwRasterCreate(64,32,32,517)->null",
            "RwImageDestroy(IMAGE)->1", "ret=null"},
           {"engineSetFromImage", "BADPTR", ":EMPTY"},
           "w73 rasterread create null image tetap destroy",
           [&](int side) {
               seedImage(side, 64, 32);
               g_pre.imagePick.set({1});
               g_pre.formatResult.set({1});
               g_pre.formatDims.set({64, 32, 32, 5, 2});
               g_pre.rasterPick.set({0});
               out("ret=" + tagPtr(f.raster[side]("tex")));
           });
}

DT_TEST(wave73, w73_door_offsets,
        "_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_door)) return;
    auto seedGroup = [](int side, int32_t flags) {
        Fixture& F = g_fix[side];
        F.animGroup[0] = 11;
        F.animGroup[1] = 22;
        wr<int32_t>(F.animGroup, 0x04, flags);
        for (int d = 0; d < 7; ++d) {
            unsigned char* off = F.animGroup + 0x40 + d * 12;
            wr<float>(off, 0, 0.0f);
            wr<float>(off, 4, 0.0f);
            wr<float>(off, 8, 0.0f);
        }
    };
    auto seedSeq = [](int side, int16_t numFrames,
                      uint16_t bitsFlag) {
        Fixture& F = g_fix[side];
        wr<uint16_t>(F.sequence, 0x04, bitsFlag);
        wr<int16_t>(F.sequence, 0x06, numFrames);
        // Sequence pengganti berbeda: membuktikan pointer
        // dimuat sebelum UncompressAnimation menukarnya.
        wr<uint16_t>(F.sequence2, 0x04, 2);
        wr<int16_t>(F.sequence2, 0x06, 1);
    };
    auto seedFrame = [](int side, int off, float x, float y,
                        float z) {
        Fixture& F = g_fix[side];
        wr<float>(F.keyframes, off + 0x14, x);
        wr<float>(F.keyframes, off + 0x18, y);
        wr<float>(F.keyframes, off + 0x1C, z);
    };
    auto callDoor = [&](int side, int door) {
        Vec v = f.door[side](g_fix[side].animGroup, door);
        out("ret=(" + fnum(v.x) + "," + fnum(v.y) + "," +
            fnum(v.z) + ")");
        out(doorState(side, door >= 0 && door < 7 ? door : 0));
    };
    script(c, {"ret=(1.0,2.0,3.0)", "cache=(1.0,2.0,3.0)"},
           {"GetAnimAssociation", "Uncompress", "BADPTR"},
           "w73 door cache tak-nol tanpa sink",
           [&](int side) {
               seedGroup(side, 0);
               unsigned char* off =
                   g_fix[side].animGroup + 0x40 + 2 * 12;
               wr<float>(off, 0, 1.0f);
               wr<float>(off, 4, 2.0f);
               wr<float>(off, 8, 3.0f);
               callDoor(side, 2);
           });
    script(c,
           {"CAnimManager::GetAnimAssociation(22,361)->ASSOC",
            "CAnimManager::UncompressAnimation(HIERARCHY)",
            "ret=(4.0,5.0,6.0)", "cache=(4.0,5.0,6.0)",
            "ret2=(4.0,5.0,6.0)"},
           {"BADPTR", ":EMPTY"},
           "w73 door rear flag grup kedua frame32 swap sequence",
           [&](int side) {
               seedGroup(side, 16);
               seedSeq(side, 3, 2);
               seedFrame(side, 0, 90.0f, 90.0f, 90.0f);
               seedFrame(side, 64, 4.0f, 5.0f, 6.0f);
               g_pre.swapSequence.set({1});
               callDoor(side, 1);
               Vec v = f.door[side](g_fix[side].animGroup, 1);
               out("ret2=(" + fnum(v.x) + "," + fnum(v.y) + "," +
                   fnum(v.z) + ")");
           });
    script(c,
           {"CAnimManager::GetAnimAssociation(11,359)->ASSOC",
            "ret=(0.0,0.0,0.0)", "cache=(0.0,0.0,0.0)"},
           {"BADPTR", ":EMPTY"},
           "w73 door default numframe nol cache tetap kosong",
           [&](int side) {
               seedGroup(side, 0);
               seedSeq(side, 0, 2);
               g_pre.swapSequence.set({0, 0});
               callDoor(side, 0);
               callDoor(side, 0);
           });
    script(c,
           {"CAnimManager::GetAnimAssociation(11,379)->ASSOC",
            "ret=(7.0,8.0,9.0)", "cache=(7.0,8.0,9.0)"},
           {"BADPTR", ":EMPTY"},
           "w73 door jacked rhs frame20 tanpa translasi",
           [&](int side) {
               seedGroup(side, 0);
               seedSeq(side, 2, 0);
               seedFrame(side, 0, 90.0f, 90.0f, 90.0f);
               seedFrame(side, 20, 7.0f, 8.0f, 9.0f);
               g_pre.swapSequence.set({0});
               callDoor(side, 6);
           });
    script(c, {"ret=(nan,0.0,0.0)"},
           {"GetAnimAssociation", "BADPTR"},
           "w73 door cache nan dianggap sudah terhitung",
           [&](int side) {
               seedGroup(side, 0);
               unsigned char* off =
                   g_fix[side].animGroup + 0x40 + 3 * 12;
               wr<float>(off, 0, NAN);
               callDoor(side, 3);
           });
}

DT_TEST(wave73, w73_2d_dtor,
        "_ZL28RpGeometry2dEffectDestructorPvii") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_2d)) return;
    auto effect = [](int side, int i) {
        return g_fix[side].block + 4 + i * 0x40;
    };
    auto state = [&](int side) {
        Fixture& F = g_fix[side];
        out("state(slot=" +
            tagPtr(rd<void*>(F.geometry, 0x40)) +
            ",text=" + tagPtr(rd<void*>(effect(side, 0), 0x28)) +
            ",atomic=" + tagPtr(rd<void*>(effect(side, 0), 0x30)) +
            ",corona=" + tagPtr(rd<void*>(effect(side, 1), 0x30)) +
            ",shadow=" + tagPtr(rd<void*>(effect(side, 1), 0x38)) +
            ")");
    };
    script(c,
           {"CMemoryMgr::Free(TEXTTAB)",
            "RpAtomicSetFrame(ATOMIC,null)->ATOMIC",
            "RwFrameDestroy(FRAME)->1",
            "RpAtomicDestroy(ATOMIC)->1",
            "RwTextureDestroy(TEXA)->1",
            "RwTextureDestroy(TEXB)->1",
            "CMemoryMgr::Free(BLOCK)", "ret=GEOMETRY",
            "state(slot=BLOCK,text=null,atomic=null,corona=null,"
            "shadow=null)"},
           {"BADPTR"},
           "w73 2ddtor roadsign light type lain utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.block, 0, 3);
               effect(side, 0)[0x0C] = 7;
               wr<void*>(effect(side, 0), 0x28, F.textTab);
               wr<void*>(effect(side, 0), 0x30, F.atomic);
               wr<void*>(F.atomic, 0x08, F.frame);
               effect(side, 1)[0x0C] = 0;
               wr<void*>(effect(side, 1), 0x30, F.texA);
               wr<void*>(effect(side, 1), 0x38, F.texB);
               effect(side, 2)[0x0C] = 5;
               out("ret=" +
                   tagPtr(f.dtor2d[side](F.geometry, 11, 22)));
               state(side);
           });
    script(c, {"CMemoryMgr::Free(BLOCK)", "ret=GEOMETRY"},
           {"RwTextureDestroy", "RpAtomicDestroy", "BADPTR"},
           "w73 2ddtor count nol hanya free block",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.block, 0, 0);
               out("ret=" +
                   tagPtr(f.dtor2d[side](F.geometry, 0, 0)));
           });
    script(c, {"ret=GEOMETRY"},
           {"CMemoryMgr::Free", "BADPTR"},
           "w73 2ddtor block null tanpa free",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.geometry, 0x40, nullptr);
               out("ret=" +
                   tagPtr(f.dtor2d[side](F.geometry, -1, -2)));
           });
    script(c,
           {"RpAtomicDestroy(ATOMIC)->1",
            "CMemoryMgr::Free(BLOCK)", "ret=GEOMETRY"},
           {"RpAtomicSetFrame", "RwFrameDestroy",
            "RwTextureDestroy", "BADPTR"},
           "w73 2ddtor pointer null frame null dilewati",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.block, 0, 2);
               effect(side, 0)[0x0C] = 7;
               wr<void*>(effect(side, 0), 0x28, nullptr);
               wr<void*>(effect(side, 0), 0x30, F.atomic);
               wr<void*>(F.atomic, 0x08, nullptr);
               effect(side, 1)[0x0C] = 0;
               wr<void*>(effect(side, 1), 0x30, nullptr);
               wr<void*>(effect(side, 1), 0x38, nullptr);
               out("ret=" +
                   tagPtr(f.dtor2d[side](F.geometry, 3, 4)));
           });
}

DT_TEST(wave73, w73_cargen_proc, "_ZN13CCarGenerator7ProcessEv") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_cargen)) return;
    auto seedGen = [](int side, int16_t visible, uint8_t flags,
                      uint32_t nextGen, int16_t latest,
                      uint16_t count, uint32_t timer,
                      uint8_t counter) {
        Fixture& F = g_fix[side];
        wr<int16_t>(F.gen, 0x00, visible);
        F.gen[0x0D] = flags;
        wr<uint32_t>(F.gen, 0x14, nextGen);
        wr<int16_t>(F.gen, 0x18, latest);
        wr<uint16_t>(F.gen, 0x1A, count);
        F.timer = timer;
        F.genCounter = counter;
    };
    auto seedVehicle = [](int side, int idx, uint8_t flag,
                          uint8_t info) {
        Fixture& F = g_fix[side];
        F.poolFlags[idx] = flag;
        unsigned char* veh = F.poolStorage + idx * 0xC68;
        veh[0x5A] = info;
        wr<int16_t>(veh, 0x618, 99);
    };
    auto vehState = [&](int side, int idx) {
        Fixture& F = g_fix[side];
        unsigned char* veh = F.poolStorage + idx * 0xC68;
        out("vehicle(info=" + num(veh[0x5A]) +
            ",range=" + num(rd<int16_t>(veh, 0x618)) + ")");
    };
    script(c,
           {"gen(visible=10,flags=0,nextGen=2000,latest=-1,"
            "count=3)"},
           {"CheckIfWithinRange", "DoInternal", "BADPTR"},
           "w73 cargen gate timer belum sampai",
           [&](int side) {
               seedGen(side, 10, 0, 2000, -1, 3, 1000, 0);
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
           });
    script(c, {"gen(visible=10,flags=0,nextGen=2000,latest=-1,"
               "count=0)"},
           {"CheckIfWithinRange", "DoInternal", "BADPTR"},
           "w73 cargen counter lolos count nol short-circuit",
           [&](int side) {
               seedGen(side, 10, 0, 2000, -1, 0, 1000, 1);
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
           });
    script(c,
           {"CCarGenerator::CheckIfWithinRangeOfAnyPlayers(GEN)"
            "->0",
            "gen(visible=10,flags=0,nextGen=2000,latest=-1,"
            "count=3)"},
           {"DoInternal", "BADPTR", ":EMPTY"},
           "w73 cargen check range gagal tanpa spawn",
           [&](int side) {
               seedGen(side, 10, 0, 2000, -1, 3, 5000, 0);
               g_pre.checkResult.set({0});
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
           });
    script(c,
           {"CCarGenerator::CheckIfWithinRangeOfAnyPlayers(GEN)"
            "->1",
            "CCarGenerator::DoInternalProcessing(GEN)",
            "gen(visible=-1,flags=1,nextGen=62000,latest=-1,"
            "count=3)",
            "vehicle(info=3,range=0)"},
           {"BADPTR", ":EMPTY"},
           "w73 cargen spawn lanjut jalur vehicle sama",
           [&](int side) {
               seedGen(side, -5, 0, 2000, -1, 3, 5000, 0);
               seedVehicle(side, 1, 5, 3);
               g_pre.checkResult.set({1});
               g_pre.doLatest.set({0x105});
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
               vehState(side, 1);
           });
    script(c,
           {"gen(visible=10,flags=0,nextGen=2000,latest=261,"
            "count=3)",
            "vehicle(info=8,range=99)"},
           {"CheckIfWithinRange", "DoInternal", "BADPTR"},
           "w73 cargen vehicle info besar utuh",
           [&](int side) {
               seedGen(side, 10, 0, 2000, 0x105, 3, 5000, 1);
               seedVehicle(side, 1, 5, 8);
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
               vehState(side, 1);
           });
    script(c, {"gen(visible=10,flags=0,nextGen=2000,latest=-1,"
               "count=3)"},
           {"CheckIfWithinRange", "DoInternal", "BADPTR"},
           "w73 cargen latest negatif selain minus satu",
           [&](int side) {
               seedGen(side, 10, 0, 2000, -5, 3, 5000, 1);
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
           });
    script(c, {"gen(visible=10,flags=0,nextGen=2000,latest=-1,"
               "count=3)"},
           {"CheckIfWithinRange", "DoInternal", "BADPTR"},
           "w73 cargen handle flag pool tak cocok",
           [&](int side) {
               seedGen(side, 10, 0, 2000, 0x205, 3, 5000, 1);
               seedVehicle(side, 2, 9, 3);
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
           });
    script(c,
           {"gen(visible=10,flags=1,nextGen=64000,latest=-1,"
            "count=3)",
            "vehicle(info=7,range=0)"},
           {"CheckIfWithinRange", "DoInternal", "BADPTR"},
           "w73 cargen vehicle hidup visible positif utuh",
           [&](int side) {
               seedGen(side, 10, 0, 4000, 0x105, 3, 5000, 0);
               seedVehicle(side, 1, 5, 7);
               f.cargen[side](g_fix[side].gen);
               out(genState(side));
               vehState(side, 1);
           });
}

DT_TEST(wave73, w73_carfx_shut,
        "_ZN14CCarFXRenderer8ShutdownEv") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_carfx)) return;
    script(c,
           {"RwTextureDestroy(TEXA)->1",
            "RwTextureDestroy(TEXB)->1",
            "RwTextureDestroy(TEXC)->1",
            "CCustomCarEnvMapPipeline::DestroyPipe()",
            "dirt=[null;null;null;null;null;null;null;null;"
            "null;null;null;null;null;null;null;null]"},
           {"BADPTR"},
           "w73 carfx dirt sebagian destroy berurutan",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.dirt[0] = F.texA;
               F.dirt[2] = F.texB;
               F.dirt[15] = F.texC;
               f.carfx[side]();
               out(dirtState(side));
               f.carfx[side]();
           });
    script(c, {"CCustomCarEnvMapPipeline::DestroyPipe()"},
           {"RwTextureDestroy", "BADPTR"},
           "w73 carfx semua null tetap destroy pipe",
           [&](int side) { f.carfx[side](); });
}

DT_TEST(wave73, w73_point_cache,
        "_ZN12CPointLights29ProcessVerticalLineUsingCacheE7CVectorPf") {
    using namespace wave73;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_point)) return;
    auto seedCache = [](int side, int idx, float x, float y,
                        float z, float result, int32_t next) {
        Fixture& F = g_fix[side];
        for (int i = 0; i < 32; ++i) {
            unsigned char* pos = F.cacheReads + i * 12;
            wr<float>(pos, 0, 1000.0f + i);
            wr<float>(pos, 4, 2000.0f);
            wr<float>(pos, 8, 3000.0f);
            F.cacheResults[i] = -50.0f;
        }
        unsigned char* pos = F.cacheReads + idx * 12;
        wr<float>(pos, 0, x);
        wr<float>(pos, 4, y);
        wr<float>(pos, 8, z);
        F.cacheResults[idx] = result;
        F.nextCached = next;
    };
    script(c, {"ret=1", "result=44.5",
               "cache(idx=5,pos=1.0,2.0,3.0,result=44.5,next=9)"},
           {"ProcessVerticalLine", "BADPTR"},
           "w73 pointcache hit persis tanpa sink",
           [&](int side) {
               seedCache(side, 5, 1.0f, 2.0f, 3.0f, 44.5f, 9);
               float result = -1.0f;
               out("ret=" + num(f.point[side](1.0f, 2.0f, 3.0f,
                                              &result)));
               out("result=" + fnum(result));
               out(cacheState(side, 5));
           });
    script(c,
           {"CWorld::ProcessVerticalLine(pos=10.0,20.0,30.0,"
            "dist=10.0,flags=100010,stored=null)->1 ground=12.5",
            "ret=1", "result=12.5",
            "cache(idx=31,pos=10.0,20.0,30.0,result=12.5,next=0)"},
           {"BADPTR", ":EMPTY"},
           "w73 pointcache miss sukses wrap next",
           [&](int side) {
               seedCache(side, 0, 1.0f, 2.0f, 3.0f, 44.5f, 31);
               g_pre.vertResult.set({1});
               g_pre.vertGround.set({125});
               float result = -1.0f;
               out("ret=" + num(f.point[side](10.0f, 20.0f, 30.0f,
                                              &result)));
               out("result=" + fnum(result));
               out(cacheState(side, 31));
           });
    script(c,
           {"flags=100010,stored=null)->0 ground=7.5", "ret=0",
            "result=-1.0",
            "cache(idx=9,pos=1009.0,2000.0,3000.0,result=-50.0,"
            "next=9)"},
           {"BADPTR", ":EMPTY"},
           "w73 pointcache miss gagal semua utuh",
           [&](int side) {
               seedCache(side, 0, 1.0f, 2.0f, 3.0f, 44.5f, 9);
               g_pre.vertResult.set({0});
               g_pre.vertGround.set({75});
               float result = -1.0f;
               out("ret=" + num(f.point[side](10.0f, 20.0f, 30.0f,
                                              &result)));
               out("result=" + fnum(result));
               out(cacheState(side, 9));
           });
    script(c,
           {"CWorld::ProcessVerticalLine(pos=nan,2.0,3.0,"
            "dist=-17.0,flags=100010,stored=null)->1 ground=1.5",
            "ret=1", "result=1.5", "next=6"},
           {"BADPTR", ":EMPTY"},
           "w73 pointcache nan tidak pernah hit",
           [&](int side) {
               seedCache(side, 5, NAN, 2.0f, 3.0f, 44.5f, 5);
               g_pre.vertResult.set({1});
               g_pre.vertGround.set({15});
               float result = -1.0f;
               out("ret=" + num(f.point[side](NAN, 2.0f, 3.0f,
                                              &result)));
               out("result=" + fnum(result));
               out("next=" + num(g_fix[side].nextCached));
           });
}
