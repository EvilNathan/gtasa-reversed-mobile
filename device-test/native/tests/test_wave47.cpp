// Differential A/B wave 47: upgrade parsial gelombang 17 --
// cluster lifecycle win/osw.cpp (10 simbol) + RsKeyToOSWKey
// win/osw_input.cpp (1) = 11 simbol. HEAD 38d7cb3,
// verified 12.636/18.265.
//
// Asal parsial/tidak: proposals/platform/05-free-hid.md
// memberi tier tidak-bisa ke OS_ApplicationInitialize
// ("panggilan JNI ke Java service ... Return true saja tak
// membuktikan apa-apa"), OS_ApplicationStartup ("boot
// aplikasi penuh, bukan isolated") dan OS_ApplicationTick
// ("mainThread file-static tak bisa di-seed sisi orig;
// cabang null meluncurkan thread MainGameFunc + busy-wait,
// cabang jalan tidur 5000 ms. Tidak ada subset teramati
// yang aman"); 7 simbol osw lain + RsKeyToOSWKey tidak
// terklasifikasi per baris di slice mana pun (bucket F
// AUDIT-SISA). Alasan-alasan itu gugur dengan perekam GOT
// pola wave37-46: sink JNI/boot/thread diganti perekam
// model lewat slot GOT ke-43 impor (RwCameraBeginUpdate,
// RsEventHandler, RwCameraShowRaster, OS_TimeMS,
// OS_LanguageUserSelected, CText::Unload/Load,
// Menu_LoadSettings, LoadTelemetry, InitProfileData,
// LIB_InputUpdate, OS_TimeAccurate, srand, RsMouseSetPos,
// OS_SystemCheckPause, updateUsage,
// LIB_PointerGetCoordinates, DoGameState,
// SCCloudSaveStateUpdate, DoGameRestart,
// RenderQueue::Flush/Kill/Initialize/Process,
// CMemoryMgr::Shutdown, OS_ScreenSetResolution,
// OS_ServiceAppCommand, mpg123_init/exit,
// CControllerConfigManager::MakeControllerActionsBlank/
// InitDefaultControlConfiguration/
// InitDefaultControlConfigMouse/JoyPad,
// CMousePointerStateHelper::GetMouseSetUp,
// OS_ThreadMakeCurrent/UnmakeCurrent/IsRunning/Sleep/
// Close/Launch, OS_MutexObtain/Release,
// MobileSettings::SetRendererDefaults; panggilan PLT
// TERAMATI di source/game/Core/Osw.cpp) di kedua DSO
// (slot rev "rev_<mangled>", fallback nama polos, keduanya
// dipatch bila dua-duanya ada), jadi tidak ada thread/JNI/
// boot sungguhan yang jalan: OS_ThreadLaunch perekam
// mengembalikan sentinel, OS_ThreadSleep perekam tidak
// tidur, busy-wait Tick digerakkan antrean preset
// IsRunning. mainThread/ForceGermanBuild dan global lain
// ternyata punya storage rev (InitOverlay revstor /
// definisi TU: Scene, PsGlobal, RsGlobal, gGameState,
// FrontEndMenuManager, MobileSettings::settings, TheText,
// renderQueue, RwInitialized, gMobileMenu,
// ControlsManager, MousePointerStateHelper,
// WaitForApplicationInit) sehingga bisa di-seed dua sisi;
// satu-satunya yang tidak punya nama rev adalah
// EnterGameFromSCFunc (undefined di target): storage-nya
// dibaca/ditulis lewat slot GOT datanya sendiri (relokasi
// DT_RELA, perluasan kecil pencari slot wave46 yang hanya
// DT_JMPREL) dan nilainya dinormalisasi ke alamat pair
// EnterGameFromSC per sisi. Dengan itu seluruh badan
// teramati: urutan+argumen sink persis, pemetaan bahasa,
// penulisan global/field, opcode rqInit + commit atomik
// mainPointer di Startup, loop MainGameFunc (pause/usage/
// input/restart) yang diterminasi perekam DoGameState
// (quit) dan antrean DoGameRestart, serta tabel
// RsKeyToOSWKey exhaustif -5..1100 terhadap model switch.
// Perilaku di seberang sink (Java service, thread/render/
// game sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim di sini; semantik perekam (preset return/antrean
// per sink, LIB_PointerGetCoordinates menulis x/y preset,
// GetMouseSetUp mengembalikan pola byte preset,
// DoGameState bisa menyetel quit/gGameState sesudah
// panggilan ke-N) adalah definisi sink adapter, dinyatakan
// eksplisit, dan model-check per skrip memastikan kedua
// sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam. Dua normalisasi jujur: seed srand cabang
// param!=null memuat alamat slot stack lokal (beda frame
// antar-DSO, tidak teramati setara) sehingga hanya
// dibuktikan suku stack-nya tak-nol di atas suku waktu
// preset, suku waktu persis dibuktikan cabang param=null;
// pointer argumen stack (cameraSize/RsMouseSetPos) dicatat
// isinya, bukan alamatnya.
//
// Alasan termurah sesudah wave46: 11 simbol satu TU,
// fixture-nya fabrikasi queue wave46 + seeding global
// bernama, tanpa file/JNI/konteks GL/infra baru.
// Pembanding yang ditolak: ProcObjects 9 (AddObject
// menciptakan CBuilding/CObject + rand + matrix/RwObject
// hidup, jauh lebih mahal per simbol), AEMP3BankLoader 10
// (thread bank + ZIP .osw + mutex antrian), AEStreamThread
// + AEStreamingChannel 13 (thread/semaphore + kanal
// OpenAL), ColStore + IplStore 12 (streaming collision/
// IPL + CStreaming hidup), Shopping 6 sendirian di bawah
// batas cluster (parser file harga/stat), jpeg.cpp wrapper
// 11 (global statik jpegBuffer/jpegFileHandle tanpa nama
// rev + FrontEndMenuManager gallery), CCheat kendaraan
// (tail-branch tanpa slot GOT, alasan wave39-46), NVEvent
// (nama storage slot rev belum terverifikasi, alasan
// wave37), RwIm2D/CFont (alasan wave32/33), sisa jpeg
// controller (checkpoint pipeline hidup, alasan wave39),
// deflate/trees zlib (layout DeflateState rev tak
// kompatibel ABI), png_image_* (pipeline simplified-API +
// longjmp), layer mpg123 + OpenAL capture/source-v (state
// decoder/context hidup), NvAPKInit/Size/Close (JNIEnv
// hidup / stub divergen, alasan wave41), RQ Draw*/texture-
// target-shader/rqInit/SwapBuffers (alasan wave42),
// CdStream eecdstream_osw (thread/state cdstream),
// EmuRenderTarget/barstate (state GL/cache _ZL hidup),
// OALSource/OALBuffer (context OpenAL hidup),
// InteriorShop/BreakObject/clouds/fluff (dunia/render
// hidup), skeleton Rs* (state _ZL preset-view orig tidak
// ter-seed, alasan wave44; RsEventHandler di sini hanya
// sink perekam, bukan klaim), baintogl/basprigl
// _rwOpenGLRaster* (state raster/GL hidup), ImplShader/
// EmuShader (shader closet + compile + lighting hidup),
// RQES2Texture/Shader (objek texture/shader + cache
// hidup), CGlass/C3dMarkers/CMirrors (dunia/render hidup),
// im3dpipe platform (sink RxPipelineCreate/Lock/
// AddFragment/Unlock, alasan wave45), callback
// CClumpModelInfo/VehicleFree/Vehicle (traversal RwFrame/
// RwObject + plugin, alasan wave45/46), pipeline
// CustomBuilding (RxPipeline node/fragment + env-map),
// RwRenderState (state cache _ZL + sink GL jauh lebih
// banyak), OpenGLLights (di bawah batas, state lampu GL),
// CShadowCamera (raster/camera RW hidup),
// TextureDatabaseRuntime (streaming/file/texture DB
// hidup), PlantMgr/PostEffects/WaterLevel (dunia/render
// hidup), PC_GrassRenderer (render atomik hidup),
// CustomCarPlateMgr (texture/raster + charset file),
// CFileLoader (stream RwStream/clump hidup),
// CAEAudioHardware (context OpenAL + beat-info), p2core
// (di bawah batas, state instanced pipeline).
//
// Klaim file ini: 11 simbol, 11 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.907 baris / 1.883 nama unik menurut
// hitungan regex itu -- header wave46 mencatat 1.881
// baris sesudah wave46, selisih 26 baris dari hitungan
// ulang ini tidak terjelaskan dari file di HEAD, jadi
// angka yang dipakai di sini yang bisa direproduksi;
// sesudah file ini sisa 1.896 baris), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w47_ps_camera_begin   psCameraBeginUpdate       0x70A80C
//   w47_ps_camera_show    psCameraShowRaster        0x70A84C
//   w47_ps_timer          psTimer                   0x70A858
//   w47_ps_initialize     psInitialize              0x70A944
//   w47_initialise_lang   InitialiseLanguage        0x70AA60
//   w47_update_input      UpdateInput               0x70ABA8
//   w47_main_game         MainGameFunc              0x70ABB0
//   w47_app_initialize    OS_ApplicationInitialize  0x70AD90
//   w47_app_startup       OS_ApplicationStartup     0x70ADDC
//   w47_app_tick          OS_ApplicationTick        0x70AF48
//   w47_rs_key            RsKeyToOSWKey             0x70B7B0
//
// Cakupan cabang:
// - psCameraBeginUpdate: argumen diabaikan, Scene.camera
//   yang di-begin; preset 1/-3 -> return 1 nol event;
//   preset 0 -> RsEventHandler(38,null) return 0.
// - psCameraShowRaster: RwCameraShowRaster(arg,null,0).
// - psTimer: return preset OS_TimeMS apa adanya
//   (0/123456/0xFFFFFFFF), tail-branch dibuktikan log GOT.
// - InitialiseLanguage: pemetaan OS 6/7->French(1),
//   8->German(2), 10->Italian(3), 4/5->Spanish(4),
//   11->Russian(5), 14->Japanese(6), lain (0/9/12/13/-1/
//   100) -> English(0); ForceGermanBuild menimpa hasil
//   OS_LanguageUserSelected (tetap dipanggil) jadi 8;
//   OS_Language/prefsKeyboard/prefsLanguage(+byte tetangga
//   utuh)/settings[17].value ditulis, Unload(0)+Load(0).
// - psInitialize: PsGlobal fullScreen/lastMouse dinolkan,
//   lastRenderTime sentinel utuh (quirk), RsGlobal.ps =
//   &PsGlobal, bahasa ter-inline (sink InitialiseLanguage),
//   gGameState 5->0, Menu_LoadSettings/LoadTelemetry/
//   InitProfileData berurutan, EnterGameFromSCFunc =
//   EnterGameFromSC, Unload(0) kedua sesudah Load, ret 1;
//   ForceGermanBuild dua nilai.
// - UpdateInput: LIB_InputUpdate(1), tail-branch log GOT.
// - MainGameFunc: seed srand param=null persis suku waktu,
//   param!=null suku stack tak-nol; cameraSize event
//   {0,screenW,screenH}; mouse tengah layar; loop dalam:
//   pause (updateUsage false/true + SystemCheckPause(-1)),
//   usage timer jatuh tempo dan belum, gGameState=9 tanpa
//   LIB_InputUpdate lalu berubah 3 dengan, pointer coords
//   menulis WinMousePos, DoGameState/SCCloudSaveStateUpdate
//   per iterasi, quit dari perekam; wantsRestart
//   melewati loop dalam; restart 1 mengulang loop luar
//   (mouse lagi), restart 0 keluar; terminate event 22/25,
//   Flush/Kill/Shutdown, RwInitialized=1, ret 0.
// - OS_ApplicationInitialize: argc 0/1 tanpa resolusi,
//   argc 2/5 OS_ScreenSetResolution(1280,720);
//   ForceGermanBuild = OS_ServiceAppCommand(...)&1
//   (preset 0/1/2/3), ret true selalu.
// - OS_ApplicationStartup: sukses penuh (urutan 15 sink,
//   mouse state byte persis, flag controlMethod==0 dua
//   nilai, opcode rqInit=44 di cursor, curQueueingCommand,
//   commit mainPointer +4 di antara mutex obtain/release,
//   Process hanya non-multiThread, Flush kondisional
//   mainPointer+0x400>queueEnd + Flush selalu,
//   WaitForApplicationInit=1, ret true); rsINITIALIZE
//   gagal -> ret false sesudah mpg123_init saja;
//   rsRWINITIALIZE gagal -> rsTERMINATE + ret false;
//   multiThread tanpa Process, tanpa mutex useMutex=0.
// - OS_ApplicationTick: mainThread jalan -> Sleep(5000)
//   ret true; mainThread mati -> Close + mpg123_exit ret
//   false, mainThread TIDAK dinolkan (quirk); mainThread
//   null -> UnmakeCurrent, Launch(MainGameFunc,null,1,
//   "MainThread",1,OSTP_HIGH=2), busy-wait Sleep(1000)
//   sampai IsRunning true, ret true; delta diabaikan.
// - RsKeyToOSWKey: exhaustif -5..1100 kedua sisi == model
//   switch (termasuk quirk '/'->40, '\\'->64, F-key/space
//   ->100, 1023/1033/1040/1041->83).
//
// Kalau slot GOT sink mana pun tidak ada di salah satu
// DSO (panggilan BL langsung / nama slot rev beda dari
// dua kandidat), slot data EnterGameFromSCFunc tidak ada,
// atau global seeding tidak ter-resolve, setup gagal
// eksplisit: klaim tidak diturunkan ke bukti state-akhir
// saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-43 sink + slot data
// EnterGameFromSCFunc di kedua DSO, nama slot rev-nya,
// resolusi global seeding di orig/rev, dan nilai awal
// statik lastUsageTime=0 MainGameFunc belum terverifikasi
// tanpa run (model-check mematoknya, jadi penyimpangan
// gagal eksplisit, bukan lulus diam-diam). Integrator:
// regen cases.inc/ledger.inc lewat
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

