// Differential A/B BATCH3 Core/Math: 60 simbol,
// 55.264 byte, 7 case, 21 skrip. HEAD 33c6557 saat
// ditulis; verified 12.636/18.265, cases 15.744,
// ADB offline (tidak dipakai gelombang ini).
//
// Audit TERAMATI: ledger subsystem `Core/Math` sisa
// belum-terklaim regex DT_TEST = 157 baris, semua
// `reversed` (status-overrides diterapkan). 60 simbol
// di bawah masing-masing tepat 1 baris ledger, belum
// terklaim regex sebelum file ini, dipanggil literal
// di body case-nya dan dibedakan oracle log+return+
// state + model-check hadir/absen. Sesudah file ini
// sisa slice 97 baris.
//  renderer 14/9.256, world 8/7.040, entity 9/8.360,
//  physical 6/15.632, firerope 7/4.480,
//  loaders 11/8.384, playercam 5/2.112 byte.
//
// Sudut sah batch2: direct-bl/PLT-rantai ke callee
// verified/terklaim/batch-ini jalan asli; sink PLT di
// seberang callee direkam GOT kedua DSO (267 sink
// closure; slot nama polos + rev_ + alias mangling
// rev yang dinyatakan di tabel sink dipatch dan
// dipulihkan; setup gagal eksplisit bila fn orig
// bukan base+alamat ledger, slot sink orig/rev
// hilang, patch gagal, atau slot GOT global menunjuk
// storage selain yang di-seed). Klaim hanya caller;
// divergensi callee menggagalkan case konservatif.
// Rantai batch-ini: SetupEntityVisibility->
// SetupMapEntityVisibility; ScanSectorList->
// SetupEntityVisibility; ScanBigBuildingList->
// SetupBigBuildingVisibility; ConstructRenderList/
// ConstructReflectionList->ScanWorld;
// RequestObjectsInDirection->RequestObjectsInFrustum;
// TriggerExplosion->TriggerExplosionSectorList;
// AttachToRwObject/CreateRwObject->CreateEffects;
// CEntity::PreRender->ModifyMatrixForTreeInWind;
// TryToStartFireAtCoors->StartFire(CVector) (beda TU
// rev: slot polos rev dapat mengikat badan orig,
// diungkap; StartFire sendiri diklaim literal di
// case sama); RegisterRope->CreateHookObjectForRope
// (beda TU rev, binding sama diungkap);
// LoadObjectInstance(line)->overload instance;
// SetupCommonData->LoadVehicleColours/Upgrades;
// LoadCdDirectory()->overload name/image;
// StreamParachuteWeapon->CalculateGroundHeight.
// Callee verified/terklaim yang tidak dipatch:
// RenderOneNonRoad, AddEntityToRenderList,
// ProcessLodRenderLists, ScanSectorList_RequestModels
// (callback literal), BuildWindSockMatrix,
// ModifyMatrixForCrane, ApplyForce, GetSpeed,
// ApplySpeed, ApplyFrictionForce,
// ApplyCollision(CEntity), ApplySoftCollision(CEntity),
// GetCdPosnAndSize, SetCdPosnAndSize, AddWheelUpgrade,
// AddUpgradeLink, LoadEnvironmentMaps, AddRemap.
// Callback literal ScanWorld: ScanSectorList dan
// ScanBigBuildingList (batch-ini) serta
// ScanSectorList_RequestModels (batch2); perekam
// memanggil callback yang diteruskan badan pada
// koordinat preset, kedua sisi asli.
// CEntity::ProcessLightsForEntity (belum terklaim,
// di luar slice) TIDAK diklaim dan jalurnya digerbang
// m_num2dEffects=0 pada skrip PreRender; sink-nya
// dikecualikan agar setup tidak memalsukan slot.
//
// Ditolak per simbol batch1/2 tetap ditolak tanpa
// alasan baru, TIDAK diklaim: AddTexDictionaries 28,
// CloseFile 28 (hanya sink), RenderFadingIn* 24/60,
// TheGame 48, RenderMenus 68, InitialiseGame 68,
// DoRWStuffEndOfFrame 72, UpdateRpHAnim 80,
// PreRenderForGlassWindow 84, SetModelIndex 52,
// CEntity::Add() 76 (hanya sink), Pump_SwapBuffers 88
// (hanya sink), PluginAttach 184, Render2dStuff 296,
// FrontendIdle 304, LoadEventIndices 288,
// IdleThread 4. Dua gdtor sisa 4 byte tidak diklaim:
// badannya tidak terbukti membedakan apa pun dan
// badan rev teralamat jelas tidak terbukti. Gate/
// skeleton dan isi seberang sink tidak diklaim.
// Sisa 97 baris termasuk rantai besar CCam/CCamera
// Process, CWorld::Process, CPhysical::ProcessCollision,
// CStreaming::Init2, WorkOutEnergyFromHunger
// (function-local statics sulit di-seed jujur),
// MakePlayerSafe, simbol ditolak di atas, dan gdtor.
//
// Pola oracle: fabrikasi 24 buffer 0x8000 pola
// deterministik + field skrip; vtable fabrikasi 64
// slot mencatat slot virtual+argumen; global closure
// 236 entri di-seed in-place (storage orig
// base+alamat dynsym, storage rev rev_<nama> atau
// revName statis bila ada, selain itu bersama orig),
// snapshot hash ternormalisasi pasangan terurut,
// restore utuh sesudah case. _ZTV*/WindTabel/
// BannerWindTabel/RopeIndices/formatTable keep
// (tidak di-nol-kan). Static CalculateGroundHeight
// dipetakan revName; lastPos rev terpecah tiga float
// sehingga hanya storage orig yang di-seed/snapshot
// untuk vektor itu, guard di-seed 1. Static ScanWorld
// oldCameraPosn/View write-only di rev dioptimasi
// hilang; seed/snapshot orig saja. Trampolin asm
// menangkap x0-x7, d0-d7, 8 qword stack, x8 sret;
// handler mencatat argumen bermakna per signature
// (ptr-tag/int64/float bit/string isi/CVector/
// CVector2D/matrix hash+translate/callback/out-param),
// return preset per urutan panggilan, hook mutasi/
// reentransi sekali per skrip dengan flag
// g_inClaim/g_inRecorder disimpan/dipulihkan.
// libc sscanf/strtok/strcmp/strncmp/strcasecmp/
// strncasecmp/strcpy/strncpy/strlen/strchr/memcpy/
// memset/atoi/atof/acosf/atan2f/sinf/sprintf dan
// __cxa_guard_* TIDAK dipatch (jalan nyata kedua
// sisi); __stack_chk_fail tidak dipatch dan tidak
// boleh terpicu. Semantik tulis perekam dinyatakan
// eksplisit (emulasi deterministik, bukan klaim
// sink): alloc bump fabrikasi 23; ctorzero meng-nol
// +vtable fabrikasi; LoadLine/ReadLine/ReadBytes
// baris preset; OS_FileRead count+entries preset;
// GetModelInfo/GetEntry menulis id+model fabrikasi;
// ProcessColModels/SphereBox/VerticalLine menulis
// CColPoint preset; GetWaterLevel/FindWindModifier
// menulis float preset; AllocateMatrix memasang
// matrix fabrikasi this+0x18; matrix/vector compute
// (CrossProduct/Multiply3x3/operator*/Normalise/
// Invert/TransformPoint/TransformVectors/
// RwV3dTransformPoints) dihitung perekam;
// GetBoundCentre/GetNearestCarDoor/GetNameAndDamage
// menulis preset; ScanWorld mencatat polygon+
// callback lalu memanggil callback literal;
// GetATanOfXY/LimitRadianAngle dihitung perekam;
// rand/OS_TimeMS preset; qsort no-op (comparator
// tidak dijalankan, diungkap). "asing" selalu gagal.
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so
// ab39a4ce (sha256 terverifikasi; alamat+ukuran sama
// ledger; hash terkunci 12527bfd BELUM TERBUKTI untuk
// rincian slot ini) + kompilasi NDK 15 TU rev
// Renderer/World/Entity/Physical/FireManager/
// CreepingFire/Rope/Ropes/FileLoader/Population/
// Streaming/VehicleModelInfo/ObjectData/PlayerInfo/
// Camera (60 simbol klaim terdefinisi; tanpa
// divergensi terbukti, tanpa fix source gelombang
// ini).
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
//
// Klaim file ini (60, `reversed`):
//  batch3_coremath_renderer (14, 9256 byte):
//   _ZN9CRenderer13RenderOneRoadEP7CEntity 0x4F501C 80
//   _ZN9CRenderer11RenderRoadsEv 0x4F4F38 228
//   _ZN9CRenderer24RenderEverythingBarRoadsEv 0x4F51AC 1332
//   _ZN9CRenderer9PreRenderEv 0x4F4CCC 620
//   _ZN9CRenderer24SetupMapEntityVisibilityEP7CEntityP14CBaseModelInfofb 0x4F78C8 836
//   _ZN9CRenderer21SetupEntityVisibilityEP7CEntityRf 0x4F6490 1208
//   _ZN9CRenderer26SetupBigBuildingVisibilityEP7CEntityRf 0x4F6948 628
//   _ZN9CRenderer14ScanSectorListEii 0x4F5E50 1016
//   _ZN9CRenderer19ScanBigBuildingListEii 0x4F6248 404
//   _ZN9CRenderer9ScanWorldEv 0x4F43BC 1080
//   _ZN9CRenderer19ConstructRenderListEv 0x4F4A48 644
//   _ZN9CRenderer23ConstructReflectionListEv 0x4F4220 368
//   _ZN9CRenderer23RequestObjectsInFrustumEP11RwMatrixTagi 0x4F7014 580
//   _ZN9CRenderer25RequestObjectsInDirectionERK7CVectorfi 0x4F6F2C 232
//  batch3_coremath_world (8, 7040 byte):
//   _ZN6CWorld33RemoveEntityInsteadOfProcessingItEP7CEntity 0x50C6BC 204
//   _ZN6CWorld15ClearForRestartEv 0x5073F0 296
//   _ZN6CWorld19RemoveStaticObjectsEv 0x510B18 396
//   _ZN6CWorld23ProcessAttachedEntitiesEv 0x50C788 508
//   _ZN6CWorld8ShutDownEv 0x506EE4 1212
//   _ZN6CWorld26ClearExcitingStuffFromAreaERK7CVectorfh 0x510E34 1100
//   _ZN6CWorld26TriggerExplosionSectorListER8CPtrListRK7CVectorffP7CEntityS6_bf 0x50B0F4 2920
//   _ZN6CWorld16TriggerExplosionERK7CVectorffP7CEntityS4_bf 0x50AF60 404
//  batch3_coremath_entity (9, 8360 byte):
//   _ZN7CEntity25ModifyMatrixForTreeInWindEv 0x4CC980 452
//   _ZN7CEntity14DestroyEffectsEv 0x4CB0D0 456
//   _ZN7CEntity24GetIsBoundingBoxOnScreenEv 0x4CD360 532
//   _ZN7CEntity3AddERK5CRect 0x4CD5C0 712
//   _ZN7CEntity6RemoveEv 0x4CD888 908
//   _ZN7CEntity13CreateEffectsEv 0x4CAAF0 1504
//   _ZN7CEntity16AttachToRwObjectEP8RwObjectb 0x4CB494 280
//   _ZN7CEntity14CreateRwObjectEv 0x4CB298 508
//   _ZN7CEntity9PreRenderEv 0x4CBDC0 3008
//  batch3_coremath_physical (6, 15632 byte):
//   _ZN9CPhysical22ProcessEntityCollisionEP7CEntityP9CColPoint 0x4E9A48 560
//   _ZN9CPhysical12RemoveAndAddEv 0x4E08D0 748
//   _ZN9CPhysical22ProcessShiftSectorListEii 0x4E4D90 1436
//   _ZN9CPhysical17ApplyCollisionAltEP7CEntityR9CColPointRfR7CVectorS6_ 0x4E7108 1524
//   _ZN9CPhysical14ApplyCollisionEPS_R9CColPointRfS3_ 0x4E583C 6348
//   _ZN9CPhysical18ApplySoftCollisionEPS_R9CColPointRfS3_ 0x4E7A5C 5016
//  batch3_coremath_firerope (7, 4480 byte):
//   _ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah 0x4D45B0 500
//   _ZN12CFireManager9StartFireEP7CEntityS1_fhja 0x4D48E0 848
//   _ZN12CFireManager24ExtinguishPointWithWaterE7CVectorff 0x4D4E80 1000
//   _ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf 0x4D4C6C 288
//   _ZN5CRope23CreateHookObjectForRopeEv 0x4F9BA8 244
//   _ZN5CRope12PickUpObjectEP7CEntity 0x4FA508 368
//   _ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali 0x4F96D8 1232
//  batch3_coremath_loaders (11, 8384 byte):
//   _ZN11CFileLoader22FindRelatedModelInfoCBEP8RpAtomicPv 0x5546C8 244
//   _ZN11CFileLoader18LoadObjectInstanceEPKc 0x4D206C 144
//   _ZN11CFileLoader18LoadObjectInstanceEP19CFileObjectInstancePKc 0x4D20FC 1268
//   _ZN11CPopulation13LoadPedGroupsEv 0x561674 680
//   _ZN10CStreaming11ReadIniFileEv 0x55EC48 708
//   _ZN17CVehicleModelInfo18LoadVehicleColoursEv 0x557D10 1512
//   _ZN17CVehicleModelInfo19LoadVehicleUpgradesEv 0x5582F8 772
//   _ZN17CVehicleModelInfo15SetupCommonDataEv 0x553C18 416
//   _ZN11CObjectData10InitialiseEPcb 0x5536AC 1388
//   _ZN10CStreaming15LoadCdDirectoryEv 0x55782C 208
//   _ZN10CStreaming15LoadCdDirectoryEPKci 0x5578FC 1044
//  batch3_coremath_playercam (5, 2112 byte):
//   _ZN11CPlayerInfo19EvaluateCarPositionEP7CEntityP4CPedfPfPP8CVehicle 0x4F01F4 296
//   _ZN11CPlayerInfo21StreamParachuteWeaponEb 0x4ED738 296
//   _ZN11CPlayerInfo17FindObjectToStealEP4CPed 0x4EF89C 580
//   _ZN7CCamera15LoadPathSplinesEy 0x54DC14 396
//   _ZN7CCamera21CalculateGroundHeightEj 0x4BA958 544

#define _GNU_SOURCE 1
#include "../framework.h"

#include <algorithm>
#include <cmath>
#include <csetjmp>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <array>
#include <functional>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <type_traits>
#include <unordered_map>
#include <unistd.h>
#include <utility>
#include <vector>

namespace b3cm {

// ------------------------------------------------------------ fabrikasi
constexpr int kFabCount = 24;
// batch65: arena alloc fab23 harus muat storage pool
// SetupCommonData 0xA8C0 (batch64 loaders fabdiff
// F22/F23 overflow arena 0x8000 ke fab tetangga).
constexpr size_t kFabSize = 0x10000;
alignas(16) unsigned char g_fab[kFabCount][kFabSize];
std::vector<std::string> g_out;
bool g_inClaim = false;
bool g_inRecorder = false;
// Guard perekam (fix cluster A crash-massal batch34): dipasang
// SEBELUM string log dibangun dan dilepas sesudah lokal string
// hancur, agar alokasi/dealokasi perekam sendiri passthrough ke
// allocator asli, bukan tercatat sebagai sink klaim / arena /
// nullptr. Dideklarasikan sebelum lokal lain di perekam.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
int g_side = 0;
std::vector<void*> g_curFns;

std::string num(long long v) { return std::to_string(v); }
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", u);
    return buf;
}
// batch44 crash-guard: crash badan klaim/setup (20 case
// batch43 signal 11 tanpa nama skrip) diubah jadi fail
// terbaca per skrip+sisi+log terakhir, skrip lain tetap
// jalan. Hanya armed di setupCase/runScript(s); handler
// lama dipulihkan sesudahnya. Bukan klaim verified:
// crash tetap fail, hanya terlokalisasi.
sigjmp_buf g_crashJmp;
sigjmp_buf g_crashJmpCompare; // batch47 armed=2
volatile sig_atomic_t g_crashArmed = 0;
volatile sig_atomic_t g_crashSig = 0;
char g_crashLast[192] = {};
void crashHandler(int sig) {
    if (g_crashArmed) {
        g_crashSig = sig;
        // batch47: armed=2 fase compare runScripts
        // (exit/abort di komparasi/teardown antar-skrip
        // dulu unarmed -> crash case tanpa nama, mis.
        // batch46 batch2_coremath_init sig6).
        siglongjmp(g_crashArmed == 2 ? g_crashJmpCompare
                                     : g_crashJmp,
                   sig);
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
    bool saved = g_inRecorder;
    g_inRecorder = true;
    g_out.push_back(s);
    g_inRecorder = saved;
}
unsigned char* fab(int i) { return g_fab[i]; }
template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(
        static_cast<unsigned char*>(base) + off);
}
void fillFab() {
    for (int i = 0; i < kFabCount; ++i)
        for (size_t j = 0; j < kFabSize; ++j)
            g_fab[i][j] =
                (unsigned char)((j * 17 + i * 41 + 9) & 0xFF);
}

// ------------------------------------------------------------ global
// AKAR crash crash-only grup ini (batch43, pola terbukti
// batch40 batch_coremath): Global dulu memuat
// std::vector saved[2] + NSDMI, jadi tabel g_globals
// dynamic-init di _GLOBAL__sub_I TU ini dan jatuh di
// .bss. build_apk.sh menjalankan neuter_init.py (semua
// .init_array libdtrev -> dt_noop), jadi inisialisasi
// tabel tidak pernah jalan: name=nullptr, origAddr/
// size=0 semua entri. setupCase iterasi global pertama
// langsung std::string("rev_") + nullptr =
// SIGSEGV deterministik (diag ikut crash) sebelum
// save/patch mana pun. Fix: Global wajib trivial/
// const-init (tabel masuk .data, tanpa ctor); buffer
// saved dipisah ke g_globalSaved (zero-init = vector
// kosong valid). static_assert menjaga vector/string
// tidak masuk lagi.
struct Global {
    const char* name;
    uintptr_t origAddr;
    size_t size;
    bool keep;
    const char* revName;
    void* storage[2];
    bool shared;
};
static_assert(std::is_trivially_copyable<Global>::value,
              "Global harus const-init: init_array libdtrev "
              "di-neuter, dynamic-init tidak pernah jalan");
