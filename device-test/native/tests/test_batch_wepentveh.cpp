// Differential A/B batch besar: slice Weapons +
// Entity/Physics + Vehicle (fan-out Farhan, HEAD
// 19e95df wave171). Klaim 22 simbol, 4.136 byte,
// 12 case, semuanya `reversed`, tepat 1 baris
// ledger, belum terklaim regex DT_TEST
// gen_includes.py saat ditulis, dipanggil literal
// di DT_TEST case-nya.
//
// Audit slice (ledger + regex DT_TEST + 4 case
// tak-terlihat jpeg_huffman_dct_helpers/
// wanted_crimes/generic_matrix_blend/
// w77_nv_texture -- tidak ada simbol slice ini di
// sana): sisa belum-terklaim slice = 94 baris
// (Weapons 34, Entity/Physics 33, Vehicle 27),
// 61.484 byte. Sesudah file ini 72 baris.
// Alasan baru terhadap label blanket keluarga
// (CWeapon/CWaterLevel/Projectile/CObject/D0
// deleting-dtor di daftar hindari wave39-171;
// tidak satu pun 22 simbol ini ditolak per simbol
// direct-bl/gate): pemindaian disasm ab39a4ce
// seluruh 94 baris menunjukkan badan-badan ini
// PLT-only (semua sink lintas-TU lewat GOT,
// kecuali delete virtual lewat vtable fabrikasi
// proyektil) sehingga seluruh badan teramati
// persis di perekam GOT kedua DSO + global
// di-seed in-place per sisi + fabrikasi
// objek/info/pool/kamera. Normalisasi batch34
// cluster F: snap() tidak lagi mencetak 32 bit
// bawah vptr sebagai type (obj+0 adalah vptr
// entity / type CWeapon tergantung klaim), dan
// tag() mengenali pointer DSO sisi itu lewat
// dladdr (nama simbol, awalan rev_ dibuang)
// sehingga vtable base hasil rantai D0 tidak
// lagi "asing" dan tag-nya sama antar sisi. Isi seberang sink
// tidak diklaim. Yang tetap ditolak per simbol
// (tanpa alasan baru): CWeapon::InitialiseWeapons
// 60/ShutdownWeapons 44/UpdateWeapons 28,
// CWaterLevel::HandleBeachToysStuff 72/
// ChangeWaterConfiguration 32/Shutdown 96,
// CProjectileInfo::RemoveNotAdd 112, CopyObjectsCB
// 100, IsOnScreen 148, CObject C1/C2 64.
// Direct-bl tidak diklaim: CHeli/CPlane/CObject/
// CVehicle D0 (D2 direct), CObject ctor keluarga
// (Init direct), PreRenderWater/SetUpWaterFog/
// GetWaterDepth/FireFromCar (sink satu-TU direct),
// DoFixedMachineGuns/FireFixedMachineGuns/
// DoDriveByShootings (direct + rev masih stub
// core-gates, divergensi terbukti dari source),
// CProjectile ctor C1/C2 (blr SetModelIndex lewat
// vtable asli yang baru disimpan badan itu
// sendiri -- seberang sink tidak bisa dipalsukan).
// Sisa besar lain (Fire*/Update/Process*/Render*
// >500 byte orkestrasi) tidak dipaksa.
//
// Bukti badan TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce (samptest, read-only;
// alamat+ukuran sama ledger; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini).
// Tiga divergensi rev terbukti disasm diperbaiki
// di source gelombang ini: (1) ScanThroughBlocks
// urutan titik far-corner dulu + origin terakhir
// (rev lama origin dulu); (2) LaserScopeDot
// RegisterCorona float ekor s2=0,s3=1.5,s4=15
// (rev lama 0,0,0); (3) DoBurnEffect memanggil
// FxPrtMult_c default ctor sebelum ctor 7-float
// (rev lama tidak). Setup gagal eksplisit bila
// fn orig bukan base+alamat ledger, global rev
// hilang, slot GOT sink tidak ada di salah satu
// DSO, atau slot GOT data global menunjuk storage
// selain sisi itu. Global orig di-seed in-place
// base+alamat dynsym, rev via revNamedFn; semua
// region global yang disentuh disimpan dan
// dipulihkan utuh sesudah case. Flag reentransi
// perekam disimpan/dipulihkan di invokeClaim
// (pelajaran wave167-171). Asimetri dinyatakan:
// alamat fabrikasi/global/stack berbeda antar
// sisi secara inheren, perekam mencatat tag +
// bit/hash ternormalisasi; vptr D0 dicatat tag
// VTBL bila sama vtable sisi itu +0x10.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit per mode di doMutate (sekali per
// skrip, di sink pemilik mode pada panggilan
// pertama kecuali dinyatakan lain, pada
// fabrikasi/global klaim yang sedang jalan;
// hasil sink ditangkap sebelum mutasi kecuali
// mode preset). Oracle log+state persis +
// model-check hadir/absen per skrip.
//
// Klaim file ini (22):
//   batch_d0_simple: CDummyObject D0 0x53B290,
//     CProjectile D0 0x5409D8, CMonsterTruck D0
//     0x697DC8, CTrailer D0 0x69E72C
//   batch_d0_vtable_member: CCutsceneObject D0
//     0x550BE4, CBmx D0 0x68A96C, CQuadBike D0
//     0x69DAF4, CTrain D0 0x6A0098, CBike D0
//     0x681784
//   batch_d0_fx: CAutomobile D0 0x66ED78, CBoat
//     D0 0x68CEC8
//   batch_d0_building: CBuilding D0 0x33AD5C
//   batch_proj_remove_loop: RemoveDetonator
//     Projectiles 0x6FEEF4, RemoveAllProjectiles
//     0x700068, RemoveIfThisIsAProjectile 0x70013C
//   batch_proj_remove_one: RemoveProjectile
//     0x6FEFC8
//   batch_break_write: BreakableStreamWrite
//     0x539408
//   batch_weapon_effect: CWeapon::DoWeaponEffect
//     0x706D5C
//   batch_laser: CWeapon::LaserScopeDot 0x706EBC
//   batch_gunshell: CWeapon::AddGunshell 0x70572C
//   batch_scan_blocks: CWaterLevel::
//     ScanThroughBlocks 0x6BB4CC
//   batch_burn: CObject::DoBurnEffect 0x53DC2C
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case
// yang lulus menaikkan tepat simbol daftarnya.
// Unchecked: isi seberang sink, sink memutasi
// slot GOT itu sendiri, alias fabrikasi satu
// sama lain, reentransi lintas klaim, slot
// GOT/global rev di DSO terkunci 12527bfd.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch_wepentveh {

struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };

// ------------------------------------------------------------ klaim
enum Claim {
    kDummyD0, kProjD0, kMonsterD0, kTrailerD0,
    kCutsceneD0, kBmxD0, kQuadD0, kTrainD0, kBikeD0,
    kAutoD0, kBoatD0, kBuildingD0,
    kRmDetonator, kRmAll, kRmIf, kRmOne,
    kBreakWrite, kWeaponFx, kLaser, kGunshell,
    kScanBlocks, kBurn, kNumClaims
};
struct ClaimInfo { const char* mangled; uintptr_t addr; };
const ClaimInfo kClaims[kNumClaims] = {
    {"_ZN12CDummyObjectD0Ev", 0x53B290},
    {"_ZN11CProjectileD0Ev", 0x5409D8},
    {"_ZN13CMonsterTruckD0Ev", 0x697DC8},
    {"_ZN8CTrailerD0Ev", 0x69E72C},
    {"_ZN15CCutsceneObjectD0Ev", 0x550BE4},
    {"_ZN4CBmxD0Ev", 0x68A96C},
    {"_ZN9CQuadBikeD0Ev", 0x69DAF4},
    {"_ZN6CTrainD0Ev", 0x6A0098},
    {"_ZN5CBikeD0Ev", 0x681784},
    {"_ZN11CAutomobileD0Ev", 0x66ED78},
    {"_ZN5CBoatD0Ev", 0x68CEC8},
    {"_ZN9CBuildingD0Ev", 0x33AD5C},
    {"_ZN15CProjectileInfo26RemoveDetonatorProjectilesEv", 0x6FEEF4},
    {"_ZN15CProjectileInfo20RemoveAllProjectilesEv", 0x700068},
    {"_ZN15CProjectileInfo25RemoveIfThisIsAProjectileEP7CObject", 0x70013C},
    {"_ZN15CProjectileInfo16RemoveProjectileEPS_P11CProjectile", 0x6FEFC8},
    {"_Z20BreakableStreamWriteP8RwStreamiPKvii", 0x539408},
    {"_ZN7CWeapon14DoWeaponEffectE7CVectorS0_", 0x706D5C},
    {"_ZN7CWeapon13LaserScopeDotEP7CVectorPf", 0x706EBC},
    {"_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df", 0x70572C},
    {"_ZN11CWaterLevel17ScanThroughBlocksEv", 0x6BB4CC},
    {"_ZN7CObject12DoBurnEffectEv", 0x53DC2C},
};
void* g_claimFn[kNumClaims][2] = {};
int g_curClaim = kDummyD0;
int g_side = 0;
bool g_inClaim = false;
bool g_inRecorder = false;

// ------------------------------------------------------- fabrikasi
alignas(16) unsigned char g_obj[2][0xC80];
alignas(16) unsigned char g_tgt[2][8][0x100];
alignas(16) unsigned char g_pool[2][0x40];
alignas(16) unsigned char g_poolStorage[2][0x600];
unsigned char g_poolFlags[2][0x40];
alignas(16) unsigned char g_breakObj[2][0x100];
alignas(16) unsigned char g_breakInfo[2][0x60];
alignas(16) unsigned char g_breakArr[2][8][0x200];
alignas(16) unsigned char g_rwCam[2][0xC0];
alignas(16) unsigned char g_rwFrame[2][0x40];
alignas(16) unsigned char g_colModel[2][0x40];
alignas(16) unsigned char g_modelInfo[2][0x40];
alignas(16) unsigned char g_weaponInfo[2][0x40];
void* g_fakeVt[2][4] = {};

// Global per sisi (storage asli kedua DSO).
enum Global {
    kGaInfo, kMsAp, kObjPoolPtr, kBldPoolPtr,
    kBreakPlugin, kNumBlocks, kCamera, kCameraAlt,
    kGFx, kGFxMan, kAudio, kModelPtrs, kNumGlobals
};
void* g_global[2][kNumGlobals] = {};
void* g_vtable[2][8] = {}; // cutscene,bmx,quad,train,bike,auto,boat,-
uintptr_t g_dsoBase[2] = {}; // base DSO orig/rev (tag dladdr)
void* g_blockHit[2] = {};

template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
void*& ptrAt(void* base, size_t off) { return at<void*>(base, off); }
int32_t& i32At(void* base, size_t off) { return at<int32_t>(base, off); }
uint32_t& u32At(void* base, size_t off) { return at<uint32_t>(base, off); }
uint16_t& u16At(void* base, size_t off) { return at<uint16_t>(base, off); }
float& f32At(void* base, size_t off) { return at<float>(base, off); }
unsigned char& u8At(void* base, size_t off) {
    return at<unsigned char>(base, off);
}

// ---------------------------------------------------------- outcome
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char b[16]; std::snprintf(b, sizeof b, "%08x", v); return b;
}
std::string fbits(float f) {
    uint32_t u; std::memcpy(&u, &f, 4); return hex32(u);
}
std::string vecStr(const Vec3& v) {
    return "(" + fbits(v.x) + "," + fbits(v.y) + "," + fbits(v.z) + ")";
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    char b[24]; std::snprintf(b, sizeof b, "%016llx",
                              (unsigned long long)h);
    return b;
}