namespace wave47 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) {
    return std::to_string(v);
}
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string hex32(uint32_t v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", v);
    return buf;
}
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    return hex32(u);
}
std::string dbits(double d) {
    uint64_t u;
    std::memcpy(&u, &d, 8);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx",
                  (unsigned long long)u);
    return buf;
}
std::string bytesHex(const unsigned char* p, size_t n) {
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x", p[i]);
        s += buf;
    }
    return s;
}

// Layout TERAMATI RenderQueue.h (sama wave46).
struct Queue { // 0x430, hanya field yang disentuh
    unsigned char pad000[0x3E8];
    bool multiThread; // 0x3E8
    bool useMutex;    // 0x3E9
    unsigned char pad3EA[6];
    void* commandMutex;   // 0x3F0
    char* queueStart;     // 0x3F8
    char* queueEnd;       // 0x400
    char* renderPointer;  // 0x408
    bool flushQueue;      // 0x410
    bool finishQueue;     // 0x411
    unsigned char pad412[6];
    char* mainPointer;      // 0x418
    char* mainWorkPointer;  // 0x420
    int32_t curQueueingCommand; // 0x428
    uint32_t pad42C;
};
static_assert(sizeof(Queue) == 0x430 &&
              offsetof(Queue, multiThread) == 0x3E8 &&
              offsetof(Queue, commandMutex) == 0x3F0 &&
              offsetof(Queue, mainPointer) == 0x418 &&
              offsetof(Queue, curQueueingCommand) == 0x428);

// CMouseControllerState 0x14 (Pad.h): return-by-value sret.
struct MouseState {
    unsigned char b[0x14];
};
static_assert(sizeof(MouseState) == 0x14);

alignas(16) Queue g_queue[2];
alignas(16) unsigned char g_qbuf[2][0x1000];

// sent() hanya untuk pemakaian runtime; sentinel namespace
// HARUS reinterpret_cast langsung (constant initialization),
// karena .init_array libdtrev di-neuter (batch35 lapis2 wave45:
// sentinel via sent() non-constexpr tetap null dua sisi).
void* sent(uintptr_t v) { return reinterpret_cast<void*>(v); }
void* const kCamArg = reinterpret_cast<void*>(uintptr_t(0x71000));
void* const kCamScene = reinterpret_cast<void*>(uintptr_t(0x71010));
void* const kWorld = reinterpret_cast<void*>(uintptr_t(0x71020));
void* const kMutex = reinterpret_cast<void*>(uintptr_t(0x71030));
void* const kThread = reinterpret_cast<void*>(uintptr_t(0x71040));
void* const kThreadNew = reinterpret_cast<void*>(uintptr_t(0x71050));
void* const kArgv = reinterpret_cast<void*>(uintptr_t(0x71060));
void* const kAppName = reinterpret_cast<void*>(uintptr_t(0x71070));
void* const kRsPs = reinterpret_cast<void*>(uintptr_t(0x71080));
void* const kEnterSent = reinterpret_cast<void*>(uintptr_t(0x71090));
void* const kParam = reinterpret_cast<void*>(uintptr_t(0x710A0));

int g_side = 0;
void* g_enterGameFn[2] = {};
void* g_mainGameFn[2] = {};

// Global yang di-seed per sisi (definisi di header file).
struct Seed {
    unsigned char* scene[2] = {};
    unsigned char* ps[2] = {};
    unsigned char* rs[2] = {};
    uint32_t* gameState[2] = {};
    unsigned char* forceGerman[2] = {};
    unsigned char* front[2] = {};
    unsigned char* settings[2] = {};
    void* theText[2] = {};
    void** renderQueue[2] = {};
    int32_t* rwInit[2] = {};
    unsigned char* mobileMenu[2] = {};
    void* controls[2] = {};
    void* mouseHelper[2] = {};
    int32_t* waitInit[2] = {};
    void** mainThread[2] = {};
    void*** enterGot[2] = {}; // slot GOT -> storage -> nilai
    unsigned char savedScene[2][16] = {};
    unsigned char savedPs[2][16] = {};
    unsigned char savedRs[2][0x50] = {};
    uint32_t savedGameState[2] = {};
    unsigned char savedForceGerman[2] = {};
    int32_t savedFrontLang[2] = {};
    int32_t savedFrontKb[2] = {};
    unsigned char savedFrontPrefs[2][4] = {};
    unsigned char savedFrontControl[2] = {};
    int32_t savedFrontWin[2][2] = {};
    int32_t savedSettingsLang[2] = {};
    void* savedRenderQueue[2] = {};
    int32_t savedRwInit[2] = {};
    unsigned char savedMobileMenu[2] = {};
    int32_t savedWaitInit[2] = {};
    void* savedMainThread[2] = {};
    void* savedEnter[2] = {};
    bool resolved = false;

