// Differential A/B wave 62: upgrade parsial gelombang 32 --
// cluster Core/Math sisa kecil lintas slice (8 simbol,
// 1.128 byte: CLoadMonitor::StartTimer/EndTimer,
// CPlayerPedData::DeAllocateData/AllocateData,
// CPad::WillBulletHitSomething, CPlaceName::GetForMap,
// CStats::LoadActionReactionStats,
// CPools::MakeSureSlotInObjectPoolIsEmpty).
// HEAD 32fa176 (wave61), verified 12.636/18.265.
//
// Asal parsial: proposals/coremath/g07-renderer.md memberi
// StartTimer/EndTimer kelas B (jam cycles asli, hanya
// toleransi); g10-fire-physical.md memberi AllocateData/
// DeAllocateData parsial (heap + vtable scanner + dtor
// scanner statik); g03-ccam.md memberi WillBulletHitSomething
// tidak-bisa (bone/weapon/camera/LOS dunia); g08-cwanted.md
// memberi GetForMap parsial (ped/zona/TheText hidup, zona
// null crash di sink); g09-playerinfo.md memberi
// LoadActionReactionStats tidak-bisa (file DATA + sscanf +
// indeks tanpa bounds); g05-cworld.md memberi
// MakeSureSlotInObjectPoolIsEmpty B (subset slot bebas saja,
// clone CObject hidup). Alasan itu gugur dengan perekam GOT
// pola wave37-61: 24 sink diganti perekam preset/queue lewat
// slot GOT di kedua DSO (kandidat nama mangled ledger +
// awalan "rev_" untuk sisi rev; semua slot yang ditemukan
// dipatch; ctor CPedClothesDesc C1/C2 adalah alternatif --
// cukup satu yang ada per sisi), dan 6 global data
// (vtable scanner, TheCamera, CWorld::Players/PlayerInFocus,
// CStats::StatReactionValue, CPools::ms_pObjectPool)
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi. Setup per case hanya mematch sink/global mask case
// itu, jadi slot yang hilang hanya menggagalkan case
// terkait. Tidak ada jam/heap/HUD/teks/file/pool hidup:
// semua yang disentuh badan adalah log perekam + storage
// fabrikasi (monitor 0x2B0, playerData 0xD8, wanted 0x3A0,
// clothes 0x78, ped/ped2 0x800, players stride 0x1D8,
// reaction[64] + canary sebelum, pool + 3 slot objek
// stride 0x220 + clone 0x220). memset/memcpy/sscanf jalan
// apa adanya (libc bersama). Semantik perekam yang memutasi
// dinyatakan eksplisit: operator new mengembalikan buffer
// fabrikasi menurut ukuran (0x3A0 wanted / 0x78 clothes),
// CWanted::Initialise menulis byte +0x10, ctor clothes
// menulis byte 0, Initialise clothes menulis byte 1, bone
// mengisi vektor queue, Find3rdPersonCamTargetVector
// mengisi out1/out2 preset, LOS menulis *entity pilihan,
// GetPositionRelativeToOutsideWorld menambah delta preset,
// FindSmallestZone mengembalikan zona pilihan queue,
// GetTranslatedName mengembalikan buffer GXT fabrikasi,
// LoadLine mengembalikan baris queue lalu nullptr.
// Perekam lain hanya mencatat + mengembalikan queue preset
// (operator delete TIDAK membebaskan buffer fabrikasi).
// Perilaku di seberang sink (jam cycles sungguhan, isi
// CWanted/clothes sesudah Initialise sungguhan, bone/weapon/
// camera/LOS sungguhan, zona/teks sungguhan, file
// AR_STATS.DAT sungguhan, CWorld/CObject sungguhan) bukan
// badan fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-61 tetap:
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
// CopyObjectsCB, DoFade/AppEvent/Pump/TemporaryFPS,
// MaterialUpdateUVAnimCB, LoadPedStats, CloseFile gate.
// Di pool Core/Math kecil yang sama juga ditolak:
// SurfaceInfos_c::Init 64 + CUserDisplay::Process 160
// (nested Init / orkestrasi tiga Process tanpa cabang
// pembentuk, skeleton), CFileMgr::Initialise 132 +
// CPedStats::Initialise 144 (nested Init),
// GetNearestDistanceOfPedSphereToCameraNearClip 204
// (Camera), CPed/CVehicle::SetupLighting 216 (Renderer),
// CRopes::Shutdown 224 (CRope), CIniFile::LoadIniFile 256
// dan CPlaceName::Process 312 (keduanya lebih mahal dari
// simbol ke-8 cluster ini; subset 8 termurah diambil).
// Pembanding termurah dinilai ulang dari ledger: subset 8
// simbol terkecil per class (>=8 sisa, tanpa D0, di luar
// daftar hindari) berikutnya tetap CAERadioTrackManager
// 8/5.212 yang badannya besar per simbol -- semua class di
// antaranya daftar hindari (daftar wave61). Preseden
// wave50/59/60/61 menggabungkan cluster kecil satu
// subsistem: sisa parsial Core/Math di luar yang ditolak di
// atas adalah cluster ini 8/1.128
// (44+60+72+120+188+208+212+224), jauh di bawah
// CAERadioTrackManager.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.753 baris / 1.729 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.745 baris / 1.721 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w62_load_start   CLoadMonitor::StartTimer 0x4D7398
//   w62_load_end     CLoadMonitor::EndTimer 0x4D73C4
//   w62_ppd_dealloc  CPlayerPedData::DeAllocateData 0x4F131C
//   w62_ppd_alloc    CPlayerPedData::AllocateData 0x4F12A4
//   w62_pad_bullet   CPad::WillBulletHitSomething 0x4DE4E0
//   w62_place_map    CPlaceName::GetForMap 0x504970
//   w62_stats_react  CStats::LoadActionReactionStats 0x4FAB1C
//   w62_pool_slot    CPools::MakeSureSlotInObjectPoolIsEmpty
//                    0x4F24AC
//
// Cakupan cabang:
// - StartTimer: tipe 0..3 menulis slot start masing-masing
//   dari queue cycles; tipe -1 menulis kata sebelum array
//   (m_FPS, quirk tanpa bounds), tipe 4 menulis cycles[0].
// - EndTimer: akumulasi cycles += now-start per tipe,
//   wrap uint32 pada selisih dan jumlah, tipe -1/4 quirk
//   indeks yang sama.
// - DeAllocateData: wanted+clothes ada -> ScannerDtor
//   (wanted+0x308) + operator delete keduanya, pointer
//   null; hanya satu ada; keduanya null -> tanpa sink.
// - AllocateData: keduanya null -> operator new 0x3A0,
//   memset nol + vptr scanner+0x10 di +0x308,
//   CWanted::Initialise, operator new 0x78 + ctor clothes +
//   Initialise clothes; yang sudah ada tidak dialokasi/
//   di-nolkan ulang tapi Initialise tetap jalan (quirk);
//   campuran satu ada satu null dua arah.
// - WillBulletHitSomething: bone (ped,0x18,false) mengisi
//   vektor, weapon type dari slot ped (indeks +0x718,
//   stride 0x1C, type +0x730) diteruskan ke GetWeaponInfo
//   (skill 1), range float info+8 ke camera target
//   (TheCamera, range, bone) -> out1/out2, LOS 8 bool
//   (0,1,1,0,0,0,0,0) + entity awal null; return LOS & 1
//   (2 -> false, 3 -> true, -1 -> true).
// - GetForMap: ped null -> pos (0,0,0) tanpa
//   GetPositionRelative, x/y ditimpa, z=0; ped kaki tanpa
//   matrix -> transform + delta, z luar-dunia dipertahankan
//   (quirk); ped di kendaraan dengan matrix -> translasi
//   matrix+0x30; PlayerInFocus=1 -> ped2; zona null
//   diteruskan ke GetTranslatedName(null) perekam.
// - LoadActionReactionStats: SetDir("") + OpenFile
//   DATA\AR_STATS.DAT "rb"; baris komentar/kosong dilewati,
//   baris data sscanf "%d %s %f" menulis
//   StatReactionValue[index] (overwrite, indeks 58, quirk
//   indeks 59 dan -1 ke canary fabrikasi); LoadLine
//   nullptr mengakhiri, CloseFile(handle); handle 0 tetap
//   LoadLine(0)+CloseFile(0) (tanpa cek file, quirk).
// - MakeSureSlot: flag slot <0 -> return tanpa sink;
//   createdBy==3 -> CWorld::Remove + vtable slot 1;
//   createdBy!=3 + projectile -> return sesudah
//   RemoveIfThisIsAProjectile; selain itu clone:
//   operator new CObject 0x1F8, ctor (model int16 +0x32,
//   false), Remove objek, memcpy stride 0x220 penuh,
//   CWorld::Add clone, m_pRwObject objek null sebelum
//   vtable slot 1, pReferences clone null sesudahnya;
//   slot 0/1/2 membuktikan stride.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-24 sink + 6 global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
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

