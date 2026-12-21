// Differential A/B BATCH5 Core/Math+Entity: 17 simbol,
// 1.848 byte, 6 case, 18 skrip. HEAD e5fcd87 saat
// ditulis; verified 12.636/18.265, ADB offline
// (host saja, tidak dipakai gelombang ini).
//
// Daftar tugas 23 baris. Audit TERAMATI: 17 baris di
// bawah masing-masing tepat 1 baris ledger `reversed`,
// belum terklaim regex DT_TEST sebelum file ini
// (kecuali catatan ditolak), dipanggil literal di body
// case-nya. 6 baris TIDAK diklaim di sini:
//  IdleThread 0x4D7B84 4B: badan `b .` putar tak
//   berujung, tidak pernah kembali, A/B tidak jujur.
//  CObject::CreateRwObject 0x53C74C 4B: tail PLT
//   tunggal (gate), ditolak batch4_audioweap, tetap.
//  CObject C1/C2 0x53B828 dan CProjectile C1/C2
//   0x54093C: SUDAH diklaim qualified
//   "mangled@0xADDR" di test_batch4_audioweap.cpp
//   (b4_object_c1/c2, b4_projectile_c1/c2); klaim
//   ulang di sini akan dobel, jadi tidak diklaim.
//
// Alasan baru untuk 17 simbol yang ditolak per simbol
// di batch1/2/3/4 (ditolak tetap ditolak tanpa alasan
// baru; ini alasannya, per badan disasm ab39a4ce):
// batch4 membuktikan pola orkestrasi PLT + direct-bl
// callee terklaim jalan asli (Idle/AppEventHandler/
// RenderScene/Render2dStuffAfterFade diklaim), dan
// callee yang dulu menghalangi kini terklaim:
// Pump_SwapBuffers direct-bl Idle (batch4),
// FrontendIdle direct-bl DoFade (batch2) +
// TemporaryFPSVisualization (batch4). Sisanya dinilai
// ulang per badan: bukan gate/skeleton/parsial --
// SetModelIndex = 2 virtual berurutan (slot 0x38
// SetModelIndexNoCreate(this,index) lalu tail slot
// 0x40 CreateRwObject(this)); CEntity::Add = virtual
// 0x50 GetBoundRect -> CRect s0-s3 ke stack lalu
// virtual 0x18 Add(this,&rect); CloseFile = inversi
// bool OS_FileClose; AddTexDictionaries = permutasi
// argumen + callback literal MoveTexturesCB
// 0x55469C; PluginAttach = rantai 16 PLT
// short-circuit; RenderFadingIn* = urutan
// RenderState/DeActivate/SetAmbient/RenderFading*
// yang membedakan keduanya; LoadEventIndices =
// memset/SetDir/OpenFile/ReadLine/sscanf nyata/
// tulis indeks/CloseFile; TheGame/InitialiseGame/
// RenderMenus/DoRWStuffEndOfFrame/Render2dStuff/
// UpdateRpHAnim/PreRenderForGlassWindow = urutan
// sink PLT + cabang global/field yang di-seed.
// Isi seberang sink tidak diklaim; klaim hanya
// caller batch5. Divergensi callee direct
// (Idle/DoFade/TemporaryFPSVisualization) akan
// menggagalkan case konservatif.
//
// Pola oracle sama batch4: GOT-recorder kedua DSO
// (623 sink = 608 batch4 + 15 baru gelombang ini:
// GetFirstAtomic, RpSkinGeometryGetSkin,
// RpHAnimHierarchyUpdateMatrices,
// CGlass::AskForObjectToBeRenderedInGlass,
// OS_FileClose, CTimer::Initialise,
// CGame::Initialise, CLoadingScreen::SetLoadingBarMsg,
// CPad::UpdatePads, ProcessShaderCache,
// CAudioEngine::Restart, DeActivateDirectional,
// SetAmbientColours, CVisibilityPlugins::
// RenderFadingEntities/RenderFadingUnderwaterEntities;
// slot nama polos + rev_ + alias dipatch/dipulihkan;
// setup gagal eksplisit bila fn orig bukan
// base+alamat ledger, slot sink orig/rev hilang,
// patch gagal, atau slot GOT global menunjuk storage
// selain yang di-seed). Sink per case = closure
// direct-bl dari disasm (entity 5, fileplugin 18,
// maininit 17, render2d 23, pump 130, frontend 45).
// Fabrikasi 24 buffer 0x8000 + vtable 64 slot +
// global closure 670 entri (669 batch4 +
// RwInitialized 0xD3D668) di-seed in-place per sisi,
// snapshot hash ternormalisasi, restore utuh.
// Trampolin menangkap x0-x7/d0-d7/stack/x8; handler
// mencatat argumen per spec, return preset per
// urutan panggilan, hook mutasi/reentransi sekali
// per skrip mutasi. Perbaikan spec terhadap batch4
// untuk sink yang dipakai di sini (static tanpa
// this: CPopCycle::Display, CSpecialFX::Render2DFXs,
// CFont::RenderFontBuffer, CDarkel::DrawMessages,
// CHID::FlushQueuedText/CheckForInputChange,
// MobileSettings::GetMaxResWidth; CTouchInterface::
// DrawAll(bool) spec "i"; CSprite2d::DrawRect spec
// "RC"/"RCCCC" agar rect/colour stack dicatat nilai,
// bukan ptr asing). Virtual stub mengembalikan
// CRect preset di s0-s3 eksplisit dan spec "R"
// mencatat rect yang diteruskan CEntity::Add.
// Callback literal AddTexDictionaries dinormalisasi
// cb:MoveTexturesCB (orig wajib base+0x55469C, rev
// wajib di dalam DSO rev; selain itu ptrTag/asing
// menggagalkan). libc memset/sscanf/tanf/sprintf
// dan __stack_chk_fail TIDAK dipatch (jalan nyata
// kedua sisi); __stack_chk_fail tidak boleh terpicu.
// Semantik tulis perekam sama batch4 (readline
// menulis baris preset g_lines, alloc bump, dst),
// dinyatakan sebagai emulasi deterministik, bukan
// klaim sink. "asing" selalu gagal. Model-check
// hadir/absen per skrip anti no-op.
//
// Gerbang jujur yang dinyatakan: Pump skrip utama
// menggerbang Idle ke jalur altWidth=0 (MenuActive
// via gMobileMenu.screenStackNumEntries=1) sehingga
// RenderScene/RenderEffects/Render2dStuff di dalam
// Idle tidak jalan; yang dibuktikan Pump =
// FadeValue/RwInitialized gate + pumpHack set/reset
// + Idle(1,false) asli jalur alt0. FrontendIdle:
// TemporaryFPSVisualization jalan asli tetapi
// kembali dini karena displayFrameRate statik TU
// =0 kedua sisi (tidak di-seed; badan overlay-nya
// sudah diklaim batch4, tidak dibuktikan ulang di
// sini). DoFade jalan asli di Frontend/Pump dengan
// FadeValue diskrip. CPad::UpdatePads (terklaim
// batch4) dan CFileMgr::CloseFile di dalam
// LoadEventIndices adalah sink PLT perekam di case
// pemanggilnya, bukan klaim callee di case itu;
// CloseFile diklaim literal di case fileplugin.
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so
// ab39a4ce (sha256 terverifikasi; alamat+ukuran sama
// ledger; hash terkunci 12527bfd BELUM TERBUKTI
// untuk rincian slot ini) + kompilasi NDK file ini
// saja. Tanpa divergensi terbukti, tanpa fix source
// gelombang ini.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case
// yang lulus menaikkan tepat simbol daftarnya.
// Risiko setup: slot sink rev yang tidak
// direferensikan TU rev mana pun membuat setup case
// itu gagal eksplisit (bukan lulus diam-diam);
// global shared yang storage rev-nya tidak
// terekspos dapat membuat sisi rev membaca state
// tak ter-seed dan case gagal jujur; statik TU
// displayFrameRate/FramesPerSecond tidak di-seed.
//
// Klaim file ini (17, `reversed`):
//  batch5_coremath_entity (4, 292 byte):
//   _ZN7CEntity13SetModelIndexEj 0x4CA790 52
//   _ZN7CEntity13UpdateRpHAnimEv 0x4CBB00 80
//   _ZN7CEntity23PreRenderForGlassWindowEv 0x4CCBF0 84
//   _ZN7CEntity3AddEv 0x4CD574 76
//  batch5_coremath_fileplugin (3, 240 byte):
//   _ZN8CFileMgr9CloseFileEy 0x4D2F4C 28
//   _Z12PluginAttachv 0x4D80A0 184
//   _ZN11CFileLoader18AddTexDictionariesEP15RwTexDictionaryS1_ 0x5522C0 28
//  batch5_coremath_maininit (5, 544 byte):
//   _Z19DoRWStuffEndOfFrameb 0x4D8058 72
//   _Z7TheGamev 0x4D85CC 48
//   _Z11RenderMenusv 0x4D8ABC 68
//   _Z14InitialiseGamev 0x4D93F4 68
//   _ZN19CDecisionMakerTypes16LoadEventIndicesEPiPKc 0x560BA4 288
//  batch5_coremath_render2d (3, 380 byte):
//   _Z13Render2dStuffv 0x4D8994 296
//   _ZN9CRenderer22RenderFadingInEntitiesEv 0x4F506C 60
//   _ZN9CRenderer32RenderFadingInUnderwaterEntitiesEv 0x4F50A8 24
//  batch5_coremath_pump (1, 88 byte):
//   _Z16Pump_SwapBuffersv 0x4D926C 88
//  batch5_coremath_frontend (1, 304 byte):
//   _Z12FrontendIdlev 0x4D92C4 304
// Total byte klaim: 292+240+544+380+88+304 = 1848.
// Total daftar tugas 23 baris = 1848 + IdleThread 4
// + CreateRwObject 4 + CObject 64x2 + CProjectile
// 152x2 = 2288 byte.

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