    template <typename T>
    T* pick(dt::Ctx& c, int side, const char* name) {
        return side ? c.rev<T*>(name) : c.orig<T*>(name);
    }
    void** enterStorage(int side) {
        return enterGot[side] ? *enterGot[side] : nullptr;
    }
    bool resolve(dt::Ctx& c) {
        for (int side = 0; side < 2; ++side) {
            scene[side] = pick<unsigned char>(c, side, "Scene");
            ps[side] = pick<unsigned char>(c, side, "PsGlobal");
            rs[side] = pick<unsigned char>(c, side, "RsGlobal");
            gameState[side] =
                pick<uint32_t>(c, side, "gGameState");
            forceGerman[side] =
                pick<unsigned char>(c, side, "ForceGermanBuild");
            front[side] = pick<unsigned char>(
                c, side, "FrontEndMenuManager");
            settings[side] = pick<unsigned char>(
                c, side, "_ZN14MobileSettings8settingsE");
            theText[side] = pick<void>(c, side, "TheText");
            renderQueue[side] =
                pick<void*>(c, side, "renderQueue");
            rwInit[side] =
                pick<int32_t>(c, side, "RwInitialized");
            mobileMenu[side] =
                pick<unsigned char>(c, side, "gMobileMenu");
            controls[side] =
                pick<void>(c, side, "ControlsManager");
            mouseHelper[side] =
                pick<void>(c, side, "MousePointerStateHelper");
            waitInit[side] = pick<int32_t>(
                c, side, "WaitForApplicationInit");
            mainThread[side] =
                pick<void*>(c, side, "mainThread");
            if (!scene[side] || !ps[side] || !rs[side] ||
                !gameState[side] || !forceGerman[side] ||
                !front[side] || !settings[side] ||
                !theText[side] || !renderQueue[side] ||
                !rwInit[side] || !mobileMenu[side] ||
                !controls[side] || !mouseHelper[side] ||
                !waitInit[side] || !mainThread[side]) {
                c.check(false,
                        side ? "w47 global rev tidak ter-resolve"
                             : "w47 global orig tidak ter-resolve");
                return false;
            }
            std::memcpy(savedScene[side], scene[side], 16);
            std::memcpy(savedPs[side], ps[side], 16);
            std::memcpy(savedRs[side], rs[side], 0x50);
            savedGameState[side] = *gameState[side];
            savedForceGerman[side] = *forceGerman[side];
            std::memcpy(&savedFrontLang[side], front[side] + 0x40,
                        4);
            std::memcpy(&savedFrontKb[side], front[side] + 0x44,
                        4);
            std::memcpy(savedFrontPrefs[side], front[side] + 0x48,
                        4);
            savedFrontControl[side] = front[side][0xA0];
            std::memcpy(savedFrontWin[side], front[side] + 0xB0,
                        8);
            std::memcpy(&savedSettingsLang[side],
                        settings[side] + 0x2B8, 4);
            savedRenderQueue[side] = *renderQueue[side];
            savedRwInit[side] = *rwInit[side];
            savedMobileMenu[side] = mobileMenu[side][0x6C];
            savedWaitInit[side] = *waitInit[side];
            savedMainThread[side] = *mainThread[side];
        }
        resolved = true;
        return true;
    }
    // Seed dasar tiap skrip: nilai dikenal, bukan asumsi
    // nilai awal (ctor orig jalan saat dlopen, rev tidak).
    void seedBase(int side) {
        g_side = side;
        void** scenePtrs =
            reinterpret_cast<void**>(scene[side]);
        scenePtrs[0] = kWorld;
        scenePtrs[1] = kCamScene;
        int32_t* ps32 = reinterpret_cast<int32_t*>(ps[side]);
        ps32[0] = 7; // fullScreen
        float mouse[2] = {9.0f, -9.0f};
        std::memcpy(ps[side] + 4, mouse, 8);
        ps32[3] = 0x12345678; // lastRenderTime sentinel
        std::memset(rs[side], 0xA5, 0x50);
        void** rsPtrs = reinterpret_cast<void**>(rs[side]);
        rsPtrs[0] = kAppName;
        int32_t* rs32 = reinterpret_cast<int32_t*>(rs[side]);
        rs32[2] = 1920; // screenWidth +0x08
        rs32[3] = 1080; // screenHeight +0x0C
        rs32[4] = 60;   // maxFPS +0x10
        rs32[5] = 0;    // quit +0x14
        rsPtrs[3] = kRsPs; // ps +0x18
        *gameState[side] = 5;
        *forceGerman[side] = 0;
        int32_t v;
        v = -77;
        std::memcpy(front[side] + 0x40, &v, 4);
        v = -88;
        std::memcpy(front[side] + 0x44, &v, 4);
        front[side][0x48] = 0x7F;
        front[side][0x49] = 0x11;
        front[side][0x4A] = 0x22;
        front[side][0x4B] = 0x33;
        front[side][0xA0] = 0;
        v = -1;
        std::memcpy(front[side] + 0xB0, &v, 4);
        v = -2;
        std::memcpy(front[side] + 0xB4, &v, 4);
        v = -99;
        std::memcpy(settings[side] + 0x2B8, &v, 4);
        std::memset(&g_queue[side], 0xA5, sizeof g_queue[side]);
        std::memset(g_qbuf[side], 0x5A, sizeof g_qbuf[side]);
        int32_t opcodeSent = -77;
        std::memcpy(g_qbuf[side] + 0x100, &opcodeSent, 4);
        Queue& q = g_queue[side];
        q.multiThread = false;
        q.useMutex = false;
        q.commandMutex = kMutex;
        q.queueStart = reinterpret_cast<char*>(g_qbuf[side]);
        q.queueEnd = reinterpret_cast<char*>(g_qbuf[side]) +
                     0x1000;
        q.renderPointer = q.queueStart + 0x100;
        q.flushQueue = false;
        q.finishQueue = false;
        q.mainPointer = q.queueStart + 0x100;
        q.mainWorkPointer = q.queueStart + 0x100;
        q.curQueueingCommand = 9;
        *renderQueue[side] = &g_queue[side];
        *rwInit[side] = 0;
        mobileMenu[side][0x6C] = 0;
        *waitInit[side] = 0;
        *mainThread[side] = nullptr;
        if (void** storage = enterStorage(side))
            *storage = kEnterSent;
    }
    void restore() {
        if (!resolved) return;
        for (int side = 0; side < 2; ++side) {
            std::memcpy(scene[side], savedScene[side], 16);
            std::memcpy(ps[side], savedPs[side], 16);
            std::memcpy(rs[side], savedRs[side], 0x50);
            *gameState[side] = savedGameState[side];
            *forceGerman[side] = savedForceGerman[side];
            std::memcpy(front[side] + 0x40, &savedFrontLang[side],
                        4);
            std::memcpy(front[side] + 0x44, &savedFrontKb[side],
                        4);
            std::memcpy(front[side] + 0x48,
                        savedFrontPrefs[side], 4);
            front[side][0xA0] = savedFrontControl[side];
            std::memcpy(front[side] + 0xB0, savedFrontWin[side],
                        8);
            std::memcpy(settings[side] + 0x2B8,
                        &savedSettingsLang[side], 4);
            *renderQueue[side] = savedRenderQueue[side];
            *rwInit[side] = savedRwInit[side];
            mobileMenu[side][0x6C] = savedMobileMenu[side];
            *waitInit[side] = savedWaitInit[side];
            *mainThread[side] = savedMainThread[side];
            if (void** storage = enterStorage(side))
                *storage = savedEnter[side];
        }
        resolved = false;
    }
};
Seed* g_seed = nullptr;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    struct Tag { const void* p; const char* name; };
    const Tag tags[] = {
        {kCamArg, "ARG_CAM"},     {kCamScene, "SCENE_CAM"},
        {kWorld, "WORLD"},        {kMutex, "MUTEX"},
        {kThread, "THREAD"},      {kThreadNew, "THREAD_NEW"},
        {kArgv, "ARGV"},         {kAppName, "APPNAME"},
        {kRsPs, "RS_PS"},        {kEnterSent, "ENTER_SENT"},
        {kParam, "PARAM"},
    };
    for (const Tag& t : tags)
        if (p == t.p) return t.name;
    if (g_seed) {
        int side = g_side;
        if (p == g_seed->theText[side]) return "THETEXT";
        if (p == g_seed->controls[side]) return "CONTROLS";
        if (p == g_seed->mouseHelper[side]) return "MOUSEHELPER";
        if (p == g_seed->ps[side]) return "PSGLOBAL";
        if (p == g_seed->rs[side]) return "RSGLOBAL";
        if (p == g_seed->scene[side]) return "SCENE";
        const unsigned char* q =
            static_cast<const unsigned char*>(p);
        struct Range { const unsigned char* base; size_t n;
                       const char* name; };
        const Range ranges[] = {
            {g_seed->front[side], 0xC0, "FRONT"},
            {g_seed->settings[side], 0x2C0, "SETTINGS"},
            {g_seed->mobileMenu[side], 0x80, "MOBILEMENU"},
            {g_seed->rs[side], 0x50, "RSGLOBAL"},
            {g_seed->ps[side], 0x10, "PSGLOBAL"},
            {g_qbuf[side], sizeof g_qbuf[side] + 8, "QBUF"},
        };
        for (const Range& r : ranges)
            if (q >= r.base && q < r.base + r.n)
                return std::string(r.name) + "+" +
                       hexOff(q - r.base);
    }
    if (p == &g_queue[g_side]) return "QUEUE";
    if (p == g_enterGameFn[g_side]) return "ENTERGAMEFN";
    if (p == g_mainGameFn[g_side]) return "MAINGAMEFN";
    return "BADPTR";
}
std::string queueLog() {
    const Queue& q = g_queue[g_side];
    int32_t opcode = -999;
    if (q.mainWorkPointer > q.queueStart)
        std::memcpy(&opcode, q.mainWorkPointer - 4, 4);
    return "queue{multi=" + num(q.multiThread) +
           ",mutex=" + num(q.useMutex) +
           ",main=" + tagPtr(q.mainPointer) +
           ",work=" + tagPtr(q.mainWorkPointer) +
           ",end=" + tagPtr(q.queueEnd) +
           ",curCmd=" + num(q.curQueueingCommand) +
           ",opcode=" + num(opcode) + "}";
}
std::string stateLog(int side) {
    g_side = side;
    Seed& s = *g_seed;
    void** scenePtrs = reinterpret_cast<void**>(s.scene[side]);
    int32_t* ps32 = reinterpret_cast<int32_t*>(s.ps[side]);
    float mouse[2];
    std::memcpy(mouse, s.ps[side] + 4, 8);
    int32_t* rs32 = reinterpret_cast<int32_t*>(s.rs[side]);
    void** rsPtrs = reinterpret_cast<void**>(s.rs[side]);
    int32_t frontLang, frontKb, win[2], settingsLang;
    std::memcpy(&frontLang, s.front[side] + 0x40, 4);
    std::memcpy(&frontKb, s.front[side] + 0x44, 4);
    std::memcpy(win, s.front[side] + 0xB0, 8);
    std::memcpy(&settingsLang, s.settings[side] + 0x2B8, 4);
    void* enter = s.enterStorage(side)
                      ? *s.enterStorage(side)
                      : nullptr;
    return "state(scene{world=" + tagPtr(scenePtrs[0]) +
           ",camera=" + tagPtr(scenePtrs[1]) +
           "},ps{full=" + num(ps32[0]) +
           ",mouse=" + fbits(mouse[0]) + "/" + fbits(mouse[1]) +
           ",lastRender=" + hex32((uint32_t)ps32[3]) +
           "},rs{w=" + num(rs32[2]) + ",h=" + num(rs32[3]) +
           ",quit=" + num(rs32[5]) +
           ",ps=" + tagPtr(rsPtrs[3]) +
           "},gameState=" + num(*s.gameState[side]) +
           ",forceGerman=" + num(*s.forceGerman[side]) +
           ",front{osLang=" + num(frontLang) +
           ",kb=" + num(frontKb) +
           ",prefs=" + num(s.front[side][0x48]) + "," +
           hex32(s.front[side][0x49]) + "," +
           hex32(s.front[side][0x4A]) + "," +
           hex32(s.front[side][0x4B]) +
           ",control=" + num(s.front[side][0xA0]) +
           ",win=" + num(win[0]) + "," + num(win[1]) +
           "},settingsLang=" + num(settingsLang) +
           ",rwInit=" + num(*s.rwInit[side]) +
           ",waitInit=" + num(*s.waitInit[side]) +
           ",mainThread=" + tagPtr(*s.mainThread[side]) +
           ",enter=" + tagPtr(enter) + "," + queueLog() + ")";
}

