// Differential A/B wave 59: upgrade parsial gelombang 29 --
// cluster Models sisa non-Vehicle/Clump/Ped (8 simbol,
// 1.104 byte: CDamageAtomicModelInfo::SetDamagedAtomic/
// CModelInfoAccelerator::EndOfLoadPhase/
// AttachAtomicsFromListCB/CModelInfoAccelerator::End/
// CWeaponModelInfo::SetClump/
// CModelInfoAccelerator::GetModelInfoIdFile/
// CModelInfoAccelerator::Begin/
// CAtomicModelInfo::SetAtomic).
// HEAD 6e6940c (wave58), verified 12.636/18.265.
//
// Asal parsial: proposals/fclass/models.md +
// proposals/library2/09-models-sisa.md memberi kedelapan
// simbol ini kelas parsial (B) (pohon RwFrame/clump/
// material RW + plugin offset atau TXD/file). Alasan itu
// gugur dengan perekam GOT pola wave37-58: 22 sink
// diganti perekam preset/queue lewat slot GOT di kedua
// DSO (kandidat nama mangled ledger + awalan "rev_"
// untuk sisi rev; semua slot yang ditemukan dipatch),
// dan 2 global data (g2dEffectPluginOffset int32,
// gModelInfoAccelerator) dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi. Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Tidak ada
// clump/atomic/frame/TXD/file hidup: semua yang
// disentuh badan adalah log perekam + storage
// fabrikasi (info 0x58 + vtable fabrikasi slot 15
// GetAnimFileIndex perekam queue, atomic/other/clump/
// clump2/frame/geometry/geometry2/plugin/plugin2/
// morph, accelerator + global accelerator 0x20, array
// id 0xA08C byte, daftar cursor Attach). Panggilan self
// yang badannya sudah terverifikasi TIDAK dipatch dan
// dijalankan sungguhan di kedua sisi dengan sink-nya
// terperekam: AllocModelInfoIds/FreeModelInfoIds dari
// GetModelInfoIdFile/EndOfLoadPhase, GetModelInfoIdFile
// dari Begin, EndOfLoadPhase global dari End -- jadi
// orkestrasi self itu teramati dari log sink + state,
// bukan hanya label. Callback/data tak-terklaim
// (CClumpModelInfo::SetAtomicRendererCB sebagai
// callback, CVisibilityPlugins::RenderWeaponCB sebagai
// data RpClumpForAllAtomics) TIDAK dijalankan perekam:
// identitasnya terbukti dari label alamat pair kedua
// sisi pada argumen perekam. Semantik perekam yang
// memutasi dinyatakan eksplisit: OS_FileRead mengisi
// array id dengan pola uint16[i]=i*7+3, operator new[]
// mengembalikan buffer array fabrikasi yang sama,
// operator delete[] hanya mencatat; perekam lain hanya
// mencatat + mengembalikan preset (pipeline attached
// queue, anim index queue, handle file queue, frame/
// atomic gunflash ada/absen). Perilaku di seberang sink
// (pipeline RW, TXD/anim refcount, traversal clump,
// file sungguhan, alokasi heap sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-58 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader/EmuShader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl, RQES2,
// CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal (termasuk CClumpModelInfo Fill/Find/
// GetFrame* + SetAtomicPipeCB/SetHierarchyForSkinAtomic
// di subsistem Models yang sama -- cluster ini bukan
// itu: dispatch satu atomic/clump + file accelerator,
// tanpa traversal), CustomBuilding (sebagai klaim; di
// sini hanya sink perekam IsCBPC/AtomicSetup),
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// (termasuk 9 D0 Models 4 byte), CRope, CCollision,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Events/Main/
// Entity/Renderer/World, HandObject/PedModelInfo
// (termasuk CPedModelInfo::SetClump 100 +
// FindPedFrameFromNameCB 112 di Models)/ClumpLoad/
// Roadsign/MobileMenu, nested Init, loader
// Init_overlay, sisa CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo besar (subset berikutnya
// 8/1.296), LoadPathSplines, subset mahal CWeapon/
// CShadows/CPhysical/CAEVehicleAudioEntity.
// Pembanding termurah dinilai ulang dari ledger:
// subset 8 simbol terkecil per class (>=8 sisa, tanpa
// D0, di luar daftar hindari) berikutnya adalah
// CAERadioTrackManager 8/5.212 yang badannya besar per
// simbol -- semua class di antaranya daftar hindari
// (CPostEffects 440, CClumpModelInfo 576,
// CAEAudioHardware 752, CStreaming 760, CFileLoader
// 924, CWaterLevel 960, CObject 1.028, CPlayerInfo
// 1.064, CEntity 1.180, InteriorGroup_c 1.240,
// Interior_c 1.280, CVehicleModelInfo 1.296,
// OALSource 1.324, CGlass 1.376, CRenderer 1.432,
// CEventHandler 1.612, CWorld 1.720, EmuShader 1.764,
// CWeapon 1.880, CCollision 2.108, CCarCtrl 2.380,
// TextureDatabaseRuntime 2.484, CPlantMgr 2.524,
// CShadowCamera 2.552, CAEPedSpeech 2.940,
// C3dMarkers 3.048, CShadows 3.428, CPhysical 4.180,
// CAEVehicleAudioEntity 4.288, CCamera 4.568, CCam
// 9.636, CClouds 10.488). Preseden wave50 menggabungan
// cluster kecil: di subsistem Models, 8 simbol
// non-D0 termurah di luar Vehicle/Clump/Ped adalah
// cluster ini 8/1.104 (92+92+116+124+124+136+156+264),
// satu slice proposal yang sama (fclass/models +
// library2/09), jauh di bawah CAERadioTrackManager.
// Sisa Models yang TIDAK diambil: traversal
// CClumpModelInfo, CPedModelInfo skin/SetClump, sisa
// CVehicleModelInfo, D0 -- gelombang berikutnya.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.778 baris / 1.754 nama unik,
// klaim qualified hanya menutup baris alamatnya;
// sesudah file ini 1.770 baris / 1.746 nama), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w59_set_damaged
//     CDamageAtomicModelInfo::SetDamagedAtomic
//       0x45B164
//   w59_end_of_load
//     CModelInfoAccelerator::EndOfLoadPhase 0x45D2AC
//   w59_attach_list
//     AttachAtomicsFromListCB 0x45D798
//   w59_accel_end
//     CModelInfoAccelerator::End 0x45D498
//   w59_weapon_set_clump
//     CWeaponModelInfo::SetClump 0x460BA0
//   w59_accel_id_file
//     CModelInfoAccelerator::GetModelInfoIdFile
//       0x45D1F4
//   w59_accel_begin
//     CModelInfoAccelerator::Begin 0x45D3FC
//   w59_set_atomic
//     CAtomicModelInfo::SetAtomic 0x45AA6C
//
// Cakupan cabang:
// - SetDamagedAtomic: m_pDamageAtomic=atomic selalu;
//   CBPC attached -> AtomicSetup saja; CBPC tidak +
//   CCPC attached -> SetCustomFX(atomic,null); keduanya
//   tidak -> tanpa sink pipeline.
// - EndOfLoadPhase: fileFound false + handle ->
//   OpenFileForWriting -> Write(array,0xA08C,isi
//   checksum) -> CloseFile -> delete[] -> array null;
//   fileFound true -> tanpa file, tetap delete[]+null;
//   handle 0 -> tanpa Write/Close, tetap delete[]+null.
// - AttachAtomicsFromListCB: other dari cursor daftar,
//   RpAtomicSetFrame(other,frame atomic) ->
//   RpClumpRemoveAtomic(clump other,other) ->
//   RpClumpAddAtomic(clump atomic,other), cursor maju
//   satu entri, ret atomic; dua susunan atomic/other.
// - End: hasRun false -> EndOfLoadPhase pada GLOBAL
//   accelerator fabrikasi (file global.dat, array
//   global di-delete+null), hasRun this=true, nama this
//   utuh; hasRun true -> tanpa sink, global utuh;
//   global fileFound true -> tanpa Write, tetap
//   delete global + hasRun this=true.
// - SetClump weapon: CClumpModelInfo::SetClump(info,
//   clump) -> RpClumpForAllAtomics(clump,
//   SetAtomicRendererCB,RenderWeaponCB) ->
//   GetFrameFromName(clump,"gunflash"); frame null ->
//   berhenti; frame ada + GetFirstObject null ->
//   berhenti; keduanya ada -> SetComponentAtomicAlpha
//   (atomic,0), byte atomic+2=0, float morph+0x18=16.
// - GetModelInfoIdFile: handle ada -> OpenFile(nama,
//   "rb") -> operator new[](0xA08C) -> array ter-nol
//   lalu OS_FileRead(handle,array,0xA08C) pola perekam
//   -> CloseFile, ret/fileFound true; handle 0 ->
//   tetap alloc+ter-nol, tanpa Read/Close, ret false.
// - Begin: strcpy nama selalu (termasuk hasRun true,
//   tanpa sink file); hasRun false -> badan
//   GetModelInfoIdFile sungguhan (handle ada/absen).
// - SetAtomic: rwObject lama ada -> num2dEffects
//   dikurangi count plugin geometry lama, rwObject=
//   atomic baru, ditambah count plugin baru (offset
//   global fabrikasi 0x40); AddRef TXD; anim index
//   queue !=-1 (dua panggilan virtual slot 15) ->
//   AddAnimBlockRef, -1 -> tanpa; pipeline CBPC/CCPC/
//   keduanya tidak; flags tag (0x3000) ->
//   CTagManager::SetupAtomic, type lain -> tanpa;
//   flags bit0 selalu diset.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan/akses langsung / nama
// slot di luar kandidat), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT ke-22 sink
// + 2 global di kedua DSO dan nama slot rev-nya
// belum terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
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