namespace b5cm {

// ------------------------------------------------------------ fabrikasi
constexpr int kFabCount = 24;
constexpr size_t kFabSize = 0x8000;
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
    {"RwInitialized", 0xD3D668, 4, false},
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
    {"_Z14AsciiToGxtCharPKcPt", "AsciiToGxtChar", "pq", 'I', "", "", ""},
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
    {"_Z16RwRenderStateSet13RwRenderStatePv", "RwRenderStateSet", "pp", 'I', "", "", ""},
    {"_Z16SaveGameForPause10eSaveTypesPc", "SaveGameForPause", "is", 'I', "", "", ""},
    {"_Z16TransformVectorsP5RwV3diRK7CMatrixPKS_", "TransformVectors#m", "VimV", 'I', "transformvectorsm", "", ""},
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
    {"_ZN10CModelInfo11AddPedModelEi", "CModelInfo::AddPedModel", "i", 'I', "", "", ""},
    {"_ZN10CModelInfo12AddTimeModelEi", "CModelInfo::AddTimeModel", "i", 'I', "", "", ""},
    // batch47 spec sp bukan sq: &id out-param murni, q membaca slot belum terinisialisasi
    {"_ZN10CModelInfo12GetModelInfoEPKcPi", "CModelInfo::GetModelInfo#id", "sp", 'P', "getmodelinfo", "", ""},
    {"_ZN10CModelInfo12GetModelInfoEPKcii", "CModelInfo::GetModelInfo#range", "sii", 'P', "getmodelinfo2", "", ""},
    {"_ZN10CModelInfo13AddClumpModelEi", "CModelInfo::AddClumpModel", "i", 'I', "", "", ""},
    {"_ZN10CModelInfo14AddAtomicModelEi", "CModelInfo::AddAtomicModel", "i", 'I', "", "", ""},
    {"_ZN10CModelInfo14AddWeaponModelEi", "CModelInfo::AddWeaponModel", "i", 'I', "", "", ""},
    {"_ZN10CModelInfo15AddVehicleModelEi", "CModelInfo::AddVehicleModel", "i", 'I', "", "", ""},
    {"_ZN10CModelInfo16Get2dEffectStoreEv", "CModelInfo::Get2dEffectStore", "", 'P', "", "", ""},
    {"_ZN10CModelInfo18GetModelInfoUInt16EPKcPt", "CModelInfo::GetModelInfoUInt16", "pq", 'P', "", "", ""},
    {"_ZN10CModelInfo20AddDamageAtomicModelEi", "CModelInfo::AddDamageAtomicModel", "i", 'I', "", "", ""},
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
    {"_ZN10CSpecialFX11Render2DFXsEv", "CSpecialFX::Render2DFXs", "", 'I', "", "", ""},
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
    {"_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi", "CCarEnterExit::GetNearestCarDoor", "ppVq", 'I', "nearestdoor", "", ""},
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
    {"_ZN14CEntryInfoNodenwEm", "CEntryInfoNode::operator new", "l", 'I', "alloc", "", ""},
    {"_ZN14CLoadingScreen14NewChunkLoadedEv", "CLoadingScreen::NewChunkLoaded", "", 'I', "", "", ""},
    {"_ZN14CLoadingScreen15DisplayPCScreenEv", "CLoadingScreen::DisplayPCScreen", "", 'I', "", "", ""},
    {"_ZN14COnscreenTimer17ProcessForDisplayEv", "COnscreenTimer::ProcessForDisplay", "p", 'I', "", "", ""},
    {"_ZN14CStreamingInfo16GetCdPosnAndSizeERjS0_", "CStreamingInfo::GetCdPosnAndSize", "pqp", 'I', "", "", ""},
    {"_ZN14CStreamingInfo16SetCdPosnAndSizeEjj", "CStreamingInfo::SetCdPosnAndSize", "pll", 'I', "", "", ""},
    {"_ZN14CStreamingInfo4InitEv", "CStreamingInfo::Init", "p", 'I', "", "", ""},
    {"_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh", "CWeaponEffects::MarkTarget", "ivyyyyfy", 'I', "", "", ""},
    {"_ZN14CWeaponEffects25ClearCrossHairImmediatelyEi", "CWeaponEffects::ClearCrossHairImmediately", "i", 'I', "", "", ""},
    {"_ZN14CWeaponEffects6RenderEv", "CWeaponEffects::Render", "", 'I', "", "", ""},
    {"_ZN14MobileSettings14GetMaxResWidthEv", "MobileSettings::GetMaxResWidth", "", 'I', "", "", ""},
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
    {"_ZN15CTouchInterface7DrawAllEb", "CTouchInterface::DrawAll", "o", 'I', "", "", ""},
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
    {"_ZN18CPtrNodeDoubleLinknwEm", "CPtrNodeDoubleLink::operator new", "l", 'I', "alloc", "", ""},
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
    {"_ZN4CHID15FlushQueuedTextEv", "CHID::FlushQueuedText", "", 'I', "", "", ""},
    {"_ZN4CHID16GetMappingWeightE10HIDMapping", "CHID::GetMappingWeight", "pi", 'P', "", "", ""},
    {"_ZN4CHID19CheckForInputChangeEv", "CHID::CheckForInputChange", "", 'I', "", "", ""},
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
    {"_ZN4CPad15AimWeaponUpDownEP4CPedPb", "CPad::AimWeaponUpDown", "ppq", 'I', "", "", ""},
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
    {"_ZN4CPad18AimWeaponLeftRightEP4CPedPb", "CPad::AimWeaponLeftRight", "ppq", 'I', "", "", ""},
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
    {"_ZN5CFont16RenderFontBufferEv", "CFont::RenderFontBuffer", "", 'I', "", "", ""},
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
    {"_ZN6CWorld19FindRoofZFor3DCoordEfffPb", "CWorld::FindRoofZFor3DCoord", "fffq", 'P', "", "", ""},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", "CWorld::ProcessVerticalLine", "Vfppoooooop", 'I', "vertline", "", ""},
    {"_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity", "CWorld::FindGroundZFor3DCoord", "fffqp", 'P', "", "", ""},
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
    {"_ZN7CDarkel12DrawMessagesEv", "CDarkel::DrawMessages", "", 'I', "", "", ""},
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
    {"_ZN9CColAccel12addIPLEntityEPP7CEntityii", "CColAccel::addIPLEntity", "pii", 'I', "", "", ""},
    {"_ZN9CColAccel14isCacheLoadingEv", "CColAccel::isCacheLoading", "", 'I', "", "", ""},
    {"_ZN9CColAccel15cacheIPLSectionEPP7CEntityi", "CColAccel::cacheIPLSection", "pi", 'I', "", "", ""},
    {"_ZN9CColModel12AllocateDataEiiiiib", "CColModel::AllocateData", "piiiiio", 'P', "", "", ""},
    {"_ZN9CColModelC1Ev", "CColModel::CColModel", "p", 'I', "", "", ""},
    {"_ZN9CColModelnwEm", "CColModel::operator new", "pl", 'I', "", "", ""},
    {"_ZN9CColStore10AddColSlotEPKc", "CColStore::AddColSlot", "s", 'I', "", "", ""},
    {"_ZN9CColStore11FindColSlotEPKc", "CColStore::FindColSlot", "s", 'I', "", "", ""},
    {"_ZN9CColStore18RemoveAllCollisionEv", "CColStore::RemoveAllCollision", "", 'I', "", "", ""},
    {"_ZN9CColStore20LoadAllBoundingBoxesEv", "CColStore::LoadAllBoundingBoxes", "", 'P', "", "", ""},
    {"_ZN9CColStore24BoundingBoxesPostProcessEv", "CColStore::BoundingBoxesPostProcess", "", 'I', "", "", ""},
    {"_ZN9CGangWars14GangWarGoingOnEv", "CGangWars::GangWarGoingOn", "p", 'I', "", "", ""},
    {"_ZN9CIplStore10AddIplSlotEPKc", "CIplStore::AddIplSlot", "s", 'I', "", "", ""},
    {"_ZN9CIplStore11FindIplSlotEPKc", "CIplStore::FindIplSlot", "s", 'I', "", "", ""},
    {"_ZN9CIplStore16SetupRelatedIplsEPKciPP7CEntity", "CIplStore::SetupRelatedIpls", "pip", 'I', "", "", ""},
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
    {"_ZN9CPopCycle7DisplayEv", "CPopCycle::Display", "", 'I', "", "", ""},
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
    {"_ZNK7CEntity14GetBoundCentreER7CVector", "CEntity::GetBoundCentre", "pV", 'I', "boundcentre", "", ""},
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
    {"_Z14GetFirstAtomicP7RpClump", "GetFirstAtomic", "p", 'P', "", "", ""},
    {"RpSkinGeometryGetSkin", "RpSkinGeometryGetSkin", "p", 'P', "", "", ""},
    {"_Z30RpHAnimHierarchyUpdateMatricesP16RpHAnimHierarchy", "RpHAnimHierarchyUpdateMatrices", "p", 'I', "", "", ""},
    {"_ZN6CGlass31AskForObjectToBeRenderedInGlassEP7CEntity", "CGlass::AskForObjectToBeRenderedInGlass", "p", 'I', "", "", ""},
    {"_Z12OS_FileClosePv", "OS_FileClose", "p", 'I', "", "", ""},
    {"_ZN6CTimer10InitialiseEv", "CTimer::Initialise", "", 'I', "", "", ""},
    {"_ZN5CGame10InitialiseEPKc", "CGame::Initialise", "s", 'I', "", "", ""},
    {"_ZN14CLoadingScreen16SetLoadingBarMsgEPKcS1_", "CLoadingScreen::SetLoadingBarMsg", "ss", 'I', "", "", ""},
    {"_ZN4CPad10UpdatePadsEv", "CPad::UpdatePads", "", 'I', "", "", ""},
    {"_Z18ProcessShaderCachev", "ProcessShaderCache", "", 'I', "", "", ""},
    {"_ZN12CAudioEngine7RestartEv", "CAudioEngine::Restart", "p", 'I', "", "", ""},
    {"_Z21DeActivateDirectionalv", "DeActivateDirectional", "", 'I', "", "", ""},
    {"_Z17SetAmbientColoursv", "SetAmbientColours", "", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins20RenderFadingEntitiesEv", "CVisibilityPlugins::RenderFadingEntities", "", 'I', "", "", ""},
    {"_ZN18CVisibilityPlugins30RenderFadingUnderwaterEntitiesEv", "CVisibilityPlugins::RenderFadingUnderwaterEntities", "", 'I', "", "", ""},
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
uintptr_t g_origBase = 0;
uintptr_t g_revBase = 0;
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
extern "C" void b5cm_handler(int id, Capture* capPtr) {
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
            // batch44: cek fbase dladdr, bukan tebakan
            // range revBase+16MB (batch43 rev cb=asing:
            // callback statik rev di luar range itu).
            Dl_info cbInfo {};
            if (v && ((g_side == 0 && v == g_origBase + 0x55469C) ||
                      (g_side == 1 && g_revBase &&
                       dladdr(reinterpret_cast<void*>(v),
                              &cbInfo) &&
                       reinterpret_cast<uintptr_t>(
                           cbInfo.dli_fbase) == g_revBase)))
                line += "cb:MoveTexturesCB";
            else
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
        preset.str = l;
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

} // namespace b5cm
namespace b5cm {

// Trampolin per sink: tangkap register + stack + x8
// (sret), panggil handler, kembalikan x0/d0-d2.
#define B5_REC(N)                                                      \
    extern "C" void b5cm_rec_##N();                                    \
    asm(".text\n"                                                      \
        ".globl b5cm_rec_" #N "\n"                                     \
        "b5cm_rec_" #N ":\n"                                           \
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
        "bl b5cm_handler\n"                                            \
        "ldr x0, [sp, #192]\n"                                         \
        "ldp d0, d1, [sp, #200]\n"                                     \
        "ldr d2, [sp, #216]\n"                                         \
        "ldr x30, [sp, #224]\n"                                        \
        "add sp, sp, #288\n"                                           \
        "ret\n")
B5_REC(0);
B5_REC(1);
B5_REC(2);
B5_REC(3);
B5_REC(4);
B5_REC(5);
B5_REC(6);
B5_REC(7);
B5_REC(8);
B5_REC(9);
B5_REC(10);
B5_REC(11);
B5_REC(12);
B5_REC(13);
B5_REC(14);
B5_REC(15);
B5_REC(16);
B5_REC(17);
B5_REC(18);
B5_REC(19);
B5_REC(20);
B5_REC(21);
B5_REC(22);
B5_REC(23);
B5_REC(24);
B5_REC(25);
B5_REC(26);
B5_REC(27);
B5_REC(28);
B5_REC(29);
B5_REC(30);
B5_REC(31);
B5_REC(32);
B5_REC(33);
B5_REC(34);
B5_REC(35);
B5_REC(36);
B5_REC(37);
B5_REC(38);
B5_REC(39);
B5_REC(40);
B5_REC(41);
B5_REC(42);
B5_REC(43);
B5_REC(44);
B5_REC(45);
B5_REC(46);
B5_REC(47);
B5_REC(48);
B5_REC(49);
B5_REC(50);
B5_REC(51);
B5_REC(52);
B5_REC(53);
B5_REC(54);
B5_REC(55);
B5_REC(56);
B5_REC(57);
B5_REC(58);
B5_REC(59);
B5_REC(60);
B5_REC(61);
B5_REC(62);
B5_REC(63);
B5_REC(64);
B5_REC(65);
B5_REC(66);
B5_REC(67);
B5_REC(68);
B5_REC(69);
B5_REC(70);
B5_REC(71);
B5_REC(72);
B5_REC(73);
B5_REC(74);
B5_REC(75);
B5_REC(76);
B5_REC(77);
B5_REC(78);
B5_REC(79);
B5_REC(80);
B5_REC(81);
B5_REC(82);
B5_REC(83);
B5_REC(84);
B5_REC(85);
B5_REC(86);
B5_REC(87);
B5_REC(88);
B5_REC(89);
B5_REC(90);
B5_REC(91);
B5_REC(92);
B5_REC(93);
B5_REC(94);
B5_REC(95);
B5_REC(96);
B5_REC(97);
B5_REC(98);
B5_REC(99);
B5_REC(100);
B5_REC(101);
B5_REC(102);
B5_REC(103);
B5_REC(104);
B5_REC(105);
B5_REC(106);
B5_REC(107);
B5_REC(108);
B5_REC(109);
B5_REC(110);
B5_REC(111);
B5_REC(112);
B5_REC(113);
B5_REC(114);
B5_REC(115);
B5_REC(116);
B5_REC(117);
B5_REC(118);
B5_REC(119);
B5_REC(120);
B5_REC(121);
B5_REC(122);
B5_REC(123);
B5_REC(124);
B5_REC(125);
B5_REC(126);
B5_REC(127);
B5_REC(128);
B5_REC(129);
B5_REC(130);
B5_REC(131);
B5_REC(132);
B5_REC(133);
B5_REC(134);
B5_REC(135);
B5_REC(136);
B5_REC(137);
B5_REC(138);
B5_REC(139);
B5_REC(140);
B5_REC(141);
B5_REC(142);
B5_REC(143);
B5_REC(144);
B5_REC(145);
B5_REC(146);
B5_REC(147);
B5_REC(148);
B5_REC(149);
B5_REC(150);
B5_REC(151);
B5_REC(152);
B5_REC(153);
B5_REC(154);
B5_REC(155);
B5_REC(156);
B5_REC(157);
B5_REC(158);
B5_REC(159);
B5_REC(160);
B5_REC(161);
B5_REC(162);
B5_REC(163);
B5_REC(164);
B5_REC(165);
B5_REC(166);
B5_REC(167);
B5_REC(168);
B5_REC(169);
B5_REC(170);
B5_REC(171);
B5_REC(172);
B5_REC(173);
B5_REC(174);
B5_REC(175);
B5_REC(176);
B5_REC(177);
B5_REC(178);
B5_REC(179);
B5_REC(180);
B5_REC(181);
B5_REC(182);
B5_REC(183);
B5_REC(184);
B5_REC(185);
B5_REC(186);
B5_REC(187);
B5_REC(188);
B5_REC(189);
B5_REC(190);
B5_REC(191);
B5_REC(192);
B5_REC(193);
B5_REC(194);
B5_REC(195);
B5_REC(196);
B5_REC(197);
B5_REC(198);
B5_REC(199);
B5_REC(200);
B5_REC(201);
B5_REC(202);
B5_REC(203);
B5_REC(204);
B5_REC(205);
B5_REC(206);
B5_REC(207);
B5_REC(208);
B5_REC(209);
B5_REC(210);
B5_REC(211);
B5_REC(212);
B5_REC(213);
B5_REC(214);
B5_REC(215);
B5_REC(216);
B5_REC(217);
B5_REC(218);
B5_REC(219);
B5_REC(220);
B5_REC(221);
B5_REC(222);
B5_REC(223);
B5_REC(224);
B5_REC(225);
B5_REC(226);
B5_REC(227);
B5_REC(228);
B5_REC(229);
B5_REC(230);
B5_REC(231);
B5_REC(232);
B5_REC(233);
B5_REC(234);
B5_REC(235);
B5_REC(236);
B5_REC(237);
B5_REC(238);
B5_REC(239);
B5_REC(240);
B5_REC(241);
B5_REC(242);
B5_REC(243);
B5_REC(244);
B5_REC(245);
B5_REC(246);
B5_REC(247);
B5_REC(248);
B5_REC(249);
B5_REC(250);
B5_REC(251);
B5_REC(252);
B5_REC(253);
B5_REC(254);
B5_REC(255);
B5_REC(256);
B5_REC(257);
B5_REC(258);
B5_REC(259);
B5_REC(260);
B5_REC(261);
B5_REC(262);
B5_REC(263);
B5_REC(264);
B5_REC(265);
B5_REC(266);
B5_REC(267);
B5_REC(268);
B5_REC(269);
B5_REC(270);
B5_REC(271);
B5_REC(272);
B5_REC(273);
B5_REC(274);
B5_REC(275);
B5_REC(276);
B5_REC(277);
B5_REC(278);
B5_REC(279);
B5_REC(280);
B5_REC(281);
B5_REC(282);
B5_REC(283);
B5_REC(284);
B5_REC(285);
B5_REC(286);
B5_REC(287);
B5_REC(288);
B5_REC(289);
B5_REC(290);
B5_REC(291);
B5_REC(292);
B5_REC(293);
B5_REC(294);
B5_REC(295);
B5_REC(296);
B5_REC(297);
B5_REC(298);
B5_REC(299);
B5_REC(300);
B5_REC(301);
B5_REC(302);
B5_REC(303);
B5_REC(304);
B5_REC(305);
B5_REC(306);
B5_REC(307);
B5_REC(308);
B5_REC(309);
B5_REC(310);
B5_REC(311);
B5_REC(312);
B5_REC(313);
B5_REC(314);
B5_REC(315);
B5_REC(316);
B5_REC(317);
B5_REC(318);
B5_REC(319);
B5_REC(320);
B5_REC(321);
B5_REC(322);
B5_REC(323);
B5_REC(324);
B5_REC(325);
B5_REC(326);
B5_REC(327);
B5_REC(328);
B5_REC(329);
B5_REC(330);
B5_REC(331);
B5_REC(332);
B5_REC(333);
B5_REC(334);
B5_REC(335);
B5_REC(336);
B5_REC(337);
B5_REC(338);
B5_REC(339);
B5_REC(340);
B5_REC(341);
B5_REC(342);
B5_REC(343);
B5_REC(344);
B5_REC(345);
B5_REC(346);
B5_REC(347);
B5_REC(348);
B5_REC(349);
B5_REC(350);
B5_REC(351);
B5_REC(352);
B5_REC(353);
B5_REC(354);
B5_REC(355);
B5_REC(356);
B5_REC(357);
B5_REC(358);
B5_REC(359);
B5_REC(360);
B5_REC(361);
B5_REC(362);
B5_REC(363);
B5_REC(364);
B5_REC(365);
B5_REC(366);
B5_REC(367);
B5_REC(368);
B5_REC(369);
B5_REC(370);
B5_REC(371);
B5_REC(372);
B5_REC(373);
B5_REC(374);
B5_REC(375);
B5_REC(376);
B5_REC(377);
B5_REC(378);
B5_REC(379);
B5_REC(380);
B5_REC(381);
B5_REC(382);
B5_REC(383);
B5_REC(384);
B5_REC(385);
B5_REC(386);
B5_REC(387);
B5_REC(388);
B5_REC(389);
B5_REC(390);
B5_REC(391);
B5_REC(392);
B5_REC(393);
B5_REC(394);
B5_REC(395);
B5_REC(396);
B5_REC(397);
B5_REC(398);
B5_REC(399);
B5_REC(400);
B5_REC(401);
B5_REC(402);
B5_REC(403);
B5_REC(404);
B5_REC(405);
B5_REC(406);
B5_REC(407);
B5_REC(408);
B5_REC(409);
B5_REC(410);
B5_REC(411);
B5_REC(412);
B5_REC(413);
B5_REC(414);
B5_REC(415);
B5_REC(416);
B5_REC(417);
B5_REC(418);
B5_REC(419);
B5_REC(420);
B5_REC(421);
B5_REC(422);
B5_REC(423);
B5_REC(424);
B5_REC(425);
B5_REC(426);
B5_REC(427);
B5_REC(428);
B5_REC(429);
B5_REC(430);
B5_REC(431);
B5_REC(432);
B5_REC(433);
B5_REC(434);
B5_REC(435);
B5_REC(436);
B5_REC(437);
B5_REC(438);
B5_REC(439);
B5_REC(440);
B5_REC(441);
B5_REC(442);
B5_REC(443);
B5_REC(444);
B5_REC(445);
B5_REC(446);
B5_REC(447);
B5_REC(448);
B5_REC(449);
B5_REC(450);
B5_REC(451);
B5_REC(452);
B5_REC(453);
B5_REC(454);
B5_REC(455);
B5_REC(456);
B5_REC(457);
B5_REC(458);
B5_REC(459);
B5_REC(460);
B5_REC(461);
B5_REC(462);
B5_REC(463);
B5_REC(464);
B5_REC(465);
B5_REC(466);
B5_REC(467);
B5_REC(468);
B5_REC(469);
B5_REC(470);
B5_REC(471);
B5_REC(472);
B5_REC(473);
B5_REC(474);
B5_REC(475);
B5_REC(476);
B5_REC(477);
B5_REC(478);
B5_REC(479);
B5_REC(480);
B5_REC(481);
B5_REC(482);
B5_REC(483);
B5_REC(484);
B5_REC(485);
B5_REC(486);
B5_REC(487);
B5_REC(488);
B5_REC(489);
B5_REC(490);
B5_REC(491);
B5_REC(492);
B5_REC(493);
B5_REC(494);
B5_REC(495);
B5_REC(496);
B5_REC(497);
B5_REC(498);
B5_REC(499);
B5_REC(500);
B5_REC(501);
B5_REC(502);
B5_REC(503);
B5_REC(504);
B5_REC(505);
B5_REC(506);
B5_REC(507);
B5_REC(508);
B5_REC(509);
B5_REC(510);
B5_REC(511);
B5_REC(512);
B5_REC(513);
B5_REC(514);
B5_REC(515);
B5_REC(516);
B5_REC(517);
B5_REC(518);
B5_REC(519);
B5_REC(520);
B5_REC(521);
B5_REC(522);
B5_REC(523);
B5_REC(524);
B5_REC(525);
B5_REC(526);
B5_REC(527);
B5_REC(528);
B5_REC(529);
B5_REC(530);
B5_REC(531);
B5_REC(532);
B5_REC(533);
B5_REC(534);
B5_REC(535);
B5_REC(536);
B5_REC(537);
B5_REC(538);
B5_REC(539);
B5_REC(540);
B5_REC(541);
B5_REC(542);
B5_REC(543);
B5_REC(544);
B5_REC(545);
B5_REC(546);
B5_REC(547);
B5_REC(548);
B5_REC(549);
B5_REC(550);
B5_REC(551);
B5_REC(552);
B5_REC(553);
B5_REC(554);
B5_REC(555);
B5_REC(556);
B5_REC(557);
B5_REC(558);
B5_REC(559);
B5_REC(560);
B5_REC(561);
B5_REC(562);
B5_REC(563);
B5_REC(564);
B5_REC(565);
B5_REC(566);
B5_REC(567);
B5_REC(568);
B5_REC(569);
B5_REC(570);
B5_REC(571);
B5_REC(572);
B5_REC(573);
B5_REC(574);
B5_REC(575);
B5_REC(576);
B5_REC(577);
B5_REC(578);
B5_REC(579);
B5_REC(580);
B5_REC(581);
B5_REC(582);
B5_REC(583);
B5_REC(584);
B5_REC(585);
B5_REC(586);
B5_REC(587);
B5_REC(588);
B5_REC(589);
B5_REC(590);
B5_REC(591);
B5_REC(592);
B5_REC(593);
B5_REC(594);
B5_REC(595);
B5_REC(596);
B5_REC(597);
B5_REC(598);
B5_REC(599);
B5_REC(600);
B5_REC(601);
B5_REC(602);
B5_REC(603);
B5_REC(604);
B5_REC(605);
B5_REC(606);
B5_REC(607);
B5_REC(608);
B5_REC(609);
B5_REC(610);
B5_REC(611);
B5_REC(612);
B5_REC(613);
B5_REC(614);
B5_REC(615);
B5_REC(616);
B5_REC(617);
B5_REC(618);
B5_REC(619);
B5_REC(620);
B5_REC(621);
B5_REC(622);
void* g_recFn[kNumSinks] = {
    (void*)&b5cm_rec_0,
    (void*)&b5cm_rec_1,
    (void*)&b5cm_rec_2,
    (void*)&b5cm_rec_3,
    (void*)&b5cm_rec_4,
    (void*)&b5cm_rec_5,
    (void*)&b5cm_rec_6,
    (void*)&b5cm_rec_7,
    (void*)&b5cm_rec_8,
    (void*)&b5cm_rec_9,
    (void*)&b5cm_rec_10,
    (void*)&b5cm_rec_11,
    (void*)&b5cm_rec_12,
    (void*)&b5cm_rec_13,
    (void*)&b5cm_rec_14,
    (void*)&b5cm_rec_15,
    (void*)&b5cm_rec_16,
    (void*)&b5cm_rec_17,
    (void*)&b5cm_rec_18,
    (void*)&b5cm_rec_19,
    (void*)&b5cm_rec_20,
    (void*)&b5cm_rec_21,
    (void*)&b5cm_rec_22,
    (void*)&b5cm_rec_23,
    (void*)&b5cm_rec_24,
    (void*)&b5cm_rec_25,
    (void*)&b5cm_rec_26,
    (void*)&b5cm_rec_27,
    (void*)&b5cm_rec_28,
    (void*)&b5cm_rec_29,
    (void*)&b5cm_rec_30,
    (void*)&b5cm_rec_31,
    (void*)&b5cm_rec_32,
    (void*)&b5cm_rec_33,
    (void*)&b5cm_rec_34,
    (void*)&b5cm_rec_35,
    (void*)&b5cm_rec_36,
    (void*)&b5cm_rec_37,
    (void*)&b5cm_rec_38,
    (void*)&b5cm_rec_39,
    (void*)&b5cm_rec_40,
    (void*)&b5cm_rec_41,
    (void*)&b5cm_rec_42,
    (void*)&b5cm_rec_43,
    (void*)&b5cm_rec_44,
    (void*)&b5cm_rec_45,
    (void*)&b5cm_rec_46,
    (void*)&b5cm_rec_47,
    (void*)&b5cm_rec_48,
    (void*)&b5cm_rec_49,
    (void*)&b5cm_rec_50,
    (void*)&b5cm_rec_51,
    (void*)&b5cm_rec_52,
    (void*)&b5cm_rec_53,
    (void*)&b5cm_rec_54,
    (void*)&b5cm_rec_55,
    (void*)&b5cm_rec_56,
    (void*)&b5cm_rec_57,
    (void*)&b5cm_rec_58,
    (void*)&b5cm_rec_59,
    (void*)&b5cm_rec_60,
    (void*)&b5cm_rec_61,
    (void*)&b5cm_rec_62,
    (void*)&b5cm_rec_63,
    (void*)&b5cm_rec_64,
    (void*)&b5cm_rec_65,
    (void*)&b5cm_rec_66,
    (void*)&b5cm_rec_67,
    (void*)&b5cm_rec_68,
    (void*)&b5cm_rec_69,
    (void*)&b5cm_rec_70,
    (void*)&b5cm_rec_71,
    (void*)&b5cm_rec_72,
    (void*)&b5cm_rec_73,
    (void*)&b5cm_rec_74,
    (void*)&b5cm_rec_75,
    (void*)&b5cm_rec_76,
    (void*)&b5cm_rec_77,
    (void*)&b5cm_rec_78,
    (void*)&b5cm_rec_79,
    (void*)&b5cm_rec_80,
    (void*)&b5cm_rec_81,
    (void*)&b5cm_rec_82,
    (void*)&b5cm_rec_83,
    (void*)&b5cm_rec_84,
    (void*)&b5cm_rec_85,
    (void*)&b5cm_rec_86,
    (void*)&b5cm_rec_87,
    (void*)&b5cm_rec_88,
    (void*)&b5cm_rec_89,
    (void*)&b5cm_rec_90,
    (void*)&b5cm_rec_91,
    (void*)&b5cm_rec_92,
    (void*)&b5cm_rec_93,
    (void*)&b5cm_rec_94,
    (void*)&b5cm_rec_95,
    (void*)&b5cm_rec_96,
    (void*)&b5cm_rec_97,
    (void*)&b5cm_rec_98,
    (void*)&b5cm_rec_99,
    (void*)&b5cm_rec_100,
    (void*)&b5cm_rec_101,
    (void*)&b5cm_rec_102,
    (void*)&b5cm_rec_103,
    (void*)&b5cm_rec_104,
    (void*)&b5cm_rec_105,
    (void*)&b5cm_rec_106,
    (void*)&b5cm_rec_107,
    (void*)&b5cm_rec_108,
    (void*)&b5cm_rec_109,
    (void*)&b5cm_rec_110,
    (void*)&b5cm_rec_111,
    (void*)&b5cm_rec_112,
    (void*)&b5cm_rec_113,
    (void*)&b5cm_rec_114,
    (void*)&b5cm_rec_115,
    (void*)&b5cm_rec_116,
    (void*)&b5cm_rec_117,
    (void*)&b5cm_rec_118,
    (void*)&b5cm_rec_119,
    (void*)&b5cm_rec_120,
    (void*)&b5cm_rec_121,
    (void*)&b5cm_rec_122,
    (void*)&b5cm_rec_123,
    (void*)&b5cm_rec_124,
    (void*)&b5cm_rec_125,
    (void*)&b5cm_rec_126,
    (void*)&b5cm_rec_127,
    (void*)&b5cm_rec_128,
    (void*)&b5cm_rec_129,
    (void*)&b5cm_rec_130,
    (void*)&b5cm_rec_131,
    (void*)&b5cm_rec_132,
    (void*)&b5cm_rec_133,
    (void*)&b5cm_rec_134,
    (void*)&b5cm_rec_135,
    (void*)&b5cm_rec_136,
    (void*)&b5cm_rec_137,
    (void*)&b5cm_rec_138,
    (void*)&b5cm_rec_139,
    (void*)&b5cm_rec_140,
    (void*)&b5cm_rec_141,
    (void*)&b5cm_rec_142,
    (void*)&b5cm_rec_143,
    (void*)&b5cm_rec_144,
    (void*)&b5cm_rec_145,
    (void*)&b5cm_rec_146,
    (void*)&b5cm_rec_147,
    (void*)&b5cm_rec_148,
    (void*)&b5cm_rec_149,
    (void*)&b5cm_rec_150,
    (void*)&b5cm_rec_151,
    (void*)&b5cm_rec_152,
    (void*)&b5cm_rec_153,
    (void*)&b5cm_rec_154,
    (void*)&b5cm_rec_155,
    (void*)&b5cm_rec_156,
    (void*)&b5cm_rec_157,
    (void*)&b5cm_rec_158,
    (void*)&b5cm_rec_159,
    (void*)&b5cm_rec_160,
    (void*)&b5cm_rec_161,
    (void*)&b5cm_rec_162,
    (void*)&b5cm_rec_163,
    (void*)&b5cm_rec_164,
    (void*)&b5cm_rec_165,
    (void*)&b5cm_rec_166,
    (void*)&b5cm_rec_167,
    (void*)&b5cm_rec_168,
    (void*)&b5cm_rec_169,
    (void*)&b5cm_rec_170,
    (void*)&b5cm_rec_171,
    (void*)&b5cm_rec_172,
    (void*)&b5cm_rec_173,
    (void*)&b5cm_rec_174,
    (void*)&b5cm_rec_175,
    (void*)&b5cm_rec_176,
    (void*)&b5cm_rec_177,
    (void*)&b5cm_rec_178,
    (void*)&b5cm_rec_179,
    (void*)&b5cm_rec_180,
    (void*)&b5cm_rec_181,
    (void*)&b5cm_rec_182,
    (void*)&b5cm_rec_183,
    (void*)&b5cm_rec_184,
    (void*)&b5cm_rec_185,
    (void*)&b5cm_rec_186,
    (void*)&b5cm_rec_187,
    (void*)&b5cm_rec_188,
    (void*)&b5cm_rec_189,
    (void*)&b5cm_rec_190,
    (void*)&b5cm_rec_191,
    (void*)&b5cm_rec_192,
    (void*)&b5cm_rec_193,
    (void*)&b5cm_rec_194,
    (void*)&b5cm_rec_195,
    (void*)&b5cm_rec_196,
    (void*)&b5cm_rec_197,
    (void*)&b5cm_rec_198,
    (void*)&b5cm_rec_199,
    (void*)&b5cm_rec_200,
    (void*)&b5cm_rec_201,
    (void*)&b5cm_rec_202,
    (void*)&b5cm_rec_203,
    (void*)&b5cm_rec_204,
    (void*)&b5cm_rec_205,
    (void*)&b5cm_rec_206,
    (void*)&b5cm_rec_207,
    (void*)&b5cm_rec_208,
    (void*)&b5cm_rec_209,
    (void*)&b5cm_rec_210,
    (void*)&b5cm_rec_211,
    (void*)&b5cm_rec_212,
    (void*)&b5cm_rec_213,
    (void*)&b5cm_rec_214,
    (void*)&b5cm_rec_215,
    (void*)&b5cm_rec_216,
    (void*)&b5cm_rec_217,
    (void*)&b5cm_rec_218,
    (void*)&b5cm_rec_219,
    (void*)&b5cm_rec_220,
    (void*)&b5cm_rec_221,
    (void*)&b5cm_rec_222,
    (void*)&b5cm_rec_223,
    (void*)&b5cm_rec_224,
    (void*)&b5cm_rec_225,
    (void*)&b5cm_rec_226,
    (void*)&b5cm_rec_227,
    (void*)&b5cm_rec_228,
    (void*)&b5cm_rec_229,
    (void*)&b5cm_rec_230,
    (void*)&b5cm_rec_231,
    (void*)&b5cm_rec_232,
    (void*)&b5cm_rec_233,
    (void*)&b5cm_rec_234,
    (void*)&b5cm_rec_235,
    (void*)&b5cm_rec_236,
    (void*)&b5cm_rec_237,
    (void*)&b5cm_rec_238,
    (void*)&b5cm_rec_239,
    (void*)&b5cm_rec_240,
    (void*)&b5cm_rec_241,
    (void*)&b5cm_rec_242,
    (void*)&b5cm_rec_243,
    (void*)&b5cm_rec_244,
    (void*)&b5cm_rec_245,
    (void*)&b5cm_rec_246,
    (void*)&b5cm_rec_247,
    (void*)&b5cm_rec_248,
    (void*)&b5cm_rec_249,
    (void*)&b5cm_rec_250,
    (void*)&b5cm_rec_251,
    (void*)&b5cm_rec_252,
    (void*)&b5cm_rec_253,
    (void*)&b5cm_rec_254,
    (void*)&b5cm_rec_255,
    (void*)&b5cm_rec_256,
    (void*)&b5cm_rec_257,
    (void*)&b5cm_rec_258,
    (void*)&b5cm_rec_259,
    (void*)&b5cm_rec_260,
    (void*)&b5cm_rec_261,
    (void*)&b5cm_rec_262,
    (void*)&b5cm_rec_263,
    (void*)&b5cm_rec_264,
    (void*)&b5cm_rec_265,
    (void*)&b5cm_rec_266,
    (void*)&b5cm_rec_267,
    (void*)&b5cm_rec_268,
    (void*)&b5cm_rec_269,
    (void*)&b5cm_rec_270,
    (void*)&b5cm_rec_271,
    (void*)&b5cm_rec_272,
    (void*)&b5cm_rec_273,
    (void*)&b5cm_rec_274,
    (void*)&b5cm_rec_275,
    (void*)&b5cm_rec_276,
    (void*)&b5cm_rec_277,
    (void*)&b5cm_rec_278,
    (void*)&b5cm_rec_279,
    (void*)&b5cm_rec_280,
    (void*)&b5cm_rec_281,
    (void*)&b5cm_rec_282,
    (void*)&b5cm_rec_283,
    (void*)&b5cm_rec_284,
    (void*)&b5cm_rec_285,
    (void*)&b5cm_rec_286,
    (void*)&b5cm_rec_287,
    (void*)&b5cm_rec_288,
    (void*)&b5cm_rec_289,
    (void*)&b5cm_rec_290,
    (void*)&b5cm_rec_291,
    (void*)&b5cm_rec_292,
    (void*)&b5cm_rec_293,
    (void*)&b5cm_rec_294,
    (void*)&b5cm_rec_295,
    (void*)&b5cm_rec_296,
    (void*)&b5cm_rec_297,
    (void*)&b5cm_rec_298,
    (void*)&b5cm_rec_299,
    (void*)&b5cm_rec_300,
    (void*)&b5cm_rec_301,
    (void*)&b5cm_rec_302,
    (void*)&b5cm_rec_303,
    (void*)&b5cm_rec_304,
    (void*)&b5cm_rec_305,
    (void*)&b5cm_rec_306,
    (void*)&b5cm_rec_307,
    (void*)&b5cm_rec_308,
    (void*)&b5cm_rec_309,
    (void*)&b5cm_rec_310,
    (void*)&b5cm_rec_311,
    (void*)&b5cm_rec_312,
    (void*)&b5cm_rec_313,
    (void*)&b5cm_rec_314,
    (void*)&b5cm_rec_315,
    (void*)&b5cm_rec_316,
    (void*)&b5cm_rec_317,
    (void*)&b5cm_rec_318,
    (void*)&b5cm_rec_319,
    (void*)&b5cm_rec_320,
    (void*)&b5cm_rec_321,
    (void*)&b5cm_rec_322,
    (void*)&b5cm_rec_323,
    (void*)&b5cm_rec_324,
    (void*)&b5cm_rec_325,
    (void*)&b5cm_rec_326,
    (void*)&b5cm_rec_327,
    (void*)&b5cm_rec_328,
    (void*)&b5cm_rec_329,
    (void*)&b5cm_rec_330,
    (void*)&b5cm_rec_331,
    (void*)&b5cm_rec_332,
    (void*)&b5cm_rec_333,
    (void*)&b5cm_rec_334,
    (void*)&b5cm_rec_335,
    (void*)&b5cm_rec_336,
    (void*)&b5cm_rec_337,
    (void*)&b5cm_rec_338,
    (void*)&b5cm_rec_339,
    (void*)&b5cm_rec_340,
    (void*)&b5cm_rec_341,
    (void*)&b5cm_rec_342,
    (void*)&b5cm_rec_343,
    (void*)&b5cm_rec_344,
    (void*)&b5cm_rec_345,
    (void*)&b5cm_rec_346,
    (void*)&b5cm_rec_347,
    (void*)&b5cm_rec_348,
    (void*)&b5cm_rec_349,
    (void*)&b5cm_rec_350,
    (void*)&b5cm_rec_351,
    (void*)&b5cm_rec_352,
    (void*)&b5cm_rec_353,
    (void*)&b5cm_rec_354,
    (void*)&b5cm_rec_355,
    (void*)&b5cm_rec_356,
    (void*)&b5cm_rec_357,
    (void*)&b5cm_rec_358,
    (void*)&b5cm_rec_359,
    (void*)&b5cm_rec_360,
    (void*)&b5cm_rec_361,
    (void*)&b5cm_rec_362,
    (void*)&b5cm_rec_363,
    (void*)&b5cm_rec_364,
    (void*)&b5cm_rec_365,
    (void*)&b5cm_rec_366,
    (void*)&b5cm_rec_367,
    (void*)&b5cm_rec_368,
    (void*)&b5cm_rec_369,
    (void*)&b5cm_rec_370,
    (void*)&b5cm_rec_371,
    (void*)&b5cm_rec_372,
    (void*)&b5cm_rec_373,
    (void*)&b5cm_rec_374,
    (void*)&b5cm_rec_375,
    (void*)&b5cm_rec_376,
    (void*)&b5cm_rec_377,
    (void*)&b5cm_rec_378,
    (void*)&b5cm_rec_379,
    (void*)&b5cm_rec_380,
    (void*)&b5cm_rec_381,
    (void*)&b5cm_rec_382,
    (void*)&b5cm_rec_383,
    (void*)&b5cm_rec_384,
    (void*)&b5cm_rec_385,
    (void*)&b5cm_rec_386,
    (void*)&b5cm_rec_387,
    (void*)&b5cm_rec_388,
    (void*)&b5cm_rec_389,
    (void*)&b5cm_rec_390,
    (void*)&b5cm_rec_391,
    (void*)&b5cm_rec_392,
    (void*)&b5cm_rec_393,
    (void*)&b5cm_rec_394,
    (void*)&b5cm_rec_395,
    (void*)&b5cm_rec_396,
    (void*)&b5cm_rec_397,
    (void*)&b5cm_rec_398,
    (void*)&b5cm_rec_399,
    (void*)&b5cm_rec_400,
    (void*)&b5cm_rec_401,
    (void*)&b5cm_rec_402,
    (void*)&b5cm_rec_403,
    (void*)&b5cm_rec_404,
    (void*)&b5cm_rec_405,
    (void*)&b5cm_rec_406,
    (void*)&b5cm_rec_407,
    (void*)&b5cm_rec_408,
    (void*)&b5cm_rec_409,
    (void*)&b5cm_rec_410,
    (void*)&b5cm_rec_411,
    (void*)&b5cm_rec_412,
    (void*)&b5cm_rec_413,
    (void*)&b5cm_rec_414,
    (void*)&b5cm_rec_415,
    (void*)&b5cm_rec_416,
    (void*)&b5cm_rec_417,
    (void*)&b5cm_rec_418,
    (void*)&b5cm_rec_419,
    (void*)&b5cm_rec_420,
    (void*)&b5cm_rec_421,
    (void*)&b5cm_rec_422,
    (void*)&b5cm_rec_423,
    (void*)&b5cm_rec_424,
    (void*)&b5cm_rec_425,
    (void*)&b5cm_rec_426,
    (void*)&b5cm_rec_427,
    (void*)&b5cm_rec_428,
    (void*)&b5cm_rec_429,
    (void*)&b5cm_rec_430,
    (void*)&b5cm_rec_431,
    (void*)&b5cm_rec_432,
    (void*)&b5cm_rec_433,
    (void*)&b5cm_rec_434,
    (void*)&b5cm_rec_435,
    (void*)&b5cm_rec_436,
    (void*)&b5cm_rec_437,
    (void*)&b5cm_rec_438,
    (void*)&b5cm_rec_439,
    (void*)&b5cm_rec_440,
    (void*)&b5cm_rec_441,
    (void*)&b5cm_rec_442,
    (void*)&b5cm_rec_443,
    (void*)&b5cm_rec_444,
    (void*)&b5cm_rec_445,
    (void*)&b5cm_rec_446,
    (void*)&b5cm_rec_447,
    (void*)&b5cm_rec_448,
    (void*)&b5cm_rec_449,
    (void*)&b5cm_rec_450,
    (void*)&b5cm_rec_451,
    (void*)&b5cm_rec_452,
    (void*)&b5cm_rec_453,
    (void*)&b5cm_rec_454,
    (void*)&b5cm_rec_455,
    (void*)&b5cm_rec_456,
    (void*)&b5cm_rec_457,
    (void*)&b5cm_rec_458,
    (void*)&b5cm_rec_459,
    (void*)&b5cm_rec_460,
    (void*)&b5cm_rec_461,
    (void*)&b5cm_rec_462,
    (void*)&b5cm_rec_463,
    (void*)&b5cm_rec_464,
    (void*)&b5cm_rec_465,
    (void*)&b5cm_rec_466,
    (void*)&b5cm_rec_467,
    (void*)&b5cm_rec_468,
    (void*)&b5cm_rec_469,
    (void*)&b5cm_rec_470,
    (void*)&b5cm_rec_471,
    (void*)&b5cm_rec_472,
    (void*)&b5cm_rec_473,
    (void*)&b5cm_rec_474,
    (void*)&b5cm_rec_475,
    (void*)&b5cm_rec_476,
    (void*)&b5cm_rec_477,
    (void*)&b5cm_rec_478,
    (void*)&b5cm_rec_479,
    (void*)&b5cm_rec_480,
    (void*)&b5cm_rec_481,
    (void*)&b5cm_rec_482,
    (void*)&b5cm_rec_483,
    (void*)&b5cm_rec_484,
    (void*)&b5cm_rec_485,
    (void*)&b5cm_rec_486,
    (void*)&b5cm_rec_487,
    (void*)&b5cm_rec_488,
    (void*)&b5cm_rec_489,
    (void*)&b5cm_rec_490,
    (void*)&b5cm_rec_491,
    (void*)&b5cm_rec_492,
    (void*)&b5cm_rec_493,
    (void*)&b5cm_rec_494,
    (void*)&b5cm_rec_495,
    (void*)&b5cm_rec_496,
    (void*)&b5cm_rec_497,
    (void*)&b5cm_rec_498,
    (void*)&b5cm_rec_499,
    (void*)&b5cm_rec_500,
    (void*)&b5cm_rec_501,
    (void*)&b5cm_rec_502,
    (void*)&b5cm_rec_503,
    (void*)&b5cm_rec_504,
    (void*)&b5cm_rec_505,
    (void*)&b5cm_rec_506,
    (void*)&b5cm_rec_507,
    (void*)&b5cm_rec_508,
    (void*)&b5cm_rec_509,
    (void*)&b5cm_rec_510,
    (void*)&b5cm_rec_511,
    (void*)&b5cm_rec_512,
    (void*)&b5cm_rec_513,
    (void*)&b5cm_rec_514,
    (void*)&b5cm_rec_515,
    (void*)&b5cm_rec_516,
    (void*)&b5cm_rec_517,
    (void*)&b5cm_rec_518,
    (void*)&b5cm_rec_519,
    (void*)&b5cm_rec_520,
    (void*)&b5cm_rec_521,
    (void*)&b5cm_rec_522,
    (void*)&b5cm_rec_523,
    (void*)&b5cm_rec_524,
    (void*)&b5cm_rec_525,
    (void*)&b5cm_rec_526,
    (void*)&b5cm_rec_527,
    (void*)&b5cm_rec_528,
    (void*)&b5cm_rec_529,
    (void*)&b5cm_rec_530,
    (void*)&b5cm_rec_531,
    (void*)&b5cm_rec_532,
    (void*)&b5cm_rec_533,
    (void*)&b5cm_rec_534,
    (void*)&b5cm_rec_535,
    (void*)&b5cm_rec_536,
    (void*)&b5cm_rec_537,
    (void*)&b5cm_rec_538,
    (void*)&b5cm_rec_539,
    (void*)&b5cm_rec_540,
    (void*)&b5cm_rec_541,
    (void*)&b5cm_rec_542,
    (void*)&b5cm_rec_543,
    (void*)&b5cm_rec_544,
    (void*)&b5cm_rec_545,
    (void*)&b5cm_rec_546,
    (void*)&b5cm_rec_547,
    (void*)&b5cm_rec_548,
    (void*)&b5cm_rec_549,
    (void*)&b5cm_rec_550,
    (void*)&b5cm_rec_551,
    (void*)&b5cm_rec_552,
    (void*)&b5cm_rec_553,
    (void*)&b5cm_rec_554,
    (void*)&b5cm_rec_555,
    (void*)&b5cm_rec_556,
    (void*)&b5cm_rec_557,
    (void*)&b5cm_rec_558,
    (void*)&b5cm_rec_559,
    (void*)&b5cm_rec_560,
    (void*)&b5cm_rec_561,
    (void*)&b5cm_rec_562,
    (void*)&b5cm_rec_563,
    (void*)&b5cm_rec_564,
    (void*)&b5cm_rec_565,
    (void*)&b5cm_rec_566,
    (void*)&b5cm_rec_567,
    (void*)&b5cm_rec_568,
    (void*)&b5cm_rec_569,
    (void*)&b5cm_rec_570,
    (void*)&b5cm_rec_571,
    (void*)&b5cm_rec_572,
    (void*)&b5cm_rec_573,
    (void*)&b5cm_rec_574,
    (void*)&b5cm_rec_575,
    (void*)&b5cm_rec_576,
    (void*)&b5cm_rec_577,
    (void*)&b5cm_rec_578,
    (void*)&b5cm_rec_579,
    (void*)&b5cm_rec_580,
    (void*)&b5cm_rec_581,
    (void*)&b5cm_rec_582,
    (void*)&b5cm_rec_583,
    (void*)&b5cm_rec_584,
    (void*)&b5cm_rec_585,
    (void*)&b5cm_rec_586,
    (void*)&b5cm_rec_587,
    (void*)&b5cm_rec_588,
    (void*)&b5cm_rec_589,
    (void*)&b5cm_rec_590,
    (void*)&b5cm_rec_591,
    (void*)&b5cm_rec_592,
    (void*)&b5cm_rec_593,
    (void*)&b5cm_rec_594,
    (void*)&b5cm_rec_595,
    (void*)&b5cm_rec_596,
    (void*)&b5cm_rec_597,
    (void*)&b5cm_rec_598,
    (void*)&b5cm_rec_599,
    (void*)&b5cm_rec_600,
    (void*)&b5cm_rec_601,
    (void*)&b5cm_rec_602,
    (void*)&b5cm_rec_603,
    (void*)&b5cm_rec_604,
    (void*)&b5cm_rec_605,
    (void*)&b5cm_rec_606,
    (void*)&b5cm_rec_607,
    (void*)&b5cm_rec_608,
    (void*)&b5cm_rec_609,
    (void*)&b5cm_rec_610,
    (void*)&b5cm_rec_611,
    (void*)&b5cm_rec_612,
    (void*)&b5cm_rec_613,
    (void*)&b5cm_rec_614,
    (void*)&b5cm_rec_615,
    (void*)&b5cm_rec_616,
    (void*)&b5cm_rec_617,
    (void*)&b5cm_rec_618,
    (void*)&b5cm_rec_619,
    (void*)&b5cm_rec_620,
    (void*)&b5cm_rec_621,
    (void*)&b5cm_rec_622,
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
        else if (c == 'R') {
            // batch45: CRect* (CEntity::Add slot3): dulu
            // tak dirender sama sekali -> want rect(
            // selalu missing walau Add jalan (batch44).
            const float* r =
                (const float*)(uintptr_t)xs[xi++];
            line += r ? "rect(" + fbits(r[0]) + "," +
                            fbits(r[1]) + "," + fbits(r[2]) +
                            "," + fbits(r[3]) + ")"
                      : "null";
        }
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
    uint32_t fb[4];
    float fv[4] = {preset.vec[0], preset.vec[1], preset.vec[2],
                   preset.f};
    for (int k = 0; k < 4; ++k) std::memcpy(&fb[k], &fv[k], 4);
    asm volatile("fmov s0, %w1\n fmov s1, %w2\n fmov s2, %w3\n"
                 " fmov s3, %w4"
                 : "+r"(ret)
                 : "r"(fb[0]), "r"(fb[1]), "r"(fb[2]), "r"(fb[3]));
    return ret;
}
template <int... Is>
void initVtableImpl(std::integer_sequence<int, Is...>) {
    ((g_vtbl[Is] = (void*)&virtStub<Is>), ...);
}
void initVtable() {
    initVtableImpl(std::make_integer_sequence<int, 64>{});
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
    g_origBase = base;
    g_revBase = dsoBase(claims[0].fn[1]);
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
    gptr("Scene", 0, 4);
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
    gptr("_ZN6CWorld7PlayersE", 0, 19);
    gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 8, 10.0f);
    std::memset(fab(18), 0, 0x100);
    setPtr(18, 0, -1); setPtr(18, 8, 18); setPtr(18, 0x10, 18);
    gptr("_ZN18CVisibilityPlugins17m_alphaEntityListE", 0, 18);
    gptr("_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE", 0, 18);
    poolSeed("_ZN6CPools11ms_pPedPoolE", 11, 12, 13, 0);
    poolSeed("_ZN6CPools15ms_pVehiclePoolE", 11, 12, 13, 0);
    poolSeed("_ZN6CPools14ms_pObjectPoolE", 11, 12, 13, 0);
    // pad fab14, generic fab22 with vtable + matrix head
    std::memset(fab(14), 0, 0x400); seedVptr(fab(14));
    std::memset(fab(22), 0, 0x2000); seedVptr(fab(22));
    setMat(22, 0x20, 0, 0, 0);
    setPtr(22, 0x18, 9);
    nodeSeed(7, 1); nodeSeed(8, 2);
    sectorList(60, 60, 0, 7); sectorList(60, 60, 4, 8);
    sectorList(60, 60, 2, 7); sectorList(60, 60, 3, 8);
    for (int i = 0; i < 64; ++i) {
        g_virtSpec[i] = "p";
        Preset q; q.fab = 22; g_virtPreset[i] = {q};
    }
    pFab("_Z13FindPlayerPedi", {{15, 0}});
    pFab("_Z17FindPlayerVehicleib", {{16, 0}});
    pFab("_ZN4CPad6GetPadEi", {{14, 0}});
    pInt("rand", {12345, 23456, 34567, 45678});
    pInt("_Z9OS_TimeMSv", {1000, 1010, 1020, 1030, 1040, 1050});
    pFloat("_ZN6CStats12GetStatValueEi", {100.0f});
    pInt("_ZN10CGameLogic20IsCoopGameGoingOnEv", {0});
    g_lines = {"1 400 modela modela 100 0", "2 401 modelb modelb 100 0",
               "end", "1 1.0 2.0 3.0", "end", "0"};
    g_scanCoords = {{60, 60}};
}
} // namespace b5cm

using namespace b5cm;

struct Vec3 { float x, y, z; };

// ------------------------------------------------------------ entity
DT_TEST(batch5_coremath, batch5_coremath_entity,
        "_ZN7CEntity13SetModelIndexEj",
        "_ZN7CEntity13UpdateRpHAnimEv",
        "_ZN7CEntity23PreRenderForGlassWindowEv",
        "_ZN7CEntity3AddEv") {
    static Claim claims[] = {
        {"_ZN7CEntity13SetModelIndexEj", 0x4CA790},
        {"_ZN7CEntity13UpdateRpHAnimEv", 0x4CBB00},
        {"_ZN7CEntity23PreRenderForGlassWindowEv", 0x4CCBF0},
        {"_ZN7CEntity3AddEv", 0x4CD574},
    };
    static const int sinkIds[] = {86,608,609,610,611};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 4, patches, grestore, sinkIds,
                   5, "entity")) return;
    auto invoke = [](const std::vector<void*>& f, unsigned idx) {
        std::string rets;
        callClaimVoid("CEntity::SetModelIndex", f[0],
            [&](void* fn){ reinterpret_cast<void (*)(void*, unsigned)>(fn)((void*)fab(1), idx); });
        callClaimVoid("CEntity::UpdateRpHAnim", f[1],
            [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)fab(1)); });
        callClaimVoid("CEntity::PreRenderForGlassWindow", f[2],
            [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)fab(1)); });
        callClaimVoid("CEntity::Add", f[3],
            [&](void* fn){ reinterpret_cast<void (*)(void*)>(fn)((void*)fab(1)); });
        return rets;
    };
    auto seedVirt = [](float a, float b, float cc, float d) {
        g_virtSpec[7] = "pi";   // SetModelIndexNoCreate(this, index)
        g_virtSpec[8] = "p";    // CreateRwObject(this)
        g_virtSpec[10] = "p";   // GetBoundRect(this) -> CRect s0-s3
        g_virtSpec[3] = "pR";   // Add(this, &rect)
        Preset q; q.vec[0] = a; q.vec[1] = b; q.vec[2] = cc; q.f = d;
        g_virtPreset[10] = {q};
    };
    std::vector<Script> s0 = {{"entity utama",
        [=] { commonSeed(); seedVirt(-10.0f, 20.0f, 30.0f, -40.0f);
              // batch46 seed: batch45 RpSkinGeometryGetSkin
              // + RpHAnimHierarchyUpdateMatrices tak pernah
              // terpanggil di orig (want-missing tanpa
              // actual) walau GetFirstAtomic(F4 cocok:
              // gerbang tipe RwObject belum di-seed
              // (commonSeed fab4 memset 0 = tipe 0, fab22
              // generik bervptr). Seed clump fab4 tipe 2
              // + atomic khusus fab23 tipe 1 geometry
              // fab6 di +0x30 (AtomicGeometry rev).
              at<uint8_t>(fab(4), 0) = 2;
              std::memset(fab(23), 0, 0x100);
              at<uint8_t>(fab(23), 0) = 1;
              setPtr(23, 0x30, 6);
              pFab("_Z14GetFirstAtomicP7RpClump", {{23, 0}});
              pFab("RpSkinGeometryGetSkin", {{7, 0}});
              pFab("_Z29GetAnimHierarchyFromSkinClumpP7RpClump", {{8, 0}}); },
        [=](const std::vector<void*>& f) { return invoke(f, 401); },
        {"CALL CEntity::SetModelIndex", "VIRT@56[sink](F1+0,401",
         "VIRT@64[sink](F1", "GetFirstAtomic[sink](F4",
         "RpSkinGeometryGetSkin[sink](F6",
         "RpHAnimHierarchyUpdateMatrices[sink](F8",
         "CGlass::AskForObjectToBeRenderedInGlass[sink](F1",
         "VIRT@80[sink](F1", "VIRT@24[sink](F1+0,rect("},
        {}}};
    runScripts(c, claims, 4, s0, "entity");
    std::vector<Script> s1 = {{"entity varian kaca+atomic null",
        [=] { commonSeed(); seedVirt(1.5f, -2.5f, 3.5f, -4.5f);
              modelSeed(5, 0x2800, 255, 100.0f, 6);
              pNull("_Z14GetFirstAtomicP7RpClump"); },
        [=](const std::vector<void*>& f) { return invoke(f, 402); },
        {"VIRT@56[sink](F1+0,402", "GetFirstAtomic[sink](F4+0,ret=null)",
         "VIRT@24[sink](F1+0,rect("},
        {"CGlass::AskForObjectToBeRenderedInGlass[sink]",
         "RpHAnimHierarchyUpdateMatrices[sink]",
         "RpSkinGeometryGetSkin[sink]"}}};
    runScripts(c, claims, 4, s1, "entity");
    std::vector<Script> s2 = {{"entity mutasi+reentransi",
        [=] { commonSeed(); seedVirt(-10.0f, 20.0f, 30.0f, -40.0f);
              // batch46 seed: batch45 RpSkinGeometryGetSkin
              // + RpHAnimHierarchyUpdateMatrices tak pernah
              // terpanggil di orig (want-missing tanpa
              // actual) walau GetFirstAtomic(F4 cocok:
              // gerbang tipe RwObject belum di-seed
              // (commonSeed fab4 memset 0 = tipe 0, fab22
              // generik bervptr). Seed clump fab4 tipe 2
              // + atomic khusus fab23 tipe 1 geometry
              // fab6 di +0x30 (AtomicGeometry rev).
              at<uint8_t>(fab(4), 0) = 2;
              std::memset(fab(23), 0, 0x100);
              at<uint8_t>(fab(23), 0) = 1;
              setPtr(23, 0x30, 6);
              pFab("_Z14GetFirstAtomicP7RpClump", {{23, 0}});
              pFab("RpSkinGeometryGetSkin", {{7, 0}});
              pFab("_Z29GetAnimHierarchyFromSkinClumpP7RpClump", {{8, 0}});
              g_hookLabel = "_Z14GetFirstAtomicP7RpClump";
              g_hookAt = 1;
              g_hook = [] { at<uint8_t>(fab(1), 0x59) = 0x5A;
                            if (!g_curFns.empty())
                                callClaimVoid("reentransi", g_curFns[0],
                                    [](void* fn){ reinterpret_cast<void (*)(void*, unsigned)>(fn)((void*)fab(2), 403u); }); }; },
        [=](const std::vector<void*>& f) { return invoke(f, 401); },
        {"CALL CEntity::SetModelIndex", "mutasi/reentransi@GetFirstAtomic",
         "VIRT@56[sink](F2+0,403", "VIRT@24[sink](F1+0,rect("},
        {}}};
    runScripts(c, claims, 4, s2, "entity");
}

