// Differential A/B wave 61: upgrade parsial gelombang 31 --
// cluster noclass Core/Math sisa g01+g02 (8 simbol, 980 byte:
// GetMillisecondTime/IsPointerDown/GetOSWPerformanceTime/
// CCurrentVehicle::Process/IsPinchZooming/
// CDirectory::WriteDirFile/CDirectory::ReadDirFile/
// OSWOpenFile).
// HEAD fb6c3f5 (wave60), verified 12.636/18.265.
//
// Asal parsial: proposals/coremath/g01-noclass-am.md memberi
// GetMillisecondTime/GetOSWPerformanceTime kelas parsial
// (jam asli, hanya bracket+toleransi), IsPointerDown/
// IsPinchZooming parsial (state sentuh OS tak bisa di-seed),
// CCurrentVehicle::Process parsial (side-effect HUD tak
// dibandingkan, jalur kendaraan risiko teks belum init);
// proposals/coremath/g02-noclass-nz.md memberi
// CDirectory::ReadDirFile/WriteDirFile parsial (fixture
// .dir + path OS layer) dan OSWOpenFile parsial (OS layer
// nyata, hanya jalur error aman). Alasan itu gugur dengan
// perekam GOT pola wave37-60: 14 sink diganti perekam
// preset/queue lewat slot GOT di kedua DSO (kandidat nama
// mangled ledger + awalan "rev_" untuk sisi rev; semua slot
// yang ditemukan dipatch), dan 7 global data (CWorld::
// Players/PlayerInFocus, CModelInfo::ms_modelInfoPtrs,
// TheText, CTouchInterface::m_pWidgets, RsGlobal,
// CFileMgr::ms_dirName) dialihkan lewat slot GOT-nya ke
// storage fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. Tidak ada jam/sentuh/HUD/
// teks/file/OS hidup: semua yang disentuh badan adalah log
// perekam + storage fabrikasi (ped/ped2 0x800 dengan flag
// +0x585 + m_pMyVehicle +0x708, vehicle/vehicle2 dengan
// m_nModelIndex +0x32, info/info2 dengan m_gameName +0x62,
// Players stride 0x1D8, widget + vtable slot 6 perekam
// jarak, CDirectory + 4 entri 0x20, ms_dirName[128]).
// Statik file-scope IsPinchZooming (bZooming/fLastDistance)
// TIDAK dialihkan: aksesnya bisa RIP-relatif tanpa slot GOT,
// jadi state disinkronkan perilaku saja -- tiap skrip pinch
// mulai dari reset sentuh<=1 (bZooming=0 kedua sisi) dan
// nilai fLastDistance yang dibutuhkan ditanam lewat frame
// zoom pertama (bZooming!=1 menulis fLastDistance=jarak),
// lalu teramati dari return panggilan berikutnya. AddItem
// CDirectory (sudah verified) TIDAK dipatch: badan aslinya
// jalan di kedua sisi di atas buffer fabrikasi, termasuk
// puts perekam pada jalur penuh; AddItem tidak diklaim file
// ini. strcpy/strcat/strchr OSWOpenFile jalan apa adanya
// (libc bersama). Semantik perekam yang memutasi dinyatakan
// eksplisit: OS_FileRead mengisi count preset (size 4) atau
// record pola deterministik (size 0x20), ReadBytes mengisi
// ident "DIR!", OS_FileOpen menulis *file pilihan preset
// (null/GXT), CText::Get mengembalikan buffer GXT fabrikasi,
// widget vtable slot 6 mengembalikan jarak queue. Perekam
// lain hanya mencatat + mengembalikan queue preset. Perilaku
// di seberang sink (jam OS/RsTimer sungguhan, state pointer/
// sentuh OS, HUD/teks sungguhan, file/OS layer sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim;
// model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-60 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate, png_image,
// mpg123, OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init,
// loader Init_overlay, sisa CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle besar, LoadPathSplines,
// CWeapon/CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB. Di slice g01/g02 yang sama juga ditolak:
// DoFade 444/AppEventHandler 248/Pump_SwapBuffers 88/
// TemporaryFPSVisualization 812 (Main/MobileMenu, daftar
// hindari), MaterialUpdateUVAnimCB 80 (TU Entity, daftar
// hindari -- diambil konservatif sebagai ditolak),
// CPedStats::LoadPedStats 392 (loader Init_overlay),
// CFileMgr::CloseFile 28 (wrapper satu sink tanpa cabang
// pembentuk, gate), CameraObscuredByWaterLevel/GetBufferID/
// MoveMem/LittleTest/ToggleDebugFPS/PlayerIsEnteringCar/
// sortLODs sudah verified/terklaim, MoveColModelMemory/
// LightsCreate/ValidateVersion/ReadPlayerCoordsFile sudah
// diklaim wave51/52. Pembanding termurah dinilai ulang dari
// ledger: subset 8 simbol terkecil per class (>=8 sisa,
// tanpa D0, di luar daftar hindari) berikutnya tetap
// CAERadioTrackManager 8/5.212 yang badannya besar per
// simbol -- semua class di antaranya daftar hindari
// (CPostEffects 440, CClumpModelInfo 576, CAEAudioHardware
// 752, CStreaming 760, CFileLoader 924, CWaterLevel 960,
// CObject 1.028, CPlayerInfo 1.064, CEntity 1.180,
// InteriorGroup_c 1.240, Interior_c 1.280,
// CVehicleModelInfo 1.296, OALSource 1.324, CGlass 1.376,
// CRenderer 1.432, CEventHandler 1.612, CWorld 1.720,
// EmuShader 1.764, CWeapon 1.880, CCollision 2.108,
// CCarCtrl 2.380, TextureDatabaseRuntime 2.484, CPlantMgr
// 2.524, CShadowCamera 2.552, CAEPedSpeech 2.940, C3dMarkers
// 3.048, CShadows 3.428, CPhysical 4.180,
// CAEVehicleAudioEntity 4.288, CCamera 4.568, CCam 9.636,
// CClouds 10.488). Preseden wave50/59/60 menggabungan
// cluster kecil satu slice: sisa parsial noclass g01+g02 di
// luar yang ditolak di atas adalah cluster ini 8/980
// (24+32+36+92+116+176+244+260), jauh di bawah
// CAERadioTrackManager.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.761 baris / 1.737 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.753 baris / 1.729 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w61_milli_time    GetMillisecondTime 0x504350
//   w61_pointer_down  IsPointerDown 0x4DAD40
//   w61_osw_perf      GetOSWPerformanceTime 0x50432C
//   w61_current_veh   CCurrentVehicle::Process 0x504BCC
//   w61_pinch         IsPinchZooming 0x4DF468
//   w61_dir_write     CDirectory::WriteDirFile 0x4CA278
//   w61_dir_read      CDirectory::ReadDirFile 0x4CA174
//   w61_osw_open      OSWOpenFile 0x4D29D0
//
// Cakupan cabang:
// - GetMillisecondTime: RsTimer queue 0/1/0x7FFFFFFF/
//   0x80000000/0xFFFFFFFF, return uint64 zero-extend
//   (bukan sign-extend) dibuktikan nilai >= 0x80000000.
// - IsPointerDown: state queue 2/3 -> true, 0/1/4/5/-1/-2
//   -> false ((state|1)==3), argumen uint32 diteruskan
//   sebagai int32 (0xFFFFFFFF/0x80000000 tercatat negatif).
// - GetOSWPerformanceTime: OS_TimeAccurate queue 0/2.25/
//   0.5/0.0000009 (truncasi ke 0)/negatif/NaN -> 0,
//   1e20/inf -> saturasi UINT64_MAX (fcvtzu).
// - CCurrentVehicle::Process: flag bInVehicle mati ->
//   pCurrentVehicle=null + SetVehicleName(null) tanpa
//   CText::Get; flag hidup + kendaraan -> model index 3,
//   Get(TheText,"SULTAN")->GXT, SetVehicleName(GXT),
//   pCurrentVehicle=kendaraan; flag hidup + m_pMyVehicle
//   null (quirk) -> null; PlayerInFocus=1 -> ped2 stride
//   0x1D8, kendaraan2, index 5, "BANSHEE".
// - IsPinchZooming: widget null -> false tanpa sink;
//   sentuh 0/1 -> false + reset bZooming; sentuh queue
//   2 lalu 1 -> false di cek kedua tanpa jarak; zoom-out
//   (width 1000, ambang 5): frame pertama delta 0 false,
//   delta 10 true, delta 2 false, delta == ambang false;
//   zoom-in (width 2000, ambang -10): delta -15 true,
//   delta -5 false, delta == ambang false; width negatif
//   membalik tanda ambang (quirk).
// - WriteDirFile: m_number 3 -> bytes 96, written 96 ->
//   true; m_number 0 -> bytes 0 true; written 63/65 dari
//   64 -> false; m_number -1 -> bytes -32 (shift uint32),
//   written -32 -> true; handle/close diteruskan.
// - ReadDirFile: count 0 -> m_number utuh, tanpa record;
//   count 2 append sesudah 1 entri lama (m_number 1->3,
//   record pola masuk buffer lewat AddItem asli); penuh
//   (m_number==m_size) -> puts perekam, entri tak masuk;
//   ident dibaca ReadBytes, count/record OS_FileRead.
// - OSWOpenFile: ':' di awal/tengah/akhir nama -> nama
//   utuh tanpa prefix ms_dirName; tanpa ':' -> prefix
//   "PREFIX/" ditempel; nama kosong -> prefix saja;
//   ms_dirName kosong -> nama saja; area/access/return
//   error/*file diteruskan apa adanya.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-14 sink + 7 global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <limits>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave61 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) { return std::to_string(v); }
std::string fnum(float v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.9g", (double)v);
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
    kPedFlagByte = 0x585,   // CPed m_nPedFlags byte bInVehicle
    kPedMyVehicle = 0x708,  // CPed::m_pMyVehicle
    kVehModelIndex = 0x32,  // CEntity::m_nModelIndex (int16)
    kInfoGameName = 0x62,   // CVehicleModelInfo::m_gameName[8]
    kPlayersStride = 0x1D8, // CPlayerInfo stride
    kRsWidth = 0x08,        // RsGlobal width (int32)
    kDirPtr = 0x00,         // CDirectory::m_pDirInfo
    kDirSize = 0x08,        // CDirectory::m_size
    kDirNumber = 0x0C,      // CDirectory::m_number
    kEntrySize = 0x20,      // DirectoryInfo size
};