// Preset perekam (definisi di header file).
int32_t g_camBeginRet = 1;
std::vector<uint32_t> g_timeMsQueue;
size_t g_timeMsIdx = 0;
int32_t g_langSelected = 0;
int32_t g_eventRet[64];
std::vector<int32_t> g_pauseQueue;
size_t g_pauseIdx = 0;
double g_timeAccurate = 0.0;
std::vector<int32_t> g_restartQueue;
size_t g_restartIdx = 0;
int32_t g_serviceRet = 0;
std::vector<int32_t> g_threadRunningQueue;
size_t g_threadRunningIdx = 0;
int g_threadRunningCalls = 0; // cap anti-macet batch36
void* g_launchRet = nullptr;
int32_t g_pointerX = 0, g_pointerY = 0;
int g_quitAfterDoGame = 0; // 0 = tidak pernah
int g_doGameCalls = 0;
int32_t g_gameStateAfterFirstDo = -1;
uint32_t g_srandTimePart = 0;
bool g_srandStackDiff = false;
MouseState g_mouseState;
void resetRun() {
    g_out.clear();
    g_camBeginRet = 1;
    g_timeMsQueue.clear();
    g_timeMsIdx = 0;
    g_langSelected = 0;
    for (int i = 0; i < 64; ++i) g_eventRet[i] = 1;
    g_pauseQueue.clear();
    g_pauseIdx = 0;
    g_timeAccurate = 0.0;
    g_restartQueue.clear();
    g_restartIdx = 0;
    g_serviceRet = 0;
    g_threadRunningQueue.clear();
    g_threadRunningIdx = 0;
    g_threadRunningCalls = 0;
    g_launchRet = kThreadNew;
    g_pointerX = 0;
    g_pointerY = 0;
    g_quitAfterDoGame = 0;
    g_doGameCalls = 0;
    g_gameStateAfterFirstDo = -1;
    g_srandTimePart = 0;
    g_srandStackDiff = false;
    for (int i = 0; i < 0x14; ++i)
        g_mouseState.b[i] = (unsigned char)(0x30 + i);
}
template <typename T>
T popQueue(const std::vector<T>& q, size_t& idx, T fallback) {
    return idx < q.size() ? q[idx++] : fallback;
}

