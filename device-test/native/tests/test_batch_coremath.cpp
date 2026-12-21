// Differential A/B BATCH Core/Math: 39 simbol,
// 10.996 byte, 6 case (IPL line-loader 11 +
// path-node 2 + model-def line-loader 5 +
// stream/file 9 + CWorld pool-area 7 + misc
// daun 5). HEAD 19e95df saat ditulis; ADB tidak
// dipakai gelombang ini.
//
// Audit: ledger subsystem `Core/Math` sisa
// belum-terklaim regex DT_TEST = 230 baris,
// semuanya `reversed` (status-overrides
// diterapkan); 39 simbol di bawah masing-masing
// tepat 1 baris ledger, tidak ada di 4 case
// tak-terlihat regex (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture -- simbolnya jpeg_fdct_float,
// jpeg_make_c_derived_tbl,
// NvCreateTextureFromHHDDSImage dan keluarga
// wanted/matrix, bukan slice ini). Sesudah file
// ini sisa slice 191 baris.
//
// Alasan baru terhadap label blanket
// CFileLoader/CWorld/CRenderer/CEntity di
// daftar hindari wave39-171: penilaian per
// badan disasm ab39a4ce menunjukkan 39 badan
// ini daun PLT-only (direct-bl = 0; blr hanya
// virtual pada fabrikasi modelInfo/entity:
// slot 0x08 D0, 0x10 AsAtomicModelInfoPtr,
// 0x20 Remove, 0x28 GetModelType, 0x68
// SetAnimFile, 0x88 SetClump), bukan orkestrasi
// keluarga itu. Simbol yang pernah ditolak per
// simbol tetap ditolak tanpa alasan baru:
// AddTexDictionaries 28, CloseFile 28,
// RenderFadingIn* 24/60, TheGame 48,
// RenderMenus 68, InitialiseGame 68,
// DoRWStuffEndOfFrame 72, UpdateRpHAnim 80,
// PreRenderForGlassWindow 84, SetModelIndex
// 52, CEntity::Add 76, SetWorldOnFire 140
// (direct-bl TestSphereAgainstWorld),
// Pump_SwapBuffers 88 (direct-bl Idle),
// PluginAttach 184, Render2dStuff 296,
// FrontendIdle 304, LoadEventIndices 288,
// SetupRoadsignAtomic 84 (bukan slice),
// MakeSpaceFor/_ColEntityCache_Add/SetZero/
// SetVolume/FullyLoad/Service (bukan slice,
// tetap ditolak direct-bl per simbol).
// Direct-bl di slice ini tetap tidak diklaim:
// LoadObject/LoadTimeObject (direct
// SetAtomicModelInfoFlags), LoadObjectInstance
// (line) (direct overload), ReloadPaths
// (direct LoadPed/CarPathNode), LoadScene/
// LoadLevel/LoadObjectTypes, CWorld
// CallOffChaseForArea/TriggerExplosion/
// SprayPaintWorld, CRenderer
// RequestObjectsInDirection/ProcessLodRender
// Lists/Construct*/Scan*, CCam/CCamera proses
// (direct GetVectorsReadyForRW dkk), CPhysical
// ApplyCollision/TestCollision/ProcessShift,
// CRopes::Render (direct CRope::Render x8),
// SurfaceInfos_c::Init, AppEventHandler,
// CPedStats::Initialise, CPad::UpdatePads.
// Gate/skeleton/D0-dtor/ctor keluarga hindari
// tidak diklaim (IdleThread 4 byte ret murni
// juga tidak: no-op tidak membedakan apa pun).
//
// Pola oracle (sama untuk 39 simbol): perekam
// GOT kedua DSO untuk 86 sink PLT (slot nama
// polos + rev_ + alias mangling rev yang beda
// panjang: CAEPedSpeechAudioEntity 23->24;
// semua slot bernama itu dipatch dan
// dipulihkan sesudah case; setup gagal
// eksplisit bila slot orig hilang, slot rev
// hilang (badan rev inline/direct -- kecuali
// pengecualian dinyatakan di bawah), fn orig
// bukan base+alamat ledger persis, atau slot
// GOT data global menunjuk storage selain yang
// di-seed). Trampolin asm menangkap x0-x7,
// d0-d7, 8 qword stack; handler mencatat hanya
// argumen bermakna per signature sink (int/
// float bit persis/string isi/buffer hash+
// float/ptr-tag fabrikasi-global-callback/
// referensi-ptr), nilai kembali preset per
// urutan panggilan (int/ptr fabrikasi/string/
// CVector), lalu hook mutasi/reentransi sekali
// per skrip bila diskrip. Fabrikasi per sisi
// (12 buffer 0x6000: pool ped/vehicle, model
// Info, entity, matrix, stream/clump/frame,
// effect, txd/entry-exit pool) di-seed pola
// deterministik + field skrip; vtable fabrikasi
// mencatat slot virtual + argumen. Global
// di-seed in-place per sisi (orig base+alamat
// dynsym; rev rev_<nama> bila ada, selain itu
// storage orig bersama dinyatakan -- badan rev
// mengikat storage itu lewat slot polos) dan
// disimpan/dipulihkan utuh: ms_line,
// ms_modelInfoPtrs[entri diskrip],
// ms_pTxdPool, mp_poolEntryExits, ThePaths
// (this saja), ms_numAnimAssocDefinitions
// (alias 26->27), ms_colModelBBox/Ped1/Weapon
// (tag saja), mod_HandlingManager (tag saja),
// ms_pPedPool/ms_pVehiclePool, gFireManager
// (this saja), ms_nNoOfVisibleLods/Entities +
// ms_aVisibleLodPtrs/EntityPtrs[16],
// CarGeneratorArray (tag saja),
// CTimer::ms_fTimeStep, gpRelatedModelInfo
// Index (static TU, rev__ZL23...). libc
// sscanf/strcpy/strcmp/strncpy/strlen/strrchr
// TIDAK dipatch (jalan nyata kedua sisi, sama);
// rand dipatch preset. Isi seberang sink tidak
// diklaim; callback literal
// (FindRelatedModelInfoCB/SetRelatedModelInfo
// CB) dicatat sebagai tag, tidak dipanggil
// perekam. Semantik tulis perekam dinyatakan
// eksplisit (emulasi deterministik agar log
// hilir bermakna, bukan klaim sink): ReadLine
// menulis teks preset ke buffer bila preset
// sukses; CBox::Set menyalin min/max ke box;
// AllocateMatrix memasang fabrikasi matrix ke
// this+0x18; CSimpleTransform::UpdateMatrix
// menulis identitas+translate ke matrix;
// CMatrix::operator= menyalin 0x50 byte.
// Pengecualian LoadCarGenerator(line,area):
// badan rev meng-inline overload
// (CFileCarGenerator*,int) (tanpa relokasi di
// objek rev, TERAMATI) sedangkan orig
// memanggilnya via PLT, jadi slot GOT overload
// itu TIDAK dipatch di case mana pun -- kedua
// sisi menjalankan badan generator masing-
// masing sampai sink CreateCarGenerator/
// SwitchOn yang direkam; overload itu sendiri
// diklaim terpisah di case misc dengan panggilan
// langsung. Flag reentransi disimpan/dipulihkan
// di invoke agar sink luar sesudah reentransi
// tetap terekam. Oracle log+state persis
// (hash fabrikasi + ringkasan global) +
// model-check hadir/absen per skrip; "asing"
// (ptr tak ternormalisasi) selalu absen.
//
// Bukti badan: disasm/dynsym/relokasi
// libGTASA.so ab39a4ce (alamat+ukuran sama
// ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini) + kompilasi
// NDK TU rev FileLoader/World/Renderer/Entity/
// Physical (sink UND terverifikasi; tanpa
// divergensi terbukti, tanpa fix source
// gelombang ini). Jadwal baca global/argumen
// yang beda antar kompiler tidak diskrip
// kecuali mutasi yang dinyatakan per skrip di
// badan case.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file
// ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
//
// Klaim file ini (39, `reversed`, dipanggil
// literal di body case-nya):
//  batch_coremath_ipl (11):
//   _ZN11CFileLoader8LoadZoneEPKc 0x556794
//   _ZN11CFileLoader10LoadGarageEPKc 0x556D64
//   _ZN11CFileLoader10LoadPickupEPKc 0x556E14
//   _ZN11CFileLoader13LoadStuntJumpEPKc 0x556F2C
//   _ZN11CFileLoader12LoadCullZoneEPKc 0x556840
//   _ZN11CFileLoader13LoadAudioZoneEPKc 0x556A84
//   _ZN11CFileLoader19LoadOcclusionVolumeEPKcS1_
//     0x55696C
//   _ZN11CFileLoader22LoadTimeCyclesModifierEPKc
//     0x557000
//   _ZN11CFileLoader13LoadTXDParentEPKc 0x556280
//   _ZN11CFileLoader13LoadEntryExitEPKc 0x556B80
//   _ZN11CFileLoader16LoadCarGeneratorEPKci
//     0x556EA8
//  batch_coremath_path (2):
//   _ZN11CFileLoader15LoadPedPathNodeEPKcii
//     0x555694
//   _ZN11CFileLoader15LoadCarPathNodeEPKciib
//     0x5557F8
//  batch_coremath_modeldef (5):
//   _ZN11CFileLoader16LoadWeaponObjectEPKc
//     0x554B80
//   _ZN11CFileLoader15LoadClumpObjectEPKc
//     0x554C54
//   _ZN11CFileLoader23LoadAnimatedClumpObjectEPKc
//     0x554D14
//   _ZN11CFileLoader17LoadVehicleObjectEPKc
//     0x554EA4
//   _ZN11CFileLoader13LoadPedObjectEPKc 0x5553E4
//  batch_coremath_stream (9):
//   _ZN11CFileLoader8LoadLineEy 0x4D007C
//   _ZN11CFileLoader21LoadAtomicFile2ReturnEPKc
//     0x4D01C4
//   _ZN11CFileLoader17LoadTexDictionaryEPKc
//     0x55223C
//   _ZN11CFileLoader14LoadAtomicFileEPKc 0x5524A0
//   _ZN11CFileLoader13LoadClumpFileEPKc 0x552518
//   _ZN11CFileLoader18StartLoadClumpFileEP8RwStreamj
//     0x4D071C
//   _ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj
//     0x4D07A4
//   _ZN11CFileLoader14LoadAtomicFileEP8RwStreamj
//     0x4D046C
//   _ZN11CFileLoader13LoadClumpFileEP8RwStreamj
//     0x4D054C
//  batch_coremath_world (7):
//   _ZN6CWorld12UseDetonatorEP7CEntity 0x510798
//   _ZN6CWorld27ExtinguishAllCarFiresInAreaE7CVectorf
//     0x511280
//   _ZN6CWorld17ClearPedsFromAreaEffffff 0x511568
//   _ZN6CWorld17ClearCarsFromAreaEffffff 0x511348
//   _ZN6CWorld13SetPedsOnFireEffffP7CEntity
//     0x50F738
//   _ZN6CWorld14SetPedsChokingEffffP7CEntity
//     0x50F8E0
//   _ZN6CWorld13SetCarsOnFireEffffP7CEntity
//     0x50FA40
//  batch_coremath_misc (5):
//   _ZN11CFileLoader16LoadCarGeneratorEP17CFileCarGeneratori
//     0x4D25F0
//   _ZN9CRenderer21AddEntityToRenderListEP7CEntityf
//     0x4F63DC
//   _ZN7CEntity21FindTriggerPointCoorsEi 0x4CE134
//   _ZN7CEntity17GetRandom2dEffectEih 0x4CEDF8
//   _ZN9CPhysical36PlacePhysicalRelativeToOtherPhysicalEPS_S0_7CVector
//     0x4E9D08

#define _GNU_SOURCE 1
#include "../framework.h"

#include <csetjmp>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <type_traits>
#include <unordered_map>
#include <android/log.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch_coremath {

// ------------------------------------------------------------ fabrikasi
constexpr int kFabCount = 12;
constexpr size_t kFabSize = 0x6000;
alignas(16) unsigned char g_fab[2][kFabCount][kFabSize];
int g_side = 0;
std::vector<std::string> g_out;
bool g_inClaim = false;
bool g_inRecorder = false;

std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)h);
    return buf;
}
// batch44 crash-guard: crash badan klaim/setup (20 case
// batch43 signal 11 tanpa nama skrip) diubah jadi fail
// terbaca per skrip+sisi+log terakhir, skrip lain tetap
// jalan. Hanya armed di setupCase/runScript(s); handler
// lama dipulihkan sesudahnya. Bukan klaim verified:
// crash tetap fail, hanya terlokalisasi.
sigjmp_buf g_crashJmp;
volatile sig_atomic_t g_crashArmed = 0;
volatile sig_atomic_t g_crashSig = 0;
char g_crashLast[192] = {};
void crashHandler(int sig) {
    if (g_crashArmed) {
        g_crashSig = sig;
        siglongjmp(g_crashJmp, sig);
    }
    // batch45: crash di luar armed (snapState/komparasi/
    // teardown sesudah invoke) JANGAN _exit(128+sig):
    // loader melihat exit normal tanpa payload -> record
    // fail detail {} -> apply_verified menolak SELURUH
    // jsonl (batch44 batch2_coremath_init; pass diag ikut
    // tak ter-apply). Pulihkan default + unblock +
    // re-raise: loader emit crash {"crash":"signal N"}
    // yang diterima apply, summary crash ikut cocok.
    signal(sig, SIG_DFL);
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, sig);
    sigprocmask(SIG_UNBLOCK, &set, nullptr);
    raise(sig);
    _exit(128 + sig);
}
// batch46: detail {} MASIH muncul di batch45
// (batch2_coremath_init) sesudah fix re-raise batch45,
// jadi crash-nya BUKAN sinyal di luar armed: satu-
// satunya jalur tersisa ke record fail detail {}
// adalah child exit-normal tanpa payload pipe, yaitu
// exit()/_exit()/quick_exit() dari badan klaim/sink
// asli (INFERENSI kuat dari loader RunForked: sinyal
// -> detail {"crash":...}, payload -> detail checks/
// failures, timeout -> detail timeout; exit-normal
// tanpa payload -> detail {}). Tutup jalurnya di
// slice: slot GOT exit/_exit/quick_exit kedua DSO
// di-patch ke trap (setupCaseInner) + atexit guard
// untuk exit() yang lolos GOT (libc internal). Trap
// raise SIGABRT: armed -> fail bernama skrip+sisi+
// stage "exit() sesudah <log terakhir>", unarmed/
// teardown -> mati bersinyal -> record crash yang
// diterima apply. Loader child _exit(0) sesudah
// payload tidak kena atexit; PatchSet memulihkan
// slot exit sebelum case kembali ke loader.
void crashStage(const char* s);
extern char g_crashLast[192];
[[noreturn]] void exitTrapImpl(const char* what) {
    char buf[192];
    std::snprintf(buf, sizeof buf, "%s sesudah %.140s", what,
                  g_crashLast);
    crashStage(buf);
    raise(SIGABRT);
    _exit(134);
}
void exitTrap(int) { exitTrapImpl("exit() klaim/sink"); }
void _exitTrap(int) { exitTrapImpl("_exit() klaim/sink"); }
void quickExitTrap(int) {
    exitTrapImpl("quick_exit() klaim/sink");
}
void exitGuard() { exitTrapImpl("exit() atexit klaim/sink"); }
bool g_exitGuardInstalled = false;
void installExitGuard() {
    if (g_exitGuardInstalled) return;
    g_exitGuardInstalled = true;
    std::atexit(exitGuard);
}
const int kCrashSigs[5] = {SIGSEGV, SIGBUS, SIGABRT, SIGILL,
                           SIGFPE};
struct sigaction g_crashOld[5];
void crashInstall() {
    installExitGuard();
    struct sigaction sa {};
    sa.sa_handler = crashHandler;
    sigemptyset(&sa.sa_mask);
    for (int i = 0; i < 5; ++i)
        sigaction(kCrashSigs[i], &sa, &g_crashOld[i]);
}
void crashRestore() {
    g_crashArmed = 0;
    for (int i = 0; i < 5; ++i)
        sigaction(kCrashSigs[i], &g_crashOld[i], nullptr);
}
void crashStage(const char* s) {
    std::snprintf(g_crashLast, sizeof g_crashLast, "%s",
                  s ? s : "");
}
// Field state yang beda saja (state utuh terpotong di
// firstFail 511 byte batch43, diff-nya tak terlihat).
std::string stateFieldDiff(const std::string& a,
                           const std::string& b) {
    std::string r = " statefields[";
    size_t ia = 0, ib = 0;
    int shown = 0, total = 0;
    while (ia < a.size() || ib < b.size()) {
        size_t ea = a.find(',', ia), eb = b.find(',', ib);
        if (ea == std::string::npos) ea = a.size();
        if (eb == std::string::npos) eb = b.size();
        std::string fa = a.substr(ia, ea - ia);
        std::string fb = b.substr(ib, eb - ib);
        if (fa != fb) {
            ++total;
            if (shown < 6) {
                if (shown) r += ";";
                r += fa + " vs " + fb;
                ++shown;
            }
        }
        ia = ea + 1;
        ib = eb + 1;
        if (ea >= a.size() && eb >= b.size()) break;
    }
    if (total > shown) r += ";+" + std::to_string(total - shown);
    return r + "]";
}
void out(const std::string& s) {
    if (g_crashArmed) crashStage(s.c_str());
    g_out.push_back(s);
}
unsigned char* fab(int i) { return g_fab[g_side][i]; }
template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(
        static_cast<unsigned char*>(base) + off);
}
void fillFab() {
    for (int i = 0; i < kFabCount; ++i)
        for (size_t j = 0; j < kFabSize; ++j)
            g_fab[g_side][i][j] =
                (unsigned char)((j * 17 + i * 41 + 9) & 0xFF);
}