namespace wave62 {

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
std::string vec3(const float* v) {
    return "(" + fnum(v[0]) + "," + fnum(v[1]) + "," + fnum(v[2]) +
           ")";
}
uint32_t checksum(const unsigned char* p, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}

enum {
    kMonFps = 0x28,       // CLoadMonitor::m_FPS
    kMonStart = 0x2C,     // m_iStartTimes[4]
    kMonCycles = 0x3C,    // m_iCyclesThisFrame[4]
    kPpdWanted = 0x00,    // CPlayerPedData::m_Wanted
    kPpdClothes = 0x08,   // CPlayerPedData::m_pClothes
    kWantedScanner = 0x308, // CWanted embedded scanner
    kPedFlagByte = 0x585, // CPed m_nPedFlags byte bInVehicle
    kPedMyVehicle = 0x708, // CPed::m_pMyVehicle
    kEntMatrix = 0x18,    // CPlaceable::m_pMat
    kEntTranslate = 0x08, // m_transform.m_translate
    kMatTranslate = 0x30, // matrix translation
    kPedWeaponSlot = 0x718, // current weapon slot index
    kPedWeaponType = 0x730, // slot 0 type, stride 0x1C
    kPlayersStride = 0x1D8, // CPlayerInfo stride
    kPoolStorage = 0x00,  // pool m_aStorage
    kPoolFlags = 0x08,    // pool m_aFlags
    kObjModel = 0x32,     // CEntity::m_nModelIndex int16
    kObjRwObject = 0x20,  // CEntity::m_pRwObject
    kObjReferences = 0x38, // CEntity::pReferences
    kObjCreatedBy = 0x1A0, // CObject ObjectCreatedBy
    kObjStride = 0x220,   // object pool stride
};

struct Fixture {
    alignas(16) unsigned char monitor[0x2B0];
    alignas(16) unsigned char playerData[0xD8];
    alignas(16) unsigned char wantedAlloc[0x3A0];
    alignas(16) unsigned char existWanted[0x3A0];
    alignas(16) unsigned char clothesAlloc[0x78];
    alignas(16) unsigned char existClothes[0x78];
    alignas(16) unsigned char scannerVtable[0x40];
    alignas(16) unsigned char ped[0x800];
    alignas(16) unsigned char ped2[0x800];
    alignas(16) unsigned char vehicle[0x80];
    alignas(16) unsigned char matrix[0x50];
    alignas(16) unsigned char players[2 * 0x1D8];
    alignas(16) unsigned char zone[0x40];
    alignas(16) unsigned char zone2[0x40];
    alignas(16) unsigned char gxt[0x40];
    alignas(16) unsigned char camera[0x40];
    alignas(16) unsigned char weaponInfo[0x40];
    alignas(16) unsigned char pad[0x40];
    float reactionPre;
    float reaction[64];
    alignas(16) unsigned char pool[0x20];
    alignas(16) unsigned char storage[3 * 0x220];
    unsigned char flags[8];
    alignas(16) unsigned char clone[0x220];
    void* objectVtable[4];
    void* objectPoolPtr = nullptr;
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
        {F.monitor, sizeof F.monitor, "MONITOR"},
        {F.playerData, sizeof F.playerData, "PLAYERDATA"},
        {F.wantedAlloc, sizeof F.wantedAlloc, "WANTEDALLOC"},
        {F.existWanted, sizeof F.existWanted, "EXISTWANTED"},
        {F.clothesAlloc, sizeof F.clothesAlloc, "CLOTHESALLOC"},
        {F.existClothes, sizeof F.existClothes, "EXISTCLOTHES"},
        {F.scannerVtable, sizeof F.scannerVtable, "SCANNERVT"},
        {F.ped, sizeof F.ped, "PED"},
        {F.ped2, sizeof F.ped2, "PED2"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.matrix, sizeof F.matrix, "MATRIX"},
        {F.players, sizeof F.players, "PLAYERS"},
        {F.zone, sizeof F.zone, "ZONE"},
        {F.zone2, sizeof F.zone2, "ZONE2"},
        {F.gxt, sizeof F.gxt, "GXT"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.weaponInfo, sizeof F.weaponInfo, "WEAPONINFO"},
        {F.pad, sizeof F.pad, "PAD"},
        {reinterpret_cast<const unsigned char*>(&F.reactionPre),
         sizeof F.reactionPre + sizeof F.reaction, "REACTION"},
        {F.pool, sizeof F.pool, "POOL"},
        {F.storage, sizeof F.storage, "STORAGE"},
        {F.flags, sizeof F.flags, "FLAGS"},
        {F.clone, sizeof F.clone, "CLONE"},
        {reinterpret_cast<const unsigned char*>(F.objectVtable),
         sizeof F.objectVtable, "OBJVT"},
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
struct Preset {
    Queue cycles;      // uint32 mentah
    Queue losRet;
    Queue projectileRet;
    Queue handle;      // handle file (u64 kecil)
    Queue zonePick;    // 0=null, 1=ZONE, 2=ZONE2
    Queue entityPick;  // 0=null, 1=VEHICLE
    std::vector<std::string> lines;
    size_t lineIdx = 0;
    bool linesArmed = false;
    float bone[3] = {0, 0, 0};
    float camOut1[3] = {0, 0, 0};
    float camOut2[3] = {0, 0, 0};
    float relDelta[3] = {0, 0, 0};
    void setLines(std::vector<std::string> ls) {
        lines = ls;
        lineIdx = 0;
        linesArmed = true;
    }
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

// ---------------------------------------------------------- perekam
uint32_t rec_Cycles() {
    std::string mark;
    long long ret = g_pre.cycles.next(0, mark);
    out("CTimer::GetCurrentTimeInCycles()->" +
        unum((uint32_t)ret) + mark);
    return (uint32_t)ret;
}
void* rec_OperatorNew(size_t size) {
    Fixture& F = g_fix[g_side];
    void* ret = nullptr;
    if (size == 0x3A0) ret = F.wantedAlloc;
    else if (size == 0x78) ret = F.clothesAlloc;
    out("operator new(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_OperatorDelete(void* p) {
    out("operator delete(" + tagPtr(p) + ")");
}
void rec_WantedInit(void* self) {
    wr<uint8_t>(self, 0x10, 0x77);
    out("CWanted::Initialise(" + tagPtr(self) + ")");
}
void rec_ClothesCtor(void* self) {
    wr<uint8_t>(self, 0x00, 0x43);
    out("CPedClothesDesc::CPedClothesDesc(" + tagPtr(self) + ")");
}
void rec_ClothesInit(void* self) {
    wr<uint8_t>(self, 0x01, 0x49);
    out("CPedClothesDesc::Initialise(" + tagPtr(self) + ")");
}
void rec_ScannerDtor(void* self) {
    out("CAEPoliceScannerAudioEntity::~(" + tagPtr(self) + ")");
}
void rec_Bone(void* ped, float* outVec, uint32_t bone, bool b) {
    if (outVec) std::memcpy(outVec, g_pre.bone, sizeof g_pre.bone);
    out("CPed::GetTransformedBonePosition(" + tagPtr(ped) + "," +
        num(bone) + "," + num(b) + ")->" + vec3(g_pre.bone));
}
void* rec_WeaponInfo(int32_t type, int8_t skill) {
    void* ret = g_fix[g_side].weaponInfo;
    out("CWeaponInfo::GetWeaponInfo(" + num(type) + "," +
        num(skill) + ")->" + tagPtr(ret));
    return ret;
}
void rec_CameraTarget(void* cam, float range, float fx, float fy,
                      float fz, float* out1, float* out2) {
    if (out1) std::memcpy(out1, g_pre.camOut1, sizeof g_pre.camOut1);
    if (out2) std::memcpy(out2, g_pre.camOut2, sizeof g_pre.camOut2);
    float from[3] = {fx, fy, fz};
    out("CCamera::Find3rdPersonCamTargetVector(" + tagPtr(cam) +
        "," + fnum(range) + "," + vec3(from) + ")->" +
        vec3(g_pre.camOut1) + "/" + vec3(g_pre.camOut2));
}
int32_t rec_Los(const float* a, const float* b, void* colPoint,
                void** entity, bool c, bool d, bool e, bool f,
                bool g, bool h, bool i, bool j) {
    std::string mark, mark2;
    long long pick = g_pre.entityPick.next(0, mark);
    long long ret = g_pre.losRet.next(0, mark2);
    void* entIn = entity ? *entity : nullptr;
    void* entOut = pick == 1 ? (void*)g_fix[g_side].vehicle
                             : nullptr;
    if (entity) *entity = entOut;
    out("CWorld::ProcessLineOfSight(" + vec3(a) + "," + vec3(b) +
        ",col=" + tagPtr(colPoint) + ",entityIn=" + tagPtr(entIn) +
        "," + num(c) + num(d) + num(e) + num(f) + num(g) + num(h) +
        num(i) + num(j) + ")->" + num(ret) + mark2 +
        " entity=" + tagPtr(entOut) + mark);
    return (int32_t)ret;
}
void rec_Relative(float* pos) {
    float before[3] = {pos[0], pos[1], pos[2]};
    for (int k = 0; k < 3; ++k) pos[k] += g_pre.relDelta[k];
    out("CEntryExitManager::GetPositionRelativeToOutsideWorld(" +
        vec3(before) + ")->" + vec3(pos));
}
void* rec_FindZone(const float* pos, uint8_t flag) {
    std::string mark;
    long long pick = g_pre.zonePick.next(0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].zone
                : pick == 2 ? (void*)g_fix[g_side].zone2
                            : nullptr;
    out("CTheZones::FindSmallestZoneForPosition(" + vec3(pos) +
        "," + num(flag) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_TranslatedName(void* zone) {
    void* ret = g_fix[g_side].gxt;
    out("CZone::GetTranslatedName(" + tagPtr(zone) + ")->" +
        tagPtr(ret));
    return ret;
}
void rec_SetDir(const char* dir) {
    out("CFileMgr::SetDir(" + tagStr(dir) + ")");
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    std::string mark;
    long long ret = g_pre.handle.next(0, mark);
    out("CFileMgr::OpenFile(" + tagStr(name) + "," + tagStr(mode) +
        ")->" + num(ret) + mark);
    return (uint64_t)ret;
}
char* rec_LoadLine(uint64_t file) {
    if (!g_pre.linesArmed || g_pre.lineIdx >= g_pre.lines.size()) {
        out("CFileLoader::LoadLine(" + unum(file) + ")->null");
        return nullptr;
    }
    std::string& line = g_pre.lines[g_pre.lineIdx++];
    out("CFileLoader::LoadLine(" + unum(file) + ")->" +
        tagStr(line.c_str()));
    return line.data();
}
void rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")");
}
void rec_WorldRemove(void* entity) {
    out("CWorld::Remove(" + tagPtr(entity) + ")");
}
void rec_WorldAdd(void* entity) {
    out("CWorld::Add(" + tagPtr(entity) + ")");
}
int32_t rec_Projectile(void* object) {
    std::string mark;
    long long ret = g_pre.projectileRet.next(0, mark);
    out("CProjectileInfo::RemoveIfThisIsAProjectile(" +
        tagPtr(object) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_ObjectNew(size_t size) {
    void* ret = g_fix[g_side].clone;
    out("CObject::operator new(" + unum(size) + ")->" +
        tagPtr(ret));
    return ret;
}
void rec_ObjectCtor(void* self, int32_t model, bool createRw) {
    wr<uint8_t>(self, 0x00, 0x4F);
    out("CObject::CObject(" + tagPtr(self) + "," + num(model) +
        "," + num(createRw) + ")");
}
void rec_VSlotDelete(void* self) {
    out("vtableSlot1(" + tagPtr(self) + ",rw=" +
        tagPtr(rd<void*>(self, kObjRwObject)) + ")");
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.objectPoolPtr = F.pool;
    F.playerInFocus = 0;
    // Monitor: fps sentinel + start/cycles berbeda per slot
    wr<uint32_t>(F.monitor, kMonFps, 777);
    for (int i = 0; i < 4; ++i) {
        wr<uint32_t>(F.monitor, kMonStart + 4 * i,
                     (uint32_t)(10 * (i + 1)));
        wr<uint32_t>(F.monitor, kMonCycles + 4 * i,
                     (uint32_t)(100 * (i + 1)));
    }
    // PlayerPedData null; buffer alokasi/existing pola sentinel
    wr<void*>(F.playerData, kPpdWanted, nullptr);
    wr<void*>(F.playerData, kPpdClothes, nullptr);
    std::memset(F.existWanted, 0xA5, sizeof F.existWanted);
    std::memset(F.existClothes, 0xB6, sizeof F.existClothes);
    // Ped/kendaraan/zona
    wr<void*>(F.players, 0, F.ped);
    wr<void*>(F.players, kPlayersStride, F.ped2);
    for (unsigned char* p : {F.ped, F.ped2}) {
        wr<uint8_t>(p, kPedFlagByte, 0);
        wr<void*>(p, kPedMyVehicle, F.vehicle);
        wr<void*>(p, kEntMatrix, nullptr);
    }
    float pedPos[3] = {1, 2, 3};
    float ped2Pos[3] = {4, 5, 6};
    float vehPos[3] = {7, 8, 9};
    float matPos[3] = {10, 20, 30};
    std::memcpy(F.ped + kEntTranslate, pedPos, sizeof pedPos);
    std::memcpy(F.ped2 + kEntTranslate, ped2Pos, sizeof ped2Pos);
    std::memcpy(F.vehicle + kEntTranslate, vehPos, sizeof vehPos);
    wr<void*>(F.vehicle, kEntMatrix, F.matrix);
    std::memcpy(F.matrix + kMatTranslate, matPos, sizeof matPos);
    // Weapon slot ped: indeks 2, type per slot berbeda
    wr<int32_t>(F.ped, kPedWeaponSlot, 2);
    const int32_t types[4] = {11, 22, 31, 44};
    for (int i = 0; i < 4; ++i)
        wr<int32_t>(F.ped, kPedWeaponType + i * 0x1C, types[i]);
    wr<float>(F.weaponInfo, 0x08, 123.5f);
    wr<uint64_t>(F.zone, 0x08, 0x1122334455667788ULL);
    wr<uint64_t>(F.zone2, 0x08, 0x99AABBCCDDEEFF00ULL);
    wr<uint16_t>(F.gxt, 0, 65);
    wr<uint16_t>(F.gxt, 2, 66);
    wr<uint16_t>(F.gxt, 4, 0);
    // Reaction: canary sebelum + nilai sentinel per indeks
    F.reactionPre = -999.0f;
    for (int i = 0; i < 64; ++i)
        F.reaction[i] = i < 59 ? (float)i + 0.5f : 900.0f + (float)i;
    // Pool objek: 3 slot pola berbeda
    wr<void*>(F.pool, kPoolStorage, F.storage);
    wr<void*>(F.pool, kPoolFlags, F.flags);
    wr<int32_t>(F.pool, 0x10, 3);
    for (int i = 0; i < 8; ++i) F.flags[i] = 0;
    F.flags[3] = 0x80;
    for (int s = 0; s < 3; ++s) {
        unsigned char* o = F.storage + s * kObjStride;
        for (int i = 0; i < kObjStride; ++i)
            o[i] = (unsigned char)(s * 37 + i);
        wr<void*>(o, 0, F.objectVtable);
        wr<int16_t>(o, kObjModel, (int16_t)(400 + s));
        wr<void*>(o, kObjRwObject, F.vehicle);
        wr<void*>(o, kObjReferences, F.zone);
        wr<uint8_t>(o, kObjCreatedBy, 0);
    }
    std::memset(F.clone, 0xC3, sizeof F.clone);
    for (int i = 0; i < 4; ++i) F.objectVtable[i] = nullptr;
    F.objectVtable[1] = reinterpret_cast<void*>(&rec_VSlotDelete);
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

constexpr uint32_t kM_start = 1u << 0;
constexpr uint32_t kM_end = 1u << 1;
constexpr uint32_t kM_dealloc = 1u << 2;
constexpr uint32_t kM_alloc = 1u << 3;
constexpr uint32_t kM_pad = 1u << 4;
constexpr uint32_t kM_place = 1u << 5;
constexpr uint32_t kM_stats = 1u << 6;
constexpr uint32_t kM_pool = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
    int altGroup; // 0=wajib sendiri, 1=alternatif ctor clothes
};
const Sink kSinks[] = {
    {"_ZN6CTimer22GetCurrentTimeInCyclesEv",
     reinterpret_cast<void*>(&rec_Cycles), kM_start | kM_end, 0},
    {"_Znwm", reinterpret_cast<void*>(&rec_OperatorNew),
     kM_alloc, 0},
    {"_ZN7CWanted10InitialiseEv",
     reinterpret_cast<void*>(&rec_WantedInit), kM_alloc, 0},
    {"_ZN15CPedClothesDescC1Ev",
     reinterpret_cast<void*>(&rec_ClothesCtor), kM_alloc, 1},
    {"_ZN15CPedClothesDescC2Ev",
     reinterpret_cast<void*>(&rec_ClothesCtor), kM_alloc, 1},
    {"_ZN15CPedClothesDesc10InitialiseEv",
     reinterpret_cast<void*>(&rec_ClothesInit), kM_alloc, 0},
    {"_ZN27CAEPoliceScannerAudioEntityD1Ev",
     reinterpret_cast<void*>(&rec_ScannerDtor), kM_dealloc, 0},
    {"_ZdlPv", reinterpret_cast<void*>(&rec_OperatorDelete),
     kM_dealloc, 0},
    {"_ZN4CPed26GetTransformedBonePositionER5RwV3djb",
     reinterpret_cast<void*>(&rec_Bone), kM_pad, 0},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
     reinterpret_cast<void*>(&rec_WeaponInfo), kM_pad, 0},
    {"_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_",
     reinterpret_cast<void*>(&rec_CameraTarget), kM_pad, 0},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
     "RP7CEntitybbbbbbbb",
     reinterpret_cast<void*>(&rec_Los), kM_pad, 0},
    {"_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorld"
     "ER7CVector",
     reinterpret_cast<void*>(&rec_Relative), kM_place, 0},
    {"_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
     reinterpret_cast<void*>(&rec_FindZone), kM_place, 0},
    {"_ZN5CZone17GetTranslatedNameEv",
     reinterpret_cast<void*>(&rec_TranslatedName), kM_place, 0},
    {"_ZN8CFileMgr6SetDirEPKc",
     reinterpret_cast<void*>(&rec_SetDir), kM_stats, 0},
    {"_ZN8CFileMgr8OpenFileEPKcS1_",
     reinterpret_cast<void*>(&rec_OpenFile), kM_stats, 0},
    {"_ZN11CFileLoader8LoadLineEy",
     reinterpret_cast<void*>(&rec_LoadLine), kM_stats, 0},
    {"_ZN8CFileMgr9CloseFileEy",
     reinterpret_cast<void*>(&rec_CloseFile), kM_stats, 0},
    {"_ZN6CWorld6RemoveEP7CEntity",
     reinterpret_cast<void*>(&rec_WorldRemove), kM_pool, 0},
    {"_ZN6CWorld3AddEP7CEntity",
     reinterpret_cast<void*>(&rec_WorldAdd), kM_pool, 0},
    {"_ZN15CProjectileInfo25RemoveIfThisIsAProjectileEP7CObject",
     reinterpret_cast<void*>(&rec_Projectile), kM_pool, 0},
    {"_ZN7CObjectnwEm", reinterpret_cast<void*>(&rec_ObjectNew),
     kM_pool, 0},
    {"_ZN7CObjectC1Eib", reinterpret_cast<void*>(&rec_ObjectCtor),
     kM_pool, 0},
};

struct DataSlot {
    const char* name;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"_ZTV27CAEPoliceScannerAudioEntity",
     {g_fix[0].scannerVtable, g_fix[1].scannerVtable}, kM_alloc},
    {"TheCamera", {g_fix[0].camera, g_fix[1].camera}, kM_pad},
    {"_ZN6CWorld7PlayersE", {g_fix[0].players, g_fix[1].players},
     kM_place},
    {"_ZN6CWorld13PlayerInFocusE",
     {&g_fix[0].playerInFocus, &g_fix[1].playerInFocus}, kM_place},
    {"_ZN6CStats17StatReactionValueE",
     {g_fix[0].reaction, g_fix[1].reaction}, kM_stats},
    {"_ZN6CPools14ms_pObjectPoolE",
     {&g_fix[0].objectPoolPtr, &g_fix[1].objectPoolPtr}, kM_pool},
};

using TimerFn = void (*)(void*, int32_t);
using VoidThisFn = void (*)(void*);
using PadFn = bool (*)(void*, void*);
using PlaceFn = void* (*)(void*, float, float);
using VoidFn = void (*)();
using PoolFn = void (*)(int32_t);
struct Fns {
    TimerFn start[2];
    TimerFn end[2];
    VoidThisFn dealloc[2];
    VoidThisFn alloc[2];
    PadFn padBullet[2];
    PlaceFn placeMap[2];
    VoidFn statsReact[2];
    PoolFn poolSlot[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN12CLoadMonitor10StartTimerE9ELoadType",
                f.start[0], f.start[1]) ||
        !c.pair("_ZN12CLoadMonitor8EndTimerE9ELoadType", f.end[0],
                f.end[1]) ||
        !c.pair("_ZN14CPlayerPedData14DeAllocateDataEv",
                f.dealloc[0], f.dealloc[1]) ||
        !c.pair("_ZN14CPlayerPedData12AllocateDataEv", f.alloc[0],
                f.alloc[1]) ||
        !c.pair("_ZN4CPad22WillBulletHitSomethingEP4CPed",
                f.padBullet[0], f.padBullet[1]) ||
        !c.pair("_ZN10CPlaceName9GetForMapEff", f.placeMap[0],
                f.placeMap[1]) ||
        !c.pair("_ZN6CStats23LoadActionReactionStatsEv",
                f.statsReact[0], f.statsReact[1]) ||
        !c.pair("_ZN6CPools31MakeSureSlotInObjectPoolIsEmptyEi",
                f.poolSlot[0], f.poolSlot[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.start[side]);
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
        bool altFound = false;
        bool altWanted = false;
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            if (sink.altGroup) {
                altWanted = true;
                altFound = altFound || found;
                continue;
            }
            c.check(found, (std::string("w62 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.name)
                               .c_str());
            if (!found) ok = false;
        }
        if (altWanted) {
            c.check(altFound,
                    (std::string("w62 slot GOT ") +
                     (side ? "rev " : "orig ") +
                     "CPedClothesDesc ctor C1/C2")
                        .c_str());
            if (!altFound) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + d.name,
                           d.value[side], found);
            patchSlots(side, d.name, d.value[side], found);
            c.check(found, (std::string("w62 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.name)
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w62 GOT patch sink+global core sisa");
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

std::string monitorState(int side) {
    Fixture& F = g_fix[side];
    std::string s = "state(fps=" +
                    unum(rd<uint32_t>(F.monitor, kMonFps)) +
                    ",start=[";
    for (int i = 0; i < 4; ++i) {
        if (i) s += ",";
        s += unum(rd<uint32_t>(F.monitor, kMonStart + 4 * i));
    }
    s += "],cycles=[";
    for (int i = 0; i < 4; ++i) {
        if (i) s += ",";
        s += unum(rd<uint32_t>(F.monitor, kMonCycles + 4 * i));
    }
    return s + "])";
}
std::string ppdState(int side) {
    Fixture& F = g_fix[side];
    int nonzero = 0;
    for (size_t i = 0; i < sizeof F.wantedAlloc; ++i) {
        if (i >= kWantedScanner && i < kWantedScanner + 8) continue;
        if (i == 0x10) continue;
        if (F.wantedAlloc[i]) ++nonzero;
    }
    return "state(wanted=" +
           tagPtr(rd<void*>(F.playerData, kPpdWanted)) +
           ",clothes=" + tagPtr(rd<void*>(F.playerData, kPpdClothes)) +
           ",wantedAllocNonzero=" + num(nonzero) + ",vptr=" +
           tagPtr(rd<void*>(F.wantedAlloc, kWantedScanner)) +
           ",wantedAlloc10=" + num(F.wantedAlloc[0x10]) +
           ",existWanted0=" + num(F.existWanted[0]) +
           ",existWanted10=" + num(F.existWanted[0x10]) +
           ",clothesAlloc01=" + num(F.clothesAlloc[0]) + "/" +
           num(F.clothesAlloc[1]) + ",existClothes01=" +
           num(F.existClothes[0]) + "/" + num(F.existClothes[1]) +
           ")";
}
std::string reactionState(int side) {
    Fixture& F = g_fix[side];
    return "state(pre=" + fnum(F.reactionPre) + ",r0=" +
           fnum(F.reaction[0]) + ",r3=" + fnum(F.reaction[3]) +
           ",r58=" + fnum(F.reaction[58]) + ",r59=" +
           fnum(F.reaction[59]) + ",r60=" + fnum(F.reaction[60]) +
           ")";
}
std::string poolState(int side, int slot) {
    Fixture& F = g_fix[side];
    unsigned char* o = F.storage + slot * kObjStride;
    return "state(slot=" + num(slot) + ",flag=" +
           num((int8_t)F.flags[slot]) + ",objSum=" +
           unum(checksum(o, kObjStride)) + ",objRw=" +
           tagPtr(rd<void*>(o, kObjRwObject)) + ",objRefs=" +
           tagPtr(rd<void*>(o, kObjReferences)) + ",cloneSum=" +
           unum(checksum(F.clone, kObjStride)) + ",cloneRw=" +
           tagPtr(rd<void*>(F.clone, kObjRwObject)) + ",cloneRefs=" +
           tagPtr(rd<void*>(F.clone, kObjReferences)) + ",cloneModel=" +
           num(rd<int16_t>(F.clone, kObjModel)) + ")";
}

} // namespace wave62

// ------------------------------------------------------------- cases
DT_TEST(wave62, w62_load_start,
        "_ZN12CLoadMonitor10StartTimerE9ELoadType") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_start)) return;
    script(c,
           {"CTimer::GetCurrentTimeInCycles()->4294967295",
            "start=[1000,2000,3000,4294967295]"},
           {}, "w62 start tipe 0..3", [&](int side) {
               g_pre.cycles.set({1000, 2000, 3000, 0xFFFFFFFFLL});
               for (int t = 0; t < 4; ++t)
                   f.start[side](g_fix[side].monitor, t);
               out(monitorState(side));
           });
    script(c,
           {"fps=555", "cycles=[666,200,300,400]"},
           {"start=[10,20,30,40],cycles=[100"},
           "w62 start indeks quirk -1/4", [&](int side) {
               g_pre.cycles.set({555, 666});
               f.start[side](g_fix[side].monitor, -1);
               f.start[side](g_fix[side].monitor, 4);
               out(monitorState(side));
           });
}

DT_TEST(wave62, w62_load_end,
        "_ZN12CLoadMonitor8EndTimerE9ELoadType") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_end)) return;
    script(c,
           {"cycles=[150,200,300,400]"},
           {}, "w62 end akumulasi satu tipe", [&](int side) {
               g_pre.cycles.set({60});
               f.end[side](g_fix[side].monitor, 0);
               out(monitorState(side));
           });
    script(c,
           {"CTimer::GetCurrentTimeInCycles()->5"},
           {}, "w62 end wrap selisih+jumlah", [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.monitor, kMonStart + 4, 10);
               wr<uint32_t>(F.monitor, kMonCycles + 4, 0xFFFFFFF0u);
               wr<uint32_t>(F.monitor, kMonStart + 8, 0xFFFFFFF0u);
               wr<uint32_t>(F.monitor, kMonCycles + 8, 7);
               g_pre.cycles.set({5, 20});
               f.end[side](F.monitor, 1);
               f.end[side](F.monitor, 2);
               out(monitorState(side));
           });
    script(c, {"fps="}, {}, "w62 end indeks quirk -1/4",
           [&](int side) {
               g_pre.cycles.set({800, 900});
               f.end[side](g_fix[side].monitor, -1);
               f.end[side](g_fix[side].monitor, 4);
               out(monitorState(side));
           });
}

DT_TEST(wave62, w62_ppd_dealloc,
        "_ZN14CPlayerPedData14DeAllocateDataEv") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_dealloc)) return;
    script(c,
           {"CAEPoliceScannerAudioEntity::~(EXISTWANTED+0x308)",
            "operator delete(EXISTWANTED)",
            "operator delete(EXISTCLOTHES)",
            "wanted=null,clothes=null"},
           {}, "w62 dealloc keduanya ada", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.playerData, kPpdWanted, F.existWanted);
               wr<void*>(F.playerData, kPpdClothes, F.existClothes);
               f.dealloc[side](F.playerData);
               out(ppdState(side));
           });
    script(c,
           {"operator delete(EXISTWANTED)", "wanted=null"},
           {"EXISTCLOTHES"}, "w62 dealloc hanya wanted",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.playerData, kPpdWanted, F.existWanted);
               f.dealloc[side](F.playerData);
               out(ppdState(side));
           });
    script(c,
           {"operator delete(EXISTCLOTHES)", "clothes=null"},
           {"Scanner", "EXISTWANTED"}, "w62 dealloc hanya clothes",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.playerData, kPpdClothes, F.existClothes);
               f.dealloc[side](F.playerData);
               out(ppdState(side));
           });
    script(c, {"wanted=null,clothes=null"},
           {"operator delete", "Scanner"},
           "w62 dealloc keduanya null", [&](int side) {
               f.dealloc[side](g_fix[side].playerData);
               out(ppdState(side));
           });
}

