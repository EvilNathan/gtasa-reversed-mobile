// Differential A/B wave 67: upgrade parsial gelombang 37 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 460 byte: CTimeCycle::Update,
// _rwOpenGLRasterClear, CMemoryMgr::GetSizeOfHoles,
// cHandlingDataMgr::Initialise, CColModel::AllocateData(int),
// NVHHDDSFree, CAEStreamThread::Check, FakeCalloc).
// HEAD adc1336 (wave66), verified 12.636/18.265.
//
// Asal parsial: proposals/renderware/core-pipe-driver.md
// memberi _rwOpenGLRasterClear P (jalur quad RQ/GL) dan
// FakeCalloc P (_ZL via memory-open);
// proposals/renderware/rwstuff-rest.md memberi
// CMemoryMgr::GetSizeOfHoles tidak-bisa (heap utama/kecil
// tidak pernah di-init, free-list nol fault);
// proposals/saveloadetc/08-collision-core.md memberi
// AllocateData(int) parsial (isi tak terinisialisasi, hanya
// flag+non-null teramati); proposals/library2/04-nv-libs.md
// memberi NVHHDDSFree parsial (free saja, observasi lemah).
// Alasan itu gugur dengan perekam GOT pola wave37-66: 11 sink
// wajib diganti perekam preset/queue lewat slot GOT di kedua
// DSO (kandidat nama mangled ledger + awalan "rev_" untuk sisi
// rev; semua slot yang ditemukan dipatch), dan 1 global data
// (TheCamera, objeknya langsung) dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. State statik TU yang tidak punya
// slot GOT (CurrRasterTarget, gMainHeap/gSmallHeap) tidak
// di-poke langsung: CurrRasterTarget di-seed lewat tetangga
// aslinya _rwOpenGLSetRasterContext (sudah diklaim wave22,
// di sini hanya seeder, tidak masuk DT_TEST), dan kedua heap
// dibuktikan lewat identitas `this` berbeda+berurutan yang
// diterima perekam CMemoryHeap::GetSizeOfHoles (heap aslinya
// tidak pernah disentuh karena sink-nya perekam). Klaim tetap
// hanya simbol yang dipanggil literal pada cabang pembentuk
// badannya; seeder tidak masuk DT_TEST. Tidak ada
// kamera/raster/heap/manager/model/image/thread hidup: semua
// yang disentuh badan adalah log perekam + storage fabrikasi
// (TheCamera m_pMat+0x18/m_translate+0x08, mat t+0x30, raster
// width+0x18/height+0x1C, cHandlingDataMgr float+0x00..0x10,
// CColModel flags+0x29/m_pColData+0x30, NVHHDDSImage
// data+0x28, CAEStreamThread m_mutex+0x08/
// m_pStreamingChannel+0x20, vtable channel slot Service
// +0x10 sesudah dua slot dtor). Semantik perekam yang
// memutasi dinyatakan eksplisit: perekam LoadHandlingData
// menimpa kelima float manager dengan racun (membuktikan
// tulisan Initialise sesudah Load), perekam malloc/
// CMemoryMgr::Malloc mengembalikan fixture/null preset,
// callback channel fabrikasi hanya mencatat. Perekam lain
// hanya mencatat / mengembalikan queue preset. Perilaku di
// seberang sink (isi CalcColoursForPoint/ClearRect/
// LoadHandlingData/Service sungguhan, isi blok hasil
// AllocateData/FakeCalloc di luar nol yang ditulis badannya
// sendiri) bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-66 tetap (CCheat,
// NVEvent, RwIm2D/CFont, jpeg, deflate, png_image, mpg123,
// OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped/Models, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init,
// loader Init_overlay, sisa CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio besar,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// DoFade/AppEvent/Pump/TemporaryFPS, MaterialUpdateUVAnimCB,
// LoadPedStats, CloseFile gate, SurfaceInfos/UserDisplay/
// FileMgrInit/PedStatsInit, GetNearestDistance, SetupLighting,
// LoadIniFile/PlaceNameProcess, Render_BeforeClouds,
// PlayerSkin/Skidmarks Shutdown gate, RemoveRefsForAtomic,
// ShCam CB, DeleteMarkerObject, customCarPipelineSetupAtomicCB,
// cBuoyancy D2, on_dlclose/atexit, rwOpenGLRasterRender
// wrapper, GetModelFromName, emu_Shutdown, RenderQueue::Finish,
// rwRenderPipelineClose, OS_DebugBreak, nv_set_attrib,
// PerformanceWarning, textureCompare, MoveTexturesCB).
// Pembanding termurah dinilai ulang dari ledger: sesudah
// wave66 tidak ada class >=8 sisa di luar daftar hindari,
// jadi cluster lintas slice 8 simbol terkecil yang jujur
// adalah cluster ini 8/460 (48+52+56+56+60+60+64+64).
// Yang setara/lebih kecil di antara anggotanya ditolak
// satu-satu: TheGame 48 + Render2dStuffAfterFade 52
// (Main), ResetEnvMap 48 (CustomBuilding),
// SetCustomCarPlate*CB 52/56 + SetupClump* 64 (CarPlate),
// NVCompressFlush 52 (s_tempStorage static TU tanpa slot
// GOT dan satu-satunya seeder-nya NVCompressToDXT 8.996
// byte: tanpa seed kedua sisi no-op tak terbedakan dari
// kosong -- gate/skeleton, DITOLAK jujur), StopThread 56 +
// UnlockLists/android_start_playback 64 (OpenAL),
// Java WarMedia 56 (JNI hidup), CWeapon::InitialiseWeapons
// 60 (CWeapon mahal), InitializeShaderCloset 64
// (ImplShader), Interior_c::Furnish 64, SurfaceInfos_c::Init
// 64 (daftar hindari). Berikutnya sesudah cluster ini:
// rwDestroyEntry 68, setMatColourAndTextureCB 68 (Grass),
// CBuilding::ReplaceWithNewModel 76, SetReflMap 76
// (CustomBuilding), CWeaponEffects::Shutdown 76,
// CAEStreamThread::Stop 80.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.713 baris / 1.689 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.705 baris / 1.681 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w67_timecycle_update CTimeCycle::Update 0x502ADC
//   w67_raster_clear     _rwOpenGLRasterClear 0x242A5C
//   w67_size_of_holes    CMemoryMgr::GetSizeOfHoles 0x6F7CCC
//   w67_handling_init    cHandlingDataMgr::Initialise 0x55D3D8
//   w67_col_allocate     CColModel::AllocateData(int) 0x3A4A44
//   w67_nvdds_free       NVHHDDSFree 0x32BF2C
//   w67_stream_check     CAEStreamThread::Check 0x486CBC
//   w67_fake_calloc      FakeCalloc 0x27FE8C
//
// Cakupan cabang:
// - CTimeCycle::Update: m_pMat ada -> posisi mat+0x30,
//   m_pMat null -> m_translate+0x08 (decoy cabang lain
//   berbeda); CalcColoursForPoint menerima posisi bit-exact
//   + pointer m_CurrentColours yang sama pada panggilan
//   ulang walau posisi kamera berubah.
// - _rwOpenGLRasterClear: rect {0,0,width,height} dari
//   CurrRasterTarget hasil seeder (640x480, 17x9, negatif/
//   nol diteruskan verbatim), out+colour diteruskan,
//   return ClearRect diteruskan (1/0/7); argumen `in`
//   diabaikan.
// - GetSizeOfHoles: dua panggilan heap berurutan dengan
//   `this` berbeda dan konsisten antar panggilan ulang,
//   jumlah int32 di-cast uint32 (100+23, -5+3 -> 2^32-2,
//   0+0, INT32_MAX+0).
// - cHandlingDataMgr::Initialise: LoadHandlingData(this)
//   dulu (perekam meracuni float), lalu 0.1/0.9/1.0/0.8/0.98
//   bit-exact di +0x00..0x10; manager decoy utuh; ulang sama.
// - AllocateData(int): bit useSingleAlloc=1,
//   deleteUncompressed=0, bit lain flags+0x29 utuh
//   (0xF9->0xFB, 0x04->0x02); CMemoryMgr::Malloc menerima
//   size sign-extended (1234/0/-16), hasilnya (fixture/null)
//   disimpan ke m_pColData+0x30 menimpa decoy.
// - NVHHDDSFree: null senyap total; valid -> delete[]
//   data+0x28 lalu delete image, urutan+argumen persis,
//   dua image/data berbeda.
// - CAEStreamThread::Check: Obtain(m_mutex) -> Service(this)
//   -> channel vtable Service(channel) -> Release(m_mutex),
//   urutan persis, slot vtable decoy tidak dipanggil,
//   mutex null/channel kedua, panggilan ulang.
// - FakeCalloc: malloc(num*size) produk tak dicek
//   (3x8, 0x16, overflow 2^62x4=0, wrap (2^63+1)x4=4),
//   buffer hasil malloc di-nol-kan tepat total byte (byte
//   penjaga sesudahnya utuh), malloc null -> return null
//   tanpa memset.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-11 sink wajib + 1 global di kedua
// DSO dan nama slot rev-nya belum terverifikasi tanpa run;
// urutan case mengasumsikan fork-per-case framework untuk
// state CurrRasterTarget awal (skrip dalam case ini sendiri
// selalu seed dulu sebelum clear). Integrator: regen
// cases.inc/ledger.inc lewat device-test/tools/
// gen_includes.py. Case yang lulus menaikkan tepat simbol
// daftarnya; tidak ada yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave67 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) { return std::to_string(v); }
std::string fbits(float f) {
    uint32_t b;
    std::memcpy(&b, &f, sizeof b);
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08X", b);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

enum {
    kCamTranslate = 0x08,
    kCamMat = 0x18,
    kMatTranslate = 0x30,
    kRasterWidth = 0x18,
    kRasterHeight = 0x1C,
    kColFlags = 0x29,
    kColData = 0x30,
    kImageData = 0x28,
    kThreadMutex = 0x08,
    kThreadChannel = 0x20,
};

struct Fixture {
    alignas(16) unsigned char camera[0x40];
    alignas(16) unsigned char mat[0x50];
    alignas(16) unsigned char raster[0x50];
    alignas(16) unsigned char outArg[0x20];
    alignas(16) unsigned char inArg[0x20];
    alignas(16) unsigned char mgr[0x40];
    alignas(16) unsigned char mgrDecoy[0x40];
    alignas(16) unsigned char col[0x40];
    alignas(16) unsigned char alloc[0x40];
    alignas(16) unsigned char image[0x40];
    alignas(16) unsigned char image2[0x40];
    alignas(16) unsigned char data[0x40];
    alignas(16) unsigned char data2[0x40];
    alignas(16) unsigned char thread[0x58];
    alignas(16) unsigned char mutex[0x20];
    alignas(16) unsigned char channel[0x40];
    alignas(16) unsigned char channel2[0x40];
    alignas(16) void* vtable[4];
    alignas(16) unsigned char buffer[0x40];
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
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.mat, sizeof F.mat, "MAT"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.outArg, sizeof F.outArg, "OUT"},
        {F.inArg, sizeof F.inArg, "IN"},
        {F.mgr, sizeof F.mgr, "MGR"},
        {F.mgrDecoy, sizeof F.mgrDecoy, "MGRDECOY"},
        {F.col, sizeof F.col, "COL"},
        {F.alloc, sizeof F.alloc, "ALLOC"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.image2, sizeof F.image2, "IMAGE2"},
        {F.data, sizeof F.data, "DATA"},
        {F.data2, sizeof F.data2, "DATA2"},
        {F.thread, sizeof F.thread, "THREAD"},
        {F.mutex, sizeof F.mutex, "MUTEX"},
        {F.channel, sizeof F.channel, "CHANNEL"},
        {F.channel2, sizeof F.channel2, "CHANNEL2"},
        {reinterpret_cast<const unsigned char*>(F.vtable),
         sizeof F.vtable, "VTABLE"},
        {F.buffer, sizeof F.buffer, "BUFFER"},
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
    Queue clearRet;
    Queue holesRet;
    Queue allocPick;   // 0=null, 1=ALLOC
    Queue mallocPick;  // 0=null, 1=BUFFER
};
Preset g_pre;
const void* g_coloursPtr = nullptr;
const void* g_heapPtr[2] = {nullptr, nullptr};
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
    g_coloursPtr = nullptr;
    g_heapPtr[0] = g_heapPtr[1] = nullptr;
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}