// ------------------------------------------------------------ global
// AKAR crash 0/7 (batch41, TERAMATI disasm libdtrev lama):
// Global dulu memuat std::vector saved[2], jadi tabel
// g_globals dynamic-init di _GLOBAL__sub_I TU ini dan
// jatuh di .bss. build_apk.sh menjalankan neuter_init.py
// (semua .init_array libdtrev -> dt_noop, ctor global game
// tidak boleh jalan), jadi inisialisasi tabel tidak pernah
// jalan: name/alias=nullptr, origAddr/size=0 untuk 20
// entri. setupCase iterasi global pertama langsung
// std::string("rev_") + nullptr -> strlen(nullptr) =
// SIGSEGV deterministik sebelum saveGlobals/patch (diag
// ikut crash, marker berhenti sesudah "claims").
// Fix: Global wajib trivial/const-init (tabel masuk
// .data, tanpa ctor); buffer saved dipisah ke
// g_globalSaved (zero-init = vector kosong valid).
// static_assert menjaga vector/string tidak masuk lagi.
struct Global {
    const char* name;
    const char* alias; // nama rev bila beda, else nullptr
    uintptr_t origAddr;
    size_t size;
    void* storage[2];
    bool shared;
};
static_assert(std::is_trivially_copyable<Global>::value,
              "Global harus const-init: init_array libdtrev "
              "di-neuter, dynamic-init tidak pernah jalan");
enum GlobalId {
    kMsLine = 0, kModelInfoPtrs, kTxdPool, kEntryExitPool,
    kThePaths, kAnimNum, kColBBox, kColPed1, kColWeapon,
    kHandlingMgr, kPedPool, kVehiclePool, kFireManager,
    kVisLodCount, kVisEntCount, kVisLodPtrs, kVisEntPtrs,
    kCarGenArray, kTimeStep, kGpRelated, kNumGlobals
};
Global g_globals[kNumGlobals] = {
    {"_ZN11CFileLoader7ms_lineE", nullptr, 0xBC0FC4, 512},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr, 0xB666E0,
     0x27100},
    {"_ZN9CTxdStore11ms_pTxdPoolE", nullptr, 0xD28568, 8},
    {"_ZN17CEntryExitManager17mp_poolEntryExitsE", nullptr,
     0x981F80, 8},
    {"ThePaths", nullptr, 0x9869C0, 19624},
    // batch36: alias 27... salah panjang; storage rev
    // rev__ZN12CAnimManager26... ada di dynsym libdtrev,
    // alias lama membuat shared=true lalu validasi
    // rev_ slot gagal.
    {"_ZN12CAnimManager26ms_numAnimAssocDefinitionsE", nullptr,
     0xBA8918, 4},
    {"_ZN14CTempColModels15ms_colModelBBoxE", nullptr, 0x9760C8,
     56},
    {"_ZN14CTempColModels15ms_colModelPed1E", nullptr, 0x976560,
     56},
    {"_ZN14CTempColModels17ms_colModelWeaponE", nullptr,
     0x976790, 56},
    {"mod_HandlingManager", nullptr, 0xCA6844, 50724},
    {"_ZN6CPools11ms_pPedPoolE", nullptr, 0xBC3BB8, 8},
    {"_ZN6CPools15ms_pVehiclePoolE", nullptr, 0xBC3BC0, 8},
    {"gFireManager", nullptr, 0xBC12D8, 3368},
    {"_ZN9CRenderer19ms_nNoOfVisibleLodsE", nullptr, 0xBCF8E8,
     4},
    {"_ZN9CRenderer23ms_nNoOfVisibleEntitiesE", nullptr,
     0xBCF8E4, 4},
    {"_ZN9CRenderer18ms_aVisibleLodPtrsE", nullptr, 0xBD1840,
     8000},
    {"_ZN9CRenderer21ms_aVisibleEntityPtrsE", nullptr, 0xBCF900,
     8000},
    {"_ZN17CTheCarGenerators17CarGeneratorArrayE", nullptr,
     0xCA27B0, 16000},
    {"_ZN6CTimer12ms_fTimeStepE", nullptr, 0xBDC580, 4},
    {"_ZL23gpRelatedModelInfoIndex", nullptr, 0xBC11C4, 4},
};
// Buffer save per global/sisi, terpisah dari tabel const-
// init di atas (lihat komentar struct Global).
std::vector<unsigned char> g_globalSaved[kNumGlobals][2];
void* gstorage(int id) { return g_globals[id].storage[g_side]; }
template <typename T> T& gref(int id) {
    return *reinterpret_cast<T*>(gstorage(id));
}
// Entri array global yang di-seed/dipulihkan skrip.
const int kModelEntries[] = {7, 42, 123, 508, 900};
void* g_modelSaved[2][1024] = {};
bool g_globalsSaved = false;
void saveGlobals() {
    g_globalsSaved = true;
    for (int i = 0; i < kNumGlobals; ++i) {
        auto& g = g_globals[i];
        // Array besar: hanya rentang yang disentuh skrip.
        size_t n = g.size;
        if (n > 1024 && i != kMsLine) n = 1024;
        for (int side = 0; side < 2; ++side) {
            if (!g.storage[side]) {
                g_globalSaved[i][side].clear();
                continue;
            }
            g_globalSaved[i][side].assign(
                static_cast<unsigned char*>(g.storage[side]),
                static_cast<unsigned char*>(g.storage[side]) + n);
        }
    }
    // Entri modelInfo jauh di luar 1024 byte pertama.
    for (int idx : kModelEntries)
        for (int side = 0; side < 2; ++side) {
            if (!g_globals[kModelInfoPtrs].storage[side]) continue;
            void* p = static_cast<unsigned char*>(
                          g_globals[kModelInfoPtrs].storage[side]) +
                      idx * 8;
            std::memcpy(&g_modelSaved[side][idx], p, 8);
        }
}
void restoreGlobals() {
    if (!g_globalsSaved) return;
    g_globalsSaved = false;
    for (int i = 0; i < kNumGlobals; ++i)
        for (int side = 0; side < 2; ++side)
            if (g_globals[i].storage[side] &&
                !g_globalSaved[i][side].empty())
                std::memcpy(g_globals[i].storage[side],
                            g_globalSaved[i][side].data(),
                            g_globalSaved[i][side].size());
    for (int idx : kModelEntries)
        for (int side = 0; side < 2; ++side) {
            if (!g_globals[kModelInfoPtrs].storage[side]) continue;
            void* p = static_cast<unsigned char*>(
                          g_globals[kModelInfoPtrs].storage[side]) +
                      idx * 8;
            std::memcpy(p, &g_modelSaved[side][idx], 8);
        }
}

// Callback literal yang dikenal (tag, tidak dipanggil).
void* g_callbackFn[3][2] = {}; // findRelated/setRelated/cloneAttach
const char* kCallbackTag[3] = {"CBFindRelated", "CBSetRelated",
                               "CBCloneAttach"};

std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        static_cast<const unsigned char*>(p);
    for (int i = 0; i < kFabCount; ++i) {
        const unsigned char* base = g_fab[g_side][i];
        if (q >= base && q < base + kFabSize) {
            // Offset 0 tanpa sufiks: model-check menulis
            // "FAB1,ret=FAB2" / "G:ThePaths,7,3"; sufiks
            // +0x0 lama membuat log yang sama persis dua
            // sisi tetap "model hilang" (batch40 path/
            // stream).
            if (q == base) return "FAB" + num(i);
            return "FAB" + num(i) + "+0x" +
                   num((long long)(q - base));
        }
    }
    for (int i = 0; i < kNumGlobals; ++i) {
        const unsigned char* base = static_cast<
            const unsigned char*>(g_globals[i].storage[g_side]);
        if (base && q >= base && q < base + g_globals[i].size) {
            if (q == base)
                return std::string("G:") + g_globals[i].name;
            return std::string("G:") + g_globals[i].name +
                   "+0x" + num((long long)(q - base));
        }
    }
    for (int i = 0; i < 3; ++i)
        // batch47: callback rev nullptr (mangling salah
        // 19SetRelated... di atas) membuat kata nol
        // ter-tag callback di hashNorm/normWord.
        if (p && p == g_callbackFn[i][g_side])
            return kCallbackTag[i];
    {
        char marker = 0;
        uintptr_t sp = reinterpret_cast<uintptr_t>(&marker);
        uintptr_t v = reinterpret_cast<uintptr_t>(p);
        if (v + 0x100000 > sp && v < sp + 0x100000)
            return "stack";
    }
    return "asing";
}
extern void* g_vtbl[2][32];
// Hash ternormalisasi pointer (batch40): fabrikasi berisi
// pointer per sisi (vptr g_vtbl[side], ptr ke FAB lain,
// ptr global) yang alamat mentahnya selalu beda orig/rev,
// jadi hashBytes mentah membuat state beda di semua script
// yang men-seed vptr/pool (modeldef/world/misc/stream)
// meski log sink identik. Kata 8-byte sejajar yang menunjuk
// FAB/vtable/global/callback sisi ini diganti kode tag
// (indeks+offset) sebelum di-hash; divergensi tulis pointer
// (FAB6 vs FAB7, offset beda) tetap terdeteksi.
std::string hashNorm(const unsigned char* p, size_t n) {
    std::vector<unsigned char> buf(p, p + n);
    uintptr_t lo = reinterpret_cast<uintptr_t>(p);
    uintptr_t hi = lo + n;
    for (uintptr_t a = (lo + 7) & ~(uintptr_t)7; a + 8 <= hi;
         a += 8) {
        uint64_t w;
        std::memcpy(&w, reinterpret_cast<const void*>(a), 8);
        const unsigned char* q =
            reinterpret_cast<const unsigned char*>((uintptr_t)w);
        uint64_t code = 0;
        for (int i = 0; i < kFabCount && !code; ++i) {
            const unsigned char* base = g_fab[g_side][i];
            if (q >= base && q < base + kFabSize)
                code = 0xFAB1000000000000ull |
                       ((uint64_t)i << 32) |
                       (uint64_t)(q - base);
        }
        if (!code) {
            const unsigned char* vt = reinterpret_cast<
                const unsigned char*>(g_vtbl[g_side]);
            if (q >= vt && q < vt + 32 * 8)
                code = 0xFAB2000000000000ull |
                       (uint64_t)(q - vt);
        }
        for (int i = 0; i < kNumGlobals && !code; ++i) {
            const unsigned char* base = static_cast<
                const unsigned char*>(g_globals[i].storage[g_side]);
            if (base && q >= base && q < base + g_globals[i].size)
                code = 0xFAB3000000000000ull |
                       ((uint64_t)i << 32) |
                       (uint64_t)(q - base);
        }
        for (int i = 0; i < 3 && !code; ++i)
            if (q && (const void*)q == g_callbackFn[i][g_side])
                code = 0xFAB4000000000000ull | (uint64_t)i;
        if (code)
            std::memcpy(buf.data() + (a - lo), &code, 8);
    }
    return hashBytes(buf.data(), buf.size());
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 64 && s[i]; ++i) {
        unsigned char ch = (unsigned char)s[i];
        if (ch >= 0x20 && ch < 0x7F && ch != '"' && ch != '\\')
            r += (char)ch;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            r += buf;
        }
    }
    return r + "\"";
}

// ------------------------------------------------------------ sink
enum RetKind { kRetVoid, kRetInt, kRetPtr, kRetStr, kRetVec,
               kRetArg0 };