struct Fixture {
    alignas(16) unsigned char ped[0x800];
    alignas(16) unsigned char ped2[0x800];
    alignas(16) unsigned char vehicle[0x80];
    alignas(16) unsigned char vehicle2[0x80];
    alignas(16) unsigned char info[0x80];
    alignas(16) unsigned char info2[0x80];
    alignas(16) unsigned char players[2 * 0x1D8];
    alignas(16) unsigned char current[0x08];
    alignas(16) unsigned char theText[0x100];
    alignas(16) unsigned char gxt[0x40];
    void* modelPtrs[16];
    void* widgets[176];
    alignas(16) unsigned char widget[0x40];
    void* vtable[8];
    alignas(16) unsigned char rsGlobal[0x40];
    alignas(16) unsigned char dir[0x18];
    alignas(16) unsigned char entries[4 * 0x20];
    char dirName[128];
    void* fileOut = nullptr;
    uint8_t playerInFocus = 0;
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
        {F.ped, sizeof F.ped, "PED"},
        {F.ped2, sizeof F.ped2, "PED2"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.vehicle2, sizeof F.vehicle2, "VEHICLE2"},
        {F.info, sizeof F.info, "INFO"},
        {F.info2, sizeof F.info2, "INFO2"},
        {F.players, sizeof F.players, "PLAYERS"},
        {F.current, sizeof F.current, "CURRENT"},
        {F.theText, sizeof F.theText, "THETEXT"},
        {F.gxt, sizeof F.gxt, "GXT"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {reinterpret_cast<const unsigned char*>(F.widgets),
         sizeof F.widgets, "WIDGETS"},
        {F.widget, sizeof F.widget, "WIDGET"},
        {F.rsGlobal, sizeof F.rsGlobal, "RSGLOBAL"},
        {F.dir, sizeof F.dir, "DIR"},
        {F.entries, sizeof F.entries, "ENTRIES"},
        {reinterpret_cast<const unsigned char*>(F.dirName),
         sizeof F.dirName, "DIRNAME"},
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
std::string tagStr(const char* s) {
    if (!s) return "null";
    return std::string("\"") + s + "\"";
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
struct DQueue {
    std::vector<double> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<double> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    double next(double def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct FQueue {
    std::vector<float> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<float> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    float next(float def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue rsTimer;      // uint32 mentah
    DQueue osTime;      // double detik
    Queue pointerState;
    Queue touches;
    FQueue dist;
    Queue handle;       // handle file (u64 kecil)
    Queue written;
    Queue closeRet;
    Queue fileError;
    Queue filePick;     // 0=null, 1=GXT
    int32_t readCount = 0;
    int recordIdx = 0;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

// ---------------------------------------------------------- perekam
uint32_t rec_RsTimer() {
    std::string mark;
    long long ret = g_pre.rsTimer.next(0, mark);
    out("RsTimer()->" + unum((uint32_t)ret) + mark);
    return (uint32_t)ret;
}
double rec_OS_TimeAccurate() {
    std::string mark;
    double ret = g_pre.osTime.next(0.0, mark);
    uint64_t bits;
    std::memcpy(&bits, &ret, sizeof bits);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx",
                  (unsigned long long)bits);
    out(std::string("OS_TimeAccurate()->bits=") + buf + mark);
    return ret;
}
int32_t rec_PointerGetButton(int32_t a, int32_t b) {
    std::string mark;
    long long ret = g_pre.pointerState.next(0, mark);
    out("LIB_PointerGetButton(" + num(a) + "," + num(b) + ")->" +
        num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_GetNumTouches() {
    std::string mark;
    long long ret = g_pre.touches.next(0, mark);
    out("CTouchInterface::GetNumTouches()->" + num(ret) + mark);
    return (int32_t)ret;
}
float rec_WidgetDist(void* widget) {
    std::string mark;
    float ret = g_pre.dist.next(0.0f, mark);
    out("widgetVtable6(" + tagPtr(widget) + ")->" + fnum(ret) +
        mark);
    return ret;
}
void* rec_TextGet(void* self, const char* name) {
    void* ret = g_fix[g_side].gxt;
    out("CText::Get(" + tagPtr(self) + "," + tagStr(name) +
        ")->" + tagPtr(ret));
    return ret;
}
void rec_SetVehicleName(void* name) {
    out("CHud::SetVehicleName(" + tagPtr(name) + ")");
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    std::string mark;
    long long ret = g_pre.handle.next(0, mark);
    out("CFileMgr::OpenFile(" + tagStr(name) + "," + tagStr(mode) +
        ")->" + num(ret) + mark);
    return (uint64_t)ret;
}
uint64_t rec_OpenFileForWriting(const char* name) {
    std::string mark;
    long long ret = g_pre.handle.next(0, mark);
    out("CFileMgr::OpenFileForWriting(" + tagStr(name) + ")->" +
        num(ret) + mark);
    return (uint64_t)ret;
}
int32_t rec_ReadBytes(uint64_t file, char* buf, int32_t size) {
    if (buf && size >= 4) std::memcpy(buf, "DIR!", 4);
    out("CFileMgr::ReadBytes(" + unum(file) + ",buf," + num(size) +
        ")->ident=DIR!");
    return size;
}
int32_t rec_OS_FileRead(void* file, void* data, int32_t size) {
    uintptr_t handle = reinterpret_cast<uintptr_t>(file);
    if (size == 4 && data) {
        int32_t count = g_pre.readCount;
        std::memcpy(data, &count, sizeof count);
        out("OS_FileRead(" + unum(handle) + ",count,4)->count=" +
            num(count));
        return size;
    }
    if (size == kEntrySize && data) {
        int idx = g_pre.recordIdx++;
        unsigned char* rec = static_cast<unsigned char*>(data);
        std::memset(rec, 0, kEntrySize);
        wr<uint32_t>(rec, 0x00, (uint32_t)(1000 + idx * 7));
        wr<uint16_t>(rec, 0x04, (uint16_t)(10 + idx));
        wr<uint16_t>(rec, 0x06, (uint16_t)(20 + idx));
        char name[24];
        std::snprintf(name, sizeof name, "entry%d", idx);
        std::memcpy(rec + 0x08, name, std::strlen(name) + 1);
        out("OS_FileRead(" + unum(handle) + ",record,32)->" +
            std::string(name));
        return size;
    }
    out("OS_FileRead(" + unum(handle) + ",data," + num(size) +
        ")->size");
    return size;
}
int32_t rec_Write(uint64_t file, char* buf, int32_t size) {
    std::string mark;
    long long ret = g_pre.written.next(0, mark);
    out("CFileMgr::Write(" + unum(file) + "," + tagPtr(buf) + "," +
        num(size) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_CloseFile(uint64_t file) {
    std::string mark;
    long long ret = g_pre.closeRet.next(0, mark);
    out("CFileMgr::CloseFile(" + unum(file) + ")->" + num(ret) +
        mark);
    return (int32_t)ret;
}
int32_t rec_puts(const char* s) {
    out("puts(" + tagStr(s) + ")");
    return 0;
}
int32_t rec_OS_FileOpen(int32_t area, void** file, const char* name,
                        int32_t access) {
    std::string mark, mark2;
    long long pick = g_pre.filePick.next(0, mark);
    long long ret = g_pre.fileError.next(0, mark2);
    void* handle = pick == 1 ? (void*)g_fix[g_side].gxt : nullptr;
    if (file) *file = handle;
    out("OS_FileOpen(" + num(area) + ",file," + tagStr(name) + "," +
        num(access) + ")->" + num(ret) + mark2 +
        " file=" + tagPtr(handle) + mark);
    return (int32_t)ret;
}

void seedEntry(Fixture& F, int i, uint32_t posn, const char* name) {
    unsigned char* e = F.entries + i * kEntrySize;
    std::memset(e, 0, kEntrySize);
    wr<uint32_t>(e, 0x00, posn);
    wr<uint16_t>(e, 0x04, (uint16_t)(30 + i));
    wr<uint16_t>(e, 0x06, (uint16_t)(40 + i));
    std::memcpy(e + 0x08, name, std::strlen(name) + 1);
}
void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.fileOut = nullptr;
    F.playerInFocus = 0;
    // Players/ped/kendaraan/modelinfo
    wr<void*>(F.players, 0, F.ped);
    wr<void*>(F.players, kPlayersStride, F.ped2);
    wr<uint8_t>(F.ped, kPedFlagByte, 0);
    wr<void*>(F.ped, kPedMyVehicle, F.vehicle);
    wr<uint8_t>(F.ped2, kPedFlagByte, 1);
    wr<void*>(F.ped2, kPedMyVehicle, F.vehicle2);
    wr<int16_t>(F.vehicle, kVehModelIndex, 3);
    wr<int16_t>(F.vehicle2, kVehModelIndex, 5);
    std::memset(F.info + kInfoGameName, 0, 8);
    std::memcpy(F.info + kInfoGameName, "SULTAN", 7);
    std::memset(F.info2 + kInfoGameName, 0, 8);
    std::memcpy(F.info2 + kInfoGameName, "BANSHEE", 8);
    for (int i = 0; i < 16; ++i) F.modelPtrs[i] = nullptr;
    F.modelPtrs[3] = F.info;
    F.modelPtrs[5] = F.info2;
    wr<void*>(F.current, 0, F.vehicle2); // sentinel lama
    // Pinch: widget[175] + vtable slot 6 + RsGlobal width
    for (int i = 0; i < 176; ++i) F.widgets[i] = nullptr;
    F.widgets[175] = F.widget;
    for (int i = 0; i < 8; ++i) F.vtable[i] = nullptr;
    F.vtable[6] = reinterpret_cast<void*>(&rec_WidgetDist);
    wr<void*>(F.widget, 0, F.vtable);
    wr<int32_t>(F.rsGlobal, kRsWidth, 1000);
    // CDirectory: 1 entri lama, kapasitas 4
    wr<void*>(F.dir, kDirPtr, F.entries);
    wr<int32_t>(F.dir, kDirSize, 4);
    wr<int32_t>(F.dir, kDirNumber, 1);
    seedEntry(F, 0, 500, "old0");
    seedEntry(F, 1, 501, "old1");
    seedEntry(F, 2, 502, "old2");
    seedEntry(F, 3, 503, "old3");
    std::memset(F.dirName, 0, sizeof F.dirName);
    std::memcpy(F.dirName, "PREFIX/", 8);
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

constexpr uint32_t kM_milli = 1u << 0;
constexpr uint32_t kM_pointer = 1u << 1;
constexpr uint32_t kM_oswPerf = 1u << 2;
constexpr uint32_t kM_current = 1u << 3;
constexpr uint32_t kM_pinch = 1u << 4;
constexpr uint32_t kM_dirWrite = 1u << 5;
constexpr uint32_t kM_dirRead = 1u << 6;
constexpr uint32_t kM_oswOpen = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Z7RsTimerv", reinterpret_cast<void*>(&rec_RsTimer), kM_milli},
    {"_Z20LIB_PointerGetButtonii",
     reinterpret_cast<void*>(&rec_PointerGetButton), kM_pointer},
    {"_Z15OS_TimeAccuratev",
     reinterpret_cast<void*>(&rec_OS_TimeAccurate), kM_oswPerf},
    {"_ZN5CText3GetEPKc", reinterpret_cast<void*>(&rec_TextGet),
     kM_current},
    {"_ZN4CHud14SetVehicleNameEPt",
     reinterpret_cast<void*>(&rec_SetVehicleName), kM_current},
    {"_ZN15CTouchInterface13GetNumTouchesEv",
     reinterpret_cast<void*>(&rec_GetNumTouches), kM_pinch},
    {"_ZN8CFileMgr18OpenFileForWritingEPKc",
     reinterpret_cast<void*>(&rec_OpenFileForWriting), kM_dirWrite},
    {"_ZN8CFileMgr5WriteEyPci", reinterpret_cast<void*>(&rec_Write),
     kM_dirWrite},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_dirRead},
    {"_ZN8CFileMgr9ReadBytesEyPci",
     reinterpret_cast<void*>(&rec_ReadBytes), kM_dirRead},
    {"_Z11OS_FileReadPvS_i", reinterpret_cast<void*>(&rec_OS_FileRead),
     kM_dirRead},
    {"puts", reinterpret_cast<void*>(&rec_puts), kM_dirRead},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_CloseFile),
     kM_dirWrite | kM_dirRead},
    {"_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType",
     reinterpret_cast<void*>(&rec_OS_FileOpen), kM_oswOpen},
};

struct DataSlot {
    const char* name;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"_ZN6CWorld7PlayersE", {g_fix[0].players, g_fix[1].players},
     kM_current},
    {"_ZN6CWorld13PlayerInFocusE",
     {&g_fix[0].playerInFocus, &g_fix[1].playerInFocus}, kM_current},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE",
     {g_fix[0].modelPtrs, g_fix[1].modelPtrs}, kM_current},
    {"TheText", {g_fix[0].theText, g_fix[1].theText}, kM_current},
    {"_ZN15CTouchInterface10m_pWidgetsE",
     {g_fix[0].widgets, g_fix[1].widgets}, kM_pinch},
    {"RsGlobal", {g_fix[0].rsGlobal, g_fix[1].rsGlobal}, kM_pinch},
    {"_ZN8CFileMgr10ms_dirNameE",
     {g_fix[0].dirName, g_fix[1].dirName}, kM_oswOpen},
};

using U64Fn = uint64_t (*)();
using PointerFn = bool (*)(uint32_t, uint32_t);
using CurrentFn = void (*)(void*);
using PinchFn = bool (*)(bool);
using DirWriteFn = bool (*)(void*, const char*);
using DirReadFn = void (*)(void*, const char*);
using OswOpenFn = int32_t (*)(int32_t, void**, const char*, int32_t);
struct Fns {
    U64Fn milli[2];
    PointerFn pointerDown[2];
    U64Fn oswPerf[2];
    CurrentFn current[2];
    PinchFn pinch[2];
    DirWriteFn dirWrite[2];
    DirReadFn dirRead[2];
    OswOpenFn oswOpen[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_Z18GetMillisecondTimev", f.milli[0], f.milli[1]) ||
        !c.pair("_Z13IsPointerDownjj", f.pointerDown[0],
                f.pointerDown[1]) ||
        !c.pair("_Z21GetOSWPerformanceTimev", f.oswPerf[0],
                f.oswPerf[1]) ||
        !c.pair("_ZN15CCurrentVehicle7ProcessEv", f.current[0],
                f.current[1]) ||
        !c.pair("_Z14IsPinchZoomingb", f.pinch[0], f.pinch[1]) ||
        !c.pair("_ZN10CDirectory12WriteDirFileEPKc", f.dirWrite[0],
                f.dirWrite[1]) ||
        !c.pair("_ZN10CDirectory11ReadDirFileEPKc", f.dirRead[0],
                f.dirRead[1]) ||
        !c.pair("_Z11OSWOpenFile14OSFileDataAreaPPvPKc16OSFileAccessType",
                f.oswOpen[0], f.oswOpen[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.milli[side]);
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
            c.check(found, (std::string("w61 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.name)
                               .c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + d.name,
                           d.value[side], found);
            patchSlots(side, d.name, d.value[side], found);
            c.check(found, (std::string("w61 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.name)
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w61 GOT patch sink+global noclass core");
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

std::string currentState(int side) {
    Fixture& F = g_fix[side];
    return "state(pCurrent=" + tagPtr(rd<void*>(F.current, 0)) +
           ",focus=" + num(F.playerInFocus) + ")";
}
std::string dirState(int side) {
    Fixture& F = g_fix[side];
    std::string s = "state(dirNumber=" +
                    num(rd<int32_t>(F.dir, kDirNumber)) +
                    ",dirSize=" + num(rd<int32_t>(F.dir, kDirSize)) +
                    ",entries=[";
    for (int i = 0; i < 4; ++i) {
        const unsigned char* e = F.entries + i * kEntrySize;
        if (i) s += ",";
        s += std::string(reinterpret_cast<const char*>(e + 0x08)) +
             "@" + num(rd<uint32_t>(e, 0x00));
    }
    return s + "])";
}

} // namespace wave61

// ------------------------------------------------------------- cases
DT_TEST(wave61, w61_milli_time, "_Z18GetMillisecondTimev") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_milli)) return;
    script(c,
           {"RsTimer()->0", "ret=0", "RsTimer()->4294967295",
            "ret=4294967295"},
           {"ret=18446744073709551615"}, "w61 milli zero-extend",
           [&](int side) {
               g_pre.rsTimer.set({0, 1, 0x7FFFFFFFLL, 0x80000000LL,
                                  0xFFFFFFFFLL});
               for (int i = 0; i < 5; ++i)
                   out("ret=" + unum(f.milli[side]()));
           });
}

DT_TEST(wave61, w61_pointer_down, "_Z13IsPointerDownjj") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_pointer)) return;
    script(c,
           {"LIB_PointerGetButton(0,0)->2", "ret=1",
            "LIB_PointerGetButton(3,7)->3"},
           {}, "w61 pointer down", [&](int side) {
               g_pre.pointerState.set({2, 3});
               out("ret=" + num(f.pointerDown[side](0, 0)));
               out("ret=" + num(f.pointerDown[side](3, 7)));
           });
    script(c,
           {"LIB_PointerGetButton(-1,-2147483648)->-1", "ret=0"},
           {"ret=1"}, "w61 pointer up + cast argumen",
           [&](int side) {
               g_pre.pointerState.set({0, 1, 4, 5, -1, -2});
               const uint32_t args[][2] = {
                   {0, 1}, {2, 3}, {4, 5},
                   {6, 7}, {0xFFFFFFFFu, 0x80000000u}, {9, 9}};
               for (auto& a : args)
                   out("ret=" + num(f.pointerDown[side](a[0], a[1])));
           });
}

DT_TEST(wave61, w61_osw_perf, "_Z21GetOSWPerformanceTimev") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_oswPerf)) return;
    script(c,
           {"ret=2250000", "ret=500000", "ret=0"},
           {"ret=18446744073709551615"}, "w61 osw perf normal",
           [&](int side) {
               g_pre.osTime.set({0.0, 2.25, 0.5, 0.0000009});
               for (int i = 0; i < 4; ++i)
                   out("ret=" + unum(f.oswPerf[side]()));
           });
    script(c,
           {"ret=0", "ret=18446744073709551615"},
           {}, "w61 osw perf negatif/nan/saturasi",
           [&](int side) {
               g_pre.osTime.set(
                   {-2.5, std::numeric_limits<double>::quiet_NaN(),
                    1e20, std::numeric_limits<double>::infinity()});
               for (int i = 0; i < 4; ++i)
                   out("ret=" + unum(f.oswPerf[side]()));
           });
}

DT_TEST(wave61, w61_current_veh,
        "_ZN15CCurrentVehicle7ProcessEv") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_current)) return;
    script(c,
           {"CHud::SetVehicleName(null)", "pCurrent=null"},
           {"CText::Get"}, "w61 current flag mati",
           [&](int side) {
               f.current[side](g_fix[side].current);
               out(currentState(side));
           });
    script(c,
           {"CText::Get(THETEXT,\"SULTAN\")->GXT",
            "CHud::SetVehicleName(GXT)", "pCurrent=VEHICLE"},
           {}, "w61 current kendaraan", [&](int side) {
               wr<uint8_t>(g_fix[side].ped, kPedFlagByte, 1);
               f.current[side](g_fix[side].current);
               out(currentState(side));
           });
    script(c,
           {"CHud::SetVehicleName(null)", "pCurrent=null"},
           {"CText::Get"}, "w61 current flag hidup kendaraan null",
           [&](int side) {
               wr<uint8_t>(g_fix[side].ped, kPedFlagByte, 1);
               wr<void*>(g_fix[side].ped, kPedMyVehicle, nullptr);
               f.current[side](g_fix[side].current);
               out(currentState(side));
           });
    script(c,
           {"CText::Get(THETEXT,\"BANSHEE\")->GXT",
            "pCurrent=VEHICLE2", "focus=1"},
           {"SULTAN"}, "w61 current focus 1", [&](int side) {
               g_fix[side].playerInFocus = 1;
               f.current[side](g_fix[side].current);
               out(currentState(side));
           });
}

