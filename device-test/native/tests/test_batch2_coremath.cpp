// Differential A/B BATCH2 Core/Math: 36 simbol,
// 12.376 byte, 8 case. HEAD 3bdd362 saat ditulis;
// verified 12.636/18.265, cases 15.565, ADB offline
// (tidak dipakai gelombang ini).
//
// Audit: ledger subsystem `Core/Math` sisa
// belum-terklaim regex DT_TEST = 193 baris, semua
// `reversed` (status-overrides diterapkan; batch1
// test_batch_coremath.cpp mengklaim 39 daun PLT-only
// dari 230). 36 simbol di bawah masing-masing tepat
// 1 baris ledger, belum terklaim regex, tidak ada di
// 4 case tak-terlihat regex (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture). Sesudah file ini sisa slice 157
// baris.
//
// Sudut baru (alasan sah per simbol terhadap label
// direct-bl batch1/blanket wave39-171): badan
// direct-bl ke callee yang SUDAH verified/terklaim
// -- callee jalan asli kedua sisi (orig direct-bl;
// rev slot rev_<callee> TIDAK dipatch, atau inline
// di TU rev), sink PLT di seberang callee direkam
// GOT kedua DSO, oracle log+state persis, klaim
// hanya caller; divergensi callee menggagalkan case
// konservatif. Callee per klaim (VER=verified,
// CLM=terklaim batch/wave sebelumnya, RANTAI=
// diklaim di file ini juga, diungkap eksplisit):
//  SurfaceInfos_c::Init -> LoadAdhesiveLimits CLM,
//   LoadSurfaceInfos CLM, LoadSurfaceAudioInfos CLM
//  CPedStats::Initialise -> LoadPedStats CLM,
//   LoadDefaultDecisionMaker CLM (tail)
//  CUserDisplay::Process -> CPlaceName::Process CLM
//   (+ CCurrentVehicle::Process inline kedua sisi)
//  CFileLoader::LoadObject/LoadTimeObject ->
//   SetAtomicModelInfoFlags VER
//  CFileLoader::ReloadPaths -> LoadPedPathNode CLM,
//   LoadCarPathNode CLM (keduanya batch1)
//  CFileLoader::SetRelatedModelInfoCB ->
//   GetNameAndDamage VER
//  CWorld::SetWorldOnFire -> TestSphereAgainstWorld
//   VER (+ TestSphereAgainstSectorList di dalamnya)
//  CWorld::SprayPaintWorld -> FindObjectsInRange VER
//  CWorld::CallOffChaseForArea -> ClearScanCodes
//   VER, SectorListVehicles CLM, SectorListPeds
//   RANTAI (diklaim case sama)
//  CRenderer::ProcessLodRenderLists ->
//   AddEntityToRenderList CLM (batch1)
//  CRenderer::ScanSectorList_RequestModels ->
//   ShouldModelBeStreamed CLM
//  CRenderer::RenderFirstPersonVehicle ->
//   RenderOneNonRoad RANTAI (case sama)
//  CPhysical::ApplyCollision(CEntity) -> GetSpeed
//   VER, ApplyForce VER
//  CPhysical::ApplySoftCollision(CEntity) ->
//   ApplyCollision(CEntity) RANTAI, GetSpeed VER,
//   ApplyForce VER
//  CPhysical::DettachEntityFromEntity ->
//   ApplyTurnForce VER
//  CRopes::Render -> CRope::Render RANTAI (case sama)
//  CRenderer::GetObjectsInFrustum: callback literal
//   ScanSectorList_ListModels/ListModelsVisible CLM
//   (wave23) -- perekam ScanWorld memanggil callback
//   literal yang diteruskan badan, kedua sisi asli;
//   isi callback tidak diklaim di sini.
// Sisanya daun PLT-only terlewat batch1 (D0 pola
// batch_small/gameother: CDummy/CEntity/CCamera/
// CPhysical/CPlaceable D0; CShopping-style daun:
// CHud::Initialise, GetNearestDistance, SetupLighting
// x2, CRopes::Shutdown, CreateCarColourTexture,
// DoFade, RemoveFallenPeds/Cars, CPhysical::Add,
// RenderOneNonRoad, SectorListPeds, CRope::Render,
// GetObjectsInFrustum).
//
// Ditolak per simbol tetap ditolak tanpa alasan
// baru, TIDAK diklaim: AddTexDictionaries 28,
// CloseFile 28, RenderFadingIn* 24/60, TheGame 48,
// RenderMenus 68, InitialiseGame 68,
// DoRWStuffEndOfFrame 72, UpdateRpHAnim 80,
// PreRenderForGlassWindow 84, SetModelIndex 52,
// CEntity::Add 76 (hanya sink perekam di
// CPhysical::Add), Pump_SwapBuffers 88, PluginAttach
// 184, Render2dStuff 296, FrontendIdle 304,
// LoadEventIndices 288, IdleThread 4 (gate/skeleton
// tidak diklaim). Direct-bl ke callee belum
// terklaim tetap tidak diklaim (CCam/CCamera proses
// besar, CPhysical ProcessCollision/Shift,
// CRenderer Scan/Construct, CWorld Process/ShutDown,
// LoadLevel/LoadScene/LoadObjectTypes, dst).
// gdtor qualified: tidak ada baris gdtor Core/Math
// belum terklaim yang badannya terbukti daun di
// slice ini (sisa gdtor nama duplikat tanpa badan
// rev teralamat jelas), jadi tidak diklaim.
//
// Pola oracle (sama untuk 36 simbol): perekam GOT
// kedua DSO untuk 147 sink PLT di closure klaim+
// callee (slot nama polos + rev_; semua slot bernama
// dipatch dan dipulihkan sesudah case kecuali
// callee direct/callback di atas yang sengaja tidak
// dipatch; setup gagal eksplisit bila slot orig/rev
// hilang, fn orig bukan base+alamat ledger persis,
// atau slot GOT data global menunjuk storage selain
// yang di-seed). Trampolin asm menangkap x0-x7,
// d0-d7, 8 qword stack; handler mencatat hanya
// argumen bermakna per signature sink (int/float bit
// persis/string isi/CVector/matrix hash+translate/
// ptr-tag fabrikasi-global-callback), nilai kembali
// preset per urutan panggilan (int/ptr fabrikasi/
// string/float/CVector), lalu hook mutasi/reentransi
// sekali per skrip bila diskrip (flag
// g_inClaim/g_inRecorder disimpan/dipulihkan).
// Fabrikasi 16 buffer 0x8000 di-seed pola
// deterministik + field skrip; vtable fabrikasi
// mencatat slot virtual + argumen per spec skrip.
// Global closure (68 + gpRelatedModelInfoIndex/
// gStreamingFlags/gpEntityList statis TU) di-seed
// in-place: storage orig base+alamat dynsym dan
// storage rev rev_<nama> bila ada (selain itu
// bersama orig, dinyatakan), keduanya di-seed sama
// karena sebagian TU rev mengikat nama polos
// (asm label) dan sebagian rev_; snapshot global
// ternormalisasi pasangan terurut hash kedua storage
// agar penempatan tulis tidak mengaburkan oracle.
// Global disimpan/dipulihkan utuh sesudah case;
// _ZTV*/RopeIndices/callback tidak di-nol-kan
// (keep, snapshot tag saja). libc sscanf/strcmp/
// strcpy/strncpy/strlen/memset/atan2f TIDAK dipatch
// (jalan nyata kedua sisi, sama); __stack_chk_fail
// tidak dipatch dan tidak boleh terpicu. Isi seberang
// sink tidak diklaim. Semantik tulis perekam
// dinyatakan eksplisit (emulasi deterministik agar
// log hilir bermakna, bukan klaim sink): ReadLine
// menulis baris preset skrip ke buffer LoadLine
// (badan LoadLine asli jalan kedua sisi; batch49
// rev ReloadPaths meng-inline LoadLine sedangkan
// orig PLT, jadi LoadLine tidak dipatch simetris
// dan ReadLine/CheckForPump direkam di seberangnya);
// operator
// new/new[]/Malloc bump-alloc fabrikasi;
// AllocateMatrix memasang fabrikasi matrix ke
// this+0x18; UpdateMatrix menulis identitas+
// translate; CMatrix::operator= menyalin 0x50;
// CrossProduct/Multiply3x3/operator*(mat,vec)/
// operator*(mat,mat)/Normalise dihitung perekam;
// SetTranslate/ResetOrientation/RotateX/RotateZ
// menulis matrix; RwImageFindRasterFormat menulis
// preset out-param; GenerateLights menulis float
// out-param; RwV3dTransformPoints mentransformasi
// titik dengan matrix argumen; ScanWorld mencatat
// polygon+callback literal lalu memanggil callback
// pada koordinat preset skrip; GetPositionRelative
// menulis vektor preset bila diskrip. Oracle
// log+state persis (hash fabrikasi ternormalisasi
// pointer + ringkasan global) + model-check
// hadir/absen per skrip; "asing" (ptr tak
// ternormalisasi) selalu absen.
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so
// ab39a4ce (sha256 terverifikasi; alamat+ukuran sama
// ledger; hash terkunci 12527bfd BELUM TERBUKTI
// untuk rincian slot ini) + kompilasi NDK TU rev
// Dummy/Entity/Camera/Physical/Placeable/
// SurfaceInfos/PedStats/UserDisplay/Hud/FileLoader/
// World/Renderer/Object/Vehicle/Ropes/Rope/MainFree/
// CameraFree/FileLoaderOverlay (36 simbol klaim
// terdefinisi; tanpa divergensi terbukti, tanpa fix
// source gelombang ini).
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
//
// Klaim file ini (36, `reversed`, dipanggil literal
// di body case-nya):
//  batch2_coremath_d0 (5):
//   _ZN6CDummyD0Ev 0x4CA4B0
//   _ZN7CEntityD0Ev 0x4CA72C
//   _ZN7CCameraD0Ev 0x4B4BDC
//   _ZN9CPhysicalD0Ev 0x4E0568
//   _ZN10CPlaceableD0Ev 0x4EBEAC
//  batch2_coremath_init (4):
//   _ZN14SurfaceInfos_c4InitEv 0x4FFD78
//   _ZN9CPedStats10InitialiseEv 0x55D410
//   _ZN12CUserDisplay7ProcessEv 0x504CB8
//   _ZN4CHud10InitialiseEv 0x55C1C8
//  batch2_coremath_fileloader (4):
//   _ZN11CFileLoader10LoadObjectEPKc 0x5547BC
//   _ZN11CFileLoader14LoadTimeObjectEPKc 0x554970
//   _ZN11CFileLoader11ReloadPathsEPKc 0x556344
//   _ZN11CFileLoader21SetRelatedModelInfoCBEP8RpAtomicPv
//     0x4D0364
//  batch2_coremath_world (4):
//   _ZN6CWorld14SetWorldOnFireEffffP7CEntity 0x50FB8C
//   _ZN6CWorld15SprayPaintWorldER7CVectorS1_fb 0x50FEA4
//   _ZN6CWorld19CallOffChaseForAreaEffff 0x5116E8
//   _ZN6CWorld33CallOffChaseForAreaSectorListPedsER8CPtrListffffffff
//     0x511AC8
//  batch2_coremath_renderer (5):
//   _ZN9CRenderer21ProcessLodRenderListsEv 0x4F47F4
//   _ZN9CRenderer28ScanSectorList_RequestModelsEii
//     0x4F6BE0
//   _ZN9CRenderer16RenderOneNonRoadEP7CEntity 0x4F56E0
//   _ZN9CRenderer24RenderFirstPersonVehicleEv 0x4F5838
//   _ZN9CRenderer19GetObjectsInFrustumEPP7CEntityfP11RwMatrixTag
//     0x4F76AC
//  batch2_coremath_physical (3):
//   _ZN9CPhysical14ApplyCollisionEP7CEntityR9CColPointRf
//     0x4E5598
//   _ZN9CPhysical18ApplySoftCollisionEP7CEntityR9CColPointRf
//     0x4E76FC
//   _ZN9CPhysical23DettachEntityFromEntityEfffb 0x4EAD74
//  batch2_coremath_misc (8):
//   _Z45GetNearestDistanceOfPedSphereToCameraNearClipP4CPed
//     0x4C0218
//   _ZN7CObject13SetupLightingEv 0x4F59D4
//   _ZN8CVehicle13SetupLightingEv 0x4F5C0C
//   _ZN6CRopes8ShutdownEv 0x4F9564
//   _ZN5CRope6RenderEv 0x4F93B8
//   _ZN6CRopes6RenderEv 0x4F92F0
//   _Z22CreateCarColourTexturehhh 0x5585FC
//   _Z6DoFadev 0x4D7E98
//  batch2_coremath_fallen (3):
//   _ZN6CWorld16RemoveFallenPedsEv 0x50C984
//   _ZN6CWorld16RemoveFallenCarsEv 0x50CB64
//   _ZN9CPhysical3AddEv 0x4E0608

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
#include <functional>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <type_traits>
#include <unordered_map>
#include <unistd.h>
#include <utility>
#include <vector>