DT_TEST(wave62, w62_ppd_alloc,
        "_ZN14CPlayerPedData12AllocateDataEv") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_alloc)) return;
    script(c,
           {"operator new(928)->WANTEDALLOC",
            "CWanted::Initialise(WANTEDALLOC)",
            "operator new(120)->CLOTHESALLOC",
            "CPedClothesDesc::CPedClothesDesc(CLOTHESALLOC)",
            "CPedClothesDesc::Initialise(CLOTHESALLOC)",
            "wantedAllocNonzero=0", "vptr=SCANNERVT+0x10"},
           {}, "w62 alloc keduanya null", [&](int side) {
               f.alloc[side](g_fix[side].playerData);
               out(ppdState(side));
           });
    script(c,
           {"CWanted::Initialise(EXISTWANTED)",
            "CPedClothesDesc::Initialise(EXISTCLOTHES)",
            "existWanted0=165"},
           {"operator new", "CPedClothesDesc::CPedClothesDesc"},
           "w62 alloc keduanya ada quirk", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.playerData, kPpdWanted, F.existWanted);
               wr<void*>(F.playerData, kPpdClothes, F.existClothes);
               f.alloc[side](F.playerData);
               out(ppdState(side));
           });
    script(c,
           {"CWanted::Initialise(EXISTWANTED)",
            "operator new(120)->CLOTHESALLOC"},
           {"operator new(928)"}, "w62 alloc wanted ada clothes null",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.playerData, kPpdWanted, F.existWanted);
               f.alloc[side](F.playerData);
               out(ppdState(side));
           });
    script(c,
           {"operator new(928)->WANTEDALLOC",
            "CPedClothesDesc::Initialise(EXISTCLOTHES)"},
           {"operator new(120)",
            "CPedClothesDesc::CPedClothesDesc"},
           "w62 alloc wanted null clothes ada", [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.playerData, kPpdClothes, F.existClothes);
               f.alloc[side](F.playerData);
               out(ppdState(side));
           });
}