Global g_globals[] = {
    {"ANDThread_Initted", 0x8B4F00, 1, false},
    {"AudioEngine", 0xBB65F8, 12112, false},
    {"BannerWindTabel", 0x885D18, 64, true},
    {"ConnectsToGiven", 0x990918, 384, false},
    {"DWCineyCamLastFwd", 0xBBBA78, 12, false},
    {"FadeDistMult", 0x88636C, 4, false},
    {"IsJapanese", 0xCCC5E8, 1, false},
    {"MI_ATM", 0x8862E0, 2, false},
    {"MI_BARRIER1", 0x886262, 2, false},
    {"MI_BASKETBALL", 0x886312, 2, false},
    {"MI_BEACHBALL", 0x886272, 2, false},
    {"MI_BRIEFCASE", 0x88621C, 2, false},
    {"MI_CARMINE", 0x886216, 2, false},
    {"MI_COLLECTABLE1", 0x886212, 2, false},
    {"MI_CRANE_HARNESS", 0x8862D6, 2, false},
    {"MI_CRANE_MAGNET", 0x8862D8, 2, false},
    {"MI_DOUBLESTREETLIGHTS", 0x8861D8, 2, false},
    {"MI_FENCE", 0x886246, 2, false},
    {"MI_FENCE2", 0x886248, 2, false},
    {"MI_FIRE_HYDRANT", 0x886210, 2, false},
    {"MI_FLARE", 0x886306, 2, false},
    {"MI_IMY_SHASH_WALL", 0x8862FC, 2, false},
    {"MI_MAGNOCRANE_HOOK", 0x8862C6, 2, false},
    {"MI_MINI_MAGNET", 0x8862F8, 2, false},
    {"MI_MONEY", 0x886214, 2, false},
    {"MI_NAUTICALMINE", 0x886218, 2, false},
    {"MI_PARKINGMETER", 0x8861EA, 2, false},
    {"MI_PARKINGMETER2", 0x8861EC, 2, false},
    {"MI_SINGLESTREETLIGHTS1", 0x8861D2, 2, false},
    {"MI_SINGLESTREETLIGHTS2", 0x8861D4, 2, false},
    {"MI_SINGLESTREETLIGHTS3", 0x8861D6, 2, false},
    {"MI_TRAFFICLIGHTS", 0x8861C0, 2, false},
    {"MI_TRAFFICLIGHTS_3", 0x8861CA, 2, false},
    {"MI_TRAFFICLIGHTS_4", 0x8861CC, 2, false},
    {"MI_TRAFFICLIGHTS_5", 0x8861CE, 2, false},
    {"MI_TRAFFICLIGHTS_GAY", 0x8861D0, 2, false},
    {"MI_TRAFFICLIGHTS_MIAMI", 0x8861C4, 2, false},
    {"MI_TRAFFICLIGHTS_TWOVERTICAL", 0x8861C8, 2, false},
    {"MI_TRAFFICLIGHTS_VEGAS", 0x8861C6, 2, false},
    {"MI_TRAFFICLIGHTS_VERTICAL", 0x8861C2, 2, false},
    {"MI_TRAINCROSSING", 0x8862B0, 2, false},
    {"MI_WINDSOCK", 0x8862E4, 2, false},
    {"MI_WRECKING_BALL", 0x8862E6, 2, false},
    {"NoRenderTarget", 0x891010, 1, false},
    {"PC_Scratch", 0xD2D638, 65536, false},
    {"PostLoadingTimer", 0xBB954C, 4, false},
    {"RQCaps", 0x896130, 16, false},
    {"RopeIndices", 0x886370, 128, true},
    {"SOFTCOL_CARLINE_SPEED_MULT", 0x886334, 4, false},
    {"SOFTCOL_DEPTH_MIN", 0x886324, 4, false},
    {"SOFTCOL_DEPTH_MULT", 0x886328, 4, false},
    {"SOFTCOL_SPEED_MULT", 0x88632C, 4, false},
    {"SOFTCOL_SPEED_MULT2", 0x886330, 4, false},
    {"SaveGameStateType", 0x88F850, 4, false},
    {"Scene", 0xC9B370, 16, false},
    {"TheCamera", 0xBBA8D0, 3504, false},
    {"WindTabel", 0x885CD8, 64, true},
    {"_ZGVZN7CCamera21CalculateGroundHeightEjE19fLastPosnCalcuation", 0xBBB948, 8, false, "_ZGVZN7CCamera21CalculateGroundHeightEjE7lastPos"},
    // batch65: oldCameraPosn/View write-only (header file:
    // rev dioptimasi hilang); snapshot pair/shared
    // selalu beda (orig menulis, rev tidak) tanpa
    // perilaku teramati. keep = tak di-seed/snapshot.
    {"_ZGVZN9CRenderer9ScanWorldEvE13oldCameraPosn", 0xBD3E20, 8, true},
    {"_ZGVZN9CRenderer9ScanWorldEvE13oldCameraView", 0xBD3E38, 8, true},
    {"_ZL12gpEntityList", 0xBD3E48, 8, false},
    {"_ZL15gStreamingFlags", 0xBD3E40, 4, false},
    {"_ZN10CMemoryMgr13m_pBlockArrayE", 0xD28540, 8, false},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 160000, false},
    {"_ZN10CStreaming12ms_imageSizeE", 0x9729AC, 4, false},
    {"_ZN10CStreaming14ms_loadedGangsE", 0x972A80, 2, false},
    {"_ZN10CStreaming15ms_imageOffsetsE", 0x972974, 24, false},
    {"_ZN10CStreaming16ms_aInfoForModelE", 0x8F2184, 526320, false},
    {"_ZN10CStreaming16ms_lastImageReadE", 0x9729B0, 4, false},
    {"_ZN10CStreaming18ms_memoryAvailableE", 0x85EBD8, 4, false},
    {"_ZN10CStreaming19ms_disableStreamingE", 0x8F2180, 1, false},
    {"_ZN10CStreaming19ms_pExtraObjectsDirE", 0x972D70, 8, false},
    {"_ZN10CStreaming21ms_numModelsRequestedE", 0x9729D8, 4, false},
    {"_ZN10CStreaming22ms_streamingBufferSizeE", 0x972BD0, 4, false},
    {"_ZN10CStreaming24desiredNumVehiclesLoadedE", 0x85EBDC, 4, false},
    {"_ZN10CStreaming8ms_filesE", 0x972BEC, 384, false},
    {"_ZN10CTimeCycle14m_nAmbientBlueE", 0xBD7814, 184, false},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 220, false},
    {"_ZN11CObjectData14ms_aObjectInfoE", 0xC32F18, 14080, false},
    {"_ZN11CPopulation11m_PedGroupsE", 0xC90AE8, 2394, false},
    {"_ZN11CPopulation16m_LoadedGangCarsE", 0xC91B14, 506, false},
    {"_ZN11CPopulation17m_nNumPedsInGroupE", 0xC91A5E, 114, false},
    {"_ZN11CTheScripts14pActiveScriptsE", 0x9A2028, 8, false},
    {"_ZN11CTheScripts15StreamedScriptsE", 0x9F6DC0, 3288, false},
    {"_ZN11CTheScripts16ScriptsForBrainsE", 0x9F613C, 1400, false},
    {"_ZN11CTheScripts21bUseMessageFormattingE", 0x9FCA3F, 1, false},
    {"_ZN12CCutsceneMgr21ms_cutsceneLoadStatusE", 0xBA8920, 4, false},
    {"_ZN12CPostEffects12m_bRadiosityE", 0xCEA6EC, 1, false},
    {"_ZN12CPostEffects14m_bNightVisionE", 0xCEA6A4, 1, false},
    {"_ZN12CPostEffects17m_bInfraredVisionE", 0xCEA6B4, 1, false},
    {"_ZN12CPostEffects18m_colourTopVOffsetE", 0x88EC30, 4, false},
    {"_ZN12CPostEffects18pRasterFrontBufferE", 0xCEA718, 8, false},
    {"_ZN12CPostEffects19m_colourLeftUOffsetE", 0x88EC28, 4, false},
    {"_ZN12CPostEffects20m_colourRightUOffsetE", 0x88EC2C, 4, false},
    {"_ZN12CPostEffects21m_colourBottomVOffsetE", 0x88EC34, 4, false},
    {"_ZN12CPostEffects26SCREEN_EXTRA_MULT_BASE_CAPE", 0x88EC44, 4, false},
    {"_ZN12CPostEffects27SCREEN_EXTRA_MULT_BASE_MULTE", 0x88EC48, 4, false},
    {"_ZN12CPostEffects29SCREEN_EXTRA_MULT_CHANGE_RATEE", 0x88EC40, 4, false},
    {"_ZN12CPostEffects36m_fHeatHazeFXInsideBuildingFadeSpeedE", 0x88EBC0, 4, false},
    {"_ZN13CCarEnterExit23ms_vecPedDeskAnimOffsetE", 0xC9EC54, 12, false},
    {"_ZN13CCreepingFire13m_aFireStatusE", 0xBC2000, 1024, false},
    {"_ZN14CBouncingPanel25BOUNCE_SPRING_RETURN_MULTE", 0x88CFAC, 4, false},
    {"_ZN14CConversations12m_aTempNodesE", 0x980E68, 528, false},
    {"_ZN14CLoadingScreen9m_bActiveE", 0xC20ED8, 1, false},
    {"_ZN14MobileSettings8settingsE", 0x8BEB38, 1480, false},
    {"_ZN17CEntryExitManager17mp_poolEntryExitsE", 0x981F80, 8, false},
    {"_ZN17CEntryExitManager17ms_entryExitStackE", 0x982098, 32, false},
    {"_ZN17CEntryExitManager21ms_numVisibleEntitiesE", 0x982088, 4, false},
    {"_ZN17CStuntJumpManager11m_iNumJumpsE", 0xA058C4, 4, false},
    {"_ZN17CStuntJumpManager9m_bActiveE", 0xA058B8, 1, false},
    {"_ZN17CVehicleModelInfo17CVehicleStructure11m_pInfoPoolE", 0xB8D810, 8, false},
    {"_ZN17CVehicleModelInfo17ms_linkedUpgradesE", 0xB8DAB8, 124, false},
    {"_ZN17CVehicleModelInfo17ms_pLightsTextureE", 0xB8DA18, 8, false},
    {"_ZN17CVehicleModelInfo19ms_numWheelUpgradesE", 0xB8DA28, 8, false},
    {"_ZN17CVehicleModelInfo19ms_pLightsOnTextureE", 0xB8DA20, 8, false},
    {"_ZN17CVehicleModelInfo21ms_vehicleColourTableE", 0xB8D818, 512, false},
    {"_ZN18CScripted2dEffects14ms_effectPairsE", 0xCC24C8, 9472, false},
    {"_ZN18CVisibilityPlugins10ms_pCameraE", 0xD28618, 8, false},
    {"_ZN18CVisibilityPlugins17m_alphaEntityListE", 0xD28778, 168, false},
    {"_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE", 0xD28820, 168, false},
    {"_ZN19CGenericGameStorage10ms_bFailedE", 0xC9AE20, 1, false},
    {"_ZN20CAERadioTrackManager19m_nStatsPassedRiot1E", 0xBABA10, 1, false},
    {"_ZN22CDamageAtomicModelInfo23m_bCreateDamagedVersionE", 0xA06660, 1, false},
    {"_ZN22TextureDatabaseRuntime14detailTexturesE", 0x89AA70, 16, false},
    {"_ZN23CAEPedSpeechAudioEntity14s_ConversationE", 0xBAB96A, 16, false},
    {"_ZN23CCustomBuildingPipeline11ObjPipelineE", 0x8EABF0, 8, false},
    {"_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE", 0xC9F594, 132, false},
    {"_ZN4CHud12m_LastWantedE", 0xC20DD8, 4, false},
    {"_ZN4CHud18m_VehicleFadeTimerE", 0xC20DA4, 4, false},
    {"_ZN4CHud18m_pLastVehicleNameE", 0xC20D98, 8, false},
    {"_ZN4CHud7SpritesE", 0xC1FA18, 48, false},
    {"_ZN5CBoat17MIN_WAKE_INTERVALE", 0x88CF74, 4, false},
    {"_ZN5CFont7NewLineE", 0xCCC320, 1, false},
    {"_ZN5CGame8currAreaE", 0xBC2418, 4, false},
    {"_ZN6CCheat15m_aCheatsActiveE", 0x9768E0, 111, false},
    {"_ZN6CClock17ms_nGameClockDaysE", 0xBBBC19, 1, false},
    {"_ZN6CClock18ms_nGameClockHoursE", 0xBBBC1A, 1, false},
    {"_ZN6CClock26ms_Stored_nGameClockMonthsE", 0xBBBC1F, 1, false},
    {"_ZN6CPools11ms_pPedPoolE", 0xBC3BB8, 8, false},
    {"_ZN6CPools14ms_pObjectPoolE", 0xBC3BD0, 8, false},
    {"_ZN6CPools15ms_pVehiclePoolE", 0xBC3BC0, 8, false},
    {"_ZN6CPools20ms_pPedAttractorPoolE", 0xBC3C20, 8, false},
    {"_ZN6CRopes6aRopesE", 0xBD3E50, 6656, false},
    {"_ZN6CTimer11m_CodePauseE", 0xBDC595, 1, false},
    {"_ZN6CTimer11m_UserPauseE", 0xBDC594, 1, false},
    {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4, false},
    {"_ZN6CTimer14m_FrameCounterE", 0xBDC590, 4, false},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4, false},
    {"_ZN6CWorld11ms_aSectorsE", 0xBDCB20, 230400, false},
    {"_ZN6CWorld13PlayerInFocusE", 0xBDCAE8, 1, false},
    {"_ZN6CWorld15SnookerTableMaxE", 0xBDCB08, 12, false},
    {"_ZN6CWorld15SnookerTableMinE", 0xBDCB14, 12, false},
    {"_ZN6CWorld15ms_aLodPtrListsE", 0xC16720, 7200, false},
    {"_ZN6CWorld17ms_aRepeatSectorsE", 0xC14F20, 6144, false},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xC18350, 2, false},
    {"_ZN6CWorld22bNoMoreCollisionTorqueE", 0xBDCAEA, 1, false},
    {"_ZN6CWorld23ms_listMovingEntityPtrsE", 0xC18340, 8, false},
    {"_ZN6CWorld29ms_listObjectsWithControlCodeE", 0xC18348, 8, false},
    {"_ZN6CWorld7PlayersE", 0xBDC738, 944, false},
    {"_ZN7CObject18fDistToNearestTreeE", 0x889E50, 4, false},
    {"_ZN7CSprite21m_fRecipNearClipPlaneE", 0xD20708, 4, false},
    {"_ZN8CCoronas28bChangeBrightnessImmediatelyE", 0xCC6A74, 4, false},
    {"_ZN8CMirrors12TypeOfMirrorE", 0xCFE670, 4, false},
    {"_ZN8CRestart21HospitalRestartPointsE", 0x99A3FC, 120, false},
    {"_ZN8CVehicle22m_bEnableMouseSteeringE", 0xCB3092, 1, false},
    {"_ZN8CWeather4WindE", 0xD21728, 4, false},
    {"_ZN8CWeather7WindDirE", 0xD2172C, 12, false},
    {"_ZN9CColAccel11m_colBoundsE", 0xC45B58, 8, false},
    {"_ZN9CPopCycle14m_nPercDealersE", 0xC8E0B8, 480, false},
    {"_ZN9CRenderer12ms_bInTheSkyE", 0xBD3DF1, 1, false},
    {"_ZN9CRenderer14ScanSectorListEii", 0x4F5E50, 1016, true},
    {"_ZN9CRenderer15ms_lodDistScaleE", 0x886364, 4, false},
    {"_ZN9CRenderer16ms_fFarClipPlaneE", 0xBCF8E0, 4, false},
    {"_ZN9CRenderer17m_loadingPriorityE", 0xBD3DF0, 1, false},
    {"_ZN9CRenderer17ms_bRenderTunnelsE", 0xBD3E11, 1, false},
    {"_ZN9CRenderer17ms_fCameraHeadingE", 0xBCF8DC, 4, false},
    {"_ZN9CRenderer17ms_pLodRenderListE", 0xBD3E00, 8, false},
    {"_ZN9CRenderer18ms_aVisibleLodPtrsE", 0xBD1840, 8000, false},
    {"_ZN9CRenderer18ms_lowLodDistScaleE", 0x886368, 4, false},
    {"_ZN9CRenderer19ScanBigBuildingListEii", 0x4F6248, 404, true},
    {"_ZN9CRenderer19ms_nNoOfVisibleLodsE", 0xBCF8E8, 4, false},
    {"_ZN9CRenderer20ms_vecCameraPositionE", 0xBCF8D0, 12, false},
    {"_ZN9CRenderer21m_pFirstPersonVehicleE", 0xBD3DF8, 8, false},
    {"_ZN9CRenderer21ms_aVisibleEntityPtrsE", 0xBCF900, 8000, false},
    {"_ZN9CRenderer21ms_pLodDontRenderListE", 0xBD3E08, 8, false},
    {"_ZN9CRenderer23ms_aInVisibleEntityPtrsE", 0xBD3940, 1200, false},
    {"_ZN9CRenderer23ms_aVisibleSuperLodPtrsE", 0xBD3780, 400, false},
    {"_ZN9CRenderer23ms_nNoOfVisibleEntitiesE", 0xBCF8E4, 4, false},
    {"_ZN9CRenderer24ms_bRenderOutsideTunnelsE", 0xBD3E10, 1, false},
    {"_ZN9CRenderer24ms_nNoOfVisibleSuperLodsE", 0xBCF8F0, 4, false},
    {"_ZN9CRenderer25ms_nNoOfInVisibleEntitiesE", 0xBCF8EC, 4, false},
    {"_ZN9CRenderer28ScanSectorList_RequestModelsEii", 0x4F6BE0, 444, true},  // dynsym orig 444 < rev 976
    {"_ZTV15CEventAttractor", 0x82DA30, 160, true},
    {"_ZTV17CAnimatedBuilding", 0x824F68, 200, true},
    {"_ZTV21CHIDJoystickAndroidTV", 0x825268, 192, true},
    {"_ZTV22CEventLowAngerAtPlayer", 0x832C60, 160, true},
    {"_ZTV22KeyboardControlsScreen", 0x825E18, 184, true},
    {"_ZTV23CAEPedSpeechAudioEntity", 0x82F640, 80, true},
    {"_ZTV23CEventBuildingCollision", 0x82CF38, 152, true},
    {"_ZTV28CEventPedCollisionWithPlayer", 0x833020, 152, true},
    {"_ZTV28CTaskComplexUseScriptedBrain", 0x835A00, 120, true},
    {"_ZTV37CTaskSimpleCarWaitForDoorNotToBeInUse", 0x837030, 104, true},
    {"_ZTV5CBike", 0x83BE30, 560, true},
    {"_ZTV8CTrailer", 0x83CDF8, 592, true},
    // batch58: revName wajib prefix rev_ (RevSymNamed
    // menolak selain itu -> shared, seed/snapshot rev
    // tidak pernah menyentuh statics rev; batch57
    // playercam statefields Top/Base hash beda ret sama).
    // lastPos rev terpecah tiga float .0/.1/.2 (nm
    // libgtarev.a): petakan per komponen ke
    // fLastPosnCalcuation+0/+4/+8 agar seed nol +
    // snapshot ikut kedua sisi (sebelumnya nilai rev
    // bocor antar skrip).
    {"_ZZN7CCamera21CalculateGroundHeightEjE13fGroundHeight", 0xBBB930, 4, false, "rev__ZZN7CCamera21CalculateGroundHeightEjE12groundHeight"},
    {"_ZZN7CCamera21CalculateGroundHeightEjE16fGroundHeightTop", 0xBBB938, 4, false, "rev__ZZN7CCamera21CalculateGroundHeightEjE15groundHeightTop"},
    {"_ZZN7CCamera21CalculateGroundHeightEjE17fGroundHeightBase", 0xBBB934, 4, false, "rev__ZZN7CCamera21CalculateGroundHeightEjE16groundHeightBase"},
    {"_ZZN7CCamera21CalculateGroundHeightEjE19fLastPosnCalcuation", 0xBBB93C, 4, false, "rev__ZZN7CCamera21CalculateGroundHeightEjE7lastPos.0"},
    {"_ZZN7CCamera21CalculateGroundHeightEjE19fLastPosnCalcuation+4", 0xBBB940, 4, false, "rev__ZZN7CCamera21CalculateGroundHeightEjE7lastPos.1"},
    {"_ZZN7CCamera21CalculateGroundHeightEjE19fLastPosnCalcuation+8", 0xBBB944, 4, false, "rev__ZZN7CCamera21CalculateGroundHeightEjE7lastPos.2"},
    {"_ZZN9CRenderer9ScanWorldEvE13oldCameraPosn", 0xBD3E14, 12, true},
    {"_ZZN9CRenderer9ScanWorldEvE13oldCameraView", 0xBD3E28, 12, true},
    {"bDontBuildPaths", 0x98B668, 1, false},
    {"bLoadingScene", 0x972DE0, 1, false},
    {"curNumShaders", 0x892C9C, 4, false},
    {"formatTable", 0x85235C, 304, true},
    {"gBuildings", 0xBC0FBC, 4, false},
    {"gFireManager", 0xBC12D8, 3368, false},
    {"gModelInfoAccelerator", 0xB8D7E8, 32, false},
    {"gRadioDJBanterBC", 0x8823B0, 96, false},
    {"gRadioMusicIntros", 0x882DD0, 2976, false},
    {"gString", 0xBC0CE8, 352, false},
    {"gString2", 0xBC0E48, 352, false},
    {"g_fx", 0xA062A8, 168, false},
    {"g_fxMan", 0xA06380, 280, false},
    {"g_surfaceInfos", 0xBD6B6C, 2652, false},
    {"gbFirstPersonRunThisFrame", 0xBBA4F0, 1, false},
    {"gpColCache2", 0x975FF8, 8, false},
    {"gpCoronaTexture", 0xCC6A18, 80, false},
    {"gpCrackedGlassTex", 0xCEB210, 8, false},
    {"gpShadowExplosionTex", 0xCEB1E8, 8, false},
    {"gpShadowPedTex", 0xCEB1C8, 8, false},
    {"mapScroll", 0x8BEAF8, 4, false},
    {"missionList", 0x97C9A8, 16384, false},
    {"numBBfailed", 0xBC0FC0, 4, false},
    {"s_ConvertToBitmap", 0x8BD6D0, 8, false},
    {"s_warGameService_ctor", 0x8BDD08, 8, false},
    {"worldTKList", 0x85BF90, 32, false},
};
constexpr int kNumGlobals = sizeof(g_globals) / sizeof(g_globals[0]);
// Buffer save per global/sisi, terpisah dari tabel
// const-init di atas (lihat komentar struct Global).
std::vector<unsigned char> g_globalSaved[kNumGlobals][2];