// ------------------------------------------------------------ fileplugin
DT_TEST(batch5_coremath, batch5_coremath_fileplugin,
        "_ZN8CFileMgr9CloseFileEy",
        "_Z12PluginAttachv",
        "_ZN11CFileLoader18AddTexDictionariesEP15RwTexDictionaryS1_") {
    static Claim claims[] = {
        {"_ZN8CFileMgr9CloseFileEy", 0x4D2F4C},
        {"_Z12PluginAttachv", 0x4D80A0},
        {"_ZN11CFileLoader18AddTexDictionariesEP15RwTexDictionaryS1_", 0x5522C0},
    };
    static const int sinkIds[] = {0,35,51,52,53,59,60,62,65,74,87,204,233,264,285,511,566,612};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 3, patches, grestore, sinkIds,
                   18, "fileplugin")) return;
    static const char* kPluginSinks[] = {
        "_Z19RpWorldPluginAttachv", "RpSkinPluginAttach",
        "_Z16RtAnimInitializev", "_Z19RpHAnimPluginAttachv",
        "_Z20NodeNamePluginAttachv",
        "_ZN18CVisibilityPlugins12PluginAttachEv",
        "_Z23RpAnimBlendPluginAttachv",
        "_ZN9CTxdStore12PluginAttachEv",
        "_Z19RpMatFXPluginAttachv", "_Z20RpUVAnimPluginAttachv",
        "_ZN23CCustomBuildingRenderer12PluginAttachEv",
        "_ZN14CCarFXRenderer15RegisterPluginsEv",
        "_Z21BreakablePluginAttachv",
        "_ZN16CCollisionPlugin12PluginAttachEv",
        "_ZN9C2dEffect12PluginAttachEv",
        "_Z20PipelinePluginAttachv"};
    auto seedPlugins = [](const char* failAt) {
        for (const char* s : kPluginSinks)
            pInt(s, {failAt && std::strcmp(s, failAt) == 0 ? 0 : 1});
    };
    auto invoke = [](const std::vector<void*>& f, int dst, int src) {
        std::string rets;
        rets += num(callClaim<int (*)(unsigned long long)>(
            "CFileMgr::CloseFile", f[0],
            (unsigned long long)(uintptr_t)fab(3))) + ",";
        rets += num(callClaim<int (*)()>("PluginAttach", f[1]) ? 1 : 0) + ",";
        callClaimVoid("CFileLoader::AddTexDictionaries", f[2],
            [&](void* fn){ reinterpret_cast<void (*)(void*, void*)>(fn)((void*)fab(dst), (void*)fab(src)); });
        return rets;
    };
    std::vector<Script> s0 = {{"fileplugin utama",
        [=] { commonSeed(); seedPlugins(nullptr);
              pInt("_Z12OS_FileClosePv", {0}); },
        [=](const std::vector<void*>& f) { return invoke(f, 3, 4); },
        {"CALL CFileMgr::CloseFile", "OS_FileClose[sink](F3+0,ret=0)",
         "CALL PluginAttach", "PipelinePluginAttach[sink](",
         "RwTexDictionaryForAllTextures[sink](F4+0,cb:MoveTexturesCB,F3+0"},
        {}}};
    runScripts(c, claims, 3, s0, "fileplugin");
    std::vector<Script> s1 = {{"fileplugin varian gagal txd",
        [=] { commonSeed(); seedPlugins("_ZN9CTxdStore12PluginAttachEv");
              pInt("_Z12OS_FileClosePv", {5}); },
        [=](const std::vector<void*>& f) { return invoke(f, 4, 3); },
        {"OS_FileClose[sink](F3+0,ret=5)",
         "RwTexDictionaryForAllTextures[sink](F3+0,cb:MoveTexturesCB,F4+0"},
        {"PipelinePluginAttach[sink]", "RpMatFXPluginAttach[sink]"}}};
    runScripts(c, claims, 3, s1, "fileplugin");
    std::vector<Script> s2 = {{"fileplugin mutasi+reentransi",
        [=] { commonSeed(); seedPlugins(nullptr);
              pInt("_Z12OS_FileClosePv", {0, 0});
              g_hookLabel = "_Z19RpWorldPluginAttachv";
              g_hookAt = 1;
              g_hook = [] { at<uint8_t>(fab(3), 0x40) = 0x5A;
                            if (!g_curFns.empty())
                                callClaimVoid("reentransi", g_curFns[0],
                                    [](void* fn){ reinterpret_cast<int (*)(unsigned long long)>(fn)((unsigned long long)(uintptr_t)fab(4)); }); }; },
        [=](const std::vector<void*>& f) { return invoke(f, 3, 4); },
        {"CALL PluginAttach", "mutasi/reentransi@RpWorldPluginAttach",
         "OS_FileClose[sink](F4", "PipelinePluginAttach[sink]("},
        {}}};
    runScripts(c, claims, 3, s2, "fileplugin");
}