// Perekam sink GOT.
int32_t recCamBegin(void* cam) {
    out("RwCameraBeginUpdate(" + tagPtr(cam) + ")->" +
        num(g_camBeginRet));
    return g_camBeginRet;
}
int32_t recEvent(int32_t ev, void* param) {
    int32_t ret = (ev >= 0 && ev < 64) ? g_eventRet[ev] : 1;
    std::string s = "RsEventHandler(ev=" + num(ev) + ",";
    if (ev == 0 && param) {
        int32_t* cs = static_cast<int32_t*>(param);
        s += "cameraSize{" + num(cs[0]) + "," + num(cs[1]) +
             "," + num(cs[2]) + "}";
    } else {
        s += "param=" + tagPtr(param);
    }
    out(s + ")->" + num(ret));
    return ret;
}
void recShowRaster(void* cam, void* raster, uint32_t flags) {
    out("RwCameraShowRaster(" + tagPtr(cam) + "," +
        tagPtr(raster) + "," + unum(flags) + ")");
}
uint32_t recTimeMS() {
    uint32_t ret = popQueue(g_timeMsQueue, g_timeMsIdx,
                            (uint32_t)0);
    out("OS_TimeMS()->" + unum(ret));
    return ret;
}
int32_t recLangSelected() {
    out("OS_LanguageUserSelected()->" + num(g_langSelected));
    return g_langSelected;
}
void recTextUnload(void* self, unsigned char v) {
    out("CText::Unload(" + tagPtr(self) + "," + num(v) + ")");
}
void recTextLoad(void* self, unsigned char v) {
    out("CText::Load(" + tagPtr(self) + "," + num(v) + ")");
}
void recMenuLoadSettings() { out("Menu_LoadSettings()"); }
void recLoadTelemetry() { out("LoadTelemetry()"); }
void recInitProfile() { out("InitProfileData()"); }
void recInputUpdate(int32_t mode) {
    out("LIB_InputUpdate(" + num(mode) + ")");
}
double recTimeAccurate() {
    out("OS_TimeAccurate()->" + dbits(g_timeAccurate));
    return g_timeAccurate;
}
void recSrand(uint32_t seed) {
    if (g_srandStackDiff) {
        uint32_t diff = seed - g_srandTimePart;
        out(std::string("srand(seed=") +
            (diff ? "STACK+time" : "time-only") + ")");
    } else {
        out("srand(seed=" + unum(seed) + ")");
    }
}
void recMouseSetPos(void* pos) {
    float xy[2];
    std::memcpy(xy, pos, 8);
    out("RsMouseSetPos(" + fbits(xy[0]) + "," + fbits(xy[1]) +
        ")");
}
int32_t recSystemCheckPause(int32_t timeout) {
    int32_t ret = popQueue(g_pauseQueue, g_pauseIdx, 0);
    out("OS_SystemCheckPause(" + num(timeout) + ")->" +
        num(ret));
    return ret;
}
void recUpdateUsage(bool active) {
    out(std::string("updateUsage(") +
        (active ? "true" : "false") + ")");
}
void recPointerCoords(int32_t pointer, int32_t* x, int32_t* y,
                      float* pressure) {
    out("LIB_PointerGetCoordinates(" + num(pointer) + "," +
        tagPtr(x) + "," + tagPtr(y) + "," + tagPtr(pressure) +
        ")->" + num(g_pointerX) + "," + num(g_pointerY));
    if (x) *x = g_pointerX;
    if (y) *y = g_pointerY;
}
void recDoGameState() {
    ++g_doGameCalls;
    out("DoGameState(#" + num(g_doGameCalls) + ")");
    // Cap anti-macet batch37: loop MainGameFunc hanya
    // keluar lewat RsGlobal.quit; preset quitAfterDoGame=0
    // (tidak pernah) = hang tanpa record. Sesudah 64
    // panggilan paksa quit, log CAP jadi bukti fail.
    if (g_doGameCalls > 64 && g_seed) {
        out("DoGameState(CAP)->quit");
        int32_t* rs32 =
            reinterpret_cast<int32_t*>(g_seed->rs[g_side]);
        rs32[5] = 1;
    }
    if (g_doGameCalls == 1 && g_gameStateAfterFirstDo >= 0 &&
        g_seed)
        *g_seed->gameState[g_side] =
            (uint32_t)g_gameStateAfterFirstDo;
    if (g_quitAfterDoGame &&
        g_doGameCalls >= g_quitAfterDoGame && g_seed) {
        int32_t* rs32 =
            reinterpret_cast<int32_t*>(g_seed->rs[g_side]);
        rs32[5] = 1; // RsGlobal.quit
    }
}
void recCloudSave() { out("SCCloudSaveStateUpdate()"); }
int32_t recDoGameRestart() {
    int32_t ret = popQueue(g_restartQueue, g_restartIdx, 0);
    out("DoGameRestart()->" + num(ret));
    return ret;
}
void recQueueFlush(void* self) {
    out("RenderQueue::Flush(" + tagPtr(self) + ") " +
        queueLog());
}
void recQueueKill() { out("RenderQueue::Kill()"); }
void recMemoryShutdown() { out("CMemoryMgr::Shutdown()"); }
void recScreenSetRes(uint32_t w, uint32_t h) {
    out("OS_ScreenSetResolution(" + unum(w) + "," + unum(h) +
        ")");
}
int32_t recServiceAppCommand(const char* cmd, const char* arg) {
    out(std::string("OS_ServiceAppCommand(\"") +
        (cmd ? cmd : "null") + "\",\"" + (arg ? arg : "null") +
        "\")->" + num(g_serviceRet));
    return g_serviceRet;
}
int32_t recMpgInit() {
    out("mpg123_init()->0");
    return 0;
}
void recMpgExit() { out("mpg123_exit()"); }
void recControlsBlank(void* self) {
    out("CControllerConfigManager::MakeControllerActionsBlank(" +
        tagPtr(self) + ")");
}
void recControlsConfig(void* self) {
    out("CControllerConfigManager::"
        "InitDefaultControlConfiguration(" +
        tagPtr(self) + ")");
}
MouseState recGetMouseSetUp(void* self) {
    out("CMousePointerStateHelper::GetMouseSetUp(" +
        tagPtr(self) + ")->bytes=" +
        bytesHex(g_mouseState.b, 0x14));
    return g_mouseState;
}
void recControlsMouse(void* self, const unsigned char* state,
                      bool flag) {
    out("CControllerConfigManager::"
        "InitDefaultControlConfigMouse(" +
        tagPtr(self) + ",bytes=" +
        (state ? bytesHex(state, 0x14) : std::string("null")) +
        ",flag=" + (flag ? "true" : "false") + ")");
}
void recControlsJoypad(void* self, uint32_t v) {
    out("CControllerConfigManager::"
        "InitDefaultControlConfigJoyPad(" +
        tagPtr(self) + "," + unum(v) + ")");
}
void recThreadMakeCurrent() { out("OS_ThreadMakeCurrent()"); }
void recThreadUnmakeCurrent() {
    out("OS_ThreadUnmakeCurrent()");
}
void recQueueInitialize() { out("RenderQueue::Initialize()"); }
void recMutexObtain(void* mutex) {
    out("OS_MutexObtain(" + tagPtr(mutex) + ") " + queueLog());
}
void recMutexRelease(void* mutex) {
    out("OS_MutexRelease(" + tagPtr(mutex) + ") " + queueLog());
}
int32_t recQueueProcess(void* self) {
    out("RenderQueue::Process(" + tagPtr(self) + ") " +
        queueLog() + "->1");
    return 1;
}
void recSetRendererDefaults() {
    out("MobileSettings::SetRendererDefaults()");
}
bool recThreadIsRunning(void* thread) {
    // Cap anti-macet (batch36): busy-wait OS_ApplicationTick
    // `while (!IsRunning) Sleep(1000)` tidak pernah keluar
    // bila antrean preset habis (fallback 0) -- case
    // w47_app_tick macet di run parsial. Sesudah 16 panggilan
    // kembalikan true agar loop keluar dan log cap menjadi
    // bukti fail, bukan hang tanpa record.
    if (++g_threadRunningCalls > 16) {
        out("OS_ThreadIsRunning(CAP)->true");
        return true;
    }
    int32_t ret =
        popQueue(g_threadRunningQueue, g_threadRunningIdx, 0);
    out("OS_ThreadIsRunning(" + tagPtr(thread) + ")->" +
        (ret ? "true" : "false"));
    return ret != 0;
}
void recThreadSleep(int32_t ms) {
    out("OS_ThreadSleep(" + num(ms) + ")");
}
void recThreadClose(void* thread) {
    out("OS_ThreadClose(" + tagPtr(thread) + ")");
}
void* recThreadLaunch(void* func, void* param, int32_t stack,
                      const char* name, int32_t field,
                      int32_t prio) {
    out("OS_ThreadLaunch(" + tagPtr(func) + "," +
        tagPtr(param) + "," + num(stack) + ",\"" +
        (name ? name : "null") + "\"," + num(field) + "," +
        num(prio) + ")->" + tagPtr(g_launchRet));
    return g_launchRet;
}

// ------------------------------------------------------- GOT perekam
// Slot GOT per nama simbol: DT_JMPREL (PLT, pola wave41-46)
// lalu DT_RELA (data, untuk EnterGameFromSCFunc).
void** findGotSlot(void* fnPtr, const char* name) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return nullptr;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return nullptr;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return nullptr;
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
    if (!symtab || !strtab) return nullptr;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                return reinterpret_cast<void**>(base +
                                                 rel->r_offset);
        }
    }
    return nullptr;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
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
    Seed seed;
    ~Sides() {
        for (auto& p : patches) p.restore();
        seed.restore();
    }
};

using CamBeginFn = int32_t (*)(void*);
using CamShowFn = void (*)(void*);
using TimerFn = uint32_t (*)();
using InitFn = int32_t (*)();
using LangFn = void (*)();
using UpdateInputFn = void (*)();
using MainGameFn = uint32_t (*)(void*);
using AppInitFn = bool (*)(int32_t, const char**);
using AppStartupFn = bool (*)(int32_t, int32_t, int32_t,
                              const char**);
using AppTickFn = bool (*)(float);
using RsKeyFn = int32_t (*)(int32_t);

struct Fns {
    CamBeginFn camBegin[2];
    CamShowFn camShow[2];
    TimerFn timer[2];
    InitFn init[2];
    LangFn lang[2];
    UpdateInputFn updateInput[2];
    MainGameFn mainGame[2];
    AppInitFn appInit[2];
    AppStartupFn appStartup[2];
    AppTickFn appTick[2];
    RsKeyFn rsKey[2];
};