namespace wave59 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", u);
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
    kNum2d = 0x27,       // CBaseModelInfo::m_num2dEffects (uint8)
    kTxd = 0x24,         // CBaseModelInfo::m_txdIndex (int16)
    kFlags = 0x2C,       // CBaseModelInfo::m_flags (uint16)
    kPRwObject = 0x40,   // CBaseModelInfo::m_pRwObject
    kPDamage = 0x48,     // CDamageAtomicModelInfo::m_pDamageAtomic
    kAtomicByte2 = 0x02, // RpAtomic object flags byte
    kAtomicFrame = 0x08, // RpAtomic frame
    kAtomicGeom = 0x30,  // RpAtomic::geometry
    kAtomicClump = 0x58, // RpAtomic::clump
    kGeomMorph = 0x28,   // geometry morph ptr (weapon gunflash)
    kMorphFloat = 0x18,  // morph float ditulis 16.0f
    kPluginOff = 0x40,   // nilai g2dEffectPluginOffset fabrikasi
    kAccelArray = 0x00,  // CModelInfoAccelerator::m_pArrayModelInfoIds
    kAccelCursor = 0x08, // m_nModelInfosAdded (uint16)
    kAccelName = 0x0A,   // m_FileName[20]
    kAccelHasRun = 0x1E, // m_bHasRun
    kAccelFound = 0x1F,  // m_bFileFound
    kIdsBytes = 0xA08C,  // array id accelerator
};