DT_TEST(wave62, w62_pad_bullet,
        "_ZN4CPad22WillBulletHitSomethingEP4CPed") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_pad)) return;
    auto seedPad = [&](int side) {
        g_pre.bone[0] = 1.5f; g_pre.bone[1] = 2.5f;
        g_pre.bone[2] = 3.5f;
        g_pre.camOut1[0] = 10; g_pre.camOut1[1] = 20;
        g_pre.camOut1[2] = 30;
        g_pre.camOut2[0] = 40; g_pre.camOut2[1] = 50;
        g_pre.camOut2[2] = 60;
        (void)side;
    };
    script(c,
           {"CPed::GetTransformedBonePosition(PED,24,0)->"
            "(1.5,2.5,3.5)",
            "CWeaponInfo::GetWeaponInfo(31,1)->WEAPONINFO",
            "CCamera::Find3rdPersonCamTargetVector(CAMERA,123.5,"
            "(1.5,2.5,3.5))->(10,20,30)/(40,50,60)",
            "CWorld::ProcessLineOfSight((10,20,30),(40,50,60),"
            "col=BADPTR,entityIn=null,01100000)->1",
            "ret=1"},
           {}, "w62 pad bullet kena", [&](int side) {
               seedPad(side);
               g_pre.losRet.set({1});
               g_pre.entityPick.set({1});
               out("ret=" + num(f.padBullet[side](
                                 g_fix[side].pad, g_fix[side].ped)));
           });
    script(c, {"ret=0", "ret=1"},
           {}, "w62 pad bullet return &1 quirk", [&](int side) {
               seedPad(side);
               g_pre.losRet.set({0, 2, 3, -1});
               g_pre.entityPick.set({0, 0, 0, 0});
               for (int i = 0; i < 4; ++i)
                   out("ret=" + num(f.padBullet[side](
                                     g_fix[side].pad,
                                     g_fix[side].ped)));
           });
    script(c,
           {"CWeaponInfo::GetWeaponInfo(11,1)",
            "CCamera::Find3rdPersonCamTargetVector(CAMERA,-0.25,"},
           {"GetWeaponInfo(31"},
           "w62 pad bullet slot weapon lain", [&](int side) {
               seedPad(side);
               wr<int32_t>(g_fix[side].ped, kPedWeaponSlot, 0);
               wr<float>(g_fix[side].weaponInfo, 0x08, -0.25f);
               g_pre.losRet.set({0});
               g_pre.entityPick.set({0});
               out("ret=" + num(f.padBullet[side](
                                 g_fix[side].pad, g_fix[side].ped)));
           });
}