DT_TEST(wave61, w61_pinch, "_Z14IsPinchZoomingb") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_pinch)) return;
    // Tiap skrip mulai reset sentuh<=1 agar statik bZooming
    // kedua sisi sinkron (lihat header).
    auto resetPinch = [&](int side) {
        g_pre.touches.set({0});
        out("reset=" + num(f.pinch[side](false)));
    };
    script(c, {"reset=0", "ret=0"},
           {"GetNumTouches()->2", "widgetVtable6"},
           "w61 pinch widget null + sentuh kurang",
           [&](int side) {
               g_fix[side].widgets[175] = nullptr;
               g_pre.touches.set({2, 2});
               out("ret=" + num(f.pinch[side](false)));
               g_fix[side].widgets[175] = g_fix[side].widget;
               resetPinch(side);
               g_pre.touches.set({1});
               out("ret=" + num(f.pinch[side](true)));
           });
    script(c, {"reset=0", "ret=0"},
           {"widgetVtable6"}, "w61 pinch sentuh 2 lalu 1",
           [&](int side) {
               resetPinch(side);
               g_pre.touches.set({2, 1});
               out("ret=" + num(f.pinch[side](false)));
           });
    script(c,
           {"widgetVtable6(WIDGET)->100", "ret=0", "ret=1"},
           {}, "w61 pinch zoom-out", [&](int side) {
               resetPinch(side);
               // width 1000, ambang 5: delta 0/10/2/5(==)
               g_pre.touches.set({2, 2, 2, 2, 2, 2, 2, 2});
               g_pre.dist.set({100.0f, 90.0f, 88.0f, 85.0f});
               for (int i = 0; i < 4; ++i)
                   out("ret=" + num(f.pinch[side](false)));
           });
    script(c,
           {"widgetVtable6(WIDGET)->50", "ret=1"},
           {}, "w61 pinch zoom-in", [&](int side) {
               resetPinch(side);
               wr<int32_t>(g_fix[side].rsGlobal, kRsWidth, 2000);
               // ambang -10: delta 0/-15/-5/-10(==)
               g_pre.touches.set({2, 2, 2, 2, 2, 2, 2, 2});
               g_pre.dist.set({50.0f, 65.0f, 70.0f, 75.0f});
               for (int i = 0; i < 4; ++i)
                   out("ret=" + num(f.pinch[side](true)));
           });
    script(c, {"ret=1"}, {}, "w61 pinch width negatif",
           [&](int side) {
               resetPinch(side);
               wr<int32_t>(g_fix[side].rsGlobal, kRsWidth, -1000);
               // zoom-out ambang -5: delta 0 lalu 2 > -5
               g_pre.touches.set({2, 2, 2, 2});
               g_pre.dist.set({100.0f, 98.0f});
               out("ret=" + num(f.pinch[side](false)));
               out("ret=" + num(f.pinch[side](false)));
           });
}