struct Fixture {
    alignas(16) unsigned char info[0x58];
    alignas(16) unsigned char atomic[0x80];
    alignas(16) unsigned char other[0x80];
    alignas(16) unsigned char clump[0x40];
    alignas(16) unsigned char clump2[0x40];
    alignas(16) unsigned char frame[0xC8];
    alignas(16) unsigned char geometry[0x80];
    alignas(16) unsigned char geometry2[0x80];
    alignas(16) unsigned char plugin[0x10];
    alignas(16) unsigned char plugin2[0x10];
    alignas(16) unsigned char morph[0x30];
    alignas(16) unsigned char accel[0x20];
    alignas(16) unsigned char globalAccel[0x20];
    alignas(16) unsigned char arrayIds[kIdsBytes];
    void* vtable[20];
    void* list[4];
    void** cursor = nullptr;
    int32_t pluginOffset = kPluginOff;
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
        {F.info, sizeof F.info, "INFO"},
        {F.atomic, sizeof F.atomic, "ATOMIC"},
        {F.other, sizeof F.other, "OTHER"},
        {F.clump, sizeof F.clump, "CLUMP"},
        {F.clump2, sizeof F.clump2, "CLUMP2"},
        {F.frame, sizeof F.frame, "FRAME"},
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.geometry2, sizeof F.geometry2, "GEOMETRY2"},
        {F.plugin, sizeof F.plugin, "PLUGIN"},
        {F.plugin2, sizeof F.plugin2, "PLUGIN2"},
        {F.morph, sizeof F.morph, "MORPH"},
        {F.accel, sizeof F.accel, "ACCEL"},
        {F.globalAccel, sizeof F.globalAccel, "GLOBALACCEL"},
        {F.arrayIds, sizeof F.arrayIds, "ARRAYIDS"},
        {reinterpret_cast<const unsigned char*>(F.vtable),
         sizeof F.vtable, "VTABLE"},
        {reinterpret_cast<const unsigned char*>(F.list),
         sizeof F.list, "LIST"},
        {reinterpret_cast<const unsigned char*>(&F.cursor),
         sizeof F.cursor, "CURSOR"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
        if (sub) t += "+" + hexOff((long long)sub);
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
    Queue cbpc;
    Queue ccpc;
    Queue anim;
    Queue handle;
    bool frameFound = true;
    bool firstFound = true;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

using InfoAtomicFn = void (*)(void*, void*);
using VoidFn = void (*)(void*);
using AttachFn = void* (*)(void*, void*);
using BoolFn = bool (*)(void*);
using BeginFn = void (*)(void*, char*);
struct Fns {
    InfoAtomicFn setDamaged[2];
    VoidFn endOfLoad[2];
    AttachFn attach[2];
    BeginFn accelEnd[2];
    InfoAtomicFn weaponSetClump[2];
    BoolFn idFile[2];
    BeginFn accelBegin[2];
    InfoAtomicFn setAtomic[2];
    // Callback/data tak-terklaim: hanya label identitas.
    void* rendererCb[2];
    void* renderWeapon[2];
};
Fns* g_fns = nullptr;

std::string tagCb(void* cb) {
    if (!cb) return "null";
    if (!g_fns) return "BADCB";
    struct Named {
        void* fn[2];
        const char* name;
    };
    const Named named[] = {
        {{g_fns->rendererCb[0], g_fns->rendererCb[1]},
         "CClumpModelInfo::SetAtomicRendererCB"},
        {{g_fns->renderWeapon[0], g_fns->renderWeapon[1]},
         "CVisibilityPlugins::RenderWeaponCB"},
    };
    for (const Named& n : named)
        if (cb == n.fn[g_side]) return n.name;
    return "BADCB";
}

// ---------------------------------------------------------- perekam
bool rec_IsCBPC(void* atomic) {
    std::string mark;
    bool ret = g_pre.cbpc.next(0, mark) != 0;
    out("CCustomBuildingRenderer::IsCBPCPipelineAttached(" +
        tagPtr(atomic) + ")->" + (ret ? "true" : "false") + mark);
    return ret;
}
void rec_AtomicSetup(void* atomic) {
    out("CCustomBuildingRenderer::AtomicSetup(" + tagPtr(atomic) +
        ")");
}
bool rec_IsCCPC(void* atomic) {
    std::string mark;
    bool ret = g_pre.ccpc.next(0, mark) != 0;
    out("CCarFXRenderer::IsCCPCPipelineAttached(" + tagPtr(atomic) +
        ")->" + (ret ? "true" : "false") + mark);
    return ret;
}
void rec_SetCustomFX(void* atomic, void* data) {
    out("CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB(" +
        tagPtr(atomic) + "," + tagPtr(data) + ")");
}
void rec_TagSetup(void* atomic) {
    out("CTagManager::SetupAtomic(" + tagPtr(atomic) + ")");
}
void rec_TxdAddRef(int32_t slot) {
    out("CTxdStore::AddRef(" + num(slot) + ")");
}
void rec_AnimAddRef(int32_t block) {
    out("CAnimManager::AddAnimBlockRef(" + num(block) + ")");
}
unsigned long long rec_GetAnimFileIndex(void* info) {
    std::string mark;
    long long ret = g_pre.anim.next(-1, mark);
    out("GetAnimFileIndex(" + tagPtr(info) + ")->" + num(ret) + mark);
    return static_cast<unsigned long long>(ret);
}
unsigned long long rec_BadVirtual(void* info) {
    out("BADVIRTUAL(" + tagPtr(info) + ")");
    return static_cast<unsigned long long>(-1);
}
void* rec_AtomicSetFrame(void* atomic, void* frame) {
    out("RpAtomicSetFrame(" + tagPtr(atomic) + "," + tagPtr(frame) +
        ")");
    return atomic;
}
void* rec_ClumpRemoveAtomic(void* clump, void* atomic) {
    out("RpClumpRemoveAtomic(" + tagPtr(clump) + "," +
        tagPtr(atomic) + ")");
    return clump;
}
void* rec_ClumpAddAtomic(void* clump, void* atomic) {
    out("RpClumpAddAtomic(" + tagPtr(clump) + "," + tagPtr(atomic) +
        ")");
    return clump;
}
void rec_ClumpSetClump(void* info, void* clump) {
    out("CClumpModelInfo::SetClump(" + tagPtr(info) + "," +
        tagPtr(clump) + ")");
}
void* rec_ClumpForAllAtomics(void* clump, void* cb, void* data) {
    out("RpClumpForAllAtomics(" + tagPtr(clump) + ",cb=" + tagCb(cb) +
        ",data=" + tagCb(data) + ")");
    return clump;
}
void* rec_GetFrameFromName(void* clump, const char* name) {
    void* ret = g_pre.frameFound ? (void*)g_fix[g_side].frame
                                 : nullptr;
    out("CClumpModelInfo::GetFrameFromName(" + tagPtr(clump) +
        ",\"" + name + "\")->" + tagPtr(ret));
    return ret;
}
void* rec_GetFirstObject(void* frame) {
    void* ret = g_pre.firstFound ? (void*)g_fix[g_side].atomic
                                 : nullptr;
    out("GetFirstObject(" + tagPtr(frame) + ")->" + tagPtr(ret));
    return ret;
}
void rec_SetAlpha(void* atomic, int32_t alpha) {
    out("CVehicle::SetComponentAtomicAlpha(" + tagPtr(atomic) + "," +
        num(alpha) + ")");
}
unsigned long long rec_OpenFile(const char* name, const char* mode) {
    std::string mark;
    long long ret = g_pre.handle.next(0, mark);
    out(std::string("CFileMgr::OpenFile(\"") + name + "\",\"" + mode +
        "\")->" + hexOff(ret) + mark);
    return static_cast<unsigned long long>(ret);
}
unsigned long long rec_OpenForWriting(const char* name) {
    std::string mark;
    long long ret = g_pre.handle.next(0, mark);
    out(std::string("CFileMgr::OpenFileForWriting(\"") + name +
        "\")->" + hexOff(ret) + mark);
    return static_cast<unsigned long long>(ret);
}
long long idsChecksum(const unsigned char* p, size_t bytes) {
    long long sum = 0;
    for (size_t i = 0; i + 1 < bytes; i += 2) {
        uint16_t v;
        std::memcpy(&v, p + i, 2);
        sum += v;
    }
    return sum;
}
void rec_Write(unsigned long long file, char* data, int32_t size) {
    const auto* p = reinterpret_cast<const unsigned char*>(data);
    uint16_t first = 0, last = 0;
    if (size >= 2) {
        std::memcpy(&first, p, 2);
        std::memcpy(&last, p + size - 2, 2);
    }
    out("CFileMgr::Write(" + hexOff((long long)file) + "," +
        tagPtr(data) + "," + num(size) + ",sum=" +
        num(idsChecksum(p, size > 0 ? (size_t)size : 0)) +
        ",first=" + num(first) + ",last=" + num(last) + ")");
}
void rec_CloseFile(unsigned long long file) {
    out("CFileMgr::CloseFile(" + hexOff((long long)file) + ")");
}
int32_t rec_OSFileRead(void* file, void* data, int32_t size) {
    out("OS_FileRead(" +
        hexOff((long long)reinterpret_cast<uintptr_t>(file)) + "," +
        tagPtr(data) + "," + num(size) + ")");
    // Semantik perekam yang memutasi: pola id deterministik.
    auto* ids = static_cast<uint16_t*>(data);
    for (int32_t i = 0; i < size / 2; ++i)
        ids[i] = static_cast<uint16_t>(i * 7 + 3);
    return size;
}
void* rec_OperatorNewArray(unsigned long size) {
    out("operator new[](" + num((long long)size) + ")->ARRAYIDS");
    return g_fix[g_side].arrayIds;
}
void rec_OperatorDeleteArray(void* p) {
    out("operator delete[](" + tagPtr(p) + ")");
}

void seedAccel(unsigned char* accel, const char* name,
               uint16_t cursor) {
    std::memset(accel, 0x5A, 0x20);
    Fixture& F = g_fix[g_side];
    wr<void*>(accel, kAccelArray, F.arrayIds);
    wr<uint16_t>(accel, kAccelCursor, cursor);
    std::memset(accel + kAccelName, 0, 20);
    std::strncpy(reinterpret_cast<char*>(accel + kAccelName), name,
                 19);
    wr<uint8_t>(accel, kAccelHasRun, 0);
    wr<uint8_t>(accel, kAccelFound, 0);
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (void*& slot : F.vtable)
        slot = reinterpret_cast<void*>(&rec_BadVirtual);
    F.vtable[15] = reinterpret_cast<void*>(&rec_GetAnimFileIndex);
    wr<void*>(F.info, 0, F.vtable);
    wr<int16_t>(F.info, kTxd, 7);
    wr<uint8_t>(F.info, kNum2d, 10);
    wr<uint16_t>(F.info, kFlags, 0x00C0);
    wr<void*>(F.info, kPRwObject, nullptr);
    wr<void*>(F.info, kPDamage, nullptr);
    wr<uint8_t>(F.atomic, kAtomicByte2, 0xFF);
    wr<void*>(F.atomic, kAtomicFrame, F.frame);
    wr<void*>(F.atomic, kAtomicGeom, F.geometry);
    wr<void*>(F.atomic, kAtomicClump, F.clump);
    wr<uint8_t>(F.other, kAtomicByte2, 0xAA);
    wr<void*>(F.other, kAtomicFrame, F.frame);
    wr<void*>(F.other, kAtomicGeom, F.geometry2);
    wr<void*>(F.other, kAtomicClump, F.clump2);
    wr<void*>(F.geometry, kGeomMorph, F.morph);
    wr<void*>(F.geometry, kPluginOff, F.plugin);
    wr<int32_t>(F.plugin, 0, 3);
    wr<void*>(F.geometry2, kPluginOff, F.plugin2);
    wr<int32_t>(F.plugin2, 0, 5);
    wr<float>(F.morph, kMorphFloat, 1.0f);
    auto* ids = reinterpret_cast<uint16_t*>(F.arrayIds);
    for (int i = 0; i < kIdsBytes / 2; ++i)
        ids[i] = static_cast<uint16_t>(i * 3 + 1);
    seedAccel(F.accel, "accel.dat", 4);
    seedAccel(F.globalAccel, "global.dat", 9);
    F.list[0] = F.other;
    F.list[1] = F.atomic;
    F.list[2] = F.other;
    F.list[3] = F.atomic;
    F.cursor = F.list;
    F.pluginOffset = kPluginOff;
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

constexpr uint32_t kM_damaged = 1u << 0;
constexpr uint32_t kM_endLoad = 1u << 1;
constexpr uint32_t kM_attach = 1u << 2;
constexpr uint32_t kM_end = 1u << 3;
constexpr uint32_t kM_weapon = 1u << 4;
constexpr uint32_t kM_idFile = 1u << 5;
constexpr uint32_t kM_begin = 1u << 6;
constexpr uint32_t kM_setAtomic = 1u << 7;
constexpr uint32_t kM_pipeline = kM_damaged | kM_setAtomic;
constexpr uint32_t kM_readFile = kM_idFile | kM_begin;
constexpr uint32_t kM_writeFile = kM_endLoad | kM_end;

struct Sink {
    const char* names[3];
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {{"_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic",
      nullptr, nullptr},
     reinterpret_cast<void*>(&rec_IsCBPC), kM_pipeline},
    {{"_ZN23CCustomBuildingRenderer11AtomicSetupEP8RpAtomic", nullptr,
      nullptr},
     reinterpret_cast<void*>(&rec_AtomicSetup), kM_pipeline},
    {{"_ZN14CCarFXRenderer22IsCCPCPipelineAttachedEP8RpAtomic",
      nullptr, nullptr},
     reinterpret_cast<void*>(&rec_IsCCPC), kM_pipeline},
    {{"_ZN14CCarFXRenderer37SetCustomFXAtomicRenderPipelinesVMICBEP8RpAtomicPv",
      nullptr, nullptr},
     reinterpret_cast<void*>(&rec_SetCustomFX), kM_pipeline},
    {{"_ZN11CTagManager11SetupAtomicEP8RpAtomic", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_TagSetup), kM_setAtomic},
    {{"_ZN9CTxdStore6AddRefEi", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_TxdAddRef), kM_setAtomic},
    {{"_ZN12CAnimManager15AddAnimBlockRefEi", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_AnimAddRef), kM_setAtomic},
    {{"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_AtomicSetFrame), kM_attach},
    {{"_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_ClumpRemoveAtomic), kM_attach},
    {{"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_ClumpAddAtomic), kM_attach},
    {{"_ZN15CClumpModelInfo8SetClumpEP7RpClump", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_ClumpSetClump), kM_weapon},
    {{"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
      nullptr, nullptr},
     reinterpret_cast<void*>(&rec_ClumpForAllAtomics), kM_weapon},
    {{"_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc", nullptr,
      nullptr},
     reinterpret_cast<void*>(&rec_GetFrameFromName), kM_weapon},
    {{"_Z14GetFirstObjectP7RwFrame", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_GetFirstObject), kM_weapon},
    {{"_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici", nullptr,
      nullptr},
     reinterpret_cast<void*>(&rec_SetAlpha), kM_weapon},
    {{"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_OpenFile), kM_readFile},
    {{"_Z11OS_FileReadPvS_i", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_OSFileRead), kM_readFile},
    {{"_ZN8CFileMgr18OpenFileForWritingEPKc", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_OpenForWriting), kM_writeFile},
    {{"_ZN8CFileMgr5WriteEyPci", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_Write), kM_writeFile},
    {{"_ZN8CFileMgr9CloseFileEy", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_CloseFile),
     kM_readFile | kM_writeFile},
    {{"_Znam", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_OperatorNewArray), kM_readFile},
    {{"_ZdaPv", nullptr, nullptr},
     reinterpret_cast<void*>(&rec_OperatorDeleteArray),
     kM_writeFile},
};

struct DataSlot {
    const char* names[3];
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {{"g2dEffectPluginOffset", "_ZL21g2dEffectPluginOffset",
      "_ZN12_GLOBAL__N_121g2dEffectPluginOffsetE"},
     {&g_fix[0].pluginOffset, &g_fix[1].pluginOffset},
     kM_setAtomic},
    {{"gModelInfoAccelerator", "_ZL21gModelInfoAccelerator",
      "_ZN12_GLOBAL__N_121gModelInfoAcceleratorE"},
     {g_fix[0].globalAccel, g_fix[1].globalAccel}, kM_end},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN22CDamageAtomicModelInfo16SetDamagedAtomicEP8RpAtomic",
                f.setDamaged[0], f.setDamaged[1]) ||
        !c.pair("_ZN21CModelInfoAccelerator14EndOfLoadPhaseEv",
                f.endOfLoad[0], f.endOfLoad[1]) ||
        !c.pair("_Z23AttachAtomicsFromListCBP8RpAtomicPv", f.attach[0],
                f.attach[1]) ||
        !c.pair("_ZN21CModelInfoAccelerator3EndEPc", f.accelEnd[0],
                f.accelEnd[1]) ||
        !c.pair("_ZN16CWeaponModelInfo8SetClumpEP7RpClump",
                f.weaponSetClump[0], f.weaponSetClump[1]) ||
        !c.pair("_ZN21CModelInfoAccelerator18GetModelInfoIdFileEv",
                f.idFile[0], f.idFile[1]) ||
        !c.pair("_ZN21CModelInfoAccelerator5BeginEPc",
                f.accelBegin[0], f.accelBegin[1]) ||
        !c.pair("_ZN16CAtomicModelInfo9SetAtomicEP8RpAtomic",
                f.setAtomic[0], f.setAtomic[1]) ||
        !c.pair("_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv",
                f.rendererCb[0], f.rendererCb[1]) ||
        !c.pair("_ZN18CVisibilityPlugins14RenderWeaponCBEP8RpAtomic",
                f.renderWeapon[0], f.renderWeapon[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.setDamaged[side]);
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
            for (const char* name : sink.names) {
                if (!name) continue;
                if (side)
                    patchSlots(side, std::string("rev_") + name,
                               sink.fn, found);
                patchSlots(side, name, sink.fn, found);
            }
            c.check(found, (std::string("w59 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.names[0])
                               .c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            for (const char* name : d.names) {
                if (!name) continue;
                if (side)
                    patchSlots(side, std::string("rev_") + name,
                               d.value[side], found);
                patchSlots(side, name, d.value[side], found);
            }
            c.check(found, (std::string("w59 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.names[0])
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w59 GOT patch sink+global models sisa");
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

std::string accelLine(const char* tag, const unsigned char* accel) {
    return std::string(tag) + "(array=" +
           tagPtr(rd<void*>(accel, kAccelArray)) + ",cursor=" +
           num(rd<uint16_t>(accel, kAccelCursor)) + ",name=\"" +
           reinterpret_cast<const char*>(accel + kAccelName) +
           "\",hasRun=" + num(rd<uint8_t>(accel, kAccelHasRun)) +
           ",found=" + num(rd<uint8_t>(accel, kAccelFound)) + ")";
}

std::string stateLine(int side) {
    Fixture& F = g_fix[side];
    char flags[16];
    std::snprintf(flags, sizeof flags, "0x%x",
                  rd<uint16_t>(F.info, kFlags));
    return "state(rwObject=" + tagPtr(rd<void*>(F.info, kPRwObject)) +
           ",damage=" + tagPtr(rd<void*>(F.info, kPDamage)) +
           ",flags=" + flags +
           ",num2d=" + num(rd<uint8_t>(F.info, kNum2d)) +
           ",txd=" + num(rd<int16_t>(F.info, kTxd)) +
           ",atomicByte2=" + num(rd<uint8_t>(F.atomic, kAtomicByte2)) +
           ",morph=" + fbits(rd<float>(F.morph, kMorphFloat)) +
           ",cursor=" + tagPtr(F.cursor) +
           ",idsSum=" + num(idsChecksum(F.arrayIds, kIdsBytes)) +
           "," + accelLine("accel", F.accel) + "," +
           accelLine("global", F.globalAccel) + ")";
}

} // namespace wave59

// ------------------------------------------------------------- cases
DT_TEST(wave59, w59_set_damaged,
        "_ZN22CDamageAtomicModelInfo16SetDamagedAtomicEP8RpAtomic") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_damaged)) return;
    auto run = [&](int side, void* atomic) {
        f.setDamaged[side](g_fix[side].info, atomic);
        out(stateLine(side));
    };
    script(c,
           {"IsCBPCPipelineAttached(ATOMIC)->true",
            "CCustomBuildingRenderer::AtomicSetup(ATOMIC)",
            "damage=ATOMIC"},
           {"IsCCPCPipelineAttached", "SetCustomFX"},
           "w59 damaged cbpc", [&](int side) {
               g_pre.cbpc.set({1});
               run(side, g_fix[side].atomic);
           });
    script(c,
           {"IsCBPCPipelineAttached(ATOMIC)->false",
            "IsCCPCPipelineAttached(ATOMIC)->true",
            "SetCustomFXAtomicRenderPipelinesVMICB(ATOMIC,null)",
            "damage=ATOMIC"},
           {"AtomicSetup"}, "w59 damaged ccpc", [&](int side) {
               g_pre.cbpc.set({0});
               g_pre.ccpc.set({1});
               run(side, g_fix[side].atomic);
           });
    script(c, {"damage=OTHER"},
           {"AtomicSetup", "SetCustomFX"}, "w59 damaged keduanya tidak",
           [&](int side) {
               g_pre.cbpc.set({0});
               g_pre.ccpc.set({0});
               run(side, g_fix[side].other);
           });
}

DT_TEST(wave59, w59_end_of_load,
        "_ZN21CModelInfoAccelerator14EndOfLoadPhaseEv") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_endLoad)) return;
    auto run = [&](int side) {
        f.endOfLoad[side](g_fix[side].accel);
        out(stateLine(side));
    };
    script(c,
           {"CFileMgr::OpenFileForWriting(\"accel.dat\")->0x2345",
            "CFileMgr::Write(0x2345,ARRAYIDS,41100,",
            "CFileMgr::CloseFile(0x2345)",
            "operator delete[](ARRAYIDS)", "accel(array=null"},
           {}, "w59 endload tulis", [&](int side) {
               g_pre.handle.set({0x2345});
               run(side);
           });
    script(c, {"operator delete[](ARRAYIDS)", "accel(array=null"},
           {"OpenFileForWriting", "CFileMgr::Write", "CloseFile"},
           "w59 endload filefound", [&](int side) {
               wr<uint8_t>(g_fix[side].accel, kAccelFound, 1);
               run(side);
           });
    script(c,
           {"CFileMgr::OpenFileForWriting(\"accel.dat\")->0x0",
            "operator delete[](ARRAYIDS)", "accel(array=null"},
           {"CFileMgr::Write", "CloseFile"},
           "w59 endload handle nol", [&](int side) {
               g_pre.handle.set({0});
               run(side);
           });
}

DT_TEST(wave59, w59_attach_list,
        "_Z23AttachAtomicsFromListCBP8RpAtomicPv") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_attach)) return;
    script(c,
           {"RpAtomicSetFrame(OTHER,FRAME)",
            "RpClumpRemoveAtomic(CLUMP2,OTHER)",
            "RpClumpAddAtomic(CLUMP,OTHER)", "ret=ATOMIC",
            "cursor=LIST+0x8"},
           {}, "w59 attach other ke clump", [&](int side) {
               void* ret = f.attach[side](g_fix[side].atomic,
                                          &g_fix[side].cursor);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
    script(c,
           {"RpAtomicSetFrame(ATOMIC,FRAME)",
            "RpClumpRemoveAtomic(CLUMP,ATOMIC)",
            "RpClumpAddAtomic(CLUMP2,ATOMIC)", "ret=OTHER",
            "cursor=LIST+0x10"},
           {}, "w59 attach atomic ke clump2", [&](int side) {
               g_fix[side].cursor = g_fix[side].list + 1;
               void* ret = f.attach[side](g_fix[side].other,
                                          &g_fix[side].cursor);
               out("ret=" + tagPtr(ret));
               out(stateLine(side));
           });
}

DT_TEST(wave59, w59_accel_end, "_ZN21CModelInfoAccelerator3EndEPc") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_end)) return;
    char name[] = "diabaikan";
    auto run = [&](int side) {
        f.accelEnd[side](g_fix[side].accel, name);
        out(stateLine(side));
    };
    script(c,
           {"CFileMgr::OpenFileForWriting(\"global.dat\")->0x3456",
            "CFileMgr::Write(0x3456,ARRAYIDS,41100,",
            "operator delete[](ARRAYIDS)", "global(array=null",
            "accel(array=ARRAYIDS,cursor=4,name=\"accel.dat\","
            "hasRun=1"},
           {}, "w59 end global tulis", [&](int side) {
               g_pre.handle.set({0x3456});
               run(side);
           });
    script(c, {"global(array=ARRAYIDS", "hasRun=1"},
           {"OpenFileForWriting", "CFileMgr::Write",
            "operator delete[]"},
           "w59 end hasrun", [&](int side) {
               wr<uint8_t>(g_fix[side].accel, kAccelHasRun, 1);
               run(side);
           });
    script(c,
           {"operator delete[](ARRAYIDS)", "global(array=null"},
           {"OpenFileForWriting", "CFileMgr::Write"},
           "w59 end global filefound", [&](int side) {
               wr<uint8_t>(g_fix[side].globalAccel, kAccelFound, 1);
               run(side);
           });
}

DT_TEST(wave59, w59_weapon_set_clump,
        "_ZN16CWeaponModelInfo8SetClumpEP7RpClump") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_weapon)) return;
    auto run = [&](int side) {
        f.weaponSetClump[side](g_fix[side].info, g_fix[side].clump);
        out(stateLine(side));
    };
    script(c,
           {"CClumpModelInfo::SetClump(INFO,CLUMP)",
            "RpClumpForAllAtomics(CLUMP,cb="
            "CClumpModelInfo::SetAtomicRendererCB,data="
            "CVisibilityPlugins::RenderWeaponCB)",
            "GetFrameFromName(CLUMP,\"gunflash\")->FRAME",
            "GetFirstObject(FRAME)->ATOMIC",
            "CVehicle::SetComponentAtomicAlpha(ATOMIC,0)",
            "atomicByte2=0", "morph=" + fbits(16.0f)},
           {}, "w59 weapon gunflash ada",
           [&](int side) { run(side); });
    script(c, {"GetFrameFromName(CLUMP,\"gunflash\")->null",
               "atomicByte2=255", "morph=" + fbits(1.0f)},
           {"GetFirstObject", "SetComponentAtomicAlpha"},
           "w59 weapon frame null", [&](int side) {
               g_pre.frameFound = false;
               run(side);
           });
    script(c, {"GetFirstObject(FRAME)->null", "atomicByte2=255"},
           {"SetComponentAtomicAlpha"}, "w59 weapon atomic null",
           [&](int side) {
               g_pre.firstFound = false;
               run(side);
           });
}

DT_TEST(wave59, w59_accel_id_file,
        "_ZN21CModelInfoAccelerator18GetModelInfoIdFileEv") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_idFile)) return;
    auto run = [&](int side) {
        bool ret = f.idFile[side](g_fix[side].accel);
        out(std::string("ret=") + (ret ? "true" : "false"));
        out(stateLine(side));
    };
    script(c,
           {"CFileMgr::OpenFile(\"accel.dat\",\"rb\")->0x1234",
            "operator new[](41100)->ARRAYIDS",
            "OS_FileRead(0x1234,ARRAYIDS,41100)",
            "CFileMgr::CloseFile(0x1234)", "ret=true", "found=1"},
           {}, "w59 idfile handle ada", [&](int side) {
               g_pre.handle.set({0x1234});
               run(side);
           });
    script(c,
           {"CFileMgr::OpenFile(\"accel.dat\",\"rb\")->0x0",
            "operator new[](41100)->ARRAYIDS", "ret=false",
            "found=0", "idsSum=0"},
           {"OS_FileRead", "CloseFile"}, "w59 idfile handle nol",
           [&](int side) {
               g_pre.handle.set({0});
               run(side);
           });
}