bool inRange(const void* p, const void* base, size_t n, size_t& off) {
    uintptr_t a = reinterpret_cast<uintptr_t>(p);
    uintptr_t b = reinterpret_cast<uintptr_t>(base);
    if (a >= b && a < b + n) { off = a - b; return true; }
    return false;
}
std::string tag(const void* p) {
    if (!p) return "NULL";
    int s = g_side; size_t off = 0;
    if (inRange(p, g_obj[s], sizeof g_obj[s], off))
        return "OBJ+" + num((long long)off);
    for (int i = 0; i < 8; ++i)
        if (inRange(p, g_tgt[s][i], sizeof g_tgt[s][i], off))
            return "TGT" + num(i) + "+" + num((long long)off);
    if (inRange(p, g_poolStorage[s], sizeof g_poolStorage[s], off))
        return "POOLST+" + num((long long)off);
    if (inRange(p, g_pool[s], sizeof g_pool[s], off))
        return "POOL+" + num((long long)off);
    if (inRange(p, g_breakObj[s], sizeof g_breakObj[s], off))
        return "BROBJ+" + num((long long)off);
    if (inRange(p, g_breakInfo[s], sizeof g_breakInfo[s], off))
        return "BRINFO+" + num((long long)off);
    for (int i = 0; i < 8; ++i)
        if (inRange(p, g_breakArr[s][i], sizeof g_breakArr[s][i], off))
            return "BRARR" + num(i) + "+" + num((long long)off);
    if (inRange(p, g_rwCam[s], sizeof g_rwCam[s], off))
        return "RWCAM+" + num((long long)off);
    if (inRange(p, g_rwFrame[s], sizeof g_rwFrame[s], off))
        return "RWFRAME+" + num((long long)off);
    if (inRange(p, g_colModel[s], sizeof g_colModel[s], off))
        return "COL+" + num((long long)off);
    if (inRange(p, g_modelInfo[s], sizeof g_modelInfo[s], off))
        return "MI+" + num((long long)off);
    if (inRange(p, g_weaponInfo[s], sizeof g_weaponInfo[s], off))
        return "WI+" + num((long long)off);
    if (g_global[s][kGaInfo] &&
        inRange(p, g_global[s][kGaInfo], 0x700, off))
        return "GAINFO+" + num((long long)off);
    if (g_global[s][kMsAp] && inRange(p, g_global[s][kMsAp], 0x100, off))
        return "MSAP+" + num((long long)off);
    if (p == g_global[s][kGFx]) return "g_fx";
    if (p == g_global[s][kGFxMan]) return "g_fxMan";
    if (p == g_global[s][kAudio]) return "AudioEngine";
    if (g_global[s][kCamera] &&
        inRange(p, g_global[s][kCamera], 0x980, off))
        return "CAM+" + num((long long)off);
    if (g_global[s][kCameraAlt] &&
        inRange(p, g_global[s][kCameraAlt], 0x980, off))
        return "CAMALT+" + num((long long)off);
    for (int i = 0; i < 7; ++i)
        if (g_vtable[s][i] &&
            p == static_cast<char*>(g_vtable[s][i]) + 0x10)
            return "VTBL" + num(i);
    if (p == g_blockHit[s]) return "BlockHit";
    if (p == g_fakeVt[s]) return "FAKEVT";
    // Pointer ke dalam DSO sisi ini (vtable base rantai
    // D0, fungsi, global): tag dari nama simbol dladdr,
    // awalan rev_ dibuang agar sama antar sisi. Offset
    // dibatasi <0x1000 dari awal simbol (vtable+0x10);
    // di luar itu bukan identifikasi yang jujur.
    if (g_dsoBase[s]) {
        Dl_info info{};
        if (dladdr(p, &info) && info.dli_fbase &&
            reinterpret_cast<uintptr_t>(info.dli_fbase) ==
                g_dsoBase[s] &&
            info.dli_sname && info.dli_saddr) {
            uintptr_t off = reinterpret_cast<uintptr_t>(p) -
                            reinterpret_cast<uintptr_t>(
                                info.dli_saddr);
            if (off < 0x1000) {
                const char* name = info.dli_sname;
                if (std::strncmp(name, "rev_", 4) == 0)
                    name += 4;
                return std::string("DSO:") + name + "+" +
                       num((long long)off);
            }
        }
    }
    return "asing";
}
std::string vptrTag(const void* obj) {
    const void* v = *reinterpret_cast<void* const*>(obj);
    if (v == g_tgt[g_side][7]) return "sentinel";
    return tag(v);
}

// ----------------------------------------------------------- preset
struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int randSeq[16] = {0, 1073741824, 2147483647, 536870912,
                       123456789, 987654321, 42, 2000000000,
                       7, 8, 9, 10, 11, 12, 13, 14};
    bool onScreen[4] = {true, true, true, true};
    int matrixRet = 2;   // tgt idx, -1 null
    int createFxRet = 3; // tgt idx, -1 null
    bool losRet = true;
    Vec3 losCol{11.f, 12.f, 13.f};
    int losHit = 4;      // tgt idx, -1 null
    bool calcRet = true;
    Vec3 calcScreen{21.f, 22.f, 23.f};
    float calcDepth = 40.f, calcHeight = 9.f;
    int findPlayer = 5;  // tgt idx, -1 null
    float weaponRange = 90.f;
    Vec3 transformOff{1000.f, 2000.f, 3000.f};
    Vec3 matMulRet{31.f, 32.f, 33.f};
};
Preset g_pre;
enum Sink {
    sBaseD2, sDelete, sAudioTerm, sRideD1, sMatrixD1, sFxKill,
    sExplosion, sDestroyFx, sClearBlip, sWorldRemove, sReportDest,
    sFindPlayer, sStreamWrite, sMatrixCreate, sCreateMatVec,
    sFxSetMatrix, sCreateFx, sFxCopyParent, sFxPlay, sFxMustCreate,
    sFxConstTime, sMatrixDestroy, sGetWeaponInfo, sNormalise, sLos,
    sCalcScreen, sCorona, sOnScreen, sRand, sPrtMult, sPrtMultDef,
    sAddParticle, sTransformPts, sScanWorld, sVtDelete, sMatMul,
    kNumSinks
};
int g_sinkCount[kNumSinks] = {};
void invokeClaim();
void doMutate(int mode);
bool recActive() { return g_inClaim && !g_inRecorder; }
// Mutasi sekali per skrip di sink pemilik mode.
// Pemetaan mode->sink di tabel kMutateSink.
struct MutateRule { int mode; int sink; int atCount; };
extern const MutateRule kMutateRules[];
extern const int kNumMutateRules;
void tryMutate(int sink) {
    if (g_pre.mutated || !g_pre.mutateMode) return;
    for (int i = 0; i < kNumMutateRules; ++i) {
        const MutateRule& r = kMutateRules[i];
        if (r.mode == g_pre.mutateMode && r.sink == sink &&
            g_sinkCount[sink] == r.atCount) {
            g_pre.mutated = true;
            g_inRecorder = true;
            out("mutasi(mode=" + num(r.mode) + ")");
            g_inRecorder = false;
            doMutate(r.mode);
            return;
        }
    }
}
void logSink(int sink, const std::string& line) {
    ++g_sinkCount[sink];
    g_inRecorder = true;
    out(line);
    g_inRecorder = false;
    tryMutate(sink);
}

// ------------------------------------------------------------- seed
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
void seedCamera(int side, void* cam) {
    if (!cam) return;
    std::memset(cam, 0, 0x980);
    u8At(cam, 0x5F) = 1; // cam index
    // cam[1] front +0x228+0x2E0, source +0x228+0x2EC
    f32At(cam, 0x508) = 0.6f; f32At(cam, 0x50C) = 0.8f;
    f32At(cam, 0x510) = 0.f;
    f32At(cam, 0x514) = 100.f; f32At(cam, 0x518) = 200.f;
    f32At(cam, 0x51C) = 50.f;
    ptrAt(cam, 0x18) = nullptr; // m_pMat
    f32At(cam, 0x8) = 100.f; f32At(cam, 0xC) = 200.f;
    f32At(cam, 0x10) = 50.f;
    ptrAt(cam, 0x930) = g_rwCam[side];
}
void seedBase(int side) {
    fillPattern(g_obj[side], sizeof g_obj[side], 3);
    for (int i = 0; i < 8; ++i)
        fillPattern(g_tgt[side][i], sizeof g_tgt[side][i], 71 + i);
    ptrAt(g_obj[side], 0) = g_tgt[side][7]; // vptr sentinel
    ptrAt(g_obj[side], 0x18) = nullptr;     // m_pMat / fx weapon
    // obj+0 TIDAK dinolkan: untuk entity itu vptr
    // sentinel di atas (menimpanya memotong 32 bit
    // bawah vptr); klaim CWeapon menyetel type-nya
    // sendiri sebelum runClaim.
    // D0 fx fields
    for (size_t o : {0x710, 0x818, 0x820, 0xBB0, 0xBB8})
        ptrAt(g_obj[side], o) = nullptr;
    // entity pos (transform +8), flags +0x28, phys +0x64
    f32At(g_obj[side], 0x8) = 1.f; f32At(g_obj[side], 0xC) = 2.f;
    f32At(g_obj[side], 0x10) = 3.f;
    at<uint64_t>(g_obj[side], 0x28) = 0x100;
    u32At(g_obj[side], 0x64) = 0x20;
    u8At(g_obj[side], 0x5A) = 0; // ent type byte (rocket owner)
    // burn: model index +0x32, burnMult +0x1F4
    at<int16_t>(g_obj[side], 0x32) = 1234;
    f32At(g_obj[side], 0x1F4) = 2.f;
    // projectile globals
    if (g_global[side][kGaInfo])
        std::memset(g_global[side][kGaInfo], 0, 0x700);
    if (g_global[side][kMsAp])
        std::memset(g_global[side][kMsAp], 0, 0x100);
    // pool fabrikasi
    fillPattern(g_pool[side], sizeof g_pool[side], 5);
    fillPattern(g_poolStorage[side], sizeof g_poolStorage[side], 6);
    std::memset(g_poolFlags[side], 0x11, sizeof g_poolFlags[side]);
    ptrAt(g_pool[side], 0) = g_poolStorage[side];
    ptrAt(g_pool[side], 8) = g_poolFlags[side];
    i32At(g_pool[side], 0x14) = 3;
    if (g_global[side][kObjPoolPtr])
        *reinterpret_cast<void**>(g_global[side][kObjPoolPtr]) =
            g_pool[side];
    if (g_global[side][kBldPoolPtr])
        *reinterpret_cast<void**>(g_global[side][kBldPoolPtr]) =
            g_pool[side];
    // breakable
    fillPattern(g_breakObj[side], sizeof g_breakObj[side], 7);
    fillPattern(g_breakInfo[side], sizeof g_breakInfo[side], 8);
    for (int i = 0; i < 8; ++i)
        fillPattern(g_breakArr[side][i], sizeof g_breakArr[side][i],
                    90 + i);
    if (g_global[side][kBreakPlugin])
        *reinterpret_cast<int32_t*>(g_global[side][kBreakPlugin]) = 0x40;
    ptrAt(g_breakObj[side], 0x40) = g_breakInfo[side];
    u16At(g_breakInfo[side], 0x4) = 3;   // numVerts
    ptrAt(g_breakInfo[side], 0x8) = g_breakArr[side][0];
    ptrAt(g_breakInfo[side], 0x10) = g_breakArr[side][1];
    ptrAt(g_breakInfo[side], 0x18) = g_breakArr[side][2];
    u16At(g_breakInfo[side], 0x20) = 2;  // numTris
    ptrAt(g_breakInfo[side], 0x28) = g_breakArr[side][3];
    ptrAt(g_breakInfo[side], 0x30) = g_breakArr[side][4];
    u16At(g_breakInfo[side], 0x38) = 1;  // numGroups
    ptrAt(g_breakInfo[side], 0x48) = g_breakArr[side][5];
    ptrAt(g_breakInfo[side], 0x50) = g_breakArr[side][6];
    ptrAt(g_breakInfo[side], 0x58) = g_breakArr[side][7];
    // water
    if (g_global[side][kNumBlocks])
        *reinterpret_cast<int32_t*>(g_global[side][kNumBlocks]) = 77;
    fillPattern(g_rwCam[side], sizeof g_rwCam[side], 11);
    fillPattern(g_rwFrame[side], sizeof g_rwFrame[side], 12);
    f32At(g_rwCam[side], 0x90) = 0.5f;
    f32At(g_rwCam[side], 0x94) = 0.25f;
    f32At(g_rwCam[side], 0xAC) = 400.f;
    ptrAt(g_rwCam[side], 8) = g_rwFrame[side];
    ptrAt(g_rwFrame[side], 0x20) = g_tgt[side][6];
    seedCamera(side, g_global[side][kCamera]);
    seedCamera(side, g_global[side][kCameraAlt]);
    // g_fx systems
    if (g_global[side][kGFx]) {
        ptrAt(g_global[side][kGFx], 0x28) = g_tgt[side][1];
        ptrAt(g_global[side][kGFx], 0x48) = g_tgt[side][2];
    }
    // model info -> col model bbox
    fillPattern(g_modelInfo[side], sizeof g_modelInfo[side], 13);
    fillPattern(g_colModel[side], sizeof g_colModel[side], 14);
    ptrAt(g_modelInfo[side], 0x30) = g_colModel[side];
    f32At(g_colModel[side], 0) = -1.f; f32At(g_colModel[side], 4) = -2.f;
    f32At(g_colModel[side], 8) = -3.f;
    f32At(g_colModel[side], 0xC) = 3.f; f32At(g_colModel[side], 0x10) = 4.f;
    f32At(g_colModel[side], 0x14) = 5.f;
    if (g_global[side][kModelPtrs])
        reinterpret_cast<void**>(g_global[side][kModelPtrs])[1234] =
            g_modelInfo[side];
    fillPattern(g_weaponInfo[side], sizeof g_weaponInfo[side], 15);
}
// Projectile fabrikasi di pool storage slot idx (stride 0x220):
// vptr fake, pos transform, m_pMat null, flags.
unsigned char* projAt(int side, int idx) {
    unsigned char* p = g_poolStorage[side] + idx * 0x220;
    ptrAt(p, 0) = g_fakeVt[side];
    ptrAt(p, 0x18) = nullptr;
    f32At(p, 0x8) = 10.f + idx; f32At(p, 0xC) = 20.f;
    f32At(p, 0x10) = 30.f;
    at<uint64_t>(p, 0x28) = 0x40;
    return p;
}
void setInfo(int side, int i, int type, void* owner, bool active,
             void* fx) {
    unsigned char* info =
        static_cast<unsigned char*>(g_global[side][kGaInfo]) + i * 0x38;
    i32At(info, 0) = type;
    ptrAt(info, 8) = owner;
    u8At(info, 0x1C) = active ? 1 : 0;
    ptrAt(info, 0x30) = fx;
}
void setMsAp(int side, int i, void* p) {
    reinterpret_cast<void**>(g_global[side][kMsAp])[i] = p;
}