DT_TEST(wave61, w61_dir_write,
        "_ZN10CDirectory12WriteDirFileEPKc") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_dirWrite)) return;
    script(c,
           {"CFileMgr::OpenFileForWriting(\"out.dir\")->4660",
            "CFileMgr::Write(4660,ENTRIES,96)->96",
            "CFileMgr::CloseFile(4660)->0", "ret=1"},
           {}, "w61 dir write penuh", [&](int side) {
               wr<int32_t>(g_fix[side].dir, kDirNumber, 3);
               g_pre.handle.set({4660});
               g_pre.written.set({96});
               g_pre.closeRet.set({0});
               out("ret=" +
                   num(f.dirWrite[side](g_fix[side].dir, "out.dir")));
               out(dirState(side));
           });
    script(c,
           {"CFileMgr::Write(7,ENTRIES,0)->0", "ret=1"},
           {}, "w61 dir write kosong", [&](int side) {
               wr<int32_t>(g_fix[side].dir, kDirNumber, 0);
               g_pre.handle.set({7});
               g_pre.written.set({0});
               g_pre.closeRet.set({1});
               out("ret=" +
                   num(f.dirWrite[side](g_fix[side].dir, "e.dir")));
               out(dirState(side));
           });
    script(c,
           {"CFileMgr::Write(8,ENTRIES,64)->63", "ret=0"},
           {"ret=1"}, "w61 dir write kurang/lebih",
           [&](int side) {
               wr<int32_t>(g_fix[side].dir, kDirNumber, 2);
               g_pre.handle.set({8, 9});
               g_pre.written.set({63, 65});
               g_pre.closeRet.set({0, 0});
               out("ret=" +
                   num(f.dirWrite[side](g_fix[side].dir, "a.dir")));
               out("ret=" +
                   num(f.dirWrite[side](g_fix[side].dir, "b.dir")));
               out(dirState(side));
           });
    script(c,
           {"CFileMgr::Write(10,ENTRIES,-32)->-32", "ret=1"},
           {}, "w61 dir write number negatif", [&](int side) {
               wr<int32_t>(g_fix[side].dir, kDirNumber, -1);
               g_pre.handle.set({10});
               g_pre.written.set({-32});
               g_pre.closeRet.set({0});
               out("ret=" +
                   num(f.dirWrite[side](g_fix[side].dir, "n.dir")));
               out(dirState(side));
           });
}