DT_TEST(wave59, w59_accel_begin,
        "_ZN21CModelInfoAccelerator5BeginEPc") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_begin)) return;
    script(c,
           {"CFileMgr::OpenFile(\"new.dat\",\"rb\")->0x4567",
            "OS_FileRead(0x4567,ARRAYIDS,41100)",
            "name=\"new.dat\"", "found=1"},
           {}, "w59 begin baru", [&](int side) {
               char name[] = "new.dat";
               g_pre.handle.set({0x4567});
               f.accelBegin[side](g_fix[side].accel, name);
               out(stateLine(side));
           });
    script(c, {"name=\"skip.dat\"", "found=0"},
           {"OpenFile", "operator new[]", "OS_FileRead"},
           "w59 begin hasrun strcpy tetap", [&](int side) {
               char name[] = "skip.dat";
               wr<uint8_t>(g_fix[side].accel, kAccelHasRun, 1);
               f.accelBegin[side](g_fix[side].accel, name);
               out(stateLine(side));
           });
    script(c,
           {"CFileMgr::OpenFile(\"none.dat\",\"rb\")->0x0",
            "name=\"none.dat\"", "found=0", "idsSum=0"},
           {"OS_FileRead", "CloseFile"}, "w59 begin handle nol",
           [&](int side) {
               char name[] = "none.dat";
               g_pre.handle.set({0});
               f.accelBegin[side](g_fix[side].accel, name);
               out(stateLine(side));
           });
}