DT_TEST(wave62, w62_place_map, "_ZN10CPlaceName9GetForMapEff") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_place)) return;
    auto seedPlace = [&]() {
        g_pre.relDelta[0] = 100; g_pre.relDelta[1] = 200;
        g_pre.relDelta[2] = 300;
    };
    script(c,
           {"CTheZones::FindSmallestZoneForPosition((11,22,0),0)"
            "->ZONE",
            "CZone::GetTranslatedName(ZONE)->GXT", "ret=GXT"},
           {"GetPositionRelativeToOutsideWorld"},
           "w62 place ped null", [&](int side) {
               seedPlace();
               wr<void*>(g_fix[side].players, 0, nullptr);
               g_pre.zonePick.set({1});
               void* ret = f.placeMap[side](g_fix[side].zone, 11, 22);
               out("ret=" + tagPtr(ret));
           });
    script(c,
           {"GetPositionRelativeToOutsideWorld((1,2,3))->"
            "(101,202,303)",
            "FindSmallestZoneForPosition((11,22,303),0)->ZONE2",
            "ret=GXT"},
           {}, "w62 place ped kaki z dipertahankan",
           [&](int side) {
               seedPlace();
               g_pre.zonePick.set({2});
               void* ret = f.placeMap[side](g_fix[side].zone, 11, 22);
               out("ret=" + tagPtr(ret));
           });
    script(c,
           {"GetPositionRelativeToOutsideWorld((10,20,30))->"
            "(110,220,330)",
            "FindSmallestZoneForPosition((-5,7,330),0)->ZONE"},
           {}, "w62 place kendaraan matrix", [&](int side) {
               seedPlace();
               wr<uint8_t>(g_fix[side].ped, kPedFlagByte, 1);
               g_pre.zonePick.set({1});
               void* ret = f.placeMap[side](g_fix[side].zone, -5, 7);
               out("ret=" + tagPtr(ret));
           });
    script(c,
           {"GetPositionRelativeToOutsideWorld((4,5,6))->"
            "(104,205,306)",
            "FindSmallestZoneForPosition((1,2,306),0)->ZONE"},
           {}, "w62 place focus 1", [&](int side) {
               seedPlace();
               g_fix[side].playerInFocus = 1;
               g_pre.zonePick.set({1});
               void* ret = f.placeMap[side](g_fix[side].zone, 1, 2);
               out("ret=" + tagPtr(ret));
           });
    script(c,
           {"FindSmallestZoneForPosition((11,22,303),0)->null",
            "CZone::GetTranslatedName(null)->GXT", "ret=GXT"},
           {}, "w62 place zona null diteruskan", [&](int side) {
               seedPlace();
               g_pre.zonePick.set({0});
               void* ret = f.placeMap[side](g_fix[side].zone, 11, 22);
               out("ret=" + tagPtr(ret));
           });
}