// ---------------------------------------------------------- perekam
void rec_CalcColours(float x, float y, float z, void* colours) {
    std::string tag;
    if (!colours) {
        tag = "null";
    } else if (!g_coloursPtr) {
        g_coloursPtr = colours;
        tag = "COLOURS";
    } else {
        tag = colours == g_coloursPtr ? "COLOURS" : "COLOURS2";
    }
    out("CalcColoursForPoint(" + fbits(x) + "," + fbits(y) + "," +
        fbits(z) + "," + tag + ")");
}
int32_t rec_ClearRect(void* outP, void* inP, int32_t colour) {
    std::string mark;
    long long ret = qnext(g_pre.clearRet, 0, mark);
    char cbuf[16];
    std::snprintf(cbuf, sizeof cbuf, "0x%08X", (uint32_t)colour);
    out("_rwOpenGLRasterClearRect(" + tagPtr(outP) + ",rect=" +
        (inP ? num(rd<int32_t>(inP, 0)) + "," +
                   num(rd<int32_t>(inP, 4)) + "," +
                   num(rd<int32_t>(inP, 8)) + "," +
                   num(rd<int32_t>(inP, 12))
             : std::string("null")) +
        "," + cbuf + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_HeapHoles(const void* heap) {
    std::string mark;
    long long ret = qnext(g_pre.holesRet, 0, mark);
    std::string tag = "HEAP?";
    for (int i = 0; i < 2; ++i) {
        if (!g_heapPtr[i]) {
            g_heapPtr[i] = heap;
            tag = i == 0 ? "HEAPA" : "HEAPB";
            break;
        }
        if (g_heapPtr[i] == heap) {
            tag = i == 0 ? "HEAPA" : "HEAPB";
            break;
        }
    }
    out("CMemoryHeap::GetSizeOfHoles(" + tag + ")->" + num(ret) +
        mark);
    return (int32_t)ret;
}
void rec_LoadHandling(void* mgr) {
    out("cHandlingDataMgr::LoadHandlingData(" + tagPtr(mgr) + ")");
    if (mgr) {
        // Racun: tulisan Initialise sesudah Load harus menimpa ini.
        for (int i = 0; i < 5; ++i)
            wr<float>(mgr, (size_t)i * 4, 9.0f - (float)i);
    }
}
void* rec_MgrMalloc(unsigned long long size) {
    std::string mark;
    long long pick = qnext(g_pre.allocPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].alloc : nullptr;
    out("CMemoryMgr::Malloc(" + unum(size) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void rec_DeleteArray(void* p) {
    out("operator delete[](" + tagPtr(p) + ")");
}
void rec_Delete(void* p) {
    out("operator delete(" + tagPtr(p) + ")");
}
void rec_MutexObtain(void* mutex) {
    out("OS_MutexObtain(" + tagPtr(mutex) + ")");
}
void rec_MutexRelease(void* mutex) {
    out("OS_MutexRelease(" + tagPtr(mutex) + ")");
}
void rec_StreamService(void* self) {
    out("CAEStreamThread::Service(" + tagPtr(self) + ")");
}
void rec_ChannelService(void* channel) {
    out("channel->Service(" + tagPtr(channel) + ")");
}
void rec_Decoy(void* p) { out("DECOY(" + tagPtr(p) + ")"); }
void* rec_Malloc(unsigned long long size) {
    std::string mark;
    long long pick = qnext(g_pre.mallocPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].buffer : nullptr;
    out("malloc(" + unum(size) + ")->" + tagPtr(ret) + mark);
    return ret;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    wr<void*>(F.camera, kCamMat, F.mat);
    wr<float>(F.camera, kCamTranslate, 100.0f);
    wr<float>(F.camera, kCamTranslate + 4, 200.0f);
    wr<float>(F.camera, kCamTranslate + 8, 300.0f);
    wr<float>(F.mat, kMatTranslate, 1.5f);
    wr<float>(F.mat, kMatTranslate + 4, -2.25f);
    wr<float>(F.mat, kMatTranslate + 8, 3.75f);
    wr<int32_t>(F.raster, kRasterWidth, 640);
    wr<int32_t>(F.raster, kRasterHeight, 480);
    wr<void*>(F.col, kColData, F.data);
    wr<void*>(F.image, kImageData, F.data);
    wr<void*>(F.image2, kImageData, F.data2);
    wr<void*>(F.thread, kThreadMutex, F.mutex);
    wr<void*>(F.thread, kThreadChannel, F.channel);
    F.vtable[0] = reinterpret_cast<void*>(&rec_Decoy);
    F.vtable[1] = reinterpret_cast<void*>(&rec_Decoy);
    F.vtable[2] = reinterpret_cast<void*>(&rec_ChannelService);
    F.vtable[3] = reinterpret_cast<void*>(&rec_Decoy);
    wr<void*>(F.channel, 0, F.vtable);
    wr<void*>(F.channel2, 0, F.vtable);
    std::memset(F.buffer, 0xA5, sizeof F.buffer);
}

std::string mgrState(const unsigned char* mgr, const char* name) {
    std::string s = name;
    s += "(";
    for (int i = 0; i < 5; ++i) {
        if (i) s += ",";
        s += fbits(rd<float>(mgr, (size_t)i * 4));
    }
    return s + ")";
}
std::string bufferState(int side) {
    Fixture& F = g_fix[side];
    int firstNonZero = -1, firstNonA5 = -1;
    for (size_t i = 0; i < sizeof F.buffer; ++i) {
        if (firstNonZero < 0 && F.buffer[i] != 0)
            firstNonZero = (int)i;
        if (firstNonA5 < 0 && F.buffer[i] != 0xA5)
            firstNonA5 = (int)i;
    }
    return "buffer(firstNonZero=" + num(firstNonZero) +
           ",firstNonA5=" + num(firstNonA5) + ")";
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

constexpr uint32_t kM_timecycle = 1u << 0;
constexpr uint32_t kM_raster = 1u << 1;
constexpr uint32_t kM_holes = 1u << 2;
constexpr uint32_t kM_handling = 1u << 3;
constexpr uint32_t kM_col = 1u << 4;
constexpr uint32_t kM_nvfree = 1u << 5;
constexpr uint32_t kM_check = 1u << 6;
constexpr uint32_t kM_calloc = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN10CTimeCycle19CalcColoursForPointE7CVectorP10CColourSet",
     reinterpret_cast<void*>(&rec_CalcColours), kM_timecycle},
    {"_Z24_rwOpenGLRasterClearRectPvS_i",
     reinterpret_cast<void*>(&rec_ClearRect), kM_raster},
    {"_ZNK11CMemoryHeap14GetSizeOfHolesEv",
     reinterpret_cast<void*>(&rec_HeapHoles), kM_holes},
    {"_ZN16cHandlingDataMgr16LoadHandlingDataEv",
     reinterpret_cast<void*>(&rec_LoadHandling), kM_handling},
    {"_ZN10CMemoryMgr6MallocEm",
     reinterpret_cast<void*>(&rec_MgrMalloc), kM_col},
    {"_ZdaPv", reinterpret_cast<void*>(&rec_DeleteArray),
     kM_nvfree},
    {"_ZdlPv", reinterpret_cast<void*>(&rec_Delete), kM_nvfree},
    {"_Z14OS_MutexObtainPv",
     reinterpret_cast<void*>(&rec_MutexObtain), kM_check},
    {"_Z15OS_MutexReleasePv",
     reinterpret_cast<void*>(&rec_MutexRelease), kM_check},
    {"_ZN15CAEStreamThread7ServiceEv",
     reinterpret_cast<void*>(&rec_StreamService), kM_check},
    {"malloc", reinterpret_cast<void*>(&rec_Malloc), kM_calloc},
};

using VoidFn = void (*)();
using ClearFn = int32_t (*)(void*, void*, int32_t);
using HolesFn = uint32_t (*)();
using ThisFn = void (*)(void*);
using ColAllocFn = void (*)(void*, int32_t);
using ImageFreeFn = void (*)(void*);
using CallocFn = void* (*)(unsigned long long, unsigned long long);
struct Fns {
    VoidFn update[2];
    ClearFn clear[2];
    HolesFn holes[2];
    ThisFn handlingInit[2];
    ColAllocFn colAlloc[2];
    ImageFreeFn nvFree[2];
    ThisFn streamCheck[2];
    CallocFn fakeCalloc[2];
    // Seeder tetangga, tidak diklaim file ini:
    ClearFn setRasterCtx[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN10CTimeCycle6UpdateEv", f.update[0],
                f.update[1]) ||
        !c.pair("_Z20_rwOpenGLRasterClearPvS_i", f.clear[0],
                f.clear[1]) ||
        !c.pair("_ZN10CMemoryMgr14GetSizeOfHolesEv", f.holes[0],
                f.holes[1]) ||
        !c.pair("_ZN16cHandlingDataMgr10InitialiseEv",
                f.handlingInit[0], f.handlingInit[1]) ||
        !c.pair("_ZN9CColModel12AllocateDataEi", f.colAlloc[0],
                f.colAlloc[1]) ||
        !c.pair("_Z11NVHHDDSFreeP12NVHHDDSImage", f.nvFree[0],
                f.nvFree[1]) ||
        !c.pair("_ZN15CAEStreamThread5CheckEv", f.streamCheck[0],
                f.streamCheck[1]) ||
        !c.pair("_ZL10FakeCallocmm", f.fakeCalloc[0],
                f.fakeCalloc[1]))
        return false;
    if ((want & kM_raster) &&
        !c.pair("_Z25_rwOpenGLSetRasterContextPvS_i",
                f.setRasterCtx[0], f.setRasterCtx[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.update[side]);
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
                    (std::string("w67 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        if (want & kM_timecycle) {
            // TheCamera adalah objek: slot GOT menunjuk
            // basis objek fabrikasi, bukan variabel pointer.
            bool found = false;
            if (side)
                patchSlots(side, "rev_TheCamera",
                           (void*)g_fix[side].camera, found);
            patchSlots(side, "TheCamera",
                       (void*)g_fix[side].camera, found);
            c.check(found,
                    (std::string("w67 slot GOT data ") +
                     (side ? "rev " : "orig ") + "TheCamera")
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w67 GOT patch sink+global sisa-kecil");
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

} // namespace wave67

// ------------------------------------------------------------- cases
DT_TEST(wave67, w67_timecycle_update,
        "_ZN10CTimeCycle6UpdateEv") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_timecycle)) return;
    script(c,
           {"CalcColoursForPoint(" + fbits(1.5f) + "," +
                fbits(-2.25f) + "," + fbits(3.75f) + ",COLOURS)"},
           {fbits(100.0f), "COLOURS2"},
           "w67 timecycle posisi mat",
           [&](int side) {
               f.update[side]();
               out("updated");
           });
    script(c,
           {"CalcColoursForPoint(" + fbits(100.0f) + "," +
                fbits(200.0f) + "," + fbits(300.0f) + ",COLOURS)"},
           {fbits(1.5f), "COLOURS2"},
           "w67 timecycle posisi translate",
           [&](int side) {
               wr<void*>(g_fix[side].camera, kCamMat, nullptr);
               f.update[side]();
               out("updated");
           });
    script(c,
           {"CalcColoursForPoint(" + fbits(1.5f),
            "CalcColoursForPoint(" + fbits(-7.5f) + "," +
                fbits(8.25f) + "," + fbits(-9.0f) + ",COLOURS)"},
           {"COLOURS2"},
           "w67 timecycle ulang colours sama",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.update[side]();
               wr<float>(F.mat, kMatTranslate, -7.5f);
               wr<float>(F.mat, kMatTranslate + 4, 8.25f);
               wr<float>(F.mat, kMatTranslate + 8, -9.0f);
               f.update[side]();
               out("updated2");
           });
}

DT_TEST(wave67, w67_raster_clear,
        "_Z20_rwOpenGLRasterClearPvS_i") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_raster)) return;
    auto run = [&](int32_t w, int32_t h, int32_t colour,
                   long long ret) {
        return [&, w, h, colour, ret](int side) {
            Fixture& F = g_fix[side];
            wr<int32_t>(F.raster, kRasterWidth, w);
            wr<int32_t>(F.raster, kRasterHeight, h);
            out("seed->" +
                num(f.setRasterCtx[side](nullptr, F.raster, 0)));
            g_pre.clearRet.set({ret});
            out("clear->" +
                num(f.clear[side](F.outArg, F.inArg, colour)));
        };
    };
    script(c,
           {"seed->1",
            "_rwOpenGLRasterClearRect(OUT,rect=0,0,640,480,"
            "0x11223344)->1",
            "clear->1"},
           {"IN"}, "w67 raster 640x480 ret1",
           run(640, 480, 0x11223344, 1));
    script(c,
           {"_rwOpenGLRasterClearRect(OUT,rect=0,0,17,9,"
            "0x00000000)->0",
            "clear->0"},
           {}, "w67 raster 17x9 ret0", run(17, 9, 0, 0));
    script(c,
           {"_rwOpenGLRasterClearRect(OUT,rect=0,0,-5,0,"
            "0xFFFFFFFF)->7",
            "clear->7"},
           {}, "w67 raster negatif nol ret7",
           run(-5, 0, -1, 7));
}