DT_TEST(wave61, w61_dir_read, "_ZN10CDirectory11ReadDirFileEPKc") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_dirRead)) return;
    script(c,
           {"CFileMgr::OpenFile(\"in.dir\",\"rb\")->4660",
            "CFileMgr::ReadBytes(4660,buf,4)->ident=DIR!",
            "OS_FileRead(4660,count,4)->count=0",
            "CFileMgr::CloseFile(4660)->0", "dirNumber=1"},
           {"record", "puts"}, "w61 dir read count nol",
           [&](int side) {
               g_pre.handle.set({4660});
               g_pre.readCount = 0;
               g_pre.closeRet.set({0});
               f.dirRead[side](g_fix[side].dir, "in.dir");
               out(dirState(side));
           });
    script(c,
           {"OS_FileRead(4661,count,4)->count=2",
            "OS_FileRead(4661,record,32)->entry0",
            "OS_FileRead(4661,record,32)->entry1",
            "dirNumber=3", "old0@500,entry0@1000,entry1@1007"},
           {"puts"}, "w61 dir read append dua",
           [&](int side) {
               g_pre.handle.set({4661});
               g_pre.readCount = 2;
               g_pre.closeRet.set({0});
               f.dirRead[side](g_fix[side].dir, "in.dir");
               out(dirState(side));
           });
    script(c,
           {"puts(\"Too many objects without modelinfo "
            "structures\")",
            "dirNumber=2"},
           {"entry0@1000"}, "w61 dir read penuh",
           [&](int side) {
               wr<int32_t>(g_fix[side].dir, kDirSize, 2);
               wr<int32_t>(g_fix[side].dir, kDirNumber, 2);
               g_pre.handle.set({4662});
               g_pre.readCount = 1;
               g_pre.closeRet.set({0});
               f.dirRead[side](g_fix[side].dir, "in.dir");
               out(dirState(side));
           });
}