std::string snap() {
    int s = g_side;
    // obj+0: vptr untuk entity, m_eWeaponType untuk
    // CWeapon (tanpa vtable). Cetak yang benar per
    // klaim; jangan pernah cetak vptr mentah.
    bool weapon = g_curClaim == kWeaponFx ||
                  g_curClaim == kLaser ||
                  g_curClaim == kGunshell;
    std::string r =
        "vptr=" +
        (weapon ? std::string("-") : vptrTag(g_obj[s])) +
        ",type=" +
        num(weapon ? i32At(g_obj[s], 0)
                   : (long long)u8At(g_obj[s], 0x5A)) +
        ",fx18=" + tag(ptrAt(g_obj[s], 0x18)) +
        ",fx710=" + tag(ptrAt(g_obj[s], 0x710)) +
        ",fx818=" + tag(ptrAt(g_obj[s], 0x818)) +
        ",fx820=" + tag(ptrAt(g_obj[s], 0x820)) +
        ",fxbb0=" + tag(ptrAt(g_obj[s], 0xBB0)) +
        ",fxbb8=" + tag(ptrAt(g_obj[s], 0xBB8)) +
        ",flags28=" + hex32((uint32_t)at<uint64_t>(g_obj[s], 0x28)) +
        ",numBlocks=" +
        (g_global[s][kNumBlocks]
             ? num(*reinterpret_cast<int32_t*>(g_global[s][kNumBlocks]))
             : std::string("?")) +
        ",poolFree=" + num(i32At(g_pool[s], 0x14)) +
        ",poolFlags=" + hashBytes(g_poolFlags[s], 16) +
        ",brSlot=" + tag(ptrAt(g_breakObj[s], 0x40)) +
        ",brCounts=" + num(u16At(g_breakInfo[s], 4)) + "/" +
        num(u16At(g_breakInfo[s], 0x20)) + "/" +
        num(u16At(g_breakInfo[s], 0x38));
    // gaInfo/msAp ringkas: slot aktif/terisi saja
    r += ",ga=[";
    bool first = true;
    for (int i = 0; i < 32; ++i) {
        unsigned char* info =
            static_cast<unsigned char*>(g_global[s][kGaInfo]) + i * 0x38;
        void* proj = reinterpret_cast<void**>(g_global[s][kMsAp])[i];
        if (!u8At(info, 0x1C) && !proj && !ptrAt(info, 0x30)) continue;
        if (!first) r += ";";
        first = false;
        r += num(i) + ":t" + num(i32At(info, 0)) + "a" +
             num(u8At(info, 0x1C)) + "o" + tag(ptrAt(info, 8)) +
             "fx" + tag(ptrAt(info, 0x30)) + "p" + tag(proj);
        if (proj && inRange(proj, g_poolStorage[s],
                            sizeof g_poolStorage[s], *(size_t[]){0}))
            r += "pf" + hex32((uint32_t)at<uint64_t>(proj, 0x28));
    }
    r += "]";
    return r;
}
void dumpState() {
    std::string r = "state counts=[";
    for (int i = 0; i < kNumSinks; ++i)
        if (g_sinkCount[i]) r += num(i) + ":" + num(g_sinkCount[i]) + ",";
    r += "] " + snap();
    out(r);
}

// ------------------------------------------------------ invoke klaim
Vec3 g_argVec1{1.f, 2.f, 3.f}, g_argVec2{4.f, 5.f, 6.f};
Vec2 g_argVec2d{0.5f, -0.25f};
void* g_argPtr1 = nullptr; // owner / info / object arg
void* g_argPtr2 = nullptr; // projectile arg
float g_argF = 0.75f;
Vec3 g_outPos{0, 0, 0};
float g_outSize = 0;
int g_retInt = -999;
void* g_retPtr = nullptr;
void invokeClaim() {
    bool saved = g_inClaim;
    g_inClaim = true;
    void* fn = g_claimFn[g_curClaim][g_side];
    switch (g_curClaim) {
    case kDummyD0: case kProjD0: case kMonsterD0: case kTrailerD0:
    case kCutsceneD0: case kBmxD0: case kQuadD0: case kTrainD0:
    case kBikeD0: case kAutoD0: case kBoatD0:
        reinterpret_cast<void (*)(void*)>(fn)(g_obj[g_side]);
        break;
    case kBuildingD0:
        reinterpret_cast<void (*)(void*)>(fn)(g_argPtr1);
        break;
    case kRmDetonator: case kRmAll:
        reinterpret_cast<void (*)()>(fn)();
        break;
    case kRmIf:
        g_retInt = reinterpret_cast<int (*)(void*)>(fn)(g_argPtr1);
        break;
    case kRmOne:
        reinterpret_cast<void (*)(void*, void*)>(fn)(g_argPtr1, g_argPtr2);
        break;
    case kBreakWrite:
        g_retPtr = reinterpret_cast<void* (*)(void*, int, const void*,
                                              int, int)>(fn)(
            g_tgt[g_side][0], 111, g_breakObj[g_side], 222, 333);
        break;
    case kWeaponFx:
        reinterpret_cast<void (*)(void*, Vec3, Vec3)>(fn)(
            g_obj[g_side], g_argVec1, g_argVec2);
        break;
    case kLaser:
        g_retInt = reinterpret_cast<int (*)(void*, Vec3*, float*)>(fn)(
            g_obj[g_side], &g_outPos, &g_outSize);
        break;
    case kGunshell:
        reinterpret_cast<void (*)(void*, void*, const Vec3*,
                                  const Vec2*, float)>(fn)(
            g_obj[g_side], g_argPtr1, &g_argVec1, &g_argVec2d, g_argF);
        break;
    case kScanBlocks:
        reinterpret_cast<void (*)()>(fn)();
        break;
    case kBurn:
        reinterpret_cast<void (*)(void*)>(fn)(g_obj[g_side]);
        break;
    default:
        break;
    }
    g_inClaim = saved;
    g_inRecorder = true;
    out("ret int=" + num(g_retInt) + " ptr=" + tag(g_retPtr) +
        " outPos=" + vecStr(g_outPos) + " outSize=" + fbits(g_outSize));
    g_inRecorder = false;
}