DT_TEST(wave67, w67_size_of_holes,
        "_ZN10CMemoryMgr14GetSizeOfHolesEv") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_holes)) return;
    script(c,
           {"CMemoryHeap::GetSizeOfHoles(HEAPA)->100",
            "CMemoryHeap::GetSizeOfHoles(HEAPB)->23",
            "holes->123",
            "CMemoryHeap::GetSizeOfHoles(HEAPA)->-5",
            "CMemoryHeap::GetSizeOfHoles(HEAPB)->3",
            "holes->4294967294"},
           {"HEAP?"}, "w67 holes jumlah+negatif",
           [&](int side) {
               g_pre.holesRet.set({100, 23, -5, 3});
               out("holes->" + unum(f.holes[side]()));
               out("holes->" + unum(f.holes[side]()));
           });
    script(c, {"holes->0", "holes->2147483647"}, {"HEAP?"},
           "w67 holes nol+max",
           [&](int side) {
               g_pre.holesRet.set({0, 0, 2147483647LL, 0});
               out("holes->" + unum(f.holes[side]()));
               out("holes->" + unum(f.holes[side]()));
           });
}

DT_TEST(wave67, w67_handling_init,
        "_ZN16cHandlingDataMgr10InitialiseEv") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_handling)) return;
    const std::string wantMgr =
        "mgr(" + fbits(0.1f) + "," + fbits(0.9f) + "," +
        fbits(1.0f) + "," + fbits(0.8f) + "," + fbits(0.98f) + ")";
    script(c,
           {"cHandlingDataMgr::LoadHandlingData(MGR)", wantMgr},
           {"MGRDECOY", fbits(9.0f)},
           "w67 handling init racun tertimpa",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.handlingInit[side](F.mgr);
               out(mgrState(F.mgr, "mgr"));
               out(mgrState(F.mgrDecoy, "decoy"));
               f.handlingInit[side](F.mgr);
               out(mgrState(F.mgr, "mgr"));
           });
}