namespace b2cm {

// ------------------------------------------------------------ fabrikasi
constexpr int kFabCount = 16;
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
sigjmp_buf g_crashJmpOuter;   // batch56 guard luar init
volatile sig_atomic_t g_crashArmed = 0;
volatile sig_atomic_t g_crashOuter = 0;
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
    // batch56: abort di region unarmed di dalam
    // runScripts (antar sisi/skrip) untuk case init
    // yang crash sig6 utuh batch44-55 tanpa nama:
    // guard luar per skrip menangkapnya jadi fail
    // bernama, skrip lain + teardown tetap jalan.
    if (g_crashOuter) {
        g_crashSig = sig;
        siglongjmp(g_crashJmpOuter, sig);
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
// batch63: handler di altstack. Batch62 diag_init_setup
// lulus tapi init tetap crash sig11 utuh tanpa nama
// skrip meski guard per skrip terpasang; INFERENSI
// stack rusak/penuh (rekursi klaim/sink) membuat
// handler di stack yang sama ikut crash sebelum
// siglongjmp. Altstack statis memberi handler ruang;
// crash tetap fail bernama, bukan lulus diam-diam.
alignas(16) unsigned char g_crashAltStack[65536];
void crashInstall() {
    installExitGuard();
    stack_t ss{};
    ss.ss_sp = g_crashAltStack;
    ss.ss_size = sizeof g_crashAltStack;
    sigaltstack(&ss, nullptr);
    struct sigaction sa {};
    sa.sa_handler = crashHandler;
    sa.sa_flags = SA_ONSTACK;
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
    void* storage[2];
    bool shared;
};
static_assert(std::is_trivially_copyable<Global>::value,
              "Global harus const-init: init_array libdtrev "
              "di-neuter, dynamic-init tidak pernah jalan");
Global g_globals[] = {
    {"AudioEngine", 0xBB65F8, 12112, false},
    {"JustLoadedDontFadeInYet", 0xC99270, 1, false},
    {"PC_Scratch", 0xD2D638, 65536, false},
    {"RopeIndices", 0x886370, 128, true},
    {"RsGlobal", 0xC9B320, 80, false},
    {"SOFTCOL_CARLINE_SPEED_MULT", 0x886334, 4, false},
    {"SOFTCOL_DEPTH_MIN", 0x886324, 4, false},
    {"SOFTCOL_DEPTH_MULT", 0x886328, 4, false},
    {"SOFTCOL_SPEED_MULT", 0x88632C, 4, false},
    {"SOFTCOL_SPEED_MULT2", 0x886330, 4, false},
    {"Scene", 0xC9B370, 16, false},
    {"StillToFadeOut", 0xC99271, 1, false},
    {"TempVertexBuffer", 0xCFE6F8, 131072, false},
    {"TheCamera", 0xBBA8D0, 3504, false},
    {"ThePaths", 0x9869C0, 19624, false},
    {"TheText", 0xCA0888, 2736, false},
    {"TimeStartedCountingForFade", 0xC99274, 4, false},
    {"TimeToStayFadedBeforeFadeOut", 0x88CAF8, 4, false},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 160000, false},
    {"_ZN12CPostEffects14m_bNightVisionE", 0xCEA6A4, 1, false},
    {"_ZN12CPostEffects17m_bInfraredVisionE", 0xCEA6B4, 1, false},
    {"_ZN12CUserDisplay10OnscnTimerE", 0xBDC5D0, 340, false},
    {"_ZN12CUserDisplay14CurrentVehicleE", 0xBDC728, 8, false},
    {"_ZN12CUserDisplay9PlaceNameE", 0xBDC5C0, 16, false},
    {"_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE", 0xC8C170, 8, false},
    {"_ZN4CHud7SpritesE", 0xC1FA18, 48, false},
    {"_ZN5CDraw7FadeRedE", 0xCC7F0C, 1, false},
    {"_ZN5CDraw8FadeBlueE", 0xCC7F0E, 1, false},
    {"_ZN5CDraw9FadeGreenE", 0xCC7F0D, 1, false},
    {"_ZN5CDraw9FadeValueE", 0xCC7F0F, 1, false},
    {"_ZN5CGame8currAreaE", 0xBC2418, 4, false},
    {"_ZN6CPools11ms_pPedPoolE", 0xBC3BB8, 8, false},
    {"_ZN6CPools13ms_pDummyPoolE", 0xBC3BD8, 8, false},
    {"_ZN6CPools15ms_pVehiclePoolE", 0xBC3BC0, 8, false},
    {"_ZN6CRopes6aRopesE", 0xBD3E50, 6656, false},
    {"_ZN6CTimer11m_CodePauseE", 0xBDC595, 1, false},
    {"_ZN6CTimer11m_UserPauseE", 0xBDC594, 1, false},
    {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4, false},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4, false},
    {"_ZN6CWorld11ms_aSectorsE", 0xBDCB20, 230400, false},
    {"_ZN6CWorld13PlayerInFocusE", 0xBDCAE8, 1, false},
    {"_ZN6CWorld13m_aTempColPtsE", 0xC18354, 1408, false},
    {"_ZN6CWorld17ms_aRepeatSectorsE", 0xC14F20, 6144, false},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xC18350, 2, false},
    {"_ZN6CWorld22bNoMoreCollisionTorqueE", 0xBDCAEA, 1, false},
    {"_ZN6CWorld7PlayersE", 0xBDC738, 944, false},
    {"_ZN9CPedStats13ms_apPedStatsE", 0xC8DCE0, 8, false},
    {"_ZN9CRenderer16ms_fFarClipPlaneE", 0xBCF8E0, 4, false},
    {"_ZN9CRenderer17ms_pLodRenderListE", 0xBD3E00, 8, false},
    {"_ZN9CRenderer18ms_aVisibleLodPtrsE", 0xBD1840, 8000, false},
    {"_ZN9CRenderer19ms_nNoOfVisibleLodsE", 0xBCF8E8, 4, false},
    {"_ZN9CRenderer20ms_vecCameraPositionE", 0xBCF8D0, 12, false},
    {"_ZN9CRenderer21m_pFirstPersonVehicleE", 0xBD3DF8, 8, false},
    {"_ZN9CRenderer21ms_aVisibleEntityPtrsE", 0xBCF900, 8000, false},
    {"_ZN9CRenderer23ms_nNoOfVisibleEntitiesE", 0xBCF8E4, 4, false},
    {"_ZN9CRenderer25ScanSectorList_ListModelsEii", 0x4F7258, 592, true},  // dynsym rev 592 < orig 724
    {"_ZN9CRenderer32ScanSectorList_ListModelsVisibleEii", 0x4F752C, 384, true},
    {"_ZTV10CPlaceable", 0x830088, 32, true},
    {"_ZTV7CCamera", 0x82F990, 32, true},
    {"_ZTV7CEntity", 0x82FED0, 200, true},
    {"_ZTV9CPhysical", 0x82FFB8, 208, true},
    {"gCurCamColVars", 0x8858BC, 1, false},
    {"gFireManager", 0xBC12D8, 3368, false},
    {"gMatrixList", 0xBC3858, 632, false},
    // batch50: gDummyMatrix terdaftar agar m_pMat
    // sesudah ~CPlaceable ter-tag nama global kedua
    // sisi (sebelumnya asing+alamat beda, d0 fail).
    {"gDummyMatrix", 0xBC3808, 0x50, false},
    {"g_realTimeShadowMan", 0xCEB040, 368, false},
    {"gaTempSphereColPoints", 0xC188D8, 1408, false},
    {"numMatrices", 0xBC3AD0, 4, false},
    {"_ZN11CFileLoader7ms_lineE", 0xBC0FC4, 512, false},
    {"_ZL23gpRelatedModelInfoIndex", 0xBC11C4, 4, false},
    {"_ZL15gStreamingFlags", 0xBD3E40, 4, false},
    {"_ZL12gpEntityList", 0xBD3E48, 8, false},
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
};
Sink g_sinks[] = {
    {"_Z11Multiply3x3RK7CMatrixRK7CVector", "Multiply3x3", "mV", 'V', "mul33"},
    {"_Z12CrossProductRK7CVectorS1_", "CrossProduct", "VV", 'V', "cross"},
    {"_Z12DefinedStatev", "DefinedState", "", 'I', ""},
    {"_Z13FindPlayerPedi", "FindPlayerPed", "i", 'P', ""},
    {"_Z13RwFrameCreatev", "RwFrameCreate", "", 'P', ""},
    {"_Z13RwImageCreateiii", "RwImageCreate", "iii", 'P', ""},
    {"_Z14RwImageDestroyP7RwImage", "RwImageDestroy", "p", 'I', ""},
    {"_Z14RwRasterCreateiiii", "RwRasterCreate", "iiii", 'P', ""},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj", "RwIm3DTransform", "pipi", 'P', ""},
    {"_Z15RwTextureCreateP8RwRaster", "RwTextureCreate", "p", 'P', ""},
    {"_Z16FindPlayerWantedi", "FindPlayerWanted", "i", 'P', ""},
    {"_Z16GetFrameNodeNameP7RwFrame", "GetFrameNodeName", "p", 'S', ""},
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", "RpAtomicSetFrame", "pp", 'P', ""},
    {"_Z16RwRenderStateSet13RwRenderStatePv", "RwRenderStateSet", "ip", 'I', ""},
    {"_Z17FindPlayerVehicleib", "FindPlayerVehicle", "io", 'P', ""},
    {"_Z19ActivateDirectionalv", "ActivateDirectional", "", 'I', ""},
    {"_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic", "RpClumpRemoveAtomic", "pp", 'P', ""},
    {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage", "RwRasterSetFromImage", "pp", 'P', ""},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", "RwV3dTransformPoints", "ppip", 'P', "xformpts"},
    {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_", "RwImageFindRasterFormat", "pipppp", 'I', "rasterfmt"},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti", "RwIm3DRenderIndexedPrimitive", "ipi", 'I', ""},
    {"_Z36SetLightColoursForPedsCarsAndObjectsf", "SetLightColoursForPedsCarsAndObjects", "f", 'I', ""},
    {"_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf", "WorldReplaceNormalLightsWithScorched", "pf", 'I', ""},
    {"_Z9RwIm3DEndv", "RwIm3DEnd", "", 'I', ""},
    {"_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb", "CCollision::ProcessColModels", "mpmpppro", 'I', ""},
    {"_ZN10CMemoryMgr4FreeEPv", "CMemoryMgr::Free", "p", 'I', ""},
    {"_ZN10CMemoryMgr6MallocEm", "CMemoryMgr::Malloc", "i", 'P', "alloc"},
    {"_ZN10CModelInfo12AddTimeModelEi", "CModelInfo::AddTimeModel", "i", 'P', ""},
    {"_ZN10CModelInfo14AddAtomicModelEi", "CModelInfo::AddAtomicModel", "i", 'P', ""},
    {"_ZN10CModelInfo20AddDamageAtomicModelEi", "CModelInfo::AddDamageAtomicModel", "i", 'P', ""},
    {"_ZN10CPedGroups12GetPedsGroupEPK4CPed", "CPedGroups::GetPedsGroup", "p", 'P', ""},
    {"_ZN10CPlaceable14AllocateMatrixEv", "CPlaceable::AllocateMatrix", "p", 'I', "allocmat"},
    {"_ZN10CPlaceableD2Ev", "CPlaceable::~CPlaceable", "p", 'I', ""},
    {"_ZN10CStreaming12RequestModelEii", "CStreaming::RequestModel", "ii", 'I', ""},
    {"_ZN10CStreaming14GetModelCDNameEi", "CStreaming::GetModelCDName", "i", 'S', ""},
    {"_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE", "CWorldScan::ScanWorld", "pic", 'I', "scanworld"},
    {"_ZN11CEventGroup3AddER6CEventb", "CEventGroup::Add", "ppo", 'I', ""},
    {"_ZN11CFileLoader8LoadLineEy", "CFileLoader::LoadLine", "i", 'S', "loadline"},
    {"_ZN11CPopulation9RemovePedEP4CPed", "CPopulation::RemovePed", "p", 'I', ""},
    {"_ZN11CTagManager5IsTagEPK7CEntity", "CTagManager::IsTag", "p", 'I', ""},
    {"_ZN11CTagManager8GetAlphaEP7CEntity", "CTagManager::GetAlpha", "p", 'I', ""},
    {"_ZN11CTagManager8SetAlphaEP7CEntityh", "CTagManager::SetAlpha", "py", 'I', ""},
    {"_ZN12CAudioEngine15ReportCollisionEP7CEntityS1_hhR7CVectorPS2_ffhh", "CAudioEngine::ReportCollision", "pppyyVpffyy", 'I', ""},
    {"_ZN12CFireManager18GetNumFiresInRangeEP7CVectorf", "CFireManager::GetNumFiresInRange", "pVf", 'I', ""},
    {"_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah", "CFireManager::StartFire", "pvfypizy", 'P', ""},
    {"_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity", "CPointLights::GenerateLightsAffectingObject", "Vrp", 'F', "genlights"},
    {"_ZN12CPostEffects16IsVisionFXActiveEv", "CPostEffects::IsVisionFXActive", "", 'I', ""},
    {"_ZN12CPostEffects20NightVisionSetLightsEv", "CPostEffects::NightVisionSetLights", "", 'I', ""},
    {"_ZN12CPostEffects31FilterFX_RestoreDayNightBalanceEv", "CPostEffects::FilterFX_RestoreDayNightBalance", "", 'I', ""},
    {"_ZN12CPostEffects35FilterFX_StoreAndSetDayNightBalanceEv", "CPostEffects::FilterFX_StoreAndSetDayNightBalance", "", 'I', ""},
    {"_ZN12CPostEffects40InfraredVisionSetLightsForDefaultObjectsEv", "CPostEffects::InfraredVisionSetLightsForDefaultObjects", "", 'I', ""},
    {"_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump", "CPedModelInfo::AnimatePedColModelSkinnedWorld", "pp", 'I', ""},
    {"_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_", "CBaseModelInfo::SetTexDictionary", "pss", 'I', ""},
    {"_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf", "CCarFXRenderer::SetFxEnvMapLightMult", "f", 'I', ""},
    {"_ZN14CCollisionDataC1Ev", "CCollisionData::CCollisionData", "p", 'A', ""},
    {"_ZN14CDecisionMakerC2Ev", "CDecisionMaker::CDecisionMaker", "p", 'A', ""},
    {"_ZN14CEntryInfoList5FlushEv", "CEntryInfoList::Flush", "p", 'I', ""},
    {"_ZN14CEntryInfoNodenwEm", "CEntryInfoNode::operator new", "i", 'P', "alloc"},
    {"_ZN14COnscreenTimer7ProcessEv", "COnscreenTimer::Process", "p", 'I', ""},
    {"_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector", "CEntryExitManager::GetPositionRelativeToOutsideWorld", "V", 'I', "posrel"},
    {"_ZN18CPtrNodeDoubleLinknwEm", "CPtrNodeDoubleLink::operator new", "i", 'P', "alloc"},
    {"_ZN18CVisibilityPlugins17SetModelInfoIndexEP8RpAtomici", "CVisibilityPlugins::SetModelInfoIndex", "pi", 'I', ""},
    {"_ZN18CVisibilityPlugins18RenderAlphaAtomicsEv", "CVisibilityPlugins::RenderAlphaAtomics", "", 'I', ""},
    {"_ZN18CVisibilityPlugins19InitAlphaAtomicListEv", "CVisibilityPlugins::InitAlphaAtomicList", "", 'I', ""},
    {"_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump", "CVisibilityPlugins::SetupVehicleVariables", "p", 'I', ""},
    {"_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E", "CVisibilityPlugins::SetAtomicRenderCallback", "pc", 'I', ""},
    {"_ZN18CVisibilityPlugins26InsertEntityIntoSortedListEP7CEntityf", "CVisibilityPlugins::InsertEntityIntoSortedList", "pf", 'I', ""},
    {"_ZN19CDecisionMakerTypes16LoadEventIndicesEv", "CDecisionMakerTypes::LoadEventIndices", "p", 'I', ""},
    {"_ZN19CDecisionMakerTypesC2Ev", "CDecisionMakerTypes::CDecisionMakerTypes", "p", 'A', ""},
    {"_ZN19CEventScriptCommandC1EiP5CTaskb", "CEventScriptCommand::CEventScriptCommand", "pipo", 'A', ""},
    {"_ZN19CEventScriptCommandD1Ev", "CEventScriptCommand::~CEventScriptCommand", "p", 'I', ""},
    {"_ZN21CTaskSimpleStandStillC1Eibbf", "CTaskSimpleStandStill::CTaskSimpleStandStill", "pioof", 'A', ""},
    {"_ZN22CDamageAtomicModelInfo16SetDamagedAtomicEP8RpAtomic", "CDamageAtomicModelInfo::SetDamagedAtomic", "pp", 'I', ""},
    {"_ZN22CRealTimeShadowManager20ReturnRealTimeShadowEP15CRealTimeShadow", "CRealTimeShadowManager::ReturnRealTimeShadow", "pp", 'I', ""},
    {"_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKcR14CDecisionMaker", "CDecisionMakerTypesFileLoader::LoadDecisionMaker", "sp", 'I', ""},
    {"_ZN29CDecisionMakerTypesFileLoader17LoadDecisionMakerEPKchhi", "CDecisionMakerTypesFileLoader::LoadDecisionMaker", "syyi", 'I', ""},
    {"_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi", "CDecisionMakerTypesFileLoader::UnloadDecisionMaker", "i", 'I', ""},
    {"_ZN4CHud11SetZoneNameEPth", "CHud::SetZoneName", "py", 'I', ""},
    {"_ZN4CHud12ReInitialiseEv", "CHud::ReInitialise", "", 'I', ""},
    {"_ZN4CHud14SetVehicleNameEPt", "CHud::SetVehicleName", "p", 'I', ""},
    {"_ZN5CTasknwEm", "CTask::operator new", "i", 'P', "alloc"},
    {"_ZN5CText3GetEPKc", "CText::Get", "ps", 'P', ""},
    {"_ZN5CZone17GetTranslatedNameEv", "CZone::GetTranslatedName", "p", 'P', ""},
    {"_ZN6CClock16GetIsTimeInRangeEhh", "CClock::GetIsTimeInRange", "yy", 'I', ""},
    {"_ZN6CWorld14ClearScanCodesEv", "CWorld::ClearScanCodes", "", 'I', ""},
    {"_ZN6CWorld3AddEP7CEntity", "CWorld::Add", "p", 'I', ""},
    {"_ZN6CWorld6RemoveEP7CEntity", "CWorld::Remove", "p", 'I', ""},
    {"_ZN7CCamera11ProcessFadeEv", "CCamera::ProcessFade", "p", 'I', ""},
    {"_ZN7CCamera13SetFadeColourEhhh", "CCamera::SetFadeColour", "pyyy", 'I', ""},
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf", "CCamera::IsSphereVisible", "pVf", 'I', ""},
    {"_ZN7CCamera16ProcessMusicFadeEv", "CCamera::ProcessMusicFade", "p", 'I', ""},
    {"_ZN7CCamera4FadeEfs", "CCamera::Fade", "pfh", 'I', ""},
    {"_ZN7CEntity11GetColModelEv", "CEntity::GetColModel", "p", 'P', ""},
    {"_ZN7CEntity17ResolveReferencesEv", "CEntity::ResolveReferences", "p", 'I', ""},
    {"_ZN7CEntity3AddEv", "CEntity::Add", "p", 'I', ""},
    {"_ZN7CEntityD2Ev", "CEntity::~CEntity", "p", 'I', ""},
    {"_ZN7CKeyGen15GetUppercaseKeyEPKc", "CKeyGen::GetUppercaseKey", "s", 'I', ""},
    {"_ZN7CMatrix12SetTranslateEfff", "CMatrix::SetTranslate", "pfff", 'I', "settrans"},
    {"_ZN7CMatrix16ResetOrientationEv", "CMatrix::ResetOrientation", "p", 'I', "resetorient"},
    {"_ZN7CMatrix7RotateXEf", "CMatrix::RotateX", "pf", 'I', "rotx"},
    {"_ZN7CMatrix7RotateZEf", "CMatrix::RotateZ", "pf", 'I', "rotz"},
    {"_ZN7CMatrixD1Ev", "CMatrix::~CMatrix", "p", 'I', ""},
    {"_ZN7CMatrixaSERKS_", "CMatrix::operator=", "pm", 'A', "matassign"},
    {"_ZN7CVector9NormaliseEv", "CVector::Normalise", "V", 'F', "normalise"},
    {"_ZN7CWanted16RemovePursuitCopEP7CCopPed", "CWanted::RemovePursuitCop", "pp", 'I', ""},
    {"_ZN8CFileMgr6SetDirEPKc", "CFileMgr::SetDir", "s", 'I', ""},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", "CFileMgr::OpenFile", "ss", 'I', ""},
    {"_ZN8CFileMgr9CloseFileEy", "CFileMgr::CloseFile", "i", 'I', ""},
    {"_ZN8CGarages17IsModelIndexADoorEi", "CGarages::IsModelIndexADoor", "i", 'I', ""},
    {"_ZN8CVehicle11SetupRenderEv", "CVehicle::SetupRender", "p", 'I', ""},
    {"_ZN8CVehicle16ResetAfterRenderEv", "CVehicle::ResetAfterRender", "p", 'I', ""},
    {"_ZN8CVehicle25RenderDriverAndPassengersEv", "CVehicle::RenderDriverAndPassengers", "p", 'I', ""},
    {"_ZN9CColModelC1Ev", "CColModel::CColModel", "p", 'A', ""},
    {"_ZN9CColModelD1Ev", "CColModel::~CColModel", "p", 'I', ""},
    {"_ZN9CDecision10SetDefaultEv", "CDecision::SetDefault", "p", 'I', ""},
    {"_ZN9CDecision4FromERKS_", "CDecision::From", "pp", 'I', ""},
    {"_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh", "CPathFind::StoreNodeInfoCar", "phhzzhhhfzzooyooyy", 'I', ""},
    {"_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh", "CPathFind::StoreNodeInfoPed", "phhzzhhhfoyoy", 'I', ""},
    {"_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb", "CPathFind::FindNodeClosestToCoors", "pvyfooooo", 'I', ""},
    {"_ZN9CPathFind23AllocatePathFindInfoMemEv", "CPathFind::AllocatePathFindInfoMem", "p", 'I', ""},
    {"_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh", "CPathFind::StoreDetachedNodeInfoCar", "piziffffzzooyooyoy", 'I', ""},
    {"_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb", "CPathFind::StoreDetachedNodeInfoPed", "piziffffoooyoyo", 'I', ""},
    {"_ZN9CPhysical20RemoveFromMovingListEv", "CPhysical::RemoveFromMovingList", "p", 'I', ""},
    {"_ZN9CSprite2d10SetTextureEPcS0_", "CSprite2d::SetTexture", "pss", 'I', ""},
    {"_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA", "CSprite2d::DrawRect", "RC", 'I', ""},
    {"_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh", "CTheZones::FindSmallestZoneForPosition", "Vy", 'P', ""},
    {"_ZN9CTimeInfo18FindOtherTimeModelEPKc", "CTimeInfo::FindOtherTimeModel", "ps", 'P', ""},
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b", "CTxdStore::AddTxdSlot", "sso", 'I', ""},
    {"_ZN9CTxdStore13PopCurrentTxdEv", "CTxdStore::PopCurrentTxd", "", 'I', ""},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", "CTxdStore::SetCurrentTxd", "is", 'I', ""},
    {"_ZN9CTxdStore14PushCurrentTxdEv", "CTxdStore::PushCurrentTxd", "", 'I', ""},
    {"_ZN9CTxdStore6AddRefEi", "CTxdStore::AddRef", "i", 'I', ""},
    {"_ZN9CTxdStore7LoadTxdEiPKc", "CTxdStore::LoadTxd", "is", 'I', ""},
    {"_ZNK12CTaskManager20FindActiveTaskByTypeEi", "CTaskManager::FindActiveTaskByType", "pi", 'P', ""},
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", "CSimpleTransform::UpdateMatrix", "pm", 'I', "updatemat"},
    {"_ZNK19CPedGroupMembership9GetLeaderEv", "CPedGroupMembership::GetLeader", "p", 'P', ""},
    {"_ZNK4CPed7IsAliveEv", "CPed::IsAlive", "p", 'I', ""},
    {"_ZNK4CPed8IsPlayerEv", "CPed::IsPlayer", "p", 'I', ""},
    {"_ZNK7CEntity14GetBoundCentreEv", "CEntity::GetBoundCentre", "p", 'V', ""},
    {"_ZNK9CPhysical18GetLightingFromColEb", "CPhysical::GetLightingFromCol", "po", 'F', ""},
    {"_ZdlPv", "_ZdlPv", "p", 'I', ""},
    {"_ZmlRK7CMatrixRK7CVector", "operator*", "mV", 'V', "mulmatvec"},
    {"_ZmlRK7CMatrixS1_", "operator*", "mm", 'M', "mulmatmat"},
    {"_Znam", "_Znam", "i", 'P', "alloc"},
    {"_Znwm", "_Znwm", "i", 'P', "alloc"},
    // batch49: seberang LoadLine asli kedua sisi
    // (lihat komentar header). Indeks 145/146.
    {"_Z12CheckForPumpv", "CheckForPump", "", 'I', ""},
    {"_ZN8CFileMgr8ReadLineEyPci", "CFileMgr::ReadLine",
     "ipi", 'I', "readline"},
    // batch65: callee CPedStats::Initialise di-entry-hook
    // kedua sisi (lihat setupCaseInner). Indeks 147/148.
    {"_ZN9CPedStats12LoadPedStatsEv",
     "CPedStats::LoadPedStats", "", 'I', ""},
    {"_ZN29CDecisionMakerTypesFileLoader24"
     "LoadDefaultDecisionMakerEv",
     "CDecisionMakerTypesFileLoader::"
     "LoadDefaultDecisionMaker", "", 'I', ""},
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
std::function<void()> g_hook;
const char* g_hookLabel = nullptr;
int g_hookAt = 1;
bool g_hookDone = false;
void* g_callbackFn[2][2] = {};
const char* kCallbackNames[2] = {
    "CRenderer::ScanSectorList_ListModels",
    "CRenderer::ScanSectorList_ListModelsVisible"};
void* g_vtbl[32] = {};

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
    for (int i = 0; i < 2; ++i)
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
extern "C" void b2cm_handler(int id, Capture* capPtr) {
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
    uint64_t argsX[16] = {};
    float argsF[16] = {};
    std::string line = std::string(sink.label) + "[sink](";
    bool first = true;
    for (const char* sp = sink.spec; *sp; ++sp) {
        if (!first) line += ",";
        first = false;
        int ai = (int)(sp - sink.spec);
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
    } else if (sem == "readline") {
        // batch49: preset g_lines yang sama, tetapi
        // ditulis ke buffer ms_line badan LoadLine
        // asli. Return bool: baris kosong tetap true,
        // nullptr (EOF skrip) false.
        char* buf = static_cast<char*>(argPtr(1));
        int32_t capn = static_cast<int32_t>(argsX[2]);
        const char* l =
            g_lineIdx < g_lines.size() ? g_lines[g_lineIdx]
                                       : nullptr;
        ++g_lineIdx;
        preset.i = l ? 1 : 0;
        if (buf && capn > 0) {
            if (l) {
                size_t n = std::strlen(l);
                if (n >= static_cast<size_t>(capn))
                    n = static_cast<size_t>(capn) - 1;
                std::memcpy(buf, l, n);
                buf[n] = 0;
            } else {
                buf[0] = 0;
            }
        }
    } else if (sem == "alloc") {
        size_t sz = (size_t)argsX[0];
        size_t off = (g_allocOff + 15) & ~size_t(15);
        if (off + sz > kFabSize) off = 0;
        g_allocOff = off + sz;
        preset.fab = 15;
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

} // namespace b2cm
namespace b2cm {

// Trampolin per sink: tangkap register + stack + x8
// (sret), panggil handler, kembalikan x0/d0-d2.
#define B2_REC(N)                                                      \
    extern "C" void b2cm_rec_##N();                                    \
    asm(".text\n"                                                      \
        ".globl b2cm_rec_" #N "\n"                                     \
        "b2cm_rec_" #N ":\n"                                           \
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
        "bl b2cm_handler\n"                                            \
        "ldr x0, [sp, #192]\n"                                         \
        "ldp d0, d1, [sp, #200]\n"                                     \
        "ldr d2, [sp, #216]\n"                                         \
        "ldr x30, [sp, #224]\n"                                        \
        "add sp, sp, #288\n"                                           \
        "ret\n")
B2_REC(0);
B2_REC(1);
B2_REC(2);
B2_REC(3);
B2_REC(4);
B2_REC(5);
B2_REC(6);
B2_REC(7);
B2_REC(8);
B2_REC(9);
B2_REC(10);
B2_REC(11);
B2_REC(12);
B2_REC(13);
B2_REC(14);
B2_REC(15);
B2_REC(16);
B2_REC(17);
B2_REC(18);
B2_REC(19);
B2_REC(20);
B2_REC(21);
B2_REC(22);
B2_REC(23);
B2_REC(24);
B2_REC(25);
B2_REC(26);
B2_REC(27);
B2_REC(28);
B2_REC(29);
B2_REC(30);
B2_REC(31);
B2_REC(32);
B2_REC(33);
B2_REC(34);
B2_REC(35);
B2_REC(36);
B2_REC(37);
B2_REC(38);
B2_REC(39);
B2_REC(40);
B2_REC(41);
B2_REC(42);
B2_REC(43);
B2_REC(44);
B2_REC(45);
B2_REC(46);
B2_REC(47);
B2_REC(48);
B2_REC(49);
B2_REC(50);
B2_REC(51);
B2_REC(52);
B2_REC(53);
B2_REC(54);
B2_REC(55);
B2_REC(56);
B2_REC(57);
B2_REC(58);
B2_REC(59);
B2_REC(60);
B2_REC(61);
B2_REC(62);
B2_REC(63);
B2_REC(64);
B2_REC(65);
B2_REC(66);
B2_REC(67);
B2_REC(68);
B2_REC(69);
B2_REC(70);
B2_REC(71);
B2_REC(72);
B2_REC(73);
B2_REC(74);
B2_REC(75);
B2_REC(76);
B2_REC(77);
B2_REC(78);
B2_REC(79);
B2_REC(80);
B2_REC(81);
B2_REC(82);
B2_REC(83);
B2_REC(84);
B2_REC(85);
B2_REC(86);
B2_REC(87);
B2_REC(88);
B2_REC(89);
B2_REC(90);
B2_REC(91);
B2_REC(92);
B2_REC(93);
B2_REC(94);
B2_REC(95);
B2_REC(96);
B2_REC(97);
B2_REC(98);
B2_REC(99);
B2_REC(100);
B2_REC(101);
B2_REC(102);
B2_REC(103);
B2_REC(104);
B2_REC(105);
B2_REC(106);
B2_REC(107);
B2_REC(108);
B2_REC(109);
B2_REC(110);
B2_REC(111);
B2_REC(112);
B2_REC(113);
B2_REC(114);
B2_REC(115);
B2_REC(116);
B2_REC(117);
B2_REC(118);
B2_REC(119);
B2_REC(120);
B2_REC(121);
B2_REC(122);
B2_REC(123);
B2_REC(124);
B2_REC(125);
B2_REC(126);
B2_REC(127);
B2_REC(128);
B2_REC(129);
B2_REC(130);
B2_REC(131);
B2_REC(132);
B2_REC(133);
B2_REC(134);
B2_REC(135);
B2_REC(136);
B2_REC(137);
B2_REC(138);
B2_REC(139);
B2_REC(140);
B2_REC(141);
B2_REC(142);
B2_REC(143);
B2_REC(144);
B2_REC(145);
B2_REC(146);
B2_REC(147);
B2_REC(148);
void* g_recFn[kNumSinks] = {
    (void*)&b2cm_rec_0,
    (void*)&b2cm_rec_1,
    (void*)&b2cm_rec_2,
    (void*)&b2cm_rec_3,
    (void*)&b2cm_rec_4,
    (void*)&b2cm_rec_5,
    (void*)&b2cm_rec_6,
    (void*)&b2cm_rec_7,
    (void*)&b2cm_rec_8,
    (void*)&b2cm_rec_9,
    (void*)&b2cm_rec_10,
    (void*)&b2cm_rec_11,
    (void*)&b2cm_rec_12,
    (void*)&b2cm_rec_13,
    (void*)&b2cm_rec_14,
    (void*)&b2cm_rec_15,
    (void*)&b2cm_rec_16,
    (void*)&b2cm_rec_17,
    (void*)&b2cm_rec_18,
    (void*)&b2cm_rec_19,
    (void*)&b2cm_rec_20,
    (void*)&b2cm_rec_21,
    (void*)&b2cm_rec_22,
    (void*)&b2cm_rec_23,
    (void*)&b2cm_rec_24,
    (void*)&b2cm_rec_25,
    (void*)&b2cm_rec_26,
    (void*)&b2cm_rec_27,
    (void*)&b2cm_rec_28,
    (void*)&b2cm_rec_29,
    (void*)&b2cm_rec_30,
    (void*)&b2cm_rec_31,
    (void*)&b2cm_rec_32,
    (void*)&b2cm_rec_33,
    (void*)&b2cm_rec_34,
    (void*)&b2cm_rec_35,
    (void*)&b2cm_rec_36,
    (void*)&b2cm_rec_37,
    (void*)&b2cm_rec_38,
    (void*)&b2cm_rec_39,
    (void*)&b2cm_rec_40,
    (void*)&b2cm_rec_41,
    (void*)&b2cm_rec_42,
    (void*)&b2cm_rec_43,
    (void*)&b2cm_rec_44,
    (void*)&b2cm_rec_45,
    (void*)&b2cm_rec_46,
    (void*)&b2cm_rec_47,
    (void*)&b2cm_rec_48,
    (void*)&b2cm_rec_49,
    (void*)&b2cm_rec_50,
    (void*)&b2cm_rec_51,
    (void*)&b2cm_rec_52,
    (void*)&b2cm_rec_53,
    (void*)&b2cm_rec_54,
    (void*)&b2cm_rec_55,
    (void*)&b2cm_rec_56,
    (void*)&b2cm_rec_57,
    (void*)&b2cm_rec_58,
    (void*)&b2cm_rec_59,
    (void*)&b2cm_rec_60,
    (void*)&b2cm_rec_61,
    (void*)&b2cm_rec_62,
    (void*)&b2cm_rec_63,
    (void*)&b2cm_rec_64,
    (void*)&b2cm_rec_65,
    (void*)&b2cm_rec_66,
    (void*)&b2cm_rec_67,
    (void*)&b2cm_rec_68,
    (void*)&b2cm_rec_69,
    (void*)&b2cm_rec_70,
    (void*)&b2cm_rec_71,
    (void*)&b2cm_rec_72,
    (void*)&b2cm_rec_73,
    (void*)&b2cm_rec_74,
    (void*)&b2cm_rec_75,
    (void*)&b2cm_rec_76,
    (void*)&b2cm_rec_77,
    (void*)&b2cm_rec_78,
    (void*)&b2cm_rec_79,
    (void*)&b2cm_rec_80,
    (void*)&b2cm_rec_81,
    (void*)&b2cm_rec_82,
    (void*)&b2cm_rec_83,
    (void*)&b2cm_rec_84,
    (void*)&b2cm_rec_85,
    (void*)&b2cm_rec_86,
    (void*)&b2cm_rec_87,
    (void*)&b2cm_rec_88,
    (void*)&b2cm_rec_89,
    (void*)&b2cm_rec_90,
    (void*)&b2cm_rec_91,
    (void*)&b2cm_rec_92,
    (void*)&b2cm_rec_93,
    (void*)&b2cm_rec_94,
    (void*)&b2cm_rec_95,
    (void*)&b2cm_rec_96,
    (void*)&b2cm_rec_97,
    (void*)&b2cm_rec_98,
    (void*)&b2cm_rec_99,
    (void*)&b2cm_rec_100,
    (void*)&b2cm_rec_101,
    (void*)&b2cm_rec_102,
    (void*)&b2cm_rec_103,
    (void*)&b2cm_rec_104,
    (void*)&b2cm_rec_105,
    (void*)&b2cm_rec_106,
    (void*)&b2cm_rec_107,
    (void*)&b2cm_rec_108,
    (void*)&b2cm_rec_109,
    (void*)&b2cm_rec_110,
    (void*)&b2cm_rec_111,
    (void*)&b2cm_rec_112,
    (void*)&b2cm_rec_113,
    (void*)&b2cm_rec_114,
    (void*)&b2cm_rec_115,
    (void*)&b2cm_rec_116,
    (void*)&b2cm_rec_117,
    (void*)&b2cm_rec_118,
    (void*)&b2cm_rec_119,
    (void*)&b2cm_rec_120,
    (void*)&b2cm_rec_121,
    (void*)&b2cm_rec_122,
    (void*)&b2cm_rec_123,
    (void*)&b2cm_rec_124,
    (void*)&b2cm_rec_125,
    (void*)&b2cm_rec_126,
    (void*)&b2cm_rec_127,
    (void*)&b2cm_rec_128,
    (void*)&b2cm_rec_129,
    (void*)&b2cm_rec_130,
    (void*)&b2cm_rec_131,
    (void*)&b2cm_rec_132,
    (void*)&b2cm_rec_133,
    (void*)&b2cm_rec_134,
    (void*)&b2cm_rec_135,
    (void*)&b2cm_rec_136,
    (void*)&b2cm_rec_137,
    (void*)&b2cm_rec_138,
    (void*)&b2cm_rec_139,
    (void*)&b2cm_rec_140,
    (void*)&b2cm_rec_141,
    (void*)&b2cm_rec_142,
    (void*)&b2cm_rec_143,
    (void*)&b2cm_rec_144,
    (void*)&b2cm_rec_145,
    (void*)&b2cm_rec_146,
    (void*)&b2cm_rec_147,
    (void*)&b2cm_rec_148,
};

// ------------------------------------------------------------ virtual
std::vector<Preset> g_virtPreset[32];
int g_virtCount[32] = {};
std::string g_virtSpec[32];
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
template <int... Is>
void initVtableImpl(std::integer_sequence<int, Is...>) {
    ((g_vtbl[Is] = (void*)&virtStub<Is>), ...);
}
void initVtable() {
    initVtableImpl(std::make_integer_sequence<int, 32>{});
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
// batch65: entry-hook pola batch3 AddRemap/wave55 untuk
// sink tanpa slot GOT rev yang badan aslinya tak bisa
// jalan simetris (LoadPedStats se-TU PedStats.cpp rev
// direct-bl; LoadDefaultDecisionMaker mengalokasi
// CDecisionMakerTypes 0xF1C0 ke arena alloc fab15
// 0x8000 -> overflow mengorupsi g_out rev, batch64
// init log 502 vs 0 + fabdiff F15 -1). Hook kedua sisi
// ke perekam sink yang sama; klaim Initialise tetap
// teramati alloc+default+2 panggilan callee.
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
    void restore() {
        for (auto& h : hooks) h.restore();
        for (auto& p : patches) p.restore();
    }
    ~PatchSet() { restore(); }
};
struct GlobalRestore {
    bool active = false;
    void restore() {
        if (!active) return;
        active = false;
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
    ~GlobalRestore() { restore(); }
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
    g_callbackFn[0][0] = reinterpret_cast<void*>(base + 0x4F7258);
    g_callbackFn[1][0] = reinterpret_cast<void*>(base + 0x4F752C);
    g_callbackFn[0][1] = c.revNamedFn(
        "rev__ZN9CRenderer25ScanSectorList_ListModelsEii");
    g_callbackFn[1][1] = c.revNamedFn(
        "rev__ZN9CRenderer32ScanSectorList_ListModelsVisibleEii");
    for (auto& g : g_globals) {
        // Fail-closed: tabel nol (dynamic-init ter-neuter,
        // lihat struct Global) harus fail, bukan crash di
        // std::string("rev_") + nullptr di bawah.
        if (!g.name || !g.origAddr || !g.size) { ok = false; break; }
        g.storage[0] = reinterpret_cast<void*>(base + g.origAddr);
        g.storage[1] =
            c.revNamedFn((std::string("rev_") + g.name).c_str());
        g.shared = g.storage[1] == nullptr;
        if (g.shared) g.storage[1] = g.storage[0];
        for (void** slot : findGotSlots(claims[0].fn[0], g.name))
            if (*slot != g.storage[0]) ok = false;
        for (void** slot : findGotSlots(claims[0].fn[1], g.name))
            if (*slot != g.storage[0] && *slot != g.storage[1])
                ok = false;
        std::string rn = std::string("rev_") + g.name;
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
        // batch36: CDecisionMakerC2 tidak punya slot GOT
        // rev (direct/inline di libdtrev; TERAMATI reloc
        // audit) sehingga found[1]=0 memblokir semua case
        // sesudah fix RO batch35. Exclude simetris: kedua
        // sisi menjalankan badan ctor asli, bukan perekam
        // satu sisi. Tidak ada want script untuk sink ini.
        if (std::strcmp(g_sinks[s].mangled,
                        "_ZN14CDecisionMakerC2Ev") == 0)
            excluded = true;
        // batch44 (A/B batch43 d0 @3 + world @4):
        // ResolveReferences & CColModel::~CColModel
        // dipanggil se-TU di rev (Entity.cpp/ColModel)
        // sehingga direct/inline, lolos GOT recorder;
        // orig via PLT tercatat, rev langsung ke sink
        // berikutnya (CPlaceable::~ / CMatrix::~).
        // Exclude simetris: badan asli jalan kedua sisi
        // (state referensi/member tetap dibandingkan;
        // CMatrix member tercatat stack-tag).
        if (std::strcmp(g_sinks[s].mangled,
                        "_ZN7CEntity17ResolveReferencesEv") == 0 ||
            std::strcmp(g_sinks[s].mangled,
                        "_ZN9CColModelD1Ev") == 0)
            excluded = true;
        // batch49 (A/B batch48 fileloader): rev
        // ReloadPaths meng-inline LoadLine se-TU
        // (TERAMATI disasm rev: langsung ReadLine
        // handle preset 88 -> crash), orig ReloadPaths
        // PLT LoadLine -> sink preset. Exclude simetris:
        // badan LoadLine asli jalan kedua sisi dan
        // ReadLine/CheckForPump direkam di seberangnya
        // (pola batch4 loaders batch48).
        if (std::strcmp(g_sinks[s].mangled,
                        "_ZN11CFileLoader8LoadLineEy") == 0)
            excluded = true;
        // batch65: LoadPedStats/LoadDefaultDecisionMaker
        // selalu entry-hook kedua sisi (lihat EntryHook),
        // apa pun exclude case. Nama exclude lama
        // "_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv"
        // salah kelas (bukan simbol nyata) sehingga badan
        // asli jalan asimetris batch64.
        {
            uintptr_t hookAddr = 0;
            if (!std::strcmp(g_sinks[s].mangled,
                             "_ZN9CPedStats12LoadPedStatsEv"))
                hookAddr = 0x5605F8;
            else if (!std::strcmp(
                         g_sinks[s].mangled,
                         "_ZN29CDecisionMakerTypesFileLoader24"
                         "LoadDefaultDecisionMakerEv"))
                hookAddr = 0x560780;
            if (hookAddr) {
                void* targets[2] = {
                    reinterpret_cast<void*>(base + hookAddr),
                    c.revNamedFn((std::string("rev_") +
                                  g_sinks[s].mangled)
                                     .c_str())};
                for (int side = 0; side < 2; ++side) {
                    patches.hooks.emplace_back();
                    if (!patches.hooks.back().apply(
                            targets[side], g_recFn[s]))
                        ok = false;
                }
                continue;
            }
        }
        if (excluded) continue;
        int found[2] = {0, 0};
        for (int side = 0; side < 2; ++side) {
            std::string names[2] = {
                g_sinks[s].mangled,
                std::string("rev_") + g_sinks[s].mangled};
            for (int n = 0; n < 2; ++n) {
                if (side == 0 && n == 1) continue;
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
            // batch50: abort() badan klaim (init sig6
            // utuh) sama seperti exit: trap bernama.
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
    gw<uint8_t>("gCurCamColVars", 0, 5);
}
void resetScript() {
    fillFab();
    std::memset(g_sinkCount, 0, sizeof g_sinkCount);
    std::memset(g_virtCount, 0, sizeof g_virtCount);
    for (int i = 0; i < kNumSinks; ++i) g_presets[i].clear();
    for (int i = 0; i < 32; ++i) {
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
} // namespace b2cm
using namespace b2cm;

// ------------------------------------------------------------ D0
DT_TEST(batch2_coremath, batch2_coremath_d0,
        "_ZN6CDummyD0Ev",
        "_ZN7CEntityD0Ev",
        "_ZN7CCameraD0Ev",
        "_ZN9CPhysicalD0Ev",
        "_ZN10CPlaceableD0Ev") {
    static Claim claims[] = {
        {"_ZN6CDummyD0Ev", 0x4CA4B0},
        {"_ZN7CEntityD0Ev", 0x4CA72C},
        {"_ZN7CCameraD0Ev", 0x4B4BDC},
        {"_ZN9CPhysicalD0Ev", 0x4E0568},
        {"_ZN10CPlaceableD0Ev", 0x4EBEAC},
    };
    PatchSet patches;
    GlobalRestore grestore;
    if (!setupCase(c, claims, 5, patches, grestore, {},
                   "d0"))
        return;
    using D0Fn = void* (*)(void*);
    std::vector<Script> scripts = {
        {"d0 dummy+entity+camera",
         [] {
             poolSeed("_ZN6CPools13ms_pDummyPoolE", 14, 0, 13, 10, 3);
             at<uint8_t>(fab(13), 1) = 0x05;
             entitySeed(1, 1, 400, 0x81, 1, 2, 3, 9);
             entitySeed(2, 1, 401, 0x81, 4, 5, 6);
             at<uint8_t>(fab(2), 0x58) = 3;
             setPtr(1, 0x50, 2);
             g_virtSpec[9] = "p";
             std::memset(fab(3), 0, 0xDB0);
             seedVptr(fab(3));
             setPtr(3, 0x18, 10);
             for (int i = 0; i < 6; ++i)
                 at<float>(fab(3), 0x970 + i * 0x50) = 1.0f;
         },
         [](const std::vector<void*>& f) {
             void* r0 = callClaim<D0Fn>(
                 "CDummy::~CDummy", f[0], (void*)(fab(0) + 0x60));
             void* r1 = callClaim<D0Fn>("CEntity::~CEntity", f[1],
                                        (void*)fab(1));
             void* r2 = callClaim<D0Fn>("CCamera::~CCamera", f[2],
                                        (void*)fab(3));
             return ptrTag(r0) + "," + ptrTag(r1) + "," + ptrTag(r2);
         },
         {"CALL CDummy::~CDummy", "CEntity::~CEntity[sink](F0+96",
          // batch48: ResolveReferences excluded simetris
          // sejak batch44 (direct se-TU rev), want
          // batch47 mustahil terpenuhi.

          "CPlaceable::~CPlaceable[sink](F1",
          "CMatrix::~CMatrix[sink](F3+", "_ZdlPv[sink](F3"},
         {}},
        {"d0 physical shadow+placeable mat",
         [] {
             entitySeed(4, 4, 402, 0x81, 7, 8, 9);
             setPtr(4, 0x190, 5);
             setPtr(4, 0xD8, 6);
             entitySeed(7, 1, 403, 0, 10, 20, 30, 9);
             float* m = reinterpret_cast<float*>(fab(9));
             m[1] = 0.5f; m[5] = 0.8660254f;
             setPtr(9, 0x50, 7);
             setPtr(9, 0x58, 10);
             setPtr(9, 0x60, 11);
             setPtr(10, 0x60, 9);
             setPtr(11, 0x58, 9);
             gptr("gMatrixList", 0x200, 12);
             setPtr(12, 0x58, 9);
             gw<int32_t>("numMatrices", 0, 5);
             g_hookLabel = "_ZdlPv";
             g_hookAt = 2;
             g_hook = [] { at<uint8_t>(fab(7), 0x100) = 0x5A; };
         },
         [](const std::vector<void*>& f) {
             void* r0 = callClaim<D0Fn>("CPhysical::~CPhysical",
                                        f[3], (void*)fab(4));
             void* r1 = callClaim<D0Fn>("CPlaceable::~CPlaceable",
                                        f[4], (void*)fab(7));
             // batch52 TERAMATI disasm: D0 orig 0x4EBEAC
             // body ter-inline TANPA dummy-store m_pMat
             // (berakhir null); rev D0 memanggil D2 yang
             // dummy-store &gDummyMatrix. Objek sudah
             // bebas; normalisasi kata itu, bukan oracle.
             at<void*>(fab(7), 0x18) = nullptr;
             return ptrTag(r0) + "," + ptrTag(r1);
         },
         {"ReturnRealTimeShadow", "Flush", "CEntity::~CEntity[sink](F4",
          "CALL CPlaceable::~CPlaceable", "_ZdlPv[sink](F7"},
         {"CMatrix::~CMatrix"}},
        {"d0 physical no shadow+placeable no mat",
         [] {
             entitySeed(4, 4, 402, 0x81, 7, 8, 9);
             setPtr(4, 0x190, -1);
             setPtr(4, 0xD8, -1);
             entitySeed(7, 1, 403, 0, 10, 20, 30);
         },
         [](const std::vector<void*>& f) {
             void* r0 = callClaim<D0Fn>("CPhysical::~CPhysical",
                                        f[3], (void*)fab(4));
             void* r1 = callClaim<D0Fn>("CPlaceable::~CPlaceable",
                                        f[4], (void*)fab(7));
             // batch53: normalisasi sama seperti skrip
             // sebelumnya (D0 orig tanpa dummy-store,
             // rev dummy-store); A/B batch52 skrip ini
             // F7+0x18 orig 0 rev &gDummyMatrix dan
             // VIRT@72 hilang di rev.
             at<void*>(fab(7), 0x18) = nullptr;
             // batch54: seed ulang vptr fabrikasi sesudah
             // D0 CPlaceable (orig tidak me-reset vptr,
             // rev me-reset) agar state vptr simetris.
             // batch55 TERAMATI A/B batch53+54: log+state
             // +ret kedua sisi IDENTIK dan satu-satunya
             // failure want-missing VIRT@72 -- want hanya
             // dicek di log ORIG (runScripts joined =
             // logs[0]), jadi orig pun tidak dispatch
             // virtual DeleteRwObject lewat vtable
             // fabrikasi (m_pRwObject null + devirtualisasi
             // destruktor kedua sisi). Want mustahil itu
             // dicabut; klaim CEntity D0 tetap dipanggil
             // literal dan dibandingkan log/state/ret.
             seedVptr(fab(7));
             void* r2 = callClaim<D0Fn>("CEntity::~CEntity", f[1],
                                        (void*)fab(7));
             return ptrTag(r0) + "," + ptrTag(r1) + "," + ptrTag(r2);
         },
         {"CALL CPhysical::~CPhysical",
          "CALL CPlaceable::~CPlaceable",
          "CALL CEntity::~CEntity"},
         {"ReturnRealTimeShadow"}},
    };
    runScripts(c, claims, 5, scripts, "d0");
}

// ------------------------------------------------------------ init
DT_TEST(batch2_coremath, batch2_coremath_init,
        "_ZN14SurfaceInfos_c4InitEv",
        "_ZN9CPedStats10InitialiseEv",
        "_ZN12CUserDisplay7ProcessEv",
        "_ZN4CHud10InitialiseEv") {
    static Claim claims[] = {
        {"_ZN14SurfaceInfos_c4InitEv", 0x4FFD78},
        {"_ZN9CPedStats10InitialiseEv", 0x55D410},
        {"_ZN12CUserDisplay7ProcessEv", 0x504CB8},
        {"_ZN4CHud10InitialiseEv", 0x55C1C8},
    };
    PatchSet patches;
    GlobalRestore grestore;
    // batch52: batch51 case ini crash sig6 utuh tanpa
    // nama skrip (di luar guard runScripts). Checkpoint
    // + run per skrip + teardown ter-guard di bawah
    // melokalisasi abort: setup/skrip/teardown.
    c.check(true, "init checkpoint sebelum setupCase");
    if (!setupCase(
            c, claims, 4, patches, grestore,
            {"_ZN14SurfaceInfos_c18LoadAdhesiveLimitsEv",
             "_ZN14SurfaceInfos_c16LoadSurfaceInfosEv",
             "_ZN14SurfaceInfos_c21LoadSurfaceAudioInfosEv",
             "_ZN9CPedStats12LoadPedStatsEv",
             "_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv",
             "_ZN10CPlaceName7ProcessEv",
             // batch66: GetPositionRelativeToOutsideWorld
             // tidak tercatat di orig (batch65 init
             // userdisplay+hud #0 logdiff@1/7,8 orig
             // FindSmallestZoneForPosition(pos=10,20,5)
             // vs rev GetPositionRelativeToOutsideWorld
             // lalu Find; wave74 w74_place_proc pola sama
             // sejak 19 Des): orig meng-inline/tidak
             // memanggilnya di PlaceName::Process, rev
             // PLT sink. Exclude simetris: badan asli
             // kedua sisi, stack entry-exit kosong ->
             // pos utuh, Find arg sama. Offset outside-
             // world tetap teruji wave74 (di luar slice).
             "_ZN17CEntryExitManager33"
             "GetPositionRelativeToOutsideWorldER7CVector",
             // batch49: ReInitialise ter-inline di rev
             // CHud::Initialise (TERAMATI disasm rev
             // 0xFA75A4 ukuran 0x334, tanpa call),
             // orig PLT sink. Exclude simetris: badan
             // asli kedua sisi.
             "_ZN4CHud12ReInitialiseEv"},
            "init"))
        return;
    c.check(true, "init checkpoint sesudah setupCase");
    using VoidFn = void (*)(void*);
    // batch64: baris surfinfo dilengkapi 29 int (format
    // sscanf LoadSurfaceInfos). Baris lama TARMAC 25 int /
    // GRASS 27 int: sscanf berhenti di token bullet,
    // sisa lokal (canClimb/bullet) sampah stack beda sisi
    // (batch63 fabdiff F0+0xa0 canClimb orig 1 rev 0).
    // Skidmark MUDDY orig=1 juga difix di SurfaceInfos.cpp.
    std::vector<Script> scripts = {
        {"init surface+pedstats #0 SurfaceInfos_c::Init",
         [] {
             std::memset(fab(0), 0xAA, 0xC00);
             pInt("CFileMgr::OpenFile", {77, 77, 77, 77});
             g_lines = {
                 "; adhesive", "RUBBER 1.0", "HARD - 0.5", "",
                 nullptr,
                 "# surface",
                 "TARMAC ROAD 0.9 1.0 DEFAULT NONE 0 0 0 0 0 0 0 0 "
                 "0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 SPARKS",
                 "GRASS_SHORT_LUSH LOOSE 0.5 0.8 MUDDY SPARKS 1 0 "
                 "1 0 0 1 0 0 0 0 1 1 2 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 WOOD",
                 nullptr,
                 "TARMAC 1 0 0 0 0 0 0 0 0",
                 "GRASS_SHORT_LUSH 0 1 0 0 0 0 0 1 0",
                 nullptr,
                 "# pedstats",
                 "PLAYER 20 15 50 50 50 50 1 1 0 0",
                 "COP 30 25 60 60 60 60 2 1 0 1",
                 nullptr,
             };
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("SurfaceInfos_c::Init", f[0],
                           [](void* fn) {
                               reinterpret_cast<VoidFn>(fn)(
                                   (void*)fab(0));
                           });
             return std::string("ok");
         },
         {"CALL SurfaceInfos_c::Init"}, {"asing"}},
        {"init surface+pedstats #1 CPedStats::Initialise",
         [] {
             std::memset(fab(0), 0xAA, 0xC00);
             pInt("CFileMgr::OpenFile", {77, 77, 77, 77});
             g_lines = {
                 "; adhesive", "RUBBER 1.0", "HARD - 0.5", "",
                 nullptr,
                 "# surface",
                 "TARMAC ROAD 0.9 1.0 DEFAULT NONE 0 0 0 0 0 0 0 0 "
                 "0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 SPARKS",
                 "GRASS_SHORT_LUSH LOOSE 0.5 0.8 MUDDY SPARKS 1 0 "
                 "1 0 0 1 0 0 0 0 1 1 2 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 WOOD",
                 nullptr,
                 "TARMAC 1 0 0 0 0 0 0 0 0",
                 "GRASS_SHORT_LUSH 0 1 0 0 0 0 0 1 0",
                 nullptr,
                 "# pedstats",
                 "PLAYER 20 15 50 50 50 50 1 1 0 0",
                 "COP 30 25 60 60 60 60 2 1 0 1",
                 nullptr,
             };
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CPedStats::Initialise", f[1],
                           [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             return std::string("ok");
         },
         {"CALL CPedStats::Initialise",
          "CPedStats::LoadPedStats[sink]",
          "CDecisionMakerTypesFileLoader::"
          "LoadDefaultDecisionMaker[sink]"},
         {"asing"}},
        {"init userdisplay+hud #0 CUserDisplay::Process",
         [] {
             entitySeed(1, 3, 7, 0x81, 10, 20, 5, 9);
             at<uint8_t>(fab(1), 0x585) = 1;
             entitySeed(2, 2, 400, 0x81, 10, 20, 5);
             setPtr(1, 0x708, 2);
             gptr("_ZN6CWorld7PlayersE", 0, 1);
             gw<uint8_t>("_ZN6CWorld13PlayerInFocusE", 0, 0);
             modelSeed(3, 0, 255, 100);
             std::strcpy(reinterpret_cast<char*>(fab(3) + 0x62),
                         "admiral");
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 400 * 8, 3);
             pFab("CText::Get", {{4, 0}});
             std::strcpy(reinterpret_cast<char*>(fab(4)), "Admiral");
             // PlaceName pNavZone +0 (PlaceName.h);
             // +0x20 lama menulis ke OnscnTimer.
             gptr("_ZN12CUserDisplay9PlaceNameE", 0, 5);
             at<uint32_t>(fab(5), 0) = 0;
             pFab("CTheZones::FindSmallestZoneForPosition", {{5, 0}});
             pFab("CZone::GetTranslatedName", {{6, 0}});
             std::strcpy(reinterpret_cast<char*>(fab(6)), "Zone");
             g_posRelWrite = true;
             g_posRelVec[0] = 10; g_posRelVec[1] = 20;
             g_posRelVec[2] = 5;
             pInt("CTxdStore::AddTxdSlot", {7});
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CUserDisplay::Process", f[2],
                           [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             return std::string("ok");
         },
         {"CALL CUserDisplay::Process"}, {}},
        {"init userdisplay+hud #1 CHud::Initialise",
         [] {
             entitySeed(1, 3, 7, 0x81, 10, 20, 5, 9);
             at<uint8_t>(fab(1), 0x585) = 1;
             entitySeed(2, 2, 400, 0x81, 10, 20, 5);
             setPtr(1, 0x708, 2);
             gptr("_ZN6CWorld7PlayersE", 0, 1);
             gw<uint8_t>("_ZN6CWorld13PlayerInFocusE", 0, 0);
             modelSeed(3, 0, 255, 100);
             std::strcpy(reinterpret_cast<char*>(fab(3) + 0x62),
                         "admiral");
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 400 * 8, 3);
             pFab("CText::Get", {{4, 0}});
             std::strcpy(reinterpret_cast<char*>(fab(4)), "Admiral");
             // PlaceName pNavZone +0 (PlaceName.h);
             // +0x20 lama menulis ke OnscnTimer.
             gptr("_ZN12CUserDisplay9PlaceNameE", 0, 5);
             at<uint32_t>(fab(5), 0) = 0;
             pFab("CTheZones::FindSmallestZoneForPosition", {{5, 0}});
             pFab("CZone::GetTranslatedName", {{6, 0}});
             std::strcpy(reinterpret_cast<char*>(fab(6)), "Zone");
             g_posRelWrite = true;
             g_posRelVec[0] = 10; g_posRelVec[1] = 20;
             g_posRelVec[2] = 5;
             pInt("CTxdStore::AddTxdSlot", {7});
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CHud::Initialise", f[3],
                           [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             return std::string("ok");
         },
         {"CALL CHud::Initialise"}, {}},
        {"init userdisplay on foot",
         [] {
             entitySeed(1, 3, 7, 0x81, 10, 20, 5, 9);
             at<uint8_t>(fab(1), 0x585) = 0;
             gptr("_ZN6CWorld7PlayersE", 0, 1);
             gptr("_ZN12CUserDisplay9PlaceNameE", 0, -1);
             pNull("CTheZones::FindSmallestZoneForPosition");
             g_posRelWrite = true;
             g_posRelVec[0] = 10; g_posRelVec[1] = 20;
             g_posRelVec[2] = 5;
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CUserDisplay::Process", f[2],
                           [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             return std::string("ok");
         },
         // CCurrentVehicle::Process selalu tail-call
         // SetVehicleName (null saat jalan kaki),
         // jadi bukan absent.
         {"CALL CUserDisplay::Process", "SetZoneName",
          "SetVehicleName"},
         {}},
    };
    for (size_t i = 0; i < scripts.size(); ++i) {
        // batch56: guard luar per skrip (lihat handler).
        crashInstall();
        g_crashOuter = 1;
        if (sigsetjmp(g_crashJmpOuter, 1) == 0) {
            runScripts(c, claims, 4, {scripts[i]}, "init");
            g_crashOuter = 0;
            c.check(true,
                    (std::string("init checkpoint sesudah ") +
                     scripts[i].name)
                        .c_str());
        } else {
            g_crashOuter = 0;
            g_crashArmed = 0;
            g_inClaim = false;
            g_inRecorder = false;
            c.check(false,
                    (std::string("init crash luar ") +
                     scripts[i].name + " sig" +
                     num((long long)g_crashSig) + " last=" +
                     g_crashLast)
                        .c_str());
        }
        crashRestore();
    }
    // Teardown manual ter-guard: crash restore global/
    // patch jadi fail bernama, bukan crash case utuh;
    // destruktor sesudahnya no-op (active=false, patch
    // ok=false; saat crash daftar dikosongkan agar
    // destruktor tidak mengulang restore yang crash).
    crashInstall();
    if (sigsetjmp(g_crashJmp, 1) == 0) {
        g_crashArmed = 1;
        crashStage("init teardown");
        grestore.restore();
        patches.restore();
        g_crashArmed = 0;
        c.check(true, "init checkpoint teardown");
    } else {
        g_crashArmed = 0;
        grestore.active = false;
        patches.patches.clear();
        c.check(false,
                (std::string("init crash teardown sig") +
                 num((long long)g_crashSig) + " last=" +
                 g_crashLast)
                    .c_str());
    }
    crashRestore();
}
// ------------------------------------------------------------ fileloader
DT_TEST(batch2_coremath, batch2_coremath_fileloader,
        "_ZN11CFileLoader10LoadObjectEPKc",
        "_ZN11CFileLoader14LoadTimeObjectEPKc",
        "_ZN11CFileLoader11ReloadPathsEPKc",
        "_ZN11CFileLoader21SetRelatedModelInfoCBEP8RpAtomicPv") {
    static Claim claims[] = {
        {"_ZN11CFileLoader10LoadObjectEPKc", 0x5547BC},
        {"_ZN11CFileLoader14LoadTimeObjectEPKc", 0x554970},
        {"_ZN11CFileLoader11ReloadPathsEPKc", 0x556344},
        {"_ZN11CFileLoader21SetRelatedModelInfoCBEP8RpAtomicPv",
         0x4D0364},
    };
    PatchSet patches;
    GlobalRestore grestore;
    if (!setupCase(c, claims, 4, patches, grestore,
                   {"_ZN11CFileLoader26SetAtomicModelInfoFlagsEP23"
                    "CAtomicModelInfoPKc",
                    "_ZN11CFileLoader15LoadPedPathNodeEPKcii",
                    "_ZN11CFileLoader15LoadCarPathNodeEPKciib",
                    "_ZN11CFileLoader16GetNameAndDamageEPKcS1_Pb"},
                   "fileloader"))
        return;
    using LoadFn = int32_t (*)(const char*);
    std::vector<Script> scripts = {
        {"fileloader loadobject plain+damage+lod",
         [] {
             modelSeed(3, 0, 255, 0);
             pFab("CModelInfo::AddAtomicModel", {{3, 0}, {3, 0}});
             pFab("CModelInfo::AddDamageAtomicModel", {{3, 0}});
             pInt("CKeyGen::GetUppercaseKey", {12345, 12346, 12347});
             pStr("CStreaming::GetModelCDName", {"gta3", "gta3", "gta3"});
             g_hookLabel = "_ZN10CModelInfo14AddAtomicModelEi";
             g_hookAt = 1;
             g_hook = [] { at<uint8_t>(fab(3), 0x90) = 0x5A; };
         },
         [](const std::vector<void*>& f) {
             int32_t a = callClaim<LoadFn>(
                 "CFileLoader::LoadObject", f[0],
                 "400 admiral admiral 100.0 0");
             int32_t b = callClaim<LoadFn>(
                 "CFileLoader::LoadObject", f[0],
                 "401 door door 50.0 4096");
             int32_t d = callClaim<LoadFn>(
                 "CFileLoader::LoadObject", f[0],
                 "402 a b 2 10.0 20.0 1");
             int32_t e = callClaim<LoadFn>(
                 "CFileLoader::LoadObject", f[0], "bad");
             return num(a) + "," + num(b) + "," + num(d) + "," +
                    num(e);
         },
         {"CALL CFileLoader::LoadObject", "AddAtomicModel",
          "AddDamageAtomicModel", "SetTexDictionary"},
         {}},
        {"fileloader loadtimeobject",
         [] {
             modelSeed(3, 0, 255, 0);
             modelSeed(4, 0, 255, 0);
             pFab("CModelInfo::AddTimeModel", {{3, 0}, {3, 0}});
             g_virtSpec[6] = "p";
             virtPreset(6, {Preset{0, 5, 0, nullptr, 0, {0, 0, 0}},
                            Preset{0, 5, 0, nullptr, 0, {0, 0, 0}}});
             pInt("CKeyGen::GetUppercaseKey", {222, 223});
             pStr("CStreaming::GetModelCDName", {"gta3", "gta3"});
             pFab("CTimeInfo::FindOtherTimeModel", {{4, 0}});
             pNull("CTimeInfo::FindOtherTimeModel");
         },
         [](const std::vector<void*>& f) {
             int32_t a = callClaim<LoadFn>(
                 "CFileLoader::LoadTimeObject", f[1],
                 "403 a b 100.0 0 6 18");
             int32_t b = callClaim<LoadFn>(
                 "CFileLoader::LoadTimeObject", f[1],
                 "404 a b 100.0 0 18 6");
             return num(a) + "," + num(b);
         },
         {"CALL CFileLoader::LoadTimeObject", "AddTimeModel",
          "VIRT@48[sink](F3", "FindOtherTimeModel"},
         {}},
        {"fileloader reloadpaths ped+car+boat",
         [] {
             pInt("CFileMgr::OpenFile", {88});
             // batch50 TERAMATI disasm ReloadPaths
             // 0x556344: pathNode hanya reset sesudah
             // 12 node, bukan di end/path. Seksi <12
             // node membuat header berikutnya terparse
             // sebagai node (f3 tak terinisialisasi,
             // StoreNodeInfoCar tak pernah). Pad 12.
             g_lines = {"# paths", "path", "0 3 pedpath"};
             for (int i = 0; i < 12; ++i)
                 g_lines.push_back(
                     "1 2 1 100.0 200.0 10.0 0.5 0 0 0 5 1.0 1");
             g_lines.push_back("end");
             g_lines.push_back("path");
             g_lines.push_back("1 4 carpath");
             for (int i = 0; i < 12; ++i)
                 g_lines.push_back(
                     "1 2 1 100.0 200.0 10.0 0.5 3 4 5 7 2.0 1");
             g_lines.push_back("end");
             g_lines.push_back("path");
             g_lines.push_back("2 5 boatpath");
             for (int i = 0; i < 12; ++i)
                 g_lines.push_back(
                     "1 2 1 100.0 200.0 10.0 0.5 3 4 5 7 2.0 1");
             g_lines.push_back("end");
             g_lines.push_back(nullptr);
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CFileLoader::ReloadPaths", f[2],
                           [](void* fn) {
                               reinterpret_cast<void (*)(const char*)>(
                                   fn)("data\\paths.dat");
                           });
             return std::string("ok");
         },
         {"CALL CFileLoader::ReloadPaths",
          "AllocatePathFindInfoMem", "StoreNodeInfoPed",
          "StoreNodeInfoCar", "CloseFile"},
         {}},
        {"fileloader setrelated damaged+plain",
         [] {
             modelSeed(3, 0, 255, 100);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 400 * 8, 3);
             gw<int32_t>("_ZL23gpRelatedModelInfoIndex", 0, 400);
             std::memset(fab(1), 0, 0x100);
             setPtr(1, 8, 2);
             std::memset(fab(6), 0, 0x100);
             g_virtSpec[2] = "p";
             virtPreset(2, {Preset{0, 3, 0, nullptr, 0, {0, 0, 0}},
                            Preset{0, 3, 0, nullptr, 0, {0, 0, 0}}});
             g_virtSpec[3] = "p";
             virtPreset(3, {Preset{0, 3, 0, nullptr, 0, {0, 0, 0}}});
             g_virtSpec[16] = "pp";
             pStr("GetFrameNodeName", {"door_dam", "wheel"});
             pFab("RwFrameCreate", {{7, 0}, {7, 0}});
         },
         [](const std::vector<void*>& f) {
             using CbFn = void* (*)(void*, void*);
             void* a = callClaim<CbFn>(
                 "CFileLoader::SetRelatedModelInfoCB", f[3],
                 (void*)fab(1), (void*)fab(6));
             void* b = callClaim<CbFn>(
                 "CFileLoader::SetRelatedModelInfoCB", f[3],
                 (void*)fab(1), (void*)fab(6));
             return ptrTag(a) + "," + ptrTag(b);
         },
         {"CALL CFileLoader::SetRelatedModelInfoCB",
          "VIRT@16[sink](F3", "SetDamagedAtomic",
          "VIRT@128[sink](F3", "RpClumpRemoveAtomic",
          "SetModelInfoIndex"},
         {}},
    };
    runScripts(c, claims, 4, scripts, "fileloader");
}

// ------------------------------------------------------------ world
DT_TEST(batch2_coremath, batch2_coremath_world,
        "_ZN6CWorld14SetWorldOnFireEffffP7CEntity",
        "_ZN6CWorld15SprayPaintWorldER7CVectorS1_fb",
        "_ZN6CWorld19CallOffChaseForAreaEffff",
        "_ZN6CWorld33CallOffChaseForAreaSectorListPedsER8CPtrListffffffff") {
    static Claim claims[] = {
        {"_ZN6CWorld14SetWorldOnFireEffffP7CEntity", 0x50FB8C},
        {"_ZN6CWorld15SprayPaintWorldER7CVectorS1_fb", 0x50FEA4},
        {"_ZN6CWorld19CallOffChaseForAreaEffff", 0x5116E8},
        {"_ZN6CWorld33CallOffChaseForAreaSectorListPedsER8CPtrListffffffff",
         0x511AC8},
    };
    PatchSet patches;
    GlobalRestore grestore;
    if (!setupCase(
            c, claims, 4, patches, grestore,
            {"_ZN6CWorld22TestSphereAgainstWorldER7CVectorfP7CEntityb"
             "PP7CEntity",
             "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPslPP7CEntity"
             "bbbbbb",
             "_ZN6CWorld14ClearScanCodesEv",
             "_ZN6CWorld36CallOffChaseForAreaSectorListVehiclesER8"
             "CPtrListffffffff"},
            "world"))
        return;
    using FireFn = void (*)(float, float, float, float, void*);
    using SprayFn = int32_t (*)(const float*, float*, float, bool);
    std::vector<Script> scripts = {
        {"world fire hit+spray complete",
         [] {
             entitySeed(1, 1, 400, 0x81, 0, 0, 0, 9);
             float* m = reinterpret_cast<float*>(fab(9));
             m[4] = 0.0f; m[5] = 1.0f; m[6] = 0.0f;
             nodeSeed(11, 1);
             sectorList(60, 60, 0, 11);
             modelSeed(3, 0, 255, 100, 4);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 400 * 8, 3);
             pVec("CEntity::GetBoundCentre", {{0, 0, 0}});
             pFab("CEntity::GetColModel", {{4, 0}});
             pInt("CCollision::ProcessColModels", {1});
             pInt("CFireManager::GetNumFiresInRange", {0});
             pInt("CTagManager::IsTag", {1});
             pInt("CTagManager::GetAlpha", {247});
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CWorld::SetWorldOnFire", f[0],
                           [](void* fn) {
                               reinterpret_cast<FireFn>(fn)(
                                   0, 0, 0, 2.0f, (void*)fab(2));
                           });
             float pos[3] = {0, 0, 0}, up[3] = {0, 0, 0};
             int32_t r = callClaim<SprayFn>(
                 "CWorld::SprayPaintWorld", f[1], pos, up, 2.0f,
                 true);
             return num(r) + "," + vecTag(up);
         },
         {"CALL CWorld::SetWorldOnFire", "StartFire",
          "CALL CWorld::SprayPaintWorld", "SetAlpha"},
         {}},
        {"world fire miss+existing spray partial",
         [] {
             entitySeed(1, 1, 400, 0x81, 0, 0, 0, 9);
             nodeSeed(11, 1);
             sectorList(60, 60, 0, 11);
             modelSeed(3, 0, 255, 100, 4);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 400 * 8, 3);
             pVec("CEntity::GetBoundCentre", {{0, 0, 0}});
             pFab("CEntity::GetColModel", {{4, 0}});
             pInt("CCollision::ProcessColModels", {1});
             pInt("CFireManager::GetNumFiresInRange", {2});
             pInt("CTagManager::IsTag", {1});
             pInt("CTagManager::GetAlpha", {100});
             g_hookLabel =
                 "_ZN12CFireManager18GetNumFiresInRangeEP7CVectorf";
             g_hook = [] { at<uint8_t>(fab(1), 0x100) = 0x5A; };
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CWorld::SetWorldOnFire", f[0],
                           [](void* fn) {
                               reinterpret_cast<FireFn>(fn)(
                                   500, 500, 0, 2.0f, nullptr);
                           });
             callClaimVoid("CWorld::SetWorldOnFire", f[0],
                           [](void* fn) {
                               reinterpret_cast<FireFn>(fn)(
                                   0, 0, 0, 2.0f, nullptr);
                           });
             float pos[3] = {0, 0, 0}, up[3] = {0, 0, 0};
             int32_t r = callClaim<SprayFn>(
                 "CWorld::SprayPaintWorld", f[1], pos, up, 2.0f,
                 true);
             return num(r);
         },
         {"GetNumFiresInRange", "SetAlpha"},
         {"StartFire"}},
        {"world calloff chase area+peds direct",
         [] {
             entitySeed(1, 2, 400, 0x81, 0, 0, 0, 9);
             at<uint8_t>(fab(1), 0x568) = 1;
             at<uint8_t>(fab(1), 0x4EA) = 2;
             entitySeed(2, 3, 7, 0x81, 0, 0, 0);
             std::memset(fab(2) + 0x500, 0, 0x300);
             setPtr(2, 0x538, 8); // intelligence
             std::memset(fab(8), 0, 0x200);
             at<uint32_t>(fab(2), 0x720) = 6;
             nodeSeed(11, 1);
             sectorList(60, 60, 2, 11);
             nodeSeed(12, 2);
             sectorList(60, 60, 3, 12);
             entitySeed(3, 3, 7, 0x81, 0, 0, 0);
             pFab("FindPlayerPed", {{3, 0}, {3, 0}, {3, 0}});
             pNull("FindPlayerVehicle");
             std::memset(fab(4), 0, 0x100);
             setPtr(4, 0x20, 3);
             pFab("CTaskManager::FindActiveTaskByType",
                  {{4, 0}, {4, 0}});
             pInt("CPed::IsAlive", {1, 1});
             std::memset(fab(5), 0, 0x100);
             setPtr(5, 0x30, 6);
             std::memset(fab(6), 0, 0x100);
             at<int16_t>(fab(6), 0) = 1;
             setPtr(6, 8, 7);
             float* sph = reinterpret_cast<float*>(fab(7));
             sph[0] = sph[1] = sph[2] = 0;
             sph[3] = 2.0f;
             pFab("CEntity::GetColModel", {{5, 0}});
         },
         [](const std::vector<void*>& f) {
             using AreaFn = void (*)(float, float, float, float);
             callClaimVoid("CWorld::CallOffChaseForArea", f[2],
                           [](void* fn) {
                               reinterpret_cast<AreaFn>(fn)(
                                   -10, -10, 10, 10);
                           });
             // direct call claim rantai: list fabrikasi
             // 13 -> node 12 -> ped 2. batch51: lama
             // list=fab12 (node) membuat head=fab2 dan
             // entitas=VT (GetPedsGroup VT+0 orig).
             setPtr(13, 0, 12);
             at<uint16_t>(fab(2), 0x48) = 0;
             callClaimVoid(
                 "CWorld::CallOffChaseForAreaSectorListPeds", f[3],
                 [](void* fn) {
                     reinterpret_cast<void (*)(void*, float, float,
                                                float, float, float,
                                                float, float, float)>(
                         fn)((void*)fab(13), -20, -20, 20, 20, -10,
                             -10, 10, 10);
                 });
             return std::string("ok");
         },
         {"CALL CWorld::CallOffChaseForArea", "RemovePursuitCop",
          "CALL CWorld::CallOffChaseForAreaSectorListPeds"},
         {}},
    };
    runScripts(c, claims, 4, scripts, "world");
}
// ------------------------------------------------------------ renderer
DT_TEST(batch2_coremath, batch2_coremath_renderer,
        "_ZN9CRenderer21ProcessLodRenderListsEv",
        "_ZN9CRenderer28ScanSectorList_RequestModelsEii",
        "_ZN9CRenderer16RenderOneNonRoadEP7CEntity",
        "_ZN9CRenderer24RenderFirstPersonVehicleEv",
        "_ZN9CRenderer19GetObjectsInFrustumEPP7CEntityfP11RwMatrixTag") {
    static Claim claims[] = {
        {"_ZN9CRenderer21ProcessLodRenderListsEv", 0x4F47F4},
        {"_ZN9CRenderer28ScanSectorList_RequestModelsEii", 0x4F6BE0},
        {"_ZN9CRenderer16RenderOneNonRoadEP7CEntity", 0x4F56E0},
        {"_ZN9CRenderer24RenderFirstPersonVehicleEv", 0x4F5838},
        {"_ZN9CRenderer19GetObjectsInFrustumEPP7CEntityfP11RwMatrixTag",
         0x4F76AC},
    };
    PatchSet patches;
    GlobalRestore grestore;
    if (!setupCase(
            c, claims, 5, patches, grestore,
            {"_ZN9CRenderer23AddEntityToRenderListEP7CEntityf",
             "_ZN9CRenderer21ShouldModelBeStreamedEP7CEntityRK7CVectorf",
             "_ZN9CRenderer25ScanSectorList_ListModelsEii",
             "_ZN9CRenderer32ScanSectorList_ListModelsVisibleEii"},
            "renderer"))
        return;
    std::vector<Script> scripts = {
        {"renderer lod lists+request models",
         [] {
             // Bit 15: AddEntityToRenderList orig
             // 0x4F640C tbnz #15 -> InsertEntityIntoSortedList.
             entitySeed(1, 1, 400, 0x8081, 0, 0, 0, 9);
             entitySeed(2, 1, 401, 0x01, 0, 0, 0);
             entitySeed(3, 1, 402, 0x81, 0, 0, 0);
             at<uint8_t>(fab(3), 0x58) = 1;
             at<int8_t>(fab(3), 0x59) = 1;
             setPtr(1, 0x50, 3);
             setPtr(1, 0x20, 4); // RwObject
             modelSeed(5, 0, 255, 100, 6);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 400 * 8, 5);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 401 * 8, 5);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 402 * 8, 5);
             // batch49: base daftar LOD orig/rev =
             // PC_Scratch+0x60 (TERAMATI disasm orig
             // 0x4F481C add x8,x19,#0x60), end =
             // ms_pLodRenderList. Seed lama menaruh
             // entri di fab10 + end fab10+32: loop
             // base..end menyeberang memori -> crash
             // kedua sisi sebelum sink.
             gw<void*>("PC_Scratch", 0x60, (void*)fab(1));
             gw<float>("PC_Scratch", 0x68, 10.0f);
             gw<void*>("PC_Scratch", 0x70, (void*)fab(2));
             gw<float>("PC_Scratch", 0x78, 20.0f);
             {
                 int scratch = globalId("PC_Scratch");
                 int lod = globalId(
                     "_ZN9CRenderer17ms_pLodRenderListE");
                 for (int s = 0; s < 2; ++s)
                     if (s == 0 || !g_globals[lod].shared)
                         at<void*>(g_globals[lod].storage[s],
                                   0) =
                             static_cast<unsigned char*>(
                                 g_globals[scratch].storage[s]) +
                             0x80;
             }
             gw<int32_t>("_ZN9CRenderer19ms_nNoOfVisibleLodsE", 0, 0);
             gw<int32_t>("_ZN9CRenderer23ms_nNoOfVisibleEntitiesE", 0,
                         0);
             nodeSeed(11, 1);
             sectorList(60, 60, 0, 11);
             nodeSeed(12, 2);
             sectorList(60, 60, 1, 12);
             gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 0, 0);
             gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 4, 0);
             gw<float>("_ZN9CRenderer20ms_vecCameraPositionE", 8, 0);
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CRenderer::ProcessLodRenderLists", f[0],
                           [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             callClaimVoid("CRenderer::ScanSectorList_RequestModels",
                           f[1], [](void* fn) {
                               reinterpret_cast<void (*)(int, int)>(
                                   fn)(60, 60);
                           });
             callClaimVoid("CRenderer::ScanSectorList_RequestModels",
                           f[1], [](void* fn) {
                               reinterpret_cast<void (*)(int, int)>(
                                   fn)(-1, 200);
                           });
             return std::string("ok");
         },
         {"CALL CRenderer::ProcessLodRenderLists",
          "InsertEntityIntoSortedList",
          "CALL CRenderer::ScanSectorList_RequestModels"},
         {}},
        {"renderer render one vehicle+first person",
         [] {
             entitySeed(1, 2, 400, 0x81, 0, 0, 0);
             setPtr(1, 0x20, 4);
             g_virtSpec[18] = "p";
             g_virtSpec[19] = "p";
             g_virtSpec[20] = "p";
             virtPreset(20, {Preset{1, -1, 0, nullptr, 0, {0, 0, 0}},
                             Preset{1, -1, 0, nullptr, 0, {0, 0, 0}}});
             g_virtSpec[21] = "pi";
             gptr("_ZN9CRenderer21m_pFirstPersonVehicleE", 0, 1);
             entitySeed(2, 3, 7, 0x81, 0, 0, 0);
             std::memset(fab(2) + 0x700, 0, 0x200);
             at<uint8_t>(fab(2), 0x8DC) = 0;
             at<int32_t>(fab(2), 0x730) = 0x1C;
             gptr("_ZN6CWorld7PlayersE", 0, 2);
             gw<uint8_t>("_ZN12CPostEffects14m_bNightVisionE", 0, 0);
             gw<uint8_t>("_ZN12CPostEffects17m_bInfraredVisionE", 0, 0);
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CRenderer::RenderOneNonRoad", f[2],
                           [](void* fn) {
                               reinterpret_cast<void (*)(void*)>(fn)(
                                   (void*)fab(1));
                           });
             callClaimVoid("CRenderer::RenderFirstPersonVehicle",
                           f[3], [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             return std::string("ok");
         },
         {"CALL CRenderer::RenderOneNonRoad", "VIRT@160[sink](F1",
          "VIRT@152[sink](F1", "SetupVehicleVariables",
          "RenderAlphaAtomics",
          "CALL CRenderer::RenderFirstPersonVehicle",
          "RwRenderStateSet[sink](30,"},
         {}},
        {"renderer render one building+frustum",
         [] {
             entitySeed(1, 1, 400, 0x81, 0, 0, 0, 9);
             g_virtSpec[19] = "p";
             g_virtSpec[20] = "p";
             virtPreset(20, {Preset{0, -1, 0, nullptr, 0, {0, 0, 0}}});
             g_virtSpec[21] = "pi";
             gw<uint8_t>("_ZN12CPostEffects14m_bNightVisionE", 0, 1);
             nodeSeed(11, 1);
             sectorList(60, 60, 0, 11);
             nodeSeed(12, 2);
             entitySeed(2, 4, 401, 0x81, 0, 0, 0);
             sectorList(60, 60, 4, 12);
             gw<int32_t>("_ZN5CGame8currAreaE", 0, 0);
             at<uint8_t>(fab(1), 0x5B) = 0;
             at<uint8_t>(fab(2), 0x5B) = 0;
             g_scanCoords = {{60, 60}};
             std::memset(fab(13), 0, 0x200);
             setMat(10, 0, 0, 0, 0);
             // batch52: BuildFrustumPoints membaca
             // TheCamera+0x930 (RwCamera*) lalu view
             // window +0x90/+0x94; seed lama null ->
             // kedua sisi crash sebelum ScanWorld.
             std::memset(fab(14), 0, 0x200);
             at<float>(fab(14), 0x90) = 0.5f;
             at<float>(fab(14), 0x94) = 0.5f;
             at<float>(fab(14), 0xAC) = 300.0f;
             gptr("TheCamera", 0x930, 14);
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CRenderer::RenderOneNonRoad", f[2],
                           [](void* fn) {
                               reinterpret_cast<void (*)(void*)>(fn)(
                                   (void*)fab(1));
                           });
             using FrustumFn = int32_t (*)(void**, float, void*);
             int32_t n = callClaim<FrustumFn>(
                 "CRenderer::GetObjectsInFrustum", f[4],
                 reinterpret_cast<void**>(fab(13)), 300.0f,
                 (void*)fab(10));
             return num(n) + "," +
                    ptrTag(*reinterpret_cast<void**>(fab(13)));
         },
         {"CALL CRenderer::RenderOneNonRoad",
          "RwRenderStateSet[sink](20,",
          "CALL CRenderer::GetObjectsInFrustum", "ScanWorld",
          "CB:CRenderer::ScanSectorList_ListModels"},
         {"SetupVehicleVariables"}},
    };
    runScripts(c, claims, 5, scripts, "renderer");
}