// Patch ke-43 slot sink kedua DSO + slot data
// EnterGameFromSCFunc; anchor = MainGameFunc per sisi
// (setup, klaimnya di case w47_main_game).
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_Z19psCameraBeginUpdateP8RwCamera",
                f.camBegin[0], f.camBegin[1]) ||
        !c.pair("_Z18psCameraShowRasterP8RwCamera",
                f.camShow[0], f.camShow[1]) ||
        !c.pair("_Z7psTimerv", f.timer[0], f.timer[1]) ||
        !c.pair("_Z12psInitializev", f.init[0], f.init[1]) ||
        !c.pair("_Z18InitialiseLanguagev", f.lang[0],
                f.lang[1]) ||
        !c.pair("_Z11UpdateInputv", f.updateInput[0],
                f.updateInput[1]) ||
        !c.pair("_Z12MainGameFuncPv", f.mainGame[0],
                f.mainGame[1]) ||
        !c.pair("_Z24OS_ApplicationInitializeiPPKc",
                f.appInit[0], f.appInit[1]) ||
        !c.pair("_Z21OS_ApplicationStartupiiiPPKc",
                f.appStartup[0], f.appStartup[1]) ||
        !c.pair("_Z18OS_ApplicationTickf", f.appTick[0],
                f.appTick[1]) ||
        !c.pair("_Z13RsKeyToOSWKey10RsKeyCodes", f.rsKey[0],
                f.rsKey[1]))
        return false;
    g_mainGameFn[0] = reinterpret_cast<void*>(f.mainGame[0]);
    g_mainGameFn[1] = reinterpret_cast<void*>(f.mainGame[1]);
    g_enterGameFn[0] = c.orig<void*>("_Z15EnterGameFromSCv");
    g_enterGameFn[1] = c.rev<void*>("_Z15EnterGameFromSCv");
    if (!g_enterGameFn[0] || !g_enterGameFn[1]) {
        c.check(false, "w47 EnterGameFromSC pair");
        return false;
    }
    if (!s.seed.resolve(c)) return false;
    g_seed = &s.seed;
    struct Sink {
        const char* mangled;
        void* fn;
    };
    const Sink sinks[] = {
        {"_Z19RwCameraBeginUpdateP8RwCamera",
         reinterpret_cast<void*>(&recCamBegin)},
        {"_Z14RsEventHandler7RsEventPv",
         reinterpret_cast<void*>(&recEvent)},
        {"_Z18RwCameraShowRasterP8RwCameraPvj",
         reinterpret_cast<void*>(&recShowRaster)},
        {"_Z9OS_TimeMSv", reinterpret_cast<void*>(&recTimeMS)},
        {"_Z23OS_LanguageUserSelectedv",
         reinterpret_cast<void*>(&recLangSelected)},
        {"_ZN5CText6UnloadEh",
         reinterpret_cast<void*>(&recTextUnload)},
        {"_ZN5CText4LoadEh",
         reinterpret_cast<void*>(&recTextLoad)},
        {"_Z17Menu_LoadSettingsv",
         reinterpret_cast<void*>(&recMenuLoadSettings)},
        {"_Z13LoadTelemetryv",
         reinterpret_cast<void*>(&recLoadTelemetry)},
        {"_Z15InitProfileDatav",
         reinterpret_cast<void*>(&recInitProfile)},
        {"_Z15LIB_InputUpdatei",
         reinterpret_cast<void*>(&recInputUpdate)},
        {"_Z15OS_TimeAccuratev",
         reinterpret_cast<void*>(&recTimeAccurate)},
        {"srand", reinterpret_cast<void*>(&recSrand)},
        {"_Z13RsMouseSetPosP5RwV2d",
         reinterpret_cast<void*>(&recMouseSetPos)},
        {"_Z19OS_SystemCheckPausei",
         reinterpret_cast<void*>(&recSystemCheckPause)},
        {"_Z11updateUsageb",
         reinterpret_cast<void*>(&recUpdateUsage)},
        {"_Z25LIB_PointerGetCoordinatesiPiS_Pf",
         reinterpret_cast<void*>(&recPointerCoords)},
        {"_Z11DoGameStatev",
         reinterpret_cast<void*>(&recDoGameState)},
        {"_Z22SCCloudSaveStateUpdatev",
         reinterpret_cast<void*>(&recCloudSave)},
        {"_Z13DoGameRestartv",
         reinterpret_cast<void*>(&recDoGameRestart)},
        {"_ZN11RenderQueue5FlushEv",
         reinterpret_cast<void*>(&recQueueFlush)},
        {"_ZN11RenderQueue4KillEv",
         reinterpret_cast<void*>(&recQueueKill)},
        {"_ZN10CMemoryMgr8ShutdownEv",
         reinterpret_cast<void*>(&recMemoryShutdown)},
        {"_Z22OS_ScreenSetResolutionjj",
         reinterpret_cast<void*>(&recScreenSetRes)},
        {"_Z20OS_ServiceAppCommandPKcS0_",
         reinterpret_cast<void*>(&recServiceAppCommand)},
        {"mpg123_init", reinterpret_cast<void*>(&recMpgInit)},
        {"mpg123_exit", reinterpret_cast<void*>(&recMpgExit)},
        {"_ZN24CControllerConfigManager26"
         "MakeControllerActionsBlankEv",
         reinterpret_cast<void*>(&recControlsBlank)},
        {"_ZN24CControllerConfigManager31"
         "InitDefaultControlConfigurationEv",
         reinterpret_cast<void*>(&recControlsConfig)},
        {"_ZN24CMousePointerStateHelper13GetMouseSetUpEv",
         reinterpret_cast<void*>(&recGetMouseSetUp)},
        {"_ZN24CControllerConfigManager29"
         "InitDefaultControlConfigMouseERK21"
         "CMouseControllerStateb",
         reinterpret_cast<void*>(&recControlsMouse)},
        {"_ZN24CControllerConfigManager30"
         "InitDefaultControlConfigJoyPadEj",
         reinterpret_cast<void*>(&recControlsJoypad)},
        {"_Z20OS_ThreadMakeCurrentv",
         reinterpret_cast<void*>(&recThreadMakeCurrent)},
        {"_Z22OS_ThreadUnmakeCurrentv",
         reinterpret_cast<void*>(&recThreadUnmakeCurrent)},
        {"_ZN11RenderQueue10InitializeEv",
         reinterpret_cast<void*>(&recQueueInitialize)},
        {"_Z14OS_MutexObtainPv",
         reinterpret_cast<void*>(&recMutexObtain)},
        {"_Z15OS_MutexReleasePv",
         reinterpret_cast<void*>(&recMutexRelease)},
        {"_ZN11RenderQueue7ProcessEv",
         reinterpret_cast<void*>(&recQueueProcess)},
        {"_ZN14MobileSettings19SetRendererDefaultsEv",
         reinterpret_cast<void*>(&recSetRendererDefaults)},
        {"_Z18OS_ThreadIsRunningPv",
         reinterpret_cast<void*>(&recThreadIsRunning)},
        {"_Z14OS_ThreadSleepi",
         reinterpret_cast<void*>(&recThreadSleep)},
        {"_Z14OS_ThreadClosePv",
         reinterpret_cast<void*>(&recThreadClose)},
        {"_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority",
         reinterpret_cast<void*>(&recThreadLaunch)},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        void* anchor = reinterpret_cast<void*>(f.mainGame[side]);
        // Slot data EnterGameFromSCFunc (bukan dipatch:
        // storage-nya yang di-seed/dibaca).
        void** enterSlot = findGotSlot(anchor,
                                       "EnterGameFromSCFunc");
        if (!enterSlot)
            enterSlot = findGotSlot(anchor,
                                    "rev_EnterGameFromSCFunc");
        c.check(enterSlot != nullptr && *enterSlot != nullptr,
                side ? "w47 slot GOT data rev "
                       "EnterGameFromSCFunc"
                     : "w47 slot GOT data orig "
                       "EnterGameFromSCFunc");
        if (!enterSlot || !*enterSlot) {
            ok = false;
        } else {
            s.seed.enterGot[side] =
                reinterpret_cast<void***>(enterSlot);
            s.seed.savedEnter[side] =
                *s.seed.enterStorage(side);
        }
        for (const Sink& sink : sinks) {
            std::vector<void**> slots;
            if (side) {
                std::string revName =
                    std::string("rev_") + sink.mangled;
                if (void** slot =
                        findGotSlot(anchor, revName.c_str()))
                    slots.push_back(slot);
                if (void** slot =
                        findGotSlot(anchor, sink.mangled))
                    slots.push_back(slot);
            } else if (void** slot =
                           findGotSlot(anchor, sink.mangled)) {
                slots.push_back(slot);
            }
            c.check(!slots.empty(),
                    (std::string("w47 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.mangled)
                        .c_str());
            if (slots.empty()) {
                ok = false;
                continue;
            }
            for (void** slot : slots) {
                bool dup = false;
                for (auto& p : s.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(slot, sink.fn))
                    ok = false;
            }
        }
    }
    c.check(ok, "w47 GOT patch sink osw");
    return ok;
}

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const char* what, F&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        resetRun();
        g_seed->seedBase(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg = std::string(what) + " log beda @" +
                          num((long long)i) + " orig=" +
                          (i < logs[0].size() ? logs[0][i]
                                              : "<habis>") +
                          " rev=" +
                          (i < logs[1].size() ? logs[1][i]
                                              : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, what);
}

// Model pemetaan bahasa InitialiseLanguage (Osw.cpp).
int32_t langFor(int32_t osLanguage) {
    switch (osLanguage) {
    case 6: case 7: return 1;  // French
    case 8: return 2;          // German
    case 10: return 3;         // Italian
    case 4: case 5: return 4;  // Spanish
    case 11: return 5;         // Russian
    case 14: return 6;         // Japanese
    default: return 0;         // English
    }
}

} // namespace wave47

// ------------------------------------------------------------- cases
DT_TEST(wave47, w47_ps_camera_begin,
        "_Z19psCameraBeginUpdateP8RwCamera") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    for (int32_t preset : {1, -3, 0}) {
        script(c,
               {"RwCameraBeginUpdate(SCENE_CAM)->" +
                    num(preset),
                std::string("ret=") + (preset ? "1" : "0")},
               "w47 psCameraBeginUpdate", [&](int side) {
                   g_camBeginRet = preset;
                   out("ret=" +
                       num(f.camBegin[side](kCamArg)));
                   out(stateLog(side));
               });
    }
    script(c,
           {"RsEventHandler(ev=38,param=null)->1", "ret=0",
            "sinks=3"},
           "w47 psCameraBeginUpdate fail event",
           [&](int side) {
               g_camBeginRet = 0;
               int before = (int)g_out.size();
               out("ret=" + num(f.camBegin[side](kCamArg)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
           });
}

DT_TEST(wave47, w47_ps_camera_show,
        "_Z18psCameraShowRasterP8RwCamera") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c, {"RwCameraShowRaster(ARG_CAM,null,0)", "sinks=1"},
           "w47 psCameraShowRaster", [&](int side) {
               int before = (int)g_out.size();
               f.camShow[side](kCamArg);
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });
    script(c, {"RwCameraShowRaster(null,null,0)"},
           "w47 psCameraShowRaster null", [&](int side) {
               f.camShow[side](nullptr);
           });
}

DT_TEST(wave47, w47_ps_timer, "_Z7psTimerv") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"OS_TimeMS()->0", "ret=0", "OS_TimeMS()->123456",
            "ret=123456", "OS_TimeMS()->4294967295",
            "ret=4294967295"},
           "w47 psTimer", [&](int side) {
               g_timeMsQueue = {0, 123456, 4294967295u};
               for (int i = 0; i < 3; ++i)
                   out("ret=" + unum(f.timer[side]()));
           });
}

DT_TEST(wave47, w47_initialise_lang,
        "_Z18InitialiseLanguagev") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    const int32_t selected[] = {6, 7, 8, 10, 4, 5, 11, 14,
                                0, 9, 12, 13, -1, 100};
    for (int32_t sel : selected) {
        int32_t lang = langFor(sel);
        script(c,
               {"OS_LanguageUserSelected()->" + num(sel),
                "CText::Unload(THETEXT,0)",
                "CText::Load(THETEXT,0)",
                "front{osLang=" + num(sel) +
                    ",kb=" + num(lang) +
                    ",prefs=" + num(lang) + ",0x11,0x22,0x33",
                "settingsLang=" + num(lang)},
               "w47 InitialiseLanguage", [&](int side) {
                   g_langSelected = sel;
                   f.lang[side]();
                   out(stateLog(side));
               });
    }
    // ForceGermanBuild menimpa hasil pilihan OS (tetap
    // dipanggil): selected 6 (French) -> osLang 8 German.
    script(c,
           {"OS_LanguageUserSelected()->6",
            "front{osLang=8,kb=2,prefs=2,0x11,0x22,0x33",
            "settingsLang=2", "forceGerman=1"},
           "w47 InitialiseLanguage forced german",
           [&](int side) {
               *s.seed.forceGerman[side] = 1;
               g_langSelected = 6;
               f.lang[side]();
               out(stateLog(side));
           });
}