DT_TEST(wave67, w67_col_allocate,
        "_ZN9CColModel12AllocateDataEi") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_col)) return;
    auto run = [&](uint8_t flags, int32_t size, long long pick) {
        return [&, flags, size, pick](int side) {
            Fixture& F = g_fix[side];
            F.col[kColFlags] = flags;
            g_pre.allocPick.set({pick});
            f.colAlloc[side](F.col, size);
            out("flags=0x" +
                num(F.col[kColFlags]) +
                " data=" + tagPtr(rd<void*>(F.col, kColData)));
        };
    };
    // 0xF9 -> bit1 set, bit2 clear = 0xFB = 251.
    script(c,
           {"CMemoryMgr::Malloc(1234)->ALLOC",
            "flags=0x251 data=ALLOC"},
           {}, "w67 col alloc 1234 flags f9", run(0xF9, 1234, 1));
    // 0x04 -> 0x02 = 2; malloc null disimpan apa adanya.
    script(c,
           {"CMemoryMgr::Malloc(0)->null", "flags=0x2 data=null"},
           {}, "w67 col alloc 0 null", run(0x04, 0, 0));
    script(c,
           {"CMemoryMgr::Malloc(18446744073709551600)->ALLOC",
            "flags=0x251 data=ALLOC"},
           {}, "w67 col alloc -16 sign-extend",
           run(0xF9, -16, 1));
}