DT_TEST(wave59, w59_set_atomic,
        "_ZN16CAtomicModelInfo9SetAtomicEP8RpAtomic") {
    using namespace wave59;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_setAtomic)) return;
    auto run = [&](int side) {
        f.setAtomic[side](g_fix[side].info, g_fix[side].atomic);
        out(stateLine(side));
    };
    script(c,
           {"CTxdStore::AddRef(7)", "GetAnimFileIndex(INFO)->7",
            "CAnimManager::AddAnimBlockRef(7)",
            "SetCustomFXAtomicRenderPipelinesVMICB(ATOMIC,null)",
            "CTagManager::SetupAtomic(ATOMIC)", "rwObject=ATOMIC",
            "flags=0x3001", "num2d=8"},
           {"AtomicSetup"}, "w59 setatomic lama tag anim",
           [&](int side) {
               wr<void*>(g_fix[side].info, kPRwObject,
                         g_fix[side].other);
               wr<uint16_t>(g_fix[side].info, kFlags, 0x3000);
               g_pre.cbpc.set({0});
               g_pre.ccpc.set({1});
               g_pre.anim.set({7, 7});
               run(side);
           });
    script(c,
           {"CCustomBuildingRenderer::AtomicSetup(ATOMIC)",
            "GetAnimFileIndex(INFO)->-1", "flags=0xc1", "num2d=13"},
           {"AddAnimBlockRef", "SetupAtomic", "IsCCPCPipelineAttached"},
           "w59 setatomic cbpc tanpa anim", [&](int side) {
               g_pre.cbpc.set({1});
               g_pre.anim.set({-1});
               run(side);
           });
    script(c,
           {"CAnimManager::AddAnimBlockRef(0)", "flags=0x2801",
            "num2d=13"},
           {"AtomicSetup", "SetCustomFX", "CTagManager::SetupAtomic"},
           "w59 setatomic type lain anim nol", [&](int side) {
               wr<uint16_t>(g_fix[side].info, kFlags, 0x2800);
               g_pre.cbpc.set({0});
               g_pre.ccpc.set({0});
               g_pre.anim.set({0, 0});
               run(side);
           });
}