DT_TEST(wave47, w47_ps_initialize, "_Z12psInitializev") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"OS_LanguageUserSelected()->11",
            "CText::Unload(THETEXT,0)", "CText::Load(THETEXT,0)",
            "Menu_LoadSettings()", "LoadTelemetry()",
            "InitProfileData()", "ret=1",
            "ps{full=0,mouse=0x0/0x0,lastRender=0x12345678}",
            "rs{w=1920,h=1080,quit=0,ps=PSGLOBAL}",
            "gameState=0", "enter=ENTERGAMEFN",
            "front{osLang=11,kb=5,prefs=5,0x11,0x22,0x33",
            "settingsLang=5"},
           "w47 psInitialize", [&](int side) {
               g_langSelected = 11;
               out("ret=" + num(f.init[side]()));
               out(stateLog(side));
           });
    script(c,
           {"OS_LanguageUserSelected()->6",
            "front{osLang=8,kb=2,prefs=2,0x11,0x22,0x33",
            "enter=ENTERGAMEFN", "ret=1"},
           "w47 psInitialize forced german", [&](int side) {
               *s.seed.forceGerman[side] = 1;
               g_langSelected = 6;
               out("ret=" + num(f.init[side]()));
               out(stateLog(side));
           });
}

DT_TEST(wave47, w47_update_input, "_Z11UpdateInputv") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c, {"LIB_InputUpdate(1)", "sinks=1"},
           "w47 UpdateInput", [&](int side) {
               int before = (int)g_out.size();
               f.updateInput[side]();
               out("sinks=" +
                   num((long long)g_out.size() - before));
           });
}

DT_TEST(wave47, w47_main_game, "_Z12MainGameFuncPv") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    const uint32_t seed25 =
        (uint32_t)(2.5 * 1234234234.0);
    script(c,
           {"srand(seed=" + unum(seed25) + ")",
            "RsEventHandler(ev=0,cameraSize{0,1920,1080})->1",
            "RsMouseSetPos(" + fbits(960.0f) + "," +
                fbits(540.0f) + ")",
            "DoGameRestart()->0",
            "RsEventHandler(ev=22,param=null)->1",
            "RsEventHandler(ev=25,param=null)->1",
            "RenderQueue::Flush(QUEUE)", "RenderQueue::Kill()",
            "CMemoryMgr::Shutdown()", "ret=0", "rwInit=1",
            "sinks=10"},
           "w47 MainGameFunc quit immediate", [&](int side) {
               int32_t* rs32 =
                   reinterpret_cast<int32_t*>(s.seed.rs[side]);
               rs32[5] = 1; // quit
               g_timeAccurate = 2.5;
               g_restartQueue = {0};
               int before = (int)g_out.size();
               out("ret=" + unum(f.mainGame[side](nullptr)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });

    // Loop dalam 2 iterasi + restart sekali. Statik
    // lastUsageTime awal 0: iterasi-2 now=100000 jatuh
    // tempo usage; skrip berikut bergantung nilai itu.
    const uint32_t seed05 =
        (uint32_t)(0.5 * 1234234234.0);
    script(c,
           {"srand(seed=" + unum(seed05) + ")",
            "OS_SystemCheckPause(10)->1", "updateUsage(false)",
            "OS_SystemCheckPause(-1)->7", "updateUsage(true)",
            "LIB_PointerGetCoordinates(0,FRONT+0xb0,"
            "FRONT+0xb4,null)->111,222",
            "DoGameState(#1)", "SCCloudSaveStateUpdate()",
            "OS_SystemCheckPause(10)->0", "OS_TimeMS()->100000",
            "LIB_InputUpdate(1)", "DoGameState(#2)",
            "DoGameRestart()->1", "DoGameRestart()->0",
            "ret=0", "gameState=3", "win=111,222",
            "doGameCalls=2"},
           "w47 MainGameFunc inner loop + restart",
           [&](int side) {
               *s.seed.gameState[side] = 9;
               g_gameStateAfterFirstDo = 3;
               g_quitAfterDoGame = 2;
               g_pauseQueue = {1, 7, 0};
               g_timeMsQueue = {100000};
               g_timeAccurate = 0.5;
               g_pointerX = 111;
               g_pointerY = 222;
               g_restartQueue = {1, 0};
               out("ret=" + unum(f.mainGame[side](nullptr)));
               out("doGameCalls=" + num(g_doGameCalls));
               out(stateLog(side));
           });

    // wantsRestart melewati loop dalam; param!=null suku
    // stack seed tak-nol di atas suku waktu preset 1.0.
    script(c,
           {"srand(seed=STACK+time)", "DoGameRestart()->0",
            "ret=0", "sinks=10"},
           "w47 MainGameFunc wantsRestart", [&](int side) {
               s.seed.mobileMenu[side][0x6C] = 1;
               g_timeAccurate = 1.0;
               g_srandTimePart =
                   (uint32_t)(1.0 * 1234234234.0);
               g_srandStackDiff = true;
               g_restartQueue = {0};
               int before = (int)g_out.size();
               out("ret=" + unum(f.mainGame[side](kParam)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });

    // Usage belum jatuh tempo (lastUsageTime=100000 dari
    // skrip loop dalam, now=100050): tanpa updateUsage,
    // dibuktikan hitungan sink persis.
    script(c,
           {"OS_SystemCheckPause(10)->0", "OS_TimeMS()->100050",
            "LIB_InputUpdate(1)", "DoGameState(#1)",
            "ret=0", "sinks=17"},
           "w47 MainGameFunc usage not due", [&](int side) {
               g_quitAfterDoGame = 1;
               g_pauseQueue = {0};
               g_timeMsQueue = {100050};
               g_timeAccurate = 0.25;
               g_restartQueue = {0};
               int before = (int)g_out.size();
               out("ret=" + unum(f.mainGame[side](nullptr)));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });
}

DT_TEST(wave47, w47_app_initialize,
        "_Z24OS_ApplicationInitializeiPPKc") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    struct Case { int32_t argc; int32_t service; };
    for (Case cs : {Case{0, 0}, Case{1, 1}, Case{2, 2},
                    Case{5, 3}}) {
        std::vector<std::string> want = {
            "OS_ServiceAppCommand(\"ForceGermanBuild\",\"\")->" +
                num(cs.service),
            "forceGerman=" + num(cs.service & 1), "ret=1",
            "sinks=" + num(cs.argc >= 2 ? 3 : 2)};
        if (cs.argc >= 2)
            want.push_back("OS_ScreenSetResolution(1280,720)");
        script(c, want, "w47 OS_ApplicationInitialize",
               [&](int side) {
                   g_serviceRet = cs.service;
                   int before = (int)g_out.size();
                   bool ret = f.appInit[side](
                       cs.argc,
                       reinterpret_cast<const char**>(kArgv));
                   out("ret=" + num(ret ? 1 : 0));
                   out("sinks=" +
                       num((long long)g_out.size() - before));
                   out(stateLog(side));
               });
    }
}

DT_TEST(wave47, w47_app_startup,
        "_Z21OS_ApplicationStartupiiiPPKc") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    std::string mouseBytes;
    {
        unsigned char b[0x14];
        for (int i = 0; i < 0x14; ++i) b[i] = 0x30 + i;
        mouseBytes = bytesHex(b, 0x14);
    }
    script(c,
           {"mpg123_init()->0",
            "RsEventHandler(ev=24,param=null)->1",
            "CControllerConfigManager::"
            "MakeControllerActionsBlank(CONTROLS)",
            "CControllerConfigManager::"
            "InitDefaultControlConfiguration(CONTROLS)",
            "CMousePointerStateHelper::GetMouseSetUp("
            "MOUSEHELPER)->bytes=" +
                mouseBytes,
            "CControllerConfigManager::"
            "InitDefaultControlConfigMouse(CONTROLS,bytes=" +
                mouseBytes + ",flag=true)",
            "CControllerConfigManager::"
            "InitDefaultControlConfigJoyPad(CONTROLS,32)",
            "OS_ThreadMakeCurrent()", "RenderQueue::Initialize()",
            "OS_MutexObtain(MUTEX) queue{multi=0,mutex=1,"
            "main=QBUF+0x100,work=QBUF+0x104,end=QBUF+0x1000,"
            "curCmd=44,opcode=44}",
            "OS_MutexRelease(MUTEX) queue{multi=0,mutex=1,"
            "main=QBUF+0x104,work=QBUF+0x104,end=QBUF+0x1000,"
            "curCmd=44,opcode=44}",
            "RenderQueue::Process(QUEUE)", "RenderQueue::Flush("
            "QUEUE)",
            "MobileSettings::SetRendererDefaults()",
            "RsEventHandler(ev=21,param=null)->1", "ret=1",
            "waitInit=1", "sinks=16"},
           "w47 OS_ApplicationStartup success",
           [&](int side) {
               g_queue[side].useMutex = true;
               int before = (int)g_out.size();
               bool ret = f.appStartup[side](
                   1, 2, 3,
                   reinterpret_cast<const char**>(kArgv));
               out("ret=" + num(ret ? 1 : 0));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });

    script(c,
           {"mpg123_init()->0",
            "RsEventHandler(ev=24,param=null)->0", "ret=0",
            "waitInit=0", "sinks=3"},
           "w47 OS_ApplicationStartup initialize fail",
           [&](int side) {
               g_eventRet[24] = 0;
               int before = (int)g_out.size();
               bool ret = f.appStartup[side](
                   0, 0, 0,
                   reinterpret_cast<const char**>(kArgv));
               out("ret=" + num(ret ? 1 : 0));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });

    // multiThread: tanpa Process; cursor dekat ujung:
    // Flush kondisional + Flush selalu (2x); controlMethod
    // nonzero -> flag mouse false; tanpa mutex.
    script(c,
           {"InitDefaultControlConfigMouse(CONTROLS,bytes=" +
                mouseBytes + ",flag=false)",
            "ret=1", "sinks=14", "flushCount=2",
            "main=QBUF+0xc08,work=QBUF+0xc08"},
           "w47 OS_ApplicationStartup multithread flush",
           [&](int side) {
               g_queue[side].multiThread = true;
               g_queue[side].mainPointer =
                   g_queue[side].queueStart + 0xC04;
               g_queue[side].mainWorkPointer =
                   g_queue[side].queueStart + 0xC04;
               s.seed.front[side][0xA0] = 3;
               int before = (int)g_out.size();
               bool ret = f.appStartup[side](
                   0, 0, 0,
                   reinterpret_cast<const char**>(kArgv));
               int flushCount = 0;
               for (size_t i = before; i < g_out.size(); ++i)
                   if (g_out[i].find("RenderQueue::Flush") == 0)
                       ++flushCount;
               out("ret=" + num(ret ? 1 : 0));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out("flushCount=" + num(flushCount));
               out(stateLog(side));
           });

    script(c,
           {"RsEventHandler(ev=21,param=null)->0",
            "RsEventHandler(ev=25,param=null)->1", "ret=0",
            "waitInit=1"},
           "w47 OS_ApplicationStartup rwinit fail",
           [&](int side) {
               g_eventRet[21] = 0;
               bool ret = f.appStartup[side](
                   0, 0, 0,
                   reinterpret_cast<const char**>(kArgv));
               out("ret=" + num(ret ? 1 : 0));
               out(stateLog(side));
           });
}

DT_TEST(wave47, w47_app_tick, "_Z18OS_ApplicationTickf") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"OS_ThreadIsRunning(THREAD)->true",
            "OS_ThreadSleep(5000)", "ret=1",
            "mainThread=THREAD", "sinks=3"},
           "w47 OS_ApplicationTick running", [&](int side) {
               *s.seed.mainThread[side] = kThread;
               g_threadRunningQueue = {1};
               int before = (int)g_out.size();
               bool ret = f.appTick[side](0.016f);
               out("ret=" + num(ret ? 1 : 0));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });
    script(c,
           {"OS_ThreadIsRunning(THREAD)->false",
            "OS_ThreadClose(THREAD)", "mpg123_exit()", "ret=0",
            "mainThread=THREAD", "sinks=4"},
           "w47 OS_ApplicationTick finished", [&](int side) {
               *s.seed.mainThread[side] = kThread;
               g_threadRunningQueue = {0};
               int before = (int)g_out.size();
               bool ret = f.appTick[side](-1.0f);
               out("ret=" + num(ret ? 1 : 0));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });
    script(c,
           {"OS_ThreadUnmakeCurrent()",
            "OS_ThreadLaunch(MAINGAMEFN,null,1,\"MainThread\","
            "1,2)->THREAD_NEW",
            "OS_ThreadIsRunning(THREAD_NEW)->false",
            "OS_ThreadSleep(1000)",
            "OS_ThreadIsRunning(THREAD_NEW)->true", "ret=1",
            "mainThread=THREAD_NEW", "sinks=8"},
           "w47 OS_ApplicationTick launch", [&](int side) {
               g_threadRunningQueue = {0, 1}; // false,Sleep,true (model di atas)
               int before = (int)g_out.size();
               bool ret = f.appTick[side](0.0f);
               out("ret=" + num(ret ? 1 : 0));
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog(side));
           });
}