// ------------------------------------------------------------ physical
DT_TEST(batch2_coremath, batch2_coremath_physical,
        "_ZN9CPhysical14ApplyCollisionEP7CEntityR9CColPointRf",
        "_ZN9CPhysical18ApplySoftCollisionEP7CEntityR9CColPointRf",
        "_ZN9CPhysical23DettachEntityFromEntityEfffb") {
    static Claim claims[] = {
        {"_ZN9CPhysical14ApplyCollisionEP7CEntityR9CColPointRf",
         0x4E5598},
        {"_ZN9CPhysical18ApplySoftCollisionEP7CEntityR9CColPointRf",
         0x4E76FC},
        {"_ZN9CPhysical23DettachEntityFromEntityEfffb", 0x4EAD74},
    };
    PatchSet patches;
    GlobalRestore grestore;
    if (!setupCase(
            c, claims, 3, patches, grestore,
            {"_ZN9CPhysical8GetSpeedERK7CVector",
             "_ZN9CPhysical10ApplyForceE7CVectorS0_b",
             // batch56: operator*(CMatrix,CMatrix) exclude
             // simetris. batch55 dettach logdiff@5 orig
             // mat kedua t=(7368736d,6e714578,7f7f7f7f)
             // sampah stack vs rev t=0: tmp CMatrix default
             // ctor membiarkan translasi tak terinisialisasi
             // (quirk ledger Dettach), ResetOrientation/
             // Rotate mempertahankan translasi sampah itu.
             // Badan asli kedua sisi: up vector hanya dari
             // kolom rotasi, translasi tmp tak terpakai.
             "_ZmlRK7CMatrixS1_",
             // batch57: operator= juga exclude simetris:
             // batch56 dettach logdiff@5 operator= arg
             // mat translasi sampah tmp (orig) vs 5,5,5
             // (rev) -- sampah yang sama dengan operator*
             // di atas, kini terbawa hasil kali asli ke
             // operator=. Badan asli menyalin 0x50 kedua
             // sisi; up vector dari kolom rotasi saja.
             "_ZN7CMatrixaSERKS_",
             "_ZN9CPhysical14ApplyTurnForceE7CVectorS0_b"},
            "physical"))
        return;
    auto physSeed = [](int fi, uint32_t physFlags, float mass) {
        entitySeed(fi, 4, 400, 0x81, 0, 0, 0, 9);
        std::memset(fab(fi) + 0x60, 0, 0x140);
        at<uint32_t>(fab(fi), 0x64) = physFlags;
        at<float>(fab(fi), 0x68) = 1.0f; // move speed x
        at<float>(fab(fi), 0xB0) = mass;
        at<float>(fab(fi), 0xB4) = mass * 2;
        at<float>(fab(fi), 0xC0) = 0.5f; // elasticity
        setPtr(fi, 0x150, -1);
        setPtr(fi, 0x180, -1);
        setPtr(fi, 0x190, -1);
    };
    std::vector<Script> scripts = {
        {"physical apply collision nonped+ped",
         [physSeed] {
             physSeed(1, 0, 100.0f);
             entitySeed(2, 1, 401, 0x81, 1, 0, 0);
             std::memset(fab(3), 0, 0x40);
             float* cp = reinterpret_cast<float*>(fab(3));
             cp[4] = -1.0f; // normal x
             cp[10] = 0.5f; // depth
             fab(3)[0x20] = 1; fab(3)[0x23] = 2;
         },
         [](const std::vector<void*>& f) {
             using ColFn = bool (*)(void*, void*, void*, float*);
             float imp = 0;
             bool a = callClaim<ColFn>("CPhysical::ApplyCollision",
                                       f[0], (void*)fab(1),
                                       (void*)fab(2), (void*)fab(3),
                                       &imp);
             at<uint32_t>(fab(1), 0x64) |= (1u << 4); // ped physics
             at<float>(fab(1), 0x68) = 1.0f;
             bool b = callClaim<ColFn>("CPhysical::ApplyCollision",
                                       f[0], (void*)fab(1),
                                       (void*)fab(2), (void*)fab(3),
                                       &imp);
             return num(a) + "," + num(b) + "," +
                    fbits(imp);
         },
         {"CALL CPhysical::ApplyCollision", "ReportCollision"},
         {}},
        {"physical apply soft collision",
         [physSeed] {
             physSeed(1, 0, 100.0f);
             entitySeed(2, 2, 401, 0x81, 1, 0, 0);
             at<uint32_t>(fab(2), 0x734) = 0;
             std::memset(fab(3), 0, 0x40);
             float* cp = reinterpret_cast<float*>(fab(3));
             cp[4] = -1.0f;
             cp[10] = 0.5f;
             fab(3)[0x20] = 1; fab(3)[0x21] = 0; fab(3)[0x23] = 2;
         },
         [](const std::vector<void*>& f) {
             using ColFn = bool (*)(void*, void*, void*, float*);
             float imp = 0;
             bool a = callClaim<ColFn>(
                 "CPhysical::ApplySoftCollision", f[1], (void*)fab(1),
                 (void*)fab(2), (void*)fab(3), &imp);
             at<uint32_t>(fab(1), 0x64) |= (1u << 4);
             at<float>(fab(1), 0x68) = 1.0f;
             bool b = callClaim<ColFn>(
                 "CPhysical::ApplySoftCollision", f[1], (void*)fab(1),
                 (void*)fab(2), (void*)fab(3), &imp);
             return num(a) + "," + num(b);
         },
         {"CALL CPhysical::ApplySoftCollision", "ReportCollision"},
         {}},
        {"physical dettach turn+no turn",
         [physSeed] {
             physSeed(1, 1u << 25, 100.0f);
             entitySeed(2, 1, 401, 0x81, 5, 5, 5, 10);
             setPtr(1, 0x150, 2);
             at<float>(fab(1), 0x158) = 1.0f;
             at<float>(fab(1), 0x170) = 1.0f;
             g_virtSpec[5] = "pi";
             g_hookLabel = "_ZN6CWorld6RemoveEP7CEntity";
             g_hook = [] { at<uint8_t>(fab(1), 0x100) = 0x5A; };
         },
         [](const std::vector<void*>& f) {
             using DetFn = void (*)(void*, float, float, float, bool);
             callClaimVoid("CPhysical::DettachEntityFromEntity", f[2],
                           [](void* fn) {
                               reinterpret_cast<DetFn>(fn)(
                                   (void*)fab(1), 0.1f, 0.2f, 3.0f,
                                   true);
                           });
             setPtr(1, 0x150, 2);
             callClaimVoid("CPhysical::DettachEntityFromEntity", f[2],
                           [](void* fn) {
                               reinterpret_cast<DetFn>(fn)(
                                   (void*)fab(1), 0.0f, 0.0f, 1.0f,
                                   false);
                           });
             return std::string("ok");
         },
         {"CALL CPhysical::DettachEntityFromEntity", "Remove",
          "VIRT@40[sink](F1"},
         {}},
    };
    runScripts(c, claims, 3, scripts, "physical");
}
// ------------------------------------------------------------ misc
DT_TEST(batch2_coremath, batch2_coremath_misc,
        "_Z45GetNearestDistanceOfPedSphereToCameraNearClipP4CPed",
        "_ZN7CObject13SetupLightingEv",
        "_ZN8CVehicle13SetupLightingEv",
        "_ZN6CRopes8ShutdownEv",
        "_ZN5CRope6RenderEv",
        "_ZN6CRopes6RenderEv",
        "_Z22CreateCarColourTexturehhh",
        "_Z6DoFadev") {
    static Claim claims[] = {
        {"_Z45GetNearestDistanceOfPedSphereToCameraNearClipP4CPed",
         0x4C0218},
        {"_ZN7CObject13SetupLightingEv", 0x4F59D4},
        {"_ZN8CVehicle13SetupLightingEv", 0x4F5C0C},
        {"_ZN6CRopes8ShutdownEv", 0x4F9564},
        {"_ZN5CRope6RenderEv", 0x4F93B8},
        {"_ZN6CRopes6RenderEv", 0x4F92F0},
        {"_Z22CreateCarColourTexturehhh", 0x5585FC},
        {"_Z6DoFadev", 0x4D7E98},
    };
    PatchSet patches;
    GlobalRestore grestore;
    if (!setupCase(c, claims, 8, patches, grestore, {}, "misc"))
        return;
    auto ropeSeed = [](int slot, uint8_t type) {
        size_t base = (size_t)slot * 0x340;
        for (int i = 0; i < 32; ++i) {
            gw<float>("_ZN6CRopes6aRopesE", base + i * 12, (float)i);
            gw<float>("_ZN6CRopes6aRopesE", base + i * 12 + 4, 0);
            gw<float>("_ZN6CRopes6aRopesE", base + i * 12 + 8, 10);
        }
        gw<uint8_t>("_ZN6CRopes6aRopesE", base + 0x339, type);
    };
    std::vector<Script> scripts = {
        {"misc nearest ped sphere+setup lighting",
         [] {
             entitySeed(1, 3, 7, 0x81, 0, 0, 0, 9);
             setPtr(1, 0x20, 4);
             modelSeed(3, 0, 255, 100, 5);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 7 * 8, 3);
             // batch49: CPedModelInfo m_pHitColModel
             // +0x60 (CameraFree.cpp PedModelInfoView),
             // bukan m_pColModel +0x30 modelSeed.
             // Seed lama: hit-col null -> crash kedua
             // sisi sesudah AnimatePedColModel sink.
             setPtr(3, 0x60, 5);
             std::memset(fab(5), 0, 0x100);
             setPtr(5, 0x30, 6);
             std::memset(fab(6), 0, 0x100);
             at<int16_t>(fab(6), 0) = 12;
             setPtr(6, 8, 7);
             for (int i = 0; i < 12; ++i) {
                 float* s = reinterpret_cast<float*>(fab(7) + i * 16);
                 s[0] = (float)i; s[1] = 0; s[2] = 0; s[3] = 0.5f;
             }
             // Scene {world +0, camera +8} (Osw.h
             // GlobalScene); seed lama Scene=fab10
             // membuat Scene.camera nol.
             gptr("Scene", 0, 11);
             gptr("Scene", 8, 12);
             at<float>(fab(12), 0xA8) = 0.3f; // RwCamera nearPlane
             gw<uint8_t>("TheCamera", 0x5F, 0);
             // ActiveCam Front/Source di TheCamera+0x178
             gw<float>("TheCamera", 0x178 + 0x168, 1.0f);
             gw<float>("TheCamera", 0x178 + 0x174, -5.0f);
             entitySeed(2, 4, 400, (1u << 28) | 0x81, 0, 0, 0, 9);
             at<uint32_t>(fab(2), 0x64) = 0;
             // batch50 TERAMATI disasm 0x4F59F4:
             // bLightObject byte+0x2B bit4; tanpa ini
             // CObject::SetupLighting return false
             // sebelum GenerateLights.
             at<uint8_t>(fab(2), 0x2B) |= 0x10;
             entitySeed(8, 2, 401, 0x81, 0, 0, 0, 9);
             at<uint32_t>(fab(8), 0x64) = 0;
             g_genLightWrite = 0.7f;
             pFloat("CPhysical::GetLightingFromCol", {0.5f, 0.5f});
         },
         [](const std::vector<void*>& f) {
             using NearFn = float (*)(void*);
             float d = callClaim<NearFn>(
                 "GetNearestDistanceOfPedSphereToCameraNearClip",
                 f[0], (void*)fab(1));
             using LightFn = bool (*)(void*);
             bool a = callClaim<LightFn>("CObject::SetupLighting",
                                         f[1], (void*)fab(2));
             bool b = callClaim<LightFn>("CVehicle::SetupLighting",
                                         f[2], (void*)fab(8));
             return fbits(d) + "," + num(a) + "," +
                    num(b);
         },
         {"CALL GetNearestDistanceOfPedSphereToCameraNearClip",
          "AnimatePedColModelSkinnedWorld",
          "CALL CObject::SetupLighting", "GenerateLightsAffectingObject",
          "CALL CVehicle::SetupLighting", "SetLightColours"},
         {}},
        {"misc setup lighting scorched+no light",
         [] {
             entitySeed(2, 4, 400, 0x81, 0, 0, 0, 9);
             at<uint32_t>(fab(2), 0x64) = 1u << 29;
             entitySeed(8, 2, 401, 0x81, 0, 0, 0, 9);
             at<uint32_t>(fab(8), 0x64) = 1u << 29;
             gptr("Scene", 0, 11);
             gptr("Scene", 8, 12);
         },
         [](const std::vector<void*>& f) {
             using LightFn = bool (*)(void*);
             bool a = callClaim<LightFn>("CObject::SetupLighting",
                                         f[1], (void*)fab(2));
             bool b = callClaim<LightFn>("CVehicle::SetupLighting",
                                         f[2], (void*)fab(8));
             at<uint32_t>(fab(2), 0x64) = 0;
             bool d = callClaim<LightFn>("CObject::SetupLighting",
                                         f[1], (void*)fab(2));
             return num(a) + "," + num(b) + "," + num(d);
         },
         {"WorldReplaceNormalLightsWithScorched"},
         {"GenerateLightsAffectingObject"}},
        {"misc ropes shutdown+render",
         [ropeSeed] {
             ropeSeed(0, 1);
             ropeSeed(1, 6);
             entitySeed(1, 4, 400, 0x81, 0, 0, 0);
             at<uint32_t>(fab(1), 0x64) = (1u << 25) | (1u << 31);
             entitySeed(2, 4, 401, 0x81, 0, 0, 0);
             gw<void*>("_ZN6CRopes6aRopesE", 0x320, (void*)fab(2));
             gw<void*>("_ZN6CRopes6aRopesE", 0x328, (void*)fab(1));
             g_virtSpec[1] = "p";
             gw<float>("TheCamera", 0x970 + 48, 0);
             gw<float>("TheCamera", 0x970 + 52, 0);
             gw<float>("TheCamera", 0x970 + 56, 10);
             pInt("CCamera::IsSphereVisible", {1, 1});
             pFab("RwIm3DTransform", {{13, 0}, {13, 0}});
             gptr("TempVertexBuffer", 0, 13);
             g_hookLabel = "_ZN6CWorld6RemoveEP7CEntity";
             g_hook = [] { at<uint8_t>(fab(1), 0x100) = 0x5A; };
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CRopes::Render", f[5], [](void* fn) {
                 reinterpret_cast<void (*)()>(fn)();
             });
             // direct CRope::Render (rantai juga dipanggil langsung)
             callClaimVoid("CRope::Render", f[4], [](void* fn) {
                 int id = globalId("_ZN6CRopes6aRopesE");
                 reinterpret_cast<void (*)(void*)>(fn)(
                     g_globals[id].storage[g_side]);
             });
             callClaimVoid("CRopes::Shutdown", f[3], [](void* fn) {
                 reinterpret_cast<void (*)()>(fn)();
             });
             return std::string("ok");
         },
         {"CALL CRopes::Render", "CALL CRope::Render",
          "RwIm3DTransform", "CALL CRopes::Shutdown",
          "VIRT@8[sink](F2"},
         {}},
        {"misc car colour texture+dofade",
         [] {
             std::memset(fab(1), 0, 0x100);
             pFab("RwImageCreate", {{1, 0}});
             pFab("RwRasterCreate", {{2, 0}});
             pFab("RwTextureCreate", {{3, 0}});
             gw<uint8_t>("_ZN6CTimer11m_UserPauseE", 0, 0);
             gw<uint8_t>("_ZN6CTimer11m_CodePauseE", 0, 0);
             gw<uint8_t>("JustLoadedDontFadeInYet", 0, 1);
             gw<uint8_t>("StillToFadeOut", 0, 1);
             gw<int32_t>("TimeStartedCountingForFade", 0,
                         90000);
             gw<uint8_t>("_ZN5CDraw9FadeValueE", 0, 128);
             gw<uint8_t>("_ZN5CDraw7FadeRedE", 0, 10);
             gw<uint8_t>("_ZN5CDraw9FadeGreenE", 0, 20);
             gw<uint8_t>("_ZN5CDraw8FadeBlueE", 0, 30);
             gw<int32_t>("RsGlobal", 0, 1920);
             gw<int32_t>("RsGlobal", 4, 1080);
         },
         [](const std::vector<void*>& f) {
             using TexFn = void* (*)(uint8_t, uint8_t, uint8_t);
             void* t = callClaim<TexFn>("CreateCarColourTexture",
                                        f[6], (uint8_t)255,
                                        (uint8_t)0, (uint8_t)128);
             callClaimVoid("DoFade", f[7], [](void* fn) {
                 reinterpret_cast<void (*)()>(fn)();
             });
             gw<uint8_t>("StillToFadeOut", 0, 0);
             gw<uint8_t>("_ZN5CDraw9FadeValueE", 0, 64);
             callClaimVoid("DoFade", f[7], [](void* fn) {
                 reinterpret_cast<void (*)()>(fn)();
             });
             return ptrTag(t);
         },
         {"CALL CreateCarColourTexture", "RwImageCreate",
          "RwTextureCreate", "CALL DoFade", "DrawRect"},
         {}},
    };
    runScripts(c, claims, 8, scripts, "misc");
}

