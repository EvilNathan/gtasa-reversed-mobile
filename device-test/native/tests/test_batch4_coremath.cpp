// Differential A/B BATCH4 Core/Math: 77 simbol,
// 164684 byte, 8 case, 24 skrip. HEAD 937a7a8 saat
// ditulis; verified 12.636/18.265, cases 15.870,
// ADB offline (tidak dipakai gelombang ini).
//
// Audit TERAMATI: ledger subsystem `Core/Math` sisa
// belum-terklaim regex DT_TEST = 97 baris, semua
// `reversed` (status-overrides diterapkan): 18 simbol
// ditolak per simbol batch1/2/3 tetap ditolak tanpa
// alasan baru dan TIDAK diklaim (AddTexDictionaries,
// CloseFile, RenderFadingInEntities,
// RenderFadingInUnderwaterEntities, TheGame,
// RenderMenus, InitialiseGame, DoRWStuffEndOfFrame,
// UpdateRpHAnim, PreRenderForGlassWindow,
// SetModelIndex, CEntity::Add(), Pump_SwapBuffers,
// PluginAttach, Render2dStuff, FrontendIdle,
// LoadEventIndices, IdleThread), 2 gdtor 4 byte nama
// duplikat tetap tidak diklaim, dan 77 simbol di bawah
// masing-masing tepat 1 baris ledger, belum terklaim
// regex sebelum file ini, dipanggil literal di body
// case-nya. Sesudah file ini sisa slice = 20 baris
// (18 ditolak + 2 gdtor), semua dengan alasan tercatat.
//
// Sudut sah: direct-bl/tail ke callee batch-ini,
// verified, atau terklaim jalan asli kedua sisi;
// sink PLT di seberang callee itu direkam GOT-recorder
// kedua DSO (608 sink closure transitif
// direct-bl dari disasm ab39a4ce; slot nama polos +
// rev_ + alias mangling rev pada tabel sink dipatch
// dan dipulihkan; setup gagal eksplisit bila fn orig
// bukan base+alamat ledger, slot sink orig/rev hilang,
// patch gagal, atau slot GOT global menunjuk storage
// selain yang di-seed). Klaim hanya caller batch-ini;
// divergensi callee menggagalkan case konservatif.
// Rantai batch-ini contoh: CCam::Process->Process_*,
// CCamera::Process/CamControl->CCam Process_*,
// CPhysical::ProcessCollision->SectorList/SimpleCar/
// Check/TestCollision/ProcessShift, CWorld::Process,
// Idle->RenderScene/RenderEffects/DisplayFPS/
// TemporaryFPSVisualization/DoRWStuffStartOfFrame*,
// AppEventHandler->Idle (event 26, param null).
// Gerbang jujur: Idle skrip param-null dan
// GetScreenFadeStatus=2 menggerbang Render2dStuff
// (ditolak) agar tidak jalan; AppEventHandler hanya
// event 0/21/22/24/25/26/99, bukan 9 PluginAttach
// atau 27 FrontendIdle (ditolak). Dua direct-bl ke
// stub 8 byte e843419@01a7_00002c7d_8168 (AimWeapon)
// dan e843419@01af_00002d10_299c (CEntity::Render)
// jalan asli, tidak diklaim, diungkap di sini.
// Gate/skeleton dan isi seberang sink tidak diklaim.
//
// Pola oracle: fabrikasi 24 buffer 0x8000 nol +
// field skrip (CCam/CCamera/entity/physical/ped/
// vehicle/model/col/node/pool/pad/playerinfo);
// vtable fabrikasi 64 slot mencatat slot virtual;
// global closure 669 entri di-seed in-place
// (storage orig base+alamat dynsym, storage rev
// rev_<nama> atau revName statis bila ada, selain itu
// bersama orig dan diungkap sebagai shared), snapshot
// hash ternormalisasi pasangan terurut, restore utuh
// sesudah case. Global .rodata/.data.rel.ro/_ZTV*
// keep (tidak di-nol-kan). Guard function-local
// static (_ZGV*) di-seed 1 dan storage static-nya
// masuk tabel global bila teralamat dynsym/dataref
// (termasuk WorkOutEnergyFromHunger). Trampolin asm
// menangkap x0-x7, d0-d7, 8 qword stack, x8 sret;
// handler mencatat argumen per signature demangle
// (ptr-tag/int/float bit/string/CVector/matrix hash),
// return preset per urutan panggilan (default sink
// pointer=fab22, float=1.0, int=0; register float
// selalu diisi preset), hook mutasi/reentransi sekali
// per skrip mutasi dengan flag g_inClaim/g_inRecorder
// disimpan/dipulihkan. Spec sink hasil demangle:
// method non-static diberi this 'p', kelas static
// dikenal tanpa this; spec yang meleset hanya
// menggeser log argumen simetris kedua sisi dan
// dinyatakan di sini, bukan klaim sink. libc
// sscanf/strtok/strcmp/strncmp/strcasecmp/strcpy/
// strncpy/strlen/strchr/strrchr/memcpy/memset/atoi/
// atof/acosf/asinf/atanf/atan2f/cosf/sinf/tanf/powf/
// modff/sprintf dan __cxa_guard_* TIDAK dipatch
// (jalan nyata kedua sisi); __stack_chk_fail tidak
// dipatch dan tidak boleh terpicu. Semantik tulis
// perekam dinyatakan eksplisit (emulasi deterministik,
// bukan klaim sink): alloc bump fabrikasi 23;
// ctorzero/loadline/readline/osfileread/getmodelinfo/
// colmodels/vertline/waterlevel/windmod/matrix-vector
// compute/scanworld-callback/qsort-noop sama seperti
// batch3. "asing" selalu gagal.
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so
// ab39a4ce (sha256 terverifikasi; alamat+ukuran sama
// ledger; hash terkunci 12527bfd BELUM TERBUKTI untuk
// rincian slot ini) + kompilasi NDK file ini saja.
// Tanpa divergensi terbukti, tanpa fix source
// gelombang ini.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya. Risiko
// setup: slot sink rev yang tidak direferensikan TU
// rev mana pun membuat setup case itu gagal eksplisit
// (bukan lulus diam-diam); global shared yang storage
// rev-nya tidak terekspos dapat membuat sisi rev
// membaca state tak ter-seed dan case gagal jujur.
//
// Klaim file ini (77, `reversed`):
//  batch4_coremath_cam (14, 46256 byte):
//   _ZN4CCam7ProcessEv 0x49EEBC 3440
//   _ZN4CCam20Process_FollowCar_SAERK7CVectorfffb 0x49FD38 7004
//   _ZN4CCam26Process_FollowPedWithMouseERK7CVectorfff 0x4A1894 2596
//   _ZN4CCam20Process_FollowPed_SAERK7CVectorfffb 0x4A22B8 7152
//   _ZN4CCam21Process_M16_1stPersonERK7CVectorfff 0x4A3EA8 5596
//   _ZN4CCam14Process_RocketERK7CVectorfffb 0x4A5484 1664
//   _ZN4CCam17Process_AimWeaponERK7CVectorfff 0x4A5B04 6364
//   _ZN4CCam16Process_WheelCamERK7CVectorfff 0x4A73E0 2168
//   _ZN4CCam17Process_1stPersonERK7CVectorfff 0x4A8118 1480
//   _ZN4CCam19ProcessPedsDeadBabyEv 0x4A86E0 1080
//   _ZN4CCam14Process_EditorERK7CVectorfff 0x4AA410 1360
//   _ZN4CCam25Process_1rstPersonPedOnPCERK7CVectorfff 0x4AA960 2048
//   _ZN4CCam19ProcessArrestCamOneEv 0x4AB160 3028
//   _ZN4CCam13Process_FlyByERK7CVectorfff 0x54E18C 1276
//  batch4_coremath_camdw (13, 23276 byte):
//   _ZN4CCam21Process_Cam_TwoPlayerEv 0x4A8B18 2072
//   _ZN4CCam38Process_Cam_TwoPlayer_InCarAndShootingEv 0x4A9330 2736
//   _ZN4CCam35Process_Cam_TwoPlayer_Separate_CarsEv 0x4A9DE0 1180
//   _ZN4CCam23Process_DW_HeliChaseCamEb 0x4AC06C 3080
//   _ZN4CCam20Process_DW_CamManCamEb 0x4ACC74 1880
//   _ZN4CCam19Process_DW_BirdyCamEb 0x4AD3CC 2392
//   _ZN4CCam26Process_DW_PlaneSpotterCamEb 0x4ADD24 1412
//   _ZN4CCam20Process_DW_PlaneCam1Eb 0x4AE2D0 1276
//   _ZN4CCam20Process_DW_PlaneCam2Eb 0x4AE7CC 1256
//   _ZN4CCam20Process_DW_PlaneCam3Eb 0x4AECB4 896
//   _ZN4CCam10LookBehindEv 0x4AF3EC 2052
//   _ZN4CCam9LookRightEb 0x4AFBF0 1732
//   _ZN4CCam18RotCamIfInFrontCarERK7CVectorf 0x4B42F8 1312
//  batch4_coremath_camera (13, 34276 byte):
//   _ZN7CCamera20CameraColDetAndReactEP7CVectorS1_ 0x4B09B4 1220
//   _ZN7CCamera15ImproveNearClipEP8CVehicleP4CPedP7CVectorS5_ 0x4B0E78 1056
//   _ZN7CCamera16AvoidTheGeometryERK7CVectorS2_RS0_f 0x4B391C 1828
//   _ZN7CCamera10CamControlEv 0x4B4C48 13048
//   _ZN7CCamera28ProcessObbeCinemaCameraPlaneEv 0x4B8274 588
//   _ZN7CCamera27ProcessObbeCinemaCameraHeliEv 0x4B84C0 608
//   _ZN7CCamera27ProcessObbeCinemaCameraBoatEv 0x4B8720 508
//   _ZN7CCamera28ProcessObbeCinemaCameraTrainEv 0x4B891C 496
//   _ZN7CCamera26ProcessObbeCinemaCameraCarEv 0x4B8B0C 496
//   _ZN7CCamera15StartTransitionEs 0x4B8D0C 1948
//   _ZN7CCamera7ProcessEv 0x4BAB78 4936
//   _ZN7CCamera23CopyCameraMatrixToRWCamEb 0x4BCA24 932
//   _ZN7CCamera20TryToStartNewCamModeEi 0x4BD64C 6612
//  batch4_coremath_worldphys (7, 12336 byte):
//   _ZN9CPhysical16ProcessCollisionEv 0x4E2668 1864
//   _ZN9CPhysical14CheckCollisionEv 0x4E2E30 416
//   _ZN9CPhysical26ProcessCollisionSectorListEii 0x4E2FD0 5360
//   _ZN9CPhysical36ProcessCollisionSectorList_SimpleCarEP13CRepeatSector 0x4E44C0 1396
//   _ZN9CPhysical12ProcessShiftEv 0x4E4A34 860
//   _ZN9CPhysical13TestCollisionEb 0x4E532C 268
//   _ZN6CWorld7ProcessEv 0x50BE40 2172
//  batch4_coremath_player (4, 9516 byte):
//   _ZN11CPlayerInfo7ProcessEi 0x4ED8B0 7420
//   _ZN11CPlayerInfo23WorkOutEnergyFromHungerEv 0x4EF5AC 660
//   _ZN11CPlayerInfo24FindClosestCarSectorListER8CPtrListP4CPedffffPfPP8CVehicle 0x4EFB2C 704
//   _ZN11CPlayerInfo14MakePlayerSafeEbf 0x4F0874 732
//  batch4_coremath_firerope (6, 12848 byte):
//   _ZN7CEntity6RenderEv 0x4CCF24 400
//   _ZN12CFireManager6UpdateEv 0x4D361C 1208
//   _ZN5CFire11ProcessFireEv 0x4D3AD4 2780
//   _ZN4CPad10UpdatePadsEv 0x4DB464 452
//   _ZN4CPad6UpdateEs 0x4DB63C 2420
//   _ZN5CRope6UpdateEv 0x4F7D1C 5588
//  batch4_coremath_loaders (10, 20948 byte):
//   _ZN11CFileLoader9LoadLevelEPKc 0x551CEC 1360
//   _ZN11CFileLoader15LoadObjectTypesEPKc 0x5525AC 944
//   _ZN11CFileLoader9LoadSceneEPKc 0x553DBC 2184
//   _ZN11CFileLoader12Load2dEffectEPKc 0x55598C 2292
//   _ZN10CStreaming5Init2Ev 0x5572F8 1332
//   _ZN14CTempColModels10InitialiseEv 0x55C464 3956
//   _ZN10CTimeCycle10InitialiseEb 0x55D4A0 2236
//   _ZN16CTaskSimpleFight13LoadMeleeDataEv 0x55EF0C 1408
//   _ZN16cHandlingDataMgr16LoadHandlingDataEv 0x55F898 3424
//   _ZN11CWeaponInfo14LoadWeaponDataEv 0x560EA8 1812
//  batch4_coremath_render (10, 5228 byte):
//   _Z10DisplayFPSv 0x4D79C4 448
//   _Z21DoRWStuffStartOfFramesssssss 0x4D7C28 300
//   _Z29DoRWStuffStartOfFrame_Horizonsssssss 0x4D7D54 324
//   _Z17NewTileRendererCBP8RwCameraiiPv 0x4D8158 1092
//   _Z11RenderSceneb 0x4D85FC 680
//   _Z13RenderEffectsv 0x4D88A8 236
//   _Z22Render2dStuffAfterFadev 0x4D8B00 52
//   _Z25TemporaryFPSVisualizationv 0x4D8B34 812
//   _Z4IdlePvb 0x4D8E60 1036
//   _Z15AppEventHandler7RsEventPv 0x4D9438 248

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