DT_TEST(wave67, w67_nvdds_free,
        "_Z11NVHHDDSFreeP12NVHHDDSImage") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_nvfree)) return;
    script(c,
           {"operator delete[](DATA)", "operator delete(IMAGE)",
            "operator delete[](DATA2)", "operator delete(IMAGE2)"},
           {}, "w67 nvfree dua image",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.nvFree[side](F.image);
               out("freed1");
               f.nvFree[side](F.image2);
               out("freed2");
           });
    script(c, {"freed-null"}, {"operator delete"},
           "w67 nvfree null senyap",
           [&](int side) {
               f.nvFree[side](nullptr);
               out("freed-null");
           });
}

DT_TEST(wave67, w67_stream_check,
        "_ZN15CAEStreamThread5CheckEv") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_check)) return;
    script(c,
           {"OS_MutexObtain(MUTEX)",
            "CAEStreamThread::Service(THREAD)",
            "channel->Service(CHANNEL)",
            "OS_MutexRelease(MUTEX)"},
           {"DECOY"}, "w67 check urutan mutex service channel",
           [&](int side) {
               f.streamCheck[side](g_fix[side].thread);
               out("checked");
               f.streamCheck[side](g_fix[side].thread);
               out("checked2");
           });
    script(c,
           {"OS_MutexObtain(null)",
            "channel->Service(CHANNEL2)",
            "OS_MutexRelease(null)"},
           {"DECOY", "channel->Service(CHANNEL)"},
           "w67 check mutex null channel2",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.thread, kThreadMutex, nullptr);
               wr<void*>(F.thread, kThreadChannel, F.channel2);
               f.streamCheck[side](F.thread);
               out("checked");
           });
}