// ------------------------------------------------------------ fallen/add
DT_TEST(batch2_coremath, batch2_coremath_fallen,
        "_ZN6CWorld16RemoveFallenPedsEv",
        "_ZN6CWorld16RemoveFallenCarsEv",
        "_ZN9CPhysical3AddEv") {
    static Claim claims[] = {
        {"_ZN6CWorld16RemoveFallenPedsEv", 0x50C984},
        {"_ZN6CWorld16RemoveFallenCarsEv", 0x50CB64},
        {"_ZN9CPhysical3AddEv", 0x4E0608},
    };
    PatchSet patches;
    GlobalRestore grestore;
    if (!setupCase(c, claims, 3, patches, grestore, {}, "fallen"))
        return;
    std::vector<Script> scripts = {
        {"fallen peds remove+teleport",
         [] {
             // batch49: nama global asli 11ms_pPedPool;
             // 9... lama globalId=-1, pool tetap null,
             // crash kedua sisi sebelum sink.
             poolSeed("_ZN6CPools11ms_pPedPoolE", 14, 0, 13, 3);
             // slot 2: fallen, remove; slot1: fallen teleport;
             // slot0: normal
             for (int i = 0; i < 3; ++i) {
                 unsigned char* e = fab(0) + i * 0x9C8;
                 std::memset(e, 0, 0x9C8);
                 seedVptr(e);
                 at<float>(e, 0x10) = i == 0 ? 0.0f : -200.0f;
                 at<uint8_t>(e, 0x5A) = 3;
             }
             at<uint32_t>(fab(0) + 2 * 0x9C8, 0x548) = 1;
             at<uint32_t>(fab(0) + 1 * 0x9C8, 0x548) = 0;
             pNull("FindPlayerPed");
             // Node id: low16 area, high16 indeks
             // (World.cpp PathNodePos); preset 5 lama
             // = area5 (areas[5] null), bukan indeks5.
             pInt("CPathFind::FindNodeClosestToCoors", {5 << 16});
             gptr("ThePaths", 0x1008, 6);
             float* entry = reinterpret_cast<float*>(fab(6) + 5 * 0x28);
             int16_t* xyz = reinterpret_cast<int16_t*>(
                 fab(6) + 5 * 0x28 + 0x10);
             xyz[0] = 80; xyz[1] = 160; xyz[2] = 40;
             (void)entry;
             g_virtSpec[15] = "pvi";
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CWorld::RemoveFallenPeds", f[0],
                           [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             return std::string("ok");
         },
         {"CALL CWorld::RemoveFallenPeds", "RemovePed",
          "FindNodeClosestToCoors", "VIRT@120[sink]"},
         {}},
        {"fallen cars delete+teleport",
         [] {
             poolSeed("_ZN6CPools15ms_pVehiclePoolE", 14, 0, 13, 3);
             for (int i = 0; i < 3; ++i) {
                 unsigned char* e = fab(0) + i * 0xC68;
                 std::memset(e, 0, 0xC68);
                 seedVptr(e);
                 at<float>(e, 0x10) = i == 0 ? 0.0f : -200.0f;
                 at<uint8_t>(e, 0x5A) = 2;
             }
             at<uint8_t>(fab(0) + 2 * 0xC68, 0x610) = 1;
             // Teleport kendaraan: byte610==2 + bit
             // 0x20 di +0x67 CLEAR (batch50 disasm
             // 0x50CC28; seed lama set bit -> VIRT@120
             // teleport tak pernah terpanggil).
             at<uint8_t>(fab(0) + 1 * 0xC68, 0x610) = 2;
             at<uint8_t>(fab(0) + 1 * 0xC68, 0x67) = 0;
             pNull("FindPlayerVehicle");
             pInt("CPathFind::FindNodeClosestToCoors", {5 << 16});
             gptr("ThePaths", 0x1008, 6);
             int16_t* xyz = reinterpret_cast<int16_t*>(
                 fab(6) + 5 * 0x28 + 0x10);
             xyz[0] = 80; xyz[1] = 160; xyz[2] = 40;
             g_virtSpec[4] = "p";
             g_virtSpec[1] = "p";
             g_virtSpec[15] = "pvi";
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CWorld::RemoveFallenCars", f[1],
                           [](void* fn) {
                               reinterpret_cast<void (*)()>(fn)();
                           });
             return std::string("ok");
         },
         {"CALL CWorld::RemoveFallenCars", "VIRT@32[sink]",
          "VIRT@120[sink]"},
         {}},
        {"fallen physical add sectors+big building",
         [] {
             entitySeed(1, 4, 400, 0x81, 0, 0, 0, 9);
             std::memset(fab(1) + 0x60, 0, 0x140);
             setPtr(1, 0xD8, -1);
             modelSeed(3, 0, 255, 100, 4);
             gptr("_ZN10CModelInfo16ms_modelInfoPtrsE", 400 * 8, 3);
             pVec("CEntity::GetBoundCentre", {{0, 0, 0}});
             // batch52 TERAMATI disasm CPhysical::Add
             // 0x4E0608: alokasi sektor via
             // CEntryInfoNode::operator new(40) +
             // CPtrNodeDoubleLink::operator new(24),
             // bukan global _Znwm (want lama mustahil).
             g_hookLabel = "_ZN14CEntryInfoNodenwEm";
             g_hookAt = 1;
             g_hook = [] { at<uint8_t>(fab(1), 0x100) = 0x5A; };
         },
         [](const std::vector<void*>& f) {
             callClaimVoid("CPhysical::Add", f[2], [](void* fn) {
                 reinterpret_cast<void (*)(void*)>(fn)(
                     (void*)fab(1));
             });
             at<uint64_t>(fab(1), 0x28) |= (1ull << 8);
             callClaimVoid("CPhysical::Add", f[2], [](void* fn) {
                 reinterpret_cast<void (*)(void*)>(fn)(
                     (void*)fab(1));
             });
             return std::string("ok");
         },
         {"CALL CPhysical::Add",
          "CEntryInfoNode::operator new[sink]",
          "CPtrNodeDoubleLink::operator new[sink]",
          "CEntity::Add"},
         {}},
    };
    runScripts(c, claims, 3, scripts, "fallen");
}