struct Sink {
    const char* label;
    const char* alias[2];
    const char* args; // token koma: i,l,s,p,c,R,f,V,B<n>
    RetKind ret;
};
constexpr int kNumSinks = 86;
Sink g_sinks[kNumSinks] = {
    {"CreateZone", {"_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_", nullptr}, "s,i,f,f,f,f,f,f,i,s", kRetVoid},
    {"GaragesAddOne", {"_ZN8CGarages6AddOneEffffffffhjPcj", nullptr}, "f,f,f,f,f,f,f,f,y,j,s,j", kRetVoid},
    {"GenerateNewOne", {"_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc", nullptr}, "V,j,y,j,j,o,p", kRetVoid},
    {"StuntJumpAddOne", {"_ZN17CStuntJumpManager6AddOneERK9CBoundBoxS2_RK7CVectori", nullptr}, "B24,B24,B12,i", kRetVoid},
    {"AddMirrorZone", {"_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff", nullptr}, "B12,f,f,f,f,f,f,W,f,f,f,f", kRetVoid},
    {"AddCullZone", {"_ZN10CCullZones11AddCullZoneERK7CVectorffffffts", nullptr}, "B12,f,f,f,f,f,f,W,w", kRetVoid},
    {"RegisterAudioBox", {"_ZN11CAudioZones16RegisterAudioBoxEPcibffffff", nullptr}, "s,i,o,f,f,f,f,f,f", kRetVoid},
    {"RegisterAudioSphere", {"_ZN11CAudioZones19RegisterAudioSphereEPcibffff", nullptr}, "s,i,o,f,f,f,f", kRetVoid},
    {"OcclusionAddOne", {"_ZN10COcclusion6AddOneEfffffffffjb", nullptr}, "f,f,f,f,f,f,f,f,f,j,o", kRetVoid},
    {"TimeCycleAddOne", {"_ZN10CTimeCycle6AddOneER4CBoxsifff", nullptr}, "B24,w,i,f,f,f", kRetVoid},
    {"CBoxSet", {"_ZN4CBox3SetERK7CVectorS2_", nullptr}, "p,B12,B12", kRetVoid},
    {"FindTxdSlot", {"_ZN9CTxdStore11FindTxdSlotEPKc", nullptr}, "s", kRetInt},
    {"AddTxdSlot", {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b", nullptr}, "s,s,o", kRetInt},
    {"EntryExitAddOne", {"_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc", nullptr}, "f,f,f,f,f,f,f,f,f,f,f,i,i,i,i,i,i,s", kRetInt},
    {"StoreNodePed", {"_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh", nullptr}, "p,w,w,z,z,w,w,w,f,o,y,o,y", kRetVoid},
    {"StoreDetachedPed", {"_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb", nullptr}, "p,i,z,i,f,f,f,f,o,o,o,y,o,y,o", kRetVoid},
    {"StoreNodeCar", {"_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh", nullptr}, "p,w,w,z,z,w,w,w,f,z,z,o,o,y,o,o,y,y", kRetVoid},
    {"StoreDetachedCar", {"_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh", nullptr}, "p,i,z,i,f,f,f,f,z,z,o,o,y,o,o,y,o,y", kRetVoid},
    {"AddClumpModel", {"_ZN10CModelInfo13AddClumpModelEi", nullptr}, "i", kRetPtr},
    {"AddWeaponModel", {"_ZN10CModelInfo14AddWeaponModelEi", nullptr}, "i", kRetPtr},
    {"AddPedModel", {"_ZN10CModelInfo11AddPedModelEi", nullptr}, "i", kRetPtr},
    {"AddVehicleModel", {"_ZN10CModelInfo15AddVehicleModelEi", nullptr}, "i", kRetPtr},
    {"GetUppercaseKey", {"_ZN7CKeyGen15GetUppercaseKeyEPKc", nullptr}, "s", kRetInt},
    {"GetModelCDName", {"_ZN10CStreaming14GetModelCDNameEi", nullptr}, "i", kRetStr},
    {"SetTexDictionary", {"_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_", nullptr}, "p,s,s", kRetVoid},
    {"SetColModel", {"_ZN14CBaseModelInfo11SetColModelEP9CColModelb", nullptr}, "p,p,i", kRetVoid},
    {"FindPedType", {"_ZN8CPedType11FindPedTypeEPc", nullptr}, "s", kRetInt},
    {"GetPedStatType", {"_ZN9CPedStats14GetPedStatTypeEPc", nullptr}, "s", kRetInt},
    {"GetAnimGroupName", {"_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId", nullptr}, "i", kRetStr},
    {"GetAudioPedType", {"_ZN23CAEPedSpeechAudioEntity15GetAudioPedTypeEPc", "_ZN24CAEPedSpeechAudioEntity15GetAudioPedTypeEPc"}, "s", kRetInt},
    {"GetVoice", {"_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs", "_ZN24CAEPedSpeechAudioEntity8GetVoiceEPcs"}, "s,w", kRetInt},
    {"GetHandlingId", {"_ZN16cHandlingDataMgr13GetHandlingIdEPKc", nullptr}, "p,s", kRetInt},
    {"ReadLine", {"_ZN8CFileMgr8ReadLineEyPci", nullptr}, "l,p,i", kRetInt},
    {"CheckForPump", {"_Z12CheckForPumpv", nullptr}, "", kRetVoid},
    {"RwStreamOpen", {"_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv", nullptr}, "i,i,s", kRetPtr},
    {"RwStreamFindChunk", {"_Z17RwStreamFindChunkP8RwStreamjPjS1_", nullptr}, "p,j,p,p", kRetInt},
    {"RpClumpStreamRead", {"_Z17RpClumpStreamReadP8RwStream", nullptr}, "p", kRetPtr},
    {"RwStreamClose", {"_Z13RwStreamCloseP8RwStreamPv", nullptr}, "p,p", kRetVoid},
    {"TexDictGtaStreamRead", {"_Z28RwTexDictionaryGtaStreamReadP8RwStream", nullptr}, "p", kRetPtr},
    {"TexDictCreate", {"_Z21RwTexDictionaryCreatev", nullptr}, "", kRetPtr},
    {"ForAllAtomics", {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_", nullptr}, "p,c,p", kRetPtr},
    {"RpClumpDestroy", {"_Z14RpClumpDestroyP7RpClump", nullptr}, "p", kRetInt},
    {"GetFrameNodeName", {"_Z16GetFrameNodeNameP7RwFrame", nullptr}, "p", kRetStr},
    {"GetModelInfo", {"_ZN10CModelInfo12GetModelInfoEPKcPi", nullptr}, "s,p", kRetPtr},
    {"UseCommonTexDict", {"_ZN17CVehicleModelInfo30UseCommonVehicleTexDicationaryEv", nullptr}, "", kRetVoid},
    {"StopCommonTexDict", {"_ZN17CVehicleModelInfo36StopUsingCommonVehicleTexDicationaryEv", nullptr}, "", kRetVoid},
    {"GtaStreamRead1", {"_Z21RpClumpGtaStreamRead1P8RwStream", nullptr}, "p", kRetInt},
    {"GtaStreamRead2", {"_Z21RpClumpGtaStreamRead2P8RwStream", nullptr}, "p", kRetPtr},
    {"CollisionSetModelInfo", {"_ZN16CCollisionPlugin12SetModelInfoEP15CClumpModelInfo", nullptr}, "p", kRetVoid},
    {"RpClumpCreate", {"_Z13RpClumpCreatev", nullptr}, "", kRetPtr},
    {"RwFrameCreate", {"_Z13RwFrameCreatev", nullptr}, "", kRetPtr},
    {"FrameCloneLink", {"_Z26_rwFrameCloneAndLinkClonesP7RwFrame", nullptr}, "p", kRetPtr},
    {"FrameAddChild", {"_Z15RwFrameAddChildP7RwFrameS0_", nullptr}, "p,p", kRetPtr},
    {"RegisterReference", {"_ZN7CEntity17RegisterReferenceEPPS_", nullptr}, "p,R", kRetVoid},
    {"RemoveDetonatorProjectiles", {"_ZN15CProjectileInfo26RemoveDetonatorProjectilesEv", nullptr}, "", kRetVoid},
    {"ExtinguishCarFire", {"_ZN8CVehicle17ExtinguishCarFireEv", nullptr}, "p", kRetVoid},
    {"IsPlayer", {"_ZNK4CPed8IsPlayerEv", nullptr}, "p", kRetInt},
    {"PedCanBeDeleted", {"_ZN4CPed12CanBeDeletedEv", nullptr}, "p", kRetInt},
    {"RemovePed", {"_ZN11CPopulation9RemovePedEP4CPed", nullptr}, "p", kRetVoid},
    {"VehicleCanBeDeleted", {"_ZNK8CVehicle12CanBeDeletedEv", nullptr}, "p", kRetInt},
    {"FindPlayerPed", {"_Z13FindPlayerPedi", nullptr}, "i", kRetPtr},
    {"CleanUpOldReference", {"_ZN7CEntity19CleanUpOldReferenceEPPS_", nullptr}, "p,R", kRetVoid},
    {"RemovePassenger", {"_ZN8CVehicle15RemovePassengerEP4CPed", nullptr}, "p,p", kRetVoid},
    {"IsVehicleInteresting", {"_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle", nullptr}, "p", kRetInt},
    {"StoreCarGarage", {"_ZN8CGarages33StoreCarInNearestImpoundingGarageEP8CVehicle", nullptr}, "p", kRetVoid},
    {"RemoveInterestingVehicle", {"_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle", nullptr}, "p", kRetVoid},
    {"RemoveFromMovingList", {"_ZN9CPhysical20RemoveFromMovingListEv", nullptr}, "p", kRetVoid},
    {"StartFireEnt", {"_ZN12CFireManager9StartFireEP7CEntityS1_fhja", nullptr}, "p,p,p,f,y,j,z", kRetVoid},
    {"GetLocalDirection", {"_ZN4CPed17GetLocalDirectionERK9CVector2D", nullptr}, "p,B8", kRetInt},
    {"GenerateDamageEvent", {"_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi", nullptr}, "p,p,i,i,i,i", kRetVoid},
    {"InsertSortedList", {"_ZN18CVisibilityPlugins26InsertEntityIntoSortedListEP7CEntityf", nullptr}, "p,f", kRetInt},
    {"Get2dEffect", {"_ZN14CBaseModelInfo11Get2dEffectEi", nullptr}, "p,i", kRetPtr},
    {"AllocateMatrix", {"_ZN10CPlaceable14AllocateMatrixEv", nullptr}, "p", kRetVoid},
    {"SimpleUpdateMatrix", {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", nullptr}, "p,p", kRetVoid},
    {"MatrixMulVec", {"_ZmlRK7CMatrixRK7CVector", nullptr}, "B64,B12", kRetVec},
    {"GetPedAttractorManager", {"_Z22GetPedAttractorManagerv", nullptr}, "", kRetPtr},
    {"HasEmptySlot", {"_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity", nullptr}, "p,p,p", kRetInt},
    {"Rand", {"rand", nullptr}, "", kRetInt},
    {"CreateCarGenerator", {"_ZN17CTheCarGenerators18CreateCarGeneratorEffffisshhhtthh", nullptr}, "f,f,f,f,i,w,w,y,y,y,W,W,y,y", kRetInt},
    {"CarGeneratorSwitchOn", {"_ZN13CCarGenerator8SwitchOnEv", nullptr}, "p", kRetVoid},
    {"WorldRemove", {"_ZN6CWorld6RemoveEP7CEntity", nullptr}, "p", kRetVoid},
    {"WorldAdd", {"_ZN6CWorld3AddEP7CEntity", nullptr}, "p", kRetVoid},
    {"MatrixAssign", {"_ZN7CMatrixaSERKS_", nullptr}, "p,p", kRetArg0},
    {"MatrixUpdateRw", {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", nullptr}, "p,p", kRetVoid},
    {"SimpleUpdateRw", {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", nullptr}, "p,p", kRetVoid},
    {"UpdateRwFrame", {"_ZN7CEntity13UpdateRwFrameEv", nullptr}, "p", kRetVoid},
};
enum SinkId {
    kSinkCreateZone,
    kSinkGaragesAddOne,
    kSinkGenerateNewOne,
    kSinkStuntJumpAddOne,
    kSinkAddMirrorZone,
    kSinkAddCullZone,
    kSinkRegisterAudioBox,
    kSinkRegisterAudioSphere,
    kSinkOcclusionAddOne,
    kSinkTimeCycleAddOne,
    kSinkCBoxSet,
    kSinkFindTxdSlot,
    kSinkAddTxdSlot,
    kSinkEntryExitAddOne,
    kSinkStoreNodePed,
    kSinkStoreDetachedPed,
    kSinkStoreNodeCar,
    kSinkStoreDetachedCar,
    kSinkAddClumpModel,
    kSinkAddWeaponModel,
    kSinkAddPedModel,
    kSinkAddVehicleModel,
    kSinkGetUppercaseKey,
    kSinkGetModelCDName,
    kSinkSetTexDictionary,
    kSinkSetColModel,
    kSinkFindPedType,
    kSinkGetPedStatType,
    kSinkGetAnimGroupName,
    kSinkGetAudioPedType,
    kSinkGetVoice,
    kSinkGetHandlingId,
    kSinkReadLine,
    kSinkCheckForPump,
    kSinkRwStreamOpen,
    kSinkRwStreamFindChunk,
    kSinkRpClumpStreamRead,
    kSinkRwStreamClose,
    kSinkTexDictGtaStreamRead,
    kSinkTexDictCreate,
    kSinkForAllAtomics,
    kSinkRpClumpDestroy,
    kSinkGetFrameNodeName,
    kSinkGetModelInfo,
    kSinkUseCommonTexDict,
    kSinkStopCommonTexDict,
    kSinkGtaStreamRead1,
    kSinkGtaStreamRead2,
    kSinkCollisionSetModelInfo,
    kSinkRpClumpCreate,
    kSinkRwFrameCreate,
    kSinkFrameCloneLink,
    kSinkFrameAddChild,
    kSinkRegisterReference,
    kSinkRemoveDetonatorProjectiles,
    kSinkExtinguishCarFire,
    kSinkIsPlayer,
    kSinkPedCanBeDeleted,
    kSinkRemovePed,
    kSinkVehicleCanBeDeleted,
    kSinkFindPlayerPed,
    kSinkCleanUpOldReference,
    kSinkRemovePassenger,
    kSinkIsVehicleInteresting,
    kSinkStoreCarGarage,
    kSinkRemoveInterestingVehicle,
    kSinkRemoveFromMovingList,
    kSinkStartFireEnt,
    kSinkGetLocalDirection,
    kSinkGenerateDamageEvent,
    kSinkInsertSortedList,
    kSinkGet2dEffect,
    kSinkAllocateMatrix,
    kSinkSimpleUpdateMatrix,
    kSinkMatrixMulVec,
    kSinkGetPedAttractorManager,
    kSinkHasEmptySlot,
    kSinkRand,
    kSinkCreateCarGenerator,
    kSinkCarGeneratorSwitchOn,
    kSinkWorldRemove,
    kSinkWorldAdd,
    kSinkMatrixAssign,
    kSinkMatrixUpdateRw,
    kSinkSimpleUpdateRw,
    kSinkUpdateRwFrame,
};

struct Capture {
    int64_t x[8];
    double d[8];
    int64_t stack[8];
    int64_t retX;
    double retD[3];
};
int g_sinkCount[kNumSinks] = {};
std::vector<int64_t> g_preset[kNumSinks];
std::vector<const char*> g_presetStr[kNumSinks];
float g_retVec[3] = {0, 0, 0};
const char* g_readLineText = "";
int g_allocMatrixFab = 5;
int g_hookSink = -1;
int g_hookAt = 1;
bool g_hookDone = false;
std::function<void()> g_hook;

int64_t presetAt(int sink, int idx, int64_t dflt) {
    const auto& v = g_preset[sink];
    if (v.empty()) return dflt;
    return v[idx < (int)v.size() ? idx : (int)v.size() - 1];
}

} // namespace batch_coremath

extern "C" void batch_coremath_handler(int sinkId, void* capPtr) {
    using namespace batch_coremath;
    Capture& cap = *static_cast<Capture*>(capPtr);
    cap.retX = 0;
    cap.retD[0] = cap.retD[1] = cap.retD[2] = 0;
    if (!g_inClaim || g_inRecorder) return;
    const Sink& sink = g_sinks[sinkId];
    int idx = g_sinkCount[sinkId]++;
    // Alokasi AAPCS: int->x0..x7, float->s0..s7, sisa stack
    // berurutan; V (CVector HFA) 3 register float.
    int xi = 0, fi = 0, si = 0;
    auto nextInt = [&]() -> int64_t {
        if (xi < 8) return cap.x[xi++];
        return si < 8 ? cap.stack[si++] : 0;
    };
    auto nextFloat = [&]() -> uint32_t {
        uint64_t bits;
        if (fi < 8) {
            double dv = cap.d[fi++];
            std::memcpy(&bits, &dv, 8);
        } else {
            bits = si < 8 ? (uint64_t)cap.stack[si++] : 0;
        }
        return (uint32_t)bits;
    };
    std::string line = std::string(sink.label) + "[sink](";
    bool first = true;
    int64_t arg0 = cap.x[0];
    const char* p = sink.args;
    while (*p) {
        std::string tok;
        while (*p && *p != ',') tok += *p++;
        if (*p == ',') ++p;
        if (!first) line += ",";
        first = false;
        if (tok == "i") {
            line += num((int32_t)nextInt());
        } else if (tok == "j") {
            line += num((long long)(uint32_t)nextInt());
        } else if (tok == "w") {
            line += num((int16_t)nextInt());
        } else if (tok == "W") {
            line += num((uint16_t)nextInt());
        } else if (tok == "z") {
            line += num((int8_t)nextInt());
        } else if (tok == "y" || tok == "o") {
            line += num((uint8_t)nextInt());
        } else if (tok == "l") {
            line += num(nextInt());
        } else if (tok == "f") {
            line += "f" + hex32(nextFloat());
        } else if (tok == "V") {
            line += "V(" + hex32(nextFloat()) + "," +
                    hex32(nextFloat()) + "," +
                    hex32(nextFloat()) + ")";
        } else if (tok == "s") {
            line += strTag(
                reinterpret_cast<const char*>(nextInt()));
        } else if (tok == "p" || tok == "c") {
            line += ptrTag(
                reinterpret_cast<const void*>(nextInt()));
        } else if (tok == "R") {
            const void* rp =
                reinterpret_cast<const void*>(nextInt());
            line += "&" + ptrTag(rp) + "->" +
                    (rp ? ptrTag(*reinterpret_cast<void* const*>(
                              rp))
                        : std::string("NULL"));
        } else if (tok[0] == 'B') {
            int n = std::atoi(tok.c_str() + 1);
            const unsigned char* bp =
                reinterpret_cast<const unsigned char*>(nextInt());
            if (!bp) {
                line += "NULL";
            } else {
                line += "B" + num(n) + ":" +
                        hashNorm(bp, (size_t)n) + "[";
                for (int i = 0; i + 4 <= n && i < 64; i += 4) {
                    uint32_t w;
                    std::memcpy(&w, bp + i, 4);
                    if (i) line += ",";
                    line += hex32(w);
                }
                line += "]";
            }
        }
    }
    // Nilai kembali preset + semantik tulis dinyatakan.
    int64_t preset = presetAt(sinkId, idx, 0);
    switch (sink.ret) {
    case kRetVoid: break;
    case kRetInt: cap.retX = preset; break;
    case kRetPtr:
        cap.retX = preset < 0 || preset >= kFabCount
                       ? 0
                       : (int64_t)(uintptr_t)fab((int)preset);
        break;
    case kRetStr: {
        const auto& v = g_presetStr[sinkId];
        const char* s = v.empty()
                            ? ""
                            : v[idx < (int)v.size()
                                    ? idx
                                    : (int)v.size() - 1];
        cap.retX = (int64_t)(uintptr_t)s;
        break;
    }
    case kRetVec:
        for (int i = 0; i < 3; ++i) {
            uint32_t bits;
            std::memcpy(&bits, &g_retVec[i], 4);
            uint64_t wide = bits;
            std::memcpy(&cap.retD[i], &wide, 8);
        }
        break;
    case kRetArg0: cap.retX = arg0; break;
    }
    if (sinkId == kSinkReadLine && preset != 0) {
        char* buf = reinterpret_cast<char*>(cap.x[1]);
        if (buf) std::strcpy(buf, g_readLineText);
    } else if (sinkId == kSinkCBoxSet) {
        unsigned char* box =
            reinterpret_cast<unsigned char*>(cap.x[0]);
        if (box) {
            std::memcpy(box, (void*)(uintptr_t)cap.x[1], 12);
            std::memcpy(box + 12, (void*)(uintptr_t)cap.x[2],
                        12);
        }
    } else if (sinkId == kSinkAllocateMatrix) {
        if (cap.x[0])
            at<void*>((void*)(uintptr_t)cap.x[0], 0x18) =
                fab(g_allocMatrixFab);
    } else if (sinkId == kSinkSimpleUpdateMatrix) {
        unsigned char* mat =
            reinterpret_cast<unsigned char*>(cap.x[1]);
        const float* tr =
            reinterpret_cast<const float*>(cap.x[0]);
        if (mat && tr) {
            std::memset(mat, 0, 0x50);
            at<float>(mat, 0x00) = 1.0f;
            at<float>(mat, 0x14) = 1.0f;
            at<float>(mat, 0x28) = 1.0f;
            at<float>(mat, 0x30) = tr[0];
            at<float>(mat, 0x34) = tr[1];
            at<float>(mat, 0x38) = tr[2];
        }
    } else if (sinkId == kSinkMatrixAssign) {
        if (cap.x[0] && cap.x[1])
            std::memcpy((void*)(uintptr_t)cap.x[0],
                        (void*)(uintptr_t)cap.x[1], 0x50);
    }
    line += ",ret=";
    if (sink.ret == kRetPtr || sink.ret == kRetArg0)
        line += ptrTag((const void*)(uintptr_t)cap.retX);
    else if (sink.ret == kRetStr)
        line += strTag((const char*)(uintptr_t)cap.retX);
    else if (sink.ret == kRetVec)
        line += "V";
    else
        line += num(cap.retX);
    line += ")";
    g_inRecorder = true;
    out(line);
    g_inRecorder = false;
    if (g_hook && !g_hookDone && sinkId == g_hookSink &&
        idx + 1 == g_hookAt) {
        g_hookDone = true;
        g_inRecorder = true;
        out("mutasi/reentransi@" + std::string(sink.label));
        g_inRecorder = false;
        auto hook = g_hook;
        hook();
    }
}

namespace batch_coremath {

// Trampolin per sink: tangkap register + stack, panggil
// handler, kembalikan x0/d0-d2.
#define BCM_REC(N)                                                     \
    extern "C" void batch_coremath_rec_##N();                          \
    asm(".text\n"                                                      \
        ".globl batch_coremath_rec_" #N "\n"                           \
        "batch_coremath_rec_" #N ":\n"                                 \
        "sub sp, sp, #288\n"                                           \
        "stp x0, x1, [sp, #0]\n"                                       \
        "stp x2, x3, [sp, #16]\n"                                      \
        "stp x4, x5, [sp, #32]\n"                                      \
        "stp x6, x7, [sp, #48]\n"                                      \
        "stp d0, d1, [sp, #64]\n"                                      \
        "stp d2, d3, [sp, #80]\n"                                      \
        "stp d4, d5, [sp, #96]\n"                                      \
        "stp d6, d7, [sp, #112]\n"                                     \
        "ldp x9, x10, [sp, #288]\n"                                    \
        "stp x9, x10, [sp, #128]\n"                                    \
        "ldp x9, x10, [sp, #304]\n"                                    \
        "stp x9, x10, [sp, #144]\n"                                    \
        "ldp x9, x10, [sp, #320]\n"                                    \
        "stp x9, x10, [sp, #160]\n"                                    \
        "ldp x9, x10, [sp, #336]\n"                                    \
        "stp x9, x10, [sp, #176]\n"                                    \
        "str x30, [sp, #224]\n"                                        \
        "mov w0, #" #N "\n"                                            \
        "mov x1, sp\n"                                                 \
        "bl batch_coremath_handler\n"                                  \
        "ldr x0, [sp, #192]\n"                                         \
        "ldp d0, d1, [sp, #200]\n"                                     \
        "ldr d2, [sp, #216]\n"                                         \
        "ldr x30, [sp, #224]\n"                                        \
        "add sp, sp, #288\n"                                           \
        "ret\n")
BCM_REC(0); BCM_REC(1); BCM_REC(2); BCM_REC(3); BCM_REC(4); BCM_REC(5); BCM_REC(6); BCM_REC(7); BCM_REC(8); BCM_REC(9);
BCM_REC(10); BCM_REC(11); BCM_REC(12); BCM_REC(13); BCM_REC(14); BCM_REC(15); BCM_REC(16); BCM_REC(17); BCM_REC(18); BCM_REC(19);
BCM_REC(20); BCM_REC(21); BCM_REC(22); BCM_REC(23); BCM_REC(24); BCM_REC(25); BCM_REC(26); BCM_REC(27); BCM_REC(28); BCM_REC(29);
BCM_REC(30); BCM_REC(31); BCM_REC(32); BCM_REC(33); BCM_REC(34); BCM_REC(35); BCM_REC(36); BCM_REC(37); BCM_REC(38); BCM_REC(39);
BCM_REC(40); BCM_REC(41); BCM_REC(42); BCM_REC(43); BCM_REC(44); BCM_REC(45); BCM_REC(46); BCM_REC(47); BCM_REC(48); BCM_REC(49);
BCM_REC(50); BCM_REC(51); BCM_REC(52); BCM_REC(53); BCM_REC(54); BCM_REC(55); BCM_REC(56); BCM_REC(57); BCM_REC(58); BCM_REC(59);
BCM_REC(60); BCM_REC(61); BCM_REC(62); BCM_REC(63); BCM_REC(64); BCM_REC(65); BCM_REC(66); BCM_REC(67); BCM_REC(68); BCM_REC(69);
BCM_REC(70); BCM_REC(71); BCM_REC(72); BCM_REC(73); BCM_REC(74); BCM_REC(75); BCM_REC(76); BCM_REC(77); BCM_REC(78); BCM_REC(79);
BCM_REC(80); BCM_REC(81); BCM_REC(82); BCM_REC(83); BCM_REC(84); BCM_REC(85);
void* g_recFn[kNumSinks] = {
    (void*)&batch_coremath_rec_0, (void*)&batch_coremath_rec_1, (void*)&batch_coremath_rec_2, (void*)&batch_coremath_rec_3, (void*)&batch_coremath_rec_4, (void*)&batch_coremath_rec_5,
    (void*)&batch_coremath_rec_6, (void*)&batch_coremath_rec_7, (void*)&batch_coremath_rec_8, (void*)&batch_coremath_rec_9, (void*)&batch_coremath_rec_10, (void*)&batch_coremath_rec_11,
    (void*)&batch_coremath_rec_12, (void*)&batch_coremath_rec_13, (void*)&batch_coremath_rec_14, (void*)&batch_coremath_rec_15, (void*)&batch_coremath_rec_16, (void*)&batch_coremath_rec_17,
    (void*)&batch_coremath_rec_18, (void*)&batch_coremath_rec_19, (void*)&batch_coremath_rec_20, (void*)&batch_coremath_rec_21, (void*)&batch_coremath_rec_22, (void*)&batch_coremath_rec_23,
    (void*)&batch_coremath_rec_24, (void*)&batch_coremath_rec_25, (void*)&batch_coremath_rec_26, (void*)&batch_coremath_rec_27, (void*)&batch_coremath_rec_28, (void*)&batch_coremath_rec_29,
    (void*)&batch_coremath_rec_30, (void*)&batch_coremath_rec_31, (void*)&batch_coremath_rec_32, (void*)&batch_coremath_rec_33, (void*)&batch_coremath_rec_34, (void*)&batch_coremath_rec_35,
    (void*)&batch_coremath_rec_36, (void*)&batch_coremath_rec_37, (void*)&batch_coremath_rec_38, (void*)&batch_coremath_rec_39, (void*)&batch_coremath_rec_40, (void*)&batch_coremath_rec_41,
    (void*)&batch_coremath_rec_42, (void*)&batch_coremath_rec_43, (void*)&batch_coremath_rec_44, (void*)&batch_coremath_rec_45, (void*)&batch_coremath_rec_46, (void*)&batch_coremath_rec_47,
    (void*)&batch_coremath_rec_48, (void*)&batch_coremath_rec_49, (void*)&batch_coremath_rec_50, (void*)&batch_coremath_rec_51, (void*)&batch_coremath_rec_52, (void*)&batch_coremath_rec_53,
    (void*)&batch_coremath_rec_54, (void*)&batch_coremath_rec_55, (void*)&batch_coremath_rec_56, (void*)&batch_coremath_rec_57, (void*)&batch_coremath_rec_58, (void*)&batch_coremath_rec_59,
    (void*)&batch_coremath_rec_60, (void*)&batch_coremath_rec_61, (void*)&batch_coremath_rec_62, (void*)&batch_coremath_rec_63, (void*)&batch_coremath_rec_64, (void*)&batch_coremath_rec_65,
    (void*)&batch_coremath_rec_66, (void*)&batch_coremath_rec_67, (void*)&batch_coremath_rec_68, (void*)&batch_coremath_rec_69, (void*)&batch_coremath_rec_70, (void*)&batch_coremath_rec_71,
    (void*)&batch_coremath_rec_72, (void*)&batch_coremath_rec_73, (void*)&batch_coremath_rec_74, (void*)&batch_coremath_rec_75, (void*)&batch_coremath_rec_76, (void*)&batch_coremath_rec_77,
    (void*)&batch_coremath_rec_78, (void*)&batch_coremath_rec_79, (void*)&batch_coremath_rec_80, (void*)&batch_coremath_rec_81, (void*)&batch_coremath_rec_82, (void*)&batch_coremath_rec_83,
    (void*)&batch_coremath_rec_84, (void*)&batch_coremath_rec_85,
};

// ------------------------------------------------------------ virtual
// Vtable fabrikasi: slot idx*8 -> perekam virtual idx.
// Preset kembali per offset; argumen string hanya slot
// SetAnimFile 0x68, selain itu ptr-tag/int.
int64_t g_virtPreset[32][4] = {};
int g_virtCount[32] = {};
template <int N>
int64_t virtStub(int64_t x0, int64_t x1, int64_t) {
    if (!g_inClaim || g_inRecorder) return 0;
    int idx = g_virtCount[N]++;
    int64_t preset = g_virtPreset[N][idx < 4 ? idx : 3];
    // AsAtomicModelInfoPtr (0x10): preset = indeks fabrikasi.
    int64_t ret = preset;
    if (N == 2)
        ret = preset < 0 ? 0
                         : (int64_t)(uintptr_t)fab((int)preset);
    g_inRecorder = true;
    out("VIRT@" + num(N * 8) + "[sink](this=" +
        ptrTag((const void*)(uintptr_t)x0) + ",arg=" +
        (N == 13 ? strTag((const char*)(uintptr_t)x1)
                 : ptrTag((const void*)(uintptr_t)x1)) +
        ",ret=" + num(ret == preset ? ret : preset) + ")");
    g_inRecorder = false;
    return ret;
}
template <int... Is>
void initVtableImpl(void** vt, std::integer_sequence<int, Is...>) {
    ((vt[Is] = (void*)&virtStub<Is>), ...);
}
void* g_vtbl[2][32] = {};
void initVtables() {
    for (int side = 0; side < 2; ++side)
        initVtableImpl(g_vtbl[side],
                       std::make_integer_sequence<int, 32>{});
}
void seedVptr(void* obj) {
    *reinterpret_cast<void**>(obj) = g_vtbl[g_side];
}

// ------------------------------------------------------------ GOT patch
// Indeks GOT per DSO dibangun sekali (satu pass reloc),
// bukan scan ulang per nama: setupCase lama memanggil
// findGotSlots +-322x, tiap kali dladdr + scan 20rb
// (orig) / 108rb (rev) reloc + strcmp nama mangled --
// +-23jt iterasi reloc + jutaan strcmp/alokasi string
// per case, dan diag setup crash signal 11 sebelum
// checkpoint mana pun terlaporkan (rerun 2026-12-21,
// 7/7 crash). Semantik slot persis sama (filter
// JUMP_SLOT/GLOB_DAT cluster C tetap), hanya lookup
// yang di-cache per base DSO. Marker tahap logcat di
// setupCase/diag melokalisasi crash sisa di rerun
// berikutnya (checkpoint c.check hilang saat crash).
using GotIndex =
    std::unordered_map<std::string, std::vector<void**>>;
const GotIndex& gotIndex(void* fnPtr) {
    static std::unordered_map<uintptr_t, GotIndex> cache;
    static const GotIndex empty;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return empty;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    auto it = cache.find(base);
    if (it != cache.end()) return it->second;
    GotIndex& index = cache[base];
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return index;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(
                base + ph->p_vaddr);
    }
    if (!dyn) return index;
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
    if (!symtab || !strtab) return index;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            unsigned type = ELF64_R_TYPE(rel->r_info);
            if (type != R_AARCH64_JUMP_SLOT &&
                type != R_AARCH64_GLOB_DAT)
                continue;
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* sy = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + sy->st_name);
            index[symName].push_back(
                reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return index;
}
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    const GotIndex& index = gotIndex(fnPtr);
    auto it = index.find(name);
    return it == index.end() ? std::vector<void**>{}
                             : it->second;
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
        // Hanya halaman yang memuat slot (dulu ps+8 selalu
        // menyentuh halaman berikutnya: mprotect gagal
        // bila halaman itu tak terpetakan).
        size_t len = (size_t)(reinterpret_cast<uintptr_t>(slot) -
                              page) +
                     sizeof(void*);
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
struct PatchSet {
    std::vector<GotPatch> patches;
    ~PatchSet() {
        for (auto& p : patches) p.restore();
    }
};

struct Claim {
    const char* mangled;
    uintptr_t addr;
    void* fn[2] = {nullptr, nullptr};
};

// Setup satu case: resolve klaim, verifikasi alamat ledger,
// resolve+validasi global, patch 86 sink kedua DSO.
bool setupCaseInner(dt::Ctx& c, Claim* claims, int nClaims,
               PatchSet& patches, const char* what) {
    __android_log_print(ANDROID_LOG_INFO, "gtarevtest",
                        "bcm stage setup %s claims", what);
    initVtables();
    for (int i = 0; i < nClaims; ++i) {
        claims[i].fn[0] = c.origFn(claims[i].mangled);
        claims[i].fn[1] = c.revFn(claims[i].mangled);
        if (!claims[i].fn[0] || !claims[i].fn[1]) {
            c.check(false, (std::string(what) + " fn " +
                            claims[i].mangled).c_str());
            return false;
        }
    }
    uintptr_t base = dsoBase(claims[0].fn[0]);
    bool ok = base != 0;
    for (int i = 0; i < nClaims; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(claims[i].fn[0]) ==
                       base + claims[i].addr;
    c.check(ok, (std::string(what) + " alamat ledger").c_str());
    if (!ok) return false;
    g_callbackFn[0][0] = reinterpret_cast<void*>(base + 0x5546C8);
    g_callbackFn[1][0] = reinterpret_cast<void*>(base + 0x4D0364);
    g_callbackFn[0][1] = c.revNamedFn(
        "rev__ZN11CFileLoader22FindRelatedModelInfoCBEP8RpAtomicPv");
    g_callbackFn[1][1] = c.revNamedFn(
        "rev__ZN11CFileLoader21SetRelatedModelInfoCBEP8RpAtomicPv");
    g_callbackFn[2][0] = reinterpret_cast<void*>(base + 0x4D06D0);
    g_callbackFn[2][1] = c.revNamedFn(
        "rev__ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv");
    // Global: storage orig base+alamat; rev rev_<nama/alias>
    // bila ada, selain itu storage orig bersama.
    for (auto& g : g_globals) {
        // Fail-closed: tabel nol (dynamic-init ter-neuter,
        // lihat struct Global) harus fail, bukan crash di
        // std::string("rev_") + nullptr di bawah.
        if (!g.name || !g.origAddr || !g.size) { ok = false; break; }
        g.storage[0] = reinterpret_cast<void*>(base + g.origAddr);
        const char* revName = g.alias ? g.alias : g.name;
        g.storage[1] =
            c.revNamedFn((std::string("rev_") + revName).c_str());
        g.shared = g.storage[1] == nullptr;
        if (g.shared) g.storage[1] = g.storage[0];
        // Slot GOT data yang ada wajib menunjuk storage
        // yang di-seed; slot rev_ tanpa storage rev = gagal.
        const char* names[2] = {g.name, g.alias};
        for (int n = 0; n < 2; ++n) {
            if (!names[n]) continue;
            for (void** slot :
                 findGotSlots(claims[0].fn[0], names[n]))
                if (*slot != g.storage[0]) ok = false;
            for (void** slot :
                 findGotSlots(claims[0].fn[1], names[n]))
                if (*slot != g.storage[1]) ok = false;
            std::string rn = std::string("rev_") + names[n];
            for (void** slot :
                 findGotSlots(claims[0].fn[1], rn.c_str())) {
                if (g.shared) ok = false;
                if (*slot != g.storage[1]) ok = false;
            }
        }
    }
    c.check(ok, (std::string(what) + " global kedua DSO").c_str());
    if (!ok) return false;
    __android_log_print(ANDROID_LOG_INFO, "gtarevtest",
                        "bcm stage setup %s saveGlobals", what);
    saveGlobals();
    __android_log_print(ANDROID_LOG_INFO, "gtarevtest",
                        "bcm stage setup %s patch", what);
    // Patch sink: orig slot polos/alias >=1, rev slot
    // polos/rev_/alias >=1 (selain itu badan rev inline/
    // direct dan preset tidak berlaku: gagal eksplisit).
    for (int s = 0; s < kNumSinks; ++s) {
        int found[2] = {0, 0};
        for (int a = 0; a < 2; ++a) {
            const char* name = g_sinks[s].alias[a];
            if (!name) continue;
            for (int side = 0; side < 2; ++side) {
                std::string names[2] = {
                    name, std::string("rev_") + name};
                for (int n = 0; n < 2; ++n) {
                    if (side == 0 && n == 1) continue;
                    for (void** slot : findGotSlots(
                             claims[0].fn[side], names[n].c_str())) {
                        ++found[side];
                        bool dup = false;
                        for (auto& p : patches.patches)
                            if (p.slot == slot) dup = true;
                        if (dup) continue;
                        patches.patches.emplace_back();
                        if (!patches.patches.back().apply(
                                slot, g_recFn[s]))
                            ok = false;
                    }
                }
            }
        }
        if (found[0] < 1 || found[1] < 1) {
            c.check(false,
                    (std::string(what) + " slot sink " +
                     g_sinks[s].label + " orig=" +
                     num(found[0]) + " rev=" + num(found[1]))
                        .c_str());
            ok = false;
        }
    }
    // batch46: patch slot GOT exit/_exit/quick_exit
    // kedua DSO ke trap (lihat exitTrapImpl): exit dari
    // klaim/sink jadi fail/crash bernama, bukan record
    // fail detail {} yang ditolak apply. Slot absen di
    // satu DSO bukan kegagalan (tak semua DSO impor).
    {
        struct ExitSlot {
            const char* name;
            void* trap;
        };
        const ExitSlot exitSlots[] = {
            {"exit", reinterpret_cast<void*>(exitTrap)},
            {"_exit", reinterpret_cast<void*>(_exitTrap)},
            {"quick_exit",
             reinterpret_cast<void*>(quickExitTrap)}};
        for (const auto& es : exitSlots)
            for (int side = 0; side < 2; ++side)
                for (void** slot :
                     findGotSlots(claims[0].fn[side], es.name)) {
                    bool dup = false;
                    for (auto& p : patches.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    patches.patches.emplace_back();
                    if (!patches.patches.back().apply(slot,
                                                      es.trap))
                        ok = false;
                }
    }
    c.check(ok, (std::string(what) + " GOT patch").c_str());
    __android_log_print(ANDROID_LOG_INFO, "gtarevtest",
                        "bcm stage setup %s done ok=%d patches=%zu",
                        what, (int)ok, patches.patches.size());
    return ok;
}

bool setupCase(dt::Ctx& c, Claim* claims, int nClaims,
               PatchSet& patches, const char* what) {
    crashInstall();
    g_crashSig = 0;
    crashStage(what);
    bool ok = false;
    if (sigsetjmp(g_crashJmp, 1) == 0) {
        g_crashArmed = 1;
        ok = setupCaseInner(c, claims, nClaims, patches, what);
        g_crashArmed = 0;
    } else {
        g_crashArmed = 0;
        g_inClaim = false;
        g_inRecorder = false;
        c.check(false, (std::string(what) + " setup crash sig" +
                        num((long long)g_crashSig) + " stage=" +
                        g_crashLast)
                           .c_str());
        ok = false;
    }
    crashRestore();
    return ok;
}

// ------------------------------------------------------------ skrip
void resetScript() {
    fillFab();
    std::memset(g_sinkCount, 0, sizeof g_sinkCount);
    std::memset(g_virtCount, 0, sizeof g_virtCount);
    std::memset(g_virtPreset, 0, sizeof g_virtPreset);
    for (int i = 0; i < kNumSinks; ++i) {
        g_preset[i].clear();
        g_presetStr[i].clear();
    }
    g_retVec[0] = g_retVec[1] = g_retVec[2] = 0;
    g_readLineText = "";
    g_allocMatrixFab = 5;
    g_hook = nullptr;
    g_hookSink = -1;
    g_hookAt = 1;
    g_hookDone = false;
    g_inClaim = false;
    g_inRecorder = false;
    // Global default skrip.
    std::memset(gstorage(kMsLine), 0, 512);
    for (int idx : kModelEntries)
        at<void*>(gstorage(kModelInfoPtrs), idx * 8) = nullptr;
    gref<void*>(kTxdPool) = nullptr;
    gref<void*>(kEntryExitPool) = nullptr;
    gref<int32_t>(kAnimNum) = 0;
    gref<void*>(kPedPool) = nullptr;
    gref<void*>(kVehiclePool) = nullptr;
    gref<int32_t>(kVisLodCount) = 0;
    gref<int32_t>(kVisEntCount) = 0;
    for (int i = 0; i < 16; ++i) {
        at<void*>(gstorage(kVisLodPtrs), i * 8) = nullptr;
        at<void*>(gstorage(kVisEntPtrs), i * 8) = nullptr;
    }
    gref<float>(kTimeStep) = 0.5f;
    gref<int32_t>(kGpRelated) = -7;
}
std::string snapState() {
    std::string s = "state(";
    for (int i = 0; i < kFabCount; ++i)
        s += "fab" + num(i) + "=" +
             hashNorm(g_fab[g_side][i], kFabSize) + ",";
    s += "msLine=" + hashBytes(
             static_cast<unsigned char*>(gstorage(kMsLine)), 512);
    s += ",animNum=" + num(gref<int32_t>(kAnimNum));
    s += ",visLod=" + num(gref<int32_t>(kVisLodCount)) + "[";
    for (int i = 0; i < 4; ++i)
        s += ptrTag(at<void*>(gstorage(kVisLodPtrs), i * 8)) +
             ";";
    s += "],visEnt=" + num(gref<int32_t>(kVisEntCount)) + "[";
    for (int i = 0; i < 4; ++i)
        s += ptrTag(at<void*>(gstorage(kVisEntPtrs), i * 8)) +
             ";";
    s += "],gpRelated=" + num(gref<int32_t>(kGpRelated));
    uint32_t ts;
    float f = gref<float>(kTimeStep);
    std::memcpy(&ts, &f, 4);
    s += ",timeStep=" + hex32(ts);
    s += ",txdPool=" + ptrTag(gref<void*>(kTxdPool));
    s += ",entryPool=" + ptrTag(gref<void*>(kEntryExitPool));
    s += ",pedPool=" + ptrTag(gref<void*>(kPedPool));
    s += ",vehPool=" + ptrTag(gref<void*>(kVehiclePool));
    s += ",modelPtrs[";
    for (int idx : kModelEntries)
        s += num(idx) + "=" +
             ptrTag(at<void*>(gstorage(kModelInfoPtrs), idx * 8)) +
             ";";
    s += "])";
    return s;
}
// batch45: hash fab beda saja tak bisa ditriase
// (batch44 modeldef/stream/world/misc semua
// statefields[fab0=hash vs hash]). Bandingkan kata
// 8-byte ternormalisasi sama seperti hashNorm
// (pointer FAB/vtable/global/callback per sisi jadi
// kode tag) dan sebut offset+nilai dua sisi.
uint64_t normWord(int side, uint64_t w) {
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>((uintptr_t)w);
    for (int i = 0; i < kFabCount; ++i) {
        const unsigned char* base = g_fab[side][i];
        if (q >= base && q < base + kFabSize)
            return 0xFAB1000000000000ull | ((uint64_t)i << 32) |
                   (uint64_t)(q - base);
    }
    const unsigned char* vt =
        reinterpret_cast<const unsigned char*>(g_vtbl[side]);
    if (q >= vt && q < vt + 32 * 8)
        return 0xFAB2000000000000ull | (uint64_t)(q - vt);
    for (int i = 0; i < kNumGlobals; ++i) {
        const unsigned char* base = static_cast<
            const unsigned char*>(g_globals[i].storage[side]);
        if (base && q >= base && q < base + g_globals[i].size)
            return 0xFAB3000000000000ull | ((uint64_t)i << 32) |
                   (uint64_t)(q - base);
    }
    for (int i = 0; i < 3; ++i)
        if (q && (const void*)q == g_callbackFn[i][side])
            return 0xFAB4000000000000ull | (uint64_t)i;
    return w;
}
std::string fabDiff() {
    std::string r = " fabdiff[";
    int shown = 0, total = 0;
    for (int i = 0; i < kFabCount; ++i)
        for (size_t off = 0; off + 8 <= kFabSize; off += 8) {
            uint64_t a, b;
            std::memcpy(&a, g_fab[0][i] + off, 8);
            std::memcpy(&b, g_fab[1][i] + off, 8);
            a = normWord(0, a);
            b = normWord(1, b);
            if (a == b) continue;
            ++total;
            if (shown < 6) {
                if (shown) r += ";";
                char buf[96];
                std::snprintf(buf, sizeof buf,
                              "fab%d+0x%zx:%016llx/%016llx", i,
                              off, (unsigned long long)a,
                              (unsigned long long)b);
                r += buf;
                ++shown;
            }
        }
    if (total > shown) r += ";+" + num(total - shown);
    return r + "]";
}
template <typename SetupFn, typename CallFn>
void runScript(dt::Ctx& c, const char* what,
               std::initializer_list<const char*> want,
               std::initializer_list<const char*> absent,
               SetupFn&& setupFn, CallFn&& callFn) {
    std::vector<std::string> logs[2];
    int crashSigSide[2] = {0, 0};
    std::string crashLast[2];
    crashInstall();
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_crashSig = 0;
        crashStage(what);
        if (sigsetjmp(g_crashJmp, 1) == 0) {
            g_crashArmed = 1;
            g_out.clear();
            resetScript();
            setupFn(side);
            bool saved = g_inClaim;
            g_inClaim = true;
            callFn(side);
            g_inClaim = saved;
            // batch45: tetap armed melewati snapState
            // (crash snap = fail bernama, bukan detail {}).
            crashStage("snapState");
            out(snapState());
            g_crashArmed = 0;
        } else {
            g_crashArmed = 0;
            g_inClaim = false;
            g_inRecorder = false;
            crashSigSide[side] = (int)g_crashSig;
            crashLast[side] = g_crashLast;
        }
        logs[side] = g_out;
    }
    crashRestore();
    if (crashSigSide[0] || crashSigSide[1]) {
        std::string detail = std::string(what) + " crash";
        for (int side = 0; side < 2; ++side)
            if (crashSigSide[side])
                detail += " side" + num(side) + " sig" +
                          num(crashSigSide[side]) +
                          " last=" + crashLast[side];
        c.check(false, detail.c_str());
        return;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        // Baris state utuh terpotong firstFail: laporkan
        // field beda saja (batch44).
        if (i < logs[0].size() && i < logs[1].size() &&
            logs[0][i].rfind("state(", 0) == 0 &&
            logs[1][i].rfind("state(", 0) == 0) {
            c.check(false,
                    (std::string(what) + " log beda @" +
                     num((long long)i) +
                     stateFieldDiff(logs[0][i], logs[1][i]) +
                     fabDiff())
                        .c_str());
            return;
        }
        c.check(false,
                (std::string(what) + " log beda @" +
                 num((long long)i) + " orig=" +
                 (i < logs[0].size() ? logs[0][i] : "<habis>") +
                 " rev=" +
                 (i < logs[1].size() ? logs[1][i] : "<habis>"))
                    .c_str());
        return;
    }
    std::string joined;
    for (auto& line : logs[0]) joined += line + "\n";
    for (const char* w : want)
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) +
                            " model hilang: " + w)
                               .c_str());
            return;
        }
    for (const char* w : absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w)
                               .c_str());
            return;
        }
    if (joined.find("asing") != std::string::npos) {
        c.check(false,
                (std::string(what) + " ptr asing").c_str());
        return;
    }
    c.check(true, what);
}
// Panggil klaim dengan flag reentransi simpan/pulih.
template <typename Fn> auto invoke(Fn&& fn) -> decltype(fn()) {
    bool saved = g_inClaim;
    g_inClaim = true;
    auto r = fn();
    g_inClaim = saved;
    return r;
}
void invokeVoid(const std::function<void()>& fn) {
    bool saved = g_inClaim;
    g_inClaim = true;
    fn();
    g_inClaim = saved;
}
void logRetInt(const char* label, int64_t v) {
    g_inRecorder = true;
    out(std::string(label) + " ret=" + num(v));
    g_inRecorder = false;
}
void logRetPtr(const char* label, const void* p) {
    g_inRecorder = true;
    out(std::string(label) + " ret=" + ptrTag(p));
    g_inRecorder = false;
}
void logRetVec(const char* label, float x, float y, float z) {
    uint32_t b[3];
    std::memcpy(&b[0], &x, 4);
    std::memcpy(&b[1], &y, 4);
    std::memcpy(&b[2], &z, 4);
    g_inRecorder = true;
    out(std::string(label) + " ret=V(" + hex32(b[0]) + "," +
        hex32(b[1]) + "," + hex32(b[2]) + ")");
    g_inRecorder = false;
}

} // namespace batch_coremath

// ------------------------------------------------------------ case IPL
DT_TEST(batch_coremath, batch_coremath_ipl,
        "_ZN11CFileLoader8LoadZoneEPKc",
        "_ZN11CFileLoader10LoadGarageEPKc",
        "_ZN11CFileLoader10LoadPickupEPKc",
        "_ZN11CFileLoader13LoadStuntJumpEPKc",
        "_ZN11CFileLoader12LoadCullZoneEPKc",
        "_ZN11CFileLoader13LoadAudioZoneEPKc",
        "_ZN11CFileLoader19LoadOcclusionVolumeEPKcS1_",
        "_ZN11CFileLoader22LoadTimeCyclesModifierEPKc",
        "_ZN11CFileLoader13LoadTXDParentEPKc",
        "_ZN11CFileLoader13LoadEntryExitEPKc",
        "_ZN11CFileLoader16LoadCarGeneratorEPKci") {
    using namespace batch_coremath;
    Claim claims[] = {
        {"_ZN11CFileLoader8LoadZoneEPKc", 0x556794},
        {"_ZN11CFileLoader10LoadGarageEPKc", 0x556D64},
        {"_ZN11CFileLoader10LoadPickupEPKc", 0x556E14},
        {"_ZN11CFileLoader13LoadStuntJumpEPKc", 0x556F2C},
        {"_ZN11CFileLoader12LoadCullZoneEPKc", 0x556840},
        {"_ZN11CFileLoader13LoadAudioZoneEPKc", 0x556A84},
        {"_ZN11CFileLoader19LoadOcclusionVolumeEPKcS1_", 0x55696C},
        {"_ZN11CFileLoader22LoadTimeCyclesModifierEPKc", 0x557000},
        {"_ZN11CFileLoader13LoadTXDParentEPKc", 0x556280},
        {"_ZN11CFileLoader13LoadEntryExitEPKc", 0x556B80},
        {"_ZN11CFileLoader16LoadCarGeneratorEPKci", 0x556EA8},
    };
    PatchSet patches;
    if (!setupCase(c, claims, 11, patches, "bcm_ipl")) {
        restoreGlobals();
        return;
    }
    using LineFn = void (*)(const char*);
    auto line = [&](int i, int side, const char* s) {
        invokeVoid([&] {
            reinterpret_cast<LineFn>(claims[i].fn[side])(s);
        });
    };
    runScript(c, "bcm_ipl_zone", {"CreateZone[sink](\"ZONE1\",3"},
              {}, [](int) {}, [&](int side) {
                  line(0, side, "ZONE1 3 1 2 3 4 5 6 2 TEXT1");
                  line(0, side, "ZONE1 3 1 2");
                  line(0, side, "Z2 -1 -1.5 0 0 0 0 9.25 0 T2");
              });
    runScript(c, "bcm_ipl_garage", {"GaragesAddOne[sink]"},
              {}, [](int) {}, [&](int side) {
                  line(1, side, "1 2 3 4 5 6 7 8 9 300 GAR1");
                  line(1, side, "1 2 3 4");
              });
    runScript(
        c, "bcm_ipl_pickup", {"GenerateNewOne[sink](V("},
        {}, [&](int) {
            // Reentransi sekali di sink pertama.
            g_hookSink = kSinkGenerateNewOne;
            g_hookAt = 1;
            g_hook = [&] {
                line(2, g_side, "9 7 8 9");
            };
        },
        [&](int side) {
            line(2, side, "4 1 2 3");   // index 0, model 331
            line(2, side, "7 1 2 3");   // bit mask menolak
            line(2, side, "100 1 2 3"); // di luar tabel
            line(2, side, "4 1 2");     // sscanf != 4
            line(2, side, "55 4 5 6");  // index 51
        });
    runScript(c, "bcm_ipl_stunt", {"StuntJumpAddOne[sink](B24:"},
              {}, [](int) {}, [&](int side) {
                  line(3, side,
                       "1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 500");
                  line(3, side, "1 2 3");
              });
    runScript(c, "bcm_ipl_cull",
              {"AddMirrorZone[sink](B12:", "AddCullZone[sink](B12:"},
              {}, [](int) {}, [&](int side) {
                  line(4, side,
                       "1 2 3 4 5 6 7 8 9 300 10 11 12 13");
                  line(4, side, "1 2 3 4 5 6 7 8 9 300 7");
              });
    runScript(c, "bcm_ipl_audio",
              {"RegisterAudioBox[sink](\"AUD1\"",
               "RegisterAudioSphere[sink](\"AUD2\""},
              {}, [](int) {}, [&](int side) {
                  line(5, side, "AUD1 5 1 1 2 3 4 5 6");
                  line(5, side, "AUD2 6 0 1 2 3 4");
              });
    runScript(c, "bcm_ipl_occlusion", {"OcclusionAddOne[sink]"},
              {}, [](int) {}, [&](int side) {
                  invokeVoid([&] {
                      reinterpret_cast<void (*)(const char*,
                                                const char*)>(
                          claims[6].fn[side])(
                          "1 2 3 4 5 6 7 8 9 77", "data_int");
                  });
                  invokeVoid([&] {
                      reinterpret_cast<void (*)(const char*,
                                                const char*)>(
                          claims[6].fn[side])(
                          "1 2 3 4 5 6 7 8 9 78", "data_ext");
                  });
                  // batch45: pola *_int.ipl -> interior=1
                  // (disasm cek len-7..len-5).
                  invokeVoid([&] {
                      reinterpret_cast<void (*)(const char*,
                                                const char*)>(
                          claims[6].fn[side])(
                          "1 2 3 4 5 6 7 8 9 79",
                          "data_int.ipl");
                  });
              });
    runScript(c, "bcm_ipl_timecycle",
              {"CBoxSet[sink]", "TimeCycleAddOne[sink](B24:"},
              {}, [](int) {}, [&](int side) {
                  line(7, side, "1 2 3 4 5 6 7 8 9 10 11 12");
                  line(7, side, "1 2 3 4 5 6 7 8 9 10 11");
                  line(7, side, "1 2 3 4 5 6 7 8 9");
              });
    auto seedTxdPool = [] {
        at<void*>(fab(9), 0) = fab(10);
        gref<void*>(kTxdPool) = fab(9);
    };
    runScript(c, "bcm_ipl_txdparent",
              {"FindTxdSlot[sink](\"child\",ret=-1)",
               "AddTxdSlot[sink](\"child\",\"cutscene\",0,ret=11)"},
              {}, [&](int) {
                  seedTxdPool();
                  g_preset[kSinkFindTxdSlot] = {-1, 5};
                  g_preset[kSinkAddTxdSlot] = {11};
                  // Mutasi: objects pool ditukar di AddTxdSlot.
                  g_hookSink = kSinkAddTxdSlot;
                  g_hookAt = 1;
                  g_hook = [] { at<void*>(fab(9), 0) = fab(11); };
              },
              [&](int side) { line(8, side, "child parent"); });
    runScript(c, "bcm_ipl_txdparent_found",
              {"FindTxdSlot[sink](\"a\",ret=3)"},
              {"AddTxdSlot[sink]"}, [&](int) {
                  seedTxdPool();
                  g_preset[kSinkFindTxdSlot] = {3, 4};
              },
              [&](int side) { line(8, side, "a b"); });
    auto seedEntryPool = [] {
        at<void*>(fab(9), 0) = fab(10);
        at<void*>(fab(9), 8) = fab(11);
        at<int8_t>(fab(11), 0) = 0;
        at<int8_t>(fab(11), 2) = 0;
        gref<void*>(kEntryExitPool) = fab(9);
    };
    runScript(c, "bcm_ipl_entryexit",
              {"EntryExitAddOne[sink]", "\"ENTRY1\""},
              {}, [&](int) {
                  seedEntryPool();
                  g_preset[kSinkEntryExitAddOne] = {2};
                  // Mutasi: objects ditukar sesudah AddOne,
                  // sebelum entry dihitung.
                  g_hookSink = kSinkEntryExitAddOne;
                  g_hookAt = 1;
                  g_hook = [] { at<void*>(fab(9), 0) = fab(8); };
              },
              [&](int side) {
                  line(9, side,
                       "1 2 3 4 5 6 7 8 9 10 11 181 7 "
                       "\"ENTRY1\" 24 1 2 3");
              });
    runScript(c, "bcm_ipl_entryexit_noquote",
              {"EntryExitAddOne[sink]"}, {"\"PLAIN\""},
              [&](int) {
                  seedEntryPool();
                  g_preset[kSinkEntryExitAddOne] = {0};
              },
              [&](int side) {
                  line(9, side,
                       "1 2 3 4 5 6 7 8 9 10 11 0 7 PLAIN");
              });
    runScript(c, "bcm_ipl_cargen_line",
              {"CreateCarGenerator[sink]",
               "CarGeneratorSwitchOn[sink](G:"},
              {}, [&](int) {
                  g_preset[kSinkCreateCarGenerator] = {5, -1};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(const char*,
                                                      int32_t)>(
                      claims[10].fn[side]);
                  invokeVoid([&] {
                      fn("1 2 3 1.5707963 411 3 4 3 10 20 100 "
                         "200",
                         7);
                  });
                  invokeVoid([&] {
                      fn("1 2 3 0 411 3 4 0 10 20 100 200", 0);
                  });
                  invokeVoid([&] { fn("1 2 3", 0); });
              });
    restoreGlobals();
}

// ------------------------------------------------------------ case path
DT_TEST(batch_coremath, batch_coremath_path,
        "_ZN11CFileLoader15LoadPedPathNodeEPKcii",
        "_ZN11CFileLoader15LoadCarPathNodeEPKciib") {
    using namespace batch_coremath;
    Claim claims[] = {
        {"_ZN11CFileLoader15LoadPedPathNodeEPKcii", 0x555694},
        {"_ZN11CFileLoader15LoadCarPathNodeEPKciib", 0x5557F8},
    };
    PatchSet patches;
    if (!setupCase(c, claims, 2, patches, "bcm_path")) {
        restoreGlobals();
        return;
    }
    const char* nodeLine =
        "1 2 3 10.7 -20.2 30.9 1.5 4 5 6 2053 2.0 9";
    runScript(c, "bcm_path_ped",
              {"StoreNodePed[sink](G:ThePaths,7,3"},
              {"StoreDetachedPed[sink]"}, [](int) {},
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      const char*, int32_t, int32_t)>(
                      claims[0].fn[side]);
                  invokeVoid([&] { fn(nodeLine, 7, 3); });
              });
    runScript(c, "bcm_path_ped_detached",
              {"StoreDetachedPed[sink](G:ThePaths,3"},
              {"StoreNodePed[sink]"}, [](int) {},
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      const char*, int32_t, int32_t)>(
                      claims[0].fn[side]);
                  invokeVoid([&] { fn(nodeLine, -1, 3); });
              });
    runScript(
        c, "bcm_path_car",
        {"StoreNodeCar[sink](G:ThePaths,2,4",
         "StoreDetachedCar[sink](G:ThePaths,4"},
        {}, [&](int) {
            // Reentransi sekali di StoreNodeCar.
            g_hookSink = kSinkStoreNodeCar;
            g_hookAt = 1;
            g_hook = [&] {
                auto fn = reinterpret_cast<void (*)(
                    const char*, int32_t, int32_t, bool)>(
                    claims[1].fn[g_side]);
                invokeVoid([&] { fn(nodeLine, 2, 4, true); });
            };
        },
        [&](int side) {
            auto fn = reinterpret_cast<void (*)(const char*,
                                                int32_t, int32_t,
                                                bool)>(
                claims[1].fn[side]);
            invokeVoid([&] { fn(nodeLine, 2, 4, true); });
            invokeVoid([&] { fn(nodeLine, -1, 4, false); });
        });
    runScript(c, "bcm_path_mutate_line",
              {"StoreNodePed[sink](G:ThePaths,1,0,9"},
              {}, [&](int) {
                  std::strcpy(reinterpret_cast<char*>(fab(0)),
                              "1 2 3 10 20 30 1.5 4 5 6 0 1.0 0");
                  g_hookSink = kSinkStoreNodePed;
                  g_hookAt = 1;
                  g_hook = [] {
                      std::strcpy(
                          reinterpret_cast<char*>(fab(0)),
                          "9 8 7 40 50 60 2.5 1 1 1 0 1.0 1");
                  };
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      const char*, int32_t, int32_t)>(
                      claims[0].fn[side]);
                  const char* buf =
                      reinterpret_cast<const char*>(fab(0));
                  invokeVoid([&] { fn(buf, 1, 0); });
                  invokeVoid([&] { fn(buf, 1, 0); });
              });
    restoreGlobals();
}