// ------------------------------------------------------------ sink
struct Sink {
    const char* mangled;
    const char* label;
    const char* spec; // p i s f v V m c r q R C per arg
    char ret;         // I P S F V M A
    const char* sem;
    const char* alias;
    const char* specRev;
};
Sink g_sinks[] = {
    {"_Z11Multiply3x3RK7CMatrixRK7CVector", "Multiply3x3#mv", "mV", 'V', "mul33", "", ""},
    {"_Z11Multiply3x3RK7CVectorRK7CMatrix", "Multiply3x3#vm", "Vm", 'V', "mul33r", "", ""},
    {"_Z11OS_FileReadPvS_i", "OS_FileRead", "ppi", 'I', "osfileread", "", ""},
    {"_Z12CrossProductRK7CVectorS1_", "CrossProduct", "VV", 'V', "cross", "", ""},
    {"_Z13FindPlayerPedi", "FindPlayerPed", "i", 'P', "", "", ""},
    {"_Z13RwFrameCreatev", "RwFrameCreate", "", 'P', "", "", ""},
    {"_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType", "RwFrameRotate", "pVfp", 'P', "", "", ""},
    {"_Z13RwTextureReadPKcS0_", "RwTextureRead", "sp", 'P', "", "", ""},
    {"_Z14GetFirstAtomicP7RpClump", "GetFirstAtomic", "p", 'P', "", "", ""},
    {"_Z14RwFrameDestroyP7RwFrame", "RwFrameDestroy", "p", 'P', "", "", ""},
    {"_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType", "RwMatrixRotate", "nVfp", 'P', "", "", ""},
    {"_Z14RwMatrixUpdateP11RwMatrixTag", "RwMatrixUpdate", "n", 'P', "", "", ""},
    {"_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_", "TransformPoint", "VpV", 'I', "transformpoint", "", ""},
    {"_Z15RpAtomicDestroyP8RpAtomic", "RpAtomicDestroy", "p", 'P', "", "", ""},
    {"_Z16GetFrameNodeNameP7RwFrame", "GetFrameNodeName", "p", 'S', "", "", ""},
    {"_Z16GetNameAndDamagePKcPcRb", "GetNameAndDamage", "spp", 'I', "nameanddamage", "", ""},
    {"_Z16Pump_SwapBuffersv", "Pump_SwapBuffers", "", 'I', "", "", ""},
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", "RpAtomicSetFrame", "pp", 'P', "", "", ""},
    {"_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType", "RwFrameTranslate", "pVp", 'P', "", "", ""},
    {"_Z16RwRenderStateSet13RwRenderStatePv", "RwRenderStateSet", "pp", 'I', "", "", ""},
    {"_Z16TransformVectorsP5RwV3diRK16CSimpleTransformPKS_", "TransformVectors#st", "VipV", 'I', "transformvectors", "", ""},
    {"_Z16TransformVectorsP5RwV3diRK7CMatrixPKS_", "TransformVectors#m", "pimV", 'I', "transformvectorsm", "", ""},
    {"_Z17FindPlayerVehicleib", "FindPlayerVehicle", "io", 'P', "", "", ""},
    {"_Z17RwCameraEndUpdateP8RwCamera", "RwCameraEndUpdate", "p", 'I', "", "", ""},
    {"_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType", "RwMatrixTranslate", "nVp", 'P', "", "", ""},
    {"_Z17SetAmbientColoursv", "SetAmbientColours", "", 'P', "", "", ""},
    {"_Z18RwFrameSetIdentityP7RwFrame", "RwFrameSetIdentity", "p", 'P', "", "", ""},
    {"_Z19IsPlayerRemotePlanev", "IsPlayerRemotePlane", "", 'I', "", "", ""},
    {"_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic", "RpClumpRemoveAtomic", "pp", 'P', "", "", ""},
    {"_Z19RwCameraBeginUpdateP8RwCamera", "RwCameraBeginUpdate", "p", 'I', "", "", ""},
    {"_Z20RwFrameUpdateObjectsP7RwFrame", "RwFrameUpdateObjects", "p", 'P', "", "", ""},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", "RwV3dTransformPoints", "VVin", 'P', "xformpts", "", ""},
    {"_Z21DeActivateDirectionalv", "DeActivateDirectional", "", 'P', "", "", ""},
    {"_Z21RwFrameOrthoNormalizeP7RwFrame", "RwFrameOrthoNormalize", "p", 'I', "", "", ""},
    {"_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_", "RpGeometryForAllMaterials", "pcp", 'I', "", "", ""},
    {"_Z25RpMatFXAtomicQueryEffectsP8RpAtomic", "RpMatFXAtomicQueryEffects", "p", 'I', "", "", ""},
    {"_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump", "RpAnimBlendClumpGetFirstAssociation", "p", 'P', "", "", ""},
    // batch47 Invert spec mp: arg2 out-param stack belum terinisialisasi
    {"_Z6InvertRK7CMatrixRS_", "Invert", "mp", 'I', "invert", "", ""},
    {"_Z9OS_TimeMSv", "OS_TimeMS", "", 'I', "", "", ""},
    {"_ZN10CColSphere3SetEfRK7CVectorhhh", "CColSphere::Set", "pfVyyy", 'I', "", "", ""},
    // batch47 spec 8 char sesuai mangling; lama 9 char membaca stack sampah sebagai bool
    {"_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb", "CCollision::ProcessColModels", "mpmpppro", 'I', "colmodels", "", ""},
    {"_ZN10CCollision16ProcessSphereBoxERK10CColSphereRK7CColBoxR9CColPointRf", "CCollision::ProcessSphereBox", "ppppr", 'I', "spherebox", "", ""},
    {"_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector", "CCullZones::FindTunnelAttributesForCoors", "v", 'I', "", "", ""},
    {"_ZN10CDirectory7AddItemERKNS_13DirectoryInfoE", "CDirectory::AddItem", "pp", 'P', "", "", ""},
    {"_ZN10CExplosion25RemoveAllExplosionsInAreaE7CVectorf", "CExplosion::RemoveAllExplosionsInArea", "vf", 'I', "", "", ""},
    {"_ZN10CGameLogic17IsCoopGameGoingOnEv", "CGameLogic::IsCoopGameGoingOn", "", 'I', "", "", ""},
    // batch47 spec sp bukan sq: &id out-param murni, q membaca slot belum terinisialisasi
    {"_ZN10CModelInfo12GetModelInfoEPKcPi", "CModelInfo::GetModelInfo#id", "sp", 'P', "getmodelinfo", "", ""},
    {"_ZN10CModelInfo12GetModelInfoEPKcii", "CModelInfo::GetModelInfo#range", "sii", 'P', "getmodelinfo2", "", ""},
    {"_ZN10COcclusion22ProcessBeforeRenderingEv", "COcclusion::ProcessBeforeRendering", "", 'I', "", "", ""},
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", "CPedGroups::GetPedsGroup", "p", 'P', "", "", ""},
    {"_ZN10CPlaceable14AllocateMatrixEv", "CPlaceable::AllocateMatrix", "p", 'I', "allocmat", "", ""},
    {"_ZN10CPlaceable20AllocateStaticMatrixEv", "CPlaceable::AllocateStaticMatrix", "p", 'I', "allocmat", "", ""},
    {"_ZN10CStreaming12RequestModelEii", "CStreaming::RequestModel", "ii", 'I', "", "", ""},
    {"_ZN10CStreaming19SetModelIsDeletableEi", "CStreaming::SetModelIsDeletable", "i", 'I', "", "", ""},
    {"_ZN10CStreaming19StartRenderEntitiesEv", "CStreaming::StartRenderEntities", "", 'I', "", "", ""},
    {"_ZN10CStreaming9AddEntityEP7CEntity", "CStreaming::AddEntity", "p", 'P', "", "", ""},
    {"_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE", "CWorldScan::ScanWorld", "2ic", 'I', "scanworld", "", ""},
    // batch57: arg2 RwV3d* spec "p" bukan "V": steamPos
    // di stack caller orig (sp+0x60) tertimpa capture
    // trampoline -> vec terbaca 0,0,0 orig vs jitter
    // rev (batch56 firerope extinguish logdiff@5),
    // pola GetBoundCentre batch55. Ptr-tag stack sama.
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh", "FxSystem_c::AddParticle", "pppfpfffy", 'I', "", "", ""},
    {"_ZN10FxSystem_c4KillEv", "FxSystem_c::Kill", "p", 'I', "", "", ""},
    {"_ZN10FxSystem_c4PlayEv", "FxSystem_c::Play", "p", 'I', "", "", ""},
    {"_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity", "CEscalators::AddOne", "VVVVop", 'I', "", "", ""},
    {"_ZN11CEventGroup3AddER6CEventb", "CEventGroup::Add", "ppo", 'I', "", "", ""},
    {"_ZN11CFileLoader8LoadLineEy", "CFileLoader::LoadLine", "l", 'S', "loadline", "", ""},
    {"_ZN11CPopulation31ConvertAllObjectsToDummyObjectsEv", "CPopulation::ConvertAllObjectsToDummyObjects", "", 'I', "", "", ""},
    {"_ZN11CPopulation9RemovePedEP4CPed", "CPopulation::RemovePed", "p", 'I', "", "", ""},
    {"_ZN11CTagManager10ResetAlphaEP7CEntity", "CTagManager::ResetAlpha", "p", 'I', "", "", ""},
    {"_ZN11CTagManager5IsTagEPK7CEntity", "CTagManager::IsTag", "p", 'I', "", "", ""},
    {"_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_", "CWaterLevel::GetWaterLevelNoWaves", "fffrpp", 'I', "waterlevel", "", ""},
    {"_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh", "FxManager_c::CreateFxSystem", "psVny", 'P', "", "", ""},
    {"_ZN11FxManager_c14FindFxSystemBPEPc", "FxManager_c::FindFxSystemBP", "ps", 'P', "", "", ""},
    // batch59: BUKAN ctorzero -- sem itu memset 0x180 +
    // vptr ke this, padahal FxPrtMult_c 0x1C di stack
    // caller (ExtinguishPointWithWater mult[0x1C]):
    // korupsi stack -> crash kedua sisi sesudah
    // AddParticle pertama (batch58 firerope extinguish
    // sig11 orig / sig6 rev). Isi mult tak dibaca sink
    // AddParticle, jadi tanpa semantik tulis.
    {"_ZN11FxPrtMult_cC1Efffffff", "FxPrtMult_c::FxPrtMult_c", "pfffffff", 'A', "", "_ZN11FxPrtMult_cC2Efffffff", ""},
    {"_ZN12CAnimManager17RegisterAnimBlockEPKc", "CAnimManager::RegisterAnimBlock", "s", 'I', "", "", ""},
    {"_ZN12CAudioEngine15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh", "CAudioEngine::ReportCollision", "pppyyVpffyy", 'I', "", "", ""},
    {"_ZN12CAudioEngine23ReportMissionAudioEventEtP7CObject", "CAudioEngine::ReportMissionAudioEvent", "ptp", 'I', "", "", ""},
    {"_ZN12CCutsceneMgr18DeleteCutsceneDataEv", "CCutsceneMgr::DeleteCutsceneData", "", 'I', "", "", ""},
    {"_ZN12CDummyObjectC1Ev", "CDummyObject::CDummyObject", "p", 'A', "ctorzero", "", ""},
    {"_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb", "CEventDamage::CEventDamage", "pplppyoo", 'A', "ctorzero", "", ""},
    {"_ZN12CEventDamageD1Ev", "CEventDamage::~CEventDamage", "p", 'I', "", "", ""},
    {"_ZN12CFireManager15ExtinguishPointE7CVectorf", "CFireManager::ExtinguishPoint", "pvf", 'I', "", "", ""},
    {"_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity", "CPointLights::AddLight", "yvvffffyop", 'I', "", "", ""},
    {"_ZN12CPostEffects16IsVisionFXActiveEv", "CPostEffects::IsVisionFXActive", "", 'I', "", "", ""},
    {"_ZN12CPostEffects20NightVisionSetLightsEv", "CPostEffects::NightVisionSetLights", "", 'I', "", "", ""},
    {"_ZN12CPostEffects31FilterFX_RestoreDayNightBalanceEv", "CPostEffects::FilterFX_RestoreDayNightBalance", "", 'I', "", "", ""},
    {"_ZN12CPostEffects35FilterFX_StoreAndSetDayNightBalanceEv", "CPostEffects::FilterFX_StoreAndSetDayNightBalance", "", 'I', "", "", ""},
    {"_ZN12CPostEffects40InfraredVisionSetLightsForDefaultObjectsEv", "CPostEffects::InfraredVisionSetLightsForDefaultObjects", "", 'I', "", "", ""},
    {"_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi", "CCarEnterExit::GetNearestCarDoor", "pppq", 'I', "nearestdoor", "", ""},
    {"_ZN14CBaseModelInfo11Get2dEffectEi", "CBaseModelInfo::Get2dEffect", "pi", 'P', "", "", ""},
    {"_ZN14CBaseModelInfo6AddRefEv", "CBaseModelInfo::AddRef", "p", 'P', "", "", ""},
    {"_ZN14CCarFXRenderer21InitialiseDirtTextureEv", "CCarFXRenderer::InitialiseDirtTexture", "", 'I', "", "", ""},
    {"_ZN14CEntryInfoNodedlEPv", "CEntryInfoNode::operator delete", "p", 'I', "", "", ""},
    {"_ZN14CEntryInfoNodenwEm", "CEntryInfoNode::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN14CLoadingScreen14NewChunkLoadedEv", "CLoadingScreen::NewChunkLoaded", "", 'I', "", "", ""},
    {"_ZN14CLoadingScreen15DisplayPCScreenEv", "CLoadingScreen::DisplayPCScreen", "", 'I', "", "", ""},
    {"_ZN14CPlayerPedData14DeAllocateDataEv", "CPlayerPedData::DeAllocateData", "p", 'I', "", "", ""},
    {"_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_", "CStreamingInfo::GetCdPosnAndSize", "pqp", 'I', "", "", ""},
    {"_ZN14CStreamingInfo16SetCdPosnAndSizeEjj", "CStreamingInfo::SetCdPosnAndSize", "pll", 'I', "", "", ""},
    {"_ZN14CTrafficLights18DisplayActualLightEP7CEntity", "CTrafficLights::DisplayActualLight", "p", 'I', "", "", ""},
    {"_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_", "CWindModifiers::FindWindModifier", "vrr", 'I', "windmod", "", ""},
    {"_ZN14SurfaceInfos_c17GetFrictionEffectEj", "SurfaceInfos_c::GetFrictionEffect", "pl", 'F', "", "", ""},
    {"_ZN15CProjectileInfo20RemoveAllProjectilesEv", "CProjectileInfo::RemoveAllProjectiles", "", 'I', "", "", ""},
    {"_ZN16CAtomicModelInfo24SetupVehicleUpgradeFlagsEPKc", "CAtomicModelInfo::SetupVehicleUpgradeFlags", "ps", 'I', "", "", ""},
    {"_ZN16CSimpleTransform6InvertERKS_", "CSimpleTransform::Invert", "pp", 'I', "invertst", "", ""},
    {"_ZN16CStreamedScripts14RegisterScriptEPKc", "CStreamedScripts::RegisterScript", "ps", 'I', "", "", ""},
    {"_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi", "CEntryExitManager::FindNearestEntryExit", "2fi", 'I', "", "", ""},
    {"_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc", "CEntryExitManager::AddOne", "fffffffffffiiiiiis", 'P', "", "", ""},
    {"_ZN17CEntryExitManager9DeleteOneEi", "CEntryExitManager::DeleteOne", "i", 'I', "", "", ""},
    {"_ZN17CScriptsForBrains39RequestAttractorScriptBrainWithThisNameEPKc", "CScriptsForBrains::RequestAttractorScriptBrainWithThisName", "ps", 'I', "", "", ""},
    {"_ZN17CScriptsForBrains52MarkAttractorScriptBrainWithThisNameAsNoLongerNeededEPKc", "CScriptsForBrains::MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded", "ps", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo15AddWheelUpgradeEii", "CVehicleModelInfo::AddWheelUpgrade", "ii", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo18CLinkedUpgradeList14AddUpgradeLinkEss", "CVehicleModelInfo::CLinkedUpgradeList::AddUpgradeLink", "phh", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo19LoadEnvironmentMapsEv", "CVehicleModelInfo::LoadEnvironmentMaps", "", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo8AddRemapEPKc", "CVehicleModelInfo::AddRemap", "ps", 'I', "", "", ""},
    {"_ZN17CVehicleRecording21RegisterRecordingFileEPKc", "CVehicleRecording::RegisterRecordingFile", "s", 'I', "", "", ""},
    {"_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_ih", "CCustomRoadsignMgr::CreateRoadsignAtomic", "ffispppiy", 'P', "", "_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_it", "ffispppit"},
    {"_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb", "CEventKnockOffBike::CEventKnockOffBike", "ppVpffpzipoo", 'A', "ctorzero", "_ZN18CEventKnockOffBikeC1EP8CVehicle7CVectorS2_ff11eWeaponTypeffPvbb", "ppvvffiiffpoo"},
    {"_ZN18CEventKnockOffBikeD1Ev", "CEventKnockOffBike::~CEventKnockOffBike", "p", 'I', "", "", ""},
    {"_ZN18CMotionBlurStreaks14RegisterStreakEyhhhh7CVectorS0_", "CMotionBlurStreaks::RegisterStreak", "lyyyyvv", 'I', "", "_ZN18CMotionBlurStreaks14RegisterStreakEmhhhh7CVectorS0_", ""},
    {"_ZN18CPtrListDoubleLink5FlushEv", "CPtrListDoubleLink::Flush", "p", 'I', "", "", ""},
    {"_ZN18CPtrListSingleLink5FlushEv", "CPtrListSingleLink::Flush", "p", 'I', "", "", ""},
    {"_ZN18CPtrNodeDoubleLinkdlEPv", "CPtrNodeDoubleLink::operator delete", "p", 'I', "", "", ""},
    {"_ZN18CPtrNodeDoubleLinknwEm", "CPtrNodeDoubleLink::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN18CPtrNodeSingleLinkdlEPv", "CPtrNodeSingleLink::operator delete", "p", 'I', "", "", ""},
    {"_ZN18CPtrNodeSingleLinknwEm", "CPtrNodeSingleLink::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump", "CVisibilityPlugins::GetClumpAlpha", "p", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins17SetModelInfoIndexEP8RpAtomici", "CVisibilityPlugins::SetModelInfoIndex", "pi", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins18RenderAlphaAtomicsEv", "CVisibilityPlugins::RenderAlphaAtomics", "", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins19InitAlphaAtomicListEv", "CVisibilityPlugins::InitAlphaAtomicList", "", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins19InitAlphaEntityListEv", "CVisibilityPlugins::InitAlphaEntityList", "", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump", "CVisibilityPlugins::SetupVehicleVariables", "p", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E", "CVisibilityPlugins::SetAtomicRenderCallback", "pc", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins26InsertEntityIntoSortedListEP7CEntityf", "CVisibilityPlugins::InsertEntityIntoSortedList", "pf", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins30InsertEntityIntoUnderwaterListEP7CEntityf", "CVisibilityPlugins::InsertEntityIntoUnderwaterList", "pf", 'I', "", "", ""},
    {"_ZN21CAnimBlendAssociation14SetCurrentTimeEf", "CAnimBlendAssociation::SetCurrentTime", "pf", 'I', "", "", ""},
    {"_ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc", "CModelInfoAccelerator::GetEntry", "ppps", 'I', "getentry", "", ""},
    {"_ZN22CDamageAtomicModelInfo16SetDamagedAtomicEP8RpAtomic", "CDamageAtomicModelInfo::SetDamagedAtomic", "pp", 'I', "", "", ""},
    {"_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic", "CCustomBuildingRenderer::IsCBPCPipelineAttached", "p", 'I', "", "", ""},
    {"_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb", "CPedDamageResponseCalculator::ComputeDamageResponse", "pppo", 'I', "", "", ""},
    {"_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb", "CPedDamageResponseCalculator::CPedDamageResponseCalculator", "ppfppo", 'A', "ctorzero", "", ""},
    {"_ZN28CPedDamageResponseCalculatorD1Ev", "CPedDamageResponseCalculator::~CPedDamageResponseCalculator", "p", 'I', "", "", ""},
    {"_ZN4CPed12CanBeDeletedEv", "CPed::CanBeDeleted", "p", 'I', "", "", ""},
    {"_ZN4CPed14IsPedInControlEv", "CPed::IsPedInControl", "p", 'I', "", "", ""},
    {"_ZN4CPed17GetLocalDirectionERK9CVector2D", "CPed::GetLocalDirection", "p2", 'I', "", "", ""},
    {"_ZN4Fx_c14CreateEntityFxEP7CEntityPcP5RwV3dP11RwMatrixTag", "Fx_c::CreateEntityFx", "ppsVn", 'I', "", "", ""},
    {"_ZN4Fx_c15DestroyEntityFxEP7CEntity", "Fx_c::DestroyEntityFx", "pp", 'I', "", "", ""},
    {"_ZN4Fx_c19TriggerWaterHydrantER7CVector", "Fx_c::TriggerWaterHydrant", "pV", 'I', "", "", ""},
    {"_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff", "Fx_c::AddSparks", "pVVfivyff", 'I', "", "", ""},
    {"_ZN6CClock16GetIsTimeInRangeEhh", "CClock::GetIsTimeInRange", "yy", 'I', "", "", ""},
    {"_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed", "CCrime::ReportCrime", "ppp", 'I', "", "", ""},
    {"_ZN6CDummynwEm", "CDummy::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b", "CGlass::WindowRespondsToCollision", "pfvvo", 'I', "", "", ""},
    {"_ZN6CGlass25WindowRespondsToExplosionEP7CEntity7CVector", "CGlass::WindowRespondsToExplosion", "pv", 'I', "", "_ZN6CGlass25WindowRespondsToExplosionEP7CEntityRK7CVector", "pV"},
    {"_ZN6CGlass29WindowRespondsToSoftCollisionEP7CEntityf", "CGlass::WindowRespondsToSoftCollision", "pf", 'I', "", "", ""},
    {"_ZN6CGlass31AskForObjectToBeRenderedInGlassEP7CEntity", "CGlass::AskForObjectToBeRenderedInGlass", "p", 'I', "", "", ""},
    {"_ZN6CPools15CheckPoolsEmptyEv", "CPools::CheckPoolsEmpty", "", 'I', "", "", ""},
    {"_ZN6CStats13IncrementStatEtf", "CStats::IncrementStat", "tf", 'I', "", "", ""},
    {"_ZN6CWorld14ClearScanCodesEv", "CWorld::ClearScanCodes", "", 'I', "", "", ""},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", "CWorld::ProcessVerticalLine", "Vfppoooooop", 'I', "vertline", "", ""},
    {"_ZN6CWorld3AddEP7CEntity", "CWorld::Add", "p", 'I', "", "", ""},
    {"_ZN7CCamera16GetLookDirectionEv", "CCamera::GetLookDirection", "p", 'I', "", "", ""},
    {"_ZN7CCamera21CalculateGroundHeightEj", "CCamera::CalculateGroundHeight", "pl", 'F', "", "", ""},
    {"_ZN7CColBox3SetERK7CVectorS2_hhh", "CColBox::Set", "pVVyyy", 'I', "", "", ""},
    {"_ZN7CEntity11GetColModelEv", "CEntity::GetColModel", "p", 'P', "", "", ""},
    {"_ZN7CEntity13GetIsOnScreenEv", "CEntity::GetIsOnScreen", "p", 'I', "", "", ""},
    {"_ZN7CEntity13UpdateRwFrameEv", "CEntity::UpdateRwFrame", "p", 'I', "", "", ""},
    {"_ZN7CEntity16IsEntityOccludedEv", "CEntity::IsEntityOccluded", "p", 'I', "", "", ""},
    {"_ZN7CEntity17RegisterReferenceEPPS_", "CEntity::RegisterReference", "pp", 'I', "", "", ""},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_", "CEntity::CleanUpOldReference", "pp", 'I', "", "", ""},
    {"_ZN7CEntity22ProcessLightsForEntityEv", "CEntity::ProcessLightsForEntity", "p", 'I', "", "", ""},
    {"_ZN7CEntity24DoesNotCollideWithFlyersEv", "CEntity::DoesNotCollideWithFlyers", "p", 'I', "", "", ""},
    {"_ZN7CEntity3AddEv", "CEntity::Add", "p", 'I', "", "", ""},
    {"_ZN7CEntity6RemoveEv", "CEntity::Remove", "p", 'I', "", "", ""},
    {"_ZN7CEntity9IsVisibleEv", "CEntity::IsVisible", "p", 'I', "", "", ""},
    {"_ZN7CMatrix12UpdateMatrixEP11RwMatrixTag", "CMatrix::UpdateMatrix", "pn", 'I', "matcopy", "", ""},
    {"_ZN7CMatrix14SetRotateZOnlyEf", "CMatrix::SetRotateZOnly", "pf", 'I', "setrotatez", "", ""},
    {"_ZN7CMatrix9SetRotateERK11CQuaternion", "CMatrix::SetRotate", "pp", 'I', "setrotate", "", ""},
    {"_ZN7CMatrixC1EP11RwMatrixTagb", "CMatrix::CMatrix", "pno", 'A', "ctorzero", "", ""},
    {"_ZN7CMatrixD1Ev", "CMatrix::~CMatrix", "p", 'I', "", "", ""},
    {"_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", "CObject::ObjectDamage", "pfVvpi", 'I', "", "", ""},
    {"_ZN7CObject12TryToExplodeEv", "CObject::TryToExplode", "p", 'I', "", "", ""},
    {"_ZN7CObject20DeleteAllTempObjectsEv", "CObject::DeleteAllTempObjects", "", 'I', "", "", ""},
    {"_ZN7CObject23DeleteAllMissionObjectsEv", "CObject::DeleteAllMissionObjects", "", 'I', "", "", ""},
    {"_ZN7CObject25SetMatrixForTrainCrossingEP7CMatrixf", "CObject::SetMatrixForTrainCrossing", "mf", 'I', "", "", ""},
    {"_ZN7CObject26DeleteAllTempObjectsInAreaE7CVectorf", "CObject::DeleteAllTempObjectsInArea", "vf", 'I', "", "", ""},
    {"_ZN7CObjectC1Eib", "CObject::CObject", "pio", 'A', "ctorzero", "", ""},
    {"_ZN7CObjectnwEm", "CObject::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN7CVector9NormaliseEv", "CVector::Normalise", "V", 'F', "normalise", "", ""},
    {"_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi", "CWeapon::GenerateDamageEvent", "pppipi", 'I', "", "", ""},
    {"_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle", "CCarCtrl::IsThisVehicleInteresting", "p", 'I', "", "", ""},
    {"_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle", "CCarCtrl::SwitchVehicleToRealPhysics", "p", 'I', "", "", ""},
    {"_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle", "CCarCtrl::RemoveFromInterestingVehicleList", "p", 'I', "", "", ""},
    {"_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb", "CCoronas::RegisterCorona", "lpyyyyVffpyyyyfofofoo", 'I', "", "_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb", ""},
    {"_ZN8CFileMgr6SetDirEPKc", "CFileMgr::SetDir", "s", 'I', "", "", ""},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", "CFileMgr::OpenFile", "ss", 'I', "", "", ""},
    {"_ZN8CFileMgr8ReadLineEyPci", "CFileMgr::ReadLine", "lbi", 'I', "readline", "", ""},
    {"_ZN8CFileMgr9ChangeDirEPKc", "CFileMgr::ChangeDir", "s", 'I', "", "", ""},
    {"_ZN8CFileMgr9CloseFileEy", "CFileMgr::CloseFile", "l", 'I', "", "", ""},
    {"_ZN8CFileMgr9ReadBytesEyPci", "CFileMgr::ReadBytes", "lpi", 'I', "", "", ""},
    {"_ZN8CGarages26IsPointWithinHideOutGarageER7CVector", "CGarages::IsPointWithinHideOutGarage", "V", 'I', "", "", ""},
    {"_ZN8CGarages33StoreCarInNearestImpoundingGarageEP8CVehicle", "CGarages::StoreCarInNearestImpoundingGarage", "p", 'I', "", "", ""},
    {"_ZN8CGeneral11GetATanOfXYEff", "CGeneral::GetATanOfXY", "ff", 'F', "atanxy", "", ""},
    {"_ZN8CGeneral16LimitRadianAngleEf", "CGeneral::LimitRadianAngle", "f", 'F', "limitangle", "", ""},
    {"_ZN8CMirrors25BeforeConstructRenderListEv", "CMirrors::BeforeConstructRenderList", "", 'I', "", "", ""},
    {"_ZN8CPickups13DoMineEffectsEP7CEntity", "CPickups::DoMineEffects", "p", 'I', "", "", ""},
    {"_ZN8CPickups14DoMoneyEffectsEP7CEntity", "CPickups::DoMoneyEffects", "p", 'I', "", "", ""},
    {"_ZN8CPickups15CreateSomeMoneyE7CVectori", "CPickups::CreateSomeMoney", "vi", 'I', "", "", ""},
    {"_ZN8CPickups15DoPickUpEffectsEP7CEntity", "CPickups::DoPickUpEffects", "p", 'I', "", "", ""},
    {"_ZN8CPickups20DoCollectableEffectsEP7CEntity", "CPickups::DoCollectableEffects", "p", 'I', "", "", ""},
    {"_ZN8CPickups24RemoveUnnecessaryPickupsERK7CVectorf", "CPickups::RemoveUnnecessaryPickups", "Vf", 'I', "", "", ""},
    {"_ZN8CPickups6ReInitEv", "CPickups::ReInit", "", 'I', "", "", ""},
    {"_ZN8CShadows13TidyUpShadowsEv", "CShadows::TidyUpShadows", "", 'I', "", "", ""},
    {"_ZN8CShadows18StoreShadowForPoleEP7CEntityfffffj", "CShadows::StoreShadowForPole", "pfffffl", 'I', "", "", ""},
    {"_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb", "CShadows::StoreShadowToBeRendered", "ypVffffhyyyfofpo", 'I', "", "", ""},
    {"_ZN8CShadows24RenderExtraPlayerShadowsEv", "CShadows::RenderExtraPlayerShadows", "", 'I', "", "", ""},
    {"_ZN8CVehicle11SetupRenderEv", "CVehicle::SetupRender", "p", 'I', "", "", ""},
    {"_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector", "CVehicle::InflictDamage", "pppfv", 'I', "", "", ""},
    {"_ZN8CVehicle15RemovePassengerEP4CPed", "CVehicle::RemovePassenger", "pp", 'I', "", "", ""},
    {"_ZN8CVehicle16ResetAfterRenderEv", "CVehicle::ResetAfterRender", "p", 'I', "", "", ""},
    {"_ZN8CVehicle17ExtinguishCarFireEv", "CVehicle::ExtinguishCarFire", "p", 'I', "", "", ""},
    {"_ZN8CVehicle25RenderDriverAndPassengersEv", "CVehicle::RenderDriverAndPassengers", "p", 'I', "", "", ""},
    {"_ZN9C2dEffect29Roadsign_GetNumLinesFromFlagsE18CRoadsignAttrFlags", "C2dEffect::Roadsign_GetNumLinesFromFlags", "p", 'I', "", "", ""},
    {"_ZN9C2dEffect30Roadsign_GetPaletteIDFromFlagsE18CRoadsignAttrFlags", "C2dEffect::Roadsign_GetPaletteIDFromFlags", "p", 'I', "", "", ""},
    {"_ZN9C2dEffect31Roadsign_GetNumLettersFromFlagsE18CRoadsignAttrFlags", "C2dEffect::Roadsign_GetNumLettersFromFlags", "p", 'I', "", "", ""},
    {"_ZN9CBuildingC1Ev", "CBuilding::CBuilding#C1", "p", 'A', "ctorzero", "", ""},
    {"_ZN9CBuildingC2Ev", "CBuilding::CBuilding#C2", "p", 'A', "ctorzero", "", ""},
    {"_ZN9CBuildingnwEm", "CBuilding::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN9CColStore10AddColSlotEPKc", "CColStore::AddColSlot", "s", 'I', "", "", ""},
    {"_ZN9CColStore11FindColSlotEPKc", "CColStore::FindColSlot", "s", 'I', "", "", ""},
    {"_ZN9CColStore14GetBoundingBoxEi", "CColStore::GetBoundingBox", "i", 'P', "", "", ""},
    {"_ZN9CIplStore10AddIplSlotEPKc", "CIplStore::AddIplSlot", "s", 'I', "", "", ""},
    {"_ZN9CIplStore11FindIplSlotEPKc", "CIplStore::FindIplSlot", "s", 'I', "", "", ""},
    {"_ZN9CIplStore8ShutdownEv", "CIplStore::Shutdown", "", 'I', "", "", ""},
    {"_ZN9CPhysical10ApplyForceE7CVectorS0_b", "CPhysical::ApplyForce", "pvvo", 'I', "", "", ""},
    {"_ZN9CPhysical14ApplyMoveForceE7CVector", "CPhysical::ApplyMoveForce", "pv", 'I', "", "", ""},
    {"_ZN9CPhysical14ApplyTurnForceE7CVectorS0_", "CPhysical::ApplyTurnForce", "pvv", 'I', "", "", ""},
    {"_ZN9CPhysical15AddToMovingListEv", "CPhysical::AddToMovingList", "p", 'I', "", "", ""},
    {"_ZN9CPhysical20RemoveFromMovingListEv", "CPhysical::RemoveFromMovingList", "p", 'I', "", "", ""},
    {"_ZN9CPhysical22PositionAttachedEntityEv", "CPhysical::PositionAttachedEntity", "p", 'I', "", "", ""},
    {"_ZN9CPhysical8GetSpeedE7CVector", "CPhysical::GetSpeed", "pv", 'V', "", "", ""},
    {"_ZN9CRenderer21AddEntityToRenderListEP7CEntityf", "CRenderer::AddEntityToRenderList", "pf", 'I', "", "", ""},
    {"_ZN9CRenderer24SetupMapEntityVisibilityEP7CEntityP14CBaseModelInfofb", "CRenderer::SetupMapEntityVisibility", "ppfo", 'I', "", "", ""},
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b", "CTxdStore::AddTxdSlot", "sso", 'I', "", "", ""},
    {"_ZN9CTxdStore11FindTxdSlotEPKc", "CTxdStore::FindTxdSlot", "s", 'I', "", "", ""},
    {"_ZN9CTxdStore13PopCurrentTxdEv", "CTxdStore::PopCurrentTxd", "", 'I', "", "", ""},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", "CTxdStore::SetCurrentTxd", "is", 'I', "", "", ""},
    {"_ZN9CTxdStore14PushCurrentTxdEv", "CTxdStore::PushCurrentTxd", "", 'I', "", "", ""},
    {"_ZN9CTxdStore6AddRefEi", "CTxdStore::AddRef", "i", 'I', "", "", ""},
    {"_ZN9CTxdStore7LoadTxdEiPKc", "CTxdStore::LoadTxd", "is", 'I', "", "", ""},
    {"_ZNK12CEventDamage10AffectsPedEP4CPed", "CEventDamage::AffectsPed", "pp", 'I', "", "", ""},
    {"_ZNK14CDamageManager15GetEngineStatusEv", "CDamageManager::GetEngineStatus", "p", 'I', "", "", ""},
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", "CSimpleTransform::UpdateMatrix", "pm", 'I', "updatemat", "", ""},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", "CSimpleTransform::UpdateRwMatrix", "pn", 'I', "updatemat2", "", ""},
    {"_ZNK19CPedGroupMembership10IsFollowerEPK4CPed", "CPedGroupMembership::IsFollower", "pp", 'I', "", "", ""},
    {"_ZNK4CPed8IsPlayerEv", "CPed::IsPlayer", "p", 'I', "", "", ""},
    {"_ZNK7CEntity13GetIsTouchingERK7CVectorf", "CEntity::GetIsTouching", "pVf", 'I', "", "", ""},
    // batch55: arg2 out-param CVector& -- spec "pV" lama
    // membaca isi out SEBELUM sem boundcentre menulis
    // (1,2,3): sampah stack kedua sisi beda -> logdiff
    // palsu (batch54 physical orig vec 7eed9d40,...).
    // "pp" = ptr-tag stack, nilai out dibandingkan
    // lewat perilaku hilir/state.
    {"_ZNK7CEntity14GetBoundCentreER7CVector", "CEntity::GetBoundCentre", "pp", 'I', "boundcentre", "", ""},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", "CMatrix::UpdateRwMatrix", "pn", 'I', "matcopy2", "", ""},
    {"_ZNK7CMatrix8UpdateRWEv", "CMatrix::UpdateRW", "p", 'I', "", "", ""},
    {"_ZNK8CVehicle12CanBeDeletedEv", "CVehicle::CanBeDeleted", "p", 'I', "", "", ""},
    {"_ZdaPv", "operator delete[]", "p", 'I', "", "", ""},
    {"_ZmlRK7CMatrixRK7CVector", "operator*", "mV", 'V', "mulmatvec", "", ""},
    {"_Znam", "operator new[]", "l", 'P', "alloc", "", ""},
    {"_Znwm", "operator new", "l", 'P', "alloc", "", ""},
    {"free", "free", "p", 'I', "", "", ""},
    {"malloc", "malloc", "l", 'P', "alloc", "", ""},
    {"qsort", "qsort", "pllc", 'I', "qsortnoop", "", ""},
    {"rand", "rand", "", 'I', "", "", ""},
    {"srand", "srand", "i", 'I', "", "", ""},
};
constexpr int kNumSinks = sizeof(g_sinks) / sizeof(g_sinks[0]);
int sinkId(const char* label) {
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(g_sinks[i].label, label) == 0) return i;
    return -1;
}
int globalId(const char* name) {
    for (int i = 0; i < kNumGlobals; ++i)
        if (std::strcmp(g_globals[i].name, name) == 0) return i;
    return -1;
}

// ------------------------------------------------------------ preset
struct Preset {
    long long i = 0;
    int fab = -1;
    size_t fabOff = 0;
    const char* str = nullptr;
    float f = 0.0f;
    float vec[3] = {0.0f, 0.0f, 0.0f};
};
std::vector<Preset> g_presets[kNumSinks];
int g_sinkCount[kNumSinks] = {};
std::vector<const char*> g_lines;
size_t g_lineIdx = 0;
size_t g_allocOff = 0;
int g_rasterPreset[4] = {2, 2, 32, 0};
float g_genLightWrite = 0.0f;
bool g_posRelWrite = false;
float g_posRelVec[3] = {0.0f, 0.0f, 0.0f};
std::vector<std::pair<int, int>> g_scanCoords;
int g_modelPresetFab = 5;
int g_modelPresetId = 400;
int g_colPresetCount = 1;
float g_waterPreset = -100.0f;
float g_windPreset = 0.25f;
std::function<void()> g_hook;
const char* g_hookLabel = nullptr;
int g_hookAt = 1;
bool g_hookDone = false;
void* g_callbackFn[4][2] = {}; // batch61: +sortLODs
const char* kCallbackNames[4] = {
    "CRenderer::ScanSectorList",
    "CRenderer::ScanBigBuildingList",
    "CRenderer::ScanSectorList_RequestModels",
    // batch61: comparator qsort renderer (batch60
    // asing); alamat ledger sortLODs 0x4F5104.
    "sortLODs"};
void* g_vtbl[64] = {};

Preset& presetAt(int id, int idx) {
    static Preset dummy;
    if (id < 0 || g_presets[id].empty()) return dummy;
    return g_presets[id][idx < (int)g_presets[id].size()
                              ? idx
                              : (int)g_presets[id].size() - 1];
}
void preset(const char* label, std::initializer_list<Preset> ps) {
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(g_sinks[i].label, label) == 0 ||
            std::strcmp(g_sinks[i].mangled, label) == 0)
            g_presets[i].assign(ps.begin(), ps.end());
}

void pInt(const char* label, std::initializer_list<long long> vs) {
    std::vector<Preset> ps;
    for (auto v : vs) { Preset q; q.i=v; ps.push_back(q); }
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(g_sinks[i].label, label) == 0 ||
            std::strcmp(g_sinks[i].mangled, label) == 0)
            g_presets[i] = ps;
}
void pFab(const char* label,
          std::initializer_list<std::pair<int, size_t>> vs) {
    std::vector<Preset> ps;
    for (auto v : vs) { Preset q; q.fab=v.first; q.fabOff=v.second; ps.push_back(q); }
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(g_sinks[i].label, label) == 0 ||
            std::strcmp(g_sinks[i].mangled, label) == 0)
            g_presets[i] = ps;
}
void pStr(const char* label, std::initializer_list<const char*> vs) {
    std::vector<Preset> ps;
    for (auto v : vs) { Preset q; q.str=v; ps.push_back(q); }
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(g_sinks[i].label, label) == 0 ||
            std::strcmp(g_sinks[i].mangled, label) == 0)
            g_presets[i] = ps;
}
void pNull(const char* label) { preset(label, {Preset{}}); }
void pFloat(const char* label, std::initializer_list<float> vs) {
    std::vector<Preset> ps;
    for (auto v : vs) { Preset q; q.f=v; ps.push_back(q); }
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(g_sinks[i].label, label) == 0 ||
            std::strcmp(g_sinks[i].mangled, label) == 0)
            g_presets[i] = ps;
}
void pVec(const char* label,
          std::initializer_list<std::array<float, 3>> vs) {
    std::vector<Preset> ps;
    for (auto v : vs) { Preset q; q.vec[0]=v[0]; q.vec[1]=v[1]; q.vec[2]=v[2]; ps.push_back(q); }
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(g_sinks[i].label, label) == 0 ||
            std::strcmp(g_sinks[i].mangled, label) == 0)
            g_presets[i] = ps;
}
Preset pInt(long long v) { Preset p; p.i = v; return p; }
Preset pFab(int f, size_t off = 0) {
    Preset p; p.fab = f; p.fabOff = off; return p;
}
Preset pNull() { return Preset{}; }
Preset pStr(const char* s) { Preset p; p.str = s; return p; }
Preset pFloat(float v) { Preset p; p.f = v; return p; }
Preset pVec(float x, float y, float z) {
    Preset p; p.vec[0] = x; p.vec[1] = y; p.vec[2] = z; return p;
}