// Diag batch36 (0 klaim): setupCase misc penuh +
// destruktor GlobalRestore/PatchSet, tanpa script.
// Lulus = crash lama di script; crash = setup/teardown.
DT_TEST(batch2_coremath, batch2_coremath_diag_setup) {
    static Claim claims[] = {
        {"_ZN5CRope6RenderEv", 0x4F93B8}, // batch37: 6CRope typo batch36, simbol asli 5CRope
        {"_ZN6CRopes6RenderEv", 0x4F92F0},
        {"_Z22CreateCarColourTexturehhh", 0x5585FC},
        {"_Z6DoFadev", 0x4D7E98},
    };
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b2cm diag checkpoint sebelum setupCase");
    if (!setupCase(c, claims, 4, patches, grestore, {},
                   "diag"))
        return;
    c.check(true, "b2cm diag checkpoint sesudah setupCase");
}

// Diag batch62 (0 klaim): setupCase init persis (klaim +
// exclude sama) + destruktor, tanpa script. Batch61
// batch2_coremath_init crash sig11 utuh tanpa nama
// skrip meski guard per skrip + teardown terpasang;
// lulus = crash di script yang lolos guard, crash =
// setup/teardown/destruktor.
DT_TEST(batch2_coremath, batch2_coremath_diag_init_setup) {
    static Claim claims[] = {
        {"_ZN14SurfaceInfos_c4InitEv", 0x4FFD78},
        {"_ZN9CPedStats10InitialiseEv", 0x55D410},
        {"_ZN12CUserDisplay7ProcessEv", 0x504CB8},
        {"_ZN4CHud10InitialiseEv", 0x55C1C8},
    };
    PatchSet patches;
    GlobalRestore grestore;
    c.check(true, "b2cm diag init checkpoint sebelum setupCase");
    if (!setupCase(
            c, claims, 4, patches, grestore,
            {"_ZN14SurfaceInfos_c18LoadAdhesiveLimitsEv",
             "_ZN14SurfaceInfos_c16LoadSurfaceInfosEv",
             "_ZN14SurfaceInfos_c21LoadSurfaceAudioInfosEv",
             "_ZN9CPedStats12LoadPedStatsEv",
             "_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv",
             "_ZN10CPlaceName7ProcessEv",
             "_ZN4CHud12ReInitialiseEv"},
            "diag-init"))
        return;
    c.check(true, "b2cm diag init checkpoint sesudah setupCase");
    resetScript();
    c.check(true, "b2cm diag init checkpoint sesudah resetScript");
}