DT_TEST(wave62, w62_stats_react,
        "_ZN6CStats23LoadActionReactionStatsEv") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_stats)) return;
    script(c,
           {"CFileMgr::SetDir(\"\")",
            "CFileMgr::OpenFile(\"DATA\\\\AR_STATS.DAT\",\"rb\")"
            "->4660",
            "CFileLoader::LoadLine(4660)->null",
            "CFileMgr::CloseFile(4660)",
            "r0=1.5", "r3=7", "r58=-2.25"},
           {}, "w62 stats baris data+komentar", [&](int side) {
               g_pre.handle.set({4660});
               g_pre.setLines({"# komentar", "",
                               "0 alpha 1.5", "58 beta -2.25",
                               "3 gamma 0", "3 delta 7"});
               f.statsReact[side]();
               out(reactionState(side));
           });
    script(c,
           {"pre=8.5", "r59=9.5", "r60=960"},
           {}, "w62 stats indeks quirk -1/59", [&](int side) {
               g_pre.handle.set({4661});
               g_pre.setLines({"-1 pre 8.5", "59 post 9.5"});
               f.statsReact[side]();
               out(reactionState(side));
           });
    script(c,
           {"CFileMgr::OpenFile(\"DATA\\\\AR_STATS.DAT\",\"rb\")"
            "->0",
            "CFileLoader::LoadLine(0)->null",
            "CFileMgr::CloseFile(0)", "r0=0.5"},
           {"r0=1.5"}, "w62 stats handle nol tetap loop",
           [&](int side) {
               g_pre.handle.set({0});
               g_pre.setLines({});
               f.statsReact[side]();
               out(reactionState(side));
           });
}