namespace b4cm {

// ------------------------------------------------------------ fabrikasi
constexpr int kFabCount = 24;
// batch65: arena alloc fab23 harus muat alloc besar
// Init2 CLink[1498] ~0x8C40 (batch64 loaders #4 crash
// kedua sisi; overflow arena 0x8000 mengorupsi fab/
// global tetangga). Ukuran sama batch3.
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
void fillFab() { std::memset(g_fab, 0, sizeof g_fab); }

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
    {"ACQUIRED_FREEAIM_STATIC_LIM_A", 0x8855BC, 4, false},
    {"ACQUIRED_FREEAIM_STATIC_LIM_B", 0x8855C0, 4, false},
    {"AERadioTrackManager", 0x884EB0, 880, false},
    {"AIMWEAPON_DRIVE_CLOSE_ENOUGH", 0x885540, 4, false},
    {"AIMWEAPON_DRIVE_SENS_MULT", 0x88553C, 4, false},
    {"AIMWEAPON_FREETARGET_SENS", 0x885538, 4, false},
    {"AIMWEAPON_RIFLE1_ZOOM", 0x885544, 4, false},
    {"AIMWEAPON_RIFLE2_ZOOM", 0x885548, 4, false},
    {"AIMWEAPON_SETTINGS", 0x88554C, 112, false},
    {"AIMWEAPON_STICK_SENS", 0x885534, 4, false},
    {"AND_AppStarted", 0x8B4E82, 1, false},
    {"ARRESTCAM_LAMPPOST_ROTATEDIST", 0x8858A0, 4, false},
    {"ARRESTCAM_LAMPPOST_TRANSLATE", 0x8858A4, 4, false},
    {"ARRESTCAM_LAMP_BEST_DIST", 0x885990, 4, false},
    {"ARRESTCAM_ROTATION_SPEED", 0x885888, 4, false},
    {"ARRESTCAM_ROTATION_UP", 0x88588C, 4, false},
    {"ARRESTCAM_S_ROTATION_UP", 0x885890, 4, false},
    {"ARRESTDIST_ABOVE_GROUND", 0x88589C, 4, false},
    {"ARRESTDIST_ALONG_GROUND", 0x885894, 4, false},
    {"ARRESTDIST_BEHIND_COP", 0x885980, 4, false},
    {"ARRESTDIST_MINFROM_PLAYER", 0x88598C, 4, false},
    {"ARRESTDIST_RIGHTOF_COP", 0x885984, 4, false},
    {"ARRESTDIST_SIDE_GROUND", 0x885898, 4, false},
    {"AllowMissionReplay", 0xD2D608, 4, false},
    {"AnisoAvailable", 0xD2855C, 1, false},
    {"AudioEngine", 0xBB65F8, 12112, false},
    {"BOAT_1STPERSON_LR_OFFSETZ", 0x885528, 4, false},
    {"BOAT_1STPERSON_L_OFFSETX", 0x88552C, 4, false},
    {"BOAT_1STPERSON_R_OFFSETX", 0x885530, 4, false},
    {"BOAT_UNDERWATER_CAM_BLUR", 0x885844, 4, false},
    {"BOAT_UNDERWATER_CAM_COLORMAG_LIMIT", 0x885848, 4, false},
    {"BannerWindTabel", 0x885D18, 128, true},
    {"CARCAM_SET", 0x885698, 420, false},
    {"CAR_FOV_FADE_MULT", 0x8855D8, 4, false},
    {"CAR_FOV_START_SPEED", 0x8855D4, 4, false},
    {"CINCAM", 0x885410, 8, false},
    {"ConnectsToGiven", 0x990918, 384, false},
    {"ControlsManager", 0xBBBC28, 20452, false},
    {"CurrentTextureShiftU", 0x88DFAC, 4, false},
    {"CurrentTextureShiftV", 0x88DFB0, 4, false},
    {"DEADCAM_HEIGHT_RATE", 0x8858AC, 4, false},
    {"DEADCAM_HEIGHT_START", 0x8858A8, 4, false},
    {"DEADCAM_WAFT_AMPLITUDE", 0x8858B0, 4, false},
    {"DEADCAM_WAFT_RATE", 0x8858B4, 4, false},
    {"DEADCAM_WAFT_TILT_AMP", 0x8858B8, 4, false},
    {"DWCineyCamLastFov", 0xBBBA84, 4, false},
    {"DWCineyCamLastFwd", 0xBBBA78, 12, false},
    {"DWCineyCamLastNearClip", 0xBBBA88, 4, false},
    {"DWCineyCamLastPos", 0xBBBA54, 12, false},
    {"DWCineyCamLastRight", 0xBBBA6C, 12, false},
    {"DWCineyCamLastUp", 0xBBBA60, 12, false},
    {"DataFence", 0x88BDBE, 2, false},
    {"FrontEndMenuManager", 0xC1DE40, 7008, false},
    {"HIGHSPEED_ELASTICITY_MULT_COPCAR", 0x88631C, 4, false},
    {"HudColour", 0xC20E91, 64, false},
    {"JustLoadedDontFadeInYet", 0xC99270, 1, false},
    {"KKtoShiftedChar", 0x8B4E04, 100, false},
    {"MAX_CUTJUMP_TIME", 0x88B7A8, 4, false},
    {"MI_AIRPORTRADAR", 0x88626E, 2, false},
    {"MI_ATM", 0x8862E0, 2, false},
    {"MI_BARRIER1", 0x886262, 2, false},
    {"MI_BASKETBALL", 0x886312, 2, false},
    {"MI_BEACHBALL", 0x886272, 2, false},
    {"MI_BEACHTOWEL01", 0x88629C, 2, false},
    {"MI_BEACHTOWEL02", 0x88629E, 2, false},
    {"MI_BEACHTOWEL03", 0x8862A0, 2, false},
    {"MI_BEACHTOWEL04", 0x8862A2, 2, false},
    {"MI_BIN", 0x8861FA, 2, false},
    {"MI_BLIMP_DAY", 0x8862A6, 2, false},
    {"MI_BLIMP_NIGHT", 0x8862A4, 2, false},
    {"MI_BOLLARDLIGHT", 0x886244, 2, false},
    {"MI_BRIEFCASE", 0x88621C, 2, false},
    {"MI_BUOY", 0x88624A, 2, false},
    {"MI_BUSSIGN1", 0x88620A, 2, false},
    {"MI_CARMINE", 0x886216, 2, false},
    {"MI_COLLECTABLE1", 0x886212, 2, false},
    {"MI_CRANETROLLEY", 0x8862B6, 2, false},
    {"MI_CRANE_HARNESS", 0x8862D6, 2, false},
    {"MI_CRANE_MAGNET", 0x8862D8, 2, false},
    {"MI_DEAD_TIED_COP", 0x8862E2, 2, false},
    {"MI_DOLPHIN", 0x88628A, 2, false},
    {"MI_DOUBLESTREETLIGHTS", 0x8861D8, 2, false},
    {"MI_DUMP1", 0x886202, 2, false},
    {"MI_ESCALATORSTEP", 0x886290, 2, false},
    {"MI_ESCALATORSTEP8", 0x886292, 2, false},
    {"MI_FENCE", 0x886246, 2, false},
    {"MI_FENCE2", 0x886248, 2, false},
    {"MI_FIRE_HYDRANT", 0x886210, 2, false},
    {"MI_FISH1S", 0x88627E, 2, false},
    {"MI_FISH1SINGLE", 0x88627C, 2, false},
    {"MI_FISH2S", 0x886282, 2, false},
    {"MI_FISH2SINGLE", 0x886280, 2, false},
    {"MI_FISH3S", 0x886286, 2, false},
    {"MI_FISH3SINGLE", 0x886284, 2, false},
    {"MI_FLARE", 0x886306, 2, false},
    {"MI_FREEFALL_BOMB", 0x8862E8, 2, false},
    {"MI_GANG_DRINK", 0x8862EC, 2, false},
    {"MI_GANG_SMOKE", 0x8862EE, 2, false},
    {"MI_GASSTATION", 0x8862D2, 2, false},
    {"MI_GLASS1", 0x88621E, 2, false},
    {"MI_GLASS8", 0x886220, 2, false},
    {"MI_GRASSHOUSE", 0x8862D0, 2, false},
    {"MI_GRASSPLANT", 0x8862D4, 2, false},
    {"MI_HANGING_CARCASS", 0x8862FA, 2, false},
    {"MI_HARVESTERBODYPART1", 0x8862C8, 2, false},
    {"MI_HARVESTERBODYPART2", 0x8862CA, 2, false},
    {"MI_HARVESTERBODYPART3", 0x8862CC, 2, false},
    {"MI_HARVESTERBODYPART4", 0x8862CE, 2, false},
    {"MI_HORSESHOE", 0x886302, 2, false},
    {"MI_HOTELFAN_DAY", 0x8861F2, 2, false},
    {"MI_HOTELFAN_NIGHT", 0x8861F0, 2, false},
    {"MI_HOTROOMFAN", 0x8861F4, 2, false},
    {"MI_HYDRAULICS", 0x88630E, 2, false},
    {"MI_IMY_GRAY_CRATE", 0x886318, 2, false},
    {"MI_IMY_SHASH_WALL", 0x8862FC, 2, false},
    {"MI_JELLYFISH", 0x886278, 2, false},
    {"MI_JELLYFISH01", 0x88627A, 2, false},
    {"MI_KMB_BOMB", 0x8862F6, 2, false},
    {"MI_KMB_PLANK", 0x8862F4, 2, false},
    {"MI_KMB_ROCK", 0x8862F2, 2, false},
    {"MI_LAMPPOST1", 0x88624E, 2, false},
    {"MI_LIGHTBEAM", 0x88626C, 2, false},
    {"MI_LITTLEHA_POLICE", 0x886264, 2, false},
    {"MI_LOTION", 0x88629A, 2, false},
    {"MI_LOUNGE_TOWEL_UP", 0x886296, 2, false},
    {"MI_LOUNGE_WOOD_DN", 0x886298, 2, false},
    {"MI_LOUNGE_WOOD_UP", 0x886294, 2, false},
    {"MI_MAGNOCRANE", 0x8862B4, 2, false},
    {"MI_MAGNOCRANE_HOOK", 0x8862C6, 2, false},
    {"MI_MALLFAN", 0x8861EE, 2, false},
    {"MI_MINI_MAGNET", 0x8862F8, 2, false},
    {"MI_MLAMPPOST", 0x886260, 2, false},
    {"MI_MONEY", 0x886214, 2, false},
    {"MI_NAUTICALMINE", 0x886218, 2, false},
    {"MI_NEWSSTAND", 0x8861FE, 2, false},
    {"MI_NITRO_BOTTLE_DOUBLE", 0x88630C, 2, false},
    {"MI_NITRO_BOTTLE_LARGE", 0x88630A, 2, false},
    {"MI_NITRO_BOTTLE_SMALL", 0x886308, 2, false},
    {"MI_NOPARKINGSIGN1", 0x88620C, 2, false},
    {"MI_OBJECTFORBUILDINGSITECRANE1", 0x8862C4, 2, false},
    {"MI_OBJECTFORMAGNOCRANE1", 0x8862BA, 2, false},
    {"MI_OBJECTFORMAGNOCRANE2", 0x8862BC, 2, false},
    {"MI_OBJECTFORMAGNOCRANE3", 0x8862BE, 2, false},
    {"MI_OBJECTFORMAGNOCRANE4", 0x8862C0, 2, false},
    {"MI_OBJECTFORMAGNOCRANE5", 0x8862C2, 2, false},
    {"MI_OFFROAD_WHEEL", 0x886304, 2, false},
    {"MI_OYSTER", 0x886300, 2, false},
    {"MI_PARACHUTE_BACKPACK", 0x8862FE, 2, false},
    {"MI_PARKBENCH", 0x88626A, 2, false},
    {"MI_PARKINGMETER", 0x8861EA, 2, false},
    {"MI_PARKINGMETER2", 0x8861EC, 2, false},
    {"MI_PARKTABLE", 0x88624C, 2, false},
    {"MI_PHONEBOOTH1", 0x8861F6, 2, false},
    {"MI_PHONESIGN", 0x88620E, 2, false},
    {"MI_PICKUP_2P_COOP", 0x886242, 2, false},
    {"MI_PICKUP_2P_KILLFRENZY", 0x886240, 2, false},
    {"MI_PICKUP_ADRENALINE", 0x886224, 2, false},
    {"MI_PICKUP_BODYARMOUR", 0x886226, 2, false},
    {"MI_PICKUP_BONUS", 0x88622C, 2, false},
    {"MI_PICKUP_BRIBE", 0x88622E, 2, false},
    {"MI_PICKUP_CAMERA", 0x886232, 2, false},
    {"MI_PICKUP_CLOTHES", 0x88623E, 2, false},
    {"MI_PICKUP_HEALTH", 0x88622A, 2, false},
    {"MI_PICKUP_INFO", 0x886228, 2, false},
    {"MI_PICKUP_KILLFRENZY", 0x886230, 2, false},
    {"MI_PICKUP_PARACHUTE", 0x886234, 2, false},
    {"MI_PICKUP_PROPERTY", 0x88623A, 2, false},
    {"MI_PICKUP_PROPERTY_FORSALE", 0x88623C, 2, false},
    {"MI_PICKUP_REVENUE", 0x886236, 2, false},
    {"MI_PICKUP_SAVEGAME", 0x886238, 2, false},
    {"MI_POOL_CUE_BALL", 0x886314, 2, false},
    {"MI_POSTBOX1", 0x8861FC, 2, false},
    {"MI_PUNCHBAG", 0x886316, 2, false},
    {"MI_QUARRYCRANE_ARM", 0x8862B8, 2, false},
    {"MI_QUARY_ROCK1", 0x8862DA, 2, false},
    {"MI_QUARY_ROCK2", 0x8862DC, 2, false},
    {"MI_QUARY_ROCK3", 0x8862DE, 2, false},
    {"MI_RCBOMB", 0x886270, 2, false},
    {"MI_ROADBLOCKFUCKEDCAR1", 0x886206, 2, false},
    {"MI_ROADBLOCKFUCKEDCAR2", 0x886208, 2, false},
    {"MI_ROADWORKBARRIER1", 0x886204, 2, false},
    {"MI_SAMSITE", 0x8862AC, 2, false},
    {"MI_SAMSITE2", 0x8862AE, 2, false},
    {"MI_SANDCASTLE1", 0x886274, 2, false},
    {"MI_SANDCASTLE2", 0x886276, 2, false},
    {"MI_SHARK", 0x88628C, 2, false},
    {"MI_SINGLESTREETLIGHTS1", 0x8861D2, 2, false},
    {"MI_SINGLESTREETLIGHTS2", 0x8861D4, 2, false},
    {"MI_SINGLESTREETLIGHTS3", 0x8861D6, 2, false},
    {"MI_STEREO_UPGRADE", 0x886310, 2, false},
    {"MI_STREETLAMP1", 0x8861DA, 2, false},
    {"MI_STREETLAMP2", 0x8861DC, 2, false},
    {"MI_SUBMARINE", 0x88628E, 2, false},
    {"MI_TELLY", 0x88621A, 2, false},
    {"MI_TELPOLE02", 0x886266, 2, false},
    {"MI_TRAFFICCONE", 0x886200, 2, false},
    {"MI_TRAFFICLIGHT01", 0x886268, 2, false},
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
    {"MI_TRAINCROSSING1", 0x8862B2, 2, false},
    {"MI_TURTLE", 0x886288, 2, false},
    {"MI_VEG_PALM01", 0x886250, 2, false},
    {"MI_VEG_PALM02", 0x886252, 2, false},
    {"MI_VEG_PALM03", 0x886254, 2, false},
    {"MI_VEG_PALM04", 0x886256, 2, false},
    {"MI_VEG_PALM05", 0x886258, 2, false},
    {"MI_VEG_PALM06", 0x88625A, 2, false},
    {"MI_VEG_PALM07", 0x88625C, 2, false},
    {"MI_VEG_PALM08", 0x88625E, 2, false},
    {"MI_WASTEBIN", 0x8861F8, 2, false},
    {"MI_WINDSOCK", 0x8862E4, 2, false},
    {"MI_WONG_DISH", 0x8862EA, 2, false},
    {"MI_WRECKING_BALL", 0x8862E6, 2, false},
    {"MI_YT_MAIN_BODY", 0x8862A8, 2, false},
    {"MI_YT_MAIN_BODY2", 0x8862AA, 2, false},
    {"MODELID_CRANE_1", 0x8861DE, 2, false},
    {"MODELID_CRANE_2", 0x8861E0, 2, false},
    {"MODELID_CRANE_3", 0x8861E2, 2, false},
    {"MODELID_CRANE_4", 0x8861E4, 2, false},
    {"MODELID_CRANE_5", 0x8861E6, 2, false},
    {"MODELID_CRANE_6", 0x8861E8, 2, false},
    {"NoRenderTarget", 0x891010, 1, false},
    {"PC_Scratch", 0xD2D638, 65536, false},
    {"PEDCAM_SET", 0x8855DC, 180, false},
    {"PHYSICAL_CARCAR_FRICTION_MULT", 0x886344, 4, false},
    {"PHYSICAL_CAR_FRICTION_MULT", 0x886340, 4, false},
    {"PHYSICAL_CAR_FRICTION_SPEED_LIMSQR", 0x886348, 4, false},
    {"PHYSICAL_CAR_FRICTION_TURN_LIMSQR", 0x88634C, 4, false},
    {"PHYSICAL_SHIFT_SPEED_DAMP", 0x886320, 4, false},
    {"PLAYERFIGHT_LEVEL_SMOOTHING_CONST", 0x88542C, 4, false},
    {"PLAYERPED_LEVEL_SMOOTHING_CONST_INV", 0x885424, 4, false},
    {"PLAYERPED_TREND_SMOOTHING_CONST_INV", 0x885428, 4, false},
    {"Pads", 0xBC29E0, 688, false},
    {"PostLoadingTimer", 0xBB954C, 4, false},
    {"RopeIndices", 0x886370, 128, true},
    {"RsGlobal", 0xC9B320, 80, false},
    {"SOFTCOL_CARLINE_SPEED_MULT", 0x886334, 4, false},
    {"SOFTCOL_DEPTH_MIN", 0x886324, 4, false},
    {"SOFTCOL_DEPTH_MULT", 0x886328, 4, false},
    {"SOFTCOL_SPEED_MULT", 0x88632C, 4, false},
    {"SOFTCOL_SPEED_MULT2", 0x886330, 4, false},
    {"SaveGameStateType", 0x88F850, 4, false},
    {"Scene", 0xC9B370, 16, false},
    {"SequenceOfBoatCams", 0x885954, 16, false},
    {"SequenceOfCarCams", 0x8858CC, 48, false},
    {"SequenceOfHeliCams", 0x885918, 32, false},
    {"SequenceOfPlaneCams", 0x885938, 28, false},
    {"SequenceOfTrainCams", 0x8858FC, 28, false},
    {"StillToFadeOut", 0xC99271, 1, false},
    {"TheCamera", 0xBBA8D0, 3504, false},
    {"ThePaths", 0x9869C0, 19624, false},
    {"TheText", 0xCA0888, 2736, false},
    {"TimeStartedCountingForFade", 0xC99274, 4, false},
    {"TimeToStayFadedBeforeFadeOut", 0x88CAF8, 4, false},
    {"VehicleNames", 0x88D090, 2940, false},
    {"WORLD_PLAYER_SHIFT_DAMPING", 0x8869A4, 4, false},
    {"WS_TRAC_FRAC_LIMIT", 0x88DD04, 4, false},
    {"WindTabel", 0x885CD8, 64, true},
    {"Windyness", 0x88EDC0, 92, false},
    // batch64: statik file Cam.cpp vecPedPosEst/Trend
    // (nm orig 0xBBB740/0xBBB74C) belum ter-seed: nilai
    // sisa script sebelumnya beda orig/rev -> cabang snap
    // CCam::Process beda (batch63 cam logdiff@1 orig
    // AllocateMatrix vs rev GetInputType). Masuk tabel:
    // seedGlobalsDefault menolkan tiap script.
    {"_ZL12vecPedPosEst", 0xBBB740, 12, false,
     "rev__ZL12vecPedPosEst"},
    {"_ZL14vecPedPosTrend", 0xBBB74C, 12, false,
     "rev__ZL14vecPedPosTrend"},
    {"ZOOM_ONE_DISTANCE", 0x885470, 20, false},
    {"ZOOM_THREE_DISTANCE", 0x885498, 20, false},
    {"ZOOM_TWO_DISTANCE", 0x885484, 20, false},
    {"ZmTwoAlphaOffset", 0x8854C0, 20, false},
    {"_ZN10CCollision16ms_colModelCacheE", 0x972EC0, 104, false},
    {"_ZN10CCollision19bCamCollideWithPedsE", 0x85EBEF, 1, false},
    {"_ZN10CCollision22bCamCollideWithObjectsE", 0x85EBED, 1, false},
    {"_ZN10CCollision23bCamCollideWithVehiclesE", 0x85EBEC, 1, false},
    {"_ZN10CCollision29relVelCamCollisionVehiclesSqrE", 0x85EBF0, 4, false},
    {"_ZN10CFormation14m_DestinationsE", 0xC9F618, 316, false},
    {"_ZN10CGameLogic18n2PlayerPedInFocusE", 0x85F834, 4, false},
    {"_ZN10CGameLogic20nPrintFocusHelpTimerE", 0x98226C, 4, false},
    {"_ZN10CGameLogic22nPrintFocusHelpCounterE", 0x982270, 4, false},
    {"_ZN10CGameLogic27bPlayersCanBeInSeparateCarsE", 0x98225A, 1, false},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 160000, false},
    {"_ZN10CPedGroups15ms_activeGroupsE", 0xC8C150, 8, false},
    {"_ZN10CPedGroups9ms_groupsE", 0xC89C20, 9472, false},
    {"_ZN10CPlayerPed16bDebugTargettingE", 0xC8DCE9, 1, false},
    {"_ZN10CPlayerPed17bDebugTapToTargetE", 0xC8DCEA, 1, false},
    {"_ZN10CStreaming10ms_channelE", 0x972AA0, 304, false},
    {"_ZN10CStreaming12ms_imageSizeE", 0x9729AC, 4, false},
    {"_ZN10CStreaming13ms_memoryUsedE", 0x9729DC, 4, false},
    {"_ZN10CStreaming13ms_oldSectorXE", 0x972A90, 4, false},
    {"_ZN10CStreaming13ms_oldSectorYE", 0x972A94, 4, false},
    {"_ZN10CStreaming13ms_pedsLoadedE", 0x972A14, 32, false},
    {"_ZN10CStreaming14ms_loadedGangsE", 0x972A80, 2, false},
    {"_ZN10CStreaming15ms_channelErrorE", 0x972A98, 4, false},
    {"_ZN10CStreaming15ms_imageOffsetsE", 0x972974, 24, false},
    {"_ZN10CStreaming15ms_lastCullZoneE", 0x972A84, 4, false},
    {"_ZN10CStreaming16ms_aInfoForModelE", 0x8F2184, 526320, false},
    {"_ZN10CStreaming16ms_lastImageReadE", 0x9729B0, 4, false},
    {"_ZN10CStreaming16ms_numPedsLoadedE", 0x972A7C, 4, false},
    {"_ZN10CStreaming17ms_bIsInitialisedE", 0x972A9C, 4, false},
    {"_ZN10CStreaming17ms_pEndLoadedListE", 0x9729C0, 8, false},
    {"_ZN10CStreaming17ms_vehiclesLoadedE", 0x9729E2, 46, false},
    {"_ZN10CStreaming18ms_currentZoneTypeE", 0x972A10, 4, false},
    {"_ZN10CStreaming18ms_memoryAvailableE", 0x85EBD8, 4, false},
    {"_ZN10CStreaming19ms_bLoadingBigModelE", 0x972BE8, 1, false},
    {"_ZN10CStreaming19ms_disableStreamingE", 0x8F2180, 1, false},
    {"_ZN10CStreaming19ms_pExtraObjectsDirE", 0x972D70, 8, false},
    {"_ZN10CStreaming19ms_pStartLoadedListE", 0x9729B8, 8, false},
    {"_ZN10CStreaming19ms_pStreamingBufferE", 0x972BD8, 16, false},
    {"_ZN10CStreaming20ms_pEndRequestedListE", 0x9729D0, 8, false},
    {"_ZN10CStreaming20ms_rwObjectInstancesE", 0x972D78, 104, false},
    {"_ZN10CStreaming22ms_numPriorityRequestsE", 0x972A88, 4, false},
    {"_ZN10CStreaming22ms_pStartRequestedListE", 0x9729C8, 8, false},
    {"_ZN10CStreaming22ms_streamingBufferSizeE", 0x972BD0, 4, false},
    {"_ZN10CStreaming24desiredNumVehiclesLoadedE", 0x85EBDC, 4, false},
    {"_ZN10CStreaming25ms_NextPedToLoadFromGroupE", 0x972A34, 72, false},
    {"_ZN10CStreaming26ms_bEnableRequestListPurgeE", 0x9729E0, 1, false},
    {"_ZN10CStreaming27m_bHarvesterModelsRequestedE", 0x972A8D, 1, false},
    {"_ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE", 0x972A8C, 1, false},
    {"_ZN10CStreaming8ms_filesE", 0x972BEC, 384, false},
    {"_ZN10CTimeCycle10m_fFarClipE", 0xBD87E4, 368, false},
    {"_ZN10CTimeCycle10m_fSunSizeE", 0xBD8394, 184, false},
    {"_ZN10CTimeCycle11m_fFogStartE", 0xBD8954, 368, false},
    {"_ZN10CTimeCycle11m_fWaterRedE", 0xBD8FCC, 184, false},
    {"_ZN10CTimeCycle11m_vRedGradeE", 0xBDA050, 2944, false},
    {"_ZN10CTimeCycle12m_fWaterBlueE", 0xBD913C, 184, false},
    {"_ZN10CTimeCycle12m_nSkyTopRedE", 0xBD7AF4, 184, false},
    {"_ZN10CTimeCycle12m_vBlueGradeE", 0xBDB750, 2944, false},
    {"_ZN10CTimeCycle13m_fCloudAlphaE", 0xBD986C, 184, false},
    {"_ZN10CTimeCycle13m_fPostFx1RedE", 0xBD92AC, 184, false},
    {"_ZN10CTimeCycle13m_fPostFx2RedE", 0xBD958C, 184, false},
    {"_ZN10CTimeCycle13m_fSpriteSizeE", 0xBD844C, 184, false},
    {"_ZN10CTimeCycle13m_fWaterAlphaE", 0xBD91F4, 184, false},
    {"_ZN10CTimeCycle13m_fWaterGreenE", 0xBD9084, 184, false},
    {"_ZN10CTimeCycle13m_nAmbientRedE", 0xBD76A4, 184, false},
    {"_ZN10CTimeCycle13m_nSkyTopBlueE", 0xBD7C64, 184, false},
    {"_ZN10CTimeCycle13m_nSunCoreRedE", 0xBD7F44, 184, false},
    {"_ZN10CTimeCycle13m_vGreenGradeE", 0xBDABD0, 2944, false},
    {"_ZN10CTimeCycle14m_FogReductionE", 0xBDC514, 4, false},
    {"_ZN10CTimeCycle14m_fPostFx1BlueE", 0xBD941C, 184, false},
    {"_ZN10CTimeCycle14m_fPostFx2BlueE", 0xBD96FC, 184, false},
    {"_ZN10CTimeCycle14m_nAmbientBlueE", 0xBD7814, 184, false},
    {"_ZN10CTimeCycle14m_nSkyTopGreenE", 0xBD7BAC, 184, false},
    {"_ZN10CTimeCycle14m_nSunCoreBlueE", 0xBD80B4, 184, false},
    {"_ZN10CTimeCycle15m_fPostFx1AlphaE", 0xBD94D4, 184, false},
    {"_ZN10CTimeCycle15m_fPostFx1GreenE", 0xBD9364, 184, false},
    {"_ZN10CTimeCycle15m_fPostFx2AlphaE", 0xBD97B4, 184, false},
    {"_ZN10CTimeCycle15m_fPostFx2GreenE", 0xBD9644, 184, false},
    {"_ZN10CTimeCycle15m_nAmbientGreenE", 0xBD775C, 184, false},
    {"_ZN10CTimeCycle15m_nLowCloudsRedE", 0xBD8B7C, 184, false},
    {"_ZN10CTimeCycle15m_nSkyBottomRedE", 0xBD7D1C, 184, false},
    {"_ZN10CTimeCycle15m_nSunCoreGreenE", 0xBD7FFC, 184, false},
    {"_ZN10CTimeCycle15m_nSunCoronaRedE", 0xBD816C, 184, false},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 220, false},
    {"_ZN10CTimeCycle16m_bExtraColourOnE", 0xBDC520, 4, false},
    {"_ZN10CTimeCycle16m_nLowCloudsBlueE", 0xBD8CEC, 184, false},
    {"_ZN10CTimeCycle16m_nSkyBottomBlueE", 0xBD7E8C, 184, false},
    {"_ZN10CTimeCycle16m_nSunCoronaBlueE", 0xBD82DC, 184, false},
    {"_ZN10CTimeCycle16m_nWaterFogAlphaE", 0xBD99DC, 184, false},
    {"_ZN10CTimeCycle17m_nAmbientRed_ObjE", 0xBD78CC, 184, false},
    {"_ZN10CTimeCycle17m_nLowCloudsGreenE", 0xBD8C34, 184, false},
    {"_ZN10CTimeCycle17m_nShadowStrengthE", 0xBD85BC, 184, false},
    {"_ZN10CTimeCycle17m_nSkyBottomGreenE", 0xBD7DD4, 184, false},
    {"_ZN10CTimeCycle17m_nSunCoronaGreenE", 0xBD8224, 184, false},
    {"_ZN10CTimeCycle18m_nAmbientBlue_ObjE", 0xBD7A3C, 184, false},
    {"_ZN10CTimeCycle18m_nDirectionalMultE", 0xBD9A94, 184, false},
    {"_ZN10CTimeCycle19m_fSpriteBrightnessE", 0xBD8504, 184, false},
    {"_ZN10CTimeCycle19m_nAmbientGreen_ObjE", 0xBD7984, 184, false},
    {"_ZN10CTimeCycle19m_vecDirnLightToSunE", 0xBDC52C, 12, false},
    {"_ZN10CTimeCycle21m_nPoleShadowStrengthE", 0xBD872C, 184, false},
    {"_ZN10CTimeCycle22m_nLightShadowStrengthE", 0xBD8674, 184, false},
    {"_ZN10CTimeCycle24m_nFluffyCloudsBottomRedE", 0xBD8DA4, 184, false},
    {"_ZN10CTimeCycle24m_nHighLightMinIntensityE", 0xBD9924, 184, false},
    {"_ZN10CTimeCycle25m_nFluffyCloudsBottomBlueE", 0xBD8F14, 184, false},
    {"_ZN10CTimeCycle26m_nFluffyCloudsBottomGreenE", 0xBD8E5C, 184, false},
    {"_ZN10CTimeCycle27m_fLightsOnGroundBrightnessE", 0xBD8AC4, 184, false},
    {"_ZN11CMenuSystem16num_menus_in_useE", 0xC21063, 1, false},
    {"_ZN11CObjectData14ms_aObjectInfoE", 0xC32F18, 14080, false},
    {"_ZN11CPopulation16CurrentWorldZoneE", 0xC90AE4, 4, false},
    {"_ZN11CPopulation16m_LoadedGangCarsE", 0xC91B14, 506, false},
    {"_ZN11CShinyTexts11aShinyTextsE", 0xCFB028, 2816, false},
    {"_ZN11CTheScripts14pActiveScriptsE", 0x9A2028, 8, false},
    {"_ZN11CTheScripts15StreamedScriptsE", 0x9F6DC0, 3288, false},
    {"_ZN11CTheScripts17bEnableCraneLowerE", 0x9FF3B5, 1, false},
    {"_ZN11CTheScripts17bEnableCraneRaiseE", 0x9FF3B4, 1, false},
    {"_ZN11CTheScripts19bEnableCraneReleaseE", 0x9FF3B6, 1, false},
    {"_ZN11CTheScripts21bUseMessageFormattingE", 0x9FCA3F, 1, false},
    {"_ZN11CTheScripts23SuppressedVehicleModelsE", 0x9FEE78, 160, false},
    {"_ZN11CTheScripts26NumberOfScriptSearchLightsE", 0x9FFCF8, 2, false},
    {"_ZN11CTheScripts34fCameraHeadingWhenPlayerIsAttachedE", 0x9FF3AC, 4, false},
    {"_ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE", 0x9FF3B0, 4, false},
    {"_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE", 0xD2D3FC, 504, false},
    {"_ZN12CAnimManager26ms_numAnimAssocDefinitionsE", 0xBA8918, 4, false},
    {"_ZN12CCutsceneMgr10ms_runningE", 0xBA8925, 1, false},
    {"_ZN12CCutsceneMgr19ms_pCutsceneObjectsE", 0xC436C0, 400, false},
    {"_ZN12CCutsceneMgr19ms_useLodMultiplierE", 0xBA8927, 1, false},
    {"_ZN12CCutsceneMgr20ms_cAppendObjectNameE", 0xBA893C, 1600, false},
    {"_ZN12CPointLights7aLightsE", 0xCE9C20, 1792, false},
    {"_ZN12CPointLights9NumLightsE", 0xCE9C18, 4, false},
    {"_ZN12CPostEffects18pRasterFrontBufferE", 0xCEA718, 8, false},
    {"_ZN12CPostEffects20m_RadiosityIntensityE", 0x88EBF4, 4, false},
    {"_ZN12CPostEffects30m_bSpeedFXUserFlagCurrentFrameE", 0x88EBE5, 1, false},
    {"_ZN12CUserDisplay10OnscnTimerE", 0xBDC5D0, 340, false},
    {"_ZN13CCreepingFire13m_aFireStatusE", 0xBC2000, 1024, false},
    {"_ZN13CPedModelInfo15m_pColNodeInfosE", 0x85FA20, 384, false},
    {"_ZN13CPedModelInfo9m_pPedIdsE", 0x85F950, 208, false},
    {"_ZN14CBouncingPanel25BOUNCE_SPRING_RETURN_MULTE", 0x88CFAC, 4, false},
    {"_ZN14CConversations12m_aTempNodesE", 0x980E68, 528, false},
    {"_ZN14CLoadingScreen9m_bActiveE", 0xC20ED8, 1, false},
    {"_ZN14CStreamingInfo13ms_pArrayBaseE", 0x8F2178, 8, false},
    {"_ZN14CTempColModels15ms_colModelBBoxE", 0x9760C8, 56, false},
    {"_ZN14CTempColModels15ms_colModelPed1E", 0x976560, 56, false},
    {"_ZN14CTempColModels15ms_colModelPed2E", 0x976598, 56, false},
    {"_ZN14CTempColModels16ms_colModelBoot1E", 0x9766B0, 56, false},
    {"_ZN14CTempColModels16ms_colModelDoor1E", 0x9765D0, 56, false},
    {"_ZN14CTempColModels17ms_colModelCutObjE", 0x976100, 1120, false},
    {"_ZN14CTempColModels17ms_colModelPanel1E", 0x976640, 56, false},
    {"_ZN14CTempColModels17ms_colModelWeaponE", 0x976790, 56, false},
    {"_ZN14CTempColModels17ms_colModelWheel1E", 0x9766E8, 56, false},
    {"_ZN14CTempColModels18ms_colModelBonnet1E", 0x976678, 56, false},
    {"_ZN14CTempColModels18ms_colModelBumper1E", 0x976608, 56, false},
    {"_ZN14CTempColModels20ms_colModelBodyPart1E", 0x976720, 56, false},
    {"_ZN14CTempColModels20ms_colModelBodyPart2E", 0x976758, 56, false},
    {"_ZN14MobileSettings8settingsE", 0x8BEB38, 1480, false},
    {"_ZN15CTaskSimpleSwim21SWIM_DIVE_UNDER_ANGLEE", 0x88CEA0, 4, false},
    {"_ZN15CTouchInterface10m_pWidgetsE", 0x8D2010, 1520, false},
    {"_ZN16CTaskSimpleFight12m_aComboDataE", 0xC9C368, 1768, false},
    {"_ZN16CTaskSimpleFight12m_aHitOffsetE", 0xC9CA50, 84, false},
    {"_ZN17CEntryExitManager11mp_QuadTreeE", 0x981F70, 8, false},
    {"_ZN17CEntryExitManager17mp_poolEntryExitsE", 0x981F80, 8, false},
    {"_ZN17CEntryExitManager21ms_numVisibleEntitiesE", 0x982088, 4, false},
    {"_ZN17CStuntJumpManager9m_bActiveE", 0xA058B8, 1, false},
    {"_ZN17CVehicleModelInfo17CVehicleStructure11m_pInfoPoolE", 0xB8D810, 8, false},
    {"_ZN17CVehicleModelInfo17ms_linkedUpgradesE", 0xB8DAB8, 124, false},
    {"_ZN17CVehicleModelInfo17ms_pLightsTextureE", 0xB8DA18, 8, false},
    {"_ZN17CVehicleModelInfo19ms_numWheelUpgradesE", 0xB8DA28, 8, false},
    {"_ZN17CVehicleModelInfo19ms_pLightsOnTextureE", 0xB8DA20, 8, false},
    {"_ZN17CVehicleModelInfo21ms_vehicleColourTableE", 0xB8D818, 512, false},
    {"_ZN18CScripted2dEffects14ms_effectPairsE", 0xCC24C8, 9472, false},
    {"_ZN18CVisibilityPlugins10ms_pCameraE", 0xD28618, 8, false},
    {"_ZN18CVisibilityPlugins18ms_weaponPedsForPCE", 0xD28990, 104, false},
    {"_ZN18CVisibilityPlugins21ms_bigVehicleLod0DistE", 0xD2897C, 4, false},
    {"_ZN19CGenericGameStorage10ms_bFailedE", 0xC9AE20, 1, false},
    {"_ZN19CGenericGameStorage13ms_FileHandleE", 0xC9AE10, 8, false},
    {"_ZN20CAERadioTrackManager21m_nStatsStartedCrash1E", 0xBABA18, 1, false},
    {"_ZN20CAERadioTrackManager25m_nSpecialDJBanterPendingE", 0xBABA00, 1, false},
    {"_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE", 0xBB6430, 8, false},
    {"_ZN21CTaskSimpleHoldEntity15m_nPutDownTimerE", 0xC9F590, 4, false},
    {"_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE", 0xCB33E8, 4440, false},
    {"_ZN22TextureDatabaseRuntime14detailTexturesE", 0x89AA70, 16, false},
    {"_ZN23CAEPedSpeechAudioEntity14s_ConversationE", 0xBAB96A, 16, false},
    {"_ZN23CAEPedSpeechAudioEntity18s_bAPlayerSpeakingE", 0xBAB97D, 1, false},
    {"_ZN23CCustomBuildingPipeline11ObjPipelineE", 0x8EABF0, 8, false},
    {"_ZN27CAEPoliceScannerAudioEntity18s_ScannerSlotFirstE", 0xBAB9A0, 20, false},
    {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE", 0x7606F0, 4, true},
    {"_ZN29CPedPotentialCollisionScanner20ms_fPedAvoidDistanceE", 0x75D750, 4, true},
    {"_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE", 0xC9F594, 132, false},
    {"_ZN4CCam19CAM_BUMPED_END_TIMEE", 0x885508, 4, false},
    {"_ZN4CCam20CAM_BUMPED_DAMP_RATEE", 0x88550C, 4, false},
    {"_ZN4CCam20CAM_BUMPED_MOVE_MULTE", 0x885510, 4, false},
    {"_ZN4CCam23CAM_BUMPED_SWING_PERIODE", 0x885504, 4, false},
    {"_ZN4CHID20currentInstanceIndexE", 0x8BE728, 4, false},
    {"_ZN4CHID22bAllowKeyboardInstanceE", 0x85DDF0, 1, false},
    {"_ZN4CHud12m_BigMessageE", 0xC1FD80, 2048, false},
    {"_ZN4CHud15m_pLastZoneNameE", 0xC1FA50, 8, false},
    {"_ZN4CHud18m_VehicleFadeTimerE", 0xC20DA4, 4, false},
    {"_ZN4CHud18m_pLastVehicleNameE", 0xC20D98, 8, false},
    {"_ZN4CHud19m_Wants_To_Draw_HudE", 0xC20D8C, 1, false},
    {"_ZN4CHud7SpritesE", 0xC1FA18, 48, false},
    {"_ZN4CPad12vecLastMouseE", 0xBC299C, 8, false},
    {"_ZN4CPad13vecMouseDeltaE", 0xBC2994, 8, false},
    {"_ZN4CPad20m_bMapPadOneToPadTwoE", 0xBC2990, 1, false},
    {"_ZN4CPad23NewMouseControllerStateE", 0xBC29B8, 20, false},
    {"_ZN4CPad23OldMouseControllerStateE", 0xBC29CC, 20, false},
    {"_ZN4CPad26PCTempMouseControllerStateE", 0xBC29A4, 20, false},
    {"_ZN5CBoat17MIN_WAKE_INTERVALE", 0x88CF74, 4, false},
    {"_ZN5CDraw12ms_fFarClipZE", 0xCC7EF8, 4, false},
    {"_ZN5CDraw13ms_fNearClipZE", 0xCC7EF4, 4, false},
    {"_ZN5CDraw15ms_fAspectRatioE", 0xCC7F00, 4, false},
    {"_ZN5CDraw7FadeRedE", 0xCC7F0C, 1, false},
    {"_ZN5CDraw7ms_fFOVE", 0x88E6BC, 4, false},
    {"_ZN5CDraw8FadeBlueE", 0xCC7F0E, 1, false},
    {"_ZN5CDraw9FadeGreenE", 0xCC7F0D, 1, false},
    {"_ZN5CDraw9FadeValueE", 0xCC7F0F, 1, false},
    {"_ZN5CFont7NewLineE", 0xCCC320, 1, false},
    {"_ZN5CGame8currAreaE", 0xBC2418, 4, false},
    {"_ZN5CHeli20NumberOfSearchLightsE", 0xCB2FA8, 4, false},
    {"_ZN6CCheat15m_aCheatsActiveE", 0x9768E0, 111, false},
    {"_ZN6CCheat23m_nLastScriptBypasstimeE", 0x976950, 4, false},
    {"_ZN6CClock18ms_nGameClockHoursE", 0xBBBC1A, 1, false},
    {"_ZN6CCover9m_aPointsE", 0xC9B390, 4000, false},
    {"_ZN6CMBlur9DrunknessE", 0x8F2168, 4, false},
    {"_ZN6CPools11ms_pPedPoolE", 0xBC3BB8, 8, false},
    {"_ZN6CPools14ms_pObjectPoolE", 0xBC3BD0, 8, false},
    {"_ZN6CPools15ms_pVehiclePoolE", 0xBC3BC0, 8, false},
    {"_ZN6CPools20ms_pPedAttractorPoolE", 0xBC3C20, 8, false},
    {"_ZN6CRopes19PlayerControlsCraneE", 0xBD5850, 4, false},
    {"_ZN6CStats22m_SprintStaminaCounterE", 0xBD6B20, 4, false},
    {"_ZN6CTimer11m_CodePauseE", 0xBDC595, 1, false},
    {"_ZN6CTimer11m_UserPauseE", 0xBDC594, 1, false},
    {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4, false},
    {"_ZN6CTimer14m_FrameCounterE", 0xBDC590, 4, false},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4, false},
    {"_ZN6CTimer22ms_fTimeStepNonClippedE", 0xBDC584, 4, false},
    {"_ZN6CTimer30m_snPreviousTimeInMillisecondsE", 0xBDC564, 4, false},
    {"_ZN6CWorld11ms_aSectorsE", 0xBDCB20, 230400, false},
    {"_ZN6CWorld12bSecondShiftE", 0xBDCAF0, 1, false},
    {"_ZN6CWorld13PlayerInFocusE", 0xBDCAE8, 1, false},
    {"_ZN6CWorld13pIgnoreEntityE", 0xBDCAF8, 8, false},
    {"_ZN6CWorld15SnookerTableMaxE", 0xBDCB08, 12, false},
    {"_ZN6CWorld15SnookerTableMinE", 0xBDCB14, 12, false},
    {"_ZN6CWorld17ms_aRepeatSectorsE", 0xC14F20, 6144, false},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xC18350, 2, false},
    {"_ZN6CWorld20bForceProcessControlE", 0xBDCAEE, 1, false},
    {"_ZN6CWorld20bProcessCutsceneOnlyE", 0xBDCAEF, 1, false},
    {"_ZN6CWorld22bNoMoreCollisionTorqueE", 0xBDCAEA, 1, false},
    {"_ZN6CWorld23ms_listMovingEntityPtrsE", 0xC18340, 8, false},
    {"_ZN6CWorld29ms_listObjectsWithControlCodeE", 0xC18348, 8, false},
    {"_ZN6CWorld7PlayersE", 0xBDC738, 944, false},
    {"_ZN7CCamera22m_f3rdPersonCHairMultXE", 0xBBB688, 4, false},
    {"_ZN7CCamera22m_f3rdPersonCHairMultYE", 0xBBB68C, 4, false},
    {"_ZN7CDarkel9TimeLimitE", 0x98129C, 4, false},
    {"_ZN7CKeyGen8keyTableE", 0x885DAC, 1024, true},  // keep: rev .rodata RO (orig RW)
    {"_ZN7CWeapon24ms_fExtinguisherAimAngleE", 0x88F690, 4, false},
    {"_ZN8CCarCtrl19NumFireTrucksOnDutyE", 0x976838, 4, false},
    {"_ZN8CCarCtrl20NumPermanentVehiclesE", 0x976830, 4, false},
    {"_ZN8CGarages14MessageEndTimeE", 0x985568, 4, false},
    {"_ZN8CMirrors12TypeOfMirrorE", 0xCFE670, 4, false},
    {"_ZN8CMirrors20bRenderingReflectionE", 0xCFE678, 1, false},
    {"_ZN8CProfile14ms_afStartTimeE", 0xBC3C28, 28, false},
    {"_ZN8CProfile19ms_afCumulativeTimeE", 0xBC3C60, 28, false},
    {"_ZN8CRestart21HospitalRestartPointsE", 0x99A3FC, 120, false},
    {"_ZN8CVehicle20m_bEnableMouseFlyingE", 0xCB3093, 1, false},
    {"_ZN8CVehicle22m_bEnableMouseSteeringE", 0xCB3092, 1, false},
    {"_ZN8CWeather10WaterDepthE", 0xD21718, 4, false},
    {"_ZN8CWeather14ExtraSunnynessE", 0xD21710, 4, false},
    {"_ZN8CWeather14LightningFlashE", 0xD2175D, 1, false},
    {"_ZN8CWeather14OldWeatherTypeE", 0xD216F0, 2, false},
    {"_ZN8CWeather14UnderWaternessE", 0xD21714, 4, false},
    {"_ZN9CColAccel11m_colBoundsE", 0xC45B58, 8, false},
    {"_ZN9CColAccel15mp_caccIPLItemsE", 0xC45B38, 8, false},
    {"_ZN9CPopCycle14m_nPercDealersE", 0xC8E0B8, 480, false},
    {"_ZN9CPopCycle17m_NumDealers_PedsE", 0xC90A30, 4, false},
    {"_ZN9CRenderer15ms_lodDistScaleE", 0x886364, 4, false},
    {"_ZN9CRenderer16ms_fFarClipPlaneE", 0xBCF8E0, 4, false},
    {"_ZN9CRenderer20ms_vecCameraPositionE", 0xBCF8D0, 12, false},
    {"_ZN9CTheZones12MapZoneArrayE", 0xC1D940, 1248, false},
    {"_ZN9CTxdStore11ms_pTxdPoolE", 0xD28568, 8, false},
    {"_ZTV15CEventAttractor", 0x82DA30, 160, true},
    {"_ZTV15CTaskSimpleDead", 0x834828, 104, true},
    {"_ZTV16CEventPedToChase", 0x82D900, 152, true},
    {"_ZTV18CTaskComplexWander", 0x839310, 152, true},
    {"_ZTV21CHIDJoystickAndroidTV", 0x825268, 192, true},
    {"_ZTV22KeyboardControlsScreen", 0x825E18, 184, true},
    {"_ZTV23CEventBuildingCollision", 0x82CF38, 152, true},
    {"_ZTV23CTaskSimpleCarSetPedOut", 0x837308, 104, true},
    {"_ZTV24CTaskComplexWalkRoundCar", 0x837C68, 120, true},
    {"_ZTV26CTaskComplexOpenDriverDoor", 0x835F68, 128, true},
    {"_ZTV27CTaskComplexKillPedFromBoat", 0x834200, 120, true},
    {"_ZTV27CWidgetButtonAutoHydraulics", 0x828210, 296, true},
    {"_ZTV28CTaskComplexUseScriptedBrain", 0x835A00, 120, true},
    {"_ZTV32CTaskAllocatorKillThreatsDriveby", 0x83B9D8, 72, true},
    {"_ZTV33CEventAcquaintancePedHateBadlyLit", 0x832A80, 160, true},
    {"_ZTV34CTaskSimpleCarCloseDoorFromOutside", 0x836E90, 104, true},
    {"_ZTV5CBike", 0x83BE30, 560, true},
    {"_ZTV9CQuadBike", 0x83CBA8, 592, true},
    {"aDriveAnimIdsProSlow", 0x88DDC0, 16, false},
    {"aWeaponInfo", 0xD2B0FC, 8960, false},
    {"bAvoidTest1", 0xBBB8E9, 1, false},
    {"bDidWeProcessAnyCinemaCam", 0xBBA8C5, 1, false},
    {"bForceOldWaft", 0xBBB8E8, 1, false},
    {"bLoadingScene", 0x972DE0, 1, false},
    {"bPendingPause", 0xD3D664, 1, false},
    {"curMS", 0xBC2870, 4, false},
    {"curMode", 0x89A1A4, 4, false},
    {"currentPad", 0xBBA8C8, 8, false},
    {"dirtyCache", 0x892C98, 1, false},
    {"extraOffset", 0x8861B8, 4, false},
    {"fAngleDist", 0x885868, 4, false},
    {"fAvoidProbTimerDamp", 0x8858C0, 4, false},
    {"fAvoidTweakFOV", 0x8858C4, 4, false},
    {"fBaseDist", 0x885864, 4, false},
    {"fBike1stPersonOffsetZ", 0x885854, 4, false},
    {"fCloseNearClipLimit", 0x885420, 4, false},
    {"fDefaultAlphaOrient", 0x88587C, 4, false},
    {"fDuckingBackOffset", 0x88585C, 4, false},
    {"fDuckingRightOffset", 0x885858, 4, false},
    {"fFalloff", 0x88586C, 4, false},
    {"fHeliMinHeightAboveWater", 0x885978, 4, false},
    {"fPlayerAimRotRate", 0x88F69C, 4, false},
    {"fRangePlayerRadius", 0x88541C, 4, false},
    {"fSeaplaneMinHeightAboveWater", 0x88597C, 4, false},
    {"fShapeTime", 0x88CF80, 4, false},
    {"fStickSens", 0x885870, 4, false},
    {"fTestShiftHeliCamTarget", 0x8855D0, 4, false},
    {"fTranslateCamUp", 0x885874, 4, false},
    {"fWheelCamBikeXOffset", 0x885884, 4, false},
    {"fWheelCamCarXOffset", 0x885880, 4, false},
    {"gAllowScriptedFixedCameraCollision", 0xBBA8C4, 1, false},
    {"gCamColVars", 0x885994, 672, false},
    {"gCinematicModeSwitchDir", 0x885501, 1, false},
    {"gColourBottom", 0xBC2784, 4, false},
    {"gColourTop", 0xBC2780, 4, false},
    {"gCrossHair", 0xD2B070, 88, false},
    {"gCurCamColVars", 0x8858BC, 1, false},
    {"gCurDistForCam", 0x885520, 4, false},
    {"gDWCamMaxDurationMs", 0x885C4C, 36, false},
    {"gDWCineyCamEndTime", 0x885C48, 4, false},
    {"gDWCineyCamStartTime", 0x885C44, 4, false},
    {"gDWLastModeForCineyCam", 0x885518, 4, false},
    {"gDummyMatrix", 0xBC3808, 80, false},
    {"gEmgSpeechVoiceToBankLookup", 0x8746B4, 92, false},
    {"gFireManager", 0xBC12D8, 3368, false},
    {"gForceCamBehindPlayer", 0xBBB804, 1, false},
    {"gHCM", 0xBBBA98, 156, false},
    {"gHandShaker", 0xBBA4F8, 960, false},
    {"gHorZ", 0xBC277C, 4, false},
    {"gIdleCam", 0xBBB698, 168, false},
    {"gLastCamDist", 0xBBB800, 4, false},
    {"gLastFrameProcessedDWCineyCam", 0x885C40, 4, false},
    {"gLastRadiusUsedInCollisionPreventionOfCamera", 0xBBBA2C, 4, false},
    {"gMobileMenu", 0x8BE780, 208, false},
    {"gModelInfoAccelerator", 0xB8D7E8, 32, false},
    {"gMovieCamMaxDist", 0x885C94, 36, false},
    {"gMovieCamMinDist", 0x885C70, 36, false},
    {"gPlayerPedVisible", 0x885418, 1, false},
    {"gRadioDJBanterBC", 0x8823B0, 96, false},
    {"gRadioDJBanterGN", 0x882470, 96, false},
    {"gRadiusScalarForLengthToVehicle", 0x885C3C, 4, false},
    {"gString", 0xBC0CE8, 352, false},
    {"gString2", 0xBC0E48, 352, false},
    {"gTargetCoordsForLookingBehind", 0xBBA8B8, 12, false},
    {"gTopSphereCastTest", 0x976081, 1, false},
    {"g_InterestingEvents", 0xC8C180, 376, false},
    {"g_LoadMonitor", 0xBC24B0, 688, false},
    {"g_breakMan", 0xC31CF0, 2560, false},
    {"g_fx", 0xA062A8, 168, false},
    {"g_fxMan", 0xA06380, 280, false},
    {"g_ikChainMan", 0xC98340, 3888, false},
    {"g_realTimeShadowMan", 0xCEB040, 368, false},
    {"g_surfaceInfos", 0xBD6B6C, 2652, false},
    {"gaTempSphereColPoints", 0xC188D8, 1408, false},
    {"gbBigWhiteDebugLightSwitchedOn", 0xBC24AA, 1, false},
    {"gbCineyCamMessageDisplayed", 0x885419, 1, false},
    {"gbExitCam", 0xBBBA8C, 9, false},
    {"gbFirstPersonRunThisFrame", 0xBBA4F0, 1, false},
    {"gbModelViewer", 0xC1F9A0, 1, false},
    {"gpCamColVars", 0xBBBA20, 8, false},
    {"gpShadowExplosionTex", 0xCEB1E8, 8, false},
    {"gradingPShader", 0x852318, 8, false},
    {"lastUpdateTime", 0x8D2000, 4, false},
    {"mapScroll", 0x8BEAF8, 4, false},
    {"missionList", 0x97C9A8, 16384, false},
    {"mod_HandlingManager", 0xCA6844, 50724, false},
    {"msCollected", 0xBC27D0, 160, false},
    {"nFadeControlThreshhold", 0x885878, 2, false},
    {"nUsingWhichCamera", 0xBBB8A4, 4, false},
    {"pStoredCopPed", 0xBBB8A8, 8, false},
    {"pumpHack", 0xBC2878, 1, false},
    {"regShaders", 0x8919D8, 4800, false},
    {"resetPointer", 0x8B4EB9, 1, false},
    {"rpUVAnimPivot", 0x710B08, 12, true},
    {"s_MovieIsSkippable", 0x8BD598, 8, false},
    {"s_showLeaderboard", 0x8BDCE0, 8, false},
    {"s_signOut", 0x8BDCA8, 8, false},
    {"s_warGameService_ctor", 0x8BDD08, 8, false},
    {"vecWheelCamBoatOffset", 0xBBB88C, 12, false},
    {"vecWheelCamBoatOffsetAlt", 0xBBB898, 12, false},
    {"versionString", 0x8861B0, 8, false},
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
    {"RpSkinPluginAttach", "RpSkinPluginAttach", "", 'P', "", "", ""},
    {"_Z10CameraSizeP8RwCameraP6RwRectff", "CameraSize", "ppff", 'I', "", "", ""},
    {"_Z10CapturePadj", "CapturePad", "i", 'I', "", "", ""},
    {"_Z10TestMatrixP11RwMatrixTag", "TestMatrix", "m", 'I', "", "", ""},
    {"_Z11Multiply3x3RK7CMatrixRK7CVector", "Multiply3x3#mv", "mV", 'V', "mul33", "", ""},
    {"_Z11Multiply3x3RK7CVectorRK7CMatrix", "Multiply3x3#vm", "Vm", 'V', "mul33r", "", ""},
    {"_Z11OS_FileReadPvS_i", "OS_FileRead", "ppi", 'I', "osfileread", "", ""},
    {"_Z12CrossProductRK7CVectorS1_", "CrossProduct", "VV", 'V', "cross", "", ""},
    {"_Z12DefinedStatev", "DefinedState", "", 'I', "", "", ""},
    {"_Z12Initialise3DPv", "Initialise3D", "p", 'I', "", "", ""},
    {"_Z12RsInitializev", "RsInitialize", "", 'I', "", "", ""},
    {"_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv", "RwStreamOpen", "iip", 'P', "", "", ""},
    {"_Z12emu_GammaSeth", "emu_GammaSet", "y", 'I', "", "", ""},
    {"_Z13CamShakeNoPosP7CCameraf", "CamShakeNoPos", "pf", 'I', "", "", ""},
    {"_Z13FindPlayerPedi", "FindPlayerPed", "i", 'P', "", "", ""},
    {"_Z13LoadingScreenPKcS0_S0_", "LoadingScreen", "ppp", 'P', "", "", ""},
    {"_Z13RpClumpRenderP7RpClump", "RpClumpRender", "p", 'P', "", "", ""},
    {"_Z13RsRwTerminatev", "RsRwTerminate", "", 'I', "", "", ""},
    {"_Z13RwCameraClearP8RwCameraP6RwRGBAi", "RwCameraClear", "ppi", 'P', "", "", ""},
    {"_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType", "RwMatrixScale", "mpi", 'P', "", "", ""},
    {"_Z13RwStreamCloseP8RwStreamPv", "RwStreamClose", "pp", 'P', "", "", ""},
    {"_Z13RwTextureReadPKcS0_", "RwTextureRead", "sp", 'P', "", "", ""},
    // batch55: arg2 out-buffer GXT uint16* -- "pq" lama
    // membaca isi out tak terinisialisasi (batch54
    // render logdiff AsciiToGxtChar(stack,-1232775312)
    // vs (stack,1920298860)); "pp" ptr-tag saja.
    {"_Z14AsciiToGxtCharPKcPt", "AsciiToGxtChar", "pp", 'I', "", "", ""},
    {"_Z14OS_PointerLockb", "OS_PointerLock", "o", 'P', "", "", ""},
    {"_Z14OS_ThreadSleepi", "OS_ThreadSleep", "i", 'P', "", "", ""},
    {"_Z14RpClumpDestroyP7RpClump", "RpClumpDestroy", "p", 'P', "", "", ""},
    {"_Z14RwMatrixUpdateP11RwMatrixTag", "RwMatrixUpdate", "m", 'P', "", "", ""},
    {"_Z15FindPlayerCoorsi", "FindPlayerCoors", "i", 'P', "", "", ""},
    {"_Z15FindPlayerSpeedi", "FindPlayerSpeed", "i", 'P', "", "", ""},
    {"_Z15IsLowSpecDevicev", "IsLowSpecDevice", "", 'I', "", "", ""},
    {"_Z16FindPlayerEntityi", "FindPlayerEntity", "i", 'P', "", "", ""},
    {"_Z16FlushObrsPrintfsv", "FlushObrsPrintfs", "", 'I', "", "", ""},
    {"_Z16GetFrameNodeNameP7RwFrame", "GetFrameNodeName", "p", 'S', "", "", ""},
    {"_Z16Pump_SwapBuffersv", "Pump_SwapBuffers", "", 'I', "", "", ""},
    {"_Z16RpWorldAddCameraP7RpWorldP8RwCamera", "RpWorldAddCamera", "pp", 'P', "", "", ""},
    {"_Z16RtAnimInitializev", "RtAnimInitialize", "", 'I', "", "", ""},
    {"_Z16RwRenderStateGet13RwRenderStatePv", "RwRenderStateGet", "ip", 'P', "", "", ""},
    {"_Z16RwRenderStateSet13RwRenderStatePv", "RwRenderStateSet", "iu", 'I', "", "", ""}, // batch62: state enum + nilai void* (fogColour 0xFFxxxxxx asing sbg p)
    {"_Z16SaveGameForPause10eSaveTypesPc", "SaveGameForPause", "is", 'I', "", "", ""},
    {"_Z16TransformVectorsP5RwV3diRK7CMatrixPKS_", "TransformVectors#m", "pimV", 'I', "transformvectorsm", "", ""},
    {"_Z17FindPlayerVehicleib", "FindPlayerVehicle", "io", 'P', "", "", ""},
    {"_Z17Menu_SaveSettingsv", "Menu_SaveSettings", "", 'I', "", "", ""},
    {"_Z17OS_ScreenGetWidthv", "OS_ScreenGetWidth", "", 'P', "", "", ""},
    {"_Z17RpClumpStreamReadP8RwStream", "RpClumpStreamRead", "p", 'P', "", "", ""},
    {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi", "RpHAnimIDGetIndex", "pi", 'P', "", "", ""},
    {"_Z17RwCameraEndUpdateP8RwCamera", "RwCameraEndUpdate", "p", 'I', "", "", ""},
    {"_Z17RwStreamFindChunkP8RwStreamjPjS1_", "RwStreamFindChunk", "piqq", 'P', "", "", ""},
    {"_Z18OS_ScreenGetHeightv", "OS_ScreenGetHeight", "", 'P', "", "", ""},
    {"_Z18RsCameraShowRasterP8RwCamera", "RsCameraShowRaster", "p", 'I', "", "", ""},
    {"_Z19GetEventGlobalGroupv", "GetEventGlobalGroup", "", 'P', "", "", ""},
    {"_Z19NeedsAmazonDownloadv", "NeedsAmazonDownload", "", 'I', "", "", ""},
    {"_Z19RpHAnimPluginAttachv", "RpHAnimPluginAttach", "", 'P', "", "", ""},
    {"_Z19RpMatFXPluginAttachv", "RpMatFXPluginAttach", "", 'P', "", "", ""},
    {"_Z19RpWorldPluginAttachv", "RpWorldPluginAttach", "", 'P', "", "", ""},
    {"_Z19RpWorldRemoveCameraP7RpWorldP8RwCamera", "RpWorldRemoveCamera", "pp", 'P', "", "", ""},
    {"_Z19RsCameraBeginUpdateP8RwCamera", "RsCameraBeginUpdate", "p", 'I', "", "", ""},
    {"_Z19RwCameraBeginUpdateP8RwCamera", "RwCameraBeginUpdate", "p", 'I', "", "", ""},
    {"_Z19SecuromStateDisplayv", "SecuromStateDisplay", "", 'I', "", "", ""},
    {"_Z20LIB_PointerGetButtonii", "LIB_PointerGetButton", "ii", 'I', "", "", ""},
    {"_Z20NodeNamePluginAttachv", "NodeNamePluginAttach", "", 'I', "", "", ""},
    {"_Z20PipelinePluginAttachv", "PipelinePluginAttach", "", 'I', "", "", ""},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_", "RpClumpForAllAtomics", "pcp", 'P', "", "", ""},
    {"_Z20RpUVAnimPluginAttachv", "RpUVAnimPluginAttach", "", 'P', "", "", ""},
    {"_Z20RwFrameUpdateObjectsP7RwFrame", "RwFrameUpdateObjects", "p", 'P', "", "", ""},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", "RwV3dTransformPoints", "VVim", 'P', "xformpts", "", ""},
    {"_Z21BreakablePluginAttachv", "BreakablePluginAttach", "", 'I', "", "", ""},
    {"_Z21RwFrameOrthoNormalizeP7RwFrame", "RwFrameOrthoNormalize", "p", 'I', "", "", ""},
    {"_Z21RwTexDictionaryCreatev", "RwTexDictionaryCreate", "", 'P', "", "", ""},
    {"_Z21emu_IsAltRenderTargetv", "emu_IsAltRenderTarget", "", 'I', "", "", ""},
    {"_Z21emu_SetCameraPositionPf", "emu_SetCameraPosition", "r", 'I', "", "", ""},
    {"_Z22ConvertPedNode2BoneTagi", "ConvertPedNode2BoneTag", "i", 'I', "", "", ""},
    {"_Z22RwTexDictionaryDestroyP15RwTexDictionary", "RwTexDictionaryDestroy", "p", 'P', "", "", ""},
    {"_Z22emu_SetAltRenderTargetii", "emu_SetAltRenderTarget", "ii", 'I', "", "", ""},
    {"_Z23OS_GamepadAccelerometerPfS_S_", "OS_GamepadAccelerometer", "rrr", 'P', "", "", ""},
    {"_Z23RpAnimBlendPluginAttachv", "RpAnimBlendPluginAttach", "", 'P', "", "", ""},
    {"_Z23RwCameraSetFarClipPlaneP8RwCameraf", "RwCameraSetFarClipPlane", "pf", 'P', "", "", ""},
    {"_Z23emu_ResolveShadowTargetf", "emu_ResolveShadowTarget", "f", 'I', "", "", ""},
    {"_Z24RwCameraSetNearClipPlaneP8RwCameraf", "RwCameraSetNearClipPlane", "pf", 'P', "", "", ""},
    {"_Z24emu_FlushAltRenderTargetv", "emu_FlushAltRenderTarget", "", 'I', "", "", ""},
    {"_Z25LIB_PointerGetCoordinatesiPiS_Pf", "LIB_PointerGetCoordinates", "iqqr", 'I', "", "", ""},
    {"_Z25ResetMadeInvisibleObjectsv", "ResetMadeInvisibleObjects", "", 'I', "", "", ""},
    {"_Z25RwTexDictionaryGetCurrentv", "RwTexDictionaryGetCurrent", "", 'P', "", "", ""},
    {"_Z25RwTexDictionarySetCurrentP15RwTexDictionary", "RwTexDictionarySetCurrent", "p", 'P', "", "", ""},
    {"_Z26emu_BindShadowRenderTargetv", "emu_BindShadowRenderTarget", "", 'I', "", "", ""},
    {"_Z28RwTexDictionaryGtaStreamReadP8RwStream", "RwTexDictionaryGtaStreamRead", "p", 'P', "", "", ""},
    {"_Z28SetLightsWithTimeOfDayColourP7RpWorld", "SetLightsWithTimeOfDayColour", "p", 'I', "", "", ""},
    {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump", "GetAnimHierarchyFromSkinClump", "p", 'P', "", "", ""},
    {"_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_", "RwTexDictionaryForAllTextures", "pcp", 'P', "", "", ""},
    {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy", "RpHAnimHierarchyGetMatrixArray", "p", 'P', "", "", ""},
    {"_Z6InvertRK7CMatrix", "Invert", "p", 'I', "", "", ""},
    {"_Z6InvertRK7CMatrixRS_", "Invert#2", "mm", 'I', "invert", "", ""},
    {"_Z9OS_TimeMSv", "OS_TimeMS", "", 'I', "", "", ""},
    {"_ZN10CColSphere3SetEfRK7CVectorhhh", "CColSphere::Set", "pfVyyy", 'I', "", "", ""},
    {"_ZN10CCollision30CameraConeCastVsWorldCollisionEP10CColSphereS1_Pff", "CCollision::CameraConeCastVsWorldCollision", "ppprf", 'I', "", "", ""},
    // batch60: spec "pVr" (statis 3 arg: source,front,&dist);
    // "pVVr" lama membaca &dist sebagai CVector sampah
    // (batch59 camera logdiff ImproveNearClip).
    {"_ZN10CCollision9CheckPedsEP7CVectorS1_Pf", "CCollision::CheckPeds", "pVr", 'I', "", "", ""},
    {"_ZN10CCullZones11AddCullZoneERK7CVectorffffffts", "CCullZones::AddCullZone", "pffffffth", 'I', "", "", ""},
    {"_ZN10CCullZones17PoliceAbandonCarsEv", "CCullZones::PoliceAbandonCars", "", 'I', "", "", ""},
    {"_ZN10CCullZones18CamStairsForPlayerEv", "CCullZones::CamStairsForPlayer", "", 'I', "", "", ""},
    {"_ZN10CCullZones19CamCloseInForPlayerEv", "CCullZones::CamCloseInForPlayer", "", 'I', "", "", ""},
    {"_ZN10CCullZones21Cam1stPersonForPlayerEv", "CCullZones::Cam1stPersonForPlayer", "", 'I', "", "", ""},
    {"_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff", "CCullZones::AddMirrorAttributeZone", "pfffffftffff", 'I', "", "", ""},
    {"_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv", "CCullZones::FindZoneWithStairsAttributeForPlayer", "", 'P', "", "", ""},
    {"_ZN10CCullZones8NoPoliceEv", "CCullZones::NoPolice", "", 'I', "", "", ""},
    {"_ZN10CDirectory7AddItemERKNS_13DirectoryInfoE", "CDirectory::AddItem", "pp", 'P', "", "", ""},
    {"_ZN10CDirectoryC1Ei", "CDirectory::CDirectory", "pi", 'I', "", "", ""},
    {"_ZN10CExplosion25RemoveAllExplosionsInAreaE7CVectorf", "CExplosion::RemoveAllExplosionsInArea", "vf", 'I', "", "", ""},
    {"_ZN10CGameLogic17IsCoopGameGoingOnEv", "CGameLogic::IsCoopGameGoingOn", "", 'I', "", "", ""},
    {"_ZN10CGameLogic17LaRiotsActiveHereEv", "CGameLogic::LaRiotsActiveHere", "", 'I', "", "", ""},
    {"_ZN10CMemoryMgr11MallocAlignEmm", "CMemoryMgr::MallocAlign", "ll", 'I', "", "", ""},
    {"_ZN10CMemoryMgr6MallocEm", "CMemoryMgr::Malloc", "l", 'I', "", "", ""},
    {"_ZN10CModelInfo11AddPedModelEi", "CModelInfo::AddPedModel", "i", 'P', "", "", ""},
    {"_ZN10CModelInfo12AddTimeModelEi", "CModelInfo::AddTimeModel", "i", 'P', "", "", ""},
    // batch47 spec sp bukan sq: &id out-param murni, q membaca slot belum terinisialisasi
    {"_ZN10CModelInfo12GetModelInfoEPKcPi", "CModelInfo::GetModelInfo#id", "sp", 'P', "getmodelinfo", "", ""},
    {"_ZN10CModelInfo12GetModelInfoEPKcii", "CModelInfo::GetModelInfo#range", "sii", 'P', "getmodelinfo2", "", ""},
    {"_ZN10CModelInfo13AddClumpModelEi", "CModelInfo::AddClumpModel", "i", 'P', "", "", ""},
    {"_ZN10CModelInfo14AddAtomicModelEi", "CModelInfo::AddAtomicModel", "i", 'P', "", "", ""},
    {"_ZN10CModelInfo14AddWeaponModelEi", "CModelInfo::AddWeaponModel", "i", 'P', "", "", ""},
    {"_ZN10CModelInfo15AddVehicleModelEi", "CModelInfo::AddVehicleModel", "i", 'P', "", "", ""},
    {"_ZN10CModelInfo16Get2dEffectStoreEv", "CModelInfo::Get2dEffectStore", "", 'P', "", "", ""},
    {"_ZN10CModelInfo18GetModelInfoUInt16EPKcPt", "CModelInfo::GetModelInfoUInt16", "pq", 'P', "", "", ""},
    {"_ZN10CModelInfo20AddDamageAtomicModelEi", "CModelInfo::AddDamageAtomicModel", "i", 'P', "", "", ""},
    {"_ZN10COcclusion6AddOneEfffffffffjb", "COcclusion::AddOne", "pfffffffffio", 'I', "", "", ""},
    {"_ZN10CPedGroups7ProcessEv", "CPedGroups::Process", "p", 'I', "", "", ""},
    {"_ZN10CPlaceable14AllocateMatrixEv", "CPlaceable::AllocateMatrix", "p", 'I', "allocmat", "", ""},
    {"_ZN10CPlayerPed14SetWantedLevelEi", "CPlayerPed::SetWantedLevel", "pi", 'I', "", "", ""},
    {"_ZN10CPlayerPed15ClearAdrenalineEv", "CPlayerPed::ClearAdrenaline", "p", 'I', "", "", ""},
    {"_ZN10CPlayerPed16GetPadFromPlayerEv", "CPlayerPed::GetPadFromPlayer", "p", 'P', "", "", ""},
    {"_ZN10CPlayerPed17ClearWeaponTargetEv", "CPlayerPed::ClearWeaponTarget", "p", 'I', "", "", ""},
    {"_ZN10CPlayerPed17DoStuffToGoOnFireEv", "CPlayerPed::DoStuffToGoOnFire", "p", 'I', "", "", ""},
    {"_ZN10CPlayerPed17HandleTapToTargetEffb", "CPlayerPed::HandleTapToTarget", "pffo", 'I', "", "", ""},
    {"_ZN10CPlayerPed19ControlButtonSprintE11eSprintType", "CPlayerPed::ControlButtonSprint", "pi", 'I', "", "", ""},
    {"_ZN10CPlayerPed22DisplayTargettingDebugEv", "CPlayerPed::DisplayTargettingDebug", "p", 'I', "", "", ""},
    {"_ZN10CPlayerPed26FindNextWeaponLockOnTargetEP7CEntityb", "CPlayerPed::FindNextWeaponLockOnTarget", "ppo", 'P', "", "", ""},
    {"_ZN10CSkidmarks6RenderEv", "CSkidmarks::Render", "p", 'I', "", "", ""},
    {"_ZN10CSpecialFX11Render2DFXsEv", "CSpecialFX::Render2DFXs", "p", 'I', "", "", ""},
    {"_ZN10CSpecialFX6RenderEv", "CSpecialFX::Render", "p", 'I', "", "", ""},
    {"_ZN10CStreaming12RenderEntityEP5CLinkIP7CEntityE", "CStreaming::RenderEntity", "p", 'I', "", "", ""},
    {"_ZN10CStreaming12RequestModelEii", "CStreaming::RequestModel", "ii", 'I', "", "", ""},
    {"_ZN10CStreaming14AddImageToListEPKcb", "CStreaming::AddImageToList", "po", 'I', "", "", ""},
    {"_ZN10CStreaming14GetModelCDNameEi", "CStreaming::GetModelCDName", "i", 'P', "", "", ""},
    {"_ZN10CStreaming19SetModelIsDeletableEi", "CStreaming::SetModelIsDeletable", "i", 'I', "", "", ""},
    {"_ZN10CStreaming22LoadAllRequestedModelsEb", "CStreaming::LoadAllRequestedModels", "o", 'P', "", "", ""},
    {"_ZN10CTimeCycle6AddOneER4CBoxsifff", "CTimeCycle::AddOne", "pphifff", 'I', "", "", ""},
    {"_ZN10FxSystem_c11PlayAndKillEv", "FxSystem_c::PlayAndKill", "p", 'I', "", "", ""},
    {"_ZN10FxSystem_c12SetConstTimeEhf", "FxSystem_c::SetConstTime", "pyf", 'I', "", "", ""},
    {"_ZN10FxSystem_c12SetOffsetPosEP5RwV3d", "FxSystem_c::SetOffsetPos", "pV", 'I', "", "", ""},
    {"_ZN10FxSystem_c4KillEv", "FxSystem_c::Kill", "p", 'I', "", "", ""},
    {"_ZN10FxSystem_c4PlayEv", "FxSystem_c::Play", "p", 'I', "", "", ""},
    {"_ZN10MobileMenu12InitForPauseEv", "MobileMenu::InitForPause", "p", 'I', "", "", ""},
    {"_ZN10MobileMenu6RenderEv", "MobileMenu::Render", "p", 'I', "", "", ""},
    {"_ZN10MobileMenu6UpdateEv", "MobileMenu::Update", "p", 'I', "", "", ""},
    {"_ZN11CAudioZones16RegisterAudioBoxEPcibffffff", "CAudioZones::RegisterAudioBox", "sioffffff", 'I', "", "", ""},
    {"_ZN11CAudioZones19RegisterAudioSphereEPcibffff", "CAudioZones::RegisterAudioSphere", "sioffff", 'I', "", "", ""},
    {"_ZN11CAutomobile18SetHeliOrientationEf", "CAutomobile::SetHeliOrientation", "pf", 'I', "", "", ""},
    {"_ZN11CEventGroup3AddER6CEventb", "CEventGroup::Add", "ppo", 'I', "", "", ""},
    {"_ZN11CEventGroup5FlushEb", "CEventGroup::Flush", "po", 'I', "", "", ""},
    {"_ZN11CFileLoader16LoadCarGeneratorEP17CFileCarGeneratori", "CFileLoader::LoadCarGenerator", "pi", 'P', "", "", ""},
    {"_ZN11CFileLoader18LoadCollisionModelEPhR9CColModelPKc", "CFileLoader::LoadCollisionModel", "qpp", 'P', "", "", ""},
    {"_ZN11CFileLoader18LoadObjectInstanceEPKc", "CFileLoader::LoadObjectInstance", "p", 'P', "", "", ""},
    {"_ZN11CFileLoader22LoadCollisionModelVer2EPhjR9CColModelPKc", "CFileLoader::LoadCollisionModelVer2", "qipp", 'P', "", "", ""},
    {"_ZN11CFileLoader22LoadCollisionModelVer3EPhjR9CColModelPKc", "CFileLoader::LoadCollisionModelVer3", "qipp", 'P', "", "", ""},
    {"_ZN11CFileLoader8LoadLineEy", "CFileLoader::LoadLine", "l", 'S', "loadline", "", ""},
    {"_ZN11CPopulation9RemovePedEP4CPed", "CPopulation::RemovePed", "p", 'I', "", "", ""},
    {"_ZN11CReferences25PruneAllReferencesInWorldEv", "CReferences::PruneAllReferencesInWorld", "p", 'I', "", "", ""},
    {"_ZN11CTagManager14RenderTagForPCEP8RpAtomic", "CTagManager::RenderTagForPC", "pp", 'I', "", "", ""},
    {"_ZN11CTagManager5IsTagEPK7CEntity", "CTagManager::IsTag", "p", 'I', "", "", ""},
    {"_ZN11CTheScripts18IsPlayerOnAMissionEv", "CTheScripts::IsPlayerOnAMission", "", 'I', "", "", ""},
    {"_ZN11CTheScripts21RenderAllSearchLightsEv", "CTheScripts::RenderAllSearchLights", "", 'I', "", "", ""},
    {"_ZN11CWaterLevel11RenderWaterEv", "CWaterLevel::RenderWater", "", 'I', "", "", ""},
    {"_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector", "CWaterLevel::GetWaterLevel", "fffroV", 'I', "", "", ""},
    {"_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_", "CWaterLevel::GetWaterLevelNoWaves", "fffrpp", 'I', "waterlevel", "", ""},
    {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", "CWeaponInfo::GetWeaponInfo", "piz", 'P', "", "", ""},
    {"_ZN11CWeaponInfo14FindWeaponTypeEPKc", "CWeaponInfo::FindWeaponType", "pp", 'P', "", "", ""},
    {"_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh", "FxManager_c::CreateFxSystem", "psVmy", 'P', "", "", ""},
    {"_ZN11FxManager_c14FindFxSystemBPEPc", "FxManager_c::FindFxSystemBP", "ps", 'P', "", "", ""},
    {"_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId", "CAnimManager::GetAnimGroupName", "pi", 'P', "", "", ""},
    {"_ZN12CAnimManager17RegisterAnimBlockEPKc", "CAnimManager::RegisterAnimBlock", "s", 'I', "", "", ""},
    {"_ZN12CAudioEngine15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh", "CAudioEngine::ReportCollision", "pppyyVpffyy", 'I', "", "", ""},
    {"_ZN12CAudioEngine19IsLoadingTuneActiveEv", "CAudioEngine::IsLoadingTuneActive", "p", 'I', "", "", ""},
    {"_ZN12CAudioEngine23DisplayRadioStationNameEv", "CAudioEngine::DisplayRadioStationName", "p", 'I', "", "", ""},
    {"_ZN12CAudioEngine23ReportMissionAudioEventEtP7CObject", "CAudioEngine::ReportMissionAudioEvent", "ptp", 'I', "", "", ""},
    {"_ZN12CAudioEngine23ReportMissionAudioEventEtP9CPhysicalff", "CAudioEngine::ReportMissionAudioEvent#2", "ptpff", 'I', "", "", ""},
    {"_ZN12CAudioEngine26SetMusicFaderScalingFactorEf", "CAudioEngine::SetMusicFaderScalingFactor", "pf", 'I', "", "", ""},
    {"_ZN12CAudioEngine28SetEffectsFaderScalingFactorEf", "CAudioEngine::SetEffectsFaderScalingFactor", "pf", 'I', "", "", ""},
    {"_ZN12CAudioEngine7ServiceEv", "CAudioEngine::Service", "p", 'I', "", "", ""},
    {"_ZN12CFireManager15ExtinguishPointE7CVectorf", "CFireManager::ExtinguishPoint", "pvf", 'I', "", "", ""},
    {"_ZN12CLoadMonitor10StartTimerE9ELoadType", "CLoadMonitor::StartTimer", "i", 'I', "", "", ""},
    {"_ZN12CLoadMonitor8EndTimerE9ELoadType", "CLoadMonitor::EndTimer", "i", 'I', "", "", ""},
    {"_ZN12CPointLights15RenderFogEffectEv", "CPointLights::RenderFogEffect", "", 'I', "", "", ""},
    {"_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity", "CPointLights::AddLight", "yvvffffyop", 'I', "", "", ""},
    {"_ZN12CPostEffects12MobileRenderEv", "CPostEffects::MobileRender", "", 'I', "", "", ""},
    {"_ZN12CTaskManager7SetTaskEP5CTaskib", "CTaskManager::SetTask", "ppio", 'I', "", "", ""},
    {"_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi", "CCarEnterExit::GetNearestCarDoor", "pppq", 'I', "nearestdoor", "", ""},
    {"_ZN13CMovingThings19Render_BeforeCloudsEv", "CMovingThings::Render_BeforeClouds", "", 'I', "", "", ""},
    {"_ZN13CMovingThings6RenderEv", "CMovingThings::Render", "", 'I', "", "", ""},
    {"_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump", "CPedModelInfo::AnimatePedColModelSkinnedWorld", "pp", 'I', "", "", ""},
    {"_ZN13CWaterCannons6RenderEv", "CWaterCannons::Render", "p", 'I', "", "", ""},
    {"_ZN14BreakManager_c6RenderEh", "BreakManager_c::Render", "py", 'I', "", "", ""},
    {"_ZN14CBaseModelInfo11Add2dEffectEP9C2dEffect", "CBaseModelInfo::Add2dEffect", "pp", 'I', "", "", ""},
    {"_ZN14CBaseModelInfo11Get2dEffectEi", "CBaseModelInfo::Get2dEffect", "pi", 'P', "", "", ""},
    {"_ZN14CBaseModelInfo11SetColModelEP9CColModelb", "CBaseModelInfo::SetColModel", "ppo", 'I', "", "", ""},
    {"_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_", "CBaseModelInfo::SetTexDictionary", "ppp", 'I', "", "", ""},
    {"_ZN14CBaseModelInfo20DeleteCollisionModelEv", "CBaseModelInfo::DeleteCollisionModel", "p", 'I', "", "", ""},
    {"_ZN14CCarFXRenderer15PreRenderUpdateEv", "CCarFXRenderer::PreRenderUpdate", "p", 'I', "", "", ""},
    {"_ZN14CCarFXRenderer15RegisterPluginsEv", "CCarFXRenderer::RegisterPlugins", "p", 'I', "", "", ""},
    {"_ZN14CCarFXRenderer21InitialiseDirtTextureEv", "CCarFXRenderer::InitialiseDirtTexture", "", 'I', "", "", ""},
    {"_ZN14CDamageManager15SetEngineStatusEj", "CDamageManager::SetEngineStatus", "pi", 'I', "", "", ""},
    {"_ZN14CEntryInfoNodedlEPv", "CEntryInfoNode::operator delete", "p", 'I', "", "", ""},
    {"_ZN14CEntryInfoNodenwEm", "CEntryInfoNode::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN14CLoadingScreen14NewChunkLoadedEv", "CLoadingScreen::NewChunkLoaded", "", 'I', "", "", ""},
    {"_ZN14CLoadingScreen15DisplayPCScreenEv", "CLoadingScreen::DisplayPCScreen", "", 'I', "", "", ""},
    {"_ZN14COnscreenTimer17ProcessForDisplayEv", "COnscreenTimer::ProcessForDisplay", "p", 'I', "", "", ""},
    {"_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_", "CStreamingInfo::GetCdPosnAndSize", "pqp", 'I', "", "", ""},
    {"_ZN14CStreamingInfo16SetCdPosnAndSizeEjj", "CStreamingInfo::SetCdPosnAndSize", "pll", 'I', "", "", ""},
    {"_ZN14CStreamingInfo4InitEv", "CStreamingInfo::Init", "p", 'I', "", "", ""},
    {"_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh", "CWeaponEffects::MarkTarget", "ivyyyyfy", 'I', "", "", ""},
    {"_ZN14CWeaponEffects25ClearCrossHairImmediatelyEi", "CWeaponEffects::ClearCrossHairImmediately", "i", 'I', "", "", ""},
    {"_ZN14CWeaponEffects6RenderEv", "CWeaponEffects::Render", "", 'I', "", "", ""},
    {"_ZN14MobileSettings14GetMaxResWidthEv", "MobileSettings::GetMaxResWidth", "p", 'P', "", "", ""},
    {"_ZN14SurfaceInfos_c16GetAdhesionGroupEj", "SurfaceInfos_c::GetAdhesionGroup", "pi", 'P', "", "", ""},
    {"_ZN14SurfaceInfos_c16GetAdhesiveLimitER9CColPoint", "SurfaceInfos_c::GetAdhesiveLimit", "pp", 'P', "", "", ""},
    {"_ZN14SurfaceInfos_c17GetFrictionEffectEj", "SurfaceInfos_c::GetFrictionEffect", "pl", 'F', "", "", ""},
    {"_ZN15CLoadedCarGroup5ClearEv", "CLoadedCarGroup::Clear", "p", 'I', "", "", ""},
    {"_ZN15CPedClothesDesc20HasVisibleNewHairCutEi", "CPedClothesDesc::HasVisibleNewHairCut", "pi", 'I', "", "", ""},
    {"_ZN15CProjectileInfo20RemoveAllProjectilesEv", "CProjectileInfo::RemoveAllProjectiles", "", 'I', "", "", ""},
    {"_ZN15CTouchInterface10IsHeldDownENS_9WidgetIDsEi", "CTouchInterface::IsHeldDown", "pii", 'I', "", "", ""},
    {"_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di", "CTouchInterface::IsReleased", "pipi", 'I', "", "", ""},
    {"_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi", "CTouchInterface::IsDoubleTapped", "pioi", 'I', "", "", ""},
    {"_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di", "CTouchInterface::IsPinchZooming", "pipi", 'I', "", "", ""},
    {"_ZN15CTouchInterface6UpdateEv", "CTouchInterface::Update", "p", 'I', "", "", ""},
    {"_ZN15CTouchInterface7DrawAllEb", "CTouchInterface::DrawAll", "po", 'I', "", "", ""},
    {"_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di", "CTouchInterface::IsTouched", "pipi", 'I', "", "", ""},
    {"_ZN16CAtomicModelInfo24SetupVehicleUpgradeFlagsEPKc", "CAtomicModelInfo::SetupVehicleUpgradeFlags", "ps", 'I', "", "", ""},
    {"_ZN16CCollisionPlugin12PluginAttachEv", "CCollisionPlugin::PluginAttach", "p", 'I', "", "", ""},
    {"_ZN16CPedIntelligence10ClearTasksEbb", "CPedIntelligence::ClearTasks", "poo", 'I', "", "", ""},
    {"_ZN16CPedIntelligence19ProcessAfterProcColEv", "CPedIntelligence::ProcessAfterProcCol", "p", 'I', "", "", ""},
    {"_ZN16CStreamedScripts10InitialiseEv", "CStreamedScripts::Initialise", "p", 'I', "", "", ""},
    {"_ZN16CStreamedScripts14RegisterScriptEPKc", "CStreamedScripts::RegisterScript", "ps", 'I', "", "", ""},
    {"_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector", "CTaskSimpleClimb::GetCameraTargetPos", "ppV", 'P', "", "", ""},
    {"_ZN16CTaskSimpleClimb22GetCameraStickModifierEP4CPedRfS2_S2_S2_", "CTaskSimpleClimb::GetCameraStickModifier", "pprrrr", 'P', "", "", ""},
    {"_ZN16CTaskSimpleFight12GetComboTypeEPc", "CTaskSimpleFight::GetComboType", "ps", 'P', "", "", ""},
    {"_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih", "IKChainManager_c::LookAt", "psppiiVyfiiy", 'I', "", "", ""},
    {"_ZN16IKChainManager_c6UpdateEf", "IKChainManager_c::Update", "pf", 'I', "", "", ""},
    {"_ZN16cHandlingDataMgr13FindExactWordEPcS0_ii", "cHandlingDataMgr::FindExactWord", "pssii", 'P', "", "", ""},
    {"_ZN16cHandlingDataMgr13GetHandlingIdEPKc", "cHandlingDataMgr::GetHandlingId", "pp", 'P', "", "", ""},
    {"_ZN16cHandlingDataMgr14GetBoatPointerEh", "cHandlingDataMgr::GetBoatPointer", "py", 'P', "", "", ""},
    {"_ZN16cHandlingDataMgr22ConvertDataToGameUnitsEP13tHandlingData", "cHandlingDataMgr::ConvertDataToGameUnits", "pp", 'I', "", "", ""},
    {"_ZN16cHandlingDataMgr26ConvertBikeDataToGameUnitsEP17tBikeHandlingData", "cHandlingDataMgr::ConvertBikeDataToGameUnits", "pp", 'I', "", "", ""},
    {"_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc", "CEntryExitManager::AddOne", "fffffffffffiiiiiis", 'P', "", "", ""},
    {"_ZN17CEventGlobalGroup14AddEventsToPedEP4CPed", "CEventGlobalGroup::AddEventsToPed", "pp", 'I', "", "", ""},
    {"_ZN17CEventGlobalGroup16AddEventsToGroupEP9CPedGroup", "CEventGlobalGroup::AddEventsToGroup", "pp", 'I', "", "", ""},
    {"_ZN17CStuntJumpManager6AddOneERK9CBoundBoxS2_RK7CVectori", "CStuntJumpManager::AddOne", "pppi", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo15AddWheelUpgradeEii", "CVehicleModelInfo::AddWheelUpgrade", "ii", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo18CLinkedUpgradeList14AddUpgradeLinkEss", "CVehicleModelInfo::CLinkedUpgradeList::AddUpgradeLink", "phh", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo19LoadEnvironmentMapsEv", "CVehicleModelInfo::LoadEnvironmentMaps", "", 'I', "", "", ""},
    {"_ZN17CVehicleModelInfo8AddRemapEPKc", "CVehicleModelInfo::AddRemap", "ps", 'I', "", "", ""},
    {"_ZN17CVehicleRecording21RegisterRecordingFileEPKc", "CVehicleRecording::RegisterRecordingFile", "s", 'I', "", "", ""},
    {"_ZN17CVehicleRecording30SaveOrRetrieveDataForThisFrameEv", "CVehicleRecording::SaveOrRetrieveDataForThisFrame", "p", 'I', "", "", ""},
    {"_ZN17CVehicleRecording6RenderEv", "CVehicleRecording::Render", "p", 'I', "", "", ""},
    {"_ZN17CWidgetPlayerInfo23PassesDisplayConditionsEv", "CWidgetPlayerInfo::PassesDisplayConditions", "p", 'I', "", "", ""},
    {"_ZN18CCustomRoadsignMgr20RenderRoadsignAtomicEP8RpAtomicRK7CVector", "CCustomRoadsignMgr::RenderRoadsignAtomic", "ppp", 'I', "", "", ""},
    {"_ZN18CPtrNodeDoubleLinkdlEPv", "CPtrNodeDoubleLink::operator delete", "p", 'I', "", "", ""},
    {"_ZN18CPtrNodeDoubleLinknwEm", "CPtrNodeDoubleLink::operator new", "l", 'P', "alloc", "", ""},
    {"_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed", "CTaskSimpleJetPack::DropJetPack", "pp", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins12PluginAttachEv", "CVisibilityPlugins::PluginAttach", "", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins19SetRenderWareCameraEP8RwCamera", "CVisibilityPlugins::SetRenderWareCamera", "p", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv", "CVisibilityPlugins::RenderWeaponPedsForPC", "", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins27RenderReallyDrawLastObjectsEv", "CVisibilityPlugins::RenderReallyDrawLastObjects", "", 'I', "", "", ""},
    {"_ZN19CEventScriptCommandC1EiP5CTaskb", "CEventScriptCommand::CEventScriptCommand", "pipo", 'I', "", "", ""},
    {"_ZN19CEventScriptCommandD1Ev", "CEventScriptCommand::~CEventScriptCommand", "p", 'I', "", "", ""},
    {"_ZN20CPedGeometryAnalyser21LiesInsideBoundingBoxERK4CPedRK7CVectorR7CEntity", "CPedGeometryAnalyser::LiesInsideBoundingBox", "pppp", 'I', "", "", ""},
    {"_ZN20CTaskComplexEnterCar22GetCameraStickModifierEP4CPedfRfS2_S2_S2_", "CTaskComplexEnterCar::GetCameraStickModifier", "ppfrrrr", 'P', "", "", ""},
    {"_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb", "CTaskComplexLeaveCar::CTaskComplexLeaveCar", "ppiioo", 'I', "", "", ""},
    {"_ZN21CModelInfoAccelerator3EndEPc", "CModelInfoAccelerator::End", "s", 'I', "", "", ""},
    {"_ZN21CModelInfoAccelerator5BeginEPc", "CModelInfoAccelerator::Begin", "s", 'I', "", "", ""},
    {"_ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc", "CModelInfoAccelerator::GetEntry", "ppps", 'I', "getentry", "", ""},
    {"_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori", "CWidgetButtonEnterCar::SetEnterCarVehicleType", "piiopi", 'I', "", "", ""},
    {"_ZN22CInformGroupEventQueue7ProcessEv", "CInformGroupEventQueue::Process", "p", 'I', "", "", ""},
    {"_ZN22CPedScriptedTaskRecord7ProcessEv", "CPedScriptedTaskRecord::Process", "p", 'I', "", "", ""},
    {"_ZN22CRealTimeShadowManager6UpdateEv", "CRealTimeShadowManager::Update", "p", 'I', "", "", ""},
    {"_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed", "CTaskSimpleGangDriveBy::FireGun", "pp", 'I', "", "", ""},
    {"_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab", "CTaskSimpleGangDriveBy::CTaskSimpleGangDriveBy", "pppfzzo", 'I', "", "", ""},
    {"_ZN22CTaskSimpleGangDriveByD1Ev", "CTaskSimpleGangDriveBy::~CTaskSimpleGangDriveBy", "p", 'I', "", "", ""},
    {"_ZN23CAEPedSpeechAudioEntity15GetAudioPedTypeEPc", "CAEPedSpeechAudioEntity::GetAudioPedType", "ps", 'P', "", "", ""},
    {"_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs", "CAEPedSpeechAudioEntity::GetVoice", "psh", 'P', "", "", ""},
    {"_ZN23CCustomBuildingRenderer12PluginAttachEv", "CCustomBuildingRenderer::PluginAttach", "p", 'I', "", "", ""},
    {"_ZN24CControllerConfigManager18AffectPadFromMouseEv", "CControllerConfigManager::AffectPadFromMouse", "p", 'I', "", "", ""},
    {"_ZN24CControllerConfigManager21AffectPadFromKeyBoardEv", "CControllerConfigManager::AffectPadFromKeyBoard", "p", 'I', "", "", ""},
    {"_ZN24CControllerConfigManager27ClearSimButtonPressCheckersEv", "CControllerConfigManager::ClearSimButtonPressCheckers", "p", 'I', "", "", ""},
    {"_ZN24CControllerConfigManager34GetMouseButtonAssociatedWithActionE18e_ControllerAction", "CControllerConfigManager::GetMouseButtonAssociatedWithAction", "pi", 'P', "", "", ""},
    {"_ZN24CInformFriendsEventQueue7ProcessEv", "CInformFriendsEventQueue::Process", "p", 'I', "", "", ""},
    {"_ZN26CTaskComplexGoPickUpEntityC1EP7CEntity12AssocGroupId", "CTaskComplexGoPickUpEntity::CTaskComplexGoPickUpEntity", "ppi", 'I', "", "", ""},
    {"_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle", "CTaskComplexEnterCarAsDriver::CTaskComplexEnterCarAsDriver", "pp", 'I', "", "", ""},
    {"_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib", "CTaskComplexEnterCarAsPassenger::CTaskComplexEnterCarAsPassenger", "ppio", 'I', "", "", ""},
    {"_ZN4CBox3SetERK7CVectorS2_", "CBox::Set", "ppp", 'I', "", "", ""},
    {"_ZN4CHID10ImplementsE10HIDMapping", "CHID::Implements", "pi", 'I', "", "", ""},
    {"_ZN4CHID10IsReleasedE10HIDMapping", "CHID::IsReleased", "pi", 'I', "", "", ""},
    {"_ZN4CHID12GetInputTypeEv", "CHID::GetInputType", "p", 'P', "", "", ""},
    {"_ZN4CHID15FlushQueuedTextEv", "CHID::FlushQueuedText", "p", 'I', "", "", ""},
    {"_ZN4CHID16GetMappingWeightE10HIDMapping", "CHID::GetMappingWeight", "pi", 'P', "", "", ""},
    {"_ZN4CHID19CheckForInputChangeEv", "CHID::CheckForInputChange", "p", 'I', "", "", ""},
    {"_ZN4CHID9IsPressedE10HIDMappingPf", "CHID::IsPressed", "pir", 'I', "", "", ""},
    {"_ZN4CHud13DrawAfterFadeEv", "CHud::DrawAfterFade", "", 'I', "", "", ""},
    {"_ZN4CHud14SetHelpMessageEPKcPtbbbj", "CHud::SetHelpMessage", "pqoooi", 'I', "", "", ""},
    {"_ZN4CHud4DrawEv", "CHud::Draw", "", 'I', "", "", ""},
    {"_ZN4CPad10StartShakeEshj", "CPad::StartShake", "phyi", 'I', "", "", ""},
    {"_ZN4CPad11GetLookLeftEb", "CPad::GetLookLeft", "po", 'P', "", "", ""},
    {"_ZN4CPad12CinemaCameraEv", "CPad::CinemaCamera", "p", 'I', "", "", ""},
    {"_ZN4CPad12GetLookRightEb", "CPad::GetLookRight", "po", 'P', "", "", ""},
    {"_ZN4CPad12SniperZoomInEv", "CPad::SniperZoomIn", "p", 'I', "", "", ""},
    {"_ZN4CPad13SniperZoomOutEv", "CPad::SniperZoomOut", "p", 'I', "", "", ""},
    {"_ZN4CPad14GetCarGunFiredEbb", "CPad::GetCarGunFired", "poo", 'P', "", "", ""},
    {"_ZN4CPad14GetExitVehicleEv", "CPad::GetExitVehicle", "p", 'P', "", "", ""},
    {"_ZN4CPad15AimWeaponUpDownEP4CPedPb", "CPad::AimWeaponUpDown", "ppB", 'I', "", "", ""},
    {"_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb", "CPad::GetCarGunUpDown", "popfo", 'P', "", "", ""},
    {"_ZN4CPad15GetJetpackHoverEv", "CPad::GetJetpackHover", "p", 'P', "", "", ""},
    {"_ZN4CPad15GetLeftAnalogueEP9CVector2D", "CPad::GetLeftAnalogue", "pp", 'P', "", "", ""},
    {"_ZN4CPad15StopPadsShakingEv", "CPad::StopPadsShaking", "p", 'I', "", "", ""},
    {"_ZN4CPad16GetExitTargetingEv", "CPad::GetExitTargeting", "p", 'P', "", "", ""},
    {"_ZN4CPad16GetPedWalkUpDownEv", "CPad::GetPedWalkUpDown", "p", 'P', "", "", ""},
    {"_ZN4CPad16LookAroundUpDownEv", "CPad::LookAroundUpDown", "p", 'I', "", "", ""},
    {"_ZN4CPad17ClearMouseHistoryEv", "CPad::ClearMouseHistory", "p", 'I', "", "", ""},
    {"_ZN4CPad17GetSteeringUpDownEv", "CPad::GetSteeringUpDown", "p", 'P', "", "", ""},
    {"_ZN4CPad17IsFlyingRCVehicleEv", "CPad::IsFlyingRCVehicle", "p", 'I', "", "", ""},
    {"_ZN4CPad18AimWeaponLeftRightEP4CPedPb", "CPad::AimWeaponLeftRight", "ppB", 'I', "", "", ""},
    {"_ZN4CPad19ExitVehicleJustDownEbP8CVehiclebRK7CVector", "CPad::ExitVehicleJustDown", "popop", 'I', "", "", ""},
    {"_ZN4CPad19GetLookBehindForCarEv", "CPad::GetLookBehindForCar", "p", 'P', "", "", ""},
    {"_ZN4CPad19GetLookBehindForPedEv", "CPad::GetLookBehindForPed", "p", 'P', "", "", ""},
    {"_ZN4CPad19GetPedWalkLeftRightEv", "CPad::GetPedWalkLeftRight", "p", 'P', "", "", ""},
    {"_ZN4CPad19LookAroundLeftRightEv", "CPad::LookAroundLeftRight", "p", 'I', "", "", ""},
    {"_ZN4CPad20CraneReleaseJustDownEv", "CPad::CraneReleaseJustDown", "p", 'I', "", "", ""},
    {"_ZN4CPad20GetSteeringLeftRightEv", "CPad::GetSteeringLeftRight", "p", 'P', "", "", ""},
    {"_ZN4CPad23CycleWeaponLeftJustDownEv", "CPad::CycleWeaponLeftJustDown", "p", 'I', "", "", ""},
    {"_ZN4CPad23ShiftTargetLeftJustDownEv", "CPad::ShiftTargetLeftJustDown", "p", 'I', "", "", ""},
    {"_ZN4CPad24CycleWeaponRightJustDownEv", "CPad::CycleWeaponRightJustDown", "p", 'I', "", "", ""},
    {"_ZN4CPad24ShiftTargetRightJustDownEv", "CPad::ShiftTargetRightJustDown", "p", 'I', "", "", ""},
    {"_ZN4CPad26GetForceCameraBehindPlayerEv", "CPad::GetForceCameraBehindPlayer", "p", 'P', "", "", ""},
    {"_ZN4CPad27CycleCameraModeDownJustDownEv", "CPad::CycleCameraModeDownJustDown", "p", 'I', "", "", ""},
    {"_ZN4CPad6GetPadEi", "CPad::GetPad", "i", 'P', "", "", ""},
    {"_ZN4CPad9GetTargetEb", "CPad::GetTarget", "po", 'P', "", "", ""},
    {"_ZN4CPad9GetWeaponEP4CPedb", "CPad::GetWeapon", "ppo", 'P', "", "", ""},
    {"_ZN4CPed10GiveWeaponE11eWeaponTypejb", "CPed::GiveWeapon", "piio", 'I', "", "", ""},
    {"_ZN4CPed11SetPedStateE9ePedState", "CPed::SetPedState", "pi", 'I', "", "", ""},
    {"_ZN4CPed14GetWeaponSkillEv", "CPed::GetWeaponSkill", "p", 'P', "", "", ""},
    {"_ZN4CPed14IsPedInControlEv", "CPed::IsPedInControl", "p", 'I', "", "", ""},
    {"_ZN4CPed14KillPedWithCarEP8CVehiclefb", "CPed::KillPedWithCar", "ppfo", 'I', "", "", ""},
    {"_ZN4CPed15GetBonePositionER5RwV3djb", "CPed::GetBonePosition", "pVio", 'P', "", "", ""},
    {"_ZN4CPed16SetCurrentWeaponE11eWeaponType", "CPed::SetCurrentWeapon", "pi", 'I', "", "", ""},
    {"_ZN4CPed19PositionAttachedPedEv", "CPed::PositionAttachedPed", "p", 'I', "", "", ""},
    {"_ZN4CPed19SetPedPositionInCarEv", "CPed::SetPedPositionInCar", "p", 'I', "", "", ""},
    {"_ZN4CPed25CanWeRunAndFireWithWeaponEv", "CPed::CanWeRunAndFireWithWeapon", "p", 'I', "", "", ""},
    {"_ZN4CPed3SayEtjfhhh", "CPed::Say", "ptifyyy", 'I', "", "", ""},
    {"_ZN4Fx_c19TriggerWaterHydrantER7CVector", "Fx_c::TriggerWaterHydrant", "pV", 'I', "", "", ""},
    {"_ZN4Fx_c6RenderEP8RwCamerah", "Fx_c::Render", "py", 'I', "", "", ""},
    {"_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff", "Fx_c::AddSparks", "pVVfivyff", 'I', "", "", ""},
    {"_ZN5CBike19CalculateLeanMatrixEv", "CBike::CalculateLeanMatrix", "p", 'I', "", "", ""},
    {"_ZN5CDraw20CalculateAspectRatioEv", "CDraw::CalculateAspectRatio", "", 'I', "", "", ""},
    {"_ZN5CDraw6SetFOVEfb", "CDraw::SetFOV", "fo", 'I', "", "", ""},
    {"_ZN5CFont10SetJustifyEh", "CFont::SetJustify", "py", 'I', "", "", ""},
    {"_ZN5CFont11PrintStringEffPt", "CFont::PrintString", "pffq", 'I', "", "", ""},
    {"_ZN5CFont12InitPerFrameEv", "CFont::InitPerFrame", "p", 'I', "", "", ""},
    {"_ZN5CFont12SetAlphaFadeEf", "CFont::SetAlphaFade", "pf", 'I', "", "", ""},
    {"_ZN5CFont12SetDropColorE5CRGBA", "CFont::SetDropColor", "pi", 'I', "", "", ""},
    {"_ZN5CFont12SetFontStyleEh", "CFont::SetFontStyle", "py", 'I', "", "", ""},
    {"_ZN5CFont13SetBackgroundEhh", "CFont::SetBackground", "pyy", 'I', "", "", ""},
    {"_ZN5CFont14SetOrientationEh", "CFont::SetOrientation", "py", 'I', "", "", ""},
    {"_ZN5CFont15SetProportionalEh", "CFont::SetProportional", "py", 'I', "", "", ""},
    {"_ZN5CFont16RenderFontBufferEv", "CFont::RenderFontBuffer", "p", 'I', "", "", ""},
    {"_ZN5CFont18SetBackgroundColorE5CRGBA", "CFont::SetBackgroundColor", "pi", 'I', "", "", ""},
    {"_ZN5CFont7SetEdgeEa", "CFont::SetEdge", "pz", 'I', "", "", ""},
    {"_ZN5CFont8SetColorE5CRGBA", "CFont::SetColor", "pi", 'I', "", "", ""},
    {"_ZN5CFont8SetScaleEf", "CFont::SetScale", "pf", 'I', "", "", ""},
    {"_ZN5CFont8SetWrapxEf", "CFont::SetWrapx", "pf", 'I', "", "", ""},
    {"_ZN5CFont9GetHeightEb", "CFont::GetHeight", "po", 'I', "", "", ""},
    {"_ZN5CGame13FinalShutdownEv", "CGame::FinalShutdown", "", 'I', "", "", ""},
    {"_ZN5CGame18ShutdownRenderWareEv", "CGame::ShutdownRenderWare", "", 'I', "", "", ""},
    {"_ZN5CGame22InitialiseOnceBeforeRWEv", "CGame::InitialiseOnceBeforeRW", "", 'I', "", "", ""},
    {"_ZN5CGame7ProcessEv", "CGame::Process", "", 'I', "", "", ""},
    {"_ZN5CHeli19Pre_SearchLightConeEv", "CHeli::Pre_SearchLightCone", "p", 'I', "", "", ""},
    {"_ZN5CHeli20Post_SearchLightConeEv", "CHeli::Post_SearchLightCone", "p", 'I', "", "", ""},
    {"_ZN5CHeli25RenderAllHeliSearchLightsEv", "CHeli::RenderAllHeliSearchLights", "p", 'I', "", "", ""},
    {"_ZN5CRGBAC1Ehhhh", "CRGBA::CRGBA", "pyyyy", 'I', "", "", ""},
    {"_ZN5CTasknwEm", "CTask::operator new", "pl", 'I', "", "", ""},
    {"_ZN5CText3GetEPKc", "CText::Get", "pp", 'P', "", "", ""},
    {"_ZN6CBirds6RenderEv", "CBirds::Render", "p", 'I', "", "", ""},
    {"_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed", "CCrime::ReportCrime", "ppp", 'I', "", "", ""},
    {"_ZN6CDebug22DebugDisplayTextBufferEv", "CDebug::DebugDisplayTextBuffer", "p", 'I', "", "", ""},
    {"_ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b", "CGlass::WindowRespondsToCollision", "pfvvo", 'I', "", "", ""},
    {"_ZN6CGlass29WindowRespondsToSoftCollisionEP7CEntityf", "CGlass::WindowRespondsToSoftCollision", "pf", 'I', "", "", ""},
    {"_ZN6CGlass6RenderEv", "CGlass::Render", "", 'I', "", "", ""},
    {"_ZN6CRopes6RenderEv", "CRopes::Render", "p", 'I', "", "", ""},
    {"_ZN6CStats12GetStatValueEt", "CStats::GetStatValue", "t", 'F', "", "", ""},
    {"_ZN6CStats13DecrementStatEtf", "CStats::DecrementStat", "tf", 'I', "", "", ""},
    {"_ZN6CStats13IncrementStatEtf", "CStats::IncrementStat", "tf", 'I', "", "", ""},
    {"_ZN6CStats16SetNewRecordStatEtf", "CStats::SetNewRecordStat", "tf", 'I', "", "", ""},
    {"_ZN6CStats21UpdateStatsWhenFlyingEP8CVehicle", "CStats::UpdateStatsWhenFlying", "p", 'I', "", "", ""},
    {"_ZN6CStats22UpdateStatsWhenDrivingEP8CVehicle", "CStats::UpdateStatsWhenDriving", "p", 'I', "", "", ""},
    {"_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities", "CStats::GetFatAndMuscleModifier", "i", 'F', "", "", ""},
    {"_ZN6CStats26UpdateStatsWhenOnMotorBikeEP5CBike", "CStats::UpdateStatsWhenOnMotorBike", "p", 'I', "", "", ""},
    {"_ZN6CStats30DisplayScriptStatUpdateMessageEhjf", "CStats::DisplayScriptStatUpdateMessage", "yif", 'I', "", "", ""},
    {"_ZN6CTimer12EndUserPauseEv", "CTimer::EndUserPause", "", 'I', "", "", ""},
    {"_ZN6CTimer14StartUserPauseEv", "CTimer::StartUserPause", "", 'I', "", "", ""},
    {"_ZN6CTimer4StopEv", "CTimer::Stop", "", 'I', "", "", ""},
    {"_ZN6CTimer6UpdateEv", "CTimer::Update", "", 'I', "", "", ""},
    {"_ZN6CTrain10InitTrainsEv", "CTrain::InitTrains", "p", 'I', "", "", ""},
    {"_ZN6CWorld14ClearScanCodesEv", "CWorld::ClearScanCodes", "", 'I', "", "", ""},
    {"_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb", "CWorld::FindObjectsInRange", "pfoqhpooooo", 'P', "", "", ""},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb", "CWorld::ProcessLineOfSight", "ppppoooooooo", 'I', "", "", ""},
    {"_ZN6CWorld19FindRoofZFor3DCoordEfffPb", "CWorld::FindRoofZFor3DCoord", "fffB", 'P', "", "", ""},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", "CWorld::ProcessVerticalLine", "Vfppoooooop", 'I', "vertline", "", ""},
    {"_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity", "CWorld::FindGroundZFor3DCoord", "fffBp", 'P', "", "", ""},
    {"_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb", "CWorld::GetIsLineOfSightClear", "ppooooooo", 'I', "", "", ""},
    {"_ZN6CWorld22SetAllCarsCanBeDamagedEb", "CWorld::SetAllCarsCanBeDamaged", "o", 'I', "", "", ""},
    {"_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb", "CWorld::TestSphereAgainstWorld", "vfpoooooo", 'I', "", "", ""},
    {"_ZN6CWorld25ProcessPedsAfterPreRenderEv", "CWorld::ProcessPedsAfterPreRender", "", 'I', "", "", ""},
    {"_ZN6CWorld27ExtinguishAllCarFiresInAreaE7CVectorf", "CWorld::ExtinguishAllCarFiresInArea", "vf", 'I', "", "", ""},
    {"_ZN6CWorld32StopAllLawEnforcersInTheirTracksEv", "CWorld::StopAllLawEnforcersInTheirTracks", "", 'I', "", "", ""},
    {"_ZN6CWorld3AddEP7CEntity", "CWorld::Add", "p", 'I', "", "", ""},
    {"_ZN6CWorld6RemoveEP7CEntity", "CWorld::Remove", "p", 'I', "", "", ""},
    {"_ZN7CBridge27ThisIsABridgeObjectMovingUpEj", "CBridge::ThisIsABridgeObjectMovingUp", "pi", 'I', "", "", ""},
    {"_ZN7CCamera10FindCamFOVEv", "CCamera::FindCamFOV", "p", 'P', "", "", ""},
    {"_ZN7CCamera11ProcessFadeEv", "CCamera::ProcessFade", "p", 'I', "", "", ""},
    {"_ZN7CCamera13SetFadeColourEhhh", "CCamera::SetFadeColour", "pyyy", 'I', "", "", ""},
    {"_ZN7CCamera16ProcessMusicFadeEv", "CCamera::ProcessMusicFade", "p", 'I', "", "", ""},
    {"_ZN7CCamera16RenderMotionBlurEv", "CCamera::RenderMotionBlur", "p", 'I', "", "", ""},
    {"_ZN7CCamera17IsTargetingActiveEP10CPlayerPed", "CCamera::IsTargetingActive", "pp", 'I', "", "", ""},
    {"_ZN7CCamera18RestoreWithJumpCutEv", "CCamera::RestoreWithJumpCut", "p", 'I', "", "", ""},
    {"_ZN7CCamera18SetMotionBlurAlphaEi", "CCamera::SetMotionBlurAlpha", "pi", 'I', "", "", ""},
    {"_ZN7CCamera19GetScreenFadeStatusEv", "CCamera::GetScreenFadeStatus", "p", 'P', "", "", ""},
    {"_ZN7CCamera21CalculateGroundHeightEj", "CCamera::CalculateGroundHeight", "pl", 'F', "", "", ""},
    {"_ZN7CCamera22SetNewPlayerWeaponModeEsss", "CCamera::SetNewPlayerWeaponMode", "phhh", 'I', "", "", ""},
    {"_ZN7CCamera24DrawBordersForWideScreenEv", "CCamera::DrawBordersForWideScreen", "p", 'I', "", "", ""},
    {"_ZN7CCamera4FadeEfs", "CCamera::Fade", "pfh", 'I', "", "", ""},
    {"_ZN7CClouds14RenderSkyPolysEv", "CClouds::RenderSkyPolys", "", 'I', "", "", ""},
    {"_ZN7CClouds22RenderBottomFromHeightEv", "CClouds::RenderBottomFromHeight", "", 'I', "", "", ""},
    {"_ZN7CClouds6RenderEv", "CClouds::Render", "", 'I', "", "", ""},
    {"_ZN7CCranes31IsThisCarBeingCarriedByAnyCraneEP8CVehicle", "CCranes::IsThisCarBeingCarriedByAnyCrane", "pp", 'I', "", "", ""},
    {"_ZN7CDarkel12DrawMessagesEv", "CDarkel::DrawMessages", "p", 'I', "", "", ""},
    {"_ZN7CEntity10UpdateAnimEv", "CEntity::UpdateAnim", "p", 'I', "", "", ""},
    {"_ZN7CEntity11GetColModelEv", "CEntity::GetColModel", "p", 'P', "", "", ""},
    {"_ZN7CEntity13GetIsOnScreenEv", "CEntity::GetIsOnScreen", "p", 'I', "", "", ""},
    {"_ZN7CEntity13UpdateRpHAnimEv", "CEntity::UpdateRpHAnim", "p", 'I', "", "", ""},
    {"_ZN7CEntity13UpdateRwFrameEv", "CEntity::UpdateRwFrame", "p", 'I', "", "", ""},
    {"_ZN7CEntity16SetupBigBuildingEv", "CEntity::SetupBigBuilding", "p", 'I', "", "", ""},
    {"_ZN7CEntity17RegisterReferenceEPPS_", "CEntity::RegisterReference", "pp", 'I', "", "", ""},
    {"_ZN7CEntity19CleanUpOldReferenceEPPS_", "CEntity::CleanUpOldReference", "pp", 'I', "", "", ""},
    {"_ZN7CEntity24DoesNotCollideWithFlyersEv", "CEntity::DoesNotCollideWithFlyers", "p", 'I', "", "", ""},
    {"_ZN7CEntity3AddEv", "CEntity::Add", "p", 'I', "", "", ""},
    {"_ZN7CEntity6RemoveEv", "CEntity::Remove", "p", 'I', "", "", ""},
    {"_ZN7CGarage19FindDoorsWithGarageEPP7CObjectS2_", "CGarage::FindDoorsWithGarage", "ppp", 'P', "", "", ""},
    {"_ZN7CKeyGen15GetUppercaseKeyEPKc", "CKeyGen::GetUppercaseKey", "pp", 'P', "", "", ""},
    {"_ZN7CMatrix12UpdateMatrixEP11RwMatrixTag", "CMatrix::UpdateMatrix", "pm", 'I', "matcopy", "", ""},
    {"_ZN7CMatrix13ForceUpVectorE7CVector", "CMatrix::ForceUpVector", "pv", 'I', "", "", ""},
    {"_ZN7CMatrix14SetRotateZOnlyEf", "CMatrix::SetRotateZOnly", "pf", 'I', "setrotatez", "", ""},
    {"_ZN7CMatrix15ReorthogonaliseEv", "CMatrix::Reorthogonalise", "p", 'I', "", "", ""},
    {"_ZN7CMatrix6UpdateEv", "CMatrix::Update", "p", 'I', "", "", ""},
    {"_ZN7CMatrix9SetRotateEfff", "CMatrix::SetRotate", "pfff", 'I', "", "", ""},
    {"_ZN7CMatrixC1ERKS_", "CMatrix::CMatrix", "pp", 'I', "", "", ""},
    {"_ZN7CMatrixD1Ev", "CMatrix::~CMatrix", "p", 'I', "", "", ""},
    {"_ZN7CMatrixaSERKS_", "CMatrix::operator=", "pp", 'I', "", "", ""},
    {"_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType", "CObject::ObjectDamage", "pfVvpi", 'I', "", "", ""},
    {"_ZN7CObject16ObjectFireDamageEfP7CEntity", "CObject::ObjectFireDamage", "pfp", 'I', "", "", ""},
    {"_ZN7CObject19ProcessControlLogicEv", "CObject::ProcessControlLogic", "p", 'I', "", "", ""},
    {"_ZN7CSphere3SetEfRK7CVector", "CSphere::Set", "pfp", 'I', "", "", ""},
    {"_ZN7CSprite16CalcHorizonCoorsEv", "CSprite::CalcHorizonCoors", "p", 'I', "", "", ""},
    {"_ZN7CVector9NormaliseEv", "CVector::Normalise", "V", 'F', "normalise", "", ""},
    {"_ZN7CWanted21SetMaximumWantedLevelEi", "CWanted::SetMaximumWantedLevel", "pi", 'I', "", "", ""},
    {"_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb", "CWeapon::FireInstantHit", "ppVVpVVoo", 'I', "", "", ""},
    {"_ZN7CWeapon31PickTargetForHeatSeekingMissileE7CVectorS0_fP7CEntitybS2_", "CWeapon::PickTargetForHeatSeekingMissile", "pvvfpop", 'I', "", "", ""},
    {"_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_", "CWeapon::FindNearestTargetEntityWithScreenCoors", "pfffvrr", 'P', "", "", ""},
    {"_ZN7CWeapon6UpdateEP4CPed", "CWeapon::Update", "pp", 'I', "", "", ""},
    {"_ZN7CWeaponC1E11eWeaponTypei", "CWeapon::CWeapon", "pii", 'I', "", "", ""},
    {"_ZN7CWidget10GetEnabledEv", "CWidget::GetEnabled", "p", 'P', "", "", ""},
    {"_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh", "CCarCtrl::CreateCarForScript", "ivy", 'P', "", "", ""},
    {"_ZN8CCarCtrl19FindGhostRoadHeightEP8CVehicle", "CCarCtrl::FindGhostRoadHeight", "p", 'P', "", "", ""},
    {"_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle", "CCarCtrl::SwitchVehicleToRealPhysics", "p", 'I', "", "", ""},
    {"_ZN8CColLine3SetERK7CVectorS2_", "CColLine::Set", "ppp", 'I', "", "", ""},
    {"_ZN8CCoronas17RenderReflectionsEv", "CCoronas::RenderReflections", "", 'I', "", "", ""},
    {"_ZN8CCoronas19RenderSunReflectionEv", "CCoronas::RenderSunReflection", "", 'I', "", "", ""},
    {"_ZN8CCoronas6RenderEv", "CCoronas::Render", "", 'I', "", "", ""},
    {"_ZN8CCredits6RenderEv", "CCredits::Render", "", 'I', "", "", ""},
    {"_ZN8CCredits6UpdateEv", "CCredits::Update", "", 'I', "", "", ""},
    {"_ZN8CFileMgr6SetDirEPKc", "CFileMgr::SetDir", "s", 'I', "", "", ""},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", "CFileMgr::OpenFile", "ss", 'I', "", "", ""},
    {"_ZN8CFileMgr8ReadLineEyPci", "CFileMgr::ReadLine", "lbi", 'I', "readline", "", ""},
    {"_ZN8CFileMgr8Read_oldEyPci", "CFileMgr::Read_old", "lsi", 'I', "", "", ""},
    {"_ZN8CFileMgr9CloseFileEy", "CFileMgr::CloseFile", "l", 'I', "", "", ""},
    {"_ZN8CFileMgr9ReadBytesEyPci", "CFileMgr::ReadBytes", "lpi", 'I', "", "", ""},
    {"_ZN8CGarages13PrintMessagesEv", "CGarages::PrintMessages", "", 'I', "", "", ""},
    {"_ZN8CGarages21CameraShouldBeOutsideEv", "CGarages::CameraShouldBeOutside", "", 'I', "", "", ""},
    {"_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector", "CGarages::IsPointInAGarageCameraZone", "v", 'I', "", "", ""},
    {"_ZN8CGarages6AddOneEffffffffhjPcj", "CGarages::AddOne", "ffffffffyisi", 'I', "", "", ""},
    {"_ZN8CGeneral11GetATanOfXYEff", "CGeneral::GetATanOfXY", "ff", 'F', "atanxy", "", ""},
    {"_ZN8CMirrors16BeforeMainRenderEv", "CMirrors::BeforeMainRender", "", 'I', "", "", ""},
    {"_ZN8CMirrors16RenderReflBufferEb", "CMirrors::RenderReflBuffer", "o", 'I', "", "", ""},
    {"_ZN8CMirrors17RenderReflectionsEv", "CMirrors::RenderReflections", "", 'I', "", "", ""},
    {"_ZN8CMirrors18RenderMirrorBufferEb", "CMirrors::RenderMirrorBuffer", "o", 'I', "", "", ""},
    {"_ZN8CPedType11FindPedTypeEPc", "CPedType::FindPedType", "ps", 'P', "", "", ""},
    {"_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc", "CPickups::GenerateNewOne", "viyiios", 'I', "", "", ""},
    {"_ZN8CPickups15CreateSomeMoneyE7CVectori", "CPickups::CreateSomeMoney", "vi", 'I', "", "", ""},
    {"_ZN8CPickups16RenderPickUpTextEv", "CPickups::RenderPickUpText", "", 'I', "", "", ""},
    {"_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf", "CShadows::StoreStaticShadow", "lypVffffhyyyfffof", 'I', "", "", ""},
    {"_ZN8CShadows19RenderStaticShadowsEb", "CShadows::RenderStaticShadows", "o", 'I', "", "", ""},
    {"_ZN8CShadows19RenderStoredShadowsEb", "CShadows::RenderStoredShadows", "o", 'I', "", "", ""},
    {"_ZN8CShadows19UpdateStaticShadowsEv", "CShadows::UpdateStaticShadows", "", 'I', "", "", ""},
    {"_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb", "CShadows::StoreShadowToBeRendered", "ypVffffhyyyfofpo", 'I', "", "", ""},
    {"_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector", "CVehicle::InflictDamage", "pppfv", 'I', "", "", ""},
    {"_ZN8CVehicle20FindTyreNearestPointEff", "CVehicle::FindTyreNearestPoint", "pff", 'P', "", "", ""},
    {"_ZN8CVehicle25CanUseCameraHeightSettingEv", "CVehicle::CanUseCameraHeightSetting", "p", 'I', "", "", ""},
    {"_ZN8CWeather17RenderRainStreaksEv", "CWeather::RenderRainStreaks", "p", 'I', "", "", ""},
    {"_ZN8CZoneDef10FindCenterEv", "CZoneDef::FindCenter", "p", 'P', "", "", ""},
    {"_ZN9C2dEffect12PluginAttachEv", "C2dEffect::PluginAttach", "p", 'I', "", "", ""},
    {"_ZN9CColAccel12addIPLEntityEPP7CEntityii", "CColAccel::addIPLEntity", "bii", 'I', "", "", ""},
    {"_ZN9CColAccel14isCacheLoadingEv", "CColAccel::isCacheLoading", "", 'I', "", "", ""},
    {"_ZN9CColAccel15cacheIPLSectionEPP7CEntityi", "CColAccel::cacheIPLSection", "bi", 'I', "", "", ""},
    {"_ZN9CColModel12AllocateDataEiiiiib", "CColModel::AllocateData", "piiiiio", 'P', "", "", ""},
    {"_ZN9CColModelC1Ev", "CColModel::CColModel", "p", 'I', "", "", ""},
    {"_ZN9CColModelnwEm", "CColModel::operator new", "pl", 'I', "", "", ""},
    {"_ZN9CColStore10AddColSlotEPKc", "CColStore::AddColSlot", "s", 'I', "", "", ""},
    {"_ZN9CColStore11FindColSlotEPKc", "CColStore::FindColSlot", "s", 'I', "", "", ""},
    {"_ZN9CColStore18RemoveAllCollisionEv", "CColStore::RemoveAllCollision", "", 'I', "", "", ""},
    {"_ZN9CColStore20LoadAllBoundingBoxesEv", "CColStore::LoadAllBoundingBoxes", "", 'P', "", "", ""},
    {"_ZN9CColStore24BoundingBoxesPostProcessEv", "CColStore::BoundingBoxesPostProcess", "", 'I', "", "", ""},
    // batch58: GangWarGoingOn statis tanpa argumen; spec
    // "p" lama mencatat sampah register x0 (batch57
    // firerope logdiff@14 orig F19 vs rev F22).
    {"_ZN9CGangWars14GangWarGoingOnEv", "CGangWars::GangWarGoingOn", "", 'I', "", "", ""},
    {"_ZN9CIplStore10AddIplSlotEPKc", "CIplStore::AddIplSlot", "s", 'I', "", "", ""},
    {"_ZN9CIplStore11FindIplSlotEPKc", "CIplStore::FindIplSlot", "s", 'I', "", "", ""},
    {"_ZN9CIplStore16SetupRelatedIplsEPKciPP7CEntity", "CIplStore::SetupRelatedIpls", "sib", 'I', "", "", ""}, // batch62: nama string + array out &gpLoadedBuildings[n] (global DSO, asing sbg p)
    {"_ZN9CIplStore17RemoveRelatedIplsEi", "CIplStore::RemoveRelatedIpls", "i", 'I', "", "", ""},
    {"_ZN9CIplStore20LoadAllRemainingIplsEv", "CIplStore::LoadAllRemainingIpls", "", 'P', "", "", ""},
    {"_ZN9CIplStore22GetIplEntityIndexArrayEi", "CIplStore::GetIplEntityIndexArray", "i", 'P', "", "", ""},
    {"_ZN9CIplStore25GetNewIplEntityIndexArrayEi", "CIplStore::GetNewIplEntityIndexArray", "i", 'P', "", "", ""},
    {"_ZN9CMessages13AddBigMessageEPtjt", "CMessages::AddBigMessage", "qit", 'I', "", "", ""},
    {"_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_", "CMessages::AddToPreviousBriefArray", "pqiiiiiiq", 'I', "", "", ""},
    {"_ZN9CMessages7DisplayEh", "CMessages::Display", "y", 'I', "", "", ""},
    {"_ZN9CMessages7ProcessEv", "CMessages::Process", "", 'I', "", "", ""},
    {"_ZN9CPathFind15CalcRoadDensityEff", "CPathFind::CalcRoadDensity", "ff", 'I', "", "", ""},
    {"_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh", "CPathFind::StoreNodeInfoCar", "phhzzhhhfzzooyooyy", 'I', "", "", ""},
    {"_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh", "CPathFind::StoreNodeInfoPed", "phhzzhhhfoyoy", 'I', "", "", ""},
    {"_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb", "CPathFind::FindNodeClosestToCoors", "vyfooooo", 'P', "", "", ""},
    {"_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh", "CPathFind::StoreDetachedNodeInfoCar", "piziffffzzooyooyoy", 'I', "", "", ""},
    {"_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb", "CPathFind::StoreDetachedNodeInfoPed", "piziffffoooyoyo", 'I', "", "", ""},
    {"_ZN9CPedStats14GetPedStatTypeEPc", "CPedStats::GetPedStatType", "ps", 'P', "", "", ""},
    {"_ZN9CPhysical14ApplyMoveSpeedEv", "CPhysical::ApplyMoveSpeed", "p", 'I', "", "", ""},
    {"_ZN9CPhysical14ApplyTurnSpeedEv", "CPhysical::ApplyTurnSpeed", "p", 'I', "", "", ""},
    {"_ZN9CPhysical15AddToMovingListEv", "CPhysical::AddToMovingList", "p", 'I', "", "", ""},
    {"_ZN9CPhysical20RemoveFromMovingListEv", "CPhysical::RemoveFromMovingList", "p", 'I', "", "", ""},
    {"_ZN9CPhysical22PositionAttachedEntityEv", "CPhysical::PositionAttachedEntity", "p", 'I', "", "", ""},
    {"_ZN9CPhysical8GetSpeedE7CVector", "CPhysical::GetSpeed", "pv", 'V', "", "", ""},
    {"_ZN9CPlantMgr6RenderEv", "CPlantMgr::Render", "p", 'I', "", "", ""},
    {"_ZN9CPopCycle7DisplayEv", "CPopCycle::Display", "p", 'I', "", "", ""},
    {"_ZN9CRenderer11RenderRoadsEv", "CRenderer::RenderRoads", "", 'I', "", "", ""},
    {"_ZN9CRenderer19ConstructRenderListEv", "CRenderer::ConstructRenderList", "", 'I', "", "", ""},
    {"_ZN9CRenderer22RenderFadingInEntitiesEv", "CRenderer::RenderFadingInEntities", "", 'I', "", "", ""},
    {"_ZN9CRenderer23RequestObjectsInFrustumEP11RwMatrixTagi", "CRenderer::RequestObjectsInFrustum", "mi", 'I', "", "", ""},
    {"_ZN9CRenderer24RenderEverythingBarRoadsEv", "CRenderer::RenderEverythingBarRoads", "", 'I', "", "", ""},
    {"_ZN9CRenderer24RenderFirstPersonVehicleEv", "CRenderer::RenderFirstPersonVehicle", "", 'I', "", "", ""},
    {"_ZN9CRenderer32RenderFadingInUnderwaterEntitiesEv", "CRenderer::RenderFadingInUnderwaterEntities", "", 'I', "", "", ""},
    {"_ZN9CRenderer9PreRenderEv", "CRenderer::PreRender", "", 'I', "", "", ""},
    {"_ZN9CSprite2d12InitPerFrameEv", "CSprite2d::InitPerFrame", "p", 'I', "", "", ""},
    {"_ZN9CSprite2d16SetRecipNearClipEv", "CSprite2d::SetRecipNearClip", "p", 'I', "", "", ""},
    {"_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA", "CSprite2d::DrawRect", "RC", 'I', "", "", ""},
    {"_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_", "CSprite2d::DrawRect#2", "RCCCC", 'I', "", "", ""},
    {"_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_", "CTheZones::CreateZone", "siffffffis", 'P', "", "", ""},
    {"_ZN9CTimeInfo18FindOtherTimeModelEPKc", "CTimeInfo::FindOtherTimeModel", "pp", 'P', "", "", ""},
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b", "CTxdStore::AddTxdSlot", "sso", 'I', "", "", ""},
    {"_ZN9CTxdStore11FindTxdSlotEPKc", "CTxdStore::FindTxdSlot", "s", 'I', "", "", ""},
    {"_ZN9CTxdStore12PluginAttachEv", "CTxdStore::PluginAttach", "", 'I', "", "", ""},
    {"_ZN9CTxdStore13PopCurrentTxdEv", "CTxdStore::PopCurrentTxd", "", 'I', "", "", ""},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", "CTxdStore::SetCurrentTxd", "is", 'I', "", "", ""},
    {"_ZN9CTxdStore14PushCurrentTxdEv", "CTxdStore::PushCurrentTxd", "", 'I', "", "", ""},
    {"_ZN9CTxdStore6AddRefEi", "CTxdStore::AddRef", "i", 'I', "", "", ""},
    {"_ZN9CTxdStore7LoadTxdEiPKc", "CTxdStore::LoadTxd", "is", 'I', "", "", ""},
    {"_ZNK10CPlayerPed30DrawTriangleForMouseRecruitPedEv", "CPlayerPed::DrawTriangleForMouseRecruitPed", "p", 'I', "", "", ""},
    {"_ZNK12CTaskManager13GetActiveTaskEv", "CTaskManager::GetActiveTask", "p", 'P', "", "", ""},
    {"_ZNK12CTaskManager16GetTaskSecondaryEi", "CTaskManager::GetTaskSecondary", "pi", 'P', "", "", ""},
    {"_ZNK12CTaskManager20FindActiveTaskByTypeEi", "CTaskManager::FindActiveTaskByType", "pi", 'P', "", "", ""},
    {"_ZNK12CTaskManager21GetSimplestActiveTaskEv", "CTaskManager::GetSimplestActiveTask", "p", 'P', "", "", ""},
    {"_ZNK14CDamageManager15GetEngineStatusEv", "CDamageManager::GetEngineStatus", "p", 'I', "", "", ""},
    {"_ZNK16CPedIntelligence11GetTaskDuckEb", "CPedIntelligence::GetTaskDuck", "po", 'P', "", "", ""},
    {"_ZNK16CPedIntelligence11GetTaskHoldEb", "CPedIntelligence::GetTaskHold", "po", 'P', "", "", ""},
    {"_ZNK16CPedIntelligence11GetTaskSwimEv", "CPedIntelligence::GetTaskSwim", "p", 'P', "", "", ""},
    {"_ZNK16CPedIntelligence12GetTaskClimbEv", "CPedIntelligence::GetTaskClimb", "p", 'P', "", "", ""},
    {"_ZNK16CPedIntelligence13GetTaskUseGunEv", "CPedIntelligence::GetTaskUseGun", "p", 'P', "", "", ""},
    {"_ZNK16CPedIntelligence14GetTaskJetPackEv", "CPedIntelligence::GetTaskJetPack", "p", 'P', "", "", ""},
    {"_ZNK16CPedIntelligence15GetTaskFightingEv", "CPedIntelligence::GetTaskFighting", "p", 'P', "", "", ""},
    {"_ZNK16CPedIntelligence17GetUsingParachuteEv", "CPedIntelligence::GetUsingParachute", "p", 'P', "", "", ""},
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", "CSimpleTransform::UpdateMatrix", "pm", 'I', "updatemat", "", ""},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", "CSimpleTransform::UpdateRwMatrix", "pm", 'I', "updatemat2", "", ""},
    {"_ZNK4CPed7IsAliveEv", "CPed::IsAlive", "p", 'I', "", "", ""},
    {"_ZNK4CPed8IsPlayerEv", "CPed::IsPlayer", "p", 'I', "", "", ""},
    {"_ZNK7CEntity13GetIsTouchingERK7CVectorf", "CEntity::GetIsTouching", "pVf", 'I', "", "", ""},
    // batch55: arg2 out-param CVector& -- spec "pV" lama
    // membaca isi out SEBELUM sem boundcentre menulis
    // (1,2,3): sampah stack kedua sisi beda -> logdiff
    // palsu (batch54 physical orig vec 7eed9d40,...).
    // "pp" = ptr-tag stack, nilai out dibandingkan
    // lewat perilaku hilir/state.
    {"_ZNK7CEntity14GetBoundCentreER7CVector", "CEntity::GetBoundCentre", "pp", 'I', "boundcentre", "", ""},
    {"_ZNK7CEntity14GetBoundCentreEv", "CEntity::GetBoundCentre#2", "p", 'P', "", "", ""},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", "CMatrix::UpdateRwMatrix", "pm", 'I', "matcopy2", "", ""},
    {"_ZNK7CWeapon11IsTypeMeleeEv", "CWeapon::IsTypeMelee", "p", 'I', "", "", ""},
    {"_ZNK8CVehicle11CanBeDrivenEv", "CVehicle::CanBeDriven", "p", 'I', "", "", ""},
    {"_ZNK8CVehicle11IsPassengerEPK4CPed", "CVehicle::IsPassenger", "pp", 'I', "", "", ""},
    {"_ZNK8CVehicle12IsUpsideDownEv", "CVehicle::IsUpsideDown", "p", 'I', "", "", ""},
    {"_ZNK8CVehicle13CanPedLeanOutEP4CPed", "CVehicle::CanPedLeanOut", "pi", 'I', "", "", ""},
    {"_ZNK8CVehicle15CanPedOpenLocksEPK4CPed", "CVehicle::CanPedOpenLocks", "pi", 'I', "", "", ""},
    {"_ZNK8CVehicle20GetVehicleAppearanceEv", "CVehicle::GetVehicleAppearance", "p", 'P', "", "", ""},
    {"_ZNK8CVehicle8IsDriverEPK4CPed", "CVehicle::IsDriver", "pi", 'I', "", "", ""},
    {"_ZmlRK7CMatrixRK7CVector", "operator*", "mV", 'V', "mulmatvec", "", ""},
    {"_Znam", "operator new[]", "l", 'P', "alloc", "", ""},
    {"_Znwm", "operator new", "l", 'P', "alloc", "", ""},
    {"free", "free", "p", 'I', "", "", ""},
    {"malloc", "malloc", "l", 'P', "alloc", "", ""},
    {"rand", "rand", "", 'I', "", "", ""},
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
void* g_callbackFn[3][2] = {};
const char* kCallbackNames[3] = {
    "CRenderer::ScanSectorList",
    "CRenderer::ScanBigBuildingList",
    "CRenderer::ScanSectorList_RequestModels"};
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
struct PtrRange { uintptr_t lo, hi; std::string tag; };
std::vector<PtrRange> g_ptrRanges;
void rebuildPtrRanges() {
    g_ptrRanges.clear();
    for (int i = 0; i < kFabCount; ++i)
        g_ptrRanges.push_back({(uintptr_t)g_fab[i], (uintptr_t)g_fab[i] + kFabSize, "F" + num(i)});
    g_ptrRanges.push_back({(uintptr_t)g_vtbl, (uintptr_t)g_vtbl + sizeof(g_vtbl), "VT"});
    for (int i = 0; i < kNumGlobals; ++i)
        for (int s = 0; s < 2; ++s)
            if (g_globals[i].storage[s])
                g_ptrRanges.push_back({(uintptr_t)g_globals[i].storage[s],
                                       (uintptr_t)g_globals[i].storage[s] + g_globals[i].size,
                                       std::string("G:") + g_globals[i].name});
    std::sort(g_ptrRanges.begin(), g_ptrRanges.end(),
              [](const PtrRange& a, const PtrRange& b){ return a.lo < b.lo; });
}
std::string ptrTag(const void* ptr) {
    uintptr_t a = reinterpret_cast<uintptr_t>(ptr);
    if (!a) return "null";
    if (a < 0x10000) return "int" + num((long long)a);
    // batch54: callback ScanWorld terdaftar juga
    // sebagai global keep; tanpa cek ini tag-nya G:...
    // (pola batch2/3), want CB: mustahil terpenuhi.
    for (int i = 0; i < 3; ++i)
        for (int s = 0; s < 2; ++s)
            if (ptr == g_callbackFn[i][s] && ptr)
                return std::string("CB:") + kCallbackNames[i];
    int lo = 0, hi = (int)g_ptrRanges.size() - 1, best = -1;
    while (lo <= hi) { int mid = (lo + hi) / 2;
        if (g_ptrRanges[mid].lo <= a) { best = mid; lo = mid + 1; } else hi = mid - 1; }
    for (int i = best; i >= 0 && i > best - 4; --i)
        if (a >= g_ptrRanges[i].lo && a < g_ptrRanges[i].hi)
            return g_ptrRanges[i].tag + "+" + num((long long)(a - g_ptrRanges[i].lo));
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
extern "C" void b4cm_handler(int id, Capture* capPtr) {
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
        case 'B': { // batch67: bool* pointee 1 byte.
            // 'q' lama membaca int32 di bool*: batch66
            // cam #0 logdiff@9 AimWeaponUpDown arg
            // orig 1070141184 (byte atas stack bool
            // tak terinisialisasi) vs rev 0.
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += v ? num(*(const uint8_t*)(uintptr_t)v) : "null";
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
        case 'u': { // batch62: nilai void* RwRenderStateSet:
            // int32/enum/warna fog (<=32-bit) dibandingkan
            // sebagai nilai, pointer asli (tekstur fab)
            // sebagai ptrTag.
            uint64_t v = capX(cap, xidx++, stackIdx);
            argsX[ai] = v;
            line += v <= 0xFFFFFFFFull
                        ? num((long long)v)
                        : ptrTag((const void*)(uintptr_t)v);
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
    }
    setRetFloat(cap, 0, preset.f);
    for (int k = 0; k < 3; ++k) setRetFloat(cap, k, preset.vec[k] ? preset.vec[k] : preset.f);
    if (sink.ret == 'F') {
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
    } else if (sink.ret != 'P' && sink.ret != 'S') {
        // batch47: rantai else-if kedua ini dulu menimpa
        // retX preset 'P'/'S' di atas dengan preset.i
        // (0): log menulis ret=F15/F23 tetapi badan
        // menerima null (batch46 batch5 entity
        // RpSkinGeometryGetSkin tak terpanggil,
        // render2d DisplayTargettingDebug(null);
        // batch4 crash dua sisi dari ptr sink null).
        // batch2/3 satu rantai, tidak kena.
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

} // namespace b4cm
namespace b4cm {

// Trampolin per sink: tangkap register + stack + x8
// (sret), panggil handler, kembalikan x0/d0-d2.
#define B4_REC(N)                                                      \
    extern "C" void b4cm_rec_##N();                                    \
    asm(".text\n"                                                      \
        ".globl b4cm_rec_" #N "\n"                                     \
        "b4cm_rec_" #N ":\n"                                           \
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
        "bl b4cm_handler\n"                                            \
        "ldr x0, [sp, #192]\n"                                         \
        "ldp d0, d1, [sp, #200]\n"                                     \
        "ldr d2, [sp, #216]\n"                                         \
        "ldr x30, [sp, #224]\n"                                        \
        "add sp, sp, #288\n"                                           \
        "ret\n")
B4_REC(0);
B4_REC(1);
B4_REC(2);
B4_REC(3);
B4_REC(4);
B4_REC(5);
B4_REC(6);
B4_REC(7);
B4_REC(8);
B4_REC(9);
B4_REC(10);
B4_REC(11);
B4_REC(12);
B4_REC(13);
B4_REC(14);
B4_REC(15);
B4_REC(16);
B4_REC(17);
B4_REC(18);
B4_REC(19);
B4_REC(20);
B4_REC(21);
B4_REC(22);
B4_REC(23);
B4_REC(24);
B4_REC(25);
B4_REC(26);
B4_REC(27);
B4_REC(28);
B4_REC(29);
B4_REC(30);
B4_REC(31);
B4_REC(32);
B4_REC(33);
B4_REC(34);
B4_REC(35);
B4_REC(36);
B4_REC(37);
B4_REC(38);
B4_REC(39);
B4_REC(40);
B4_REC(41);
B4_REC(42);
B4_REC(43);
B4_REC(44);
B4_REC(45);
B4_REC(46);
B4_REC(47);
B4_REC(48);
B4_REC(49);
B4_REC(50);
B4_REC(51);
B4_REC(52);
B4_REC(53);
B4_REC(54);
B4_REC(55);
B4_REC(56);
B4_REC(57);
B4_REC(58);
B4_REC(59);
B4_REC(60);
B4_REC(61);
B4_REC(62);
B4_REC(63);
B4_REC(64);
B4_REC(65);
B4_REC(66);
B4_REC(67);
B4_REC(68);
B4_REC(69);
B4_REC(70);
B4_REC(71);
B4_REC(72);
B4_REC(73);
B4_REC(74);
B4_REC(75);
B4_REC(76);
B4_REC(77);
B4_REC(78);
B4_REC(79);
B4_REC(80);
B4_REC(81);
B4_REC(82);
B4_REC(83);
B4_REC(84);
B4_REC(85);
B4_REC(86);
B4_REC(87);
B4_REC(88);
B4_REC(89);
B4_REC(90);
B4_REC(91);
B4_REC(92);
B4_REC(93);
B4_REC(94);
B4_REC(95);
B4_REC(96);
B4_REC(97);
B4_REC(98);
B4_REC(99);
B4_REC(100);
B4_REC(101);
B4_REC(102);
B4_REC(103);
B4_REC(104);
B4_REC(105);
B4_REC(106);
B4_REC(107);
B4_REC(108);
B4_REC(109);
B4_REC(110);
B4_REC(111);
B4_REC(112);
B4_REC(113);
B4_REC(114);
B4_REC(115);
B4_REC(116);
B4_REC(117);
B4_REC(118);
B4_REC(119);
B4_REC(120);
B4_REC(121);
B4_REC(122);
B4_REC(123);
B4_REC(124);
B4_REC(125);
B4_REC(126);
B4_REC(127);
B4_REC(128);
B4_REC(129);
B4_REC(130);
B4_REC(131);
B4_REC(132);
B4_REC(133);
B4_REC(134);
B4_REC(135);
B4_REC(136);
B4_REC(137);
B4_REC(138);
B4_REC(139);
B4_REC(140);
B4_REC(141);
B4_REC(142);
B4_REC(143);
B4_REC(144);
B4_REC(145);
B4_REC(146);
B4_REC(147);
B4_REC(148);
B4_REC(149);
B4_REC(150);
B4_REC(151);
B4_REC(152);
B4_REC(153);
B4_REC(154);
B4_REC(155);
B4_REC(156);
B4_REC(157);
B4_REC(158);
B4_REC(159);
B4_REC(160);
B4_REC(161);
B4_REC(162);
B4_REC(163);
B4_REC(164);
B4_REC(165);
B4_REC(166);
B4_REC(167);
B4_REC(168);
B4_REC(169);
B4_REC(170);
B4_REC(171);
B4_REC(172);
B4_REC(173);
B4_REC(174);
B4_REC(175);
B4_REC(176);
B4_REC(177);
B4_REC(178);
B4_REC(179);
B4_REC(180);
B4_REC(181);
B4_REC(182);
B4_REC(183);
B4_REC(184);
B4_REC(185);
B4_REC(186);
B4_REC(187);
B4_REC(188);
B4_REC(189);
B4_REC(190);
B4_REC(191);
B4_REC(192);
B4_REC(193);
B4_REC(194);
B4_REC(195);
B4_REC(196);
B4_REC(197);
B4_REC(198);
B4_REC(199);
B4_REC(200);
B4_REC(201);
B4_REC(202);
B4_REC(203);
B4_REC(204);
B4_REC(205);
B4_REC(206);
B4_REC(207);
B4_REC(208);
B4_REC(209);
B4_REC(210);
B4_REC(211);
B4_REC(212);
B4_REC(213);
B4_REC(214);
B4_REC(215);
B4_REC(216);
B4_REC(217);
B4_REC(218);
B4_REC(219);
B4_REC(220);
B4_REC(221);
B4_REC(222);
B4_REC(223);
B4_REC(224);
B4_REC(225);
B4_REC(226);
B4_REC(227);
B4_REC(228);
B4_REC(229);
B4_REC(230);
B4_REC(231);
B4_REC(232);
B4_REC(233);
B4_REC(234);
B4_REC(235);
B4_REC(236);
B4_REC(237);
B4_REC(238);
B4_REC(239);
B4_REC(240);
B4_REC(241);
B4_REC(242);
B4_REC(243);
B4_REC(244);
B4_REC(245);
B4_REC(246);
B4_REC(247);
B4_REC(248);
B4_REC(249);
B4_REC(250);
B4_REC(251);
B4_REC(252);
B4_REC(253);
B4_REC(254);
B4_REC(255);
B4_REC(256);
B4_REC(257);
B4_REC(258);
B4_REC(259);
B4_REC(260);
B4_REC(261);
B4_REC(262);
B4_REC(263);
B4_REC(264);
B4_REC(265);
B4_REC(266);
B4_REC(267);
B4_REC(268);
B4_REC(269);
B4_REC(270);
B4_REC(271);
B4_REC(272);
B4_REC(273);
B4_REC(274);
B4_REC(275);
B4_REC(276);
B4_REC(277);
B4_REC(278);
B4_REC(279);
B4_REC(280);
B4_REC(281);
B4_REC(282);
B4_REC(283);
B4_REC(284);
B4_REC(285);
B4_REC(286);
B4_REC(287);
B4_REC(288);
B4_REC(289);
B4_REC(290);
B4_REC(291);
B4_REC(292);
B4_REC(293);
B4_REC(294);
B4_REC(295);
B4_REC(296);
B4_REC(297);
B4_REC(298);
B4_REC(299);
B4_REC(300);
B4_REC(301);
B4_REC(302);
B4_REC(303);
B4_REC(304);
B4_REC(305);
B4_REC(306);
B4_REC(307);
B4_REC(308);
B4_REC(309);
B4_REC(310);
B4_REC(311);
B4_REC(312);
B4_REC(313);
B4_REC(314);
B4_REC(315);
B4_REC(316);
B4_REC(317);
B4_REC(318);
B4_REC(319);
B4_REC(320);
B4_REC(321);
B4_REC(322);
B4_REC(323);
B4_REC(324);
B4_REC(325);
B4_REC(326);
B4_REC(327);
B4_REC(328);
B4_REC(329);
B4_REC(330);
B4_REC(331);
B4_REC(332);
B4_REC(333);
B4_REC(334);
B4_REC(335);
B4_REC(336);
B4_REC(337);
B4_REC(338);
B4_REC(339);
B4_REC(340);
B4_REC(341);
B4_REC(342);
B4_REC(343);
B4_REC(344);
B4_REC(345);
B4_REC(346);
B4_REC(347);
B4_REC(348);
B4_REC(349);
B4_REC(350);
B4_REC(351);
B4_REC(352);
B4_REC(353);
B4_REC(354);
B4_REC(355);
B4_REC(356);
B4_REC(357);
B4_REC(358);
B4_REC(359);
B4_REC(360);
B4_REC(361);
B4_REC(362);
B4_REC(363);
B4_REC(364);
B4_REC(365);
B4_REC(366);
B4_REC(367);
B4_REC(368);
B4_REC(369);
B4_REC(370);
B4_REC(371);
B4_REC(372);
B4_REC(373);
B4_REC(374);
B4_REC(375);
B4_REC(376);
B4_REC(377);
B4_REC(378);
B4_REC(379);
B4_REC(380);
B4_REC(381);
B4_REC(382);
B4_REC(383);
B4_REC(384);
B4_REC(385);
B4_REC(386);
B4_REC(387);
B4_REC(388);
B4_REC(389);
B4_REC(390);
B4_REC(391);
B4_REC(392);
B4_REC(393);
B4_REC(394);
B4_REC(395);
B4_REC(396);
B4_REC(397);
B4_REC(398);
B4_REC(399);
B4_REC(400);
B4_REC(401);
B4_REC(402);
B4_REC(403);
B4_REC(404);
B4_REC(405);
B4_REC(406);
B4_REC(407);
B4_REC(408);
B4_REC(409);
B4_REC(410);
B4_REC(411);
B4_REC(412);
B4_REC(413);
B4_REC(414);
B4_REC(415);
B4_REC(416);
B4_REC(417);
B4_REC(418);
B4_REC(419);
B4_REC(420);
B4_REC(421);
B4_REC(422);
B4_REC(423);
B4_REC(424);
B4_REC(425);
B4_REC(426);
B4_REC(427);
B4_REC(428);
B4_REC(429);
B4_REC(430);
B4_REC(431);
B4_REC(432);
B4_REC(433);
B4_REC(434);
B4_REC(435);
B4_REC(436);
B4_REC(437);
B4_REC(438);
B4_REC(439);
B4_REC(440);
B4_REC(441);
B4_REC(442);
B4_REC(443);
B4_REC(444);
B4_REC(445);
B4_REC(446);
B4_REC(447);
B4_REC(448);
B4_REC(449);
B4_REC(450);
B4_REC(451);
B4_REC(452);
B4_REC(453);
B4_REC(454);
B4_REC(455);
B4_REC(456);
B4_REC(457);
B4_REC(458);
B4_REC(459);
B4_REC(460);
B4_REC(461);
B4_REC(462);
B4_REC(463);
B4_REC(464);
B4_REC(465);
B4_REC(466);
B4_REC(467);
B4_REC(468);
B4_REC(469);
B4_REC(470);
B4_REC(471);
B4_REC(472);
B4_REC(473);
B4_REC(474);
B4_REC(475);
B4_REC(476);
B4_REC(477);
B4_REC(478);
B4_REC(479);
B4_REC(480);
B4_REC(481);
B4_REC(482);
B4_REC(483);
B4_REC(484);
B4_REC(485);
B4_REC(486);
B4_REC(487);
B4_REC(488);
B4_REC(489);
B4_REC(490);
B4_REC(491);
B4_REC(492);
B4_REC(493);
B4_REC(494);
B4_REC(495);
B4_REC(496);
B4_REC(497);
B4_REC(498);
B4_REC(499);
B4_REC(500);
B4_REC(501);
B4_REC(502);
B4_REC(503);
B4_REC(504);
B4_REC(505);
B4_REC(506);
B4_REC(507);
B4_REC(508);
B4_REC(509);
B4_REC(510);
B4_REC(511);
B4_REC(512);
B4_REC(513);
B4_REC(514);
B4_REC(515);
B4_REC(516);
B4_REC(517);
B4_REC(518);
B4_REC(519);
B4_REC(520);
B4_REC(521);
B4_REC(522);
B4_REC(523);
B4_REC(524);
B4_REC(525);
B4_REC(526);
B4_REC(527);
B4_REC(528);
B4_REC(529);
B4_REC(530);
B4_REC(531);
B4_REC(532);
B4_REC(533);
B4_REC(534);
B4_REC(535);
B4_REC(536);
B4_REC(537);
B4_REC(538);
B4_REC(539);
B4_REC(540);
B4_REC(541);
B4_REC(542);
B4_REC(543);
B4_REC(544);
B4_REC(545);
B4_REC(546);
B4_REC(547);
B4_REC(548);
B4_REC(549);
B4_REC(550);
B4_REC(551);
B4_REC(552);
B4_REC(553);
B4_REC(554);
B4_REC(555);
B4_REC(556);
B4_REC(557);
B4_REC(558);
B4_REC(559);
B4_REC(560);
B4_REC(561);
B4_REC(562);
B4_REC(563);
B4_REC(564);
B4_REC(565);
B4_REC(566);
B4_REC(567);
B4_REC(568);
B4_REC(569);
B4_REC(570);
B4_REC(571);
B4_REC(572);
B4_REC(573);
B4_REC(574);
B4_REC(575);
B4_REC(576);
B4_REC(577);
B4_REC(578);
B4_REC(579);
B4_REC(580);
B4_REC(581);
B4_REC(582);
B4_REC(583);
B4_REC(584);
B4_REC(585);
B4_REC(586);
B4_REC(587);
B4_REC(588);
B4_REC(589);
B4_REC(590);
B4_REC(591);
B4_REC(592);
B4_REC(593);
B4_REC(594);
B4_REC(595);
B4_REC(596);
B4_REC(597);
B4_REC(598);
B4_REC(599);
B4_REC(600);
B4_REC(601);
B4_REC(602);
B4_REC(603);
B4_REC(604);
B4_REC(605);
B4_REC(606);
B4_REC(607);
void* g_recFn[kNumSinks] = {
    (void*)&b4cm_rec_0,
    (void*)&b4cm_rec_1,
    (void*)&b4cm_rec_2,
    (void*)&b4cm_rec_3,
    (void*)&b4cm_rec_4,
    (void*)&b4cm_rec_5,
    (void*)&b4cm_rec_6,
    (void*)&b4cm_rec_7,
    (void*)&b4cm_rec_8,
    (void*)&b4cm_rec_9,
    (void*)&b4cm_rec_10,
    (void*)&b4cm_rec_11,
    (void*)&b4cm_rec_12,
    (void*)&b4cm_rec_13,
    (void*)&b4cm_rec_14,
    (void*)&b4cm_rec_15,
    (void*)&b4cm_rec_16,
    (void*)&b4cm_rec_17,
    (void*)&b4cm_rec_18,
    (void*)&b4cm_rec_19,
    (void*)&b4cm_rec_20,
    (void*)&b4cm_rec_21,
    (void*)&b4cm_rec_22,
    (void*)&b4cm_rec_23,
    (void*)&b4cm_rec_24,
    (void*)&b4cm_rec_25,
    (void*)&b4cm_rec_26,
    (void*)&b4cm_rec_27,
    (void*)&b4cm_rec_28,
    (void*)&b4cm_rec_29,
    (void*)&b4cm_rec_30,
    (void*)&b4cm_rec_31,
    (void*)&b4cm_rec_32,
    (void*)&b4cm_rec_33,
    (void*)&b4cm_rec_34,
    (void*)&b4cm_rec_35,
    (void*)&b4cm_rec_36,
    (void*)&b4cm_rec_37,
    (void*)&b4cm_rec_38,
    (void*)&b4cm_rec_39,
    (void*)&b4cm_rec_40,
    (void*)&b4cm_rec_41,
    (void*)&b4cm_rec_42,
    (void*)&b4cm_rec_43,
    (void*)&b4cm_rec_44,
    (void*)&b4cm_rec_45,
    (void*)&b4cm_rec_46,
    (void*)&b4cm_rec_47,
    (void*)&b4cm_rec_48,
    (void*)&b4cm_rec_49,
    (void*)&b4cm_rec_50,
    (void*)&b4cm_rec_51,
    (void*)&b4cm_rec_52,
    (void*)&b4cm_rec_53,
    (void*)&b4cm_rec_54,
    (void*)&b4cm_rec_55,
    (void*)&b4cm_rec_56,
    (void*)&b4cm_rec_57,
    (void*)&b4cm_rec_58,
    (void*)&b4cm_rec_59,
    (void*)&b4cm_rec_60,
    (void*)&b4cm_rec_61,
    (void*)&b4cm_rec_62,
    (void*)&b4cm_rec_63,
    (void*)&b4cm_rec_64,
    (void*)&b4cm_rec_65,
    (void*)&b4cm_rec_66,
    (void*)&b4cm_rec_67,
    (void*)&b4cm_rec_68,
    (void*)&b4cm_rec_69,
    (void*)&b4cm_rec_70,
    (void*)&b4cm_rec_71,
    (void*)&b4cm_rec_72,
    (void*)&b4cm_rec_73,
    (void*)&b4cm_rec_74,
    (void*)&b4cm_rec_75,
    (void*)&b4cm_rec_76,
    (void*)&b4cm_rec_77,
    (void*)&b4cm_rec_78,
    (void*)&b4cm_rec_79,
    (void*)&b4cm_rec_80,
    (void*)&b4cm_rec_81,
    (void*)&b4cm_rec_82,
    (void*)&b4cm_rec_83,
    (void*)&b4cm_rec_84,
    (void*)&b4cm_rec_85,
    (void*)&b4cm_rec_86,
    (void*)&b4cm_rec_87,
    (void*)&b4cm_rec_88,
    (void*)&b4cm_rec_89,
    (void*)&b4cm_rec_90,
    (void*)&b4cm_rec_91,
    (void*)&b4cm_rec_92,
    (void*)&b4cm_rec_93,
    (void*)&b4cm_rec_94,
    (void*)&b4cm_rec_95,
    (void*)&b4cm_rec_96,
    (void*)&b4cm_rec_97,
    (void*)&b4cm_rec_98,
    (void*)&b4cm_rec_99,
    (void*)&b4cm_rec_100,
    (void*)&b4cm_rec_101,
    (void*)&b4cm_rec_102,
    (void*)&b4cm_rec_103,
    (void*)&b4cm_rec_104,
    (void*)&b4cm_rec_105,
    (void*)&b4cm_rec_106,
    (void*)&b4cm_rec_107,
    (void*)&b4cm_rec_108,
    (void*)&b4cm_rec_109,
    (void*)&b4cm_rec_110,
    (void*)&b4cm_rec_111,
    (void*)&b4cm_rec_112,
    (void*)&b4cm_rec_113,
    (void*)&b4cm_rec_114,
    (void*)&b4cm_rec_115,
    (void*)&b4cm_rec_116,
    (void*)&b4cm_rec_117,
    (void*)&b4cm_rec_118,
    (void*)&b4cm_rec_119,
    (void*)&b4cm_rec_120,
    (void*)&b4cm_rec_121,
    (void*)&b4cm_rec_122,
    (void*)&b4cm_rec_123,
    (void*)&b4cm_rec_124,
    (void*)&b4cm_rec_125,
    (void*)&b4cm_rec_126,
    (void*)&b4cm_rec_127,
    (void*)&b4cm_rec_128,
    (void*)&b4cm_rec_129,
    (void*)&b4cm_rec_130,
    (void*)&b4cm_rec_131,
    (void*)&b4cm_rec_132,
    (void*)&b4cm_rec_133,
    (void*)&b4cm_rec_134,
    (void*)&b4cm_rec_135,
    (void*)&b4cm_rec_136,
    (void*)&b4cm_rec_137,
    (void*)&b4cm_rec_138,
    (void*)&b4cm_rec_139,
    (void*)&b4cm_rec_140,
    (void*)&b4cm_rec_141,
    (void*)&b4cm_rec_142,
    (void*)&b4cm_rec_143,
    (void*)&b4cm_rec_144,
    (void*)&b4cm_rec_145,
    (void*)&b4cm_rec_146,
    (void*)&b4cm_rec_147,
    (void*)&b4cm_rec_148,
    (void*)&b4cm_rec_149,
    (void*)&b4cm_rec_150,
    (void*)&b4cm_rec_151,
    (void*)&b4cm_rec_152,
    (void*)&b4cm_rec_153,
    (void*)&b4cm_rec_154,
    (void*)&b4cm_rec_155,
    (void*)&b4cm_rec_156,
    (void*)&b4cm_rec_157,
    (void*)&b4cm_rec_158,
    (void*)&b4cm_rec_159,
    (void*)&b4cm_rec_160,
    (void*)&b4cm_rec_161,
    (void*)&b4cm_rec_162,
    (void*)&b4cm_rec_163,
    (void*)&b4cm_rec_164,
    (void*)&b4cm_rec_165,
    (void*)&b4cm_rec_166,
    (void*)&b4cm_rec_167,
    (void*)&b4cm_rec_168,
    (void*)&b4cm_rec_169,
    (void*)&b4cm_rec_170,
    (void*)&b4cm_rec_171,
    (void*)&b4cm_rec_172,
    (void*)&b4cm_rec_173,
    (void*)&b4cm_rec_174,
    (void*)&b4cm_rec_175,
    (void*)&b4cm_rec_176,
    (void*)&b4cm_rec_177,
    (void*)&b4cm_rec_178,
    (void*)&b4cm_rec_179,
    (void*)&b4cm_rec_180,
    (void*)&b4cm_rec_181,
    (void*)&b4cm_rec_182,
    (void*)&b4cm_rec_183,
    (void*)&b4cm_rec_184,
    (void*)&b4cm_rec_185,
    (void*)&b4cm_rec_186,
    (void*)&b4cm_rec_187,
    (void*)&b4cm_rec_188,
    (void*)&b4cm_rec_189,
    (void*)&b4cm_rec_190,
    (void*)&b4cm_rec_191,
    (void*)&b4cm_rec_192,
    (void*)&b4cm_rec_193,
    (void*)&b4cm_rec_194,
    (void*)&b4cm_rec_195,
    (void*)&b4cm_rec_196,
    (void*)&b4cm_rec_197,
    (void*)&b4cm_rec_198,
    (void*)&b4cm_rec_199,
    (void*)&b4cm_rec_200,
    (void*)&b4cm_rec_201,
    (void*)&b4cm_rec_202,
    (void*)&b4cm_rec_203,
    (void*)&b4cm_rec_204,
    (void*)&b4cm_rec_205,
    (void*)&b4cm_rec_206,
    (void*)&b4cm_rec_207,
    (void*)&b4cm_rec_208,
    (void*)&b4cm_rec_209,
    (void*)&b4cm_rec_210,
    (void*)&b4cm_rec_211,
    (void*)&b4cm_rec_212,
    (void*)&b4cm_rec_213,
    (void*)&b4cm_rec_214,
    (void*)&b4cm_rec_215,
    (void*)&b4cm_rec_216,
    (void*)&b4cm_rec_217,
    (void*)&b4cm_rec_218,
    (void*)&b4cm_rec_219,
    (void*)&b4cm_rec_220,
    (void*)&b4cm_rec_221,
    (void*)&b4cm_rec_222,
    (void*)&b4cm_rec_223,
    (void*)&b4cm_rec_224,
    (void*)&b4cm_rec_225,
    (void*)&b4cm_rec_226,
    (void*)&b4cm_rec_227,
    (void*)&b4cm_rec_228,
    (void*)&b4cm_rec_229,
    (void*)&b4cm_rec_230,
    (void*)&b4cm_rec_231,
    (void*)&b4cm_rec_232,
    (void*)&b4cm_rec_233,
    (void*)&b4cm_rec_234,
    (void*)&b4cm_rec_235,
    (void*)&b4cm_rec_236,
    (void*)&b4cm_rec_237,
    (void*)&b4cm_rec_238,
    (void*)&b4cm_rec_239,
    (void*)&b4cm_rec_240,
    (void*)&b4cm_rec_241,
    (void*)&b4cm_rec_242,
    (void*)&b4cm_rec_243,
    (void*)&b4cm_rec_244,
    (void*)&b4cm_rec_245,
    (void*)&b4cm_rec_246,
    (void*)&b4cm_rec_247,
    (void*)&b4cm_rec_248,
    (void*)&b4cm_rec_249,
    (void*)&b4cm_rec_250,
    (void*)&b4cm_rec_251,
    (void*)&b4cm_rec_252,
    (void*)&b4cm_rec_253,
    (void*)&b4cm_rec_254,
    (void*)&b4cm_rec_255,
    (void*)&b4cm_rec_256,
    (void*)&b4cm_rec_257,
    (void*)&b4cm_rec_258,
    (void*)&b4cm_rec_259,
    (void*)&b4cm_rec_260,
    (void*)&b4cm_rec_261,
    (void*)&b4cm_rec_262,
    (void*)&b4cm_rec_263,
    (void*)&b4cm_rec_264,
    (void*)&b4cm_rec_265,
    (void*)&b4cm_rec_266,
    (void*)&b4cm_rec_267,
    (void*)&b4cm_rec_268,
    (void*)&b4cm_rec_269,
    (void*)&b4cm_rec_270,
    (void*)&b4cm_rec_271,
    (void*)&b4cm_rec_272,
    (void*)&b4cm_rec_273,
    (void*)&b4cm_rec_274,
    (void*)&b4cm_rec_275,
    (void*)&b4cm_rec_276,
    (void*)&b4cm_rec_277,
    (void*)&b4cm_rec_278,
    (void*)&b4cm_rec_279,
    (void*)&b4cm_rec_280,
    (void*)&b4cm_rec_281,
    (void*)&b4cm_rec_282,
    (void*)&b4cm_rec_283,
    (void*)&b4cm_rec_284,
    (void*)&b4cm_rec_285,
    (void*)&b4cm_rec_286,
    (void*)&b4cm_rec_287,
    (void*)&b4cm_rec_288,
    (void*)&b4cm_rec_289,
    (void*)&b4cm_rec_290,
    (void*)&b4cm_rec_291,
    (void*)&b4cm_rec_292,
    (void*)&b4cm_rec_293,
    (void*)&b4cm_rec_294,
    (void*)&b4cm_rec_295,
    (void*)&b4cm_rec_296,
    (void*)&b4cm_rec_297,
    (void*)&b4cm_rec_298,
    (void*)&b4cm_rec_299,
    (void*)&b4cm_rec_300,
    (void*)&b4cm_rec_301,
    (void*)&b4cm_rec_302,
    (void*)&b4cm_rec_303,
    (void*)&b4cm_rec_304,
    (void*)&b4cm_rec_305,
    (void*)&b4cm_rec_306,
    (void*)&b4cm_rec_307,
    (void*)&b4cm_rec_308,
    (void*)&b4cm_rec_309,
    (void*)&b4cm_rec_310,
    (void*)&b4cm_rec_311,
    (void*)&b4cm_rec_312,
    (void*)&b4cm_rec_313,
    (void*)&b4cm_rec_314,
    (void*)&b4cm_rec_315,
    (void*)&b4cm_rec_316,
    (void*)&b4cm_rec_317,
    (void*)&b4cm_rec_318,
    (void*)&b4cm_rec_319,
    (void*)&b4cm_rec_320,
    (void*)&b4cm_rec_321,
    (void*)&b4cm_rec_322,
    (void*)&b4cm_rec_323,
    (void*)&b4cm_rec_324,
    (void*)&b4cm_rec_325,
    (void*)&b4cm_rec_326,
    (void*)&b4cm_rec_327,
    (void*)&b4cm_rec_328,
    (void*)&b4cm_rec_329,
    (void*)&b4cm_rec_330,
    (void*)&b4cm_rec_331,
    (void*)&b4cm_rec_332,
    (void*)&b4cm_rec_333,
    (void*)&b4cm_rec_334,
    (void*)&b4cm_rec_335,
    (void*)&b4cm_rec_336,
    (void*)&b4cm_rec_337,
    (void*)&b4cm_rec_338,
    (void*)&b4cm_rec_339,
    (void*)&b4cm_rec_340,
    (void*)&b4cm_rec_341,
    (void*)&b4cm_rec_342,
    (void*)&b4cm_rec_343,
    (void*)&b4cm_rec_344,
    (void*)&b4cm_rec_345,
    (void*)&b4cm_rec_346,
    (void*)&b4cm_rec_347,
    (void*)&b4cm_rec_348,
    (void*)&b4cm_rec_349,
    (void*)&b4cm_rec_350,
    (void*)&b4cm_rec_351,
    (void*)&b4cm_rec_352,
    (void*)&b4cm_rec_353,
    (void*)&b4cm_rec_354,
    (void*)&b4cm_rec_355,
    (void*)&b4cm_rec_356,
    (void*)&b4cm_rec_357,
    (void*)&b4cm_rec_358,
    (void*)&b4cm_rec_359,
    (void*)&b4cm_rec_360,
    (void*)&b4cm_rec_361,
    (void*)&b4cm_rec_362,
    (void*)&b4cm_rec_363,
    (void*)&b4cm_rec_364,
    (void*)&b4cm_rec_365,
    (void*)&b4cm_rec_366,
    (void*)&b4cm_rec_367,
    (void*)&b4cm_rec_368,
    (void*)&b4cm_rec_369,
    (void*)&b4cm_rec_370,
    (void*)&b4cm_rec_371,
    (void*)&b4cm_rec_372,
    (void*)&b4cm_rec_373,
    (void*)&b4cm_rec_374,
    (void*)&b4cm_rec_375,
    (void*)&b4cm_rec_376,
    (void*)&b4cm_rec_377,
    (void*)&b4cm_rec_378,
    (void*)&b4cm_rec_379,
    (void*)&b4cm_rec_380,
    (void*)&b4cm_rec_381,
    (void*)&b4cm_rec_382,
    (void*)&b4cm_rec_383,
    (void*)&b4cm_rec_384,
    (void*)&b4cm_rec_385,
    (void*)&b4cm_rec_386,
    (void*)&b4cm_rec_387,
    (void*)&b4cm_rec_388,
    (void*)&b4cm_rec_389,
    (void*)&b4cm_rec_390,
    (void*)&b4cm_rec_391,
    (void*)&b4cm_rec_392,
    (void*)&b4cm_rec_393,
    (void*)&b4cm_rec_394,
    (void*)&b4cm_rec_395,
    (void*)&b4cm_rec_396,
    (void*)&b4cm_rec_397,
    (void*)&b4cm_rec_398,
    (void*)&b4cm_rec_399,
    (void*)&b4cm_rec_400,
    (void*)&b4cm_rec_401,
    (void*)&b4cm_rec_402,
    (void*)&b4cm_rec_403,
    (void*)&b4cm_rec_404,
    (void*)&b4cm_rec_405,
    (void*)&b4cm_rec_406,
    (void*)&b4cm_rec_407,
    (void*)&b4cm_rec_408,
    (void*)&b4cm_rec_409,
    (void*)&b4cm_rec_410,
    (void*)&b4cm_rec_411,
    (void*)&b4cm_rec_412,
    (void*)&b4cm_rec_413,
    (void*)&b4cm_rec_414,
    (void*)&b4cm_rec_415,
    (void*)&b4cm_rec_416,
    (void*)&b4cm_rec_417,
    (void*)&b4cm_rec_418,
    (void*)&b4cm_rec_419,
    (void*)&b4cm_rec_420,
    (void*)&b4cm_rec_421,
    (void*)&b4cm_rec_422,
    (void*)&b4cm_rec_423,
    (void*)&b4cm_rec_424,
    (void*)&b4cm_rec_425,
    (void*)&b4cm_rec_426,
    (void*)&b4cm_rec_427,
    (void*)&b4cm_rec_428,
    (void*)&b4cm_rec_429,
    (void*)&b4cm_rec_430,
    (void*)&b4cm_rec_431,
    (void*)&b4cm_rec_432,
    (void*)&b4cm_rec_433,
    (void*)&b4cm_rec_434,
    (void*)&b4cm_rec_435,
    (void*)&b4cm_rec_436,
    (void*)&b4cm_rec_437,
    (void*)&b4cm_rec_438,
    (void*)&b4cm_rec_439,
    (void*)&b4cm_rec_440,
    (void*)&b4cm_rec_441,
    (void*)&b4cm_rec_442,
    (void*)&b4cm_rec_443,
    (void*)&b4cm_rec_444,
    (void*)&b4cm_rec_445,
    (void*)&b4cm_rec_446,
    (void*)&b4cm_rec_447,
    (void*)&b4cm_rec_448,
    (void*)&b4cm_rec_449,
    (void*)&b4cm_rec_450,
    (void*)&b4cm_rec_451,
    (void*)&b4cm_rec_452,
    (void*)&b4cm_rec_453,
    (void*)&b4cm_rec_454,
    (void*)&b4cm_rec_455,
    (void*)&b4cm_rec_456,
    (void*)&b4cm_rec_457,
    (void*)&b4cm_rec_458,
    (void*)&b4cm_rec_459,
    (void*)&b4cm_rec_460,
    (void*)&b4cm_rec_461,
    (void*)&b4cm_rec_462,
    (void*)&b4cm_rec_463,
    (void*)&b4cm_rec_464,
    (void*)&b4cm_rec_465,
    (void*)&b4cm_rec_466,
    (void*)&b4cm_rec_467,
    (void*)&b4cm_rec_468,
    (void*)&b4cm_rec_469,
    (void*)&b4cm_rec_470,
    (void*)&b4cm_rec_471,
    (void*)&b4cm_rec_472,
    (void*)&b4cm_rec_473,
    (void*)&b4cm_rec_474,
    (void*)&b4cm_rec_475,
    (void*)&b4cm_rec_476,
    (void*)&b4cm_rec_477,
    (void*)&b4cm_rec_478,
    (void*)&b4cm_rec_479,
    (void*)&b4cm_rec_480,
    (void*)&b4cm_rec_481,
    (void*)&b4cm_rec_482,
    (void*)&b4cm_rec_483,
    (void*)&b4cm_rec_484,
    (void*)&b4cm_rec_485,
    (void*)&b4cm_rec_486,
    (void*)&b4cm_rec_487,
    (void*)&b4cm_rec_488,
    (void*)&b4cm_rec_489,
    (void*)&b4cm_rec_490,
    (void*)&b4cm_rec_491,
    (void*)&b4cm_rec_492,
    (void*)&b4cm_rec_493,
    (void*)&b4cm_rec_494,
    (void*)&b4cm_rec_495,
    (void*)&b4cm_rec_496,
    (void*)&b4cm_rec_497,
    (void*)&b4cm_rec_498,
    (void*)&b4cm_rec_499,
    (void*)&b4cm_rec_500,
    (void*)&b4cm_rec_501,
    (void*)&b4cm_rec_502,
    (void*)&b4cm_rec_503,
    (void*)&b4cm_rec_504,
    (void*)&b4cm_rec_505,
    (void*)&b4cm_rec_506,
    (void*)&b4cm_rec_507,
    (void*)&b4cm_rec_508,
    (void*)&b4cm_rec_509,
    (void*)&b4cm_rec_510,
    (void*)&b4cm_rec_511,
    (void*)&b4cm_rec_512,
    (void*)&b4cm_rec_513,
    (void*)&b4cm_rec_514,
    (void*)&b4cm_rec_515,
    (void*)&b4cm_rec_516,
    (void*)&b4cm_rec_517,
    (void*)&b4cm_rec_518,
    (void*)&b4cm_rec_519,
    (void*)&b4cm_rec_520,
    (void*)&b4cm_rec_521,
    (void*)&b4cm_rec_522,
    (void*)&b4cm_rec_523,
    (void*)&b4cm_rec_524,
    (void*)&b4cm_rec_525,
    (void*)&b4cm_rec_526,
    (void*)&b4cm_rec_527,
    (void*)&b4cm_rec_528,
    (void*)&b4cm_rec_529,
    (void*)&b4cm_rec_530,
    (void*)&b4cm_rec_531,
    (void*)&b4cm_rec_532,
    (void*)&b4cm_rec_533,
    (void*)&b4cm_rec_534,
    (void*)&b4cm_rec_535,
    (void*)&b4cm_rec_536,
    (void*)&b4cm_rec_537,
    (void*)&b4cm_rec_538,
    (void*)&b4cm_rec_539,
    (void*)&b4cm_rec_540,
    (void*)&b4cm_rec_541,
    (void*)&b4cm_rec_542,
    (void*)&b4cm_rec_543,
    (void*)&b4cm_rec_544,
    (void*)&b4cm_rec_545,
    (void*)&b4cm_rec_546,
    (void*)&b4cm_rec_547,
    (void*)&b4cm_rec_548,
    (void*)&b4cm_rec_549,
    (void*)&b4cm_rec_550,
    (void*)&b4cm_rec_551,
    (void*)&b4cm_rec_552,
    (void*)&b4cm_rec_553,
    (void*)&b4cm_rec_554,
    (void*)&b4cm_rec_555,
    (void*)&b4cm_rec_556,
    (void*)&b4cm_rec_557,
    (void*)&b4cm_rec_558,
    (void*)&b4cm_rec_559,
    (void*)&b4cm_rec_560,
    (void*)&b4cm_rec_561,
    (void*)&b4cm_rec_562,
    (void*)&b4cm_rec_563,
    (void*)&b4cm_rec_564,
    (void*)&b4cm_rec_565,
    (void*)&b4cm_rec_566,
    (void*)&b4cm_rec_567,
    (void*)&b4cm_rec_568,
    (void*)&b4cm_rec_569,
    (void*)&b4cm_rec_570,
    (void*)&b4cm_rec_571,
    (void*)&b4cm_rec_572,
    (void*)&b4cm_rec_573,
    (void*)&b4cm_rec_574,
    (void*)&b4cm_rec_575,
    (void*)&b4cm_rec_576,
    (void*)&b4cm_rec_577,
    (void*)&b4cm_rec_578,
    (void*)&b4cm_rec_579,
    (void*)&b4cm_rec_580,
    (void*)&b4cm_rec_581,
    (void*)&b4cm_rec_582,
    (void*)&b4cm_rec_583,
    (void*)&b4cm_rec_584,
    (void*)&b4cm_rec_585,
    (void*)&b4cm_rec_586,
    (void*)&b4cm_rec_587,
    (void*)&b4cm_rec_588,
    (void*)&b4cm_rec_589,
    (void*)&b4cm_rec_590,
    (void*)&b4cm_rec_591,
    (void*)&b4cm_rec_592,
    (void*)&b4cm_rec_593,
    (void*)&b4cm_rec_594,
    (void*)&b4cm_rec_595,
    (void*)&b4cm_rec_596,
    (void*)&b4cm_rec_597,
    (void*)&b4cm_rec_598,
    (void*)&b4cm_rec_599,
    (void*)&b4cm_rec_600,
    (void*)&b4cm_rec_601,
    (void*)&b4cm_rec_602,
    (void*)&b4cm_rec_603,
    (void*)&b4cm_rec_604,
    (void*)&b4cm_rec_605,
    (void*)&b4cm_rec_606,
    (void*)&b4cm_rec_607,
};

// ------------------------------------------------------------ virtual
extern bool g_dropVirt128Log; // definisi di virtRectStub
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
    // batch67: slot17 SpecialEntityCalcCollisionSteps
    // (base: return 1, bool& isInWater/isInWater2 di
    // x1/x2 tidak ditulis). Preset generik fab22
    // membuat orig steps = byte rendah alamat fab22
    // dan b1/b2 stack tak terinisialisasi -> loop
    // CheckCollision ratusan ribu log + crash
    // (batch66 worldphys #0 orig log 247096 crash
    // sig11, rev 5). Tulis false ke kedua ref;
    // preset return 1 di commonSeed.
    if (N == 17) {
        if (x1) *reinterpret_cast<bool*>(x1) = false;
        if (x2) *reinterpret_cast<bool*>(x2) = false;
    }
    if (!(N == 16 && g_dropVirt128Log)) out(line);
    return ret;
}
// batch53: slot 10 GetBoundRect mengembalikan CRect
// di s0..s3; virtStub generik tidak menulis register
// float, jadi rect orig/rev sampah register caller
// (RemoveAndAdd orig masuk loop sektor, rev tidak,
// A/B batch52 batch3_physical). Spesialisasi menulis
// rect preset (vec + f) ke s0..s3 kedua sisi.
struct VirtRectRet { float a, b, c, d; };
// batch59: worldphys rev GetBoundRect inline/direct,
// orig dispatch virtual slot10 -> log VIRT@80 hanya
 // di orig (batch58 logdiff@3, log 805 vs 10). Rect
// preset nol = rect rev dari seed model (col box
 // fab6 nol, entity origin), jadi log-nya asimetri
// inline/virtual murni; case worldphys menyalakan
// flag ini, case lain tetap mencatat.
bool g_dropVirt80Log = false;
// batch67: slot16 SpecialEntityPreCollisionStuff
// (base kosong) -- orig dispatch virtual, rev
// devirtualisasi/inline kosong: log VIRT@128 hanya
// orig (batch66 worldphys #0 logdiff@3 orig
// VIRT@128(F1) vs rev ApplyTurnSpeed). Case
// worldphys menyalakan flag ini, pola VIRT@80.
bool g_dropVirt128Log = false;
// batch63: cam/camdw seed intel valid (lihat commonSeed).
bool g_seedIntel = false;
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
    if (!g_dropVirt80Log)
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
struct PatchSet {
    std::vector<GotPatch> patches;
    ~PatchSet() {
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
               const int* sinkIds, int nSinkIds,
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
    // batch44: ranges SESUDAH storage global terisi.
    // Sebelumnya rebuild sebelum loop global: case
    // pertama proses (cam/entity) ranges tanpa global
    // sama sekali -> ptr global asing/state hash mentah;
    // case berikut kebetulan memakai storage basi case
    // sebelumnya (alamat sama) sehingga lolos diam-diam.
    rebuildPtrRanges();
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
    for (int si = 0; si < nSinkIds; ++si) {
        int s = sinkIds[si];
        crashStage(g_sinks[s].label);
        // batch37: 16 sink tanpa slot GOT rev (TERAMATI
        // reloc audit orig 1 / rev 0; daftar sama batch5)
        // masuk subset cam/camdw/camera/loaders sehingga
        // 4/8 case pasti fail setup "slot sink rev=0"
        // sesudah fix RO/filter batch35 (batch5 subset-nya
        // bersih, batch4 tidak). Skip simetris pola
        // batch36: kedua sisi badan asli. Tidak ada
        // want/preset untuk label sink ini di file ini.
        static const char* const kNoRevSlot[] = {
            "_ZN12CAudioEngine28SetEffectsFaderScalingFactorEf",
            "_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_",
            "_ZN14CStreamingInfo16SetCdPosnAndSizeEjj",
            "_ZN14CStreamingInfo4InitEv",
            "_ZN16CTaskSimpleClimb22GetCameraStickModifier"
            "EP4CPedRfS2_S2_S2_",
            "_ZN16cHandlingDataMgr13FindExactWordEPcS0_ii",
            "_ZN16cHandlingDataMgr26ConvertBikeDataToGameUnits"
            "EP17tBikeHandlingData",
            "_ZN17CVehicleModelInfo15AddWheelUpgradeEii",
            "_ZN17CVehicleModelInfo18CLinkedUpgradeList"
            "14AddUpgradeLinkEss",
            "_ZN17CVehicleModelInfo19LoadEnvironmentMapsEv",
            "_ZN17CVehicleModelInfo8AddRemapEPKc",
            "_ZN20CTaskComplexEnterCar22GetCameraStickModifier"
            "EP4CPedfRfS2_S2_S2_",
            "_ZN4CPad16GetExitTargetingEv",
            "_ZN4CPad27CycleCameraModeDownJustDownEv",
            "_ZN4CPed25CanWeRunAndFireWithWeaponEv",
            "_ZN8CZoneDef10FindCenterEv",
        };
        bool noRevSlot = false;
        for (const char* e : kNoRevSlot)
            if (std::strcmp(g_sinks[s].mangled, e) == 0)
                noRevSlot = true;
        if (noRevSlot) continue;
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
               const int* sinkIds, int nSinkIds,
               const char* what) {
    crashInstall();
    g_crashSig = 0;
    crashStage(what);
    bool ok = false;
    if (sigsetjmp(g_crashJmp, 1) == 0) {
        g_crashArmed = 1;
        ok = setupCaseInner(c, claims, nClaims, patches,
                            grestore, sinkIds, nSinkIds, what);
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
// batch58: pola batch3 -- pointer ke storage global lain
// (atau dirinya) per sisi, untuk sentinel list inline.
void gptrToGlobal(const char* dst, size_t off, const char* src,
                  size_t soff) {
    int d = globalId(dst), s = globalId(src);
    if (d < 0 || s < 0) return;
    for (int side = 0; side < 2; ++side)
        if (side == 0 || !g_globals[d].shared)
            at<void*>(g_globals[d].storage[side], off) =
                static_cast<unsigned char*>(g_globals[s].storage[side]) +
                soff;
}
void seedGlobalsDefault() {
    for (auto& g : g_globals) {
        if (g.keep) continue;
        for (int s = 0; s < 2; ++s)
            if (s == 0 || !g.shared)
                std::memset(g.storage[s], 0, g.size);
    }
    gw<float>("_ZN6CTimer12ms_fTimeStepE", 0, 0.5f);
    gw<uint32_t>("_ZN6CTimer22m_snTimeInMillisecondsE", 0, 100000);
    gw<uint16_t>("_ZN6CWorld19ms_nCurrentScanCodeE", 0, 7);
    gw<float>("_ZN9CRenderer16ms_fFarClipPlaneE", 0, 300.0f);
    gw<float>("_ZN9CRenderer15ms_lodDistScaleE", 0, 1.2f);
    gw<float>("_ZN9CRenderer18ms_lowLodDistScaleE", 0, 1.0f);
    gw<float>("TheCamera", 0xF4, 1.0f);
    gw<float>("FadeDistMult", 0, 1.0f);
    int mi = 700;
    for (auto& g : g_globals)
        if (std::strncmp(g.name, "MI_", 3) == 0 && g.size >= 2)
            gw<uint16_t>(g.name, 0, (uint16_t)(mi++));
    // function-local static guards in closure: mark initialised so
    // seeded static storage is used as-is on both sides.
    for (auto& g : g_globals)
        if (std::strncmp(g.name, "_ZGV", 4) == 0 && g.size >= 8)
            gw<uint64_t>(g.name, 0, 1);
}
void resetScript() {
    fillFab();
    std::memset(g_sinkCount, 0, sizeof g_sinkCount);
    std::memset(g_virtCount, 0, sizeof g_virtCount);
    for (int i = 0; i < kNumSinks; ++i) {
        g_presets[i].clear();
        if (g_sinks[i].ret == 'P') { Preset q; q.fab = 22; g_presets[i].push_back(q); }
        if (g_sinks[i].ret == 'F') { Preset q; q.f = 1.0f; g_presets[i].push_back(q); }
        if (g_sinks[i].ret == 'V') { Preset q; q.vec[1] = 1.0f; g_presets[i].push_back(q); }
    }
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
            if (i < logs[0].size() || i < logs[1].size()) {
                // batch67: baris log utuh + statefields
                // terpotong di firstFail 511 byte
                // (batch66 cam/camdw/loaders sisi rev
                // tak terlihat). Jendela konteks di
                // karakter pertama yang beda.
                std::string a = i < logs[0].size() ? logs[0][i] : "-";
                std::string b = i < logs[1].size() ? logs[1][i] : "-";
                size_t j = 0;
                while (j < a.size() && j < b.size() && a[j] == b[j])
                    ++j;
                size_t from = j > 40 ? j - 40 : 0;
                detail += " logdiff@" + num((long long)i) + "/" +
                          num((long long)logs[0].size()) + "," +
                          num((long long)logs[1].size()) +
                          " orig=..." + a.substr(from, 110) +
                          " rev=..." + b.substr(from, 110);
            }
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
void camSeed(int fi, int16_t mode) {
    std::memset(fab(fi), 0, 0x400);
    fab(fi)[0x03] = 1; // collision checks on
    at<int16_t>(fab(fi), 0x0E) = mode;
    at<int32_t>(fab(fi), 0x18) = 1;
    at<float>(fab(fi), 0x30) = 2.0f;
    at<float>(fab(fi), 0x84) = 0.25f;  // Alpha
    at<float>(fab(fi), 0x8C) = 70.0f;  // FOV
    at<float>(fab(fi), 0x94) = 0.5f;   // Beta
    at<float>(fab(fi), 0x9C) = 5.0f;   // Distance
    at<float>(fab(fi), 0xA4) = 1.0f;
    at<float>(fab(fi), 0xA8) = 10.0f;
    at<float>(fab(fi), 0xAC) = 1.0f;
    at<float>(fab(fi), 0xB0) = 1.0f;
    for (int o = 0xB4; o <= 0xD8; o += 4) at<float>(fab(fi), o) = 2.0f;
    at<float>(fab(fi), 0x168 + 4) = 1.0f; // Front
    at<float>(fab(fi), 0x174 + 8) = 10.0f; // Source
    at<float>(fab(fi), 0x18C + 8) = 1.0f; // Up
    at<float>(fab(fi), 0x138 + 8) = 10.0f;
    at<float>(fab(fi), 0x144 + 8) = 1.0f;
    setPtr(fi, 0x1F8, 15); // CamTargetEntity
    at<float>(fab(fi), 0x200) = 5.0f;
    setPtr(fi, 0x210, 16);
    setPtr(fi, 0x218, 15);
}
void commonSeed() {
    entitySeed(1, 1, 400, 0x81, 0, 0, 0, 9);
    entitySeed(2, 4, 401, 0x81, 10, 0, 0, 10);
    entitySeed(15, 3, 402, 0x81, 0, 0, 0);
    entitySeed(16, 2, 400, 0x81, 20, 0, 0);
    entitySeed(17, 4, 401, 0x81, 30, 0, 0);
    physSeed(1, 1, 0x1, 1000.0f);
    std::memset(fab(4), 0, 0x400);
    setMat(4, 0x20, 0, 0, 0);
    setPtr(1, 0x20, 4); setPtr(15, 0x20, 4); setPtr(16, 0x20, 4);
    modelSeed(5, 0x100, 255, 100.0f, 6);
    for (int m = 0; m < 20000; ++m)
        gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", (size_t)m * 8, 5);
    // Scene {world +0, camera +8}; camera null lama
    // crash di pemakai Scene.camera (pola batch3).
    gptr("Scene", 0, 4);
    gptr("Scene", 8, 4);
    at<float>(fab(4), 0xAC) = 300.0f;
    setPtr(4, 8, 4);
    camSeed(0, 4);
    // TheCamera global: placeable head + cam array area seeded via
    // global writes (offsets from batch3 commonSeed).
    gw<float>("TheCamera", 0x10, 10.0f);
    gptr("TheCamera", 0x18, 9);
    setMat(9, 0, 0, 0, 10);
    gw<float>("TheCamera", 0x980, 0.0f);
    gw<float>("TheCamera", 0x984, 1.0f);
    for (int i = 0; i < 4; ++i) {
        gw<float>("TheCamera", 0xB80 + i * 16, 0.0f);
        gw<float>("TheCamera", 0xB84 + i * 16, 1.0f);
        gw<float>("TheCamera", 0xB88 + i * 16, 0.0f);
        gw<float>("TheCamera", 0xB8C + i * 16, 1000.0f);
    }
    // CPlayerInfo fab19: pPed + PlayerPedData.m_Wanted fab20
    std::memset(fab(19), 0, 0x400);
    setPtr(19, 0, 15);
    setPtr(19, 0x08, 20);
    std::memset(fab(20), 0, 0x200);
    // batch59: Players array inline CPlayerInfo[2]
    // stride 0x1D8 (PlayerInfo.h: pPed +0x00,
    // PlayerPedData inline +0x08, m_Wanted di
    // PlayerPedData+0x00). Seed lama Players+0=fab19
    // (CPlayerInfo fabrikasi sebagai pPed) membuat orig
    // membaca field ped dari buffer playerinfo -> crash
    // sesudah IsTargetingActive (batch58 player #0 orig
    // crash, rev jalan). fab19 tetap `this` skrip
    // player; Players[0]/[1].pPed = fab15 ped asli,
    // m_Wanted inline = fab20.
    gptr("_ZN6CWorld7PlayersE", 0, 15);
    gptr("_ZN6CWorld7PlayersE", 0x08, 20);
    gptr("_ZN6CWorld7PlayersE", 0x1D8, 15);
    gptr("_ZN6CWorld7PlayersE", 0x1E0, 20);
    setPtr(15, 0x540, 19, 8); // CPed playerPedData ptr
    gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 8, 10.0f);
    std::memset(fab(18), 0, 0x100);
    setPtr(18, 0, -1); setPtr(18, 8, 18); setPtr(18, 0x10, 18);
    // batch58: alpha list objek inline 168B, bukan pointer
    // fab18: PreRender/RenderList jalan link=list+0x20,
    // sentinel=list+0x28 (disasm CRenderer::PreRender
    // 0x4F4E5C). Seed lama link null -> crash/asing
    // render. Sentinel kosong per sisi:
    gptrToGlobal("_ZN18CVisibilityPlugins17m_alphaEntityListE",
                 0x20,
                 "_ZN18CVisibilityPlugins17m_alphaEntityListE",
                 0x28);
    gptrToGlobal(
        "_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE",
        0x20,
        "_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE",
        0x28);
    // batch59: gpCamColVars -> gCamColVars[28] inline
    // (Cam.cpp 0x885994/0xBBBA20, SCamColVars m_f[6]
    // stride 0x18). Tanpa tautan pointer ter-seed nol
    // kedua sisi -> CameraColDetAndReact deref
    // gpCamColVars->m_f[0] crash kedua sisi sebelum
    // sink apa pun (batch58 camera #0, menutupi 13
    // klaim camera). Nilai masuk akal sama kedua sisi;
    // gCurCamColVars=5 nilai init asli (Cam.cpp),
    // gCurDistForCam=1, radius scalar=1.
    gptrToGlobal("gpCamColVars", 0, "gCamColVars", 0);
    for (int e = 0; e < 28; ++e) {
        const float vals[6] = {0.5f, 1.0f, 0.3f,
                               0.5f, 0.15f, 0.5f};
        for (int k = 0; k < 6; ++k)
            gw<float>("gCamColVars",
                      (size_t)e * 0x18 + (size_t)k * 4, vals[k]);
    }
    gw<uint8_t>("gCurCamColVars", 0, 5);
    gw<float>("gCurDistForCam", 0, 1.0f);
    gw<float>("gRadiusScalarForLengthToVehicle", 0, 1.0f);
    poolSeed("_ZN6CPools11ms_pPedPoolE", 11, 12, 13, 0);
    poolSeed("_ZN6CPools15ms_pVehiclePoolE", 11, 12, 13, 0);
    poolSeed("_ZN6CPools14ms_pObjectPoolE", 11, 12, 13, 0);
    // pad fab14, generic fab22 with vtable + matrix head
    std::memset(fab(14), 0, 0x400); seedVptr(fab(14));
    std::memset(fab(22), 0, 0x2000); seedVptr(fab(22));
    setMat(22, 0x20, 0, 0, 0);
    setPtr(22, 0x18, 9);
    // batch59: source/target CameraColDetAndReact +
    // ImproveNearClip di fab22+0x100/+0x140 lama nol
    // semua -> delta nol, Magnitude=0, minDist inf.
    at<float>(fab(22), 0x108) = 10.0f; // source (0,0,10)
    nodeSeed(7, 1); nodeSeed(8, 2);
    sectorList(60, 60, 0, 7); sectorList(60, 60, 4, 8);
    sectorList(60, 60, 2, 7); sectorList(60, 60, 3, 8);
    for (int i = 0; i < 64; ++i) {
        g_virtSpec[i] = "p";
        Preset q; q.fab = 22; g_virtPreset[i] = {q};
    }
    // batch67: slot17 base return 1 (lihat virtStub).
    { Preset q; q.i = 1; g_virtPreset[17] = {q}; }
    // batch56: Get2dEffectStore preset area nol fab22+0x1000
    // (m_count@0=0, m_items@8): tanpa preset effect =
    // &items[count vptr] asing -> Add2dEffect(F5,asing)
    // crash kedua sisi (batch55 loaders).
    pFab("CModelInfo::Get2dEffectStore", {{22, 0x1000}});
    pFab("_Z13FindPlayerPedi", {{15, 0}});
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
    pFab("_Z17FindPlayerVehicleib", {{16, 0}});
    pFab("_ZN4CPad6GetPadEi", {{14, 0}});
    pInt("rand", {12345, 23456, 34567, 45678});
    pInt("_Z9OS_TimeMSv", {1000, 1010, 1020, 1030, 1040, 1050});
    pFloat("_ZN6CStats12GetStatValueEi", {100.0f});
    pInt("_ZN10CGameLogic20IsCoopGameGoingOnEv", {0});
    g_lines = {"1 400 modela modela 100 0", "2 401 modelb modelb 100 0",
               "end", "1 1.0 2.0 3.0", "end", "0"};
    g_scanCoords = {{60, 60}};
    // batch63: intel valid untuk cam/camdw. Batch62
    // cam #0 logdiff@2 orig GetTaskClimb(null,ret=F22)
    // vs rev GetCameraTargetPos; camdw #0 orig
    // GetTaskSwim(null) vs rev Normalise. Intel null
    // membuat sink preset fab22 (climb/swim non-null
    // palsu) dan rev inline tak tercatat. Seed
    // CPedIntelligence fab21 nol (m_pPed=fab15,
    // taskManager+0x08 slot nol -> GetTask* asli
    // return null kedua sisi), ped fab15+0x538=fab21,
    // lalu sink 580/581 dilepas di cam/camdw saja.
    if (g_seedIntel) {
        std::memset(fab(21), 0, 0x440);
        setPtr(21, 0, 15);
        setPtr(15, 0x538, 21);
    }
}
} // namespace b4cm
using namespace b4cm;

struct Vec3 { float x, y, z; };
DT_TEST(batch4_coremath, batch4_coremath_cam,
        "_ZN4CCam7ProcessEv",
        "_ZN4CCam20Process_FollowCar_SAERK7CVectorfffb",
        "_ZN4CCam26Process_FollowPedWithMouseERK7CVectorfff",
        "_ZN4CCam20Process_FollowPed_SAERK7CVectorfffb",
        "_ZN4CCam21Process_M16_1stPersonERK7CVectorfff",
        "_ZN4CCam14Process_RocketERK7CVectorfffb",
        "_ZN4CCam17Process_AimWeaponERK7CVectorfff",
        "_ZN4CCam16Process_WheelCamERK7CVectorfff",
        "_ZN4CCam17Process_1stPersonERK7CVectorfff",
        "_ZN4CCam19ProcessPedsDeadBabyEv",
        "_ZN4CCam14Process_EditorERK7CVectorfff",
        "_ZN4CCam25Process_1rstPersonPedOnPCERK7CVectorfff",
        "_ZN4CCam19ProcessArrestCamOneEv",
        "_ZN4CCam13Process_FlyByERK7CVectorfff") {
    static Claim claims[] = {
        {"_ZN4CCam7ProcessEv", 0x49EEBC},
        {"_ZN4CCam20Process_FollowCar_SAERK7CVectorfffb", 0x49FD38},
        {"_ZN4CCam26Process_FollowPedWithMouseERK7CVectorfff", 0x4A1894},
        {"_ZN4CCam20Process_FollowPed_SAERK7CVectorfffb", 0x4A22B8},
        {"_ZN4CCam21Process_M16_1stPersonERK7CVectorfff", 0x4A3EA8},
        {"_ZN4CCam14Process_RocketERK7CVectorfffb", 0x4A5484},
        {"_ZN4CCam17Process_AimWeaponERK7CVectorfff", 0x4A5B04},
        {"_ZN4CCam16Process_WheelCamERK7CVectorfff", 0x4A73E0},
        {"_ZN4CCam17Process_1stPersonERK7CVectorfff", 0x4A8118},
        {"_ZN4CCam19ProcessPedsDeadBabyEv", 0x4A86E0},
        {"_ZN4CCam14Process_EditorERK7CVectorfff", 0x4AA410},
        {"_ZN4CCam25Process_1rstPersonPedOnPCERK7CVectorfff", 0x4AA960},
        {"_ZN4CCam19ProcessArrestCamOneEv", 0x4AB160},
        {"_ZN4CCam13Process_FlyByERK7CVectorfff", 0x54E18C},
    };
    // batch55: sink 14 FindPlayerPed + 589 CPed::IsPlayer
    // TIDAK dipatch (badan asli kedua sisi). TERAMATI
    // batch54 cam logdiff@3 orig FindPlayerPed(F15) vs
    // rev GetTaskClimb(null): rev meng-CSE/inline
    // FindPlayerPed(-1) berulang di CCam::Process,
    // orig PLT tiap panggilan; camdw logdiff@1 orig
    // IsPlayer(F15,ret=0 preset) vs rev tanpa log
    // (inline, m_nPedType fab15=0 -> true) lalu cabang
    // + titik crash beda. Badan asli membaca Players
    // fab19->pPed fab15 / pedType yang sama kedua sisi.
    // batch56: sink 338 CPad::GetPad tidak dipatch: batch55
    // logdiff@5 orig GetPad(0,F14) vs rev GetTaskClimb(null)
    // -- rev meng-inline GetPad (array Pads), orig PLT.
    // Badan asli mengembalikan &Pads[0] yang sama kedua sisi.
    // batch63: sink 580/581 GetTaskSwim/Climb dilepas
    // + seed intel valid (g_seedIntel, commonSeed).
    // batch64: sink 583 GetTaskJetPack ikut dilepas
    // (batch63 camdw logdiff@1 orig JetPack(F21,ret=F22)
    // vs rev Normalise; intel valid -> badan asli null
    // kedua sisi, bukan preset fab22 non-null palsu).
    // vecPedPosEst/Trend kini ter-seed nol (tabel global).
    // batch65: sink 40 FindPlayerVehicle + 585
    // GetUsingParachute dilepas: batch64 cam #0
    // logdiff@9/39,22 orig FindPlayerVehicle(-1,0,
    // ret=F16 preset) vs rev GetUsingParachute(F21,
    // ret=F22 preset); rev inline FindPlayerVehicle
    // (m_pVehicle nol -> null, cabang beda dari preset
    // fab16) dan orig tak tercatat parachute di titik
    // itu. Badan asli: vehicle null + intel fab21 nol
    // -> parachute null, sama kedua sisi (pola
    // GetTask* batch63/64).
    // batch66: sink 465 Normalise + 578 GetTaskDuck
    // dilepas: batch65 cam #0 logdiff@7/34,19 orig
    // Normalise(0,0,0) vs rev GetTaskDuck(F21,1,
    // ret=F22 preset non-null palsu). Badan asli:
    // Normalise nol -> x=1 kedua sisi; intel fab21
    // nol -> duck null kedua sisi (pola GetTask*).
    // batch67: sink 336 GetForceCameraBehindPlayer
    // dilepas, sink 295 CHID::Implements ditambah:
    // batch66 camdw #0 logdiff@1/19,7 orig
    // GetForce(ret=F22 preset truthy) vs rev
    // ProcessLineOfSight (rev inline badan asli
    // -> false, cabang beda). Badan asli kedua
    // sisi: DisablePlayerControls fab14 nol ->
    // HID GetInputType/Implements/IsPressed sink
    // 297/295/301 tercatat simetris. Cam se-TU
    // Cam.cpp yang sama, dilepas sekalian.
    static const int sinkIds[] = {3,4,5,7,19,44,64,70,77,86,88,92,93,94,99,106,123,132,153,169,170,171,195,215,216,223,231,238,239,241,245,271,280,281,282,289,295,297,301,303,306,308,309,310,311,313,315,316,319,320,321,323,324,326,327,328,329,333,335,340,343,346,347,348,349,355,383,406,407,409,410,411,413,439,441,442,444,445,453,456,468,469,470,492,505,508,531,573,575,579,582,584,586,587,592,593,594,597,598,600,602,607};
    g_seedIntel = true; // batch63
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 14, patches, grestore,
                   sinkIds, 102, "cam")) return;
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"cam utama #0 CCam::Process", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #1 CCam::Process_FollowCar_SA", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowCar_SA", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowCar_SA"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #2 CCam::Process_FollowPedWithMouse", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowPedWithMouse", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowPedWithMouse"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #3 CCam::Process_FollowPed_SA", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowPed_SA", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowPed_SA"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #4 CCam::Process_M16_1stPerson", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_M16_1stPerson", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_M16_1stPerson"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #5 CCam::Process_Rocket", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Rocket", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Rocket"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #6 CCam::Process_AimWeapon", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_AimWeapon", f[6], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_AimWeapon"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #7 CCam::Process_WheelCam", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, const Vec3&, float, float, float)>("CCam::Process_WheelCam", f[7], (void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_WheelCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #8 CCam::Process_1stPerson", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_1stPerson", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_1stPerson"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #9 CCam::ProcessPedsDeadBaby", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::ProcessPedsDeadBaby", f[9], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::ProcessPedsDeadBaby"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #10 CCam::Process_Editor", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Editor", f[10], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Editor"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #11 CCam::Process_1rstPersonPedOnPC", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_1rstPersonPedOnPC", f[11], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_1rstPersonPedOnPC"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #12 CCam::ProcessArrestCamOne", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CCam::ProcessArrestCamOne", f[12], (void*)(fab(0))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::ProcessArrestCamOne"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam utama #13 CCam::Process_FlyBy", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FlyBy", f[13], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FlyBy"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 14, scripts0, "cam");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"cam varian #0 CCam::Process", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #1 CCam::Process_FollowCar_SA", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowCar_SA", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f, false); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowCar_SA"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #2 CCam::Process_FollowPedWithMouse", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowPedWithMouse", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowPedWithMouse"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #3 CCam::Process_FollowPed_SA", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowPed_SA", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f, false); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowPed_SA"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #4 CCam::Process_M16_1stPerson", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_M16_1stPerson", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_M16_1stPerson"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #5 CCam::Process_Rocket", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Rocket", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f, false); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Rocket"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #6 CCam::Process_AimWeapon", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_AimWeapon", f[6], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_AimWeapon"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #7 CCam::Process_WheelCam", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, const Vec3&, float, float, float)>("CCam::Process_WheelCam", f[7], (void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_WheelCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #8 CCam::Process_1stPerson", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_1stPerson", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_1stPerson"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #9 CCam::ProcessPedsDeadBaby", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::ProcessPedsDeadBaby", f[9], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::ProcessPedsDeadBaby"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #10 CCam::Process_Editor", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Editor", f[10], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Editor"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #11 CCam::Process_1rstPersonPedOnPC", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_1rstPersonPedOnPC", f[11], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_1rstPersonPedOnPC"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #12 CCam::ProcessArrestCamOne", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CCam::ProcessArrestCamOne", f[12], (void*)(fab(0))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::ProcessArrestCamOne"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam varian #13 CCam::Process_FlyBy", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FlyBy", f[13], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, -0.25f, 1.5f, 10.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FlyBy"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 14, scripts1, "cam");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"cam mutasi+reentransi #0 CCam::Process", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #1 CCam::Process_FollowCar_SA", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowCar_SA", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowCar_SA"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #2 CCam::Process_FollowPedWithMouse", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowPedWithMouse", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowPedWithMouse"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #3 CCam::Process_FollowPed_SA", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FollowPed_SA", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FollowPed_SA"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #4 CCam::Process_M16_1stPerson", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_M16_1stPerson", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_M16_1stPerson"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #5 CCam::Process_Rocket", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Rocket", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float, bool)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Rocket"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #6 CCam::Process_AimWeapon", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_AimWeapon", f[6], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_AimWeapon"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #7 CCam::Process_WheelCam", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, const Vec3&, float, float, float)>("CCam::Process_WheelCam", f[7], (void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_WheelCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #8 CCam::Process_1stPerson", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_1stPerson", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_1stPerson"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #9 CCam::ProcessPedsDeadBaby", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::ProcessPedsDeadBaby", f[9], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::ProcessPedsDeadBaby"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #10 CCam::Process_Editor", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Editor", f[10], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Editor"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #11 CCam::Process_1rstPersonPedOnPC", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_1rstPersonPedOnPC", f[11], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_1rstPersonPedOnPC"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #12 CCam::ProcessArrestCamOne", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CCam::ProcessArrestCamOne", f[12], (void*)(fab(0))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::ProcessArrestCamOne"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"cam mutasi+reentransi #13 CCam::Process_FlyBy", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_FlyBy", f[13], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, float, float, float)>(fn)((void*)(fab(0)), tgt, 0.25f, 0.5f, 5.0f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_FlyBy"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 14, scripts2, "cam");
}

DT_TEST(batch4_coremath, batch4_coremath_camdw,
        "_ZN4CCam21Process_Cam_TwoPlayerEv",
        "_ZN4CCam38Process_Cam_TwoPlayer_InCarAndShootingEv",
        "_ZN4CCam35Process_Cam_TwoPlayer_Separate_CarsEv",
        "_ZN4CCam23Process_DW_HeliChaseCamEb",
        "_ZN4CCam20Process_DW_CamManCamEb",
        "_ZN4CCam19Process_DW_BirdyCamEb",
        "_ZN4CCam26Process_DW_PlaneSpotterCamEb",
        "_ZN4CCam20Process_DW_PlaneCam1Eb",
        "_ZN4CCam20Process_DW_PlaneCam2Eb",
        "_ZN4CCam20Process_DW_PlaneCam3Eb",
        "_ZN4CCam10LookBehindEv",
        "_ZN4CCam9LookRightEb",
        "_ZN4CCam18RotCamIfInFrontCarERK7CVectorf") {
    static Claim claims[] = {
        {"_ZN4CCam21Process_Cam_TwoPlayerEv", 0x4A8B18},
        {"_ZN4CCam38Process_Cam_TwoPlayer_InCarAndShootingEv", 0x4A9330},
        {"_ZN4CCam35Process_Cam_TwoPlayer_Separate_CarsEv", 0x4A9DE0},
        {"_ZN4CCam23Process_DW_HeliChaseCamEb", 0x4AC06C},
        {"_ZN4CCam20Process_DW_CamManCamEb", 0x4ACC74},
        {"_ZN4CCam19Process_DW_BirdyCamEb", 0x4AD3CC},
        {"_ZN4CCam26Process_DW_PlaneSpotterCamEb", 0x4ADD24},
        {"_ZN4CCam20Process_DW_PlaneCam1Eb", 0x4AE2D0},
        {"_ZN4CCam20Process_DW_PlaneCam2Eb", 0x4AE7CC},
        {"_ZN4CCam20Process_DW_PlaneCam3Eb", 0x4AECB4},
        {"_ZN4CCam10LookBehindEv", 0x4AF3EC},
        {"_ZN4CCam9LookRightEb", 0x4AFBF0},
        {"_ZN4CCam18RotCamIfInFrontCarERK7CVectorf", 0x4B42F8},
    };
    // batch55: sink 14 FindPlayerPed + 589 IsPlayer
    // tidak dipatch, alasan sama seperti case cam.
    // batch56: sink 338 CPad::GetPad tidak dipatch, alasan
    // sama case cam (batch55 logdiff@1 orig GetPad vs rev -).
    // batch63: sink 580/581 dilepas + intel valid,
    // pola cam. batch64: 583 GetTaskJetPack dilepas
    // (logdiff@1 batch63, alasan sama case cam).
    // batch65: sink 40+585 dilepas, pola cam (batch64
    // camdw #0 logdiff@1/29,13 orig FindPlayerVehicle
    // ret=F16 preset vs rev Normalise; rev inline
    // vehicle null).
    // batch66: sink 465 Normalise + 578 GetTaskDuck
    // dilepas, pola cam (batch65 camdw #0
    // logdiff@1/26,13 orig Normalise(0,0,0) vs rev
    // Normalise(-0.77,-0.66,0): panggilan Normalise
    // pertama rev inline/tak tercatat, yang tercatat
    // panggilan berikutnya; duck preset fab22 palsu).
    // batch67: sink 336 GetForceCameraBehindPlayer
    // dilepas + 295 Implements ditambah, pola cam
    // (batch66 camdw #0 logdiff@1 orig GetForce
    // preset truthy vs rev ProcessLineOfSight).
    static const int sinkIds[] = {5,7,77,92,93,94,99,106,123,169,171,195,239,241,245,271,280,281,282,295,297,303,306,308,311,313,315,316,319,321,323,324,326,327,328,343,346,347,349,383,406,407,409,411,413,439,441,442,456,469,470,492,508,573,579,582,586,587,592,593,594,598,600,602,607};
    g_seedIntel = true; // batch63
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 13, patches, grestore,
                   sinkIds, 65, "camdw")) return;
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"camdw utama #0 CCam::Process_Cam_TwoPlayer", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #1 CCam::Process_Cam_TwoPlayer_InCarAndShooting", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer_InCarAndShooting", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer_InCarAndShooting"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #2 CCam::Process_Cam_TwoPlayer_Separate_Cars", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer_Separate_Cars", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer_Separate_Cars"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #3 CCam::Process_DW_HeliChaseCam", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_HeliChaseCam", f[3], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_HeliChaseCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #4 CCam::Process_DW_CamManCam", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_CamManCam", f[4], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_CamManCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #5 CCam::Process_DW_BirdyCam", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_BirdyCam", f[5], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_BirdyCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #6 CCam::Process_DW_PlaneSpotterCam", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneSpotterCam", f[6], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneSpotterCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #7 CCam::Process_DW_PlaneCam1", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam1", f[7], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam1"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #8 CCam::Process_DW_PlaneCam2", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam2", f[8], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam2"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #9 CCam::Process_DW_PlaneCam3", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam3", f[9], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam3"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #10 CCam::LookBehind", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CCam::LookBehind", f[10], (void*)(fab(0))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::LookBehind"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #11 CCam::LookRight", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::LookRight", f[11], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::LookRight"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw utama #12 CCam::RotCamIfInFrontCar", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, const Vec3&, float)>("CCam::RotCamIfInFrontCar", f[12], (void*)(fab(0)), tgt, 0.25f) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::RotCamIfInFrontCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 13, scripts0, "camdw");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"camdw varian #0 CCam::Process_Cam_TwoPlayer", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #1 CCam::Process_Cam_TwoPlayer_InCarAndShooting", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer_InCarAndShooting", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer_InCarAndShooting"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #2 CCam::Process_Cam_TwoPlayer_Separate_Cars", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer_Separate_Cars", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer_Separate_Cars"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #3 CCam::Process_DW_HeliChaseCam", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_HeliChaseCam", f[3], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_HeliChaseCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #4 CCam::Process_DW_CamManCam", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_CamManCam", f[4], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_CamManCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #5 CCam::Process_DW_BirdyCam", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_BirdyCam", f[5], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_BirdyCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #6 CCam::Process_DW_PlaneSpotterCam", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneSpotterCam", f[6], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneSpotterCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #7 CCam::Process_DW_PlaneCam1", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam1", f[7], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam1"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #8 CCam::Process_DW_PlaneCam2", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam2", f[8], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam2"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #9 CCam::Process_DW_PlaneCam3", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam3", f[9], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam3"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #10 CCam::LookBehind", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CCam::LookBehind", f[10], (void*)(fab(0))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::LookBehind"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #11 CCam::LookRight", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::LookRight", f[11], (void*)(fab(0)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::LookRight"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw varian #12 CCam::RotCamIfInFrontCar", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, const Vec3&, float)>("CCam::RotCamIfInFrontCar", f[12], (void*)(fab(0)), tgt, -0.25f) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::RotCamIfInFrontCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 13, scripts1, "camdw");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"camdw mutasi+reentransi #0 CCam::Process_Cam_TwoPlayer", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #1 CCam::Process_Cam_TwoPlayer_InCarAndShooting", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer_InCarAndShooting", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer_InCarAndShooting"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #2 CCam::Process_Cam_TwoPlayer_Separate_Cars", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCam::Process_Cam_TwoPlayer_Separate_Cars", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_Cam_TwoPlayer_Separate_Cars"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #3 CCam::Process_DW_HeliChaseCam", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_HeliChaseCam", f[3], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_HeliChaseCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #4 CCam::Process_DW_CamManCam", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_CamManCam", f[4], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_CamManCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #5 CCam::Process_DW_BirdyCam", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_BirdyCam", f[5], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_BirdyCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #6 CCam::Process_DW_PlaneSpotterCam", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneSpotterCam", f[6], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneSpotterCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #7 CCam::Process_DW_PlaneCam1", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam1", f[7], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam1"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #8 CCam::Process_DW_PlaneCam2", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam2", f[8], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam2"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #9 CCam::Process_DW_PlaneCam3", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::Process_DW_PlaneCam3", f[9], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::Process_DW_PlaneCam3"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #10 CCam::LookBehind", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CCam::LookBehind", f[10], (void*)(fab(0))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::LookBehind"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #11 CCam::LookRight", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CCam::LookRight", f[11], (void*)(fab(0)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::LookRight"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camdw mutasi+reentransi #12 CCam::RotCamIfInFrontCar", [] { commonSeed(); g_hookLabel = "_ZN7CVector9NormaliseEv"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, const Vec3&, float)>("CCam::RotCamIfInFrontCar", f[12], (void*)(fab(0)), tgt, 0.25f) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCam::RotCamIfInFrontCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 13, scripts2, "camdw");
}

DT_TEST(batch4_coremath, batch4_coremath_camera,
        "_ZN7CCamera20CameraColDetAndReactEP7CVectorS1_",
        "_ZN7CCamera15ImproveNearClipEP8CVehicleP4CPedP7CVectorS5_",
        "_ZN7CCamera16AvoidTheGeometryERK7CVectorS2_RS0_f",
        "_ZN7CCamera10CamControlEv",
        "_ZN7CCamera28ProcessObbeCinemaCameraPlaneEv",
        "_ZN7CCamera27ProcessObbeCinemaCameraHeliEv",
        "_ZN7CCamera27ProcessObbeCinemaCameraBoatEv",
        "_ZN7CCamera28ProcessObbeCinemaCameraTrainEv",
        "_ZN7CCamera26ProcessObbeCinemaCameraCarEv",
        "_ZN7CCamera15StartTransitionEs",
        "_ZN7CCamera7ProcessEv",
        "_ZN7CCamera23CopyCameraMatrixToRWCamEb",
        "_ZN7CCamera20TryToStartNewCamModeEi") {
    static Claim claims[] = {
        {"_ZN7CCamera20CameraColDetAndReactEP7CVectorS1_", 0x4B09B4},
        {"_ZN7CCamera15ImproveNearClipEP8CVehicleP4CPedP7CVectorS5_", 0x4B0E78},
        {"_ZN7CCamera16AvoidTheGeometryERK7CVectorS2_RS0_f", 0x4B391C},
        {"_ZN7CCamera10CamControlEv", 0x4B4C48},
        {"_ZN7CCamera28ProcessObbeCinemaCameraPlaneEv", 0x4B8274},
        {"_ZN7CCamera27ProcessObbeCinemaCameraHeliEv", 0x4B84C0},
        {"_ZN7CCamera27ProcessObbeCinemaCameraBoatEv", 0x4B8720},
        {"_ZN7CCamera28ProcessObbeCinemaCameraTrainEv", 0x4B891C},
        {"_ZN7CCamera26ProcessObbeCinemaCameraCarEv", 0x4B8B0C},
        {"_ZN7CCamera15StartTransitionEs", 0x4B8D0C},
        {"_ZN7CCamera7ProcessEv", 0x4BAB78},
        {"_ZN7CCamera23CopyCameraMatrixToRWCamEb", 0x4BCA24},
        {"_ZN7CCamera20TryToStartNewCamModeEi", 0x4BD64C},
    };
    // batch62: sink 338 CPad::GetPad tidak dipatch
    // (pola batch56 cam): batch61 camera #3 logdiff@7
    // orig GetPad(0,F14) vs rev IsCoop -- rev
    // meng-inline GetPad (array Pads), orig PLT.
    // Badan asli &Pads[0], global Pads ter-seed nol
    // kedua sisi.
    // batch63: sink 332/334 CycleWeaponLeft/Right
    // dilepas: batch62 camera #3 logdiff@6 orig
    // CycleWeaponLeftJustDown(G:Pads+0,ret=0) vs rev
    // IsCoop; rev CamControl source tak memanggilnya
    // (inline/absen). Badan asli Pads nol + widget
    // null -> false, sama ret preset 0; cabang beda
    // bila widget hidup tetap teramati state/log.
    // batch64: sink 40 FindPlayerVehicle + 106
    // IsCoopGameGoingOn dilepas: batch63 camera #3
    // logdiff@6 orig FindPlayerVehicle(-1,0,ret=F16)
    // vs rev IsCoop(ret=0); satu sisi inline/absen
    // untuk masing-masing. Badan asli: Players pPed
    // fab15 m_pVehicle nol -> null (bukan preset fab16),
    // coop global nol -> false, sama kedua sisi.
    // batch65: sink 14 FindPlayerPed + 444
    // RegisterReference dilepas: batch64 camera #3
    // logdiff@6/8,7 orig RegisterReference(F15,
    // F0+880) vs rev FindPlayerPed(-1,ret=F15); satu
    // sisi inline/absen untuk masing-masing. Badan
    // asli: Players pPed fab15; RegisterReference
    // pReferences/pEmptyList nol -> tanpa tulis, sama
    // kedua sisi (pola cam FindPlayerPed batch55).
    static const int sinkIds[] = {3,4,5,7,19,26,27,28,30,39,44,63,64,66,70,75,77,80,86,88,89,92,93,94,97,98,99,101,123,127,132,153,169,170,171,178,182,183,195,215,216,223,228,231,238,239,241,245,271,280,281,282,289,295,296,297,299,301,303,306,307,308,309,310,311,313,315,316,318,319,320,321,323,324,326,327,328,329,333,335,336,337,339,340,342,343,346,347,348,349,350,355,357,383,406,407,408,409,410,411,413,439,440,441,442,445,449,451,453,456,458,459,465,468,469,470,489,490,492,505,508,510,531,573,575,576,578,579,580,581,582,583,584,585,586,587,588,589,592,593,594,597,598,599,600,602,607};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 13, patches, grestore,
                   sinkIds, 147, "camera")) return;
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"camera utama #0 CCamera::CameraColDetAndReact", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CameraColDetAndReact", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*)>(fn)((void*)(fab(0)), (void*)(fab(22) + 0x100), (void*)(fab(22) + 0x140)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CameraColDetAndReact"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #1 CCamera::ImproveNearClip", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ImproveNearClip", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*, void*, void*)>(fn)((void*)(fab(0)), (void*)fab(16), (void*)fab(15), (void*)(fab(22) + 0x100), (void*)(fab(22) + 0x140)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ImproveNearClip"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #2 CCamera::AvoidTheGeometry", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::AvoidTheGeometry", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, const Vec3&, Vec3&, float)>(fn)((void*)(fab(0)), tgt, tgt, outVec, 0.25f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::AvoidTheGeometry"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        // batch66: seed diskriminatif SmoothZoom.
        // Batch65: smoothed seed 2.0, target 0, step
        // 0.5 -> orig 1.94, rev 1.975 (0.05*step).
        // Orig delta 0.06 cocok tiga keluarga rumus:
        // 0.12*step, proporsional 3% (2*0.97), atau
        // 0.05*1.2. Smoothed=4 memisah: konstan-step
        // orig 3.94, proporsional 3.88, rev 3.975.
        // Konstanta source TIDAK diubah dari satu
        // titik data; rerun yang menentukan keluarga.
        {"camera utama #3 CCamera::CamControl",
         [] { commonSeed(); at<float>(fab(0), 0xD8) = 4.0f; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CamControl", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CamControl"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #4 CCamera::ProcessObbeCinemaCameraPlane", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraPlane", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraPlane"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #5 CCamera::ProcessObbeCinemaCameraHeli", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraHeli", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraHeli"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #6 CCamera::ProcessObbeCinemaCameraBoat", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraBoat", f[6], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraBoat"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #7 CCamera::ProcessObbeCinemaCameraTrain", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraTrain", f[7], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraTrain"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #8 CCamera::ProcessObbeCinemaCameraCar", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraCar", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #9 CCamera::StartTransition", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::StartTransition", f[9], [&](void* fn){ reinterpret_cast<void (*)(void*, short)>(fn)((void*)(fab(0)), 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::StartTransition"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #10 CCamera::Process", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::Process", f[10], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #11 CCamera::CopyCameraMatrixToRWCam", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CopyCameraMatrixToRWCam", f[11], [&](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CopyCameraMatrixToRWCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera utama #12 CCamera::TryToStartNewCamMode", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::TryToStartNewCamMode", f[12], [&](void* fn){ reinterpret_cast<void (*)(void*, int)>(fn)((void*)(fab(0)), 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::TryToStartNewCamMode"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 13, scripts0, "camera");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"camera varian #0 CCamera::CameraColDetAndReact", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CameraColDetAndReact", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*)>(fn)((void*)(fab(0)), (void*)(fab(22) + 0x100), (void*)(fab(22) + 0x140)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CameraColDetAndReact"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #1 CCamera::ImproveNearClip", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ImproveNearClip", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*, void*, void*)>(fn)((void*)(fab(0)), (void*)fab(16), (void*)fab(15), (void*)(fab(22) + 0x100), (void*)(fab(22) + 0x140)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ImproveNearClip"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #2 CCamera::AvoidTheGeometry", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::AvoidTheGeometry", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, const Vec3&, Vec3&, float)>(fn)((void*)(fab(0)), tgt, tgt, outVec, -0.25f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::AvoidTheGeometry"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #3 CCamera::CamControl", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CamControl", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CamControl"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #4 CCamera::ProcessObbeCinemaCameraPlane", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraPlane", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraPlane"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #5 CCamera::ProcessObbeCinemaCameraHeli", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraHeli", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraHeli"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #6 CCamera::ProcessObbeCinemaCameraBoat", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraBoat", f[6], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraBoat"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #7 CCamera::ProcessObbeCinemaCameraTrain", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraTrain", f[7], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraTrain"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #8 CCamera::ProcessObbeCinemaCameraCar", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraCar", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #9 CCamera::StartTransition", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::StartTransition", f[9], [&](void* fn){ reinterpret_cast<void (*)(void*, short)>(fn)((void*)(fab(0)), 3); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::StartTransition"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #10 CCamera::Process", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::Process", f[10], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #11 CCamera::CopyCameraMatrixToRWCam", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CopyCameraMatrixToRWCam", f[11], [&](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), false); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CopyCameraMatrixToRWCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera varian #12 CCamera::TryToStartNewCamMode", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::TryToStartNewCamMode", f[12], [&](void* fn){ reinterpret_cast<void (*)(void*, int)>(fn)((void*)(fab(0)), 3); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::TryToStartNewCamMode"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 13, scripts1, "camera");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"camera mutasi+reentransi #0 CCamera::CameraColDetAndReact", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CameraColDetAndReact", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*)>(fn)((void*)(fab(0)), (void*)(fab(22) + 0x100), (void*)(fab(22) + 0x140)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CameraColDetAndReact"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #1 CCamera::ImproveNearClip", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ImproveNearClip", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*, void*, void*, void*, void*)>(fn)((void*)(fab(0)), (void*)fab(16), (void*)fab(15), (void*)(fab(22) + 0x100), (void*)(fab(22) + 0x140)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ImproveNearClip"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #2 CCamera::AvoidTheGeometry", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::AvoidTheGeometry", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, const Vec3&, const Vec3&, Vec3&, float)>(fn)((void*)(fab(0)), tgt, tgt, outVec, 0.25f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::AvoidTheGeometry"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #3 CCamera::CamControl", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CamControl", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CamControl"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #4 CCamera::ProcessObbeCinemaCameraPlane", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraPlane", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraPlane"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #5 CCamera::ProcessObbeCinemaCameraHeli", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraHeli", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraHeli"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #6 CCamera::ProcessObbeCinemaCameraBoat", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraBoat", f[6], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraBoat"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #7 CCamera::ProcessObbeCinemaCameraTrain", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraTrain", f[7], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraTrain"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #8 CCamera::ProcessObbeCinemaCameraCar", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::ProcessObbeCinemaCameraCar", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::ProcessObbeCinemaCameraCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #9 CCamera::StartTransition", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::StartTransition", f[9], [&](void* fn){ reinterpret_cast<void (*)(void*, short)>(fn)((void*)(fab(0)), 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::StartTransition"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #10 CCamera::Process", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::Process", f[10], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(0))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #11 CCamera::CopyCameraMatrixToRWCam", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::CopyCameraMatrixToRWCam", f[11], [&](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::CopyCameraMatrixToRWCam"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"camera mutasi+reentransi #12 CCamera::TryToStartNewCamMode", [] { commonSeed(); g_hookLabel = "_Z24RwCameraSetNearClipPlaneP8RwCameraf"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 10) callClaimVoid("reentransi", g_curFns[10], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(0)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CCamera::TryToStartNewCamMode", f[12], [&](void* fn){ reinterpret_cast<void (*)(void*, int)>(fn)((void*)(fab(0)), 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CCamera::TryToStartNewCamMode"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 13, scripts2, "camera");
}

DT_TEST(batch4_coremath, batch4_coremath_worldphys,
        "_ZN9CPhysical16ProcessCollisionEv",
        "_ZN9CPhysical14CheckCollisionEv",
        "_ZN9CPhysical26ProcessCollisionSectorListEii",
        "_ZN9CPhysical36ProcessCollisionSectorList_SimpleCarEP13CRepeatSector",
        "_ZN9CPhysical12ProcessShiftEv",
        "_ZN9CPhysical13TestCollisionEb",
        "_ZN6CWorld7ProcessEv") {
    static Claim claims[] = {
        {"_ZN9CPhysical16ProcessCollisionEv", 0x4E2668},
        {"_ZN9CPhysical14CheckCollisionEv", 0x4E2E30},
        {"_ZN9CPhysical26ProcessCollisionSectorListEii", 0x4E2FD0},
        {"_ZN9CPhysical36ProcessCollisionSectorList_SimpleCarEP13CRepeatSector", 0x4E44C0},
        {"_ZN9CPhysical12ProcessShiftEv", 0x4E4A34},
        {"_ZN9CPhysical13TestCollisionEb", 0x4E532C},
        {"_ZN6CWorld7ProcessEv", 0x50BE40},
    };
    // batch56: sink 7 CrossProduct tidak dipatch: batch55
    // logdiff@3 orig CrossProduct(...) vs rev ApplyTurnSpeed
    // -- rev meng-inline CrossProduct di ProcessCollision.
    // Badan asli menghitung cross yang sama kedua sisi.
    // batch57: sink 4 Multiply3x3#mv juga dicabut, pola
    // sama: batch56 worldphys logdiff@3 orig
    // Multiply3x3#mv(...) vs rev ApplyTurnSpeed (inline).
    // batch60: sink 591 GetBoundCentre(CVector&) dicabut,
    // pola batch55 batch3 physical: batch59 worldphys
    // logdiff@3 orig sink itu (centre preset 1,2,3 ->
    // scan 644 log) vs rev ApplyTurnSpeed (centre asli
    // inline, 9 log). Badan asli kedua sisi menghitung
    // centre sama dari seed model; GetBoundCentre tidak
    // diklaim di case ini.
    // batch63: sink 602 operator* (CMatrix*CVector)
    // dilepas, pola CrossProduct/Multiply3x3: batch62
    // worldphys #0 logdiff@3 orig operator*(mat,vec)
    // vs rev ApplyTurnSpeed (rev inline). Badan asli
    // menghitung hasil sama kedua sisi.
    // batch64: sink 590 CEntity::GetIsTouching dilepas:
    // batch63 worldphys #0 logdiff@3/484,8 orig
    // GetIsTouching(F2,vec,2.0,ret=0) vs rev
    // ApplyTurnSpeed (rev inline GetIsTouching).
    // Badan asli menghitung dari seed sama kedua sisi.
    // batch65: sink 459 CMatrix::operator= dilepas:
    // batch64 worldphys #0 logdiff@3/36,6 orig
    // operator=(F9,stack) vs rev ApplyTurnSpeed (rev
    // inline copy 0x40). Badan asli menyalin 0x40 +
    // RwMat null ter-seed; perekam lama menyalin 0x50
    // termasuk m_pRwMat/owner stack, asimetris sendiri.
    // batch66: sink 454 Reorthogonalise dilepas:
    // batch65 worldphys #0 logdiff@3/5,5 orig
    // Reorthogonalise(F9) vs rev ApplyTurnSpeed(F1)
    // (rev inline Reorthogonalise). Badan asli
    // menormalisasi basis F9 ter-seed sama kedua sisi;
    // perekam lama tidak menulis matriks.
    static const int sinkIds[] = {14,40,49,90,122,123,155,162,163,177,180,186,187,207,208,219,220,221,235,242,249,250,257,261,262,277,278,290,345,348,352,354,387,388,393,405,438,439,442,444,445,446,447,448,452,457,458,460,462,465,474,475,499,534,538,542,543,544,545,546,581,586,587,589,593,607};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 7, patches, grestore,
                   sinkIds, 66, "worldphys")) return;
    g_dropVirt80Log = true; // batch59, lihat virtRectStub
    g_dropVirt128Log = true; // batch67, lihat virtStub
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"worldphys utama #0 CPhysical::ProcessCollision", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollision", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys utama #1 CPhysical::CheckCollision", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CPhysical::CheckCollision", f[1], (void*)(fab(1))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::CheckCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys utama #2 CPhysical::ProcessCollisionSectorList", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollisionSectorList", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, int, int)>(fn)((void*)(fab(1)), 60, 60); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollisionSectorList"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys utama #3 CPhysical::ProcessCollisionSectorList_SimpleCar", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollisionSectorList_SimpleCar", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, void*)>(fn)((void*)(fab(1)), (void*)(fab(22) + 0x1000)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollisionSectorList_SimpleCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys utama #4 CPhysical::ProcessShift", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessShift", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessShift"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys utama #5 CPhysical::TestCollision", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CPhysical::TestCollision", f[5], (void*)(fab(1)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::TestCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys utama #6 CWorld::Process", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CWorld::Process", f[6], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CWorld::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 7, scripts0, "worldphys");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"worldphys varian #0 CPhysical::ProcessCollision", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollision", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys varian #1 CPhysical::CheckCollision", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CPhysical::CheckCollision", f[1], (void*)(fab(1))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::CheckCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys varian #2 CPhysical::ProcessCollisionSectorList", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollisionSectorList", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, int, int)>(fn)((void*)(fab(1)), 15, 15); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollisionSectorList"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys varian #3 CPhysical::ProcessCollisionSectorList_SimpleCar", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollisionSectorList_SimpleCar", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, void*)>(fn)((void*)(fab(1)), (void*)(fab(22) + 0x1000)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollisionSectorList_SimpleCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys varian #4 CPhysical::ProcessShift", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessShift", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessShift"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys varian #5 CPhysical::TestCollision", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CPhysical::TestCollision", f[5], (void*)(fab(1)), false) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::TestCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys varian #6 CWorld::Process", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CWorld::Process", f[6], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CWorld::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 7, scripts1, "worldphys");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"worldphys mutasi+reentransi #0 CPhysical::ProcessCollision", [] { commonSeed(); g_hookLabel = "_ZN7CMatrixaSERKS_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollision", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys mutasi+reentransi #1 CPhysical::CheckCollision", [] { commonSeed(); g_hookLabel = "_ZN7CMatrixaSERKS_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*)>("CPhysical::CheckCollision", f[1], (void*)(fab(1))) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::CheckCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys mutasi+reentransi #2 CPhysical::ProcessCollisionSectorList", [] { commonSeed(); g_hookLabel = "_ZN7CMatrixaSERKS_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollisionSectorList", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, int, int)>(fn)((void*)(fab(1)), 60, 60); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollisionSectorList"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys mutasi+reentransi #3 CPhysical::ProcessCollisionSectorList_SimpleCar", [] { commonSeed(); g_hookLabel = "_ZN7CMatrixaSERKS_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessCollisionSectorList_SimpleCar", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, void*)>(fn)((void*)(fab(1)), (void*)(fab(22) + 0x1000)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessCollisionSectorList_SimpleCar"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys mutasi+reentransi #4 CPhysical::ProcessShift", [] { commonSeed(); g_hookLabel = "_ZN7CMatrixaSERKS_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPhysical::ProcessShift", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::ProcessShift"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys mutasi+reentransi #5 CPhysical::TestCollision", [] { commonSeed(); g_hookLabel = "_ZN7CMatrixaSERKS_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<bool (*)(void*, bool)>("CPhysical::TestCollision", f[5], (void*)(fab(1)), true) ? 1 : 0) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPhysical::TestCollision"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"worldphys mutasi+reentransi #6 CWorld::Process", [] { commonSeed(); g_hookLabel = "_ZN7CMatrixaSERKS_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CWorld::Process", f[6], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CWorld::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 7, scripts2, "worldphys");
    g_dropVirt80Log = false;
}

DT_TEST(batch4_coremath, batch4_coremath_player,
        "_ZN11CPlayerInfo7ProcessEi",
        "_ZN11CPlayerInfo23WorkOutEnergyFromHungerEv",
        "_ZN11CPlayerInfo24FindClosestCarSectorListER8CPtrListP4CPedffffPfPP8CVehicle",
        "_ZN11CPlayerInfo14MakePlayerSafeEbf") {
    static Claim claims[] = {
        {"_ZN11CPlayerInfo7ProcessEi", 0x4ED8B0},
        {"_ZN11CPlayerInfo23WorkOutEnergyFromHungerEv", 0x4EF5AC},
        {"_ZN11CPlayerInfo24FindClosestCarSectorListER8CPtrListP4CPedffffPfPP8CVehicle", 0x4EFB2C},
        {"_ZN11CPlayerInfo14MakePlayerSafeEbf", 0x4F0874},
    };
    static const int sinkIds[] = {13,96,102,105,106,123,125,126,127,130,137,140,141,154,166,185,191,192,206,224,226,234,263,268,269,270,272,276,291,292,293,303,305,311,312,317,322,325,328,331,338,341,351,382,383,391,392,393,394,395,396,397,398,399,402,403,405,412,415,416,419,420,422,425,426,429,432,436,467,471,492,535,538,553,573,574,576,579,580,583,584,586,588,592,595,596,600};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 4, patches, grestore,
                   sinkIds, 87, "player")) return;
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"player utama #0 CPlayerInfo::Process", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::Process", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, int)>(fn)((void*)(fab(19)), 0); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player utama #1 CPlayerInfo::WorkOutEnergyFromHunger", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::WorkOutEnergyFromHunger", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(19))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::WorkOutEnergyFromHunger"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player utama #2 CPlayerInfo::FindClosestCarSectorList", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::FindClosestCarSectorList", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, void*&, void*, float, float, float, float, float*, void**)>(fn)((void*)(fab(19)), *(void**)fab(7), (void*)fab(15), 0.25f, 0.5f, 5.0f, 1.0f, &fOut, &vOut); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::FindClosestCarSectorList"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player utama #3 CPlayerInfo::MakePlayerSafe", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::MakePlayerSafe", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, bool, float)>(fn)((void*)(fab(19)), true, 0.25f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::MakePlayerSafe"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 4, scripts0, "player");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"player varian #0 CPlayerInfo::Process", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::Process", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, int)>(fn)((void*)(fab(19)), 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player varian #1 CPlayerInfo::WorkOutEnergyFromHunger", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::WorkOutEnergyFromHunger", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(19))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::WorkOutEnergyFromHunger"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player varian #2 CPlayerInfo::FindClosestCarSectorList", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::FindClosestCarSectorList", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, void*&, void*, float, float, float, float, float*, void**)>(fn)((void*)(fab(19)), *(void**)fab(7), (void*)fab(15), -0.25f, 1.5f, 10.0f, 0.75f, &fOut, &vOut); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::FindClosestCarSectorList"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player varian #3 CPlayerInfo::MakePlayerSafe", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::MakePlayerSafe", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, bool, float)>(fn)((void*)(fab(19)), false, -0.25f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::MakePlayerSafe"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 4, scripts1, "player");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"player mutasi+reentransi #0 CPlayerInfo::Process", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 1) callClaimVoid("reentransi", g_curFns[1], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(19)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::Process", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*, int)>(fn)((void*)(fab(19)), 0); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::Process"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player mutasi+reentransi #1 CPlayerInfo::WorkOutEnergyFromHunger", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 1) callClaimVoid("reentransi", g_curFns[1], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(19)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::WorkOutEnergyFromHunger", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(19))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::WorkOutEnergyFromHunger"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player mutasi+reentransi #2 CPlayerInfo::FindClosestCarSectorList", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 1) callClaimVoid("reentransi", g_curFns[1], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(19)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::FindClosestCarSectorList", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*, void*&, void*, float, float, float, float, float*, void**)>(fn)((void*)(fab(19)), *(void**)fab(7), (void*)fab(15), 0.25f, 0.5f, 5.0f, 1.0f, &fOut, &vOut); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::FindClosestCarSectorList"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"player mutasi+reentransi #3 CPlayerInfo::MakePlayerSafe", [] { commonSeed(); g_hookLabel = "_ZN4CPad6GetPadEi"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 1) callClaimVoid("reentransi", g_curFns[1], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(19)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPlayerInfo::MakePlayerSafe", f[3], [&](void* fn){ reinterpret_cast<void (*)(void*, bool, float)>(fn)((void*)(fab(19)), true, 0.25f); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPlayerInfo::MakePlayerSafe"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 4, scripts2, "player");
}

DT_TEST(batch4_coremath, batch4_coremath_firerope,
        "_ZN7CEntity6RenderEv",
        "_ZN12CFireManager6UpdateEv",
        "_ZN5CFire11ProcessFireEv",
        "_ZN4CPad10UpdatePadsEv",
        "_ZN4CPad6UpdateEs",
        "_ZN5CRope6UpdateEv") {
    static Claim claims[] = {
        {"_ZN7CEntity6RenderEv", 0x4CCF24},
        {"_ZN12CFireManager6UpdateEv", 0x4D361C},
        {"_ZN5CFire11ProcessFireEv", 0x4D3AD4},
        {"_ZN4CPad10UpdatePadsEv", 0x4DB464},
        {"_ZN4CPad6UpdateEs", 0x4DB63C},
        {"_ZN5CRope6UpdateEv", 0x4F7D1C},
    };
    // batch56: sink 14 FindPlayerPed + 40 FindPlayerVehicle
    // tidak dipatch (badan asli): batch55 logdiff@23 orig
    // FindPlayerVehicle(-1,0,F16) vs rev FindPlayerPed(-1,F15)
    // -- rev meng-inline salah satu. Badan asli membaca
    // Players fab19->pPed fab15 yang sama; m_pVehicle fab15
    // nol -> vehicle null kedua sisi. Seed fab22 di-nol-kan
    // (vptr/mat commonSeed terbaca sebagai CFire aktif:
    // statefields F22+0x420/0x978/0xaf8 beda orig/rev).
    static const int sinkIds[] = {2,16,23,36,37,38,41,58,73,79,107,123,124,128,136,137,141,143,144,145,146,147,164,165,170,173,181,189,199,225,226,227,231,260,286,287,288,297,301,303,314,330,338,344,383,385,400,401,409,410,418,430,444,445,452,453,457,458,459,461,465,466,472,473,501,506,507,523,532,544,547,577,583,586,588,589,601,602,607};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 6, patches, grestore,
                   sinkIds, 79, "firerope")) return;
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"firerope utama #0 CEntity::Render", [] { commonSeed(); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CEntity::Render", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CEntity::Render"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope utama #1 CFireManager::Update", [] { commonSeed(); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFireManager::Update", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFireManager::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope utama #2 CFire::ProcessFire", [] { commonSeed(); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFire::ProcessFire", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22) + 0x400)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFire::ProcessFire"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope utama #3 CPad::UpdatePads", [] { commonSeed(); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPad::UpdatePads", f[3], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPad::UpdatePads"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope utama #4 CPad::Update", [] { commonSeed(); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPad::Update", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*, short)>(fn)((void*)(fab(14)), 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPad::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        // batch59: seed rope aCoors z=-n, segmentLength=1
        // (Rope.h aCoors +0, m_SegmentLength +0x310):
        // rope nol lama diff node nol -> Length=0,
        // segment/0 NaN payload beda per sisi
        // (fabdiff F22+0x970 batch58).
        {"firerope utama #5 CRope::Update", [] { commonSeed(); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); for (int n = 0; n < 32; ++n) at<float>(fab(22), 0x800 + n * 12 + 8) = -(float)n; at<float>(fab(22), 0x800 + 0x310) = 1.0f; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CRope::Update", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22) + 0x800)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CRope::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 6, scripts0, "firerope");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"firerope varian #0 CEntity::Render", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CEntity::Render", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CEntity::Render"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope varian #1 CFireManager::Update", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFireManager::Update", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFireManager::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope varian #2 CFire::ProcessFire", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFire::ProcessFire", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22) + 0x400)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFire::ProcessFire"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope varian #3 CPad::UpdatePads", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPad::UpdatePads", f[3], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPad::UpdatePads"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope varian #4 CPad::Update", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPad::Update", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*, short)>(fn)((void*)(fab(14)), 3); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPad::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope varian #5 CRope::Update", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); for (int n = 0; n < 32; ++n) at<float>(fab(22), 0x800 + n * 12 + 8) = -(float)n; at<float>(fab(22), 0x800 + 0x310) = 1.0f; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CRope::Update", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22) + 0x800)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CRope::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 6, scripts1, "firerope");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"firerope mutasi+reentransi #0 CEntity::Render", [] { commonSeed(); g_hookLabel = "rand"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CEntity::Render", f[0], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(1))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CEntity::Render"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope mutasi+reentransi #1 CFireManager::Update", [] { commonSeed(); g_hookLabel = "rand"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFireManager::Update", f[1], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22))); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFireManager::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope mutasi+reentransi #2 CFire::ProcessFire", [] { commonSeed(); g_hookLabel = "rand"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFire::ProcessFire", f[2], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22) + 0x400)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFire::ProcessFire"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope mutasi+reentransi #3 CPad::UpdatePads", [] { commonSeed(); g_hookLabel = "rand"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPad::UpdatePads", f[3], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPad::UpdatePads"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope mutasi+reentransi #4 CPad::Update", [] { commonSeed(); g_hookLabel = "rand"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CPad::Update", f[4], [&](void* fn){ reinterpret_cast<void (*)(void*, short)>(fn)((void*)(fab(14)), 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CPad::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"firerope mutasi+reentransi #5 CRope::Update", [] { commonSeed(); g_hookLabel = "rand"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 0) callClaimVoid("reentransi", g_curFns[0], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(1)), true); }); std::memset(fab(22), 0, 0x2000); seedVptr(fab(22) + 0x800); for (int n = 0; n < 32; ++n) at<float>(fab(22), 0x800 + n * 12 + 8) = -(float)n; at<float>(fab(22), 0x800 + 0x310) = 1.0f; }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CRope::Update", f[5], [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)(fab(22) + 0x800)); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CRope::Update"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 6, scripts2, "firerope");
}

DT_TEST(batch4_coremath, batch4_coremath_loaders,
        "_ZN11CFileLoader9LoadLevelEPKc",
        "_ZN11CFileLoader15LoadObjectTypesEPKc",
        "_ZN11CFileLoader9LoadSceneEPKc",
        "_ZN11CFileLoader12Load2dEffectEPKc",
        "_ZN10CStreaming5Init2Ev",
        "_ZN14CTempColModels10InitialiseEv",
        "_ZN10CTimeCycle10InitialiseEb",
        "_ZN16CTaskSimpleFight13LoadMeleeDataEv",
        "_ZN16cHandlingDataMgr16LoadHandlingDataEv",
        "_ZN11CWeaponInfo14LoadWeaponDataEv") {
    static Claim claims[] = {
        {"_ZN11CFileLoader9LoadLevelEPKc", 0x551CEC},
        {"_ZN11CFileLoader15LoadObjectTypesEPKc", 0x5525AC},
        {"_ZN11CFileLoader9LoadSceneEPKc", 0x553DBC},
        {"_ZN11CFileLoader12Load2dEffectEPKc", 0x55598C},
        {"_ZN10CStreaming5Init2Ev", 0x5572F8},
        {"_ZN14CTempColModels10InitialiseEv", 0x55C464},
        {"_ZN10CTimeCycle10InitialiseEb", 0x55D4A0},
        {"_ZN16CTaskSimpleFight13LoadMeleeDataEv", 0x55EF0C},
        {"_ZN16cHandlingDataMgr16LoadHandlingDataEv", 0x55F898},
        {"_ZN11CWeaponInfo14LoadWeaponDataEv", 0x560EA8},
    };
    // batch48: sink 161 LoadLine TIDAK dipatch di case
    // (batch47 salah indeks 160=LoadCollisionModelVer3)
    // ini: klaim LoadLevel/ObjectTypes/Scene/2dEffect
    // se-TU dengan LoadLine di rev (panggilan direct/
    // inline -> ReadLine sink), sedangkan orig lewat
    // GOT -> LoadLine sink; log asimetris (batch46
    // logdiff LoadLine vs ReadLine). Tanpa patch,
    // LoadLine asli dua sisi sama-sama ke ReadLine sink.
    static const int sinkIds[] = {6,11,15,20,21,25,29,32,33,43,46,61,67,71,81,82,84,87,91,92,95,100,103,104,108,109,110,111,112,113,114,115,116,117,118,119,120,121,138,139,142,151,152,156,157,158,159,160,172,174,175,176,198,200,201,202,205,209,210,212,213,214,222,232,236,237,240,243,244,245,246,247,248,251,252,253,254,255,256,273,274,275,283,284,294,404,417,443,450,463,465,476,482,483,484,485,486,487,491,497,498,512,513,514,515,516,517,518,519,520,521,522,524,525,526,527,528,529,530,536,537,539,540,541,562,563,564,565,567,568,569,570,571,603,604,605,606};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 10, patches, grestore,
                   sinkIds, 137, "loaders")) return;
    // batch65: Init2 (batch64 crash kedua sisi last=
    // CALL Init2) membaca CTxdStore::ms_pTxdPool yang
    // ter-seed nol -> deref pool null di loop 5000
    // entri TXD. Script #4 (utama/varian/mutasi)
    // men-seed pool fab11/storage fab12/flags fab13
    // semua 0x80 (slot kosong), pola poolSeed.
    // batch55: Load2dEffect menerima BARIS 2dfx, bukan
    // nama file (FileLoader.cpp sscanf "%d %f %f %f %d"):
    // arg filename lama membuat id/type tak
    // terinisialisasi -> ms_modelInfoPtrs[id] null/
    // asing -> Add2dEffect(null,asing) crash kedua
    // sisi (batch54 loaders utama). Baris type1
    // particle, id 400/401 = modelSeed fab5.
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"loaders utama #0 CFileLoader::LoadLevel", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadLevel", f[0], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("data/test.dat"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadLevel"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #1 CFileLoader::LoadObjectTypes", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadObjectTypes", f[1], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("data/test.dat"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadObjectTypes"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #2 CFileLoader::LoadScene", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadScene", f[2], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("data/test.dat"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadScene"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #3 CFileLoader::Load2dEffect", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::Load2dEffect", f[3], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("400 1.0 2.0 3.0 1 particle"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::Load2dEffect"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #4 CStreaming::Init2", [] { commonSeed(); poolSeed("_ZN9CTxdStore11ms_pTxdPoolE", 11, 12, 13, 5000); std::memset(fab(13), 0x80, 5000); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CStreaming::Init2", f[4], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CStreaming::Init2"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #5 CTempColModels::Initialise", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTempColModels::Initialise", f[5], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTempColModels::Initialise"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #6 CTimeCycle::Initialise", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTimeCycle::Initialise", f[6], [&](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTimeCycle::Initialise"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #7 CTaskSimpleFight::LoadMeleeData", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTaskSimpleFight::LoadMeleeData", f[7], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTaskSimpleFight::LoadMeleeData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #8 cHandlingDataMgr::LoadHandlingData", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("cHandlingDataMgr::LoadHandlingData", f[8], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL cHandlingDataMgr::LoadHandlingData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders utama #9 CWeaponInfo::LoadWeaponData", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CWeaponInfo::LoadWeaponData", f[9], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CWeaponInfo::LoadWeaponData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 10, scripts0, "loaders");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"loaders varian #0 CFileLoader::LoadLevel", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadLevel", f[0], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("DATA/TEST2.DAT"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadLevel"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #1 CFileLoader::LoadObjectTypes", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadObjectTypes", f[1], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("DATA/TEST2.DAT"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadObjectTypes"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #2 CFileLoader::LoadScene", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadScene", f[2], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("DATA/TEST2.DAT"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadScene"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #3 CFileLoader::Load2dEffect", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::Load2dEffect", f[3], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("401 -1.0 0.5 2.0 1 smoke"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::Load2dEffect"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #4 CStreaming::Init2", [] { commonSeed(); poolSeed("_ZN9CTxdStore11ms_pTxdPoolE", 11, 12, 13, 5000); std::memset(fab(13), 0x80, 5000); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CStreaming::Init2", f[4], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CStreaming::Init2"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #5 CTempColModels::Initialise", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTempColModels::Initialise", f[5], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTempColModels::Initialise"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #6 CTimeCycle::Initialise", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTimeCycle::Initialise", f[6], [&](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(false); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTimeCycle::Initialise"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #7 CTaskSimpleFight::LoadMeleeData", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTaskSimpleFight::LoadMeleeData", f[7], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTaskSimpleFight::LoadMeleeData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #8 cHandlingDataMgr::LoadHandlingData", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("cHandlingDataMgr::LoadHandlingData", f[8], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL cHandlingDataMgr::LoadHandlingData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders varian #9 CWeaponInfo::LoadWeaponData", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CWeaponInfo::LoadWeaponData", f[9], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CWeaponInfo::LoadWeaponData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 10, scripts1, "loaders");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"loaders mutasi+reentransi #0 CFileLoader::LoadLevel", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadLevel", f[0], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("data/test.dat"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadLevel"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #1 CFileLoader::LoadObjectTypes", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadObjectTypes", f[1], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("data/test.dat"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadObjectTypes"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #2 CFileLoader::LoadScene", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::LoadScene", f[2], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("data/test.dat"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::LoadScene"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #3 CFileLoader::Load2dEffect", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CFileLoader::Load2dEffect", f[3], [&](void* fn){ reinterpret_cast<void (*)(const char*)>(fn)("400 1.0 2.0 3.0 1 particle"); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CFileLoader::Load2dEffect"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #4 CStreaming::Init2", [] { commonSeed(); poolSeed("_ZN9CTxdStore11ms_pTxdPoolE", 11, 12, 13, 5000); std::memset(fab(13), 0x80, 5000); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CStreaming::Init2", f[4], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CStreaming::Init2"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #5 CTempColModels::Initialise", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTempColModels::Initialise", f[5], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTempColModels::Initialise"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #6 CTimeCycle::Initialise", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTimeCycle::Initialise", f[6], [&](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTimeCycle::Initialise"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #7 CTaskSimpleFight::LoadMeleeData", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CTaskSimpleFight::LoadMeleeData", f[7], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CTaskSimpleFight::LoadMeleeData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #8 cHandlingDataMgr::LoadHandlingData", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("cHandlingDataMgr::LoadHandlingData", f[8], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL cHandlingDataMgr::LoadHandlingData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"loaders mutasi+reentransi #9 CWeaponInfo::LoadWeaponData", [] { commonSeed(); g_hookLabel = "_ZN8CFileMgr8OpenFileEPKcS1_"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 4) callClaimVoid("reentransi", g_curFns[4], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("CWeaponInfo::LoadWeaponData", f[9], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL CWeaponInfo::LoadWeaponData"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 10, scripts2, "loaders");
}