// ------------------------------------------------------------ tag
std::string ptrTag(const void* ptr) {
    uintptr_t a = reinterpret_cast<uintptr_t>(ptr);
    if (!a) return "null";
    if (a < 0x10000) return "int" + num((long long)a);
    for (int i = 0; i < kFabCount; ++i) {
        uintptr_t b = reinterpret_cast<uintptr_t>(g_fab[i]);
        if (a >= b && a < b + kFabSize)
            return "F" + num(i) + "+" + num((long long)(a - b));
    }
    if (a >= reinterpret_cast<uintptr_t>(g_vtbl) &&
        a < reinterpret_cast<uintptr_t>(g_vtbl) + sizeof(g_vtbl))
        return "VT+" +
               num((long long)(a -
                               reinterpret_cast<uintptr_t>(g_vtbl)));
    for (int i = 0; i < 4; ++i)
        for (int s = 0; s < 2; ++s)
            if (ptr == g_callbackFn[i][s] && ptr)
                return std::string("CB:") + kCallbackNames[i];
    for (int i = 0; i < kNumGlobals; ++i)
        for (int s = 0; s < 2; ++s) {
            uintptr_t b =
                reinterpret_cast<uintptr_t>(g_globals[i].storage[s]);
            if (b && a >= b && a < b + g_globals[i].size)
                return std::string("G:") + g_globals[i].name + "+" +
                       num((long long)(a - b));
        }
    // batch44: temp stack badan klaim (dtor this
    // CColModel/CMatrix, ref CVector/CRect) alamatnya
    // beda antar sisi; label saja (pola batch*_world).
    // Tanpa ini logdiff asing-vs-asing + fail asing
    // walau urutan panggilan sama (batch2 world @4).
    {
        char marker = 0;
        uintptr_t sp = reinterpret_cast<uintptr_t>(&marker);
        uintptr_t v = reinterpret_cast<uintptr_t>(ptr);
        if (v + 0x100000 > sp && v < sp + 0x100000)
            return "stack";
    }
    return "asing";
}
std::string strTag(const char* s) {
    if (!s) return "null";
    std::string r = "\"";
    for (int i = 0; i < 64 && s[i]; ++i) {
        unsigned char c = (unsigned char)s[i];
        r += (c >= 0x20 && c < 0x7f) ? (char)c : '?';
    }
    return r + "\"";
}
std::string vecTag(const float* v) {
    if (!v) return "null";
    return "(" + fbits(v[0]) + "," + fbits(v[1]) + "," +
           fbits(v[2]) + ")";
}
uint64_t hashNorm(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&](uint64_t v) {
        for (int i = 0; i < 8; ++i) {
            h ^= (v >> (i * 8)) & 0xFF;
            h *= 1099511628211ull;
        }
    };
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        uint64_t q;
        std::memcpy(&q, p + i, 8);
        std::string t = ptrTag((const void*)(uintptr_t)q);
        if (t != "asing" && q >= 0x10000) {
            uint64_t th = 1469598103934665603ull;
            for (char c : t) {
                th ^= (unsigned char)c;
                th *= 1099511628211ull;
            }
            mix(th ^ 0x9e3779b97f4a7c15ull);
        } else {
            mix(q);
        }
    }
    for (; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
std::string matTag(const void* m) {
    if (!m) return "null";
    const float* f = static_cast<const float*>(m);
    return "mat(" +
           hex64(hashNorm(static_cast<const unsigned char*>(m),
                          0x50)) +
           ",t=" + vecTag(f + 12) + ")";
}
// batch65: RwMatrixTag hanya 0x40; matTag 0x50 meng-hash
// 16 byte stack sesudah struct (batch64 renderer
// logdiff@78 RwMatrixRotate mat hash beda, t/axis/angle
// sama). Spec 'n' = RwMatrixTag persis 0x40 + field
// float, agar beda isi asli terlihat di firstFail.
std::string rwMatTag(const void* m) {
    if (!m) return "null";
    // batch67: batch66 renderer logdiff@81/89
    // RwV3dTransformPoints mat hash beda t sama --
    // spec-nya masih 'm' (hash CMatrix 0x50) padahal
    // arg RwMatrixTag 0x40. Semua sink berarg
    // RwMatrixTag kini 'n' (TransformPoints,
    // FxManager/Fx Create*Fx, CMatrix::UpdateMatrix/
    // ctor, UpdateRwMatrix x2), pola batch65/66.
    // batch66: batch65 renderer logdiff@78 field
    // semantik identik, beda hanya pad word 7/11/15
    // (orig 0000007e/e88c0000/0000007c sisa stack
    // RwMatrixTag tak terinisialisasi di
    // RequestObjectsInDirection, rev {} nol).
    // Pad bukan perilaku: nol-kan di salinan hash+
    // field. Word 3 (flags, -1 kedua sisi) tetap
    // dibandingkan.
    unsigned char copy[0x40];
    std::memcpy(copy, m, 0x40);
    uint32_t* w = reinterpret_cast<uint32_t*>(copy);
    w[7] = w[11] = w[15] = 0;
    const float* f = reinterpret_cast<const float*>(copy);
    std::string r = "rwmat(" + hex64(hashNorm(copy, 0x40));
    for (int i = 0; i < 16; ++i) r += "," + fbits(f[i]);
    return r + ")";
}

// ------------------------------------------------------------ handler
struct Capture {
    uint64_t x[8];
    double d[8];
    uint64_t stack[8];
    uint64_t retX;
    double retD[3];
    uint64_t padX30; // x30 tersimpan trampolin @224
    // batch55: sret WAJIB @232 (str x8 trampolin);
    // tanpa pad ini sret @224 membaca x30 (alamat
    // kembali) dan handler mulmatmat menulis hasil
    // ke alamat kembali -> crash sig11 kedua sisi
    // sesudah operator= pertama (batch54 dettach).
    uint64_t sret; // x8, offset 232 di frame trampolin
};
float capFloat(Capture& cap, int sidx, int& stackIdx) {
    uint64_t bits;
    if (sidx < 8) {
        std::memcpy(&bits, &cap.d[sidx], 8);
    } else {
        bits = cap.stack[stackIdx++];
    }
    uint32_t u = (uint32_t)bits;
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}
uint64_t capX(Capture& cap, int xidx, int& stackIdx) {
    return xidx < 8 ? cap.x[xidx] : cap.stack[stackIdx++];
}
void setRetFloat(Capture& cap, int sidx, float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    uint64_t bits = u;
    std::memcpy(&cap.retD[sidx], &bits, 8);
}
// Implementasi asli allocator/libc per DSO: nilai slot GOT lama
// saat patch (GotPatch.old di setupCase), bukan dlsym RTLD_NEXT
// (urutan interposisi tidak deterministik di sini). Passthrough
// memakai old sisi rev bila ada: kode adapter hidup di DSO rev,
// jadi pasangan alloc/free adapter harus memakai allocator yang
// sama walau g_side sedang menunjuk sisi orig; panggilan
// allocator badan orig hanya terjadi di dalam claim (log+arena
// preset / bocor), bukan passthrough.
void* g_realFn[kNumSinks][2] = {};
bool passthroughAllocLibc(int id, Capture& cap) {
    const char* n = g_sinks[id].mangled;
    void* real = g_realFn[id][1] ? g_realFn[id][1] : g_realFn[id][0];
    if (!real) return false;
    if (!std::strcmp(n, "_Znwm") || !std::strcmp(n, "_Znam") ||
        !std::strcmp(n, "malloc")) {
        using Fn = void* (*)(size_t);
        cap.retX = (uint64_t)(uintptr_t)reinterpret_cast<Fn>(real)(
            (size_t)cap.x[0]);
    } else if (!std::strcmp(n, "_ZdlPv") ||
               !std::strcmp(n, "_ZdaPv") ||
               !std::strcmp(n, "free")) {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(real)((void*)(uintptr_t)cap.x[0]);
    } else if (!std::strcmp(n, "rand")) {
        using Fn = int (*)();
        cap.retX = (uint64_t)(uint32_t)reinterpret_cast<Fn>(real)();
    } else if (!std::strcmp(n, "srand")) {
        using Fn = void (*)(unsigned);
        reinterpret_cast<Fn>(real)((unsigned)cap.x[0]);
    } else if (!std::strcmp(n, "qsort")) {
        using Fn = void (*)(void*, size_t, size_t,
                            int (*)(const void*, const void*));
        reinterpret_cast<Fn>(real)(
            (void*)(uintptr_t)cap.x[0], (size_t)cap.x[1],
            (size_t)cap.x[2],
            reinterpret_cast<int (*)(const void*, const void*)>(
                (uintptr_t)cap.x[3]));
    } else if (!std::strcmp(n, "strncmp")) {
        using Fn = int (*)(const char*, const char*, size_t);
        cap.retX = (uint64_t)(uint32_t)reinterpret_cast<Fn>(real)(
            (const char*)(uintptr_t)cap.x[0],
            (const char*)(uintptr_t)cap.x[1], (size_t)cap.x[2]);
    } else if (!std::strcmp(n, "strtok")) {
        using Fn = char* (*)(char*, const char*);
        cap.retX = (uint64_t)(uintptr_t)reinterpret_cast<Fn>(real)(
            (char*)(uintptr_t)cap.x[0],
            (const char*)(uintptr_t)cap.x[1]);
    } else if (!std::strcmp(n, "strcasecmp")) {
        using Fn = int (*)(const char*, const char*);
        cap.retX = (uint64_t)(uint32_t)reinterpret_cast<Fn>(real)(
            (const char*)(uintptr_t)cap.x[0],
            (const char*)(uintptr_t)cap.x[1]);
    } else {
        return false;
    }
    return true;
}
extern "C" void b3cm_handler(int id, Capture* capPtr) {
    Capture& cap = *capPtr;
    cap.retX = 0;
    cap.retD[0] = cap.retD[1] = cap.retD[2] = 0.0;
    if (!g_inClaim || g_inRecorder) {
        // Di luar claim / di dalam perekam: allocator/libc wajib
        // passthrough implementasi asli (alokasi adapter sendiri
        // sesudah setup, string log, g_out); sink lain tetap
        // no-op dengan retX=0 seperti sebelumnya.
        passthroughAllocLibc(id, cap);
        return;
    }
    RecGuard recGuard;
    const Sink& sink = g_sinks[id];
    int idx = g_sinkCount[id]++;
    Preset preset = presetAt(id, idx);
    int xidx = 0, sidx = 0, stackIdx = 0;
    uint64_t argsX[24] = {};
    float argsF[24] = {};
    std::string line = std::string(sink.label) + "[sink](";
    bool first = true;
    const char* spec =
        (g_side == 1 && sink.specRev && sink.specRev[0])
            ? sink.specRev
            : sink.spec;
    for (const char* sp = spec; *sp; ++sp) {
        if (!first) line += ",";
        first = false;
        int ai = (int)(sp - spec);
        switch (*sp) {
        case 'p': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += ptrTag((const void*)(uintptr_t)v);
            break;
        }
        case 'c': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += v ? ptrTag((const void*)(uintptr_t)v) : "null";
            break;
        }
        case 'b': { // batch61: buffer tulis caller
            // (stack/statis ms_line, identitas ptr tak
            // dibandingkan; isi ditulis sem readline
            // dan teramati lewat parsing berikutnya).
            // batch60 batch4 loaders asing di arg ini.
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += v ? "buf" : "null";
            break;
        }
        case 'i': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += num((int32_t)v);
            break;
        }
        // batch45: arg kecil (uint8/int8/bool/int16/
        // uint16 dari mangling h/a/c/b/s/t) dibandingkan
        // selebar tipenya. Spec 'i' lama membaca int32
        // penuh: byte atas register/stack sampah (caller
        // tak wajib membersihkan, AAPCS) -> logdiff palsu
        // (batch44 ReportCollision rev 862136320 vs orig
        // 0, ProcessColModels bool sampah dua sisi).
        case 'y':   // uint8
        case 'o': { // bool
            uint64_t v = capX(cap, xidx++, stackIdx) & 0xFF;
            argsX[ai] = v;
            line += num((long long)v);
            break;
        }
        case 'z': { // int8
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = (uint64_t)(int64_t)(int8_t)v;
            line += num((long long)(int8_t)v);
            break;
        }
        case 'h': { // int16
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = (uint64_t)(int64_t)(int16_t)v;
            line += num((long long)(int16_t)v);
            break;
        }
        case 't': { // uint16
            uint64_t v = capX(cap, xidx++, stackIdx) & 0xFFFF;
            argsX[ai] = v;
            line += num((long long)v);
            break;
        }
        case 's': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += strTag((const char*)(uintptr_t)v);
            break;
        }
        case 'f': {
            float v = capFloat(cap, sidx++, stackIdx);
            argsF[ai] = v;
            line += fbits(v);
            break;
        }
        case 'v': {
            float v[3];
            for (int k = 0; k < 3; ++k)
                v[k] = capFloat(cap, sidx++, stackIdx);
            argsF[ai] = v[0];
            line += vecTag(v);
            break;
        }
        case 'V': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += v ? vecTag((const float*)(uintptr_t)v) : "null";
            break;
        }
        case 'm': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += matTag((const void*)(uintptr_t)v);
            break;
        }
        case 'n': { // RwMatrixTag 0x40 (batch65)
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += rwMatTag((const void*)(uintptr_t)v);
            break;
        }
        case 'r': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += v ? fbits(*(const float*)(uintptr_t)v) : "null";
            break;
        }
        case 'q': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += v ? num(*(const int32_t*)(uintptr_t)v) : "null";
            break;
        }
        case 'R': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            if (v) {
                const float* f = (const float*)(uintptr_t)v;
                line += "rect(" + fbits(f[0]) + "," + fbits(f[1]) +
                        "," + fbits(f[2]) + "," + fbits(f[3]) + ")";
            } else line += "null";
            break;
        }
        case 'C': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            if (v) {
                const unsigned char* c =
                    (const unsigned char*)(uintptr_t)v;
                line += "rgba(" + num(c[0]) + "," + num(c[1]) + "," +
                        num(c[2]) + "," + num(c[3]) + ")";
            } else line += "null";
            break;
        }
        case 'l': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += num((long long)v);
            break;
        }
        case '2': {
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            if (v) {
                const float* f = (const float*)(uintptr_t)v;
                line += "vec2(" + fbits(f[0]) + "," + fbits(f[1]) + ")";
            } else line += "null";
            break;
        }
        case 'w': {
            float a = capFloat(cap, sidx++, stackIdx);
            float b = capFloat(cap, sidx++, stackIdx);
            argsF[ai] = a;
            line += "vec2(" + fbits(a) + "," + fbits(b) + ")";
            break;
        }
        default: line += "?"; break;
        }
    }
    // Semantik tulis perekam (dinyatakan di header).
    std::string sem = sink.sem;
    auto argPtr = [&](int ai) {
        return (void*)(uintptr_t)argsX[ai];
    };
    if (sem == "loadline") {
        const char* l =
            g_lineIdx < g_lines.size() ? g_lines[g_lineIdx] : nullptr;
        ++g_lineIdx;
        // batch55: LoadLine asli mengembalikan buffer
        // statis ms_line yang BISA ditulis caller
        // (strtok di LoadPathSplines, memcpy line+5 di
        // LoadLevel). Preset lama mengembalikan pointer
        // literal g_lines di .rodata -> strtok menulis
        // separator = crash sig11 kedua sisi sesudah
        // LoadLine "0 0 0 1" (batch54 playercam).
        // Salin ke buffer writable perekam (ditimpa
        // tiap panggilan, seperti ms_line).
        static char lineBuf[1024];
        if (l) {
            std::strncpy(lineBuf, l, sizeof(lineBuf) - 1);
            lineBuf[sizeof(lineBuf) - 1] = '\0';
            preset.str = lineBuf;
        } else {
            preset.str = nullptr;
        }
    } else if (sem == "alloc") {
        size_t sz = (size_t)argsX[0];
        size_t off = (g_allocOff + 15) & ~size_t(15);
        if (off + sz > kFabSize) off = 0;
        g_allocOff = off + sz;
        preset.fab = 23;
        preset.fabOff = off;
        line += ",allocOff=" + num((long long)off);
    } else if (sem == "allocmat") {
        if (argsX[0])
            at<void*>(argPtr(0), 0x18) = fab(9);
    } else if (sem == "updatemat") {
        float* mat = (float*)argPtr(1);
        const float* tr = (const float*)argPtr(0);
        if (mat && tr) {
            std::memset(mat, 0, 0x50);
            mat[0] = mat[5] = mat[10] = 1.0f;
            mat[12] = tr[0]; mat[13] = tr[1]; mat[14] = tr[2];
        }
    } else if (sem == "matassign") {
        if (argsX[0] && argsX[1])
            std::memcpy(argPtr(0), argPtr(1), 0x50);
    } else if (sem == "cross") {
        const float* a = (const float*)argPtr(0);
        const float* b = (const float*)argPtr(1);
        if (a && b) {
            preset.vec[0] = a[1] * b[2] - a[2] * b[1];
            preset.vec[1] = a[2] * b[0] - a[0] * b[2];
            preset.vec[2] = a[0] * b[1] - a[1] * b[0];
        }
    } else if (sem == "mul33" || sem == "mulmatvec") {
        const float* m = (const float*)argPtr(0);
        const float* v = (const float*)argPtr(1);
        if (m && v) {
            preset.vec[0] = m[0] * v[0] + m[4] * v[1] + m[8] * v[2];
            preset.vec[1] = m[1] * v[0] + m[5] * v[1] + m[9] * v[2];
            preset.vec[2] = m[2] * v[0] + m[6] * v[1] + m[10] * v[2];
            if (sem == "mulmatvec") {
                preset.vec[0] += m[12];
                preset.vec[1] += m[13];
                preset.vec[2] += m[14];
            }
        }
    } else if (sem == "mulmatmat") {
        const float* a = (const float*)argPtr(0);
        const float* b = (const float*)argPtr(1);
        float* o = (float*)(uintptr_t)cap.sret;
        if (a && b && o) {
            float r[16] = {};
            for (int col = 0; col < 3; ++col)
                for (int row = 0; row < 3; ++row)
                    r[col * 4 + row] =
                        a[0 * 4 + row] * b[col * 4 + 0] +
                        a[1 * 4 + row] * b[col * 4 + 1] +
                        a[2 * 4 + row] * b[col * 4 + 2];
            r[12] = a[0] * b[12] + a[4] * b[13] + a[8] * b[14] + a[12];
            r[13] = a[1] * b[12] + a[5] * b[13] + a[9] * b[14] + a[13];
            r[14] = a[2] * b[12] + a[6] * b[13] + a[10] * b[14] + a[14];
            std::memcpy(o, r, 0x40);
            // batch55: ekor CMatrix 0x40..0x50 =
            // m_pRwMat null + m_owner 0 (operator*
            // asli), bukan sampah stack temp.
            std::memset(o + 16, 0, 0x10);
            line += ",sret=" + matTag(o);
        }
    } else if (sem == "normalise") {
        float* v = (float*)argPtr(0);
        if (v) {
            float mag = std::sqrt(v[0] * v[0] + v[1] * v[1] +
                                  v[2] * v[2]);
            preset.f = mag;
            if (mag > 0.0f) {
                v[0] /= mag; v[1] /= mag; v[2] /= mag;
            } else {
                v[0] = 1.0f;
            }
        }
    } else if (sem == "settrans") {
        float* m = (float*)argPtr(0);
        if (m) {
            // batch48: SetTranslate orig = identitas
            // 3x3 + translate (Matrix.cpp); handler lama
            // hanya translate -> rotasi sampah stack
            // pada matriks temp TestSphere (world mat hash).
            std::memset(m, 0, 0x40);
            m[0] = m[5] = m[10] = 1.0f;
            m[12] = argsF[1]; m[13] = argsF[2]; m[14] = argsF[3];
        }
    } else if (sem == "resetorient") {
        float* m = (float*)argPtr(0);
        if (m) {
            float t[3] = {m[12], m[13], m[14]};
            std::memset(m, 0, 0x40);
            m[0] = m[5] = m[10] = 1.0f;
            m[12] = t[0]; m[13] = t[1]; m[14] = t[2];
        }
    } else if (sem == "rotx" || sem == "rotz") {
        float* m = (float*)argPtr(0);
        if (m) {
            float c = std::cos(argsF[1]), s = std::sin(argsF[1]);
            float t[3] = {m[12], m[13], m[14]};
            std::memset(m, 0, 0x40);
            if (sem == "rotx") {
                m[0] = 1.0f; m[5] = c; m[6] = s; m[9] = -s;
                m[10] = c;
            } else {
                m[0] = c; m[1] = s; m[4] = -s; m[5] = c;
                m[10] = 1.0f;
            }
            m[12] = t[0]; m[13] = t[1]; m[14] = t[2];
        }
    } else if (sem == "rasterfmt") {
        for (int k = 0; k < 4; ++k)
            if (argsX[2 + k])
                *(int32_t*)(uintptr_t)argsX[2 + k] =
                    g_rasterPreset[k];
    } else if (sem == "genlights") {
        if (argsX[1])
            *(float*)(uintptr_t)argsX[1] = g_genLightWrite;
    } else if (sem == "posrel") {
        if (g_posRelWrite && argsX[0])
            std::memcpy(argPtr(0), g_posRelVec, 12);
    } else if (sem == "xformpts") {
        float* outp = (float*)argPtr(0);
        const float* inp = (const float*)argPtr(1);
        int n = (int32_t)argsX[2];
        const float* m = (const float*)argPtr(3);
        if (outp && inp && m && n > 0 && n <= 64) {
            std::vector<float> tmp(inp, inp + n * 3);
            for (int i = 0; i < n; ++i) {
                float x = tmp[i * 3], y = tmp[i * 3 + 1],
                      z = tmp[i * 3 + 2];
                outp[i * 3] =
                    m[0] * x + m[4] * y + m[8] * z + m[12];
                outp[i * 3 + 1] =
                    m[1] * x + m[5] * y + m[9] * z + m[13];
                outp[i * 3 + 2] =
                    m[2] * x + m[6] * y + m[10] * z + m[14];
            }
            line += ",pts=" + vecTag(outp);
        }

    } else if (sem == "ctorzero") {
        if (argsX[0]) {
            std::memset(argPtr(0), 0, 0x180);
            *reinterpret_cast<void**>(argPtr(0)) = g_vtbl;
        }
    } else if (sem == "readline" || sem == "readbytes") {
        char* buf = (char*)argPtr(1);
        int capn = (int32_t)argsX[2];
        const char* l = g_lineIdx < g_lines.size() ? g_lines[g_lineIdx] : nullptr;
        ++g_lineIdx;
        if (buf && capn > 0) {
            if (l) {
                size_t n = std::strlen(l);
                if ((int)n >= capn) n = (size_t)capn - 1;
                std::memcpy(buf, l, n);
                buf[n] = 0;
                preset.i = (long long)n;
            } else { buf[0] = 0; preset.i = 0; }
        }
    } else if (sem == "osfileread") {
        unsigned char* buf = (unsigned char*)argPtr(1);
        int n = (int32_t)argsX[2];
        if (buf && n == 4) {
            int32_t count = 3;
            std::memcpy(buf, &count, 4);
        } else if (buf && n >= 0x20) {
            std::memset(buf, 0, (size_t)n);
            const char* names[3] = {"modela.dff", "texb.txd", "colc.col"};
            int entries = n / 0x20;
            for (int i = 0; i < entries && i < 3; ++i) {
                unsigned char* e = buf + i * 0x20;
                uint32_t posn = (uint32_t)(10 + i), size = 4;
                std::memcpy(e, &posn, 4);
                std::memcpy(e + 4, &size, 4);
                std::strncpy((char*)e + 8, names[i], 15);
            }
        }
        preset.i = n;
    } else if (sem == "getmodelinfo" || sem == "getmodelinfo2") {
        if (sem == "getmodelinfo" && argsX[1])
            *(int32_t*)(uintptr_t)argsX[1] = g_modelPresetId;
        preset.fab = g_modelPresetFab;
        preset.fabOff = 0;
    } else if (sem == "getentry") {
        // batch60: indeks arg salah sejak awal -- spec
        // "ppps" = this,&info,&model,name, jadi fab ke
        // argsX[1] dan id ke argsX[2]. Lama menulis fab
        // ke *this (gModelInfoAccelerator) dan 400 ke
        // modelInfo, model tak terisi (batch59 loaders
        // logdiff GetEntry orig 127 vs rev -1 + state
        // ms_aInfoForModel beda).
        if (argsX[1]) *(void**)(uintptr_t)argsX[1] = fab(g_modelPresetFab);
        if (argsX[2]) *(int32_t*)(uintptr_t)argsX[2] = g_modelPresetId;
    } else if (sem == "colmodels" || sem == "spherebox") {
        int cpIdx = sem == "colmodels" ? 4 : 2;
        float* cp = (float*)argPtr(cpIdx);
        if (cp) {
            std::memset(cp, 0, 0x2C); // batch60: CColPoint 0x2C, 0x40 overflow stack caller
            cp[0] = 1.0f; cp[1] = 2.0f; cp[2] = 3.0f;
            cp[4] = -1.0f; cp[10] = 0.5f;
            ((unsigned char*)cp)[0x20] = 1;
            ((unsigned char*)cp)[0x23] = 2;
        }
        if (sem == "colmodels" && argsX[6])
            *(float*)(uintptr_t)argsX[6] = 0.5f;
        preset.i = g_colPresetCount;
    } else if (sem == "vertline") {
        float* cp = (float*)argPtr(2);
        if (cp) {
            std::memset(cp, 0, 0x2C); // batch60: CColPoint 0x2C, 0x40 overflow stack caller
            cp[0] = 1.0f; cp[1] = 2.0f; cp[2] = 3.0f;
            cp[6] = 1.0f; cp[10] = 0.5f;
            ((unsigned char*)cp)[0x20] = 1;
        }
        if (argsX[3]) *(void**)(uintptr_t)argsX[3] = fab(1);
        preset.i = g_colPresetCount;
    } else if (sem == "waterlevel") {
        if (argsX[3]) *(float*)(uintptr_t)argsX[3] = g_waterPreset;
        preset.i = g_waterPreset > -50.0f ? 1 : 0;
    } else if (sem == "windmod") {
        if (argsX[1]) *(float*)(uintptr_t)argsX[1] = g_windPreset;
        if (argsX[2]) *(float*)(uintptr_t)argsX[2] = g_windPreset * 2.0f;
    } else if (sem == "matcopy" || sem == "matcopy2") {
        if (argsX[0] && argsX[1]) std::memcpy(argPtr(1), argPtr(0), 0x50);
    } else if (sem == "updatemat2") {
        float* mat = (float*)argPtr(1);
        const float* tr = (const float*)argPtr(0);
        if (mat && tr) {
            std::memset(mat, 0, 0x50);
            mat[0] = mat[5] = mat[10] = 1.0f;
            mat[12] = tr[0]; mat[13] = tr[1]; mat[14] = tr[2];
        }
    } else if (sem == "mul33r") {
        const float* v = (const float*)argPtr(0);
        const float* m = (const float*)argPtr(1);
        if (m && v) {
            preset.vec[0] = m[0] * v[0] + m[1] * v[1] + m[2] * v[2];
            preset.vec[1] = m[4] * v[0] + m[5] * v[1] + m[6] * v[2];
            preset.vec[2] = m[8] * v[0] + m[9] * v[1] + m[10] * v[2];
        }
    } else if (sem == "invert" || sem == "invertst") {
        if (argsX[0] && argsX[1]) {
            float* o = (float*)argPtr(1);
            const float* a = (const float*)argPtr(0);
            std::memset(o, 0, sem == "invert" ? 0x50 : 0x10);
            if (sem == "invert") {
                o[0] = o[5] = o[10] = 1.0f;
                o[12] = -a[12]; o[13] = -a[13]; o[14] = -a[14];
            } else {
                o[0] = -a[0]; o[1] = -a[1]; o[2] = -a[2]; o[3] = -a[3];
            }
        }
    } else if (sem == "transformpoint") {
        float* o = (float*)argPtr(0);
        const float* tr = (const float*)argPtr(1);
        const float* v = (const float*)argPtr(2);
        if (o && tr && v) { o[0] = v[0] + tr[0]; o[1] = v[1] + tr[1]; o[2] = v[2] + tr[2]; }
    } else if (sem == "transformvectors" || sem == "transformvectorsm") {
        float* o = (float*)argPtr(0);
        int n = (int32_t)argsX[1];
        const float* v = (const float*)argPtr(3);
        if (o && v && n > 0 && n <= 16) std::memcpy(o, v, (size_t)n * 12);
    } else if (sem == "boundcentre") {
        float* o = (float*)argPtr(1);
        if (o) { o[0] = 1.0f; o[1] = 2.0f; o[2] = 3.0f; }
    } else if (sem == "nearestdoor") {
        float* o = (float*)argPtr(2);
        if (o) { o[0] = 4.0f; o[1] = 5.0f; o[2] = 6.0f; }
        if (argsX[3]) *(int32_t*)(uintptr_t)argsX[3] = 2;
        preset.i = 1;
    } else if (sem == "nameanddamage") {
        char* o = (char*)argPtr(1);
        if (o) std::strcpy(o, "modela");
        if (argsX[2]) *(unsigned char*)(uintptr_t)argsX[2] = 1;
    } else if (sem == "atanxy") {
        preset.f = std::atan2(argsF[1], argsF[0]);
    } else if (sem == "limitangle") {
        float a = argsF[0];
        while (a > 3.14159265f) a -= 6.2831853f;
        while (a < -3.14159265f) a += 6.2831853f;
        preset.f = a;
    } else if (sem == "setrotate" || sem == "setrotatez") {
        float* m = (float*)argPtr(0);
        if (m) {
            float t[3] = {m[12], m[13], m[14]};
            std::memset(m, 0, 0x40);
            m[0] = m[5] = m[10] = 1.0f;
            if (sem == "setrotatez") {
                float c = std::cos(argsF[1]), s = std::sin(argsF[1]);
                m[0] = c; m[1] = s; m[4] = -s; m[5] = c;
            }
            m[12] = t[0]; m[13] = t[1]; m[14] = t[2];
        }
    } else if (sem == "qsortnoop") {
        // comparator tidak dijalankan; urutan dibiarkan.
    } else if (sem == "scanworld") {
        const float* poly = (const float*)argPtr(0);
        int n = (int32_t)argsX[1];
        if (poly && n > 0 && n <= 8) {
            line += ",poly=[";
            for (int i = 0; i < n * 2; ++i) {
                if (i) line += ";";
                line += fbits(poly[i]);
            }
            line += "]";
        }
    }
    // Nilai kembali preset.
    if (sink.ret == 'P') {
        cap.retX = preset.fab >= 0
                       ? (uint64_t)(uintptr_t)(fab(preset.fab) +
                                               preset.fabOff)
                       : (uint64_t)preset.i;
        line += ",ret=" + ptrTag((const void*)(uintptr_t)cap.retX);
    } else if (sink.ret == 'S') {
        cap.retX = (uint64_t)(uintptr_t)preset.str;
        line += ",ret=" + strTag(preset.str);
    } else if (sink.ret == 'F') {
        setRetFloat(cap, 0, preset.f);
        line += ",ret=" + fbits(preset.f);
    } else if (sink.ret == 'V') {
        for (int k = 0; k < 3; ++k) setRetFloat(cap, k, preset.vec[k]);
        line += ",ret=" + vecTag(preset.vec);
    } else if (sink.ret == 'A') {
        cap.retX = argsX[0];
        line += ",ret=" + ptrTag((const void*)(uintptr_t)cap.retX);
    } else if (sink.ret == 'M') {
        cap.retX = cap.sret;
        line += ",ret=" + ptrTag((const void*)(uintptr_t)cap.retX);
    } else {
        cap.retX = (uint64_t)preset.i;
        line += ",ret=" + num((long long)(int32_t)preset.i);
    }
    line += ")";
    out(line);
    if (sem == "scanworld" && argsX[2]) {
        auto cb = (void (*)(int, int))(uintptr_t)argsX[2];
        for (auto& coord : g_scanCoords) {
            g_inRecorder = true;
            out("callback-literal(" + num(coord.first) + "," +
                num(coord.second) + ")");
            g_inRecorder = false;
            cb(coord.first, coord.second);
        }
        g_inRecorder = true;  // pulihkan guard perekam
    }
    if (g_hook && !g_hookDone && g_hookLabel &&
        (std::strcmp(sink.label, g_hookLabel) == 0 ||
         std::strcmp(sink.mangled, g_hookLabel) == 0) &&
        idx + 1 == g_hookAt) {
        g_hookDone = true;
        bool savedClaim = g_inClaim, savedRec = g_inRecorder;
        out(std::string("mutasi/reentransi@") + sink.label);
        auto hook = g_hook;
        g_inRecorder = false;
        hook();
        g_inClaim = savedClaim;
        g_inRecorder = savedRec;
    }
}

} // namespace b3cm
namespace b3cm {

// Trampolin per sink: tangkap register + stack + x8
// (sret), panggil handler, kembalikan x0/d0-d2.
#define B3_REC(N)                                                      \
    extern "C" void b3cm_rec_##N();                                    \
    asm(".text\n"                                                      \
        ".globl b3cm_rec_" #N "\n"                                     \
        "b3cm_rec_" #N ":\n"                                           \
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
        "str x8, [sp, #232]\n"                                         \
        "mov w0, #" #N "\n"                                            \
        "mov x1, sp\n"                                                 \
        "bl b3cm_handler\n"                                            \
        "ldr x0, [sp, #192]\n"                                         \
        "ldp d0, d1, [sp, #200]\n"                                     \
        "ldr d2, [sp, #216]\n"                                         \
        "ldr x30, [sp, #224]\n"                                        \
        "add sp, sp, #288\n"                                           \
        "ret\n")
B3_REC(0);
B3_REC(1);
B3_REC(2);
B3_REC(3);
B3_REC(4);
B3_REC(5);
B3_REC(6);
B3_REC(7);
B3_REC(8);
B3_REC(9);
B3_REC(10);
B3_REC(11);
B3_REC(12);
B3_REC(13);
B3_REC(14);
B3_REC(15);
B3_REC(16);
B3_REC(17);
B3_REC(18);
B3_REC(19);
B3_REC(20);
B3_REC(21);
B3_REC(22);
B3_REC(23);
B3_REC(24);
B3_REC(25);
B3_REC(26);
B3_REC(27);
B3_REC(28);
B3_REC(29);
B3_REC(30);
B3_REC(31);
B3_REC(32);
B3_REC(33);
B3_REC(34);
B3_REC(35);
B3_REC(36);
B3_REC(37);
B3_REC(38);
B3_REC(39);
B3_REC(40);
B3_REC(41);
B3_REC(42);
B3_REC(43);
B3_REC(44);
B3_REC(45);
B3_REC(46);
B3_REC(47);
B3_REC(48);
B3_REC(49);
B3_REC(50);
B3_REC(51);
B3_REC(52);
B3_REC(53);
B3_REC(54);
B3_REC(55);
B3_REC(56);
B3_REC(57);
B3_REC(58);
B3_REC(59);
B3_REC(60);
B3_REC(61);
B3_REC(62);
B3_REC(63);
B3_REC(64);
B3_REC(65);
B3_REC(66);
B3_REC(67);
B3_REC(68);
B3_REC(69);
B3_REC(70);
B3_REC(71);
B3_REC(72);
B3_REC(73);
B3_REC(74);
B3_REC(75);
B3_REC(76);
B3_REC(77);
B3_REC(78);
B3_REC(79);
B3_REC(80);
B3_REC(81);
B3_REC(82);
B3_REC(83);
B3_REC(84);
B3_REC(85);
B3_REC(86);
B3_REC(87);
B3_REC(88);
B3_REC(89);
B3_REC(90);
B3_REC(91);
B3_REC(92);
B3_REC(93);
B3_REC(94);
B3_REC(95);
B3_REC(96);
B3_REC(97);
B3_REC(98);
B3_REC(99);
B3_REC(100);
B3_REC(101);
B3_REC(102);
B3_REC(103);
B3_REC(104);
B3_REC(105);
B3_REC(106);
B3_REC(107);
B3_REC(108);
B3_REC(109);
B3_REC(110);
B3_REC(111);
B3_REC(112);
B3_REC(113);
B3_REC(114);
B3_REC(115);
B3_REC(116);
B3_REC(117);
B3_REC(118);
B3_REC(119);
B3_REC(120);
B3_REC(121);
B3_REC(122);
B3_REC(123);
B3_REC(124);
B3_REC(125);
B3_REC(126);
B3_REC(127);
B3_REC(128);
B3_REC(129);
B3_REC(130);
B3_REC(131);
B3_REC(132);
B3_REC(133);
B3_REC(134);
B3_REC(135);
B3_REC(136);
B3_REC(137);
B3_REC(138);
B3_REC(139);
B3_REC(140);
B3_REC(141);
B3_REC(142);
B3_REC(143);
B3_REC(144);
B3_REC(145);
B3_REC(146);
B3_REC(147);
B3_REC(148);
B3_REC(149);
B3_REC(150);
B3_REC(151);
B3_REC(152);
B3_REC(153);
B3_REC(154);
B3_REC(155);
B3_REC(156);
B3_REC(157);
B3_REC(158);
B3_REC(159);
B3_REC(160);
B3_REC(161);
B3_REC(162);
B3_REC(163);
B3_REC(164);
B3_REC(165);
B3_REC(166);
B3_REC(167);
B3_REC(168);
B3_REC(169);
B3_REC(170);
B3_REC(171);
B3_REC(172);
B3_REC(173);
B3_REC(174);
B3_REC(175);
B3_REC(176);
B3_REC(177);
B3_REC(178);
B3_REC(179);
B3_REC(180);
B3_REC(181);
B3_REC(182);
B3_REC(183);
B3_REC(184);
B3_REC(185);
B3_REC(186);
B3_REC(187);
B3_REC(188);
B3_REC(189);
B3_REC(190);
B3_REC(191);
B3_REC(192);
B3_REC(193);
B3_REC(194);
B3_REC(195);
B3_REC(196);
B3_REC(197);
B3_REC(198);
B3_REC(199);
B3_REC(200);
B3_REC(201);
B3_REC(202);
B3_REC(203);
B3_REC(204);
B3_REC(205);
B3_REC(206);
B3_REC(207);
B3_REC(208);
B3_REC(209);
B3_REC(210);
B3_REC(211);
B3_REC(212);
B3_REC(213);
B3_REC(214);
B3_REC(215);
B3_REC(216);
B3_REC(217);
B3_REC(218);
B3_REC(219);
B3_REC(220);
B3_REC(221);
B3_REC(222);
B3_REC(223);
B3_REC(224);
B3_REC(225);
B3_REC(226);
B3_REC(227);
B3_REC(228);
B3_REC(229);
B3_REC(230);
B3_REC(231);
B3_REC(232);
B3_REC(233);
B3_REC(234);
B3_REC(235);
B3_REC(236);
B3_REC(237);
B3_REC(238);
B3_REC(239);
B3_REC(240);
B3_REC(241);
B3_REC(242);
B3_REC(243);
B3_REC(244);
B3_REC(245);
B3_REC(246);
B3_REC(247);
B3_REC(248);
B3_REC(249);
B3_REC(250);
B3_REC(251);
B3_REC(252);
B3_REC(253);
B3_REC(254);
B3_REC(255);
B3_REC(256);
B3_REC(257);
B3_REC(258);
B3_REC(259);
B3_REC(260);
B3_REC(261);
B3_REC(262);
B3_REC(263);
B3_REC(264);
B3_REC(265);
B3_REC(266);
void* g_recFn[kNumSinks] = {
    (void*)&b3cm_rec_0,
    (void*)&b3cm_rec_1,
    (void*)&b3cm_rec_2,
    (void*)&b3cm_rec_3,
    (void*)&b3cm_rec_4,
    (void*)&b3cm_rec_5,
    (void*)&b3cm_rec_6,
    (void*)&b3cm_rec_7,
    (void*)&b3cm_rec_8,
    (void*)&b3cm_rec_9,
    (void*)&b3cm_rec_10,
    (void*)&b3cm_rec_11,
    (void*)&b3cm_rec_12,
    (void*)&b3cm_rec_13,
    (void*)&b3cm_rec_14,
    (void*)&b3cm_rec_15,
    (void*)&b3cm_rec_16,
    (void*)&b3cm_rec_17,
    (void*)&b3cm_rec_18,
    (void*)&b3cm_rec_19,
    (void*)&b3cm_rec_20,
    (void*)&b3cm_rec_21,
    (void*)&b3cm_rec_22,
    (void*)&b3cm_rec_23,
    (void*)&b3cm_rec_24,
    (void*)&b3cm_rec_25,
    (void*)&b3cm_rec_26,
    (void*)&b3cm_rec_27,
    (void*)&b3cm_rec_28,
    (void*)&b3cm_rec_29,
    (void*)&b3cm_rec_30,
    (void*)&b3cm_rec_31,
    (void*)&b3cm_rec_32,
    (void*)&b3cm_rec_33,
    (void*)&b3cm_rec_34,
    (void*)&b3cm_rec_35,
    (void*)&b3cm_rec_36,
    (void*)&b3cm_rec_37,
    (void*)&b3cm_rec_38,
    (void*)&b3cm_rec_39,
    (void*)&b3cm_rec_40,
    (void*)&b3cm_rec_41,
    (void*)&b3cm_rec_42,
    (void*)&b3cm_rec_43,
    (void*)&b3cm_rec_44,
    (void*)&b3cm_rec_45,
    (void*)&b3cm_rec_46,
    (void*)&b3cm_rec_47,
    (void*)&b3cm_rec_48,
    (void*)&b3cm_rec_49,
    (void*)&b3cm_rec_50,
    (void*)&b3cm_rec_51,
    (void*)&b3cm_rec_52,
    (void*)&b3cm_rec_53,
    (void*)&b3cm_rec_54,
    (void*)&b3cm_rec_55,
    (void*)&b3cm_rec_56,
    (void*)&b3cm_rec_57,
    (void*)&b3cm_rec_58,
    (void*)&b3cm_rec_59,
    (void*)&b3cm_rec_60,
    (void*)&b3cm_rec_61,
    (void*)&b3cm_rec_62,
    (void*)&b3cm_rec_63,
    (void*)&b3cm_rec_64,
    (void*)&b3cm_rec_65,
    (void*)&b3cm_rec_66,
    (void*)&b3cm_rec_67,
    (void*)&b3cm_rec_68,
    (void*)&b3cm_rec_69,
    (void*)&b3cm_rec_70,
    (void*)&b3cm_rec_71,
    (void*)&b3cm_rec_72,
    (void*)&b3cm_rec_73,
    (void*)&b3cm_rec_74,
    (void*)&b3cm_rec_75,
    (void*)&b3cm_rec_76,
    (void*)&b3cm_rec_77,
    (void*)&b3cm_rec_78,
    (void*)&b3cm_rec_79,
    (void*)&b3cm_rec_80,
    (void*)&b3cm_rec_81,
    (void*)&b3cm_rec_82,
    (void*)&b3cm_rec_83,
    (void*)&b3cm_rec_84,
    (void*)&b3cm_rec_85,
    (void*)&b3cm_rec_86,
    (void*)&b3cm_rec_87,
    (void*)&b3cm_rec_88,
    (void*)&b3cm_rec_89,
    (void*)&b3cm_rec_90,
    (void*)&b3cm_rec_91,
    (void*)&b3cm_rec_92,
    (void*)&b3cm_rec_93,
    (void*)&b3cm_rec_94,
    (void*)&b3cm_rec_95,
    (void*)&b3cm_rec_96,
    (void*)&b3cm_rec_97,
    (void*)&b3cm_rec_98,
    (void*)&b3cm_rec_99,
    (void*)&b3cm_rec_100,
    (void*)&b3cm_rec_101,
    (void*)&b3cm_rec_102,
    (void*)&b3cm_rec_103,
    (void*)&b3cm_rec_104,
    (void*)&b3cm_rec_105,
    (void*)&b3cm_rec_106,
    (void*)&b3cm_rec_107,
    (void*)&b3cm_rec_108,
    (void*)&b3cm_rec_109,
    (void*)&b3cm_rec_110,
    (void*)&b3cm_rec_111,
    (void*)&b3cm_rec_112,
    (void*)&b3cm_rec_113,
    (void*)&b3cm_rec_114,
    (void*)&b3cm_rec_115,
    (void*)&b3cm_rec_116,
    (void*)&b3cm_rec_117,
    (void*)&b3cm_rec_118,
    (void*)&b3cm_rec_119,
    (void*)&b3cm_rec_120,
    (void*)&b3cm_rec_121,
    (void*)&b3cm_rec_122,
    (void*)&b3cm_rec_123,
    (void*)&b3cm_rec_124,
    (void*)&b3cm_rec_125,
    (void*)&b3cm_rec_126,
    (void*)&b3cm_rec_127,
    (void*)&b3cm_rec_128,
    (void*)&b3cm_rec_129,
    (void*)&b3cm_rec_130,
    (void*)&b3cm_rec_131,
    (void*)&b3cm_rec_132,
    (void*)&b3cm_rec_133,
    (void*)&b3cm_rec_134,
    (void*)&b3cm_rec_135,
    (void*)&b3cm_rec_136,
    (void*)&b3cm_rec_137,
    (void*)&b3cm_rec_138,
    (void*)&b3cm_rec_139,
    (void*)&b3cm_rec_140,
    (void*)&b3cm_rec_141,
    (void*)&b3cm_rec_142,
    (void*)&b3cm_rec_143,
    (void*)&b3cm_rec_144,
    (void*)&b3cm_rec_145,
    (void*)&b3cm_rec_146,
    (void*)&b3cm_rec_147,
    (void*)&b3cm_rec_148,
    (void*)&b3cm_rec_149,
    (void*)&b3cm_rec_150,
    (void*)&b3cm_rec_151,
    (void*)&b3cm_rec_152,
    (void*)&b3cm_rec_153,
    (void*)&b3cm_rec_154,
    (void*)&b3cm_rec_155,
    (void*)&b3cm_rec_156,
    (void*)&b3cm_rec_157,
    (void*)&b3cm_rec_158,
    (void*)&b3cm_rec_159,
    (void*)&b3cm_rec_160,
    (void*)&b3cm_rec_161,
    (void*)&b3cm_rec_162,
    (void*)&b3cm_rec_163,
    (void*)&b3cm_rec_164,
    (void*)&b3cm_rec_165,
    (void*)&b3cm_rec_166,
    (void*)&b3cm_rec_167,
    (void*)&b3cm_rec_168,
    (void*)&b3cm_rec_169,
    (void*)&b3cm_rec_170,
    (void*)&b3cm_rec_171,
    (void*)&b3cm_rec_172,
    (void*)&b3cm_rec_173,
    (void*)&b3cm_rec_174,
    (void*)&b3cm_rec_175,
    (void*)&b3cm_rec_176,
    (void*)&b3cm_rec_177,
    (void*)&b3cm_rec_178,
    (void*)&b3cm_rec_179,
    (void*)&b3cm_rec_180,
    (void*)&b3cm_rec_181,
    (void*)&b3cm_rec_182,
    (void*)&b3cm_rec_183,
    (void*)&b3cm_rec_184,
    (void*)&b3cm_rec_185,
    (void*)&b3cm_rec_186,
    (void*)&b3cm_rec_187,
    (void*)&b3cm_rec_188,
    (void*)&b3cm_rec_189,
    (void*)&b3cm_rec_190,
    (void*)&b3cm_rec_191,
    (void*)&b3cm_rec_192,
    (void*)&b3cm_rec_193,
    (void*)&b3cm_rec_194,
    (void*)&b3cm_rec_195,
    (void*)&b3cm_rec_196,
    (void*)&b3cm_rec_197,
    (void*)&b3cm_rec_198,
    (void*)&b3cm_rec_199,
    (void*)&b3cm_rec_200,
    (void*)&b3cm_rec_201,
    (void*)&b3cm_rec_202,
    (void*)&b3cm_rec_203,
    (void*)&b3cm_rec_204,
    (void*)&b3cm_rec_205,
    (void*)&b3cm_rec_206,
    (void*)&b3cm_rec_207,
    (void*)&b3cm_rec_208,
    (void*)&b3cm_rec_209,
    (void*)&b3cm_rec_210,
    (void*)&b3cm_rec_211,
    (void*)&b3cm_rec_212,
    (void*)&b3cm_rec_213,
    (void*)&b3cm_rec_214,
    (void*)&b3cm_rec_215,
    (void*)&b3cm_rec_216,
    (void*)&b3cm_rec_217,
    (void*)&b3cm_rec_218,
    (void*)&b3cm_rec_219,
    (void*)&b3cm_rec_220,
    (void*)&b3cm_rec_221,
    (void*)&b3cm_rec_222,
    (void*)&b3cm_rec_223,
    (void*)&b3cm_rec_224,
    (void*)&b3cm_rec_225,
    (void*)&b3cm_rec_226,
    (void*)&b3cm_rec_227,
    (void*)&b3cm_rec_228,
    (void*)&b3cm_rec_229,
    (void*)&b3cm_rec_230,
    (void*)&b3cm_rec_231,
    (void*)&b3cm_rec_232,
    (void*)&b3cm_rec_233,
    (void*)&b3cm_rec_234,
    (void*)&b3cm_rec_235,
    (void*)&b3cm_rec_236,
    (void*)&b3cm_rec_237,
    (void*)&b3cm_rec_238,
    (void*)&b3cm_rec_239,
    (void*)&b3cm_rec_240,
    (void*)&b3cm_rec_241,
    (void*)&b3cm_rec_242,
    (void*)&b3cm_rec_243,
    (void*)&b3cm_rec_244,
    (void*)&b3cm_rec_245,
    (void*)&b3cm_rec_246,
    (void*)&b3cm_rec_247,
    (void*)&b3cm_rec_248,
    (void*)&b3cm_rec_249,
    (void*)&b3cm_rec_250,
    (void*)&b3cm_rec_251,
    (void*)&b3cm_rec_252,
    (void*)&b3cm_rec_253,
    (void*)&b3cm_rec_254,
    (void*)&b3cm_rec_255,
    (void*)&b3cm_rec_256,
    (void*)&b3cm_rec_257,
    (void*)&b3cm_rec_258,
    (void*)&b3cm_rec_259,
    (void*)&b3cm_rec_260,
    (void*)&b3cm_rec_261,
    (void*)&b3cm_rec_262,
    (void*)&b3cm_rec_263,
    (void*)&b3cm_rec_264,
    (void*)&b3cm_rec_265,
    (void*)&b3cm_rec_266,
};

// ------------------------------------------------------------ virtual
std::vector<Preset> g_virtPreset[64];
int g_virtCount[64] = {};
std::string g_virtSpec[64];
void virtPreset(int slot, std::initializer_list<Preset> ps) {
    g_virtPreset[slot].assign(ps.begin(), ps.end());
}
template <int N>
int64_t virtStub(int64_t x0, int64_t x1, int64_t x2, float s0,
                 float s1, float s2) {
    if (!g_inClaim || g_inRecorder) return 0;
    RecGuard recGuard;
    int idx = g_virtCount[N]++;
    Preset preset;
    if (!g_virtPreset[N].empty())
        preset = g_virtPreset[N]
            [idx < (int)g_virtPreset[N].size()
                 ? idx
                 : (int)g_virtPreset[N].size() - 1];
    std::string spec = g_virtSpec[N].empty() ? "p" : g_virtSpec[N];
    std::string line = "VIRT@" + num(N * 8) + "[sink](";
    bool first = true;
    int xi = 0;
    int64_t xs[3] = {x0, x1, x2};
    for (char c : spec) {
        if (!first) line += ",";
        first = false;
        if (c == 'p') line += ptrTag((const void*)(uintptr_t)xs[xi++]);
        else if (c == 'i') line += num((int32_t)xs[xi++]);
        else if (c == 'v') {
            float v[3] = {s0, s1, s2};
            line += vecTag(v);
        } else if (c == 's')
            line += strTag((const char*)(uintptr_t)xs[xi++]);
    }
    int64_t ret = preset.fab >= 0
                      ? (int64_t)(uintptr_t)(fab(preset.fab) +
                                             preset.fabOff)
                      : (int64_t)preset.i;
    line += ",ret=" +
            (preset.fab >= 0
                 ? ptrTag((const void*)(uintptr_t)ret)
                 : num((long long)ret)) +
            ")";
    out(line);
    return ret;
}
// batch53: slot 10 GetBoundRect mengembalikan CRect
// di s0..s3; virtStub generik tidak menulis register
// float, jadi rect orig/rev sampah register caller
// (RemoveAndAdd orig masuk loop sektor, rev tidak,
// A/B batch52 batch3_physical). Spesialisasi menulis
// rect preset (vec + f) ke s0..s3 kedua sisi.
struct VirtRectRet { float a, b, c, d; };
VirtRectRet virtRectStub(int64_t x0, int64_t x1, int64_t x2,
                         float s0, float s1, float s2) {
    if (!g_inClaim || g_inRecorder) return {0, 0, 0, 0};
    RecGuard recGuard;
    int idx = g_virtCount[10]++;
    Preset preset;
    if (!g_virtPreset[10].empty())
        preset = g_virtPreset[10]
            [idx < (int)g_virtPreset[10].size()
                 ? idx
                 : (int)g_virtPreset[10].size() - 1];
    out("VIRT@80[sink](" + ptrTag((const void*)(uintptr_t)x0) +
        ",ret=rect)");
    (void)x1; (void)x2; (void)s0; (void)s1; (void)s2;
    return {preset.vec[0], preset.vec[1], preset.vec[2],
            preset.f};
}
template <int... Is>
void initVtableImpl(std::integer_sequence<int, Is...>) {
    ((g_vtbl[Is] = (void*)&virtStub<Is>), ...);
}
void initVtable() {
    initVtableImpl(std::make_integer_sequence<int, 64>{});
    g_vtbl[10] = (void*)&virtRectStub;
}
void seedVptr(void* obj) { *reinterpret_cast<void**>(obj) = g_vtbl; }

// ------------------------------------------------------------ GOT patch
// Indeks GOT per DSO dibangun sekali (satu pass reloc),
// bukan scan ulang per nama (pola batch40 batch_coremath):
// setupCase memanggil findGotSlots ratusan-ribuan kali,
// tiap scan lama dladdr + scan 27rb (orig) / 108rb (rev)
// reloc + strcmp nama mangled. Semantik slot persis sama
// (filter JUMP_SLOT/GLOB_DAT cluster C tetap), hanya
// lookup yang di-cache per base DSO. Cache function-local
// static: guard-init saat panggilan pertama, tidak kena
// neuter init_array.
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
            // Hanya slot GOT asli; ABS64 .data.rel.ro (mis.
            // RsGlobal+addend, entri vtable) bukan slot GOT
            // dan tidak di-patch/validasi (cluster C
            // crash-lapis2; pola audioweap/batch4_world).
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
// batch64: entry-hook pola wave55 untuk sink tanpa slot GOT
// rev yang badan aslinya menulis pointer literal DSO ke fab
// (AddRemap: m_remaps[index]=name, alamat literal beda
// orig/rev -> fabdiff asing; batch63 loaders setupcommon
// F5+0x6a8). Hook kedua sisi ke perekam sink yang sama:
// log nama remap teramati, tidak ada tulis literal.
struct EntryHook {
    void* fn = nullptr;
    unsigned char saved[16] = {};
    bool ok = false;
    bool writeBytes(const unsigned char* bytes) {
        long ps = sysconf(_SC_PAGESIZE);
        if (!fn || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(fn) & ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + 16;
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        std::memcpy(fn, bytes, 16);
        __builtin___clear_cache(static_cast<char*>(fn),
                                static_cast<char*>(fn) + 16);
        return mprotect(reinterpret_cast<void*>(page), len,
                        PROT_READ | PROT_EXEC) == 0;
    }
    bool apply(void* target, void* value) {
        fn = target;
        if (!fn) return false;
        std::memcpy(saved, fn, 16);
        unsigned char bytes[16];
        uint32_t ldr = 0x58000050u; // ldr x16, #8
        uint32_t br = 0xD61F0200u;  // br x16
        std::memcpy(bytes, &ldr, 4);
        std::memcpy(bytes + 4, &br, 4);
        std::memcpy(bytes + 8, &value, 8);
        ok = writeBytes(bytes);
        return ok;
    }
    void restore() {
        if (ok) writeBytes(saved);
        ok = false;
    }
};
struct PatchSet {
    std::vector<GotPatch> patches;
    std::vector<EntryHook> hooks;
    ~PatchSet() {
        for (auto& h : hooks) h.restore();
        for (auto& p : patches) p.restore();
    }
};
struct GlobalRestore {
    bool active = false;
    ~GlobalRestore() {
        if (!active) return;
        // keep = RO (.text/.rodata/vtable RELRO) atau tabel
        // konstan: tidak di-seed/dimutasi, jadi tidak ada
        // yang dipulihkan; restore memcpy ke halaman RO =
        // SIGSEGV teardown (cluster B crash-lapis2).
        // Skip, jangan mprotect halaman RO/.text.
        for (int i = 0; i < kNumGlobals; ++i) {
            auto& g = g_globals[i];
            if (g.keep) continue;
            for (int s = 0; s < 2; ++s)
                if (g.storage[s] &&
                    !g_globalSaved[i][s].empty() &&
                    (s == 0 || !g.shared))
                    std::memcpy(g.storage[s],
                                g_globalSaved[i][s].data(),
                                g.size);
        }
    }
};

struct Claim {
    const char* mangled;
    uintptr_t addr;
    void* fn[2] = {nullptr, nullptr};
};

// Setup satu case: resolve klaim, verifikasi alamat
// ledger, resolve+validasi global, patch sink kedua
// DSO kecuali callee direct/callback (exclude).
bool setupCaseInner(dt::Ctx& c, Claim* claims, int nClaims,
               PatchSet& patches, GlobalRestore& grestore,
               std::initializer_list<const char*> exclude,
               const char* what) {
    initVtable();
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
    g_callbackFn[0][0] = reinterpret_cast<void*>(base + 0x4F5E50);
    g_callbackFn[1][0] = reinterpret_cast<void*>(base + 0x4F6248);
    g_callbackFn[2][0] = reinterpret_cast<void*>(base + 0x4F6BE0);
    g_callbackFn[0][1] = c.revNamedFn(
        "rev__ZN9CRenderer14ScanSectorListEii");
    g_callbackFn[1][1] = c.revNamedFn(
        "rev__ZN9CRenderer19ScanBigBuildingListEii");
    g_callbackFn[2][1] = c.revNamedFn(
        "rev__ZN9CRenderer28ScanSectorList_RequestModelsEii");
    g_callbackFn[3][0] = reinterpret_cast<void*>(base + 0x4F5104);
    g_callbackFn[3][1] = c.revNamedFn("rev__Z8sortLODsPKvS0_");
    for (auto& g : g_globals) {
        // Fail-closed: tabel nol (dynamic-init ter-neuter,
        // lihat struct Global) harus fail, bukan crash di
        // std::string("rev_") + nullptr di bawah.
        if (!g.name || !g.origAddr || !g.size) { ok = false; break; }
        g.storage[0] = reinterpret_cast<void*>(base + g.origAddr);
        g.storage[1] = c.revNamedFn(
            g.revName ? g.revName
                      : (std::string("rev_") + g.name).c_str());
        g.shared = g.storage[1] == nullptr;
        if (g.shared) g.storage[1] = g.storage[0];
        for (void** slot : findGotSlots(claims[0].fn[0], g.name))
            if (*slot != g.storage[0]) ok = false;
        for (void** slot : findGotSlots(claims[0].fn[1], g.name))
            if (*slot != g.storage[0] && *slot != g.storage[1])
                ok = false;
        std::string rn = g.revName ? g.revName
                                   : std::string("rev_") + g.name;
        for (void** slot : findGotSlots(claims[0].fn[1], rn.c_str()))
            if (g.shared || *slot != g.storage[1]) ok = false;
    }
    c.check(ok, (std::string(what) + " global kedua DSO").c_str());
    if (!ok) return false;
    // Save hanya non-keep (lihat GlobalRestore): membaca
    // keep RO memang aman, tetapi ukurannya tidak boleh
    // dipercaya untuk restore dan tidak ada mutasi yang
    // perlu dipulihkan.
    for (int i = 0; i < kNumGlobals; ++i) {
        auto& g = g_globals[i];
        if (g.keep) continue;
        for (int s = 0; s < 2; ++s) {
            g_globalSaved[i][s].assign(g.size, 0);
            if (s == 0 || !g.shared)
                std::memcpy(g_globalSaved[i][s].data(),
                            g.storage[s], g.size);
        }
    }
    grestore.active = true;
    crashStage("setup patch sink");
    for (int s = 0; s < kNumSinks; ++s) {
        crashStage(g_sinks[s].label);
        bool excluded = false;
        for (const char* e : exclude)
            if (std::strcmp(g_sinks[s].mangled, e) == 0)
                excluded = true;
        // batch37: 6 sink ini tidak punya slot GOT rev
        // (direct/inline di libdtrev; TERAMATI reloc audit
        // orig JUMP_SLOT 1 / rev 0), hanya case loaders
        // yang meng-exclude-nya sehingga 6 case lain pasti
        // fail setup "slot sink ... rev=0" sesudah fix
        // RO/filter batch35. Exclude simetris pola batch36
        // batch2: kedua sisi badan asli, bukan perekam
        // satu sisi. Header file sudah menyatakan callee
        // ini tidak dipatch; tidak ada want untuknya.
        static const char* const kNoRevSlot[] = {
            "_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_",
            "_ZN14CStreamingInfo16SetCdPosnAndSizeEjj",
            "_ZN17CVehicleModelInfo15AddWheelUpgradeEii",
            "_ZN17CVehicleModelInfo18CLinkedUpgradeList"
            "14AddUpgradeLinkEss",
            "_ZN17CVehicleModelInfo19LoadEnvironmentMapsEv",
            "_ZN17CVehicleModelInfo8AddRemapEPKc",
        };
        for (const char* e : kNoRevSlot)
            if (std::strcmp(g_sinks[s].mangled, e) == 0)
                excluded = true;
        // batch64: AddRemap di-entry-hook kedua sisi (lihat
        // EntryHook), bukan badan asli: 36 panggilan remap
        // SetupCommonData semua ke fab5 yang sama, badan
        // asli menulis literal name ke m_remaps[4] di
        // F5+0x6a8 dengan alamat beda per DSO.
        if (excluded &&
            !std::strcmp(g_sinks[s].mangled,
                         "_ZN17CVehicleModelInfo8AddRemapEPKc")) {
            void* targets[2] = {
                reinterpret_cast<void*>(base + 0x4606D0),
                c.revNamedFn(
                    "rev__ZN17CVehicleModelInfo8AddRemapEPKc")};
            for (int side = 0; side < 2; ++side) {
                patches.hooks.emplace_back();
                if (!patches.hooks.back().apply(targets[side],
                                                g_recFn[s]))
                    ok = false;
            }
            continue;
        }
        if (excluded) continue;
        int found[2] = {0, 0};
        for (int side = 0; side < 2; ++side) {
            std::string names[4] = {
                g_sinks[s].mangled,
                std::string("rev_") + g_sinks[s].mangled,
                g_sinks[s].alias ? g_sinks[s].alias : "",
                g_sinks[s].alias
                    ? std::string("rev_") + g_sinks[s].alias
                    : ""};
            for (int n = 0; n < 4; ++n) {
                if (names[n].empty()) continue;
                if (side == 0 && (n == 1 || n == 3)) continue;
                for (void** slot : findGotSlots(claims[0].fn[side],
                                                names[n].c_str())) {
                    ++found[side];
                    bool dup = false;
                    for (auto& p : patches.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    patches.patches.emplace_back();
                    if (!patches.patches.back().apply(slot,
                                                      g_recFn[s]))
                        ok = false;
                    // Simpan implementasi asli per DSO untuk
                    // passthrough allocator/libc di handler.
                    // Nama polos menang atas rev_/alias: slot
                    // polos DSO rev dipakai adapter sendiri.
                    if (patches.patches.back().old &&
                        (n == 0 || !g_realFn[s][side]))
                        g_realFn[s][side] =
                            patches.patches.back().old;
                }
            }
        }
        if (found[0] < 1 || found[1] < 1) {
            c.check(false,
                    (std::string(what) + " slot sink " +
                     g_sinks[s].label + " orig=" + num(found[0]) +
                     " rev=" + num(found[1]))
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
            // batch50: abort() badan klaim -> trap
            // bernama (pola batch2 init sig6).
            {"abort", reinterpret_cast<void*>(exitTrap)},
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
    return ok;
}

bool setupCase(dt::Ctx& c, Claim* claims, int nClaims,
               PatchSet& patches, GlobalRestore& grestore,
               std::initializer_list<const char*> exclude,
               const char* what) {
    crashInstall();
    g_crashSig = 0;
    crashStage(what);
    bool ok = false;
    if (sigsetjmp(g_crashJmp, 1) == 0) {
        g_crashArmed = 1;
        ok = setupCaseInner(c, claims, nClaims, patches,
                            grestore, exclude, what);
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

// ------------------------------------------------------------ seed
template <typename T>
void gw(const char* name, size_t off, T v) {
    int id = globalId(name);
    if (id < 0) return;
    for (int s = 0; s < 2; ++s)
        if (s == 0 || !g_globals[id].shared)
            at<T>(g_globals[id].storage[s], off) = v;
}
void gptr(const char* name, size_t off, int fabIdx,
          size_t fabOff = 0) {
    gw<void*>(name, off,
              fabIdx < 0 ? nullptr : (void*)(fab(fabIdx) + fabOff));
}
void seedGlobalsDefault() {
    for (auto& g : g_globals) {
        if (g.keep) continue;
        for (int s = 0; s < 2; ++s)
            if (s == 0 || !g.shared)
                std::memset(g.storage[s], 0, g.size);
    }
    gw<float>("SOFTCOL_SPEED_MULT", 0, 0.5f);
    gw<float>("SOFTCOL_SPEED_MULT2", 0, 0.25f);
    gw<float>("SOFTCOL_DEPTH_MULT", 0, 2.0f);
    gw<float>("SOFTCOL_DEPTH_MIN", 0, 0.1f);
    gw<float>("SOFTCOL_CARLINE_SPEED_MULT", 0, 0.75f);
    gw<float>("_ZN6CTimer12ms_fTimeStepE", 0, 0.5f);
    gw<uint32_t>("_ZN6CTimer22m_snTimeInMillisecondsE", 0, 100000);
    gw<uint16_t>("_ZN6CWorld19ms_nCurrentScanCodeE", 0, 7);
    gw<float>("_ZN9CRenderer16ms_fFarClipPlaneE", 0, 300.0f);
    gw<float>("TheCamera", 0xF4, 1.0f); // LODDistMultiplier
    gw<int32_t>("TimeToStayFadedBeforeFadeOut", 0, 5000);
    gw<float>("FadeDistMult", 0, 1.0f);
    gw<float>("_ZN9CRenderer15ms_lodDistScaleE", 0, 1.2f);
    gw<float>("_ZN9CRenderer18ms_lowLodDistScaleE", 0, 1.0f);
    int mi = 700;
    for (auto& g : g_globals)
        if (std::strncmp(g.name, "MI_", 3) == 0)
            gw<uint16_t>(g.name, 0, (uint16_t)(mi++));
    gw<uint64_t>(
        "_ZGVZN7CCamera21CalculateGroundHeightEjE19fLastPosnCalcuation",
        0, 1);
    gw<float>(
        "_ZZN7CCamera21CalculateGroundHeightEjE13fGroundHeight", 0,
        3.0f);
    gw<float>(
        "_ZZN7CCamera21CalculateGroundHeightEjE17fGroundHeightBase",
        0, 1.0f);
    gw<float>(
        "_ZZN7CCamera21CalculateGroundHeightEjE16fGroundHeightTop", 0,
        5.0f);
}
void resetScript() {
    fillFab();
    std::memset(g_sinkCount, 0, sizeof g_sinkCount);
    std::memset(g_virtCount, 0, sizeof g_virtCount);
    for (int i = 0; i < kNumSinks; ++i) g_presets[i].clear();
    for (int i = 0; i < 64; ++i) {
        g_virtPreset[i].clear();
        g_virtSpec[i].clear();
    }
    g_lines.clear();
    g_lineIdx = 0;
    g_allocOff = 0;
    g_rasterPreset[0] = 2; g_rasterPreset[1] = 2;
    g_rasterPreset[2] = 32; g_rasterPreset[3] = 0;
    g_genLightWrite = 0.0f;
    g_posRelWrite = false;
    g_modelPresetFab = 5;
    g_modelPresetId = 400;
    g_colPresetCount = 1;
    g_waterPreset = -100.0f;
    g_windPreset = 0.25f;
    g_scanCoords.clear();
    g_hook = nullptr;
    g_hookLabel = nullptr;
    g_hookAt = 1;
    g_hookDone = false;
    g_inClaim = false;
    g_inRecorder = false;
    seedGlobalsDefault();
}
std::string snapState() {
    std::string s = "state(";
    for (int i = 0; i < kFabCount; ++i)
        s += "F" + num(i) + "=" +
             hex64(hashNorm(g_fab[i], kFabSize)) + ",";
    for (auto& g : g_globals) {
        s += std::string(g.name) + "=";
        if (g.keep) {
            s += "keep,";
            continue;
        }
        uint64_t h0 = hashNorm(
            static_cast<unsigned char*>(g.storage[0]), g.size);
        if (g.shared) {
            s += hex64(h0) + ",";
        } else {
            uint64_t h1 = hashNorm(
                static_cast<unsigned char*>(g.storage[1]), g.size);
            if (h1 < h0) std::swap(h0, h1);
            s += hex64(h0) + "/" + hex64(h1) + ",";
        }
    }
    return s + ")";
}

// batch47: statefields hanya hash fab (batch46 batch2
// fileloader F3/physical F1 tak bisa ditriase).
// Salin fab per sisi sesudah invoke, sebut kata
// 8-byte ternormalisasi (sama hashNorm) yang beda.
alignas(16) unsigned char g_fabSnap[2][kFabCount][kFabSize];
uint64_t normWordDiff(uint64_t q) {
    std::string t = ptrTag((const void*)(uintptr_t)q);
    if (t == "asing" || q < 0x10000) return q;
    uint64_t th = 1469598103934665603ull;
    for (char c : t) {
        th ^= (unsigned char)c;
        th *= 1099511628211ull;
    }
    return th ^ 0x9e3779b97f4a7c15ull;
}
std::string fabDiff() {
    std::string r = " fabdiff[";
    int shown = 0, total = 0;
    for (int i = 0; i < kFabCount; ++i)
        for (size_t off = 0; off + 8 <= kFabSize; off += 8) {
            uint64_t a, b;
            std::memcpy(&a, g_fabSnap[0][i] + off, 8);
            std::memcpy(&b, g_fabSnap[1][i] + off, 8);
            a = normWordDiff(a);
            b = normWordDiff(b);
            if (a == b) continue;
            ++total;
            if (shown < 6) {
                if (shown) r += ";";
                char buf[96];
                std::snprintf(buf, sizeof buf,
                              "F%d+0x%zx:%016llx/%016llx", i,
                              off, (unsigned long long)a,
                              (unsigned long long)b);
                r += buf;
                ++shown;
            }
        }
    if (total > shown) r += ";+" + num(total - shown);
    return r + "]";
}

// ------------------------------------------------------------ runner
struct Script {
    const char* name;
    std::function<void()> setup;
    std::function<std::string(const std::vector<void*>&)> invoke;
    std::vector<std::string> want;
    std::vector<std::string> absent;
};
std::string callTag(const char* label) {
    return std::string("CALL ") + label;
}
template <typename Fn, typename... Args>
auto callClaim(const char* label, void* fn, Args... args)
    -> decltype(reinterpret_cast<Fn>(fn)(args...)) {
    g_inRecorder = true;
    out(callTag(label));
    g_inRecorder = false;
    bool savedClaim = g_inClaim, savedRec = g_inRecorder;
    g_inClaim = true;
    g_inRecorder = false;
    auto ret = reinterpret_cast<Fn>(fn)(args...);
    g_inClaim = savedClaim;
    g_inRecorder = savedRec;
    return ret;
}
void callClaimVoid(const char* label, void* fn,
                   const std::function<void(void*)>& body) {
    g_inRecorder = true;
    out(callTag(label));
    g_inRecorder = false;
    bool savedClaim = g_inClaim, savedRec = g_inRecorder;
    g_inClaim = true;
    g_inRecorder = false;
    body(fn);
    g_inClaim = savedClaim;
    g_inRecorder = savedRec;
}
void runScripts(dt::Ctx& c, Claim* claims, int nClaims,
                const std::vector<Script>& scripts,
                const char* what) {
    crashInstall();
    for (auto& script : scripts) {
        std::vector<std::string> logs[2];
        std::string rets[2], states[2], crashLast[2];
        int crashSigSide[2] = {0, 0};
        for (int side = 0; side < 2; ++side) {
            g_side = side;
            g_crashSig = 0;
            crashStage(script.name);
            if (sigsetjmp(g_crashJmp, 1) == 0) {
                g_crashArmed = 1;
                resetScript();
                if (script.setup) script.setup();
                std::vector<void*> fns;
                for (int i = 0; i < nClaims; ++i)
                    fns.push_back(claims[i].fn[side]);
                g_curFns = fns;
                g_out.clear();
                rets[side] = script.invoke(fns);
                // batch45: tetap armed melewati snapState:
                // crash di snap (state rusak oleh klaim)
                // jadi fail bernama script+sisi, bukan
                // exit tanpa payload (detail {} batch44).
                crashStage("snapState");
                logs[side] = g_out;
                states[side] = snapState();
                std::memcpy(g_fabSnap[side], g_fab,
                            sizeof g_fab);
                g_crashArmed = 0;
            } else {
                // batch44: crash terlokalisasi, tetap fail.
                g_crashArmed = 0;
                g_inClaim = false;
                g_inRecorder = false;
                crashSigSide[side] = (int)g_crashSig;
                crashLast[side] = g_crashLast;
                logs[side] = g_out;
                rets[side] = "CRASH";
                states[side] = "crash";
            }
        }
        crashStage((std::string("compare ") + script.name).c_str());
        if (sigsetjmp(g_crashJmpCompare, 1) == 0) {
        g_crashArmed = 2;
        bool ok = logs[0] == logs[1] && rets[0] == rets[1] &&
                  states[0] == states[1] && !crashSigSide[0] &&
                  !crashSigSide[1];
        std::string joined, joinedRev, reasons;
        for (auto& l : logs[0]) joined += l + "\n";
        for (auto& l : logs[1]) joinedRev += l + "\n";
        for (auto& w : script.want)
            if (joined.find(w) == std::string::npos) {
                ok = false;
                reasons += " want-missing:" + w.substr(0, 80);
                // batch45: sertakan baris log orig berlabel
                // sama (sebelum '[') bila ada, supaya
                // want-format salah (mis. F1 vs F1+0)
                // beda dari sink tak terpanggil sama sekali.
                std::string label = w.substr(0, w.find('['));
                for (auto& l : logs[0])
                    if (l.rfind(label, 0) == 0) {
                        reasons += " actual:" + l.substr(0, 80);
                        break;
                    }
            }
        for (auto& a : script.absent)
            if (joined.find(a) != std::string::npos) {
                ok = false;
                reasons += " absent-hit:" + a.substr(0, 80);
            }
        if (joined.find("asing") != std::string::npos ||
            joinedRev.find("asing") != std::string::npos) {
            if (joined.find("asing") != std::string::npos)
                ok = false;
            reasons += " asing";
            // batch60: sertakan baris log pertama yang
            // memuat asing (orig dulu, lalu rev) agar
            // sink/arg asing teridentifikasi dari
            // firstFail (batch59 renderer/loaders/render
            // hanya "asing" tanpa konteks).
            for (int side = 0; side < 2; ++side) {
                bool found = false;
                for (auto& l : logs[side])
                    if (l.find("asing") != std::string::npos) {
                        reasons += side ? " asing-rev:" : " asing-orig:";
                        reasons += l.substr(0, 100);
                        found = true;
                        break;
                    }
                if (found) break;
            }
        }
        if (!ok) {
            std::string detail = std::string(what) + " " +
                                 script.name + " ret0=" + rets[0] +
                                 " ret1=" + rets[1];
            for (int side = 0; side < 2; ++side)
                if (crashSigSide[side])
                    detail += " crash side" + num(side) + " sig" +
                              num(crashSigSide[side]) +
                              " last=" + crashLast[side];
            size_t n = std::min(logs[0].size(), logs[1].size());
            size_t i = 0;
            while (i < n && logs[0][i] == logs[1][i]) ++i;
            if (i < logs[0].size() || i < logs[1].size())
                detail += " logdiff@" + num((long long)i) + "/" +
                          num((long long)logs[0].size()) + "," +
                          num((long long)logs[1].size()) +
                          " orig=" +
                          (i < logs[0].size() ? logs[0][i] : "-") +
                          " rev=" +
                          (i < logs[1].size() ? logs[1][i] : "-");
            if (states[0] != states[1] && !crashSigSide[0] &&
                !crashSigSide[1])
                detail += stateFieldDiff(states[0], states[1]) +
                          fabDiff();
            detail += reasons;
            c.check(false, detail.c_str());
        } else {
            c.check(true, script.name);
        }
        g_crashArmed = 0;
        } else {
            g_crashArmed = 0;
            g_inClaim = false;
            g_inRecorder = false;
            c.check(false,
                    (std::string(what) + " " + script.name +
                     " crash compare sig" +
                     num((long long)g_crashSig) +
                     " last=" + g_crashLast)
                        .c_str());
        }
    }
    crashRestore();
}

// ------------------------------------------------------------ fabrikasi helper
void setPtr(int fi, size_t off, int fj, size_t foff = 0) {
    at<void*>(fab(fi), off) =
        fj < 0 ? nullptr : (void*)(fab(fj) + foff);
}
void setMat(int fi, size_t off, float tx, float ty, float tz) {
    float* m = reinterpret_cast<float*>(fab(fi) + off);
    std::memset(m, 0, 0x50);
    m[0] = m[5] = m[10] = 1.0f;
    m[12] = tx; m[13] = ty; m[14] = tz;
}
void entitySeed(int fi, int type, int model, uint64_t flags,
                float x, float y, float z, int matFab = -1) {
    std::memset(fab(fi), 0, 0x800);
    seedVptr(fab(fi));
    at<float>(fab(fi), 0x08) = x;  // transform translate
    at<float>(fab(fi), 0x0C) = y;
    at<float>(fab(fi), 0x10) = z;
    at<float>(fab(fi), 0x14) = 0.5f; // heading
    setPtr(fi, 0x18, matFab);        // m_pMat
    if (matFab >= 0) setMat(matFab, 0, x, y, z);
    setPtr(fi, 0x20, -1);            // m_pRwObject
    at<uint64_t>(fab(fi), 0x28) = flags;
    at<int16_t>(fab(fi), 0x32) = (int16_t)model;
    setPtr(fi, 0x38, -1);
    setPtr(fi, 0x40, -1);
    at<uint16_t>(fab(fi), 0x48) = 0; // scan code
    setPtr(fi, 0x50, -1);            // m_pLod
    at<uint8_t>(fab(fi), 0x58) = 0;  // numLodChildren
    at<int8_t>(fab(fi), 0x59) = 0;   // rendered
    at<uint8_t>(fab(fi), 0x5A) = (uint8_t)type;
    at<uint8_t>(fab(fi), 0x5B) = 0;
}
void modelSeed(int fi, uint16_t flags, uint8_t alpha, float lod,
               int colFab = -1) {
    std::memset(fab(fi), 0, 0x100);
    seedVptr(fab(fi));
    at<uint8_t>(fab(fi), 0x26) = alpha;
    at<uint16_t>(fab(fi), 0x2C) = flags;
    setPtr(fi, 0x30, colFab);
    at<float>(fab(fi), 0x38) = lod;
    setPtr(fi, 0x40, -1);
    if (colFab >= 0) {
        std::memset(fab(colFab), 0, 0x100);
        at<float>(fab(colFab), 0x24) = 2.0f; // sphere radius
    }
}
void nodeSeed(int nodeFab, int entityFab, int nextFab = -1) {
    setPtr(nodeFab, 0, entityFab);
    setPtr(nodeFab, 8, nextFab);
    setPtr(nodeFab, 0x10, -1);
}
// listKind: 0 building, 1 dummy, 2 repeat vehicles,
// 3 repeat peds, 4 repeat objects
void sectorList(int x, int y, int listKind, int nodeFab) {
    if (listKind == 0 || listKind == 1) {
        size_t off = (size_t)(y * 120 + x) * 0x10 +
                     (listKind == 0 ? 0 : 8);
        gptr("_ZN6CWorld11ms_aSectorsE", off, nodeFab);
    } else {
        size_t off = (size_t)((x & 15) | ((y & 15) << 4)) * 0x18 +
                     (size_t)(listKind - 2) * 8;
        gptr("_ZN6CWorld17ms_aRepeatSectorsE", off, nodeFab);
    }
}
void poolSeed(const char* globalName, int poolFab, int storageFab,
              int flagsFab, int size, int freeIdx = 0) {
    gptr(globalName, 0, poolFab);
    setPtr(poolFab, 0, storageFab);
    setPtr(poolFab, 8, flagsFab);
    at<int32_t>(fab(poolFab), 0x10) = size;
    at<int32_t>(fab(poolFab), 0x14) = freeIdx;
    std::memset(fab(flagsFab), 0, 0x100);
}

void physSeed(int fi, int type, uint32_t physFlags, float mass) {
    entitySeed(fi, type, 400, 0x81, 0, 0, 0, 9);
    std::memset(fab(fi) + 0x60, 0, 0x180);
    at<uint32_t>(fab(fi), 0x64) = physFlags;
    at<float>(fab(fi), 0x68) = 1.0f;
    at<float>(fab(fi), 0x6C) = 0.5f;
    at<float>(fab(fi), 0x74) = 0.25f;
    at<float>(fab(fi), 0xB0) = mass;
    at<float>(fab(fi), 0xB4) = mass * 2.0f;
    at<float>(fab(fi), 0xC0) = 0.5f;
    at<float>(fab(fi), 0xC8) = 0.1f;
    setPtr(fi, 0xD8, -1);
    setPtr(fi, 0xE0, -1);
    setPtr(fi, 0x150, -1);
}
void colPointSeed(int fi, float depth) {
    std::memset(fab(fi), 0, 0x40);
    float* cp = reinterpret_cast<float*>(fab(fi));
    cp[0] = 1.0f; cp[1] = 2.0f; cp[2] = 3.0f;
    cp[4] = -1.0f; cp[10] = depth;
    fab(fi)[0x20] = 1; fab(fi)[0x23] = 2;
}
void commonSeed() {
    entitySeed(1, 1, 400, 0x81, 0, 0, 0, 9);
    entitySeed(2, 4, 401, 0x81, 10, 0, 0, 10);
    entitySeed(15, 3, 402, 0x81, 0, 0, 0);
    entitySeed(16, 2, 400, 0x81, 20, 0, 0);
    entitySeed(17, 4, 401, 0x81, 30, 0, 0);
    std::memset(fab(4), 0, 0x400);
    setMat(4, 0x20, 0, 0, 0);
    setPtr(1, 0x20, 4);
    modelSeed(5, 0x100, 255, 100.0f, 6);
    at<uint8_t>(fab(5), 0x27) = 0;
    for (int m = 400; m <= 402; ++m)
        gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", (size_t)m * 8, 5);
    // Scene {world +0, camera +8}; seed lama hanya
    // world=fab4, camera null -> RenderEverythingBarRoads
    // crash sesudah RwCameraEndUpdate(null).
    gptr("Scene", 0, 4);
    gptr("Scene", 8, 4);
    at<float>(fab(4), 0xAC) = 300.0f;
    setPtr(4, 8, 4);
    gw<float>("TheCamera", 0x08, 0.0f);
    gw<float>("TheCamera", 0x0C, 0.0f);
    gw<float>("TheCamera", 0x10, 10.0f);
    gw<float>("TheCamera", 0x14, 0.5f);
    gptr("TheCamera", 0x18, 9);
    gw<float>("TheCamera", 0x980, 0.0f);
    gw<float>("TheCamera", 0x984, 1.0f);
    gw<float>("TheCamera", 0x988, 0.0f);
    for (int i = 0; i < 4; ++i) {
        gw<float>("TheCamera", 0xB80 + i * 16, 0.0f);
        gw<float>("TheCamera", 0xB84 + i * 16, 1.0f);
        gw<float>("TheCamera", 0xB88 + i * 16, 0.0f);
        gw<float>("TheCamera", 0xB8C + i * 16, 1000.0f);
    }
    gptr("_ZN6CWorld7PlayersE", 0, 15);
    gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 0, 0.0f);
    gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 4, 0.0f);
    gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 8, 10.0f);
    // alpha lists: sentinel node in fab18, empty.
    std::memset(fab(18), 0, 0x100);
    setPtr(18, 0, -1); setPtr(18, 8, 18); setPtr(18, 0x10, 18);
    gptr("_ZN18CVisibilityPlugins17m_alphaEntityListE", 0, 18);
    gptr("_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE", 0, 18);
    // pools: size 0 default; scripts raise when needed.
    poolSeed("_ZN6CPools11ms_pPedPoolE", 11, 12, 13, 0);
    poolSeed("_ZN6CPools15ms_pVehiclePoolE", 11, 12, 13, 0);
    poolSeed("_ZN6CPools14ms_pObjectPoolE", 11, 12, 13, 0);
    pFab("FindPlayerPed", {{15, 0}});
    // batch48: Add*Model ret pointer; tanpa preset
    // mi null -> crash Add2dEffect/InitModelInfo.
    for (const char* m : {"CModelInfo::AddAtomicModel",
                          "CModelInfo::AddDamageAtomicModel",
                          "CModelInfo::AddTimeModel",
                          "CModelInfo::AddClumpModel",
                          "CModelInfo::AddWeaponModel",
                          "CModelInfo::AddPedModel",
                          "CModelInfo::AddVehicleModel"})
        pFab(m, {{5, 0}, {5, 0}, {5, 0}, {5, 0}});
    pFab("FindPlayerVehicle", {{16, 0}});
    pInt("rand", {12345, 23456, 34567, 45678});
    pInt("OS_TimeMS", {1000, 1010, 1020, 1030, 1040, 1050});
    g_scanCoords = {{60, 60}};
}
} // namespace b3cm
using namespace b3cm;

// ------------------------------------------------------------ batch3 cases
struct Vec3 { float x, y, z; };
void* globalPtr(const char* name, size_t off = 0) {
    int id = globalId(name);
    if (id < 0) return nullptr;
    return static_cast<unsigned char*>(g_globals[id].storage[g_side]) + off;
}
void gptrToGlobal(const char* dst, size_t off, const char* src, size_t soff) {
    int d = globalId(dst), s = globalId(src);
    if (d < 0 || s < 0) return;
    for (int side = 0; side < 2; ++side)
        if (side == 0 || !g_globals[d].shared)
            at<void*>(g_globals[d].storage[side], off) =
                static_cast<unsigned char*>(g_globals[s].storage[side]) + soff;
}
void allVirt(int ret) {
    for (int i = 0; i < 64; ++i) {
        g_virtSpec[i] = "p";
        virtPreset(i, {Preset{ret, -1, 0, nullptr, 0, {0, 0, 0}}});
    }
}
void rendererSeed() {
    commonSeed(); allVirt(1);
    // batch56: slot 18 (VIRT@144) harus return pointer:
    // batch55 renderer crash kedua sisi sesudah
    // VIRT@144(F1,ret=1) -- hasil 1 di-deref caller.
    virtPreset(18, {Preset{0, 4, 0, nullptr, 0, {0, 0, 0}}});
    // batch57: alpha list sentinel untuk CRenderer::
    // PreRender (link=list+0x20, sentinel=list+0x28):
    // commonSeed hanya mengisi layout +0/+8/+0x10,
    // link null -> crash kedua sisi sesudah
    // VIRT@144 PreRender (batch56 renderer render).
    // batch58: list adalah objek inline 168B di global,
    // bukan pointer ke fab18: seed fab18 batch57 tidak
    // terbaca PreRender (batch57 tetap crash kedua sisi
    // sesudah VIRT@144). Sentinel harus menunjuk storage
    // global itu sendiri per sisi (pola wave18:
    // first.m_pNext=&last di list+0x20/+0x28).
    gptrToGlobal("_ZN18CVisibilityPlugins17m_alphaEntityListE",
                 0x20,
                 "_ZN18CVisibilityPlugins17m_alphaEntityListE",
                 0x28);
    gptrToGlobal(
        "_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE",
        0x20,
        "_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE",
        0x28);
    gptr("_ZN9CRenderer21ms_aVisibleEntityPtrsE", 0, 1);
    gptr("_ZN9CRenderer18ms_aVisibleLodPtrsE", 0, 1);
    gptr("_ZN9CRenderer23ms_aInVisibleEntityPtrsE", 0, 2);
    gptr("_ZN9CRenderer23ms_aVisibleSuperLodPtrsE", 0, 1);
    gw<int32_t>("_ZN9CRenderer23ms_nNoOfVisibleEntitiesE", 0, 1);
    gw<int32_t>("_ZN9CRenderer19ms_nNoOfVisibleLodsE", 0, 1);
    gw<int32_t>("_ZN9CRenderer24ms_nNoOfVisibleSuperLodsE", 0, 0);
    gw<int32_t>("_ZN9CRenderer23ms_nNoOfInVisibleEntitiesE", 0, 0);
    gptr("PC_Scratch", 0x60, 1);
    gw<float>("PC_Scratch", 0x68, 10.0f);
    gptrToGlobal("_ZN9CRenderer17ms_pLodRenderListE", 0, "PC_Scratch", 0x70);
    gptrToGlobal("_ZN9CRenderer21ms_pLodDontRenderListE", 0, "PC_Scratch", 0x80);
    nodeSeed(7, 1); sectorList(60, 60, 0, 7);
    nodeSeed(8, 2); sectorList(60, 60, 4, 8);
    nodeSeed(18, 1);
    gptr("_ZN6CWorld15ms_aLodPtrListsE", (15 * 30 + 15) * 0x10, 18);
    pInt("CPostEffects::IsVisionFXActive", {0, 1});
    pInt("CEntity::GetIsOnScreen", {1, 0});
    pInt("CEntity::IsEntityOccluded", {0, 1});
    pInt("IsPlayerRemotePlane", {0});
    pFloat("CCamera::CalculateGroundHeight", {0.0f, 0.0f});
}

DT_TEST(batch3_coremath, batch3_coremath_renderer,
"_ZN9CRenderer13RenderOneRoadEP7CEntity",
        "_ZN9CRenderer11RenderRoadsEv",
        "_ZN9CRenderer24RenderEverythingBarRoadsEv",
        "_ZN9CRenderer9PreRenderEv",
        "_ZN9CRenderer24SetupMapEntityVisibilityEP7CEntityP14CBaseModelInfofb",
        "_ZN9CRenderer21SetupEntityVisibilityEP7CEntityRf",
        "_ZN9CRenderer26SetupBigBuildingVisibilityEP7CEntityRf",
        "_ZN9CRenderer14ScanSectorListEii",
        "_ZN9CRenderer19ScanBigBuildingListEii",
        "_ZN9CRenderer9ScanWorldEv",
        "_ZN9CRenderer19ConstructRenderListEv",
        "_ZN9CRenderer23ConstructReflectionListEv",
        "_ZN9CRenderer23RequestObjectsInFrustumEP11RwMatrixTagi",
        "_ZN9CRenderer25RequestObjectsInDirectionERK7CVectorfi") {
    static Claim claims[] = {
        {"_ZN9CRenderer13RenderOneRoadEP7CEntity", 0x4F501C},
        {"_ZN9CRenderer11RenderRoadsEv", 0x4F4F38},
        {"_ZN9CRenderer24RenderEverythingBarRoadsEv", 0x4F51AC},
        {"_ZN9CRenderer9PreRenderEv", 0x4F4CCC},
        {"_ZN9CRenderer24SetupMapEntityVisibilityEP7CEntityP14CBaseModelInfofb", 0x4F78C8},
        {"_ZN9CRenderer21SetupEntityVisibilityEP7CEntityRf", 0x4F6490},
        {"_ZN9CRenderer26SetupBigBuildingVisibilityEP7CEntityRf", 0x4F6948},
        {"_ZN9CRenderer14ScanSectorListEii", 0x4F5E50},
        {"_ZN9CRenderer19ScanBigBuildingListEii", 0x4F6248},
        {"_ZN9CRenderer9ScanWorldEv", 0x4F43BC},
        {"_ZN9CRenderer19ConstructRenderListEv", 0x4F4A48},
        {"_ZN9CRenderer23ConstructReflectionListEv", 0x4F4220},
        {"_ZN9CRenderer23RequestObjectsInFrustumEP11RwMatrixTagi", 0x4F7014},
        {"_ZN9CRenderer25RequestObjectsInDirectionERK7CVectorfi", 0x4F6F2C},
    };
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 14, patches, grestore,
                   {"_ZN9CRenderer24SetupMapEntityVisibilityEP7CEntityP14CBaseModelInfofb",
                    "_ZN9CRenderer21AddEntityToRenderListEP7CEntityf",
                    "_ZN7CCamera21CalculateGroundHeightEj"}, "renderer")) return;
    std::vector<Script> scripts = {
        // batch56: dipecah render vs visibility (crash render
        // batch55 menutupi want Setup*Visibility).
        {"renderer render", [] { rendererSeed(); },
         [](const std::vector<void*>& f) {
             using V = void (*)(); using VE = void (*)(void*);
             callClaimVoid("CRenderer::RenderOneRoad", f[0], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             callClaimVoid("CRenderer::RenderRoads", f[1], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CRenderer::RenderEverythingBarRoads", f[2], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CRenderer::PreRender", f[3], [](void* fn){ reinterpret_cast<V>(fn)(); });
             return std::string("ok");
         },
         {"CALL CRenderer::RenderOneRoad", "CALL CRenderer::RenderRoads",
          "CALL CRenderer::RenderEverythingBarRoads", "CALL CRenderer::PreRender"}, {}},
        {"renderer visibility", [] { rendererSeed(); },
         [](const std::vector<void*>& f) {
             float d = 10.0f;
             int a = callClaim<int (*)(void*, void*, float, bool)>("CRenderer::SetupMapEntityVisibility", f[4], (void*)fab(1), (void*)fab(5), 10.0f, true);
             int b = callClaim<int (*)(void*, float*)>("CRenderer::SetupEntityVisibility", f[5], (void*)fab(1), &d);
             int e = callClaim<int (*)(void*, float*)>("CRenderer::SetupBigBuildingVisibility", f[6], (void*)fab(1), &d);
             return num(a) + "," + num(b) + "," + num(e) + "," + fbits(d);
         },
         {"CALL CRenderer::SetupMapEntityVisibility", "CALL CRenderer::SetupEntityVisibility",
          "CALL CRenderer::SetupBigBuildingVisibility"}, {}},
        {"renderer scan+construct+request",
         [] { rendererSeed(); g_scanCoords = {{60, 60}, {15, 15}};
              // batch62: batch61 crash kedua sisi sesudah
              // VIRT@16(F5,ret=1) di ScanSectorList --
              // AsAtomicModelInfoPtr (slot2) hasil 1
              // di-deref Renderer.cpp:1158
              // At<uint16>(atomic,0x2C). Preset fab5,
              // pola loaders batch48. Hanya skrip ini
              // (render/visibility sudah lulus).
              virtPreset(2, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
              virtPreset(3, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
              // batch64: batch63 crash kedua sisi sesudah
              // VIRT@48(F5,ret=1) = slot6 GetTimeInfo
              // allVirt(1): ShouldModelBeStreamed (callback
              // RequestObjectsInFrustum) deref time=1.
              // Preset null: model tanpa time info, lanjut
              // ke m_pColModel fab6 ter-seed radius 2.
              virtPreset(6, {Preset{0, -1, 0, nullptr, 0, {0, 0, 0}}});
              // batch63: batch62 crash kedua sisi
              // last=CALL ScanWorld, want CWorldScan sink
              // hilang. ScanWorld membaca RwCamera dari
              // TheCamera+0x930 (Renderer.cpp RwCamera())
              // lalu farClip+0xAC; field itu tak ter-seed
              // (nol) -> deref null sebelum sink pertama.
              // fab4 sudah RwCamera fabrikasi commonSeed
              // (farClip 300@+0xAC, frame+8=fab4, mat+0x20).
              gptr("TheCamera", 0x930, 4); },
         [](const std::vector<void*>& f) {
             using V = void (*)(); using VII = void (*)(int, int);
             callClaimVoid("CRenderer::ScanSectorList", f[7], [](void* fn){ reinterpret_cast<VII>(fn)(60, 60); });
             callClaimVoid("CRenderer::ScanBigBuildingList", f[8], [](void* fn){ reinterpret_cast<VII>(fn)(15, 15); });
             callClaimVoid("CRenderer::ScanWorld", f[9], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CRenderer::ConstructRenderList", f[10], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CRenderer::ConstructReflectionList", f[11], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CRenderer::RequestObjectsInFrustum", f[12], [](void* fn){ reinterpret_cast<void (*)(void*, int)>(fn)(fab(9), 1); });
             Vec3 dir{0, 1, 0};
             callClaimVoid("CRenderer::RequestObjectsInDirection", f[13], [&](void* fn){ reinterpret_cast<void (*)(const Vec3&, float, int)>(fn)(dir, 100.0f, 1); });
             return std::string("ok");
         },
         {"CALL CRenderer::ScanSectorList", "CALL CRenderer::ScanBigBuildingList",
          "CALL CRenderer::ScanWorld", "CWorldScan::ScanWorld[sink]", "callback-literal(60,60)",
          "CALL CRenderer::ConstructRenderList", "CALL CRenderer::ConstructReflectionList",
          "CALL CRenderer::RequestObjectsInFrustum", "CALL CRenderer::RequestObjectsInDirection",
          "CB:CRenderer::ScanSectorList_RequestModels"}, {}},
        {"renderer variants+mutasi",
         [] {
             rendererSeed();
             gw<int32_t>("_ZN9CRenderer23ms_nNoOfVisibleEntitiesE", 0, 0);
             gw<int32_t>("_ZN9CRenderer19ms_nNoOfVisibleLodsE", 0, 0);
             at<uint64_t>(fab(1), 0x28) = 0x01;
             g_hookLabel = "RwRenderStateSet";
             g_hook = [] { at<uint8_t>(fab(1), 0x100) = 0x5A; };
         },
         [](const std::vector<void*>& f) {
             using V = void (*)();
             callClaimVoid("CRenderer::RenderRoads", f[1], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CRenderer::RenderEverythingBarRoads", f[2], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CRenderer::PreRender", f[3], [](void* fn){ reinterpret_cast<V>(fn)(); });
             float d = 500.0f;
             int a = callClaim<int (*)(void*, float*)>("CRenderer::SetupEntityVisibility", f[5], (void*)fab(2), &d);
             callClaimVoid("CRenderer::ScanSectorList", f[7], [](void* fn){ reinterpret_cast<void (*)(int,int)>(fn)(-1, 200); });
             callClaimVoid("CRenderer::ScanBigBuildingList", f[8], [](void* fn){ reinterpret_cast<void (*)(int,int)>(fn)(99, 99); });
             return num(a) + "," + fbits(d);
         },
         {"CALL CRenderer::RenderRoads", "mutasi/reentransi@RwRenderStateSet",
          "CALL CRenderer::ScanSectorList"}, {}},
    };
    runScripts(c, claims, 14, scripts, "renderer");
}

DT_TEST(batch3_coremath, batch3_coremath_world,
"_ZN6CWorld33RemoveEntityInsteadOfProcessingItEP7CEntity",
        "_ZN6CWorld15ClearForRestartEv",
        "_ZN6CWorld19RemoveStaticObjectsEv",
        "_ZN6CWorld23ProcessAttachedEntitiesEv",
        "_ZN6CWorld8ShutDownEv",
        "_ZN6CWorld26ClearExcitingStuffFromAreaERK7CVectorfh",
        "_ZN6CWorld26TriggerExplosionSectorListER8CPtrListRK7CVectorffP7CEntityS6_bf",
        "_ZN6CWorld16TriggerExplosionERK7CVectorffP7CEntityS4_bf") {
    static Claim claims[] = {
        {"_ZN6CWorld33RemoveEntityInsteadOfProcessingItEP7CEntity", 0x50C6BC},
        {"_ZN6CWorld15ClearForRestartEv", 0x5073F0},
        {"_ZN6CWorld19RemoveStaticObjectsEv", 0x510B18},
        {"_ZN6CWorld23ProcessAttachedEntitiesEv", 0x50C788},
        {"_ZN6CWorld8ShutDownEv", 0x506EE4},
        {"_ZN6CWorld26ClearExcitingStuffFromAreaERK7CVectorfh", 0x510E34},
        {"_ZN6CWorld26TriggerExplosionSectorListER8CPtrListRK7CVectorffP7CEntityS6_bf", 0x50B0F4},
        {"_ZN6CWorld16TriggerExplosionERK7CVectorffP7CEntityS4_bf", 0x50AF60},
    };
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 8, patches, grestore, {}, "world")) return;
    auto seed = [] {
        commonSeed(); allVirt(1);
        entitySeed(12, 2, 400, 0x81, 0, 0, 0);
        // batch56: m_nPedType fab12+0x720=4 (non-player).
        // batch55 clear area logdiff@7 orig GetPedsGroup(F15)
        // +RemovePed vs rev CanBeDeleted(F12): rev IsPlayer
        // inline membaca pedType 0 -> player -> skip ped;
        // orig IsPlayer sink preset 0 -> lanjut. Seed 4
        // menyamakan cabang (IsPlayer false kedua sisi).
        at<int32_t>(fab(12), 0x720) = 4;
        setPtr(12, 0x150, 17);
        poolSeed("_ZN6CPools11ms_pPedPoolE", 11, 12, 13, 1);
        poolSeed("_ZN6CPools15ms_pVehiclePoolE", 11, 12, 13, 1);
        poolSeed("_ZN6CPools14ms_pObjectPoolE", 11, 12, 13, 1);
        nodeSeed(7, 2); sectorList(60, 60, 0, 7);
        nodeSeed(8, 17); sectorList(60, 60, 4, 8);
        std::memset(fab(3), 0, 0x40); setPtr(3, 0, 7);
        pInt("CPed::CanBeDeleted", {1});
        pInt("CVehicle::CanBeDeleted", {1});
    };
    std::vector<Script> scripts = {
        {"world remove+clear+static+attached", seed,
         [](const std::vector<void*>& f) {
             using V = void (*)();
             callClaimVoid("CWorld::RemoveEntityInsteadOfProcessingIt", f[0], [](void* fn){ reinterpret_cast<void (*)(void*)>(fn)(fab(2)); });
             callClaimVoid("CWorld::RemoveEntityInsteadOfProcessingIt", f[0], [](void* fn){ reinterpret_cast<void (*)(void*)>(fn)(fab(15)); });
             callClaimVoid("CWorld::ClearForRestart", f[1], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CWorld::RemoveStaticObjects", f[2], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CWorld::ProcessAttachedEntities", f[3], [](void* fn){ reinterpret_cast<V>(fn)(); });
             return std::string("ok");
         },
         {"CALL CWorld::RemoveEntityInsteadOfProcessingIt", "CALL CWorld::ClearForRestart",
          "CALL CWorld::RemoveStaticObjects", "CALL CWorld::ProcessAttachedEntities"}, {}},
        // batch54: dipisah seed segar per klaim (saran
        // batch53). A/B batch53 skrip gabungan: ekor
        // log beda urutan orig GetPedsGroup(F15) vs
        // rev CanBeDeleted(F12) sesudah ShutDown
        // mengubah state pool/sektor yang dibaca
        // ClearExciting; pisah membuktikan carryover
        // vs beda source per klaim.
        {"world shutdown", seed,
         [](const std::vector<void*>& f) {
             using V = void (*)();
             callClaimVoid("CWorld::ShutDown", f[4], [](void* fn){ reinterpret_cast<V>(fn)(); });
             return std::string("ok");
         },
         {"CALL CWorld::ShutDown"}, {}},
        {"world clear area", seed,
         [](const std::vector<void*>& f) {
             Vec3 pos{0, 0, 0};
             callClaimVoid("CWorld::ClearExcitingStuffFromArea", f[5], [&](void* fn){ reinterpret_cast<void (*)(const Vec3&, float, unsigned char)>(fn)(pos, 50.0f, 1); });
             return std::string("ok");
         },
         {"CALL CWorld::ClearExcitingStuffFromArea"}, {}},
        {"world explosion+mutasi",
         [seed] { seed(); g_hookLabel = "CObject::TryToExplode";
                  g_hook = [] { at<uint8_t>(fab(2), 0x100) = 0x33; }; },
         [](const std::vector<void*>& f) {
             Vec3 pos{10, 0, 0};
             using TrigList = void (*)(void*, const Vec3&, float, float, void*, void*, bool, float);
             callClaimVoid("CWorld::TriggerExplosionSectorList", f[6], [&](void* fn){ reinterpret_cast<TrigList>(fn)(fab(3), pos, 20.0f, 5.0f, fab(1), fab(2), true, 1.0f); });
             using Trig = void (*)(const Vec3&, float, float, void*, void*, bool, float);
             callClaimVoid("CWorld::TriggerExplosion", f[7], [&](void* fn){ reinterpret_cast<Trig>(fn)(pos, 20.0f, 5.0f, fab(1), fab(2), false, 1.0f); });
             return std::string("ok");
         },
         {"CALL CWorld::TriggerExplosionSectorList", "CALL CWorld::TriggerExplosion"}, {}},
    };
    runScripts(c, claims, 8, scripts, "world");
}

DT_TEST(batch3_coremath, batch3_coremath_entity,
"_ZN7CEntity25ModifyMatrixForTreeInWindEv",
        "_ZN7CEntity14DestroyEffectsEv",
        "_ZN7CEntity24GetIsBoundingBoxOnScreenEv",
        "_ZN7CEntity3AddERK5CRect",
        "_ZN7CEntity6RemoveEv",
        "_ZN7CEntity13CreateEffectsEv",
        "_ZN7CEntity16AttachToRwObjectEP8RwObjectb",
        "_ZN7CEntity14CreateRwObjectEv",
        "_ZN7CEntity9PreRenderEv") {
    static Claim claims[] = {
        {"_ZN7CEntity25ModifyMatrixForTreeInWindEv", 0x4CC980},
        {"_ZN7CEntity14DestroyEffectsEv", 0x4CB0D0},
        {"_ZN7CEntity24GetIsBoundingBoxOnScreenEv", 0x4CD360},
        {"_ZN7CEntity3AddERK5CRect", 0x4CD5C0},
        {"_ZN7CEntity6RemoveEv", 0x4CD888},
        {"_ZN7CEntity13CreateEffectsEv", 0x4CAAF0},
        {"_ZN7CEntity16AttachToRwObjectEP8RwObjectb", 0x4CB494},
        {"_ZN7CEntity14CreateRwObjectEv", 0x4CB298},
        {"_ZN7CEntity9PreRenderEv", 0x4CBDC0},
    };
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 9, patches, grestore,
                   {"_ZN7CEntity22ProcessLightsForEntityEv"}, "entity")) return;
    auto seed = [] {
        commonSeed(); allVirt(1);
        // Slot 11 (+0x58) CreateInstance harus pointer:
        // allVirt(1) membuat m_pRwObject=1 lalu crash
        // RwObjectMatrix (JSONL last=VIRT@88 ret=1).
        virtPreset(11, {Preset{0, 4, 0, nullptr, 0, {0, 0, 0}}});
        // batch56: slot 2/3 (AsAtomic/AsDamage, VIRT@16)
        // return mi fabrikasi: batch55 entity crash kedua
        // sisi sesudah VIRT@16(F5,ret=1) di-deref.
        virtPreset(2, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
        virtPreset(3, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
        at<uint8_t>(fab(5), 0x27) = 1;
        std::memset(fab(14), 0, 0x200);
        fab(14)[0] = 1; fab(14)[4] = 1; fab(14)[8] = 1; fab(14)[12] = 1;
        pFab("CBaseModelInfo::Get2dEffect", {{14, 0}});
        pFab("CEntity::GetColModel", {{6, 0}});
        pFab("RwFrameCreate", {{4, 0}});
        // batch57: CreateRoadsignAtomic harus return
        // atomic fabrikasi: batch56 entity rw+prerender
        // crash kedua sisi sesudah sink itu ret=null
        // (hasil di-deref CreateRwObject).
        pFab("CCustomRoadsignMgr::CreateRoadsignAtomic",
             {{4, 0}});
        float* rect = reinterpret_cast<float*>(fab(19));
        rect[0] = -10; rect[1] = -10; rect[2] = 10; rect[3] = 10;
        gw<float>("_ZN8CWeather4WindE", 0, 0.5f);
    };
    std::vector<Script> scripts = {
        {"entity wind+destroy+bbox+add+remove", seed,
         [](const std::vector<void*>& f) {
             using VE = void (*)(void*);
             callClaimVoid("CEntity::ModifyMatrixForTreeInWind", f[0], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             callClaimVoid("CEntity::DestroyEffects", f[1], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             int bb = callClaim<int (*)(void*)>("CEntity::GetIsBoundingBoxOnScreen", f[2], (void*)fab(1));
             callClaimVoid("CEntity::Add", f[3], [](void* fn){ reinterpret_cast<void (*)(void*, void*)>(fn)(fab(1), fab(19)); });
             callClaimVoid("CEntity::Remove", f[4], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             return num(bb);
         },
         {"CALL CEntity::ModifyMatrixForTreeInWind", "CALL CEntity::DestroyEffects",
          "CBaseModelInfo::Get2dEffect[sink]", "CALL CEntity::GetIsBoundingBoxOnScreen",
          "CALL CEntity::Add", "CALL CEntity::Remove"}, {}},
        // batch56: dipecah (crash VIRT@16 batch55 menutupi
        // CreateRwObject/PreRender).
        {"entity create+attach", seed,
         [](const std::vector<void*>& f) {
             using VE = void (*)(void*);
             callClaimVoid("CEntity::CreateEffects", f[5], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             callClaimVoid("CEntity::AttachToRwObject", f[6], [](void* fn){ reinterpret_cast<void (*)(void*, void*, bool)>(fn)(fab(1), fab(4), true); });
             return std::string("ok");
         },
         {"CALL CEntity::CreateEffects", "CALL CEntity::AttachToRwObject"}, {}},
        {"entity rw+prerender", seed,
         [](const std::vector<void*>& f) {
             using VE = void (*)(void*);
             int rw = callClaim<int (*)(void*)>("CEntity::CreateRwObject", f[7], (void*)fab(1));
             at<uint8_t>(fab(5), 0x27) = 0;
             callClaimVoid("CEntity::PreRender", f[8], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             return num(rw);
         },
         {"CALL CEntity::CreateRwObject", "CALL CEntity::PreRender"}, {}},
        {"entity variants+mutasi",
         [seed] {
             seed();
             fab(14)[0] = 7; fab(14)[4] = 7; fab(14)[8] = 7; fab(14)[12] = 7;
             gw<float>("_ZN8CWeather4WindE", 0, 5.0f);
             g_hookLabel = "CBaseModelInfo::Get2dEffect";
             g_hook = [] { fab(14)[0] = 3; };
         },
         [](const std::vector<void*>& f) {
             using VE = void (*)(void*);
             callClaimVoid("CEntity::ModifyMatrixForTreeInWind", f[0], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             callClaimVoid("CEntity::DestroyEffects", f[1], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             callClaimVoid("CEntity::CreateEffects", f[5], [](void* fn){ reinterpret_cast<VE>(fn)(fab(1)); });
             at<uint8_t>(fab(5), 0x27) = 0;
             callClaimVoid("CEntity::PreRender", f[8], [](void* fn){ reinterpret_cast<VE>(fn)(fab(2)); });
             return std::string("ok");
         },
         {"CALL CEntity::DestroyEffects", "mutasi/reentransi@CBaseModelInfo::Get2dEffect",
          "CALL CEntity::PreRender"}, {}},
    };
    runScripts(c, claims, 9, scripts, "entity");
}

DT_TEST(batch3_coremath, batch3_coremath_physical,
"_ZN9CPhysical22ProcessEntityCollisionEP7CEntityP9CColPoint",
        "_ZN9CPhysical12RemoveAndAddEv",
        "_ZN9CPhysical22ProcessShiftSectorListEii",
        "_ZN9CPhysical17ApplyCollisionAltEP7CEntityR9CColPointRfR7CVectorS6_",
        "_ZN9CPhysical14ApplyCollisionEPS_R9CColPointRfS3_",
        "_ZN9CPhysical18ApplySoftCollisionEPS_R9CColPointRfS3_") {
    static Claim claims[] = {
        {"_ZN9CPhysical22ProcessEntityCollisionEP7CEntityP9CColPoint", 0x4E9A48},
        {"_ZN9CPhysical12RemoveAndAddEv", 0x4E08D0},
        {"_ZN9CPhysical22ProcessShiftSectorListEii", 0x4E4D90},
        {"_ZN9CPhysical17ApplyCollisionAltEP7CEntityR9CColPointRfR7CVectorS6_", 0x4E7108},
        {"_ZN9CPhysical14ApplyCollisionEPS_R9CColPointRfS3_", 0x4E583C},
        {"_ZN9CPhysical18ApplySoftCollisionEPS_R9CColPointRfS3_", 0x4E7A5C},
    };
    PatchSet patches; GlobalRestore grestore;
    // batch55: GetBoundCentre(CVector&) di-exclude --
    // TERAMATI batch54 logdiff@8 orig sink itu (centre
    // preset perekam 1,2,3) vs rev operator*(mat,vec)
    // centre asli 0,0,0: orig RemoveAndAdd/GetBoundRect
    // memanggil overload out lewat PLT, rev meng-inline
    // GetBoundRect + overload tanpa argumen. Badan asli
    // kedua sisi (exclude simetris) menghitung centre
    // yang sama lewat operator* sink di seberangnya;
    // GetBoundCentre sendiri tidak diklaim di case ini.
    if (!setupCase(c, claims, 6, patches, grestore,
                   {"_ZN9CPhysical10ApplyForceE7CVectorS0_b",
                    "_ZN9CPhysical8GetSpeedE7CVector",
                    // batch56: GetIsTouching(vec,float) exclude
                    // simetris: batch55 logdiff@9 orig sink
                    // GetIsTouching(F2,0,2.0,ret=0) vs rev -
                    // (inline di ProcessEntityCollision).
                    // Badan asli: centre fab2 (10,0,0) vs titik
                    // 0 radius col 2+2 -> false kedua sisi.
                    "_ZNK7CEntity13GetIsTouchingERK7CVectorf",
                    // batch57: operator*(CMatrix,CVector)
                    // exclude simetris: batch56 physical
                    // logdiff@9 orig operator*(mat,0,ret=0)
                    // vs rev - -- GetIsTouching asli (batch56)
                    // memanggilnya lewat PLT di orig, rev
                    // meng-inline. Badan asli menghitung
                    // centre yang sama kedua sisi.
                    "_ZmlRK7CMatrixRK7CVector",
                    "_ZNK7CEntity14GetBoundCentreER7CVector"},
                   "physical")) return;
    auto seed = [] {
        commonSeed(); allVirt(1);
        physSeed(1, 4, 0, 100.0f);
        physSeed(2, 2, 0, 1000.0f);
        colPointSeed(3, 0.5f);
        nodeSeed(7, 2); sectorList(60, 60, 4, 7);
        nodeSeed(8, 2); sectorList(60, 60, 2, 8);
    };
    std::vector<Script> scripts = {
        {"physical process collision+removeadd+shift", seed,
         [](const std::vector<void*>& f) {
             int a = callClaim<int (*)(void*, void*, void*)>("CPhysical::ProcessEntityCollision", f[0], (void*)fab(1), (void*)fab(2), (void*)fab(3));
             callClaimVoid("CPhysical::RemoveAndAdd", f[1], [](void* fn){ reinterpret_cast<void (*)(void*)>(fn)(fab(1)); });
             callClaimVoid("CPhysical::ProcessShiftSectorList", f[2], [](void* fn){ reinterpret_cast<void (*)(void*, int, int)>(fn)(fab(1), 60, 60); });
             return num(a);
         },
         {"CALL CPhysical::ProcessEntityCollision", "CCollision::ProcessColModels[sink]",
          "CALL CPhysical::RemoveAndAdd", "CALL CPhysical::ProcessShiftSectorList"}, {}},
        {"physical apply alt+collision+soft", seed,
         [](const std::vector<void*>& f) {
             float imp = 0, imp2 = 0;
             std::memset(fab(19), 0, 24); std::memset(fab(20), 0, 24);
             bool a = callClaim<bool (*)(void*, void*, void*, float*, void*, void*)>("CPhysical::ApplyCollisionAlt", f[3], (void*)fab(1), (void*)fab(2), (void*)fab(3), &imp, (void*)fab(19), (void*)fab(20));
             bool b = callClaim<bool (*)(void*, void*, void*, float*, float*)>("CPhysical::ApplyCollision", f[4], (void*)fab(1), (void*)fab(2), (void*)fab(3), &imp, &imp2);
             bool d = callClaim<bool (*)(void*, void*, void*, float*, float*)>("CPhysical::ApplySoftCollision", f[5], (void*)fab(1), (void*)fab(2), (void*)fab(3), &imp, &imp2);
             return num(a) + "," + num(b) + "," + num(d) + "," + fbits(imp);
         },
         {"CALL CPhysical::ApplyCollisionAlt", "CALL CPhysical::ApplyCollision",
          "CALL CPhysical::ApplySoftCollision"}, {}},
        {"physical variants+mutasi",
         [seed] {
             seed(); physSeed(1, 3, 1u << 4, 80.0f); colPointSeed(3, 0.05f);
             g_hookLabel = "CCollision::ProcessColModels";
             g_hook = [] { at<float>(fab(3), 0x28) = 0.25f; };
         },
         [](const std::vector<void*>& f) {
             int a = callClaim<int (*)(void*, void*, void*)>("CPhysical::ProcessEntityCollision", f[0], (void*)fab(1), (void*)fab(15), (void*)fab(3));
             float imp = 0, imp2 = 0;
             bool b = callClaim<bool (*)(void*, void*, void*, float*, float*)>("CPhysical::ApplyCollision", f[4], (void*)fab(1), (void*)fab(2), (void*)fab(3), &imp, &imp2);
             bool d = callClaim<bool (*)(void*, void*, void*, float*, float*)>("CPhysical::ApplySoftCollision", f[5], (void*)fab(1), (void*)fab(2), (void*)fab(3), &imp, &imp2);
             return num(a) + "," + num(b) + "," + num(d);
         },
         {"CALL CPhysical::ProcessEntityCollision",
          "mutasi/reentransi@CCollision::ProcessColModels"}, {}},
    };
    runScripts(c, claims, 6, scripts, "physical");
}

DT_TEST(batch3_coremath, batch3_coremath_firerope,
"_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah",
        "_ZN12CFireManager9StartFireEP7CEntityS1_fhja",
        "_ZN12CFireManager24ExtinguishPointWithWaterE7CVectorff",
        "_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf",
        "_ZN5CRope23CreateHookObjectForRopeEv",
        "_ZN5CRope12PickUpObjectEP7CEntity",
        "_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali") {
    static Claim claims[] = {
        {"_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah", 0x4D45B0},
        {"_ZN12CFireManager9StartFireEP7CEntityS1_fhja", 0x4D48E0},
        {"_ZN12CFireManager24ExtinguishPointWithWaterE7CVectorff", 0x4D4E80},
        {"_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf", 0x4D4C6C},
        {"_ZN5CRope23CreateHookObjectForRopeEv", 0x4F9BA8},
        {"_ZN5CRope12PickUpObjectEP7CEntity", 0x4FA508},
        {"_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali", 0x4F96D8},
    };
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 7, patches, grestore, {}, "firerope")) return;
    auto seed = [] {
        commonSeed(); allVirt(1); physSeed(1, 4, 0, 100.0f);
        // batch58: nol-kan seluruh gFireManager (3368B =
        // 60 fire x 0x38 + ekor) sebelum seed fire pertama:
        // sisa 59 fire snapshot global tak ter-seed bisa
        // aktif dengan entity/lokasi sampah -> crash kedua
        // sisi sesudah Play di fire berikutnya (batch57
        // extinguish sig11 orig / sig6 rev).
        for (size_t off = 0; off + 8 <= 3368; off += 8)
            gw<uint64_t>("gFireManager", off, 0);
        gw<uint8_t>("gFireManager", 0, 1);
        gw<float>("gFireManager", 4, 0.0f); gw<float>("gFireManager", 8, 0.0f);
        gw<float>("gFireManager", 12, 0.0f); gptr("gFireManager", 0x10, 1);
        gw<float>("gFireManager", 0x24, 1.0f);
        std::memset(fab(22), 0, 0x400);
        for (int i = 0; i < 32; ++i) {
            at<float>(fab(22), i * 12) = (float)i;
            at<float>(fab(22), i * 12 + 8) = 10.0f;
        }
        at<uint32_t>(fab(22), 0x300) = 7;
        at<float>(fab(22), 0x30C) = 20.0f; at<float>(fab(22), 0x310) = 0.5f;
        setPtr(22, 0x318, -1); setPtr(22, 0x320, -1); setPtr(22, 0x328, -1);
        // batch56: g_fx+0x48 smoke system fab14: tanpa seed
        // AddParticle this=null kedua sisi (batch55).
        gptr("g_fx", 0x48, 14);
        pFab("FxManager_c::CreateFxSystem", {{14, 0}});
        pFab("FxManager_c::FindFxSystemBP", {{14, 0}});
    };
    std::vector<Script> scripts = {
        // batch56: dipecah per klaim (crash sesudah Play +
        // logdiff AddParticle batch55 di Extinguish menutupi
        // StartFire; seed segar: fire aktif pertama saja).
        {"fire start vec", seed,
         [](const std::vector<void*>& f) {
             Vec3 pos{0, 0, 0}; void* mgr = globalPtr("gFireManager");
             void* a = callClaim<void* (*)(void*, Vec3, float, unsigned char, void*, unsigned, signed char, unsigned char)>("CFireManager::StartFire#vec", f[0], mgr, pos, 5.0f, (unsigned char)1, (void*)fab(1), 0u, (signed char)0, (unsigned char)1);
             return ptrTag(a);
         },
         {"CALL CFireManager::StartFire#vec", "rand[sink]"}, {}},
        {"fire start entity", seed,
         [](const std::vector<void*>& f) {
             void* mgr = globalPtr("gFireManager");
             void* b = callClaim<void* (*)(void*, void*, void*, float, unsigned char, unsigned, signed char)>("CFireManager::StartFire#entity", f[1], mgr, (void*)fab(16), (void*)fab(1), 5.0f, (unsigned char)1, 0u, (signed char)0);
             return ptrTag(b);
         },
         {"CALL CFireManager::StartFire#entity"}, {}},
        {"fire extinguish water",
         [seed] { seed();
             // batch57: strength 10 (bukan 1.0): damage
             // kecil tak mengubah bagian int -> tak ada
             // KillFx/CreateFireFx/Play yang crash kedua
             // sisi sesudah Play (batch56 sig11/sig6).
             // batch58: 10.0 persis integer justru berubah
             // int oleh damage 1/50*0.5=0.01 (10 -> 9.99);
             // 10.5 -> 10.49 int tetap 10.
             gw<float>("gFireManager", 0x24, 10.5f); },
         [](const std::vector<void*>& f) {
             Vec3 pos{0, 0, 0}; void* mgr = globalPtr("gFireManager");
             callClaimVoid("CFireManager::ExtinguishPointWithWater", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, Vec3, float, float)>(fn)(mgr, pos, 5.0f, 1.0f); });
             return std::string("ok");
         },
         {"CALL CFireManager::ExtinguishPointWithWater"}, {}},
        {"creeping+rope hook+pickup+register", seed,
         [](const std::vector<void*>& f) {
             Vec3 pos{0, 0, 0};
             callClaimVoid("CCreepingFire::TryToStartFireAtCoors", f[3], [&](void* fn){ reinterpret_cast<void (*)(Vec3, signed char, bool, bool, float)>(fn)(pos, 1, true, false, 1.0f); });
             callClaimVoid("CRope::CreateHookObjectForRope", f[4], [](void* fn){ reinterpret_cast<void (*)(void*)>(fn)(fab(22)); });
             setPtr(22, 0x320, 17);
             callClaimVoid("CRope::PickUpObject", f[5], [](void* fn){ reinterpret_cast<void (*)(void*, void*)>(fn)(fab(22), fab(2)); });
             callClaimVoid("CRopes::RegisterRope", f[6], [&](void* fn){ reinterpret_cast<void (*)(unsigned long long, unsigned, Vec3, bool, unsigned char, bool, void*, int)>(fn)(123ull, 1u, pos, true, (unsigned char)1, false, fab(1), 0); });
             return std::string("ok");
         },
         {"CALL CCreepingFire::TryToStartFireAtCoors", "CWorld::ProcessVerticalLine[sink]",
          "CALL CRope::CreateHookObjectForRope", "CALL CRope::PickUpObject",
          "CALL CRopes::RegisterRope"}, {}},
        {"firerope variants+mutasi",
         [seed] {
             seed(); g_waterPreset = 10.0f;
             setPtr(22, 0x320, 17); setPtr(22, 0x328, 2);
             g_hookLabel = "rand"; g_hook = [] { at<uint8_t>(fab(22), 0x100) = 0x44; };
         },
         [](const std::vector<void*>& f) {
             Vec3 pos{100, 100, 0}; void* mgr = globalPtr("gFireManager");
             void* a = callClaim<void* (*)(void*, Vec3, float, unsigned char, void*, unsigned, signed char, unsigned char)>("CFireManager::StartFire#vec", f[0], mgr, pos, 5.0f, (unsigned char)1, (void*)nullptr, 0u, (signed char)0, (unsigned char)1);
             callClaimVoid("CRope::PickUpObject", f[5], [](void* fn){ reinterpret_cast<void (*)(void*, void*)>(fn)(fab(22), fab(2)); });
             callClaimVoid("CRopes::RegisterRope", f[6], [&](void* fn){ reinterpret_cast<void (*)(unsigned long long, unsigned, Vec3, bool, unsigned char, bool, void*, int)>(fn)(123ull, 1u, pos, false, (unsigned char)2, true, fab(1), 1); });
             return ptrTag(a);
         },
         {"CALL CFireManager::StartFire#vec", "CALL CRope::PickUpObject",
          "CALL CRopes::RegisterRope"}, {}},
    };
    runScripts(c, claims, 7, scripts, "firerope");
}

DT_TEST(batch3_coremath, batch3_coremath_loaders,
"_ZN11CFileLoader22FindRelatedModelInfoCBEP8RpAtomicPv",
        "_ZN11CFileLoader18LoadObjectInstanceEPKc",
        "_ZN11CFileLoader18LoadObjectInstanceEP19CFileObjectInstancePKc",
        "_ZN11CPopulation13LoadPedGroupsEv",
        "_ZN10CStreaming11ReadIniFileEv",
        "_ZN17CVehicleModelInfo18LoadVehicleColoursEv",
        "_ZN17CVehicleModelInfo19LoadVehicleUpgradesEv",
        "_ZN17CVehicleModelInfo15SetupCommonDataEv",
        "_ZN11CObjectData10InitialiseEPcb",
        "_ZN10CStreaming15LoadCdDirectoryEv",
        "_ZN10CStreaming15LoadCdDirectoryEPKci") {
    static Claim claims[] = {
        {"_ZN11CFileLoader22FindRelatedModelInfoCBEP8RpAtomicPv", 0x5546C8},
        {"_ZN11CFileLoader18LoadObjectInstanceEPKc", 0x4D206C},
        {"_ZN11CFileLoader18LoadObjectInstanceEP19CFileObjectInstancePKc", 0x4D20FC},
        {"_ZN11CPopulation13LoadPedGroupsEv", 0x561674},
        {"_ZN10CStreaming11ReadIniFileEv", 0x55EC48},
        {"_ZN17CVehicleModelInfo18LoadVehicleColoursEv", 0x557D10},
        {"_ZN17CVehicleModelInfo19LoadVehicleUpgradesEv", 0x5582F8},
        {"_ZN17CVehicleModelInfo15SetupCommonDataEv", 0x553C18},
        {"_ZN11CObjectData10InitialiseEPcb", 0x5536AC},
        {"_ZN10CStreaming15LoadCdDirectoryEv", 0x55782C},
        {"_ZN10CStreaming15LoadCdDirectoryEPKci", 0x5578FC},
    };
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 11, patches, grestore,
                   {"_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_",
                    "_ZN14CStreamingInfo16SetCdPosnAndSizeEjj",
                    "_ZN17CVehicleModelInfo15AddWheelUpgradeEii",
                    "_ZN17CVehicleModelInfo18CLinkedUpgradeList14AddUpgradeLinkEss",
                    "_ZN17CVehicleModelInfo19LoadEnvironmentMapsEv",
                    "_ZN17CVehicleModelInfo8AddRemapEPKc"}, "loaders")) return;
    auto seed = [] {
        commonSeed(); allVirt(1);
        // batch48: virt AsAtomic(2)/AsDamage(3) harus
        // return mi fabrikasi, bukan 1 (allVirt) ->
        // crash FindRelatedModelInfoCB dua sisi.
        virtPreset(2, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
        virtPreset(3, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
        // batch56: slot 7 (VIRT@56) return pointer: batch55
        // loaders crash kedua sisi sesudah VIRT@56(F23,ret=1).
        virtPreset(7, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
        // batch57: SetModelIndexNoCreate adalah VIRT
        // sink (slot7) yang tidak menulis m_nModelIndex
        // entity arena (tetap 0); LoadObjectInstance
        // lalu membaca ms_modelInfoPtrs[0]->m_pColModel
        // -> crash kedua sisi sesudah VIRT@56 (batch56
        // loaders object instance line). Seed [0]=fab5.
        gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 0, 5);
        at<int16_t>(fab(5), 0x2A) = -1;
        pInt("CFileMgr::OpenFile", {123, 124, 125, 126, 127, 128});
        pStr("GetFrameNodeName", {"modela_dam"});
        pFab("RwTextureRead", {{4, 0}}); pFab("RwFrameCreate", {{4, 0}});
        pInt("CTxdStore::FindTxdSlot", {-1, 1}); pInt("CTxdStore::AddTxdSlot", {1});
        pInt("CColStore::FindColSlot", {-1}); pInt("CColStore::AddColSlot", {2});
        pInt("CIplStore::FindIplSlot", {-1}); pInt("CIplStore::AddIplSlot", {3});
        std::memset(fab(19), 0, 0x100);
        at<int32_t>(fab(19), 0) = 400;
        at<float>(fab(19), 8) = 1.0f; at<float>(fab(19), 12) = 2.0f;
        at<float>(fab(19), 16) = 3.0f; at<float>(fab(19), 32) = 1.0f;
        at<int32_t>(fab(19), 36) = -1;
        std::strcpy((char*)fab(20), "object.dat");
        gw<char>("_ZN10CStreaming8ms_filesE", 0, 'm');
        gw<char>("_ZN10CStreaming8ms_filesE", 1, 0);
        gw<uint8_t>("_ZN10CStreaming8ms_filesE", 40, 1);
        gw<uint32_t>("_ZN10CStreaming12ms_imageSizeE", 0, 4096);
    };
    std::vector<Script> scripts = {
        // batch56: dipecah per klaim (crash VIRT@56 batch55
        // menutupi LoadObjectInstance#instance).
        {"loaders related", [seed] { seed(); },
         [](const std::vector<void*>& f) {
             void* a = callClaim<void* (*)(void*, void*)>("CFileLoader::FindRelatedModelInfoCB", f[0], (void*)fab(4), (void*)nullptr);
             return ptrTag(a);
         },
         {"CALL CFileLoader::FindRelatedModelInfoCB", "GetFrameNodeName[sink]"}, {}},
        {"loaders object instance line", [seed] { seed(); },
         [](const std::vector<void*>& f) {
             void* b = callClaim<void* (*)(const char*)>("CFileLoader::LoadObjectInstance#line", f[1], "400 modela 0 1 2 3 0 0 0 1 -1");
             return ptrTag(b);
         },
         {"CALL CFileLoader::LoadObjectInstance#line"}, {}},
        {"loaders object instance", [seed] { seed(); },
         [](const std::vector<void*>& f) {
             void* d = callClaim<void* (*)(void*, const char*)>("CFileLoader::LoadObjectInstance#instance", f[2], (void*)fab(19), "modela");
             return ptrTag(d);
         },
         {"CALL CFileLoader::LoadObjectInstance#instance"}, {}},
        {"loaders pedgroups+ini+colours+upgrades",
         [seed] {
             seed();
             g_lines = {"modela modelb\n", "# comment\n", "memory 100", "vehicles 10", nullptr,
                        "col\n", "1 2 3 # red\n", "car\n", "modela 1 2\n", "end\n", nullptr,
                        "link\n", "modela modelb\n", "mods\n", "modela\n", "wheel\n", "modela 1\n", "end\n", nullptr};
         },
         [](const std::vector<void*>& f) {
             using V = void (*)();
             callClaimVoid("CPopulation::LoadPedGroups", f[3], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CStreaming::ReadIniFile", f[4], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CVehicleModelInfo::LoadVehicleColours", f[5], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CVehicleModelInfo::LoadVehicleUpgrades", f[6], [](void* fn){ reinterpret_cast<V>(fn)(); });
             return std::string("ok");
         },
         {"CALL CPopulation::LoadPedGroups", "CFileMgr::ReadLine[sink]",
          "CALL CStreaming::ReadIniFile", "CFileLoader::LoadLine[sink]",
          "CALL CVehicleModelInfo::LoadVehicleColours",
          "CALL CVehicleModelInfo::LoadVehicleUpgrades"}, {}},
        // batch63: script gabungan dipecah tiga (batch62
        // 1 fail fabdiff F5+0x6a8 ptr heap beda, F22+
        // 0x7f98 pola 0x80 orig vs ptr heap rev, +58
        // kata): split setupcommon/objectdata/
        // cddirectory melokalisasi penulis arena/alloc
        // tanpa normalisasi asing global. Seed/baris
        // sama seperti script gabungan batch58/59.
        {"loaders setupcommon+mutasi",
         [seed] {
             seed();
             g_lines = {"col\n", "1 2 3 # red\n", "end\n",
                        "car\n", "modela 1 2\n", "end\n", nullptr,
                        "link\n", "modela modelb\n", "end\n",
                        "mods\n", "modela modelb\n", "end\n",
                        "wheel\n", "0 modela\n", "end\n", nullptr};
             g_hookLabel = "CFileMgr::OpenFile";
             g_hook = [] { at<uint8_t>(fab(20), 0x40) = 0x55; };
         },
         [](const std::vector<void*>& f) {
             using V = void (*)();
             callClaimVoid("CVehicleModelInfo::SetupCommonData", f[7], [](void* fn){ reinterpret_cast<V>(fn)(); });
             return std::string("ok");
         },
         // batch64: AddRemap entry-hook (bukan badan asli)
         {"CALL CVehicleModelInfo::SetupCommonData",
          "CVehicleModelInfo::AddRemap[sink]"}, {}},
        {"loaders objectdata",
         [seed] {
             seed();
             g_lines = {"modela 100 100 0.99 0.1 50 0 1 0 0 2 0 0 "
                        "0 0 0 fxname 1 0 0 0 1 0 0\n",
                        nullptr};
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CObjectData::Initialise", f[8], [](void* fn){ reinterpret_cast<void (*)(char*, bool)>(fn)((char*)fab(20), true); });
             return std::string("ok");
         },
         {"CALL CObjectData::Initialise"}, {}},
        {"loaders cddirectory",
         [seed] { seed(); },
         [](const std::vector<void*>& f) {
             using V = void (*)();
             callClaimVoid("CStreaming::LoadCdDirectory#all", f[9], [](void* fn){ reinterpret_cast<V>(fn)(); });
             callClaimVoid("CStreaming::LoadCdDirectory#one", f[10], [](void* fn){ reinterpret_cast<void (*)(const char*, int)>(fn)("models.img", 0); });
             return std::string("ok");
         },
         {"CALL CStreaming::LoadCdDirectory#all",
          "CALL CStreaming::LoadCdDirectory#one",
          "OS_FileRead[sink]"}, {}},
    };
    runScripts(c, claims, 11, scripts, "loaders");
}

DT_TEST(batch3_coremath, batch3_coremath_playercam,
"_ZN11CPlayerInfo19EvaluateCarPositionEP7CEntityP4CPedfPfPP8CVehicle",
        "_ZN11CPlayerInfo21StreamParachuteWeaponEb",
        "_ZN11CPlayerInfo17FindObjectToStealEP4CPed",
        "_ZN7CCamera15LoadPathSplinesEy",
        "_ZN7CCamera21CalculateGroundHeightEj") {
    static Claim claims[] = {
        {"_ZN11CPlayerInfo19EvaluateCarPositionEP7CEntityP4CPedfPfPP8CVehicle", 0x4F01F4},
        {"_ZN11CPlayerInfo21StreamParachuteWeaponEb", 0x4ED738},
        {"_ZN11CPlayerInfo17FindObjectToStealEP4CPed", 0x4EF89C},
        {"_ZN7CCamera15LoadPathSplinesEy", 0x54DC14},
        {"_ZN7CCamera21CalculateGroundHeightEj", 0x4BA958},
    };
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 5, patches, grestore,
                   {"_ZN7CCamera21CalculateGroundHeightEj"}, "playercam")) return;
    auto seed = [] {
        commonSeed(); allVirt(1);
        std::memset(fab(21), 0, 0x400); setPtr(21, 0, 15);
        at<uint8_t>(fab(21), 0x1D0) = 0; at<uint32_t>(fab(21), 0x1D4) = 0;
        setPtr(15, 0x18, 9);
        nodeSeed(7, 17); sectorList(60, 60, 4, 7);
        at<uint8_t>(fab(17), 0x1A5) = 1;
        std::memset(fab(0), 0, 0x1000); setPtr(0, 0x18, 9);
        at<float>(fab(0), 0x10) = 10.0f;
        pInt("CGameLogic::IsCoopGameGoingOn", {0});
    };
    std::vector<Script> scripts = {
        {"playercam evaluate+parachute+steal", seed,
         [](const std::vector<void*>& f) {
             float score = -1.0f; void* best = nullptr; // batch47: skor 0 >= best memicu GetNearestCarDoor (kondisi orig >=, bukan <)
             callClaimVoid("CPlayerInfo::EvaluateCarPosition", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*, float, float*, void**)>(fn)(fab(21), fab(16), fab(15), 10.0f, &score, &best); });
             callClaimVoid("CPlayerInfo::StreamParachuteWeapon", f[1], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)(fab(21), true); });
             void* obj = callClaim<void* (*)(void*, void*)>("CPlayerInfo::FindObjectToSteal", f[2], (void*)fab(21), (void*)fab(15));
             return fbits(score) + "," + ptrTag(best) + "," + ptrTag(obj);
         },
         {"CALL CPlayerInfo::EvaluateCarPosition", "CCarEnterExit::GetNearestCarDoor[sink]",
          "CALL CPlayerInfo::StreamParachuteWeapon", "CALL CPlayerInfo::FindObjectToSteal"}, {}},
        {"playercam path splines+ground height",
         [seed] { seed();
             // batch56: posisi kamera jauh (mat fab9 tx=1000)
             // agar CalculateGroundHeight tidak kena cache
             // statics lastPos (batch55 ret orig 1,3,5 dari
             // statics lama vs rev 0,0,0 + want
             // ProcessVerticalLine hilang di orig).
             at<float>(fab(9), 0x30) = 1000.0f;
             // Baris spline 4 float/array + array ketiga:
             // batch55 alloc array ke-2 orig 20B (count1:
             // 4 float+1) vs rev 44B (10 float+1) -- formula
             // rev diperbaiki ke count*4 (Camera.cpp);
             // array ketiga menguji index2 di rerun.
             // batch57 varian: array ke-4 (index3, count1)
             // menguji formula count*10 index>=2 disasm
             // 0x54DD28 (alloc 44B diharapkan kedua sisi).
             g_lines = {"2", "0 0 0 1", "1 1 1 1", ";", "1",
                        "0 0 0 1", ";", "1", "2 2 2 1", ";",
                        "1", "3 3 3 1", nullptr}; },
         [](const std::vector<void*>& f) {
             unsigned long long r = callClaim<unsigned long long (*)(void*, unsigned long long)>("CCamera::LoadPathSplines", f[3], (void*)fab(0), 123ull);
             float h0 = callClaim<float (*)(void*, unsigned)>("CCamera::CalculateGroundHeight", f[4], (void*)fab(0), 0u);
             float h1 = callClaim<float (*)(void*, unsigned)>("CCamera::CalculateGroundHeight", f[4], (void*)fab(0), 1u);
             float h2 = callClaim<float (*)(void*, unsigned)>("CCamera::CalculateGroundHeight", f[4], (void*)fab(0), 2u);
             return num((long long)r) + "," + fbits(h0) + "," + fbits(h1) + "," + fbits(h2);
         },
         {"CALL CCamera::LoadPathSplines", "CFileLoader::LoadLine[sink]",
          "CALL CCamera::CalculateGroundHeight", "CWorld::ProcessVerticalLine[sink]"}, {}},
        {"playercam variants+mutasi",
         [seed] {
             seed(); at<uint8_t>(fab(21), 0x1D0) = 1; at<uint32_t>(fab(21), 0x1D4) = 1;
             g_colPresetCount = 0;
             g_hookLabel = "CWorld::ProcessVerticalLine";
             g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x66; };
         },
         [](const std::vector<void*>& f) {
             float score = 1.0f; void* best = fab(16);
             callClaimVoid("CPlayerInfo::EvaluateCarPosition", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*, float, float*, void**)>(fn)(fab(21), fab(16), fab(15), 100.0f, &score, &best); });
             callClaimVoid("CPlayerInfo::StreamParachuteWeapon", f[1], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)(fab(21), false); });
             float h = callClaim<float (*)(void*, unsigned)>("CCamera::CalculateGroundHeight", f[4], (void*)fab(0), 0u);
             return fbits(score) + "," + fbits(h);
         },
         {"CALL CPlayerInfo::EvaluateCarPosition", "CALL CPlayerInfo::StreamParachuteWeapon",
          "CALL CCamera::CalculateGroundHeight"}, {}},
    };
    runScripts(c, claims, 5, scripts, "playercam");
}

// Diag batch37 (0 klaim): setupCase penuh (semua sink,
// exclude simetris 6 sink tanpa slot rev) + resetScript +
// destruktor GlobalRestore/PatchSet, tanpa script klaim.
// Lulus = crash lama di script; crash/fail = setup/teardown.
DT_TEST(batch3_coremath, batch3_coremath_diag_setup) {
    static Claim claims[] = {
        {"_ZN9CRenderer9ScanWorldEv", 0x4F43BC},
    };
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b3cm diag checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 1, patches, grestore, {},
                   "diag"))
        return;
    c.check(true, "b3cm diag checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b3cm diag checkpoint sesudah resetScript");
}