// ------------------------------------------------------------ case modeldef
DT_TEST(batch_coremath, batch_coremath_modeldef,
        "_ZN11CFileLoader16LoadWeaponObjectEPKc",
        "_ZN11CFileLoader15LoadClumpObjectEPKc",
        "_ZN11CFileLoader23LoadAnimatedClumpObjectEPKc",
        "_ZN11CFileLoader17LoadVehicleObjectEPKc",
        "_ZN11CFileLoader13LoadPedObjectEPKc") {
    using namespace batch_coremath;
    Claim claims[] = {
        {"_ZN11CFileLoader16LoadWeaponObjectEPKc", 0x554B80},
        {"_ZN11CFileLoader15LoadClumpObjectEPKc", 0x554C54},
        {"_ZN11CFileLoader23LoadAnimatedClumpObjectEPKc", 0x554D14},
        {"_ZN11CFileLoader17LoadVehicleObjectEPKc", 0x554EA4},
        {"_ZN11CFileLoader13LoadPedObjectEPKc", 0x5553E4},
    };
    PatchSet patches;
    if (!setupCase(c, claims, 5, patches, "bcm_modeldef")) {
        restoreGlobals();
        return;
    }
    auto seedModel = [] {
        seedVptr(fab(0));
        at<int16_t>(fab(0), 0x24) = 9;    // m_txdIndex
        at<uint16_t>(fab(0), 0x2C) = 0x5A5A; // m_flags
        g_preset[kSinkAddClumpModel] = {0};
        g_preset[kSinkAddWeaponModel] = {0};
        g_preset[kSinkAddPedModel] = {0};
        g_preset[kSinkAddVehicleModel] = {0};
        g_preset[kSinkGetUppercaseKey] = {0x1234};
        g_presetStr[kSinkGetModelCDName] = {"gta3"};
    };
    auto lineRet = [&](int i, int side, const char* s,
                       const char* label) {
        int32_t r = invoke([&] {
            return reinterpret_cast<int32_t (*)(const char*)>(
                claims[i].fn[side])(s);
        });
        logRetInt(label, r);
    };
    runScript(c, "bcm_modeldef_weapon",
              {"AddWeaponModel[sink](331,ret=FAB0",
               "VIRT@104[sink](this=FAB0,arg=\"anim1\"",
               "SetColModel[sink](FAB0,G:"},
              {}, [&](int) { seedModel(); },
              [&](int side) {
                  lineRet(0, side, "331 weapon1 txd1 anim1 0 25.5",
                          "LoadWeaponObject");
              });
    runScript(
        c, "bcm_modeldef_clump",
        {"AddClumpModel[sink](123,ret=FAB0",
         "SetTexDictionary[sink](FAB0,\"txd2\",\"gta3\""},
        {}, [&](int) {
            seedModel();
            // Reentransi sekali di GetUppercaseKey.
            g_hookSink = kSinkGetUppercaseKey;
            g_hookAt = 1;
            g_hook = [&] {
                lineRet(1, g_side, "124 clump2 txd2",
                        "LoadClumpObject(inner)");
            };
        },
        [&](int side) {
            lineRet(1, side, "123 clump1 txd2", "LoadClumpObject");
            lineRet(1, side, "123", "LoadClumpObject(short)");
        });
    runScript(c, "bcm_modeldef_animated",
              {"AddClumpModel[sink](200,ret=FAB0",
               "VIRT@104[sink](this=FAB0,arg=\"animX\""},
              {}, [&](int) {
                  seedModel();
                  // Mutasi m_flags di AddClumpModel: math
                  // flag sesudahnya harus memakai nilai baru.
                  g_hookSink = kSinkAddClumpModel;
                  g_hookAt = 1;
                  g_hook = [] {
                      at<uint16_t>(fab(0), 0x2C) = 0xFFFF;
                  };
              },
              [&](int side) {
                  lineRet(2, side, "200 animobj txd3 animX 300 0",
                          "LoadAnimatedClumpObject");
                  lineRet(2, side,
                          "201 animobj2 txd3 null 300 2097292",
                          "LoadAnimatedClumpObject(flags)");
                  lineRet(2, side, "202 x", "LoadAnimated(short)");
              });
    auto seedTxdPool = [] {
        at<void*>(fab(9), 0) = fab(10);
        gref<void*>(kTxdPool) = fab(9);
    };
    runScript(c, "bcm_modeldef_vehicle_car",
              {"FindTxdSlot[sink](\"vehicle\",ret=-1)",
               "AddTxdSlot[sink](\"vehicle\",\"txd\",1,ret=21)",
               "AddVehicleModel[sink](411,ret=FAB0",
               "GetHandlingId[sink](G:mod_HandlingManager,"
               "\"HAND1\",ret=13)"},
              {}, [&](int) {
                  seedModel();
                  seedTxdPool();
                  g_preset[kSinkFindTxdSlot] = {-1};
                  g_preset[kSinkAddTxdSlot] = {21};
                  g_preset[kSinkGetHandlingId] = {13};
              },
              [&](int side) {
                  lineRet(3, side,
                          "411 car1 txd4 car HAND1 Game_Name "
                          "animgrp normal 10 0 1a2b 250 0.8 0.9 2",
                          "LoadVehicleObject(car)");
              });
    runScript(c, "bcm_modeldef_vehicle_types",
              {"AddVehicleModel[sink](446,ret=FAB0"},
              {"AddTxdSlot[sink]"}, [&](int) {
                  seedModel();
                  seedTxdPool();
                  g_preset[kSinkFindTxdSlot] = {8};
                  g_preset[kSinkGetHandlingId] = {3};
              },
              [&](int side) {
                  lineRet(3, side,
                          "446 boat1 txd4 boat HAND2 Boat_Name "
                          "animgrp poorfamily 5 1 ff 100 1.0 1.0 "
                          "-1",
                          "LoadVehicleObject(boat)");
                  lineRet(3, side,
                          "481 bike1 txd4 bike HAND3 Bike_Name "
                          "animgrp ignore 5 2 ff 100 0.7 0.7 -1",
                          "LoadVehicleObject(bike)");
                  lineRet(3, side,
                          "500 unk1 txd4 zzz HAND4 Unk_Name "
                          "animgrp nosuchclass 5 3 ff 100 1.0 "
                          "1.0 -1",
                          "LoadVehicleObject(unknown)");
              });
    runScript(c, "bcm_modeldef_ped",
              {"AddPedModel[sink](7,ret=FAB0",
               "FindPedType[sink](\"CIVMALE\",ret=4)",
               "GetAnimGroupName[sink](1,ret=\"run\")",
               "GetVoice[sink](\"VOICE1\",2,ret=10)"},
              {}, [&](int) {
                  seedModel();
                  gref<int32_t>(kAnimNum) = 3;
                  g_presetStr[kSinkGetAnimGroupName] = {
                      "walk", "run", "jump"};
                  g_preset[kSinkFindPedType] = {4};
                  g_preset[kSinkGetPedStatType] = {6};
                  g_preset[kSinkGetAudioPedType] = {2};
                  g_preset[kSinkGetVoice] = {10, 11};
              },
              [&](int side) {
                  lineRet(4, side,
                          "7 Balla txd5 CIVMALE STAT1 run "
                          "1a2b 3c animfile 1 2 AUDTYPE VOICE1 "
                          "VOICE2",
                          "LoadPedObject");
                  lineRet(4, side,
                          "8 xyz txd5 CIVFEMALE STAT2 nosuch "
                          "0 0 animfile -1 -1 AUDTYPE V1 V2",
                          "LoadPedObject(race0)");
              });
    restoreGlobals();
}