// ---------------------------------------------------------- perekam
// Semantik perekam dinyatakan: hasil preset ditangkap sebelum
// mutasi; FxPrtMult ctor menulis 7 float argumennya; Normalise
// menormalkan in-place (front tak-nol di skrip); TransformPoints
// menulis in+offset preset; CalcScreen/LOS menulis out preset.
void rec_void1(int sink, const char* name, void* a) {
    if (!recActive()) return;
    logSink(sink, std::string(name) + "[sink](a=" + tag(a) +
                      ",vptr=" +
                      (a == g_obj[g_side] ? vptrTag(a) : std::string("-")) +
                      "," + snap() + ")");
}
void rec_CD2(void* a) { rec_void1(sBaseD2, "CDummyD2", a); }
void rec_CObjectD2(void* a) { rec_void1(sBaseD2, "CObjectD2", a); }
void rec_CAutoD2(void* a) { rec_void1(sBaseD2, "CAutomobileD2", a); }
void rec_CBikeD2(void* a) { rec_void1(sBaseD2, "CBikeD2", a); }
void rec_CVehicleD2(void* a) { rec_void1(sBaseD2, "CVehicleD2", a); }
void rec_CEntityD2(void* a) { rec_void1(sBaseD2, "CEntityD2", a); }
void rec_CDummydl(void* a) { rec_void1(sDelete, "CDummyDelete", a); }
void rec_CObjectdl(void* a) { rec_void1(sDelete, "CObjectDelete", a); }
void rec_CVehicledl(void* a) { rec_void1(sDelete, "CVehicleDelete", a); }
void rec_AudioTerm(void* a) { rec_void1(sAudioTerm, "AudioTerminate", a); }
void rec_RideD1(void* a) { rec_void1(sRideD1, "RideAnimD1", a); }
void rec_MatrixD1(void* a) { rec_void1(sMatrixD1, "CMatrixD1", a); }
void rec_FxKill(void* a) { rec_void1(sFxKill, "FxKill", a); }
void rec_VtDelete(void* a) { rec_void1(sVtDelete, "VtDelete", a); }
void rec_FxCopyParent(void* a) { rec_void1(sFxCopyParent, "FxCopyParent", a); }
void rec_FxPlay(void* a) { rec_void1(sFxPlay, "FxPlay", a); }
void rec_WorldRemove(void* a) { rec_void1(sWorldRemove, "WorldRemove", a); }
void rec_MatrixDestroy(void* a) {
    rec_void1(sMatrixDestroy, "RwMatrixDestroy", a);
}
void rec_Explosion(void* a, void* b, int type, Vec3 pos, unsigned j,
                   unsigned char h1, float f, unsigned char h2) {
    if (!recActive()) return;
    logSink(sExplosion,
            "AddExplosion[sink](a=" + tag(a) + ",b=" + tag(b) +
                ",type=" + num(type) + ",pos=" + vecStr(pos) +
                ",j=" + num(j) + ",h1=" + num(h1) +
                ",f=" + fbits(f) + ",h2=" + num(h2) + "," + snap() + ")");
}
void rec_DestroyFx(void* a, void* b) {
    if (!recActive()) return;
    logSink(sDestroyFx, "DestroyFxSystem[sink](a=" + tag(a) +
                            ",b=" + tag(b) + "," + snap() + ")");
}
void rec_ClearBlip(int a, int b) {
    if (!recActive()) return;
    logSink(sClearBlip, "ClearBlip[sink](type=" + num(a) +
                            ",handle=" + num(b) + "," + snap() + ")");
}
void rec_ReportDest(void* a, void* b) {
    if (!recActive()) return;
    logSink(sReportDest, "ReportObjectDestruction[sink](a=" + tag(a) +
                             ",b=" + tag(b) + "," + snap() + ")");
}
void* rec_FindPlayer(int idx) {
    if (!recActive()) return nullptr;
    void* ret = g_pre.findPlayer < 0 ? nullptr
                                     : g_tgt[g_side][g_pre.findPlayer];
    logSink(sFindPlayer, "FindPlayerPed[sink](idx=" + num(idx) +
                             ",ret=" + tag(ret) + "," + snap() + ")");
    return ret;
}
void* rec_StreamWrite(void* stream, const void* data, unsigned len) {
    if (!recActive()) return stream;
    std::string what;
    if (data == &ptrAt(g_breakObj[g_side], 0x40))
        what = "slot->" + tag(ptrAt(g_breakObj[g_side], 0x40));
    else if (data == g_breakInfo[g_side])
        what = "info counts=" + num(u16At(g_breakInfo[g_side], 4)) +
               "/" + num(u16At(g_breakInfo[g_side], 0x20)) + "/" +
               num(u16At(g_breakInfo[g_side], 0x38)) +
               " ptrs=" + tag(ptrAt(g_breakInfo[g_side], 8)) + "," +
               tag(ptrAt(g_breakInfo[g_side], 0x10)) + "," +
               tag(ptrAt(g_breakInfo[g_side], 0x18)) + "," +
               tag(ptrAt(g_breakInfo[g_side], 0x28)) + "," +
               tag(ptrAt(g_breakInfo[g_side], 0x30)) + "," +
               tag(ptrAt(g_breakInfo[g_side], 0x48)) + "," +
               tag(ptrAt(g_breakInfo[g_side], 0x50)) + "," +
               tag(ptrAt(g_breakInfo[g_side], 0x58));
    else if (len == 8 &&
             tag(*reinterpret_cast<void* const*>(data)) != "asing")
        // 8 byte berisi pointer fabrikasi (slot info offset
        // plugin lain): hash alamat mentah pasti beda antar
        // sisi; log tag targetnya (batch36).
        what = "slot->" +
               tag(*reinterpret_cast<void* const*>(data));
    else
        what = "data=" + tag(data) + " hash=" +
               hashBytes(static_cast<const unsigned char*>(data),
                         len <= 0x200 ? len : 0x200);
    logSink(sStreamWrite, "RwStreamWrite[sink](stream=" + tag(stream) +
                              ",len=" + num(len) + "," + what + "," +
                              snap() + ")");
    return stream;
}
void* rec_MatrixCreate() {
    if (!recActive()) return nullptr;
    void* ret = g_pre.matrixRet < 0 ? nullptr
                                    : g_tgt[g_side][g_pre.matrixRet];
    logSink(sMatrixCreate,
            "RwMatrixCreate[sink](ret=" + tag(ret) + "," + snap() + ")");
    return ret;
}
void rec_CreateMatVec(void* fx, void* mat, Vec3* pos, Vec3* dir) {
    if (!recActive()) return;
    logSink(sCreateMatVec,
            "CreateMatFromVec[sink](fx=" + tag(fx) +
                ",mat=" + tag(mat) + ",pos=" + vecStr(*pos) +
                ",dir=" + vecStr(*dir) + "," + snap() + ")");
}
void rec_FxSetMatrix(void* a, void* b) {
    if (!recActive()) return;
    logSink(sFxSetMatrix, "FxSetMatrix[sink](a=" + tag(a) +
                              ",b=" + tag(b) + "," + snap() + ")");
}
void* rec_CreateFx(void* man, const char* name, Vec3* pos, void* mat,
                   unsigned char h) {
    if (!recActive()) return nullptr;
    void* ret = g_pre.createFxRet < 0
                    ? nullptr
                    : g_tgt[g_side][g_pre.createFxRet];
    logSink(sCreateFx, "CreateFxSystem[sink](man=" + tag(man) +
                           ",name=" + std::string(name ? name : "NULL") +
                           ",pos=" + vecStr(*pos) +
                           ",mat=" + tag(mat) + ",h=" + num(h) +
                           ",ret=" + tag(ret) + "," + snap() + ")");
    return ret;
}
void rec_FxMustCreate(void* a, unsigned char h) {
    if (!recActive()) return;
    logSink(sFxMustCreate, "FxSetMustCreatePrts[sink](a=" + tag(a) +
                               ",h=" + num(h) + "," + snap() + ")");
}
void rec_FxConstTime(void* a, unsigned char h, float f) {
    if (!recActive()) return;
    logSink(sFxConstTime, "FxSetConstTime[sink](a=" + tag(a) +
                              ",h=" + num(h) + ",f=" + fbits(f) + "," +
                              snap() + ")");
}
void* rec_GetWeaponInfo(int type, signed char skill) {
    if (!recActive()) return nullptr;
    f32At(g_weaponInfo[g_side], 8) = g_pre.weaponRange;
    logSink(sGetWeaponInfo,
            "GetWeaponInfo[sink](type=" + num(type) +
                ",skill=" + num(skill) +
                ",range=" + fbits(g_pre.weaponRange) + "," + snap() + ")");
    return g_weaponInfo[g_side];
}
float rec_Normalise(Vec3* v) {
    if (!recActive()) return 0;
    Vec3 in = *v;
    float mag = std::sqrt(in.x * in.x + in.y * in.y + in.z * in.z);
    if (mag > 0) { v->x /= mag; v->y /= mag; v->z /= mag; }
    logSink(sNormalise, "CVectorNormalise[sink](in=" + vecStr(in) +
                            ",out=" + vecStr(*v) + "," + snap() + ")");
    return mag;
}
bool rec_Los(const Vec3& a, const Vec3& b, void* col, void** hit,
             bool b1, bool b2, bool b3, bool b4, bool b5, bool b6,
             bool b7, bool b8) {
    if (!recActive()) return false;
    bool ret = g_pre.losRet;
    if (ret) {
        // CColPoint pos di +0
        *reinterpret_cast<Vec3*>(col) = g_pre.losCol;
        *hit = g_pre.losHit < 0 ? nullptr : g_tgt[g_side][g_pre.losHit];
    }
    logSink(sLos, "ProcessLineOfSight[sink](a=" + vecStr(a) +
                      ",b=" + vecStr(b) + ",flags=" + num(b1) + num(b2) +
                      num(b3) + num(b4) + num(b5) + num(b6) + num(b7) +
                      num(b8) + ",ret=" + num(ret) +
                      ",col=" + vecStr(*reinterpret_cast<Vec3*>(col)) +
                      ",hit=" + tag(*hit) + "," + snap() + ")");
    return ret;
}
bool rec_CalcScreen(const Vec3& pos, Vec3* screen, float* depth,
                    float* height, bool b1, bool b2) {
    if (!recActive()) return false;
    bool ret = g_pre.calcRet;
    Vec3 inScreen = *screen; (void)inScreen;
    if (ret) {
        *screen = g_pre.calcScreen;
        *depth = g_pre.calcDepth;
        *height = g_pre.calcHeight;
    }
    logSink(sCalcScreen,
            // inScreen tidak di-log: isi out-param sebelum
            // ditulis adalah uninit caller (orig=pos karena
            // reuse stack, rev=0; batch36).
            "CalcScreenCoors[sink](pos=" + vecStr(pos) +
                ",flags=" + num(b1) + num(b2) + ",ret=" + num(ret) +
                ",screen=" + vecStr(*screen) +
                ",depth=" + fbits(*depth) +
                ",height=" + fbits(*height) + "," + snap() + ")");
    return ret;
}
void rec_Corona(uint64_t id, void* ent, unsigned char r, unsigned char g,
                unsigned char b, unsigned char a, const Vec3& pos,
                float f1, float f2, unsigned char h1, unsigned char h2,
                unsigned char h3, unsigned char h4, unsigned char h5,
                float f3, bool b1, float f4, bool b2, float f5, bool b3,
                bool b4) {
    if (!recActive()) return;
    // id = this+7: normalisasi selisih terhadap obj
    long long idOff = (long long)(id - reinterpret_cast<uintptr_t>(
                                            g_obj[g_side]));
    logSink(sCorona,
            "RegisterCorona[sink](idOff=" + num(idOff) +
                ",ent=" + tag(ent) + ",rgba=" + num(r) + "/" + num(g) +
                "/" + num(b) + "/" + num(a) + ",pos=" + vecStr(pos) +
                ",f=" + fbits(f1) + "/" + fbits(f2) + "/" + fbits(f3) +
                "/" + fbits(f4) + "/" + fbits(f5) +
                ",h=" + num(h1) + num(h2) + num(h3) + num(h4) + num(h5) +
                ",b=" + num(b1) + num(b2) + num(b3) + num(b4) + "," +
                snap() + ")");
}
bool rec_OnScreen(void* a) {
    if (!recActive()) return false;
    int idx = g_sinkCount[sOnScreen] > 3 ? 3 : g_sinkCount[sOnScreen];
    bool ret = g_pre.onScreen[idx];
    logSink(sOnScreen, "GetIsOnScreen[sink](a=" + tag(a) +
                           ",ret=" + num(ret) + "," + snap() + ")");
    return ret;
}
int rec_Rand() {
    if (!recActive()) return 0;
    int idx = g_sinkCount[sRand] > 15 ? 15 : g_sinkCount[sRand];
    int ret = g_pre.randSeq[idx];
    logSink(sRand, "rand[sink](ret=" + num(ret) + "," + snap() + ")");
    return ret;
}
void rec_PrtMult(void* a, float f1, float f2, float f3, float f4,
                 float f5, float f6, float f7) {
    if (!recActive()) return;
    float vals[7] = {f1, f2, f3, f4, f5, f6, f7};
    std::memcpy(a, vals, sizeof vals);
    // a = FxPrtMult lokal stack caller: tag asing jujur
    // tapi bukan pointer asing klaim; normalisasi STACK.
    logSink(sPrtMult, "FxPrtMultCtor[sink](a=" +
                          (tag(a) == "asing" ? std::string("STACK")
                                             : tag(a)) +
                          ",f=" +
                          fbits(f1) + "/" + fbits(f2) + "/" + fbits(f3) +
                          "/" + fbits(f4) + "/" + fbits(f5) + "/" +
                          fbits(f6) + "/" + fbits(f7) + "," + snap() + ")");
}
void rec_PrtMultDef(void* a) {
    if (!recActive()) return;
    float vals[7] = {9.f, 9.f, 9.f, 9.f, 9.f, 9.f, 9.f};
    std::memcpy(a, vals, sizeof vals);
    logSink(sPrtMultDef,
            "FxPrtMultDefaultCtor[sink](a=" +
                (tag(a) == "asing" ? std::string("STACK") : tag(a)) +
                "," + snap() + ")");
}
void rec_AddParticle(void* sys, Vec3* pos, Vec3* vel, float f0,
                     void* mult, float f1, float f2, float f3,
                     unsigned char h) {
    if (!recActive()) return;
    float mv[7];
    std::memcpy(mv, mult, sizeof mv);
    std::string ms;
    for (float v : mv) ms += fbits(v) + "/";
    logSink(sAddParticle,
            "FxAddParticle[sink](sys=" + tag(sys) +
                ",pos=" + vecStr(*pos) + ",vel=" + vecStr(*vel) +
                ",f0=" + fbits(f0) + ",mult=" + ms +
                ",f=" + fbits(f1) + "/" + fbits(f2) + "/" + fbits(f3) +
                ",h=" + num(h) + "," + snap() + ")");
}
Vec3 rec_MatMul(const void* mat, const Vec3& v) {
    if (!recActive()) return Vec3{0, 0, 0};
    Vec3 ret = g_pre.matMulRet;
    logSink(sMatMul, "MatrixMulVector[sink](mat=" + tag(mat) +
                         ",v=" + vecStr(v) + ",ret=" + vecStr(ret) + "," +
                         snap() + ")");
    return ret;
}
void rec_TransformPts(Vec3* outP, const Vec3* inP, int count,
                      const void* mat) {
    if (!recActive()) return;
    std::string pts;
    for (int i = 0; i < count; ++i) pts += vecStr(inP[i]) + ";";
    Vec3 off = g_pre.transformOff;
    logSink(sTransformPts,
            "RwV3dTransformPoints[sink](count=" + num(count) +
                ",mat=" + tag(mat) + ",in=" + pts + "," + snap() + ")");
    for (int i = 0; i < count; ++i) {
        outP[i].x = inP[i].x + off.x;
        outP[i].y = inP[i].y + off.y;
        outP[i].z = inP[i].z + off.z;
    }
}
void rec_ScanWorld(const Vec2* pts, int count, void* cb) {
    if (!recActive()) return;
    std::string ps;
    for (int i = 0; i < count; ++i)
        ps += "(" + fbits(pts[i].x) + "," + fbits(pts[i].y) + ");";
    logSink(sScanWorld, "ScanWorld[sink](count=" + num(count) +
                            ",cb=" + tag(cb) + ",pts=" + ps + "," +
                            snap() + ")");
}

// ----------------------------------------------------------- mutasi
const MutateRule kMutateRules[] = {
    {11, sFxKill, 1},       {12, sBaseD2, 1},
    {13, sAudioTerm, 1},    {21, sExplosion, 1},
    {22, sDestroyFx, 1},    {23, sFxKill, 1},
    {24, sWorldRemove, 1},  {31, sExplosion, 1},
    {32, sFxKill, 1},       {33, sFindPlayer, 1},
    {41, sStreamWrite, 2},  {42, sStreamWrite, 1},
    {43, sStreamWrite, 1},  {51, sMatrixCreate, 1},
    {52, sCreateFx, 1},     {53, sCreateMatVec, 1},
    {61, sGetWeaponInfo, 1},{62, sLos, 1},
    {63, sCalcScreen, 1},   {71, sOnScreen, 1},
    {72, sRand, 1},         {73, sAddParticle, 1},
    {81, sTransformPts, 1}, {82, sScanWorld, 1},
    {91, sRand, 1},         {92, sAddParticle, 1},
    {93, sMatMul, 1},
};
const int kNumMutateRules =
    sizeof(kMutateRules) / sizeof(kMutateRules[0]);
void doMutate(int mode) {
    int s = g_side;
    switch (mode) {
    case 11: ptrAt(g_obj[s], 0xBB0) = g_tgt[s][4]; break;
    case 13: ptrAt(g_obj[s], 0) = g_tgt[s][7]; break;
    case 21:
        setInfo(s, 2, 39, g_tgt[s][0], false, nullptr);
        setInfo(s, 3, 39, g_tgt[s][1], true, g_tgt[s][2]);
        setMsAp(s, 3, projAt(s, 3));
        setMsAp(s, 1, projAt(s, 4));
        break;
    case 22:
        setInfo(s, 5, 16, g_tgt[s][0], true, g_tgt[s][2]);
        setMsAp(s, 5, projAt(s, 5));
        setMsAp(s, 2, projAt(s, 4));
        break;
    case 23: setMsAp(s, 2, projAt(s, 3)); break;
    case 31: {
        unsigned char* info = static_cast<unsigned char*>(g_argPtr1);
        ptrAt(info, 8) = g_tgt[s][6];
        ptrAt(info, 0x30) = g_tgt[s][4];
        i32At(info, 0) = 18;
        break;
    }
    case 33: {
        unsigned char* info = static_cast<unsigned char*>(g_argPtr1);
        ptrAt(info, 8) = g_tgt[s][6];
        break;
    }
    case 41:
        u16At(g_breakInfo[s], 4) = 1;
        u16At(g_breakInfo[s], 0x20) = 1;
        u16At(g_breakInfo[s], 0x38) = 2;
        ptrAt(g_breakInfo[s], 8) = g_breakArr[s][7];
        break;
    case 43: ptrAt(g_breakObj[s], 0x40) = nullptr; break;
    case 51:
        ptrAt(g_obj[s], 0x18) =
            ptrAt(g_obj[s], 0x18) ? nullptr : (void*)g_tgt[s][4];
        break;
    case 53: i32At(g_obj[s], 0) = 41; break;
    case 61:
        for (void* cam : {g_global[s][kCamera], g_global[s][kCameraAlt]}) {
            if (!cam) continue;
            f32At(cam, 0x508) = 0.f; f32At(cam, 0x50C) = 1.f;
            f32At(cam, 0x514) = 7.f;
        }
        g_pre.weaponRange = 10.f;
        break;
    case 62:
        g_outPos = Vec3{99.f, 98.f, 97.f};
        g_outSize = 66.f;
        break;
    case 71:
        f32At(g_obj[s], 0x8) = 500.f;
        for (void* cam : {g_global[s][kCamera], g_global[s][kCameraAlt]})
            if (cam) f32At(cam, 0x8) = 500.f;
        break;
    case 72: i32At(g_obj[s], 0) = i32At(g_obj[s], 0) == 25 ? 22 : 25;
        break;
    case 81:
        f32At(g_rwCam[s], 0xAC) = 10.f;
        f32At(g_rwCam[s], 0x90) = 9.f;
        if (g_global[s][kNumBlocks])
            *reinterpret_cast<int32_t*>(g_global[s][kNumBlocks]) = 55;
        break;
    case 91:
        f32At(g_obj[s], 0x1F4) = 0.f;
        f32At(g_colModel[s], 0xC) = 100.f;
        ptrAt(g_obj[s], 0x18) = g_tgt[s][6];
        break;
    case 93:
        if (g_global[s][kGFx]) ptrAt(g_global[s][kGFx], 0x48) =
            g_tgt[s][5];
        break;
    case 12: case 24: case 32: case 42: case 52:
    case 63: case 73: case 82: case 92:
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    default: break;
    }
}