DT_TEST(wave62, w62_pool_slot,
        "_ZN6CPools31MakeSureSlotInObjectPoolIsEmptyEi") {
    using namespace wave62;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_pool)) return;
    script(c, {"flag=-128"},
           {"CWorld::", "RemoveIfThisIsAProjectile",
            "operator new", "vtableSlot1"},
           "w62 pool slot bebas", [&](int side) {
               g_fix[side].flags[1] = 0x80;
               f.poolSlot[side](1);
               out(poolState(side, 1));
           });
    script(c,
           {"CWorld::Remove(STORAGE+0x220)",
            "vtableSlot1(STORAGE+0x220,rw=VEHICLE)"},
           {"RemoveIfThisIsAProjectile", "CWorld::Add",
            "operator new"},
           "w62 pool createdBy 3", [&](int side) {
               unsigned char* o = g_fix[side].storage + kObjStride;
               wr<uint8_t>(o, kObjCreatedBy, 3);
               f.poolSlot[side](1);
               out(poolState(side, 1));
           });
    script(c,
           {"CProjectileInfo::RemoveIfThisIsAProjectile"
            "(STORAGE)->2"},
           {"CWorld::", "operator new", "vtableSlot1"},
           "w62 pool projectile", [&](int side) {
               wr<uint8_t>(g_fix[side].storage, kObjCreatedBy, 4);
               g_pre.projectileRet.set({2});
               f.poolSlot[side](0);
               out(poolState(side, 0));
           });
    script(c,
           {"CProjectileInfo::RemoveIfThisIsAProjectile"
            "(STORAGE+0x440)->0",
            "CObject::operator new(504)->CLONE",
            "CObject::CObject(CLONE,402,0)",
            "CWorld::Remove(STORAGE+0x440)",
            "CWorld::Add(CLONE)",
            "vtableSlot1(STORAGE+0x440,rw=null)",
            "cloneRefs=null", "cloneModel=402"},
           {}, "w62 pool clone slot 2", [&](int side) {
               g_pre.projectileRet.set({0});
               f.poolSlot[side](2);
               out(poolState(side, 2));
           });
}