// ------------------------------------------------------------ case stream
DT_TEST(batch_coremath, batch_coremath_stream,
        "_ZN11CFileLoader8LoadLineEy",
        "_ZN11CFileLoader21LoadAtomicFile2ReturnEPKc",
        "_ZN11CFileLoader17LoadTexDictionaryEPKc",
        "_ZN11CFileLoader14LoadAtomicFileEPKc",
        "_ZN11CFileLoader13LoadClumpFileEPKc",
        "_ZN11CFileLoader18StartLoadClumpFileEP8RwStreamj",
        "_ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj",
        "_ZN11CFileLoader14LoadAtomicFileEP8RwStreamj",
        "_ZN11CFileLoader13LoadClumpFileEP8RwStreamj") {
    using namespace batch_coremath;
    Claim claims[] = {
        {"_ZN11CFileLoader8LoadLineEy", 0x4D007C},
        {"_ZN11CFileLoader21LoadAtomicFile2ReturnEPKc", 0x4D01C4},
        {"_ZN11CFileLoader17LoadTexDictionaryEPKc", 0x55223C},
        {"_ZN11CFileLoader14LoadAtomicFileEPKc", 0x5524A0},
        {"_ZN11CFileLoader13LoadClumpFileEPKc", 0x552518},
        {"_ZN11CFileLoader18StartLoadClumpFileEP8RwStreamj",
         0x4D071C},
        {"_ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj",
         0x4D07A4},
        {"_ZN11CFileLoader14LoadAtomicFileEP8RwStreamj", 0x4D046C},
        {"_ZN11CFileLoader13LoadClumpFileEP8RwStreamj", 0x4D054C},
    };
    PatchSet patches;
    if (!setupCase(c, claims, 9, patches, "bcm_stream")) {
        restoreGlobals();
        return;
    }
    auto seedModelAt = [&](int idx, uint16_t flags, void* rw) {
        seedVptr(fab(0));
        at<uint16_t>(fab(0), 0x2C) = flags;
        at<void*>(fab(0), 0x40) = rw;
        at<void*>(gstorage(kModelInfoPtrs), idx * 8) = fab(0);
    };
    runScript(c, "bcm_stream_loadline",
              {"ReadLine[sink](4660,G:", "CheckForPump[sink]",
               "LoadLine ret=G:"},
              {}, [&](int) {
                  g_preset[kSinkReadLine] = {1, 1, 0};
                  g_readLineText = "  abc,def\x01ghi";
              },
              [&](int side) {
                  auto fn = reinterpret_cast<char* (*)(uint64_t)>(
                      claims[0].fn[side]);
                  // Buffer ReadLine adalah ms_line global.
                  logRetPtr("LoadLine", invoke([&] {
                                return fn(4660);
                            }));
                  g_readLineText = "#komentar";
                  logRetPtr("LoadLine2", invoke([&] {
                                return fn(4660);
                            }));
                  logRetPtr("LoadLine3", invoke([&] {
                                return fn(4660);
                            }));
              });
    runScript(c, "bcm_stream_atomic2return",
              {"RwStreamOpen[sink](2,1,\"a.dff\",ret=FAB1",
               "RpClumpStreamRead[sink](FAB1,ret=FAB2"},
              {}, [&](int) {
                  g_preset[kSinkRwStreamOpen] = {1, 1, -1};
                  g_preset[kSinkRwStreamFindChunk] = {1, 0, 1};
                  g_preset[kSinkRpClumpStreamRead] = {2};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void* (*)(const char*)>(
                      claims[1].fn[side]);
                  logRetPtr("LoadAtomicFile2Return",
                            invoke([&] { return fn("a.dff"); }));
                  logRetPtr("LoadAtomicFile2Return(nochunk)",
                            invoke([&] { return fn("b.dff"); }));
                  logRetPtr("LoadAtomicFile2Return(nostream)",
                            invoke([&] { return fn("c.dff"); }));
              });
    runScript(
        c, "bcm_stream_texdict",
        {"TexDictGtaStreamRead[sink](FAB1,ret=FAB2",
         "TexDictCreate[sink]"},
        {}, [&](int) {
            g_preset[kSinkRwStreamOpen] = {1, 1, 1, -1};
            g_preset[kSinkRwStreamFindChunk] = {1, 0, 1};
            g_preset[kSinkTexDictGtaStreamRead] = {2, -1};
            g_preset[kSinkTexDictCreate] = {3};
            // Mutasi preset FindChunk di RwStreamOpen pertama:
            // panggilan kedua kehilangan chunk-nya.
            g_hookSink = kSinkRwStreamOpen;
            g_hookAt = 1;
            g_hook = [] {
                if (g_preset[kSinkRwStreamFindChunk].size() > 1)
                    g_preset[kSinkRwStreamFindChunk][1] = 0;
            };
        },
        [&](int side) {
            auto fn = reinterpret_cast<void* (*)(const char*)>(
                claims[2].fn[side]);
            logRetPtr("LoadTexDictionary",
                      invoke([&] { return fn("a.txd"); }));
            logRetPtr("LoadTexDictionary(nochunk)",
                      invoke([&] { return fn("b.txd"); }));
            logRetPtr("LoadTexDictionary(nodict)",
                      invoke([&] { return fn("c.txd"); }));
            logRetPtr("LoadTexDictionary(nostream)",
                      invoke([&] { return fn("d.txd"); }));
        });
    runScript(c, "bcm_stream_atomic_name",
              {"ForAllAtomics[sink](FAB2,CBFindRelated,FAB2"},
              {}, [&](int) {
                  g_preset[kSinkRwStreamOpen] = {1, 1, 1};
                  g_preset[kSinkRwStreamFindChunk] = {1, 1, 0};
                  g_preset[kSinkRpClumpStreamRead] = {2, -1};
                  g_preset[kSinkForAllAtomics] = {2};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(const char*)>(
                      claims[3].fn[side]);
                  invokeVoid([&] { fn("a.dff"); });
                  invokeVoid([&] { fn("b.dff"); });
                  invokeVoid([&] { fn("c.dff"); });
              });
    runScript(c, "bcm_stream_clump_name",
              {"GetFrameNodeName[sink](FAB3,ret=\"modelx\")",
               "VIRT@136[sink](this=FAB0,arg=FAB2",
               "RpClumpDestroy[sink](FAB2"},
              {}, [&](int) {
                  seedModelAt(7, 0, nullptr);
                  at<void*>(fab(2), 8) = fab(3); // clump->frame
                  g_preset[kSinkRwStreamOpen] = {1};
                  g_preset[kSinkRwStreamFindChunk] = {1, 1, 0};
                  g_preset[kSinkRpClumpStreamRead] = {2, 2};
                  g_presetStr[kSinkGetFrameNodeName] = {"modelx"};
                  g_preset[kSinkGetModelInfo] = {0, -1};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(const char*)>(
                      claims[4].fn[side]);
                  invokeVoid([&] { fn("a.dff"); });
              });
    runScript(c, "bcm_stream_start_finish",
              {"VIRT@40[sink](this=FAB0",
               "UseCommonTexDict[sink]",
               "GtaStreamRead1[sink](FAB1,ret=1)",
               "GtaStreamRead2[sink](FAB1,ret=FAB2",
               "VIRT@136[sink](this=FAB0,arg=FAB2"},
              {}, [&](int) {
                  seedModelAt(123, 0, nullptr);
                  g_virtPreset[5][0] = 6; // GetModelType
                  g_virtPreset[5][1] = 3;
                  g_virtPreset[5][2] = 3;
                  g_virtPreset[5][3] = 6;
                  g_preset[kSinkRwStreamFindChunk] = {1, 1, 0};
                  g_preset[kSinkGtaStreamRead1] = {1};
                  g_preset[kSinkGtaStreamRead2] = {2, -1};
              },
              [&](int side) {
                  auto start = reinterpret_cast<bool (*)(
                      void*, uint32_t)>(claims[5].fn[side]);
                  auto finish = reinterpret_cast<bool (*)(
                      void*, uint32_t)>(claims[6].fn[side]);
                  logRetInt("StartLoadClumpFile(veh)", invoke([&] {
                                return (int)start(fab(1), 123);
                            }));
                  logRetInt("StartLoadClumpFile(other)", invoke([&] {
                                return (int)start(fab(1), 123);
                            }));
                  logRetInt("StartLoadClumpFile(nochunk)",
                            invoke([&] {
                                return (int)start(fab(1), 123);
                            }));
                  logRetInt("FinishLoadClumpFile(veh)", invoke([&] {
                                return (int)finish(fab(1), 123);
                            }));
                  logRetInt("FinishLoadClumpFile(null)", invoke([&] {
                                return (int)finish(fab(1), 123);
                            }));
              });
    runScript(c, "bcm_stream_atomic_stream",
              {"VIRT@16[sink](this=FAB0",
               "ForAllAtomics[sink](FAB2,CBSetRelated,FAB2",
               "gpRelated=123"},
              {}, [&](int) {
                  seedModelAt(123, 0x8001, fab(3));
                  g_virtPreset[2][0] = 0; // AsAtomic -> FAB0
                  g_preset[kSinkRwStreamFindChunk] = {1};
                  g_preset[kSinkRpClumpStreamRead] = {2};
                  g_preset[kSinkForAllAtomics] = {2};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<bool (*)(void*,
                                                     uint32_t)>(
                      claims[7].fn[side]);
                  logRetInt("LoadAtomicFile(stream)", invoke([&] {
                                return (int)fn(fab(1), 123);
                            }));
              });
    runScript(c, "bcm_stream_atomic_stream_fail",
              {"StopCommonTexDict[sink]"}, {"ForAllAtomics[sink]"},
              [&](int) {
                  seedModelAt(123, 0x8001, nullptr);
                  g_virtPreset[2][0] = 0;
                  g_virtPreset[2][1] = 0;
                  g_preset[kSinkRwStreamFindChunk] = {1, 0};
                  g_preset[kSinkRpClumpStreamRead] = {-1};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<bool (*)(void*,
                                                     uint32_t)>(
                      claims[7].fn[side]);
                  logRetInt("LoadAtomicFile(clumpnull)", invoke([&] {
                                return (int)fn(fab(1), 123);
                            }));
                  logRetInt("LoadAtomicFile(nochunk)", invoke([&] {
                                return (int)fn(fab(1), 123);
                            }));
              });
    runScript(c, "bcm_stream_clump_stream_veh",
              {"CollisionSetModelInfo[sink](FAB0",
               "CollisionSetModelInfo[sink](NULL",
               "VIRT@136[sink](this=FAB0,arg=FAB2"},
              {}, [&](int) {
                  seedModelAt(508, 0, nullptr);
                  g_virtPreset[5][0] = 6;
                  g_preset[kSinkRwStreamFindChunk] = {1};
                  g_preset[kSinkRpClumpStreamRead] = {2};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<bool (*)(void*,
                                                     uint32_t)>(
                      claims[8].fn[side]);
                  logRetInt("LoadClumpFile(veh508)", invoke([&] {
                                return (int)fn(fab(1), 508);
                            }));
              });
    runScript(c, "bcm_stream_clump_stream_multi",
              {"RpClumpCreate[sink](ret=FAB2",
               "FrameAddChild[sink](FAB3,FAB6",
               "ForAllAtomics[sink](FAB4,CBCloneAttach,FAB2",
               "VIRT@136[sink](this=FAB0,arg=FAB2"},
              {}, [&](int) {
                  seedModelAt(123, 0x200, nullptr);
                  g_virtPreset[5][0] = 3;
                  at<void*>(fab(4), 8) = fab(5); // sub->frame
                  g_preset[kSinkRpClumpCreate] = {2};
                  g_preset[kSinkRwFrameCreate] = {3};
                  g_preset[kSinkRwStreamFindChunk] = {1, 1, 0};
                  g_preset[kSinkRpClumpStreamRead] = {4, 4};
                  g_preset[kSinkFrameCloneLink] = {6};
                  g_preset[kSinkFrameAddChild] = {3};
                  g_preset[kSinkForAllAtomics] = {4};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<bool (*)(void*,
                                                     uint32_t)>(
                      claims[8].fn[side]);
                  logRetInt("LoadClumpFile(multi)", invoke([&] {
                                return (int)fn(fab(1), 123);
                            }));
              });
    runScript(c, "bcm_stream_clump_stream_nochunk",
              {"LoadClumpFile(nochunk) ret=1"},
              {"RpClumpStreamRead[sink]"}, [&](int) {
                  seedModelAt(123, 0, nullptr);
                  g_virtPreset[5][0] = 3;
                  g_preset[kSinkRwStreamFindChunk] = {0};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<bool (*)(void*,
                                                     uint32_t)>(
                      claims[8].fn[side]);
                  logRetInt("LoadClumpFile(nochunk)", invoke([&] {
                                return (int)fn(fab(1), 123);
                            }));
              });
    restoreGlobals();
}