// ------------------------------------------------------------ GOT
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return slots;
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
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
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
            const auto* sy = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + sy->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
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
        if (mprotect(reinterpret_cast<void*>(page),
                     (size_t)ps + sizeof(void*),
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
    std::vector<std::pair<void*, std::vector<unsigned char>>> saved;
    void saveRegion(void* p, size_t n) {
        if (!p) return;
        for (auto& kv : saved)
            if (kv.first == p) return;
        saved.emplace_back(
            p, std::vector<unsigned char>(
                   static_cast<unsigned char*>(p),
                   static_cast<unsigned char*>(p) + n));
    }
    ~Sides() {
        for (auto& p : patches) p.restore();
        for (auto& kv : saved)
            std::memcpy(kv.first, kv.second.data(), kv.second.size());
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    bool ok = true;
    for (int i = 0; i < kNumClaims; ++i) {
        g_claimFn[i][0] = c.origFn(kClaims[i].mangled);
        g_claimFn[i][1] = c.revFn(kClaims[i].mangled);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) ok = false;
    }
    c.check(ok, "batch fn orig/rev 22 klaim");
    if (!ok) return false;
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    g_dsoBase[0] = base;
    g_dsoBase[1] = dsoBase(g_claimFn[0][1]);
    ok = base != 0;
    for (int i = 0; i < kNumClaims; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(g_claimFn[i][0]) ==
                       base + kClaims[i].addr;
    c.check(ok, "batch orig alamat ledger");
    if (!ok) return false;
    // Global: orig base+alamat dynsym, rev revNamedFn.
    struct GInfo { uintptr_t addr; const char* revName; size_t saveSize; };
    const GInfo ginfo[kNumGlobals] = {
        {0xD29508, "rev_gaProjectileInfo", 0x700},
        {0xD29C08, "rev__ZN15CProjectileInfo15ms_apProjectileE", 0x100},
        {0xBC3BD0, "rev__ZN6CPools14ms_pObjectPoolE", 8},
        {0xBC3BC8, "rev__ZN6CPools16ms_pBuildingPoolE", 8},
        {0xC326F0, "rev_g_BreakablePlugin", 4},
        {0xCBCBD8,
         "rev__ZN11CWaterLevel35m_NumBlocksOutsideWorldToBeRenderedE", 4},
        {0xBBA8D0, "rev_TheCamera", 0x980},
        {0, "rev__ZN7CCamera9TheCameraE", 0x980},
        {0xA062A8, "rev_g_fx", 0x50},
        {0xA06380, "rev_g_fxMan", 0},
        {0xBB65F8, "rev_AudioEngine", 0},
        {0xB666E0, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", 0},
    };
    for (int i = 0; i < kNumGlobals; ++i) {
        g_global[0][i] = ginfo[i].addr
                             ? reinterpret_cast<void*>(base + ginfo[i].addr)
                             : nullptr;
        g_global[1][i] = c.revNamedFn(ginfo[i].revName);
        // Kamera alt hanya ada di rev (nama asm WaterLevel);
        // orig memakai TheCamera yang sama.
        if (i == kCameraAlt) g_global[0][i] = nullptr;
        else if (!g_global[1][i]) ok = false;
        if (ginfo[i].saveSize) {
            s.saveRegion(g_global[0][i], ginfo[i].saveSize);
            s.saveRegion(g_global[1][i], ginfo[i].saveSize);
        }
    }
    // ms_modelInfoPtrs[1234] disimpan terpisah.
    for (int side = 0; side < 2; ++side)
        if (g_global[side][kModelPtrs])
            s.saveRegion(
                &reinterpret_cast<void**>(g_global[side][kModelPtrs])[1234],
                8);
    c.check(ok, "batch global orig/rev");
    if (!ok) return false;
    // Vtable D0 + BlockHit.
    const uintptr_t vtAddr[7] = {0x830F00, 0x83C060, 0x83CBA8, 0x83D048,
                                 0x83BE30, 0x83BB40, 0x83C290};
    const char* vtRev[7] = {
        "rev__ZTV15CCutsceneObject", "rev__ZTV4CBmx",
        "rev__ZTV9CQuadBike", "rev__ZTV6CTrain", "rev__ZTV5CBike",
        "rev__ZTV11CAutomobile", "rev__ZTV5CBoat"};
    for (int i = 0; i < 7; ++i) {
        g_vtable[0][i] = reinterpret_cast<void*>(base + vtAddr[i]);
        g_vtable[1][i] = c.revNamedFn(vtRev[i]);
        if (!g_vtable[1][i]) ok = false;
    }
    g_blockHit[0] = reinterpret_cast<void*>(base + 0x6BCE60);
    g_blockHit[1] = c.revNamedFn("rev__ZN11CWaterLevel8BlockHitEii");
    if (!g_blockHit[1]) ok = false;
    c.check(ok, "batch vtable/blockhit rev");
    if (!ok) return false;
    for (int side = 0; side < 2; ++side) {
        g_fakeVt[side][0] = reinterpret_cast<void*>(&rec_VtDelete);
        g_fakeVt[side][1] = reinterpret_cast<void*>(&rec_VtDelete);
        g_fakeVt[side][2] = reinterpret_cast<void*>(&rec_VtDelete);
        g_fakeVt[side][3] = reinterpret_cast<void*>(&rec_VtDelete);
    }
    // Slot GOT data global: nama polos di orig menunjuk storage
    // orig; nama rev_ di rev menunjuk storage rev; nama polos
    // di rev (bila ada) wajib menunjuk storage rev juga.
    struct DataSlot { const char* name; int global; };
    const DataSlot dataSlots[] = {
        {"gaProjectileInfo", kGaInfo},
        {"_ZN15CProjectileInfo15ms_apProjectileE", kMsAp},
        {"_ZN6CPools14ms_pObjectPoolE", kObjPoolPtr},
        {"_ZN6CPools16ms_pBuildingPoolE", kBldPoolPtr},
        {"g_BreakablePlugin", kBreakPlugin},
        {"_ZN11CWaterLevel35m_NumBlocksOutsideWorldToBeRenderedE",
         kNumBlocks},
        {"TheCamera", kCamera},
        {"_ZN7CCamera9TheCameraE", kCameraAlt},
        {"g_fx", kGFx},
        {"g_fxMan", kGFxMan},
        {"AudioEngine", kAudio},
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", kModelPtrs},
    };
    for (const DataSlot& ds : dataSlots) {
        if (g_global[0][ds.global])
            for (void** slot : findGotSlots(g_claimFn[0][0], ds.name))
                if (*slot != g_global[0][ds.global]) ok = false;
        if (g_global[1][ds.global]) {
            const std::string revName = std::string("rev_") + ds.name;
            for (void** slot :
                 findGotSlots(g_claimFn[0][1], revName.c_str()))
                if (*slot != g_global[1][ds.global]) ok = false;
            for (void** slot : findGotSlots(g_claimFn[0][1], ds.name))
                if (*slot != g_global[1][ds.global]) ok = false;
        }
    }
    c.check(ok, "batch slot GOT data global kedua DSO");
    if (!ok) return false;
    auto patchSink = [&](std::initializer_list<const char*> aliases,
                         void* value, int found[2]) {
        for (const char* name : aliases) {
            for (int side = 0; side < 2; ++side) {
                const std::string names[2] = {
                    name, std::string("rev_") + name};
                for (const std::string& n : names) {
                    for (void** slot :
                         findGotSlots(g_claimFn[0][side], n.c_str())) {
                        ++found[side];
                        bool dup = false;
                        for (auto& p : s.patches)
                            if (p.slot == slot) dup = true;
                        if (dup) continue;
                        s.patches.emplace_back();
                        if (!s.patches.back().apply(slot, value))
                            ok = false;
                    }
                }
            }
        }
    };
    auto requireSink = [&](std::initializer_list<const char*> aliases,
                           void* value, const char* what) {
        int found[2] = {0, 0};
        patchSink(aliases, value, found);
        bool good = found[0] >= 1 && found[1] >= 1;
        c.check(good, what);
        if (!good) ok = false;
    };
using Names = std::initializer_list<const char*>;
#define SINK(names, fn) \
    requireSink(names, reinterpret_cast<void*>(&fn), "batch GOT " #fn)
    SINK({"_ZN6CDummyD2Ev"}, rec_CD2);
    SINK({"_ZN7CObjectD2Ev"}, rec_CObjectD2);
    SINK({"_ZN11CAutomobileD2Ev"}, rec_CAutoD2);
    SINK({"_ZN5CBikeD2Ev"}, rec_CBikeD2);
    SINK({"_ZN8CVehicleD2Ev"}, rec_CVehicleD2);
    SINK({"_ZN7CEntityD2Ev"}, rec_CEntityD2);
    SINK({"_ZN6CDummydlEPv"}, rec_CDummydl);
    SINK({"_ZN7CObjectdlEPv"}, rec_CObjectdl);
    SINK({"_ZN8CVehicledlEPv"}, rec_CVehicledl);
    SINK({"_ZN21CAEVehicleAudioEntity9TerminateEv"}, rec_AudioTerm);
    SINK((Names{"_ZN13CRideAnimDataD1Ev", "_ZN13CRideAnimDataD2Ev"}), rec_RideD1);
    SINK((Names{"_ZN7CMatrixD1Ev", "_ZN7CMatrixD2Ev"}), rec_MatrixD1);
    SINK({"_ZN10FxSystem_c4KillEv"}, rec_FxKill);
    SINK({"_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType"
          "7CVectorjhfh"}, rec_Explosion);
    SINK({"_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c"},
         rec_DestroyFx);
    SINK({"_ZN6CRadar18ClearBlipForEntityE9eBlipTypei"}, rec_ClearBlip);
    SINK({"_ZN6CWorld6RemoveEP7CEntity"}, rec_WorldRemove);
    SINK({"_ZN12CAudioEngine23ReportObjectDestructionEP7CEntity"},
         rec_ReportDest);
    SINK({"_Z13FindPlayerPedi"}, rec_FindPlayer);
    SINK({"_Z13RwStreamWriteP8RwStreamPKvj"}, rec_StreamWrite);
    SINK({"_Z14RwMatrixCreatev"}, rec_MatrixCreate);
    SINK({"_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_"},
         rec_CreateMatVec);
    SINK({"_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag"}, rec_FxSetMatrix);
    SINK({"_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh"},
         rec_CreateFx);
    SINK({"_ZN10FxSystem_c16CopyParentMatrixEv"}, rec_FxCopyParent);
    SINK({"_ZN10FxSystem_c4PlayEv"}, rec_FxPlay);
    SINK({"_ZN10FxSystem_c17SetMustCreatePrtsEh"}, rec_FxMustCreate);
    SINK({"_ZN10FxSystem_c12SetConstTimeEhf"}, rec_FxConstTime);
    SINK({"_Z15RwMatrixDestroyP11RwMatrixTag"}, rec_MatrixDestroy);
    SINK({"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea"},
         rec_GetWeaponInfo);
    SINK({"_ZN7CVector9NormaliseEv"}, rec_Normalise);
    SINK({"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
          "RP7CEntitybbbbbbbb"}, rec_Los);
    SINK({"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb"},
         rec_CalcScreen);
    SINK({"_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVector"
          "ffhhhhhfbfbfbb"}, rec_Corona);
    SINK({"_ZN7CEntity13GetIsOnScreenEv"}, rec_OnScreen);
    SINK({"rand"}, rec_Rand);
    SINK((Names{"_ZN11FxPrtMult_cC1Efffffff", "_ZN11FxPrtMult_cC2Efffffff"}),
         rec_PrtMult);
    SINK((Names{"_ZN11FxPrtMult_cC1Ev", "_ZN11FxPrtMult_cC2Ev"}),
         rec_PrtMultDef);
    SINK({"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_c"
          "fffh"}, rec_AddParticle);
    SINK((Names{"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
          "RwV3dTransformPoints"}), rec_TransformPts);
    SINK((Names{"_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE",
          "_ZN10CWorldScan9ScanWorldEPK9CVector2DiPFviiE"}),
         rec_ScanWorld);
    SINK({"_ZmlRK7CMatrixRK7CVector"}, rec_MatMul);
#undef SINK
    c.check(ok, "batch GOT patch semua sink");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        std::memset(g_sinkCount, 0, sizeof g_sinkCount);
        g_inClaim = false;
        g_inRecorder = false;
        g_retInt = -999;
        g_retPtr = nullptr;
        g_outPos = Vec3{0, 0, 0};
        g_outSize = 0;
        g_argPtr1 = nullptr;
        g_argPtr2 = nullptr;
        seedBase(side);
        fn(side);
        dumpState();
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        // Konteks char pertama beda (batch36): firstFail
        // terpotong loader, jadi taruh bedanya di depan.
        std::string lo = i < logs[0].size() ? logs[0][i] : "<habis>";
        std::string lr = i < logs[1].size() ? logs[1][i] : "<habis>";
        size_t j = 0;
        while (j < lo.size() && j < lr.size() && lo[j] == lr[j]) ++j;
        size_t from = j > 24 ? j - 24 : 0;
        std::string msg =
            std::string(what) + " log beda @" + num((long long)i) +
            " char" + num((long long)j) + " orig=..." +
            lo.substr(from, 72) + " rev=..." + lr.substr(from, 72);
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
        size_t pos = joined.find(w);
        if (pos != std::string::npos) {
            size_t from = pos > 48 ? pos - 48 : 0;
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w +
                            " di ..." + joined.substr(from, 120))
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}
void runClaim(int claim) {
    g_curClaim = claim;
    invokeClaim();
}
} // namespace batch_wepentveh

using namespace batch_wepentveh;

// Batch36 (rerun batch34: 2 pass, 9 fail di slice ini):
// want vptr mustahil diperbaiki (rec_void1 vptr=- bila
// a!=obj), inScreen uninit tidak di-log, PrtMult stack
// STACK, hash slot pointer dinormalisasi, want teargas
// RemoveProjectile/DoWeaponEffect sesuai disasm (molotov
// diam), mat ScanThroughBlocks RWFRAME+32, diagnostik
// char-beda + konteks asing di script(). Sisa BELUM
// TERBUKTI: asing detonator dasar + vel burn @6 (konteks
// baru yang melokalisasi di rerun).
DT_TEST(batch, batch_d0_simple,
        "_ZN12CDummyObjectD0Ev", "_ZN11CProjectileD0Ev",
        "_ZN13CMonsterTruckD0Ev", "_ZN8CTrailerD0Ev")
{
    Sides s;
    if (!setup(c, s)) return;
    // Tiap simbol dipanggil + dibedakan nama sink base/delete-nya.
    script(c, {"CDummyD2[sink](a=OBJ+0", "CDummyDelete[sink](a=OBJ+0"},
           {"asing", "CObjectD2"}, "batch d0 dummy",
           [&](int) { runClaim(kDummyD0); });
    script(c, {"CObjectD2[sink](a=OBJ+0", "CObjectDelete[sink](a=OBJ+0"},
           {"asing", "CDummyD2"}, "batch d0 projectile",
           [&](int) { runClaim(kProjD0); });
    script(c,
           {"CAutomobileD2[sink](a=OBJ+0", "CVehicleDelete[sink](a=OBJ+0"},
           {"asing"}, "batch d0 monster",
           [&](int) { runClaim(kMonsterD0); });
    script(c,
           {"CAutomobileD2[sink](a=OBJ+0", "CVehicleDelete[sink](a=OBJ+0"},
           {"asing"}, "batch d0 trailer",
           [&](int) { runClaim(kTrailerD0); });
    // Dua kali: badan yang sama tanpa state tersisa.
    script(c, {"CDummyD2[sink]", "CDummyDelete[sink]"}, {"asing"},
           "batch d0 dummy dua kali",
           [&](int) { runClaim(kDummyD0); runClaim(kDummyD0); });
    // Reentransi di base D2: D0 penuh bersarang.
    script(c, {"mutasi(mode=12)", "reentransi-selesai"}, {"asing"},
           "batch d0 reentransi",
           [&](int) {
               g_pre.mutateMode = 12;
               runClaim(kMonsterD0);
           });
}

DT_TEST(batch, batch_d0_vtable_member,
        "_ZN15CCutsceneObjectD0Ev", "_ZN4CBmxD0Ev",
        "_ZN9CQuadBikeD0Ev", "_ZN6CTrainD0Ev", "_ZN5CBikeD0Ev")
{
    Sides s;
    if (!setup(c, s)) return;
    script(c,
           {"CObjectD2[sink](a=OBJ+0,vptr=VTBL0",
            "CObjectDelete[sink](a=OBJ+0,vptr=VTBL0"},
           {"asing", "AudioTerminate"}, "batch d0 cutscene",
           [&](int) { runClaim(kCutsceneD0); });
    script(c,
           {"AudioTerminate[sink](a=OBJ+408,vptr=-,vptr=VTBL1",
            "CBikeD2[sink](a=OBJ+0,vptr=VTBL1",
            "CVehicleDelete[sink](a=OBJ+0"},
           {"asing", "RideAnimD1"}, "batch d0 bmx",
           [&](int) { runClaim(kBmxD0); });
    script(c,
           {"RideAnimD1[sink](a=OBJ+3024,vptr=-,vptr=VTBL2",
            "CAutomobileD2[sink](a=OBJ+0,vptr=VTBL2"},
           {"asing", "AudioTerminate"}, "batch d0 quad",
           [&](int) { runClaim(kQuadD0); });
    script(c,
           {"AudioTerminate[sink](a=OBJ+408,vptr=-,vptr=VTBL3",
            "CVehicleD2[sink](a=OBJ+0,vptr=VTBL3"},
           {"asing", "RideAnimD1"}, "batch d0 train",
           [&](int) { runClaim(kTrainD0); });
    script(c,
           {"AudioTerminate[sink](a=OBJ+408,vptr=-,vptr=VTBL4",
            "RideAnimD1[sink](a=OBJ+2096,vptr=-",
            "CMatrixD1[sink](a=OBJ+1968,vptr=-",
            "CVehicleD2[sink](a=OBJ+0,vptr=VTBL4"},
           {"asing"}, "batch d0 bike",
           [&](int) { runClaim(kBikeD0); });
    // Mutasi vptr di AudioTerminate: sink berikut melihat
    // sentinel, simpanan vtable tidak diulang.
    script(c, {"mutasi(mode=13)", "CBikeD2[sink](a=OBJ+0,vptr=sentinel"},
           {"asing"}, "batch d0 bmx mutasi vptr",
           [&](int) {
               g_pre.mutateMode = 13;
               runClaim(kBmxD0);
           });
    // Reentransi di CVehicleD2 (bike): urutan member penuh lagi.
    script(c, {"mutasi(mode=12)", "reentransi-selesai"}, {"asing"},
           "batch d0 bike reentransi",
           [&](int) {
               g_pre.mutateMode = 12;
               runClaim(kBikeD0);
           });
}

DT_TEST(batch, batch_d0_fx, "_ZN11CAutomobileD0Ev", "_ZN5CBoatD0Ev")
{
    Sides s;
    if (!setup(c, s)) return;
    auto seedAuto = [&](int side) {
        ptrAt(g_obj[side], 0x710) = g_tgt[side][0];
        ptrAt(g_obj[side], 0xBB0) = g_tgt[side][1];
        ptrAt(g_obj[side], 0xBB8) = g_tgt[side][2];
    };
    script(c,
           {"FxKill[sink](a=TGT0+0", "FxKill[sink](a=TGT1+0",
            "FxKill[sink](a=TGT2+0",
            "AudioTerminate[sink](a=OBJ+408,vptr=-,vptr=VTBL5",
            "CVehicleD2[sink](a=OBJ+0,vptr=VTBL5",
            "fx710=NULL", "fxbb0=NULL", "fxbb8=NULL"},
           {"asing"}, "batch d0 automobile fx penuh",
           [&](int side) { seedAuto(side); runClaim(kAutoD0); });
    script(c, {"CVehicleD2[sink](a=OBJ+0,vptr=VTBL5"},
           {"asing", "FxKill"}, "batch d0 automobile fx null",
           [&](int) { runClaim(kAutoD0); });
    script(c,
           {"FxKill[sink](a=TGT1+0", "fx710=NULL", "fxbb0=NULL"},
           {"asing", "FxKill[sink](a=TGT0"}, "batch d0 automobile fx tengah",
           [&](int side) {
               ptrAt(g_obj[side], 0xBB0) = g_tgt[side][1];
               runClaim(kAutoD0);
           });
    auto seedBoat = [&](int side) {
        ptrAt(g_obj[side], 0x710) = g_tgt[side][0];
        ptrAt(g_obj[side], 0x818) = g_tgt[side][1];
        ptrAt(g_obj[side], 0x820) = g_tgt[side][2];
    };
    script(c,
           {"FxKill[sink](a=TGT0+0", "FxKill[sink](a=TGT1+0",
            "FxKill[sink](a=TGT2+0",
            "AudioTerminate[sink](a=OBJ+408,vptr=-,vptr=VTBL6",
            "fx818=NULL", "fx820=NULL"},
           {"asing"}, "batch d0 boat fx penuh",
           [&](int side) { seedBoat(side); runClaim(kBoatD0); });
    script(c, {"CVehicleD2[sink](a=OBJ+0,vptr=VTBL6"},
           {"asing", "FxKill"}, "batch d0 boat fx null",
           [&](int) { runClaim(kBoatD0); });
    // Mutasi fxbb0 di FxKill pertama: field dibaca ulang
    // sesudahnya, jadi TGT4 ikut di-Kill.
    script(c, {"mutasi(mode=11)", "FxKill[sink](a=TGT4+0"},
           {"asing"}, "batch d0 automobile mutasi fx",
           [&](int side) {
               seedAuto(side);
               g_pre.mutateMode = 11;
               runClaim(kAutoD0);
           });
    // Reentransi di CVehicleD2: fx sudah null, tanpa Kill lagi
    // di dalam (hanya 3 Kill luar).
    script(c, {"mutasi(mode=12)", "reentransi-selesai"}, {"asing"},
           "batch d0 boat reentransi",
           [&](int side) {
               seedBoat(side);
               g_pre.mutateMode = 12;
               runClaim(kBoatD0);
           });
}

DT_TEST(batch, batch_d0_building, "_ZN9CBuildingD0Ev")
{
    Sides s;
    if (!setup(c, s)) return;
    // Pool stride 0x60, idx 2, freeIndex 3 > 2: freeIndex=2,
    // flags[2] |= 0x80 (0x11 -> 0x91).
    script(c, {"CEntityD2[sink](a=POOLST+192", "poolFree=2"},
           {"asing", "Delete"}, "batch d0 building pool",
           [&](int side) {
               g_argPtr1 = g_poolStorage[side] + 2 * 0x60;
               runClaim(kBuildingD0);
           });
    // freeIndex 1 <= idx: tidak ditimpa.
    script(c, {"CEntityD2[sink](a=POOLST+192", "poolFree=1"},
           {"asing"}, "batch d0 building free kecil",
           [&](int side) {
               i32At(g_pool[side], 0x14) = 1;
               g_argPtr1 = g_poolStorage[side] + 2 * 0x60;
               runClaim(kBuildingD0);
           });
    // idx 0, freeIndex 0: b.le, tetap 0.
    script(c, {"CEntityD2[sink](a=POOLST+0", "poolFree=0"},
           {"asing"}, "batch d0 building idx nol",
           [&](int side) {
               i32At(g_pool[side], 0x14) = 0;
               g_argPtr1 = g_poolStorage[side];
               runClaim(kBuildingD0);
           });
    // Reentransi di CEntityD2: pool-free dua kali idempoten.
    script(c, {"mutasi(mode=12)", "reentransi-selesai", "poolFree=2"},
           {"asing"}, "batch d0 building reentransi",
           [&](int side) {
               g_argPtr1 = g_poolStorage[side] + 2 * 0x60;
               g_pre.mutateMode = 12;
               runClaim(kBuildingD0);
           });
}

DT_TEST(batch, batch_proj_remove_loop,
        "_ZN15CProjectileInfo26RemoveDetonatorProjectilesEv",
        "_ZN15CProjectileInfo20RemoveAllProjectilesEv",
        "_ZN15CProjectileInfo25RemoveIfThisIsAProjectileEP7CObject")
{
    Sides s;
    if (!setup(c, s)) return;
    // Detonator: hanya satchel(39) aktif; quirk proyektil tidak
    // dihapus, flags |= 0x800, msAp tetap.
    script(c,
           {"AddExplosion[sink](a=NULL,b=TGT0+0,type=0",
            "FxKill[sink](a=TGT2+0"},
           {"asing", "VtDelete", "WorldRemove"},
           "batch detonator dasar",
           [&](int side) {
               setInfo(side, 1, 39, g_tgt[side][0], true,
                       g_tgt[side][2]);
               setMsAp(side, 1, projAt(side, 1));
               setInfo(side, 2, 16, g_tgt[side][0], true, nullptr);
               setMsAp(side, 2, projAt(side, 2));
               setInfo(side, 3, 39, g_tgt[side][0], false, nullptr);
               setMsAp(side, 3, projAt(side, 3));
               runClaim(kRmDetonator);
               runClaim(kRmDetonator); // kedua: tidak aktif lagi
           });
    // Detonator pos dari matrix (m_pMat+0x30).
    script(c, {"AddExplosion[sink]"}, {"asing"},
           "batch detonator pos matrix",
           [&](int side) {
               unsigned char* p = projAt(side, 1);
               ptrAt(p, 0x18) = g_tgt[side][6];
               f32At(g_tgt[side][6], 0x30) = 71.f;
               f32At(g_tgt[side][6], 0x34) = 72.f;
               f32At(g_tgt[side][6], 0x38) = 73.f;
               setInfo(side, 0, 39, nullptr, true, nullptr);
               setMsAp(side, 0, p);
               runClaim(kRmDetonator);
           });
    // Mutasi di AddExplosion: slot2 dinonaktifkan sebelum
    // gilirannya, slot3 diaktifkan satchel dan ikut meledak,
    // msAp[1] ditukar sesudah proyektilnya ditangkap.
    script(c, {"mutasi(mode=21)"}, {"asing"},
           "batch detonator mutasi loop",
           [&](int side) {
               setInfo(side, 1, 39, g_tgt[side][0], true, nullptr);
               setMsAp(side, 1, projAt(side, 1));
               setInfo(side, 2, 39, g_tgt[side][0], true, nullptr);
               setMsAp(side, 2, projAt(side, 2));
               g_pre.mutateMode = 21;
               runClaim(kRmDetonator);
           });
    // RemoveAll: DestroyFx (bukan Kill), ClearBlip handle pool,
    // WorldRemove, delete vtable; msAp TIDAK dinullkan (quirk).
    script(c,
           {"DestroyFxSystem[sink](a=g_fxMan,b=TGT2+0",
            "ClearBlip[sink](type=3,handle=",
            "WorldRemove[sink](a=POOLST+",
            "VtDelete[sink](a=POOLST+"},
           {"asing", "FxKill"}, "batch removeall dasar",
           [&](int side) {
               setInfo(side, 0, 16, g_tgt[side][0], true,
                       g_tgt[side][2]);
               setMsAp(side, 0, projAt(side, 0));
               setInfo(side, 4, 18, nullptr, true, nullptr);
               setMsAp(side, 4, projAt(side, 4));
               setInfo(side, 5, 16, nullptr, false, g_tgt[side][2]);
               setMsAp(side, 5, projAt(side, 5));
               runClaim(kRmAll);
               runClaim(kRmAll);
           });
    // Mutasi di DestroyFx: slot5 diaktifkan sebelum giliran,
    // msAp[2] ditukar sebelum dibaca.
    script(c, {"mutasi(mode=22)"}, {"asing"},
           "batch removeall mutasi loop",
           [&](int side) {
               setInfo(side, 0, 16, nullptr, true, g_tgt[side][2]);
               setMsAp(side, 0, projAt(side, 0));
               setInfo(side, 2, 16, nullptr, true, nullptr);
               setMsAp(side, 2, projAt(side, 2));
               g_pre.mutateMode = 22;
               runClaim(kRmAll);
           });
    // Reentransi RemoveAll di WorldRemove: dalam tidak ada
    // slot aktif tersisa selain yang belum giliran.
    script(c, {"mutasi(mode=24)", "reentransi-selesai"}, {"asing"},
           "batch removeall reentransi",
           [&](int side) {
               setInfo(side, 0, 16, nullptr, true, nullptr);
               setMsAp(side, 0, projAt(side, 0));
               setInfo(side, 6, 16, nullptr, true, nullptr);
               setMsAp(side, 6, projAt(side, 6));
               g_pre.mutateMode = 24;
               runClaim(kRmAll);
           });
    // RemoveIf: cocok+aktif -> Kill, delete, msAp dinullkan,
    // ret 1. Cocok tapi tidak aktif / tidak cocok -> ret 0.
    script(c,
           {"FxKill[sink](a=TGT2+0", "VtDelete[sink](a=POOLST+",
            "ret int=1"},
           {"asing"}, "batch removeif cocok",
           [&](int side) {
               setInfo(side, 2, 16, nullptr, true, g_tgt[side][2]);
               setMsAp(side, 2, projAt(side, 2));
               g_argPtr1 = projAt(side, 2);
               runClaim(kRmIf);
               runClaim(kRmIf); // msAp sudah null: ret 0
           });
    script(c, {"ret int=0"}, {"asing", "FxKill", "VtDelete"},
           "batch removeif tidak aktif",
           [&](int side) {
               setInfo(side, 2, 16, nullptr, false, g_tgt[side][2]);
               setMsAp(side, 2, projAt(side, 2));
               g_argPtr1 = projAt(side, 2);
               runClaim(kRmIf);
               g_argPtr1 = g_tgt[side][0];
               runClaim(kRmIf);
               g_argPtr1 = nullptr;
               runClaim(kRmIf);
           });
    // Mutasi msAp[2] di FxKill: reload sesudah Kill menentukan
    // proyektil yang dihapus (semantik reload orig).
    script(c, {"mutasi(mode=23)"}, {"asing"},
           "batch removeif mutasi msap",
           [&](int side) {
               setInfo(side, 2, 16, nullptr, true, g_tgt[side][2]);
               setMsAp(side, 2, projAt(side, 2));
               g_argPtr1 = projAt(side, 2);
               g_pre.mutateMode = 23;
               runClaim(kRmIf);
           });
}

DT_TEST(batch, batch_proj_remove_one,
        "_ZN15CProjectileInfo16RemoveProjectileEPS_P11CProjectile")
{
    Sides s;
    if (!setup(c, s)) return;
    auto one = [&](int type, void* owner, void* fx, int side) {
        // info fabrikasi di gaInfo slot 0, proyektil pool slot 1
        setInfo(side, 0, type, owner, true, fx);
        g_argPtr1 = static_cast<unsigned char*>(g_global[side][kGaInfo]);
        g_argPtr2 = projAt(side, 1);
        runClaim(kRmOne);
    };
    script(c,
           {"AddExplosion[sink](a=NULL,b=TGT0+0,type=0",
            "FxKill[sink](a=TGT2+0", "VtDelete[sink](a=POOLST+"},
           {"asing", "ReportObjectDestruction"},
           "batch removeone grenade",
           [&](int side) { one(16, g_tgt[side][0], g_tgt[side][2], side); });
    // Teargas(17) default: tanpa ledakan kedua sisi
    // (batch36; want lama AddExplosion mustahil).
    script(c, {"VtDelete[sink](a=POOLST+"},
           {"asing", "AddExplosion"}, "batch removeone teargas",
           [&](int side) { one(17, g_tgt[side][0], nullptr, side); });
    script(c,
           {"AddExplosion[sink](a=NULL,b=TGT0+0,type=1",
            "ReportObjectDestruction[sink](a=AudioEngine,b=POOLST+"},
           {"asing"}, "batch removeone molotov",
           [&](int side) { one(18, g_tgt[side][0], nullptr, side); });
    // Rocket owner kendaraan (type byte 2): culprit = driver
    // +0x5A0.
    script(c, {"AddExplosion[sink](a=NULL,b=TGT3+0,type=2"},
           {"asing"}, "batch removeone rocket vehicle",
           [&](int side) {
               u8At(g_tgt[side][0], 0x5A) = 2;
               ptrAt(g_tgt[side][0], 0x5A0) = g_tgt[side][3];
               one(19, g_tgt[side][0], nullptr, side);
           });
    script(c, {"AddExplosion[sink](a=NULL,b=TGT0+0,type=2"},
           {"asing"}, "batch removeone rocket ped",
           [&](int side) {
               u8At(g_tgt[side][0], 0x5A) = 3;
               one(19, g_tgt[side][0], nullptr, side);
           });
    script(c, {"AddExplosion[sink](a=NULL,b=NULL,type=2"},
           {"asing"}, "batch removeone rocket owner null",
           [&](int side) { one(19, nullptr, nullptr, side); });
    // Rocket HS: owner == FindPlayerPed(-1) -> type 2, selain 3.
    script(c,
           {"FindPlayerPed[sink](idx=-1,ret=TGT5+0",
            "AddExplosion[sink](a=NULL,b=TGT5+0,type=2"},
           {"asing"}, "batch removeone hs player",
           [&](int side) {
               g_pre.findPlayer = 5;
               one(20, g_tgt[side][5], nullptr, side);
           });
    script(c, {"AddExplosion[sink](a=NULL,b=TGT0+0,type=3"},
           {"asing"}, "batch removeone hs bukan player",
           [&](int side) {
               g_pre.findPlayer = 5;
               one(20, g_tgt[side][0], nullptr, side);
           });
    // Tipe default: tanpa ledakan, tetap Kill+delete.
    script(c, {"VtDelete[sink](a=POOLST+"},
           {"asing", "AddExplosion"}, "batch removeone default",
           [&](int side) { one(39, g_tgt[side][0], g_tgt[side][2], side); });
    script(c, {"VtDelete[sink](a=POOLST+"},
           {"asing", "AddExplosion"}, "batch removeone tipe asing",
           [&](int side) { one(999, nullptr, nullptr, side); });
    // Mutasi owner/fx/type di AddExplosion: Kill memakai fx
    // baru, ledakan argumen lama.
    script(c, {"mutasi(mode=31)", "FxKill[sink](a=TGT4+0"},
           {"asing"}, "batch removeone mutasi explosion",
           [&](int side) {
               g_pre.mutateMode = 31;
               one(16, g_tgt[side][0], g_tgt[side][2], side);
           });
    // Mutasi owner di FindPlayerPed: perbandingan memakai
    // owner lama yang ditangkap sebelum sink.
    script(c, {"mutasi(mode=33)"}, {"asing"},
           "batch removeone mutasi findplayer",
           [&](int side) {
               g_pre.findPlayer = 5;
               g_pre.mutateMode = 33;
               one(20, g_tgt[side][5], nullptr, side);
           });
    // Reentransi di FxKill dengan info/proyektil sama.
    script(c, {"mutasi(mode=32)", "reentransi-selesai"}, {"asing"},
           "batch removeone reentransi",
           [&](int side) {
               g_pre.mutateMode = 32;
               one(16, g_tgt[side][0], g_tgt[side][2], side);
           });
}

DT_TEST(batch, batch_break_write,
        "_Z20BreakableStreamWriteP8RwStreamiPKvii")
{
    Sides s;
    if (!setup(c, s)) return;
    script(c,
           {"RwStreamWrite[sink](stream=TGT0+0,len=8,slot->BRINFO+0",
            "len=96,info counts=3/2/1",
            "len=36,data=BRARR0+0", "len=24,data=BRARR1+0",
            "len=12,data=BRARR2+0", "len=12,data=BRARR3+0",
            "len=4,data=BRARR4+0", "len=32,data=BRARR5+0",
            "len=32,data=BRARR6+0", "len=12,data=BRARR7+0",
            "ret int=-999 ptr=TGT0+0"},
           {"asing"}, "batch breakwrite dasar",
           [&](int) { runClaim(kBreakWrite); });
    script(c, {"len=8,slot->NULL"}, {"asing", "info counts"},
           "batch breakwrite slot null",
           [&](int side) {
               ptrAt(g_breakObj[side], 0x40) = nullptr;
               runClaim(kBreakWrite);
           });
    script(c, {"info counts=0/0/0", "len=0,data=BRARR0+0"},
           {"asing"}, "batch breakwrite counts nol",
           [&](int side) {
               u16At(g_breakInfo[side], 4) = 0;
               u16At(g_breakInfo[side], 0x20) = 0;
               u16At(g_breakInfo[side], 0x38) = 0;
               runClaim(kBreakWrite);
           });
    // Offset plugin lain + counts besar (panjang 32-bit).
    script(c, {"info counts=100/50/4"}, {"asing"},
           "batch breakwrite offset counts",
           [&](int side) {
               *reinterpret_cast<int32_t*>(g_global[side][kBreakPlugin]) =
                   0x20;
               ptrAt(g_breakObj[side], 0x20) = g_breakInfo[side];
               u16At(g_breakInfo[side], 4) = 100;
               u16At(g_breakInfo[side], 0x20) = 50;
               u16At(g_breakInfo[side], 0x38) = 4;
               runClaim(kBreakWrite);
           });
    // Mutasi counts/pointer di write ke-2: write berikut
    // membaca counts baru (reload per write).
    script(c, {"mutasi(mode=41)"}, {"asing"},
           "batch breakwrite mutasi counts",
           [&](int) {
               g_pre.mutateMode = 41;
               runClaim(kBreakWrite);
           });
    // Slot dinullkan di write pertama: info tidak ditulis.
    script(c, {"mutasi(mode=43)"}, {"asing", "info counts"},
           "batch breakwrite mutasi slot",
           [&](int) {
               g_pre.mutateMode = 43;
               runClaim(kBreakWrite);
           });
    script(c, {"mutasi(mode=42)", "reentransi-selesai"}, {"asing"},
           "batch breakwrite reentransi",
           [&](int) {
               g_pre.mutateMode = 42;
               runClaim(kBreakWrite);
           });
}

DT_TEST(batch, batch_weapon_effect,
        "_ZN7CWeapon14DoWeaponEffectE7CVectorS0_")
{
    Sides s;
    if (!setup(c, s)) return;
    auto weapon = [&](int side, int type, void* fx) {
        i32At(g_obj[side], 0) = type;
        ptrAt(g_obj[side], 0x18) = fx;
        runClaim(kWeaponFx);
    };
    // Tipe tanpa nama + fx: Kill + null. Molotov(18): diam
    // (disasm orig cmp #0x12; batch36 fix rev yang cek 17).
    script(c, {"FxKill[sink](a=TGT2+0", "fx18=NULL"},
           {"asing", "RwMatrixCreate"}, "batch weaponfx kill",
           [&](int side) { weapon(side, 16, g_tgt[side][2]); });
    script(c, {"FxKill[sink](a=TGT2+0", "fx18=NULL"},
           {"asing", "RwMatrixCreate"}, "batch weaponfx teargas",
           [&](int side) { weapon(side, 17, g_tgt[side][2]); });
    script(c, {"fx18=TGT2+0"}, {"asing", "FxKill"},
           "batch weaponfx molotov",
           [&](int side) { weapon(side, 18, g_tgt[side][2]); });
    script(c, {"fx18=NULL"}, {"asing", "FxKill"},
           "batch weaponfx tanpa fx",
           [&](int side) { weapon(side, 16, nullptr); });
    // Extinguisher(42) fx null: Create + Copy/Play/Must/Const.
    script(c,
           {"RwMatrixCreate[sink](ret=TGT2+0",
            "CreateMatFromVec[sink](fx=g_fx,mat=TGT2+0",
            "CreateFxSystem[sink](man=g_fxMan,name=extinguisher",
            "FxCopyParent[sink](a=TGT3+0", "FxPlay[sink](a=TGT3+0",
            "FxSetMustCreatePrts[sink](a=TGT3+0,h=1",
            "FxSetConstTime[sink](a=TGT3+0,h=1",
            "RwMatrixDestroy[sink](a=TGT2+0", "fx18=TGT3+0"},
           {"asing", "FxSetMatrix"}, "batch weaponfx extinguisher",
           [&](int side) { weapon(side, 42, nullptr); });
    // Spraycan(41) fx ada: SetMatrix + ConstTime saja.
    script(c,
           {"FxSetMatrix[sink](a=TGT4+0,b=TGT2+0",
            "FxSetConstTime[sink](a=TGT4+0"},
           {"asing", "CreateFxSystem"}, "batch weaponfx spraycan",
           [&](int side) { weapon(side, 41, g_tgt[side][4]); });
    // Flamethrower(37), CreateFx mengembalikan null.
    script(c,
           {"CreateFxSystem[sink](man=g_fxMan,name=flamethrower",
            "fx18=NULL"},
           {"asing", "FxPlay", "FxSetConstTime"},
           "batch weaponfx flamethrower null",
           [&](int side) {
               g_pre.createFxRet = -1;
               weapon(side, 37, nullptr);
           });
    // Matrix null diteruskan apa adanya.
    script(c, {"CreateMatFromVec[sink](fx=g_fx,mat=NULL"},
           {"asing"}, "batch weaponfx matrix null",
           [&](int side) {
               g_pre.matrixRet = -1;
               weapon(side, 42, g_tgt[side][4]);
           });
    // Mutasi fx di RwMatrixCreate: cabang memakai fx lama
    // yang ditangkap, SetMatrix argumen reload baru.
    script(c, {"mutasi(mode=51)"}, {"asing"},
           "batch weaponfx mutasi fx ada-ke-null",
           [&](int side) {
               g_pre.mutateMode = 51;
               weapon(side, 41, g_tgt[side][4]);
           });
    script(c, {"mutasi(mode=51)"}, {"asing"},
           "batch weaponfx mutasi fx null-ke-ada",
           [&](int side) {
               g_pre.mutateMode = 51;
               weapon(side, 41, nullptr);
           });
    // Mutasi tipe di CreateMatFromVec: nama sudah dipilih.
    script(c, {"mutasi(mode=53)", "name=extinguisher"}, {"asing"},
           "batch weaponfx mutasi tipe",
           [&](int side) {
               g_pre.mutateMode = 53;
               weapon(side, 42, nullptr);
           });
    script(c, {"mutasi(mode=52)", "reentransi-selesai"}, {"asing"},
           "batch weaponfx reentransi createfx",
           [&](int side) {
               g_pre.mutateMode = 52;
               weapon(side, 42, nullptr);
           });
}

DT_TEST(batch, batch_laser, "_ZN7CWeapon13LaserScopeDotEP7CVectorPf")
{
    Sides s;
    if (!setup(c, s)) return;
    script(c,
           {"GetWeaponInfo[sink](type=33,skill=1",
            "CVectorNormalise[sink]",
            "ProcessLineOfSight[sink]",
            "CalcScreenCoors[sink]",
            "RegisterCorona[sink](idOff=7,ent=NULL,rgba=128/0/0/255",
            "ret int=1"},
           {"asing"}, "batch laser sukses",
           [&](int side) {
               i32At(g_obj[side], 0) = 33;
               runClaim(kLaser);
           });
    script(c, {"ret int=0"}, {"asing", "CalcScreenCoors", "RegisterCorona"},
           "batch laser los gagal",
           [&](int side) {
               i32At(g_obj[side], 0) = 33;
               g_pre.losRet = false;
               g_outPos = Vec3{1.f, 2.f, 3.f};
               g_outSize = 4.f;
               runClaim(kLaser);
           });
    script(c, {"CalcScreenCoors[sink]", "ret int=0"},
           {"asing", "RegisterCorona"}, "batch laser calc gagal",
           [&](int side) {
               i32At(g_obj[side], 0) = 33;
               g_pre.calcRet = false;
               runClaim(kLaser);
           });
    // Front/source lain + range lain + cam index 0.
    script(c, {"ret int=1"}, {"asing"}, "batch laser cam0",
           [&](int side) {
               i32At(g_obj[side], 0) = 7;
               g_pre.weaponRange = 10.f;
               for (void* cam :
                    {g_global[side][kCamera], g_global[side][kCameraAlt]}) {
                   if (!cam) continue;
                   u8At(cam, 0x5F) = 0;
                   f32At(cam, 0x2E0) = 0.f; f32At(cam, 0x2E4) = 0.f;
                   f32At(cam, 0x2E8) = 2.f;
                   f32At(cam, 0x2EC) = 1.f; f32At(cam, 0x2F0) = 1.f;
                   f32At(cam, 0x2F4) = 1.f;
               }
               runClaim(kLaser);
           });
    // Mutasi kamera di GetWeaponInfo: front/source dibaca
    // sesudah sink, range lama ditangkap sebelum mutasi.
    script(c, {"mutasi(mode=61)"}, {"asing"},
           "batch laser mutasi kamera",
           [&](int side) {
               i32At(g_obj[side], 0) = 33;
               g_pre.mutateMode = 61;
               runClaim(kLaser);
           });
    // Mutasi out di LOS: ditimpa hasil CalcScreen sesudahnya.
    script(c, {"mutasi(mode=62)", "ret int=1"}, {"asing"},
           "batch laser mutasi out",
           [&](int side) {
               i32At(g_obj[side], 0) = 33;
               g_pre.mutateMode = 62;
               runClaim(kLaser);
           });
    script(c, {"mutasi(mode=63)", "reentransi-selesai"}, {"asing"},
           "batch laser reentransi calc",
           [&](int side) {
               i32At(g_obj[side], 0) = 33;
               g_pre.mutateMode = 63;
               runClaim(kLaser);
           });
}

DT_TEST(batch, batch_gunshell,
        "_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df")
{
    Sides s;
    if (!setup(c, s)) return;
    auto shell = [&](int side, int type, void* owner) {
        i32At(g_obj[side], 0) = type;
        g_argPtr1 = owner;
        runClaim(kGunshell);
    };
    script(c, {"state counts=[]"}, {"asing", "GetIsOnScreen"},
           "batch gunshell owner null",
           [&](int side) { shell(side, 22, nullptr); });
    script(c, {"GetIsOnScreen[sink](a=OBJ+0,ret=0"},
           {"asing", "rand[sink]"}, "batch gunshell offscreen",
           [&](int side) {
               g_pre.onScreen[0] = false;
               shell(side, 22, g_obj[side]);
           });
    // Owner jauh dari kamera (>100 kuadrat): berhenti.
    script(c, {"GetIsOnScreen[sink](a=OBJ+0,ret=1"},
           {"asing", "rand[sink]"}, "batch gunshell jauh",
           [&](int side) { shell(side, 22, g_obj[side]); });
    // Owner dekat: rand dua kali (kedua dibuang), PrtMult,
    // AddParticle sistem g_fx+0x28.
    auto nearOwner = [&](int side) {
        f32At(g_obj[side], 0x8) = 101.f;
        f32At(g_obj[side], 0xC) = 200.f;
        f32At(g_obj[side], 0x10) = 50.f;
    };
    script(c,
           {"rand[sink](ret=0", "rand[sink](ret=1073741824",
            "FxPrtMultCtor[sink]",
            "FxAddParticle[sink](sys=TGT1+0"},
           {"asing"}, "batch gunshell dekat",
           [&](int side) { nearOwner(side); shell(side, 22, g_obj[side]); });
    // Shotgun (25|2=27): mult[0..2] ditimpa 0.6/0.1/0.1.
    script(c, {"FxAddParticle[sink](sys=TGT1+0"}, {"asing"},
           "batch gunshell shotgun",
           [&](int side) { nearOwner(side); shell(side, 25, g_obj[side]); });
    script(c, {"FxAddParticle[sink](sys=TGT1+0"}, {"asing"},
           "batch gunshell tipe27",
           [&](int side) { nearOwner(side); shell(side, 27, g_obj[side]); });
    // Owner pos dari matrix, kamera pos dari matrix.
    script(c, {"FxAddParticle[sink](sys=TGT1+0"}, {"asing"},
           "batch gunshell pos matrix",
           [&](int side) {
               ptrAt(g_obj[side], 0x18) = g_tgt[side][6];
               f32At(g_tgt[side][6], 0x30) = 100.f;
               f32At(g_tgt[side][6], 0x34) = 200.f;
               f32At(g_tgt[side][6], 0x38) = 50.f;
               shell(side, 22, g_obj[side]);
           });
    // Mutasi pos di GetIsOnScreen: jarak membaca pos baru.
    script(c, {"mutasi(mode=71)"}, {"asing", "rand[sink]"},
           "batch gunshell mutasi pos",
           [&](int side) {
               nearOwner(side);
               g_pre.mutateMode = 71;
               shell(side, 22, g_obj[side]);
           });
    // Mutasi tipe di rand: cek shotgun membaca tipe baru.
    script(c, {"mutasi(mode=72)"}, {"asing"},
           "batch gunshell mutasi tipe",
           [&](int side) {
               nearOwner(side);
               g_pre.mutateMode = 72;
               shell(side, 22, g_obj[side]);
           });
    script(c, {"mutasi(mode=73)", "reentransi-selesai"}, {"asing"},
           "batch gunshell reentransi particle",
           [&](int side) {
               nearOwner(side);
               g_pre.mutateMode = 73;
               shell(side, 22, g_obj[side]);
           });
}

DT_TEST(batch, batch_scan_blocks,
        "_ZN11CWaterLevel17ScanThroughBlocksEv")
{
    Sides s;
    if (!setup(c, s)) return;
    script(c,
           {"RwV3dTransformPoints[sink](count=5,mat=RWFRAME+32",
            "ScanWorld[sink](count=5,cb=BlockHit",
            "numBlocks=0"},
           {"asing"}, "batch scanblocks dasar",
           [&](int) { runClaim(kScanBlocks); });
    script(c, {"ScanWorld[sink](count=5,cb=BlockHit", "numBlocks=0"},
           {"asing"}, "batch scanblocks far nol",
           [&](int side) {
               f32At(g_rwCam[side], 0xAC) = 0.f;
               runClaim(kScanBlocks);
           });
    script(c, {"ScanWorld[sink](count=5,cb=BlockHit"},
           {"asing"}, "batch scanblocks view negatif",
           [&](int side) {
               f32At(g_rwCam[side], 0x90) = -1.5f;
               f32At(g_rwCam[side], 0x94) = 2.f;
               f32At(g_rwCam[side], 0xAC) = 1000.f;
               g_pre.transformOff = Vec3{-500.f, 250.f, 0.f};
               runClaim(kScanBlocks);
               runClaim(kScanBlocks);
           });
    // Mutasi rwCam/numBlocks di TransformPoints: titik sudah
    // dibangun, numBlocks tidak ditulis ulang sesudahnya.
    script(c, {"mutasi(mode=81)", "numBlocks=55"}, {"asing"},
           "batch scanblocks mutasi transform",
           [&](int) {
               g_pre.mutateMode = 81;
               runClaim(kScanBlocks);
           });
    script(c, {"mutasi(mode=82)", "reentransi-selesai", "numBlocks=0"},
           {"asing"}, "batch scanblocks reentransi scan",
           [&](int) {
               g_pre.mutateMode = 82;
               runClaim(kScanBlocks);
           });
}

DT_TEST(batch, batch_burn, "_ZN7CObject12DoBurnEffectEv")
{
    Sides s;
    if (!setup(c, s)) return;
    auto burn = [&](int side, float mult) {
        f32At(g_obj[side], 0x1F4) = mult;
        ptrAt(g_obj[side], 0x18) = g_tgt[side][6];
        runClaim(kBurn);
    };
    // Volume bbox 4*6*8=192; mult 2 -> count 19 (192*2/20).
    script(c,
           {"rand[sink](ret=0", "MatrixMulVector[sink](mat=TGT6+0",
            "FxPrtMultDefaultCtor[sink]", "FxPrtMultCtor[sink]",
            "FxAddParticle[sink](sys=TGT2+0"},
           {"asing"}, "batch burn dasar",
           [&](int side) { burn(side, 2.f); });
    script(c, {"state counts=[]"}, {"asing", "rand[sink]"},
           "batch burn count nol",
           [&](int side) { burn(side, 0.01f); });
    script(c, {"FxAddParticle[sink](sys=TGT2+0"}, {"asing"},
           "batch burn count satu",
           [&](int side) { burn(side, 0.11f); });
    // Bbox terbalik: volume negatif, count <1.
    script(c, {"state counts=[]"}, {"asing"},
           "batch burn bbox negatif",
           [&](int side) {
               f32At(g_colModel[side], 0xC) = -10.f;
               burn(side, 2.f);
           });
    // Mutasi burnMult/bbox/mat di rand pertama: count sudah
    // dihitung, mat dibaca sesudah rand (argumen baru).
    script(c, {"mutasi(mode=91)"}, {"asing"},
           "batch burn mutasi rand",
           [&](int side) {
               g_pre.mutateMode = 91;
               burn(side, 0.11f);
           });
    // Mutasi sistem g_fx+0x48 di MatrixMul: AddParticle
    // membaca sistem baru.
    script(c, {"mutasi(mode=93)", "FxAddParticle[sink](sys=TGT5+0"},
           {"asing"}, "batch burn mutasi sistem",
           [&](int side) {
               g_pre.mutateMode = 93;
               burn(side, 0.11f);
           });
    script(c, {"mutasi(mode=92)", "reentransi-selesai"}, {"asing"},
           "batch burn reentransi particle",
           [&](int side) {
               g_pre.mutateMode = 92;
               burn(side, 0.11f);
           });
}