DT_TEST(wave47, w47_rs_key, "_Z13RsKeyToOSWKey10RsKeyCodes") {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Model switch MiscFree7.cpp (jump table 0x7656FC).
    auto model = [](int32_t key) -> int32_t {
        switch (key) {
        case 1000: return 0;
        case 96: case 126: return 13;
        case 48: return 14;
        case 49: return 15;
        case 50: return 16;
        case 51: return 17;
        case 52: return 18;
        case 53: return 19;
        case 54: return 20;
        case 55: return 21;
        case 56: return 22;
        case 57: return 23;
        case 45: case 95: return 24;
        case 43: case 61: return 25;
        case 1042: return 26;
        case 1043: return 27;
        case 81: case 113: return 28;
        case 87: case 119: return 29;
        case 69: case 101: return 30;
        case 82: case 114: return 31;
        case 84: case 116: return 32;
        case 89: case 121: return 33;
        case 85: case 117: return 34;
        case 73: case 105: return 35;
        case 79: case 111: return 36;
        case 80: case 112: return 37;
        case 91: case 123: return 38;
        case 93: case 125: return 39;
        case 47: case 63: return 40;
        case 1044: return 41;
        case 65: case 97: return 42;
        case 83: case 115: return 43;
        case 68: case 100: return 44;
        case 70: case 102: return 45;
        case 71: case 103: return 46;
        case 72: case 104: return 47;
        case 74: case 106: return 48;
        case 75: case 107: return 49;
        case 76: case 108: return 50;
        case 58: case 59: return 51;
        case 34: case 39: return 52;
        case 1039: case 1045: return 53;
        case 1046: case 1048: return 54;
        case 90: case 122: return 55;
        case 88: case 120: return 56;
        case 67: case 99: return 57;
        case 86: case 118: return 58;
        case 66: case 98: return 59;
        case 78: case 110: return 60;
        case 77: case 109: return 61;
        case 44: case 60: return 62;
        case 46: case 62: return 63;
        case 92: case 124: return 64;
        case 1047: return 65;
        case 1049: return 66;
        case 1051: return 67;
        case 1052: return 69;
        case 1050: return 70;
        case 1013: return 73;
        case 1014: return 74;
        case 1015: return 75;
        case 1016: return 76;
        case 1017: return 77;
        case 1018: return 78;
        case 1019: return 79;
        case 1020: return 80;
        case 1021: return 81;
        case 1022: return 82;
        case 1023: case 1033: case 1040: case 1041: return 83;
        case 1024: return 84;
        case 1026: return 85;
        case 1035: return 86;
        case 1036: return 87;
        case 1037: return 88;
        case 1025: return 89;
        case 1031: return 90;
        case 1032: return 91;
        case 1034: return 92;
        case 1028: return 93;
        case 1029: return 94;
        case 1030: return 95;
        case 1038: return 96;
        case 1027: return 97;
        default: return 100;
        }
    };
    int bad = 0;
    int32_t firstBad = 0;
    for (int32_t key = -5; key <= 1100; ++key) {
        int32_t want = model(key);
        int32_t o = f.rsKey[0](key);
        int32_t r = f.rsKey[1](key);
        if (o != want || r != want) {
            if (!bad) firstBad = key;
            ++bad;
        }
    }
    c.check(bad == 0,
            (std::string("w47 RsKeyToOSWKey exhaustif bad=") +
             num(bad) + " first=" + num(firstBad))
                .c_str());
}

// Diag batch37 (0 klaim): app_tick launch per sisi +
// rs_key sampel, checkpoint sebelum/sesudah. Cap
// IsRunning batch36 (>16 -> true+log CAP) + cap
// DoGameState batch37 (>64 -> quit+log CAP) membuat
// macet berubah fail berlog, bukan hang tanpa record.
DT_TEST(wave47, w47_diag_tick_orig) {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    g_side = 0;
    resetRun();
    s.seed.seedBase(0);
    g_threadRunningQueue = {0, 1};
    c.check(true, "w47 diag checkpoint sebelum tick orig");
    bool ret = f.appTick[0](0.0f);
    c.check(true, "w47 diag checkpoint sesudah tick orig");
    c.check(ret, "w47 diag tick orig ret=1");
    for (const std::string& line : g_out)
        c.check(true, line.c_str());
}
DT_TEST(wave47, w47_diag_tick_rev) {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    g_side = 1;
    resetRun();
    s.seed.seedBase(1);
    g_threadRunningQueue = {0, 1};
    c.check(true, "w47 diag checkpoint sebelum tick rev");
    bool ret = f.appTick[1](0.0f);
    c.check(true, "w47 diag checkpoint sesudah tick rev");
    c.check(ret, "w47 diag tick rev ret=1");
    for (const std::string& line : g_out)
        c.check(true, line.c_str());
}
DT_TEST(wave47, w47_diag_rs_key) {
    using namespace wave47;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;
    c.check(true, "w47 diag checkpoint sebelum rs_key");
    for (int32_t key : {-5, 0, 48, 81, 96, 1000, 1023, 1100}) {
        int32_t o = f.rsKey[0](key);
        int32_t r = f.rsKey[1](key);
        c.check(o == r,
                (std::string("w47 diag rs_key ") + num(key) +
                 " orig=" + num(o) + " rev=" + num(r))
                    .c_str());
    }
    c.check(true, "w47 diag checkpoint sesudah rs_key");
}