// ------------------------------------------------------------ case world
DT_TEST(batch_coremath, batch_coremath_world,
        "_ZN6CWorld12UseDetonatorEP7CEntity",
        "_ZN6CWorld27ExtinguishAllCarFiresInAreaE7CVectorf",
        "_ZN6CWorld17ClearPedsFromAreaEffffff",
        "_ZN6CWorld17ClearCarsFromAreaEffffff",
        "_ZN6CWorld13SetPedsOnFireEffffP7CEntity",
        "_ZN6CWorld14SetPedsChokingEffffP7CEntity",
        "_ZN6CWorld13SetCarsOnFireEffffP7CEntity") {
    using namespace batch_coremath;
    Claim claims[] = {
        {"_ZN6CWorld12UseDetonatorEP7CEntity", 0x510798},
        {"_ZN6CWorld27ExtinguishAllCarFiresInAreaE7CVectorf",
         0x511280},
        {"_ZN6CWorld17ClearPedsFromAreaEffffff", 0x511568},
        {"_ZN6CWorld17ClearCarsFromAreaEffffff", 0x511348},
        {"_ZN6CWorld13SetPedsOnFireEffffP7CEntity", 0x50F738},
        {"_ZN6CWorld14SetPedsChokingEffffP7CEntity", 0x50F8E0},
        {"_ZN6CWorld13SetCarsOnFireEffffP7CEntity", 0x50FA40},
    };
    PatchSet patches;
    if (!setupCase(c, claims, 7, patches, "bcm_world")) {
        restoreGlobals();
        return;
    }
    // Pool fabrikasi: struct FAB9 {items=FAB0, flags=FAB8,
    // size}; item stride ped 0x9C8 / vehicle 0xC68.
    auto seedPool = [](int globalId, int count,
                       std::initializer_list<int> freeIdx) {
        at<void*>(fab(9), 0) = fab(0);
        at<void*>(fab(9), 8) = fab(8);
        at<int32_t>(fab(9), 16) = count;
        for (int i = 0; i < count; ++i)
            at<int8_t>(fab(8), i) = 0;
        for (int i : freeIdx) at<int8_t>(fab(8), i) = -1;
        gref<void*>(globalId) = fab(9);
    };
    auto seedEntity = [](unsigned char* e, float x, float y,
                         float z, int type, int status) {
        seedVptr(e);
        at<float>(e, 0x08) = x;
        at<float>(e, 0x0C) = y;
        at<float>(e, 0x10) = z;
        at<void*>(e, 0x18) = nullptr; // m_pMat
        at<uint8_t>(e, 0x5A) =
            (uint8_t)((type & 7) | ((status & 31) << 3));
    };
    constexpr size_t kPedStride = 0x9C8;
    constexpr size_t kVehStride = 0xC68;
    runScript(
        c, "bcm_world_detonator",
        {"RegisterReference[sink](FAB7,&FAB0",
         "RemoveDetonatorProjectiles[sink]"},
        {}, [&](int) {
            seedPool(kVehiclePool, 4, {3});
            for (int i = 0; i < 4; ++i) {
                unsigned char* v = fab(0) + i * kVehStride;
                seedEntity(v, 0, 0, 0, 2, 0);
                at<void*>(v, 0x650) = fab(7);
                at<uint8_t>(v, 0x61A) = 3;
            }
            at<uint8_t>(fab(0) + 1 * kVehStride, 0x61A) = 2;
            at<void*>(fab(0) + 2 * kVehStride, 0x650) = fab(6);
            // Reentransi sekali di RegisterReference: pass
            // kedua flag sudah dibersihkan.
            g_hookSink = kSinkRegisterReference;
            g_hookAt = 1;
            g_hook = [&] {
                auto fn = reinterpret_cast<void (*)(void*)>(
                    claims[0].fn[g_side]);
                invokeVoid([&] { fn(fab(7)); });
            };
        },
        [&](int side) {
            auto fn = reinterpret_cast<void (*)(void*)>(
                claims[0].fn[side]);
            invokeVoid([&] { fn(fab(7)); });
            invokeVoid([&] { fn(nullptr); });
        });
    runScript(c, "bcm_world_extinguish",
              {"ExtinguishCarFire[sink](FAB0"},
              {}, [&](int) {
                  seedPool(kVehiclePool, 4, {2});
                  seedEntity(fab(0), 1, 0, 0, 2, 0);
                  seedEntity(fab(0) + kVehStride, 100, 0, 0, 2, 0);
                  seedEntity(fab(0) + 2 * kVehStride, 0, 0, 0, 2,
                             0);
                  seedEntity(fab(0) + 3 * kVehStride, 0, 3, 4, 2,
                             0);
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(float, float,
                                                      float, float)>(
                      claims[1].fn[side]);
                  // CVector by value HFA s0-s2 + radius s3:
                  // signature C++ sama di register.
                  invokeVoid([&] { fn(0, 0, 0, 10.0f); });
              });
    runScript(c, "bcm_world_clear_peds",
              {"IsPlayer[sink](FAB0", "RemovePed[sink](FAB0"},
              {}, [&](int) {
                  seedPool(kPedPool, 4, {});
                  seedEntity(fab(0), 0, 0, 0, 3, 0);
                  seedEntity(fab(0) + kPedStride, 0, 0, 0, 3, 0);
                  seedEntity(fab(0) + 2 * kPedStride, 100, 0, 0, 3,
                             0);
                  seedEntity(fab(0) + 3 * kPedStride, 0, 0, 0, 3,
                             0);
                  g_preset[kSinkIsPlayer] = {0, 1, 0, 0};
                  g_preset[kSinkPedCanBeDeleted] = {1, 0, 1};
                  // Mutasi posisi ped terakhir di IsPlayer
                  // pertama: keluar kotak sebelum gilirannya.
                  g_hookSink = kSinkIsPlayer;
                  g_hookAt = 1;
                  g_hook = [] {
                      at<float>(fab(0) + 3 * kPedStride, 0x08) =
                          500.0f;
                  };
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      float, float, float, float, float, float)>(
                      claims[2].fn[side]);
                  invokeVoid(
                      [&] { fn(-10, -10, -10, 10, 10, 10); });
              });
    runScript(c, "bcm_world_clear_cars",
              {"FindPlayerPed[sink](-1,ret=FAB7",
               "RemovePed[sink](FAB6",
               "RemovePassenger[sink](FAB0",
               "StoreCarGarage[sink](FAB0",
               "VIRT@32[sink](this=FAB0",
               "RemoveFromMovingList[sink](FAB0",
               "VIRT@8[sink](this=FAB0"},
              {}, [&](int) {
                  seedPool(kVehiclePool, 3, {});
                  // Item0: di kotak, driver+1 penumpang.
                  unsigned char* v0 = fab(0);
                  seedEntity(v0, 0, 0, 0, 2, 0);
                  at<void*>(v0, 0x5A0) = fab(6); // driver
                  at<void*>(v0, 0x5A8) = fab(5); // passenger0
                  at<uint8_t>(v0, 0x5EC) = 1;
                  at<uint8_t>(v0, 0x568) = 0;
                  // Item1: kendaraan pemain terproteksi.
                  unsigned char* v1 = fab(0) + kVehStride;
                  seedEntity(v1, 0, 0, 0, 2, 5);
                  at<uint8_t>(v1, 0x568) = 0;
                  at<int32_t>(v1, 0x734) = 5;
                  // Item2: di luar kotak.
                  unsigned char* v2 = fab(0) + 2 * kVehStride;
                  seedEntity(v2, 100, 0, 0, 2, 0);
                  at<uint8_t>(v2, 0x568) = 0;
                  seedEntity(fab(7), 0, 0, 0, 3, 0);
                  at<void*>(fab(7), 0x6F8) = v1;
                  g_preset[kSinkFindPlayerPed] = {7};
                  g_preset[kSinkVehicleCanBeDeleted] = {1};
                  g_preset[kSinkIsVehicleInteresting] = {1};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      float, float, float, float, float, float)>(
                      claims[3].fn[side]);
                  invokeVoid(
                      [&] { fn(-10, -10, -10, 10, 10, 10); });
              });
    runScript(c, "bcm_world_peds_on_fire",
              {"StartFireEnt[sink](G:gFireManager,FAB0",
               "IsPlayer[sink](FAB7"},
              {}, [&](int) {
                  seedPool(kPedPool, 5, {});
                  for (int i = 0; i < 5; ++i) {
                      unsigned char* e = fab(0) + i * kPedStride;
                      seedEntity(e, 1, 1, 1, 3, 0);
                      at<int32_t>(e, 0x54C) = 0;
                      at<uint8_t>(e, 0x585) = 0;
                      at<void*>(e, 0x900) = nullptr;
                      at<uint32_t>(e, 0x64) = 0;
                  }
                  at<int32_t>(fab(0) + kPedStride, 0x54C) = 55;
                  at<uint32_t>(fab(0) + 2 * kPedStride, 0x64) =
                      (1u << 22);
                  at<float>(fab(0) + 3 * kPedStride, 0x08) = 100;
                  at<uint8_t>(fab(0) + 4 * kPedStride, 0x585) = 1;
                  seedEntity(fab(7), 0, 0, 0, 3, 0);
                  g_preset[kSinkIsPlayer] = {0};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      float, float, float, float, void*)>(
                      claims[4].fn[side]);
                  invokeVoid([&] { fn(0, 0, 0, 10.0f, fab(7)); });
                  invokeVoid(
                      [&] { fn(0, 0, 0, 10.0f, nullptr); });
              });
    runScript(c, "bcm_world_peds_choking",
              {"GetLocalDirection[sink](FAB0,B8:",
               "GenerateDamageEvent[sink](FAB0,FAB7,17,1,3,2)"},
              {}, [&](int) {
                  seedPool(kPedPool, 3, {});
                  for (int i = 0; i < 3; ++i) {
                      unsigned char* e = fab(0) + i * kPedStride;
                      seedEntity(e, 3, 4, 0, 3, 0);
                      at<int32_t>(e, 0x54C) = 0;
                      at<uint8_t>(e, 0x585) = 0;
                      at<void*>(e, 0x900) = nullptr;
                      at<uint32_t>(e, 0x64) = 0;
                      at<uint8_t>(e, 0x548) = 0;
                  }
                  at<uint8_t>(fab(0) + kPedStride, 0x548) = 2;
                  at<float>(fab(0) + 2 * kPedStride, 0x10) = 100;
                  g_preset[kSinkGetLocalDirection] = {2};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      float, float, float, float, void*)>(
                      claims[5].fn[side]);
                  invokeVoid([&] { fn(0, 0, 0, 10.0f, fab(7)); });
              });
    runScript(c, "bcm_world_cars_on_fire",
              {"StartFireEnt[sink](G:gFireManager,FAB0"},
              {}, [&](int) {
                  seedPool(kVehiclePool, 4, {});
                  for (int i = 0; i < 4; ++i) {
                      unsigned char* v = fab(0) + i * kVehStride;
                      seedEntity(v, 1, 1, 1, 2, 0);
                      at<void*>(v, 0x5F8) = nullptr;
                      at<uint32_t>(v, 0x64) = 0;
                  }
                  seedEntity(fab(0) + kVehStride, 1, 1, 1, 2, 5);
                  at<void*>(fab(0) + 2 * kVehStride, 0x5F8) =
                      fab(6);
                  at<float>(fab(0) + 3 * kVehStride, 0x08) = 100;
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      float, float, float, float, void*)>(
                      claims[6].fn[side]);
                  invokeVoid([&] { fn(0, 0, 0, 10.0f, fab(7)); });
              });
    restoreGlobals();
}