DT_TEST(wave67, w67_fake_calloc, "_ZL10FakeCallocmm") {
    using namespace wave67;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_calloc)) return;
    script(c,
           {"malloc(24)->BUFFER", "calloc->BUFFER",
            "buffer(firstNonZero=24,firstNonA5=0)"},
           {}, "w67 calloc 3x8 nol 24 penjaga utuh",
           [&](int side) {
               g_pre.mallocPick.set({1});
               out("calloc->" + tagPtr(f.fakeCalloc[side](3, 8)));
               out(bufferState(side));
           });
    script(c,
           {"malloc(0)->BUFFER", "calloc->BUFFER",
            "buffer(firstNonZero=0,firstNonA5=-1)"},
           {}, "w67 calloc 0x16 tanpa memset",
           [&](int side) {
               g_pre.mallocPick.set({1});
               out("calloc->" + tagPtr(f.fakeCalloc[side](0, 16)));
               out(bufferState(side));
           });
    script(c, {"malloc(16)->null", "calloc->null",
               "buffer(firstNonZero=0,firstNonA5=-1)"},
           {}, "w67 calloc malloc null",
           [&](int side) {
               g_pre.mallocPick.set({0});
               out("calloc->" + tagPtr(f.fakeCalloc[side](4, 4)));
               out(bufferState(side));
           });
    script(c,
           {"malloc(0)->BUFFER", "malloc(4)->BUFFER",
            "buffer(firstNonZero=4,firstNonA5=0)"},
           {}, "w67 calloc overflow produk wrap",
           [&](int side) {
               g_pre.mallocPick.set({1, 1});
               out("calloc->" + tagPtr(f.fakeCalloc[side](
                                     0x4000000000000000ULL, 4)));
               out(bufferState(side));
               out("calloc->" + tagPtr(f.fakeCalloc[side](
                                     0x4000000000000001ULL, 4)));
               out(bufferState(side));
           });
}