// ------------------------------------------------------------ maininit
DT_TEST(batch5_coremath, batch5_coremath_maininit,
        "_Z19DoRWStuffEndOfFrameb",
        "_Z7TheGamev",
        "_Z11RenderMenusv",
        "_Z14InitialiseGamev",
        "_ZN19CDecisionMakerTypes16LoadEventIndicesEPiPKc") {
    static Claim claims[] = {
        {"_Z19DoRWStuffEndOfFrameb", 0x4D8058},
        {"_Z7TheGamev", 0x4D85CC},
        {"_Z11RenderMenusv", 0x4D8ABC},
        {"_Z14InitialiseGamev", 0x4D93F4},
        {"_ZN19CDecisionMakerTypes16LoadEventIndicesEPiPKc", 0x560BA4},
    };
    static const int sinkIds[] = {31,45,48,68,78,149,209,386,482,483,484,486,613,614,615,617,618};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 5, patches, grestore, sinkIds,
                   17, "maininit")) return;
    auto invoke = [](const std::vector<void*>& f, bool noSwap) {
        std::string rets;
        callClaimVoid("DoRWStuffEndOfFrame", f[0],
            [&](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(noSwap); });
        callClaimVoid("TheGame", f[1],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        callClaimVoid("RenderMenus", f[2],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        callClaimVoid("InitialiseGame", f[3],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        callClaimVoid("CDecisionMakerTypes::LoadEventIndices", f[4],
            [&](void* fn){ reinterpret_cast<void (*)(void*, int*, const char*)>(fn)((void*)fab(22), (int*)fab(3), "PedEvent.txt"); });
        return rets;
    };
    std::vector<Script> s0 = {{"maininit utama",
        [] { commonSeed(); gptr("Scene", 8, 4);
             gw<int32_t>("gMobileMenu", 0x24, 1);
             gw<uint8_t>("gMobileMenu", 0x6D, 1);
             pInt("_Z21emu_IsAltRenderTargetv", {1});
             pInt("_ZN8CFileMgr8OpenFileEPKcS1_", {77});
             g_lines = {"EVENT_A 3", "EVENT_B 5", "\n", "EVENT_C 3"}; },
        [=](const std::vector<void*>& f) { return invoke(f, false); },
        {"CALL DoRWStuffEndOfFrame", "RsCameraShowRaster[sink](F4",
         "CTimer::Initialise[sink](", "CGame::Initialise[sink](\"DATA",
         "CLoadingScreen::SetLoadingBarMsg[sink](\"Starting Game\",null",
         "CLoadingScreen::NewChunkLoaded[sink](",
         "emu_FlushAltRenderTarget[sink](", "MobileMenu::Render[sink](",
         "ProcessShaderCache[sink](", "CAudioEngine::Restart[sink](",
         "CFileMgr::SetDir[sink](\"data", "CFileMgr::OpenFile[sink](\"PedEvent.txt\",\"r\"",
         "CFileMgr::CloseFile[sink](77"},
        {}}};
    runScripts(c, claims, 5, s0, "maininit");
    std::vector<Script> s1 = {{"maininit varian noswap+menu mati",
        [] { commonSeed(); gptr("Scene", 8, 4);
             pInt("_Z21emu_IsAltRenderTargetv", {0});
             pInt("_ZN8CFileMgr8OpenFileEPKcS1_", {78});
             g_lines = {"X 0", "Y 95"}; },
        [=](const std::vector<void*>& f) { return invoke(f, true); },
        {"CALL TheGame", "CALL InitialiseGame",
         "CFileMgr::CloseFile[sink](78"},
        {"RsCameraShowRaster[sink]", "MobileMenu::Render[sink]",
         "emu_FlushAltRenderTarget[sink]"}}};
    runScripts(c, claims, 5, s1, "maininit");
    std::vector<Script> s2 = {{"maininit mutasi+reentransi",
        [] { commonSeed(); gptr("Scene", 8, 4);
             gw<int32_t>("gMobileMenu", 0x24, 1);
             gw<uint8_t>("gMobileMenu", 0x6D, 1);
             pInt("_Z21emu_IsAltRenderTargetv", {1});
             pInt("_ZN8CFileMgr8OpenFileEPKcS1_", {77});
             g_lines = {"EVENT_A 3", "EVENT_B 5", "\n", "EVENT_C 3"};
             g_hookLabel = "_ZN5CGame10InitialiseEPKc";
             g_hookAt = 1;
             g_hook = [] { at<uint8_t>(fab(3), 0x200) = 0x5A;
                           if (!g_curFns.empty())
                               callClaimVoid("reentransi", g_curFns[0],
                                   [](void* fn){ reinterpret_cast<void (*)(bool)>(fn)(true); }); }; },
        [=](const std::vector<void*>& f) { return invoke(f, false); },
        {"CALL DoRWStuffEndOfFrame", "mutasi/reentransi@CGame::Initialise",
         "MobileMenu::Render[sink](", "CFileMgr::CloseFile[sink](77"},
        {}}};
    runScripts(c, claims, 5, s2, "maininit");
}

// ------------------------------------------------------------ render2d
DT_TEST(batch5_coremath, batch5_coremath_render2d,
        "_Z13Render2dStuffv",
        "_ZN9CRenderer22RenderFadingInEntitiesEv",
        "_ZN9CRenderer32RenderFadingInUnderwaterEntitiesEv") {
    static Claim claims[] = {
        {"_Z13Render2dStuffv", 0x4D8994},
        {"_ZN9CRenderer22RenderFadingInEntitiesEv", 0x4F506C},
        {"_ZN9CRenderer32RenderFadingInUnderwaterEntitiesEv", 0x4F50A8},
    };
    static const int sinkIds[] = {12,14,37,68,78,129,131,134,179,211,230,304,367,431,437,488,500,533,549,619,620,621,622};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 3, patches, grestore, sinkIds,
                   23, "render2d")) return;
    auto invoke = [](const std::vector<void*>& f) {
        std::string rets;
        callClaimVoid("Render2dStuff", f[0],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        callClaimVoid("CRenderer::RenderFadingInEntities", f[1],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        callClaimVoid("CRenderer::RenderFadingInUnderwaterEntities", f[2],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        return rets;
    };
    std::vector<Script> s0 = {{"render2d utama",
        [] { commonSeed();
             // batch46 seed: batch45 orig
             // DisplayTargettingDebug(null), want F15:
             // Players array inline stride 0x1D8 pPed+0
             // (World.h), commonSeed menulis ptr fab19 di
             // Players+0 sehingga pPed bukan F15. Seed
             // kedua slot pPed=F15 + PlayerInFocus=0 di
             // script ini saja (commonSeed dipakai case
             // lulus lain, jangan diubah global).
             gptr("_ZN6CWorld7PlayersE", 0, 15);
             gptr("_ZN6CWorld7PlayersE", 0x1D8, 15);
             gw<uint8_t>("_ZN6CWorld13PlayerInFocusE", 0, 0);
             gw<uint8_t>("TheCamera", 0x43, 1);
             gw<uint8_t>("_ZN10CPlayerPed16bDebugTargettingE", 0, 1);
             pInt("_Z21emu_IsAltRenderTargetv", {1}); },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL Render2dStuff", "emu_FlushAltRenderTarget[sink](",
         "RwRenderStateSet[sink](int6", "CPopCycle::Display[sink](",
         "CCamera::DrawBordersForWideScreen[sink](",
         "CAudioEngine::DisplayRadioStationName[sink](",
         "CHud::Draw[sink](", "CPlayerPed::DisplayTargettingDebug[sink](F15",
         "DeActivateDirectional[sink](", "SetAmbientColours[sink](",
         "CVisibilityPlugins::RenderFadingEntities[sink](",
         "CVisibilityPlugins::RenderFadingUnderwaterEntities[sink]("},
        {"CPlayerPed::HandleTapToTarget[sink]"}}};
    runScripts(c, claims, 3, s0, "render2d");
    std::vector<Script> s1 = {{"render2d varian tap",
        [] { commonSeed();
             gptr("_ZN6CWorld7PlayersE", 0, 15);
             gptr("_ZN6CWorld7PlayersE", 0x1D8, 15);
             gw<uint8_t>("_ZN6CWorld13PlayerInFocusE", 0, 0);
             gw<uint8_t>("_ZN10CPlayerPed17bDebugTapToTargetE", 0, 1);
             pInt("_Z21emu_IsAltRenderTargetv", {0}); },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL Render2dStuff", "CPlayerPed::HandleTapToTarget[sink](F15",
         "CVisibilityPlugins::RenderFadingUnderwaterEntities[sink]("},
        {"emu_FlushAltRenderTarget[sink]",
         "CCamera::DrawBordersForWideScreen[sink]",
         "CPlayerPed::DisplayTargettingDebug[sink]"}}};
    runScripts(c, claims, 3, s1, "render2d");
    std::vector<Script> s2 = {{"render2d mutasi+reentransi",
        [] { commonSeed();
             gw<uint8_t>("TheCamera", 0x43, 1);
             pInt("_Z21emu_IsAltRenderTargetv", {1});
             g_hookLabel = "_ZN4CHud4DrawEv";
             g_hookAt = 1;
             g_hook = [] { at<uint8_t>(fab(1), 0x59) = 0x5A;
                           if (g_curFns.size() > 2)
                               callClaimVoid("reentransi", g_curFns[2],
                                   [](void* fn){ reinterpret_cast<void (*)()>(fn)(); }); }; },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL Render2dStuff", "mutasi/reentransi@CHud::Draw",
         "CVisibilityPlugins::RenderFadingEntities[sink]("},
        {}}};
    runScripts(c, claims, 3, s2, "render2d");
}

// ------------------------------------------------------------ pump
DT_TEST(batch5_coremath, batch5_coremath_pump,
        "_Z16Pump_SwapBuffersv") {
    static Claim claims[] = {
        {"_Z16Pump_SwapBuffersv", 0x4D926C},
    };
    static const int sinkIds[] = {1,8,12,14,18,22,27,31,37,42,45,47,48,55,56,68,69,72,75,76,77,78,83,85,91,129,131,133,134,135,148,149,167,168,179,184,188,190,193,194,196,197,203,211,217,218,229,230,231,258,259,265,266,267,279,298,300,302,304,338,353,356,358,359,360,362,363,364,365,366,367,368,369,370,371,372,373,377,378,379,380,381,384,386,389,390,403,414,421,422,423,424,427,428,431,432,433,434,435,437,455,477,478,479,480,481,488,493,494,495,496,500,502,503,504,509,533,548,549,550,551,552,554,555,556,557,558,560,572,588};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 1, patches, grestore, sinkIds,
                   130, "pump")) return;
    auto invoke = [](const std::vector<void*>& f) {
        std::string rets;
        callClaimVoid("Pump_SwapBuffers", f[0],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        return rets;
    };
    auto seedPump = [](uint8_t fade, int32_t rw) {
        commonSeed(); gptr("Scene", 8, 4);
        gw<uint8_t>("_ZN5CDraw9FadeValueE", 0, fade);
        gw<int32_t>("RwInitialized", 0, rw);
        gw<int32_t>("gMobileMenu", 0x24, 1);
        gw<int32_t>("RsGlobal", 0x08, 1280);
        gw<int32_t>("RsGlobal", 0x0C, 720);
        gw<float>("_ZN5CDraw7ms_fFOVE", 0, 70.0f);
        gw<float>("_ZN5CDraw15ms_fAspectRatioE", 0, 1.7777778f);
        pInt("_Z17OS_ScreenGetWidthv", {1280});
        pInt("_Z18OS_ScreenGetHeightv", {720});
        pInt("_ZN14MobileSettings14GetMaxResWidthEv", {1280});
        pInt("_Z19RsCameraBeginUpdateP8RwCamera", {1, 1});
        pInt("_Z21emu_IsAltRenderTargetv", {0, 0});
    };
    std::vector<Script> s0 = {{"pump utama idle alt0",
        [=] { seedPump(1, 1); },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL Pump_SwapBuffers", "emu_SetAltRenderTarget[sink](0,0",
         "RsCameraShowRaster[sink](F4", "MobileMenu::Render[sink](",
         "CHud::DrawAfterFade[sink](", "RwCameraEndUpdate[sink](F4"},
        {"CRenderer::RenderRoads[sink]", "Render2dStuff[sink]"}}};
    runScripts(c, claims, 1, s0, "pump");
    std::vector<Script> s1 = {{"pump varian fade0",
        [=] { seedPump(0, 1); },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL Pump_SwapBuffers"},
        {"emu_SetAltRenderTarget[sink]", "RsCameraShowRaster[sink]"}}};
    runScripts(c, claims, 1, s1, "pump");
    std::vector<Script> s2 = {{"pump mutasi+reentransi",
        [=] { seedPump(1, 1);
              g_hookLabel = "_Z19RsCameraBeginUpdateP8RwCamera";
              g_hookAt = 1;
              g_hook = [] { at<uint8_t>(fab(1), 0x59) = 0x5A;
                            if (!g_curFns.empty())
                                callClaimVoid("reentransi", g_curFns[0],
                                    [](void* fn){ reinterpret_cast<void (*)()>(fn)(); }); }; },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL Pump_SwapBuffers", "mutasi/reentransi@RsCameraBeginUpdate",
         "emu_SetAltRenderTarget[sink](0,0"},
        {}}};
    runScripts(c, claims, 1, s2, "pump");
}