// ------------------------------------------------------------ case misc
DT_TEST(batch_coremath, batch_coremath_misc,
        "_ZN11CFileLoader16LoadCarGeneratorEP17CFileCarGeneratori",
        "_ZN9CRenderer21AddEntityToRenderListEP7CEntityf",
        "_ZN7CEntity21FindTriggerPointCoorsEi",
        "_ZN7CEntity17GetRandom2dEffectEih",
        "_ZN9CPhysical36PlacePhysicalRelativeToOtherPhysicalEPS_S0_7CVector") {
    using namespace batch_coremath;
    Claim claims[] = {
        {"_ZN11CFileLoader16LoadCarGeneratorEP17CFileCarGeneratori",
         0x4D25F0},
        {"_ZN9CRenderer21AddEntityToRenderListEP7CEntityf",
         0x4F63DC},
        {"_ZN7CEntity21FindTriggerPointCoorsEi", 0x4CE134},
        {"_ZN7CEntity17GetRandom2dEffectEih", 0x4CEDF8},
        {"_ZN9CPhysical36PlacePhysicalRelativeToOtherPhysicalEPS_S0_"
         "7CVector",
         0x4E9D08},
    };
    PatchSet patches;
    if (!setupCase(c, claims, 5, patches, "bcm_misc")) {
        restoreGlobals();
        return;
    }
    runScript(c, "bcm_misc_cargen",
              {"CreateCarGenerator[sink]",
               "CarGeneratorSwitchOn[sink](G:"},
              {}, [&](int) {
                  float* f = reinterpret_cast<float*>(fab(0));
                  f[0] = 1; f[1] = 2; f[2] = 3; f[3] = 1.5707963f;
                  int32_t* iv = reinterpret_cast<int32_t*>(fab(0));
                  iv[4] = 411; iv[5] = 3; iv[6] = 4; iv[7] = 3;
                  iv[8] = 10; iv[9] = 20; iv[10] = 100;
                  iv[11] = 200;
                  g_preset[kSinkCreateCarGenerator] = {5, -1,
                                                      0x10005};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(void*,
                                                      int32_t)>(
                      claims[0].fn[side]);
                  invokeVoid([&] { fn(fab(0), 7); });
                  invokeVoid([&] { fn(fab(0), 0); });
                  invokeVoid([&] { fn(fab(0), 255); });
              });
    auto seedRenderEntity = [](uint64_t flags, uint8_t lod) {
        seedVptr(fab(0));
        at<int16_t>(fab(0), 0x32) = 42; // m_nModelIndex
        at<uint64_t>(fab(0), 0x28) = flags;
        at<uint8_t>(fab(0), 0x58) = lod; // numLodChildren
        seedVptr(fab(1));
        at<uint16_t>(fab(1), 0x2C) = 0xFFFF; // model m_flags
        at<void*>(gstorage(kModelInfoPtrs), 42 * 8) = fab(1);
    };
    runScript(
        c, "bcm_misc_render_list_sorted",
        {"InsertSortedList[sink](FAB0,f"},
        {}, [&](int) {
            seedRenderEntity(1ull << 15, 0);
            g_preset[kSinkInsertSortedList] = {1};
            // Reentransi sekali: entitas sama masuk lagi,
            // preset kedua 0 -> jatuh ke daftar visible.
            g_hookSink = kSinkInsertSortedList;
            g_hookAt = 1;
            g_hook = [&] {
                g_preset[kSinkInsertSortedList] = {1, 0};
                auto fn = reinterpret_cast<void (*)(void*,
                                                    float)>(
                    claims[1].fn[g_side]);
                invokeVoid([&] { fn(fab(0), 12.5f); });
            };
        },
        [&](int side) {
            auto fn = reinterpret_cast<void (*)(void*, float)>(
                claims[1].fn[side]);
            invokeVoid([&] { fn(fab(0), 12.5f); });
        });
    runScript(c, "bcm_misc_render_list_fallback",
              {"InsertSortedList[sink](FAB0,f", "visLod=2",
               "visEnt=6"},
              {}, [&](int) {
                  seedRenderEntity((1ull << 14) | (1ull << 15), 2);
                  g_preset[kSinkInsertSortedList] = {0};
                  // Mutasi visEntCount di sink: penulisan
                  // berikutnya mendarat di indeks 5.
                  g_hookSink = kSinkInsertSortedList;
                  g_hookAt = 1;
                  g_hook = [] {
                      gref<int32_t>(kVisEntCount) = 5;
                  };
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(void*,
                                                      float)>(
                      claims[1].fn[side]);
                  invokeVoid([&] { fn(fab(0), 3.0f); });
                  // Flag14+15 masih ada; lodChildren=2 tanpa
                  // flag12 -> daftar LOD sesudah sink gagal.
                  at<uint64_t>(fab(0), 0x28) = 0;
                  invokeVoid([&] { fn(fab(0), 4.0f); });
                  at<uint8_t>(fab(0), 0x58) = 0;
                  invokeVoid([&] { fn(fab(0), 5.0f); });
              });
    auto seedEffects = [] {
        seedVptr(fab(0));
        at<int16_t>(fab(0), 0x32) = 7;
        seedVptr(fab(1));
        at<uint8_t>(fab(1), 0x27) = 3; // m_num2dEffects
        at<void*>(gstorage(kModelInfoPtrs), 7 * 8) = fab(1);
        // Effect FAB2/3/4: pos +0, type +0xC, index +0x10.
        const float pos[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
        const uint8_t type[3] = {8, 3, 8};
        const int32_t idx[3] = {1, 2, 2};
        for (int i = 0; i < 3; ++i) {
            unsigned char* e = fab(2 + i);
            at<float>(e, 0) = pos[i][0];
            at<float>(e, 4) = pos[i][1];
            at<float>(e, 8) = pos[i][2];
            at<uint8_t>(e, 0xC) = type[i];
            at<int32_t>(e, 0x10) = idx[i];
        }
        g_preset[kSinkGet2dEffect] = {2, 3, 4};
    };
    runScript(c, "bcm_misc_trigger_point",
              {"Get2dEffect[sink](FAB1,0,ret=FAB2",
               "MatrixMulVec[sink](B64:",
               "FindTriggerPointCoors ret=V("},
              {}, [&](int) {
                  seedEffects();
                  at<void*>(fab(0), 0x18) = fab(5); // m_pMat
                  g_retVec[0] = 10; g_retVec[1] = 20;
                  g_retVec[2] = 30;
              },
              [&](int side) {
                  struct Vec { float x, y, z; };
                  auto fn = reinterpret_cast<Vec (*)(void*,
                                                     int32_t)>(
                      claims[2].fn[side]);
                  Vec r = invoke([&] { return fn(fab(0), 2); });
                  logRetVec("FindTriggerPointCoors", r.x, r.y, r.z);
                  g_preset[kSinkGet2dEffect] = {2, 3, 4};
                  r = invoke([&] { return fn(fab(0), 99); });
                  logRetVec("FindTriggerPointCoors(none)", r.x,
                            r.y, r.z);
              });
    runScript(c, "bcm_misc_trigger_allocate",
              {"AllocateMatrix[sink](FAB0",
               "SimpleUpdateMatrix[sink]"},
              {}, [&](int) {
                  seedEffects();
                  at<float>(fab(0), 0x08) = 11;
                  at<float>(fab(0), 0x0C) = 22;
                  at<float>(fab(0), 0x10) = 33;
                  at<void*>(fab(0), 0x18) = nullptr;
                  g_allocMatrixFab = 5;
                  g_retVec[0] = 1; g_retVec[1] = 2;
                  g_retVec[2] = 3;
              },
              [&](int side) {
                  struct Vec { float x, y, z; };
                  auto fn = reinterpret_cast<Vec (*)(void*,
                                                     int32_t)>(
                      claims[2].fn[side]);
                  Vec r = invoke([&] { return fn(fab(0), 1); });
                  logRetVec("FindTriggerPointCoors(alloc)", r.x,
                            r.y, r.z);
              });
    runScript(c, "bcm_misc_random_effect",
              {"GetPedAttractorManager[sink](ret=FAB6",
               "HasEmptySlot[sink](FAB6,FAB2,FAB0",
               "Rand[sink]"},
              {}, [&](int) {
                  seedEffects();
                  g_preset[kSinkGetPedAttractorManager] = {6};
                  g_preset[kSinkHasEmptySlot] = {1, 0};
                  g_preset[kSinkRand] = {0x8000, 0};
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void* (*)(void*,
                                                       int32_t,
                                                       uint8_t)>(
                      claims[3].fn[side]);
                  logRetPtr("GetRandom2dEffect",
                            invoke([&] {
                                return fn(fab(0), 8, 1);
                            }));
                  g_preset[kSinkGet2dEffect] = {2, 3, 4};
                  logRetPtr("GetRandom2dEffect(nocheck)",
                            invoke([&] {
                                return fn(fab(0), 3, 0);
                            }));
                  g_preset[kSinkGet2dEffect] = {2, 3, 4};
                  logRetPtr("GetRandom2dEffect(none)",
                            invoke([&] {
                                return fn(fab(0), 9, 0);
                            }));
              });
    auto seedPhysical = [] {
        seedVptr(fab(0));
        seedVptr(fab(1));
        at<void*>(fab(0), 0x18) = fab(5); // source m_pMat
        at<void*>(fab(1), 0x18) = fab(6); // placed m_pMat
        at<float>(fab(0), 0x68) = 1;      // m_vecMoveSpeed
        at<float>(fab(0), 0x6C) = 2;
        at<float>(fab(0), 0x70) = 3;
        at<void*>(fab(1), 0x20) = fab(7); // placed m_pRwObject
        at<void*>(fab(7), 8) = fab(8);    // rwObject->parent
        g_retVec[0] = 10; g_retVec[1] = 20; g_retVec[2] = 30;
    };
    runScript(c, "bcm_misc_place_physical",
              {"MatrixMulVec[sink](B64:", "WorldRemove[sink](FAB1",
               "MatrixAssign[sink](FAB6,FAB5",
               "MatrixUpdateRw[sink](FAB6,FAB8",
               "UpdateRwFrame[sink](FAB1", "WorldAdd[sink](FAB1"},
              {}, [&](int) { seedPhysical(); },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      void*, void*, float, float, float)>(
                      claims[4].fn[side]);
                  invokeVoid(
                      [&] { fn(fab(0), fab(1), 1, 0, 0); });
              });
    runScript(c, "bcm_misc_place_physical_simple",
              {"SimpleUpdateRw[sink]"}, {"MatrixUpdateRw[sink]"},
              [&](int) {
                  seedPhysical();
                  at<void*>(fab(1), 0x18) = nullptr;
                  at<void*>(fab(1), 0x20) = fab(7);
              },
              [&](int side) {
                  auto fn = reinterpret_cast<void (*)(
                      void*, void*, float, float, float)>(
                      claims[4].fn[side]);
                  invokeVoid(
                      [&] { fn(fab(0), fab(1), 0, 1, 0); });
                  at<void*>(fab(1), 0x20) = nullptr;
                  invokeVoid(
                      [&] { fn(fab(0), fab(1), 0, 0, 1); });
              });
    restoreGlobals();
}