DT_TEST(wave61, w61_osw_open,
        "_Z11OSWOpenFile14OSFileDataAreaPPvPKc16OSFileAccessType") {
    using namespace wave61;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_oswOpen)) return;
    auto run = [&](int side, int32_t area, const char* name,
                   int32_t access) {
        g_fix[side].fileOut = g_fix[side].vehicle;
        int32_t ret = f.oswOpen[side](area, &g_fix[side].fileOut,
                                      name, access);
        out("ret=" + num(ret) +
            " fileOut=" + tagPtr(g_fix[side].fileOut));
    };
    script(c,
           {"OS_FileOpen(1,file,\"PREFIX/models/x.dat\",2)->0",
            "file=GXT", "ret=0 fileOut=GXT"},
           {}, "w61 osw open prefix", [&](int side) {
               g_pre.filePick.set({1});
               g_pre.fileError.set({0});
               run(side, 1, "models/x.dat", 2);
           });
    script(c,
           {"OS_FileOpen(0,file,\"C:\\game\\x.dat\",1)->3",
            "OS_FileOpen(0,file,\":x\",1)",
            "OS_FileOpen(0,file,\"x:\",1)",
            "OS_FileOpen(0,file,\"data:x\",1)"},
           {"PREFIX"}, "w61 osw open colon bypass",
           [&](int side) {
               g_pre.filePick.set({0, 0, 0, 0});
               g_pre.fileError.set({3, 3, 3, 3});
               run(side, 0, "C:\\game\\x.dat", 1);
               run(side, 0, ":x", 1);
               run(side, 0, "x:", 1);
               run(side, 0, "data:x", 1);
           });
    script(c,
           {"OS_FileOpen(-1,file,\"PREFIX/\",-2)->-1",
            "ret=-1 fileOut=null"},
           {}, "w61 osw open nama kosong enum negatif",
           [&](int side) {
               g_pre.filePick.set({0});
               g_pre.fileError.set({-1});
               run(side, -1, "", -2);
           });
    script(c,
           {"OS_FileOpen(2,file,\"y.dat\",0)->0"},
           {"PREFIX"}, "w61 osw open dir kosong",
           [&](int side) {
               g_fix[side].dirName[0] = '\0';
               g_pre.filePick.set({1});
               g_pre.fileError.set({0});
               run(side, 2, "y.dat", 0);
           });
}