DT_TEST(batch4_coremath, batch4_coremath_render,
        "_Z10DisplayFPSv",
        "_Z21DoRWStuffStartOfFramesssssss",
        "_Z29DoRWStuffStartOfFrame_Horizonsssssss",
        "_Z17NewTileRendererCBP8RwCameraiiPv",
        "_Z11RenderSceneb",
        "_Z13RenderEffectsv",
        "_Z22Render2dStuffAfterFadev",
        "_Z25TemporaryFPSVisualizationv",
        "_Z4IdlePvb",
        "_Z15AppEventHandler7RsEventPv") {
    static Claim claims[] = {
        {"_Z10DisplayFPSv", 0x4D79C4},
        {"_Z21DoRWStuffStartOfFramesssssss", 0x4D7C28},
        {"_Z29DoRWStuffStartOfFrame_Horizonsssssss", 0x4D7D54},
        {"_Z17NewTileRendererCBP8RwCameraiiPv", 0x4D8158},
        {"_Z11RenderSceneb", 0x4D85FC},
        {"_Z13RenderEffectsv", 0x4D88A8},
        {"_Z22Render2dStuffAfterFadev", 0x4D8B00},
        {"_Z25TemporaryFPSVisualizationv", 0x4D8B34},
        {"_Z4IdlePvb", 0x4D8E60},
        {"_Z15AppEventHandler7RsEventPv", 0x4D9438},
    };
    static const int sinkIds[] = {0,1,8,9,10,12,14,17,18,22,24,27,31,34,35,37,42,45,47,48,50,51,52,53,54,55,56,57,59,60,62,65,68,69,72,74,75,76,77,78,83,85,91,129,131,133,134,135,148,149,150,167,168,179,184,188,190,193,194,196,197,203,204,211,217,218,229,230,231,233,258,259,264,265,266,267,279,285,298,300,302,304,338,353,356,358,359,360,361,362,363,364,365,366,367,368,369,370,371,372,373,374,375,376,377,378,379,380,381,384,386,389,390,403,414,421,422,423,424,427,428,431,432,433,434,435,437,455,464,477,478,479,480,481,488,493,494,495,496,500,502,503,504,509,511,533,548,549,550,551,552,554,555,556,557,558,559,560,561,566,572,588};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 10, patches, grestore,
                   sinkIds, 162, "render")) return;
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts0 = {
        {"render utama #0 DisplayFPS", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DisplayFPS", f[0], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DisplayFPS"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #1 DoRWStuffStartOfFrame", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DoRWStuffStartOfFrame", f[1], [&](void* fn){ reinterpret_cast<void (*)(short, short, short, short, short, short, short)>(fn)(0, 0, 640, 480, 0, 0, 0); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DoRWStuffStartOfFrame"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #2 DoRWStuffStartOfFrame_Horizon", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DoRWStuffStartOfFrame_Horizon", f[2], [&](void* fn){ reinterpret_cast<void (*)(short, short, short, short, short, short, short)>(fn)(0, 0, 640, 480, 0, 0, 0); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DoRWStuffStartOfFrame_Horizon"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #3 NewTileRendererCB", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += ptrTag(callClaim<void* (*)(void*, int, int, void*)>("NewTileRendererCB", f[3], (void*)fab(4), 1, 1, (void*)fab(22))) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL NewTileRendererCB"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #4 RenderScene", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("RenderScene", f[4], [&](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL RenderScene"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #5 RenderEffects", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("RenderEffects", f[5], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL RenderEffects"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #6 Render2dStuffAfterFade", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("Render2dStuffAfterFade", f[6], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL Render2dStuffAfterFade"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #7 TemporaryFPSVisualization", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("TemporaryFPSVisualization", f[7], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL TemporaryFPSVisualization"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #8 Idle", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("Idle", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)(nullptr, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL Idle"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render utama #9 AppEventHandler", [] { commonSeed(); },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<int (*)(int, void*)>("AppEventHandler", f[9], 0, (void*)fab(22))) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL AppEventHandler"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 10, scripts0, "render");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts1 = {
        {"render varian #0 DisplayFPS", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DisplayFPS", f[0], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DisplayFPS"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #1 DoRWStuffStartOfFrame", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DoRWStuffStartOfFrame", f[1], [&](void* fn){ reinterpret_cast<void (*)(short, short, short, short, short, short, short)>(fn)(0, 0, 800, 600, 1, 1, 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DoRWStuffStartOfFrame"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #2 DoRWStuffStartOfFrame_Horizon", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DoRWStuffStartOfFrame_Horizon", f[2], [&](void* fn){ reinterpret_cast<void (*)(short, short, short, short, short, short, short)>(fn)(0, 0, 800, 600, 1, 1, 1); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DoRWStuffStartOfFrame_Horizon"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #3 NewTileRendererCB", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += ptrTag(callClaim<void* (*)(void*, int, int, void*)>("NewTileRendererCB", f[3], (void*)fab(4), 3, 3, nullptr)) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL NewTileRendererCB"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #4 RenderScene", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("RenderScene", f[4], [&](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(false); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL RenderScene"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #5 RenderEffects", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("RenderEffects", f[5], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL RenderEffects"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #6 Render2dStuffAfterFade", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("Render2dStuffAfterFade", f[6], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL Render2dStuffAfterFade"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #7 TemporaryFPSVisualization", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("TemporaryFPSVisualization", f[7], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL TemporaryFPSVisualization"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #8 Idle", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("Idle", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)(nullptr, false); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL Idle"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render varian #9 AppEventHandler", [] { commonSeed(); camSeed(0, 7); at<uint8_t>(fab(0), 0x07) = 1; at<float>(fab(1), 0xB0) = 500.0f; g_waterPreset = 5.0f; g_colPresetCount = 0; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<int (*)(int, void*)>("AppEventHandler", f[9], 99, nullptr)) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL AppEventHandler"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 10, scripts1, "render");
    // batch56: script mega dipecah per klaim (crash/logdiff
    // satu klaim tak lagi menutupi klaim lain; seed sama,
    // want hanya CALL klaim itu, absent sama.
    std::vector<Script> scripts2 = {
        {"render mutasi+reentransi #0 DisplayFPS", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DisplayFPS", f[0], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DisplayFPS"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #1 DoRWStuffStartOfFrame", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DoRWStuffStartOfFrame", f[1], [&](void* fn){ reinterpret_cast<void (*)(short, short, short, short, short, short, short)>(fn)(0, 0, 640, 480, 0, 0, 0); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DoRWStuffStartOfFrame"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #2 DoRWStuffStartOfFrame_Horizon", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("DoRWStuffStartOfFrame_Horizon", f[2], [&](void* fn){ reinterpret_cast<void (*)(short, short, short, short, short, short, short)>(fn)(0, 0, 640, 480, 0, 0, 0); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL DoRWStuffStartOfFrame_Horizon"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #3 NewTileRendererCB", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += ptrTag(callClaim<void* (*)(void*, int, int, void*)>("NewTileRendererCB", f[3], (void*)fab(4), 1, 1, (void*)fab(22))) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL NewTileRendererCB"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #4 RenderScene", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("RenderScene", f[4], [&](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL RenderScene"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #5 RenderEffects", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("RenderEffects", f[5], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL RenderEffects"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #6 Render2dStuffAfterFade", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("Render2dStuffAfterFade", f[6], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL Render2dStuffAfterFade"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #7 TemporaryFPSVisualization", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("TemporaryFPSVisualization", f[7], [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL TemporaryFPSVisualization"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #8 Idle", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             callClaimVoid("Idle", f[8], [&](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)(nullptr, true); });
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL Idle"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
        {"render mutasi+reentransi #9 AppEventHandler", [] { commonSeed(); g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera"; g_hookAt = 1; g_hook = [] { at<uint8_t>(fab(0), 0x100) = 0x5A; at<float>(fab(1), 0xC0) = 0.75f; if ((int)g_curFns.size() > 5) callClaimVoid("reentransi", g_curFns[5], [](void* fn){ reinterpret_cast<void (*)(void*, bool)>(fn)((void*)(fab(22)), true); }); }; },
         [](const std::vector<void*>& f) {
             Vec3 tgt{1.0f, 2.0f, 3.0f}; Vec3 outVec{0,0,0}; (void)tgt;
             float fOut = 9.0f; void* vOut = nullptr;
             std::string rets;
             rets += num(callClaim<int (*)(int, void*)>("AppEventHandler", f[9], 0, (void*)fab(22))) + ",";
             return rets + fbits(fOut) + "," + ptrTag(vOut) + "," + vecTag((const float*)&outVec);},
         {"CALL AppEventHandler"}, {"Render2dStuff[sink]", "PluginAttach[sink]", "FrontendIdle[sink]"}},
    };
    runScripts(c, claims, 10, scripts2, "render");
}


// Diag batch37 (0 klaim): setupCase subset cam (memuat
// sink tanpa slot rev 239/271) + resetScript + destruktor,
// tanpa script klaim.
DT_TEST(batch4_coremath, batch4_coremath_diag_setup) {
    static Claim claims[] = {
        {"_ZN4CCam7ProcessEv", 0x49EEBC},
    };
    static const int sinkIds[] = {239, 271, 3, 4, 5};
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b4cm diag checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 1, patches, grestore, sinkIds,
                   5, "diag"))
        return;
    c.check(true, "b4cm diag checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b4cm diag checkpoint sesudah resetScript");
}