// Diag batch36 (0 klaim): setupCase misc penuh (validasi
// global + patch 86 sink) + restoreGlobals + destruktor
// PatchSet, tanpa script/invoke. Lulus = crash lama di
// script/teardown sesudah setup; crash = setup sendiri.
DT_TEST(batch_coremath, batch_coremath_diag_setup) {
    using namespace batch_coremath;
    Claim claims[] = {
        {"_ZN11CFileLoader16LoadCarGeneratorEP17CFileCarGeneratori",
         0x4D25F0},
        {"_ZN9CRenderer21AddEntityToRenderListEP7CEntityf",
         0x4F63DC},
        {"_ZN7CEntity21FindTriggerPointCoorsEi", 0x4CE134},
        {"_ZN7CEntity17GetRandom2dEffectEih", 0x4CEDF8},
        {"_ZN9CPhysical36PlacePhysicalRelativeToOtherPhysicalEPS_"
         "S0_7CVector",
         0x4E9D08},
    };
    PatchSet patches;
    c.check(true, "bcm diag checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 5, patches, "bcm_diag")) {
        restoreGlobals();
        return;
    }
    c.check(true, "bcm diag checkpoint sesudah setupCase");
    g_side = 0;
    __android_log_print(ANDROID_LOG_INFO, "gtarevtest",
                        "bcm stage diag resetScript");
    resetScript();
    c.check(true, "bcm diag checkpoint sesudah resetScript");
    __android_log_print(ANDROID_LOG_INFO, "gtarevtest",
                        "bcm stage diag restoreGlobals");
    restoreGlobals();
    c.check(true, "bcm diag checkpoint sesudah restoreGlobals");
}