// ------------------------------------------------------------ frontend
DT_TEST(batch5_coremath, batch5_coremath_frontend,
        "_Z12FrontendIdlev") {
    static Claim claims[] = {
        {"_Z12FrontendIdlev", 0x4D92C4},
    };
    static const int sinkIds[] = {1,8,12,18,22,24,27,31,45,48,50,55,57,149,150,184,265,302,356,359,360,362,363,364,365,366,367,369,370,371,372,373,381,386,403,421,422,423,432,480,533,558,559,560,616};
    PatchSet patches; GlobalRestore grestore;
    if (!setupCase(c, claims, 1, patches, grestore, sinkIds,
                   45, "frontend")) return;
    auto invoke = [](const std::vector<void*>& f) {
        std::string rets;
        callClaimVoid("FrontendIdle", f[0],
            [](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        return rets;
    };
    auto seedFront = [](int32_t quit, int begin) {
        commonSeed(); gptr("Scene", 8, 4);
        gw<int32_t>("RsGlobal", 0x08, 1280);
        gw<int32_t>("RsGlobal", 0x0C, 720);
        gw<int32_t>("RsGlobal", 0x14, quit);
        gw<float>("_ZN5CDraw7ms_fFOVE", 0, 70.0f);
        gw<float>("_ZN5CDraw15ms_fAspectRatioE", 0, 1.7777778f);
        pInt("_Z19NeedsAmazonDownloadv", {0, 0});
        pInt("_Z19RsCameraBeginUpdateP8RwCamera", {begin, begin});
    };
    std::vector<Script> s0 = {{"frontend utama",
        [=] { seedFront(0, 1); },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL FrontendIdle", "CPad::UpdatePads[sink](",
         "MobileMenu::Update[sink](", "OS_ThreadSleep[sink](16000",
         "CAudioEngine::Service[sink](", "CameraSize[sink](F4+0,null",
         "RwCameraClear[sink](F4", "DefinedState[sink](",
         "MobileMenu::Render[sink](", "SecuromStateDisplay[sink](",
         "CHud::DrawAfterFade[sink](", "CFont::RenderFontBuffer[sink](",
         "CCredits::Render[sink](", "RsCameraShowRaster[sink](F4"},
        {}}};
    runScripts(c, claims, 1, s0, "frontend");
    std::vector<Script> s1 = {{"frontend varian quit",
        [=] { seedFront(1, 1); },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL FrontendIdle", "MobileMenu::Update[sink]("},
        {"OS_ThreadSleep[sink]", "MobileMenu::Render[sink]"}}};
    runScripts(c, claims, 1, s1, "frontend");
    std::vector<Script> s2 = {{"frontend mutasi+reentransi",
        [=] { seedFront(0, 1);
              g_hookLabel = "_ZN10MobileMenu6RenderEv";
              g_hookAt = 1;
              g_hook = [] { at<uint8_t>(fab(1), 0x59) = 0x5A;
                            if (!g_curFns.empty())
                                callClaimVoid("reentransi", g_curFns[0],
                                    [](void* fn){ reinterpret_cast<void (*)()>(fn)(); }); }; },
        [=](const std::vector<void*>& f) { return invoke(f); },
        {"CALL FrontendIdle", "mutasi/reentransi@MobileMenu::Render",
         "OS_ThreadSleep[sink](16000", "RsCameraShowRaster[sink](F4"},
        {}}};
    runScripts(c, claims, 1, s2, "frontend");
}

// Diag batch36 (0 klaim): setupCase entity (subset sink
// yang sama) + destruktor, tanpa script.
DT_TEST(batch5_coremath, batch5_coremath_diag_setup) {
    static Claim claims[] = {
        {"_ZN7CEntity13SetModelIndexEj", 0x4CA790},
        {"_ZN7CEntity13UpdateRpHAnimEv", 0x4CBB00},
        {"_ZN7CEntity23PreRenderForGlassWindowEv", 0x4CCBF0},
        {"_ZN7CEntity3AddEv", 0x4CD574},
    };
    static const int sinkIds[] = {86, 608, 609, 610, 611};
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b5cm diag checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 4, patches, grestore, sinkIds,
                   5, "diag"))
        return;
    c.check(true, "b5cm diag checkpoint sesudah setupCase");
}

// Diag batch37 (0 klaim): setupCase per case sisa crash
// (subset sink sama persis case-nya) + resetScript +
// destruktor, tanpa script. Diag entity batch36 sudah ada.
DT_TEST(batch5_coremath, batch5_coremath_diag_fileplugin) {
    static Claim claims[] = {{"_ZN8CFileMgr9CloseFileEy", 0x4D2F4C},
        {"_Z12PluginAttachv", 0x4D80A0},
        {"_ZN11CFileLoader18AddTexDictionariesEP15RwTexDictionaryS1_", 0x5522C0},};
    static const int sinkIds[] = {0, 35, 51, 52, 53, 59, 60, 62, 65, 74, 87, 204, 233, 264, 285, 511, 566, 612};
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b5cm diag fileplugin checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 3, patches, grestore,
                   sinkIds, 18, "diag-fileplugin"))
        return;
    c.check(true, "b5cm diag fileplugin checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b5cm diag fileplugin checkpoint sesudah resetScript");
}
DT_TEST(batch5_coremath, batch5_coremath_diag_maininit) {
    static Claim claims[] = {{"_Z19DoRWStuffEndOfFrameb", 0x4D8058},
        {"_Z7TheGamev", 0x4D85CC},
        {"_Z11RenderMenusv", 0x4D8ABC},
        {"_Z14InitialiseGamev", 0x4D93F4},
        {"_ZN19CDecisionMakerTypes16LoadEventIndicesEPiPKc", 0x560BA4},};
    static const int sinkIds[] = {31, 45, 48, 68, 78, 149, 209, 386, 482, 483, 484, 486, 613, 614, 615, 617, 618};
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b5cm diag maininit checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 5, patches, grestore,
                   sinkIds, 17, "diag-maininit"))
        return;
    c.check(true, "b5cm diag maininit checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b5cm diag maininit checkpoint sesudah resetScript");
}
DT_TEST(batch5_coremath, batch5_coremath_diag_render2d) {
    static Claim claims[] = {{"_Z13Render2dStuffv", 0x4D8994},
        {"_ZN9CRenderer22RenderFadingInEntitiesEv", 0x4F506C},
        {"_ZN9CRenderer32RenderFadingInUnderwaterEntitiesEv", 0x4F50A8},};
    static const int sinkIds[] = {12, 14, 37, 68, 78, 129, 131, 134, 179, 211, 230, 304, 367, 431, 437, 488, 500, 533, 549, 619, 620, 621, 622};
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b5cm diag render2d checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 3, patches, grestore,
                   sinkIds, 23, "diag-render2d"))
        return;
    c.check(true, "b5cm diag render2d checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b5cm diag render2d checkpoint sesudah resetScript");
}
DT_TEST(batch5_coremath, batch5_coremath_diag_pump) {
    static Claim claims[] = {{"_Z16Pump_SwapBuffersv", 0x4D926C},};
    static const int sinkIds[] = {1, 8, 12, 14, 18, 22, 27, 31, 37, 42, 45, 47, 48, 55, 56, 68, 69, 72, 75, 76, 77, 78, 83, 85, 91, 129, 131, 133, 134, 135, 148, 149, 167, 168, 179, 184, 188, 190, 193, 194, 196, 197, 203, 211, 217, 218, 229, 230, 231, 258, 259, 265, 266, 267, 279, 298, 300, 302, 304, 338, 353, 356, 358, 359, 360, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373, 377, 378, 379, 380, 381, 384, 386, 389, 390, 403, 414, 421, 422, 423, 424, 427, 428, 431, 432, 433, 434, 435, 437, 455, 477, 478, 479, 480, 481, 488, 493, 494, 495, 496, 500, 502, 503, 504, 509, 533, 548, 549, 550, 551, 552, 554, 555, 556, 557, 558, 560, 572, 588};
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b5cm diag pump checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 1, patches, grestore,
                   sinkIds, 130, "diag-pump"))
        return;
    c.check(true, "b5cm diag pump checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b5cm diag pump checkpoint sesudah resetScript");
}
DT_TEST(batch5_coremath, batch5_coremath_diag_frontend) {
    static Claim claims[] = {{"_Z12FrontendIdlev", 0x4D92C4},};
    static const int sinkIds[] = {1, 8, 12, 18, 22, 24, 27, 31, 45, 48, 50, 55, 57, 149, 150, 184, 265, 302, 356, 359, 360, 362, 363, 364, 365, 366, 367, 369, 370, 371, 372, 373, 381, 386, 403, 421, 422, 423, 432, 480, 533, 558, 559, 560, 616};
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b5cm diag frontend checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 1, patches, grestore,
                   sinkIds, 45, "diag-frontend"))
        return;
    c.check(true, "b5cm diag frontend checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b5cm diag frontend checkpoint sesudah resetScript");
}
