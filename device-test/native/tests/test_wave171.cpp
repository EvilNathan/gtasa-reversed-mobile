// Differential A/B wave 171: audit ulang sisa
// sesudah wave170 menilai ulang kantong
// blanket-label (preseden wave140-170) dan
// jujur -- emu_BindShadowRenderTarget() (184, TU
// asal RWMBR/SDK/gl2toes2/EmuRenderTarget.cpp,
// rev source/game/Renderer/EmuRenderTarget.cpp)
// + emu_glViewport(int,int,int,int) (220, TU asal
// sama, rev sama) = 2 simbol, 404 byte, 2 badan,
// 2 case. HEAD a3bb357 (wave170), verified
// 12.636/18.265 (69,18%), cases 15.375, ADB
// offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.289 baris / 1.265 nama
// unik / 884.812 byte, semuanya `reversed`;
// sesudah file ini 1.287 / 1.263 / 884.408,
// cases 15.375 -> 15.377. Rekonsiliasi: klaim
// DT_TEST menutup 16.976 baris (12.636 verified
// + 4.340 reversed menunggu lulus perangkat);
// sesudah file ini 16.978 (12.636 + 4.342).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan kedua simbol
// di bawah tidak ada di case tak-terlihat mana
// pun. Masing-masing tepat 1 baris ledger.
//
// Penilaian ulang (alasan baru terhadap label
// blanket EmuRenderTarget di daftar hindari
// wave39-170; keduanya kandidat wave170, tidak
// pernah ditolak per simbol direct-bl/gate):
// kedua badan adalah daun render-target satu TU
// yang sama, berbagi global NoRenderTarget/
// backTarget/renderWidth/renderHeight dan sink
// RQRenderTarget yang sama, bukan orkestrasi
// keluarga itu -- satu setup menutup keduanya,
// lebih murah daripada RQ_Command_rqTextureWrap
// 236 lintas-TU (tetap kandidat, bukan ditolak).
// emu_BindShadowRenderTarget: NoRenderTarget
// (ldrb) bukan-nol + shadowTarget null ->
// shadowTarget = Create(16,16,0,0) overload
// depth-type; shadowTarget masih null (termasuk
// dummy mengembalikan null, quirk jatuh) ->
// shadowTarget = Create(renderWidth,
// renderHeight,0,backTarget) overload
// shared-depth, ketiganya dibaca sesudah sink
// dummy; selalu Select(shadowTarget,0) dengan
// nilai hasil Create/shadow awal (mutasi
// shadowTarget di Create ditimpa simpanan hasil)
// lalu Clear(1,{1,1,1,1} di stack,0.0f,0).
// Target tidak dideref badan ini.
// emu_glViewport: NoRenderTarget bukan-nol atau
// backTarget null -> Viewport(x,y,w,h)
// passthrough; selain itu flushedSinceSwap
// bukan-nol -> kembali tanpa sink; selain itu
// x=(uint32)renderWidth*x/OS_ScreenGetWidth(),
// y=(uint32)renderHeight*y/OS_ScreenGetHeight(),
// w=(uint32)renderWidth*w/OS_ScreenGetWidth(),
// h=(uint32)renderHeight*h/OS_ScreenGetHeight()
// (mul/udiv 32-bit wrapping, udiv nol = 0,
// renderWidth/Height dimuat ulang sebelum mul
// w/h sesudah sink OS sebelumnya), lalu tail
// Viewport(x,y,w,h). Seluruh kedua badan
// teramati persis di perekam GOT kedua DSO +
// global NoRenderTarget/backTarget/shadowTarget/
// renderWidth/renderHeight/flushedSinceSwap
// di-seed in-place per sisi + fabrikasi target
// per sisi (4 target per sisi untuk hasil
// Create/mutasi tukar/reentransi). Isi seberang
// sink (Create/Select/Clear/Viewport/OS sungguhan)
// tidak diklaim.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix source gelombang ini (TERAMATI disasm/
// dynsym/relokasi libGTASA.so ab39a4ce di
// samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian
// slot ini + kompilasi NDK clang -O2 -fPIC TU
// rev EmuRenderTarget.cpp, badan rev BindShadow
// 188 / glViewport 224 byte urutan sink/global
// sama; beda jadwal tak teramati pada domain
// fabrikasi: rev membaca backTarget sebelum
// cabang NoRenderTarget glViewport dan memakai
// ccmp di kedua badan, orig membaca backTarget
// hanya sesudah NoRenderTarget nol -- tidak ada
// sink di antaranya, storage global selalu
// valid): orig emu_BindShadowRenderTarget
// 0x24FD78: x8=[GOT 0x84D038 -> NoRenderTarget
// 0x891010], ldrb; x19=[GOT 0x850D38 ->
// shadowTarget 0x891028], x0=[x19]; NoRT nol
// atau shadow bukan-null lewati; w0=w1=16,w2=w3=0
// bl PLT Create depth-type (JUMP_SLOT 0x8474D0
// -> 0x265D88 _ZN14RQRenderTarget6CreateEjj17
// RQTargetColorType17RQTargetDepthType), str
// x0,[x19]; x0 bukan-null lewati; w0=[renderWidth
// GOT 0x84F0C0 -> 0x891048], w1=[renderHeight GOT
// 0x84E488 -> 0x89104C], w2=0, x3=[backTarget GOT
// 0x84D998 -> 0x891018], bl PLT Create shared
// (JUMP_SLOT 0x83F408 -> 0x265ED4 ...PS_), str
// x0,[x19]; w1=0 bl PLT Select (JUMP_SLOT
// 0x843868 -> 0x266024); warna stack dari
// konstanta 0x70C1A4 {1,1,1,1}, w0=1,x1=sp,
// s0=0,w2=0 bl PLT Clear (JUMP_SLOT 0x845178 ->
// 0x269840). Orig emu_glViewport 0x24E9B4:
// ldrb NoRenderTarget (GOT 0x84D038) bukan-nol
// -> tail; [backTarget GOT 0x84D998] null ->
// tail; ldrb flushedSinceSwap (GOT 0x84EEB8 ->
// 0x891050) bukan-nol -> ret; x23=&renderWidth
// (GOT 0x84F0C0), w8=[x23], mul x, bl PLT
// OS_ScreenGetWidth (JUMP_SLOT 0x8489F8 ->
// 0x31E0B8), x24=&renderHeight (GOT 0x84E488),
// udiv x; mul y dari [x24], bl PLT
// OS_ScreenGetHeight (JUMP_SLOT 0x8470A0 ->
// 0x31E0C8), reload [x23] mul w sebelum udiv y,
// bl OS_ScreenGetWidth, reload [x24] mul h
// sebelum udiv w, bl OS_ScreenGetHeight, udiv h;
// tail PLT Viewport (JUMP_SLOT 0x83F420 ->
// 0x269728 _ZN14RQRenderTarget8ViewportEiijj).
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case; kode lain
// pemakai slot tidak jalan selama case kecuali
// kode test sendiri yang berbagi slot rev --
// perekam bukan-klaim di luar klaim; setup gagal
// eksplisit bila slot/global rev hilang, slot
// GOT data/fungsi orig tidak menunjuk target
// ledger, slot polos keenam global di DSO rev
// menunjuk storage selain rev, rentang storage
// global tumpang-tindih, atau fn orig bukan
// base+alamat ledger persis). Global orig
// di-seed in-place base+alamat di atas, bukan
// slotnya yang dipatch; rev via revNamedFn
// rev_NoRenderTarget/rev_backTarget/
// rev_shadowTarget/rev_renderWidth/
// rev_renderHeight/rev_flushedSinceSwap; nilai
// keenam global kedua sisi disimpan dan
// dipulihkan utuh sesudah case. Flag reentransi
// perekam disimpan/dipulihkan di invokeClaim
// agar sink luar sesudah reentransi tetap
// terekam (pelajaran wave167-170). Asimetri
// dinyatakan: alamat storage global/fabrikasi
// dan warna stack berbeda antar sisi secara
// inheren, perekam hanya mencatat tag fabrikasi
// + bit/hash ternormalisasi persis. Oracle
// log+state persis + model-check hadir/absen per
// skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode pada hitungan pertama kecuali mode 39/40
// di hitungan kedua, pada fabrikasi/global klaim
// yang sedang jalan; panggilan kedua memakai
// fabrikasi yang sama tanpa seed ulang; hasil
// Create/OS ditangkap sebelum mutasi):
// BindShadow -- 11 shadowTarget ditukar di
// Create shared (simpanan hasil menimpa), 12
// backTarget + renderWidth/Height ditukar di
// Create depth hasil null (Create shared membaca
// nilai baru), 13 NoRenderTarget + shadowTarget
// ditukar di Select (tidak dibaca ulang), 14
// shadowTarget dinullkan di Clear (panggilan
// kedua Create lagi), 15 warna stack ditukar di
// Clear, 16 reentransi BindShadow di Create
// shared (dalam membuat target lain, simpanan
// luar menimpa), 17 reentransi di Select, 18
// reentransi di Clear, 19 backTarget ditukar di
// Create shared (argumen depth lama), 20
// renderWidth/Height ditukar di Create shared
// (argumen lama). glViewport -- 31 renderWidth
// ditukar di OSWidth pertama (x lama, w baru),
// 32 renderHeight di OSHeight pertama (y lama,
// h baru), 33 preset Width ditukar di OSWidth
// pertama (kembali pertama tetap, kedua baru),
// 34 preset Height sama, 35 NoRenderTarget/
// backTarget/flushedSinceSwap ditukar di OSWidth
// pertama (skala lanjut), 36 renderWidth/Height
// + NoRenderTarget ditukar di Viewport, 37
// reentransi glViewport argumen sama di OSWidth
// pertama, 38 reentransi di Viewport, 39
// renderWidth ditukar di OSWidth kedua (w ini
// lama, panggilan kedua baru), 40 renderHeight
// ditukar di OSHeight kedua. Jadwal/reload lain
// tidak diskrip.
// Yang ditolak gelombang ini:
// CStreaming::MakeSpaceFor 108 +
// CPlantMgr::_ColEntityCache_Add 112 (direct-bl,
// ditolak per simbol wave166, tetap tanpa
// alasan baru), OALSource::SetZero 108 +
// SetVolume 108 (direct-bl, ditolak per simbol
// wave165, tetap tanpa alasan baru),
// TextureDatabaseRuntime::FullyLoad 164 +
// CAEAudioHardware::Service 172 (direct-bl,
// ditolak wave161), CWorld::SetWorldOnFire 140
// (wave159), CGlass::WindowRespondsToExplosion
// 144 (tail direct, wave157), RenderQueue::
// Initialize 144 (wave156), Pump_SwapBuffers 88
// + SetupRoadsignAtomic 84 (wave154),
// CdStreamOpen 148 (mahal loop/OOB) /
// CdStreamRemoveImages 172 / CdStreamShutdown
// 172 / CdStreamRead 200, CPlayerInfo Clear 260
// / StreamParachuteWeapon 296 / Save 332 /
// EvaluateCarPosition 296, CPlayerSkin::
// Shutdown 16 + HDSkipInputData 16 (forwarding
// gate), CSkidmarks::Shutdown 40, CGlass::
// Update 64, CWaterLevel::HandleBeachToysStuff
// 72 / ChangeWaterConfiguration 32 / Shutdown
// 96, emu_DropAltRenderTarget 76, RQ_Command_
// rqCleanup 108, OALSource::Pause 36,
// RasterCreatePostEffects 40, CCollision::
// SortOutCollisionAfterLoad 48, CPlantMgr::
// _ColEntityCache_Remove 48, CShopping::
// FindSectionInSection 68, CStreaming::
// LoadZoneVehicle 60 / LoadSceneCollision 64 /
// GetDiscInDrive 148, jpeg controller
// finish_input_pass 20 s.d. read_restart_marker
// 188, CRenderer::RenderFadingInUnderwater
// Entities 24 / RenderFadingInEntities 60,
// Java_..._NativeNotifyNetworkChange 56,
// CEntity::UpdateRpHAnim 80 /
// PreRenderForGlassWindow 84, SetIfInteriorIpl
// IsRequired 108, CProjectileInfo::RemoveNotAdd
// 112, JPegCompressScreenToFile 120 / ToBuffer
// 128 / DecompressToVramFromBuffer 164 /
// CompressScreen 292, PluginAttach 184 (rantai
// orkestrasi 16 sink), DoGameRestart 240 /
// DoGameState 800, load_file 320, CEntity::Add
// 76, C3dMarkers::PlaceMarkerSet 72, Interior_c::
// Furnish 64 / Exit 84 / Bedroom 148 / Lounge
// 156+168 / Shop 172, TheGame 48 /
// Render2dStuffAfterFade 52 / RenderMenus 68 /
// InitialiseGame 68 / DoRWStuffEndOfFrame 72,
// CWeapon::InitialiseWeapons 60 /
// ShutdownWeapons 44 / UpdateWeapons 28,
// CEntity::SetModelIndex 52, RxRenderState
// VectorGetDefaultRenderStateVector 104,
// _rwGLHandleBlend 248, ClumpCollisionStreamRead
// 272, android_sigaction 124, ES2RQShaderBinding::
// Setup 44, VerifyContext 164 / ReleaseContext
// 292, CShadows::SetRenderModeForShadowType 148
// / SetTargetCoords 156 / ClumpAtomicGtaStream
// Read 268 (wave145), CDecisionMakerTypes::
// LoadEventIndices 288 / WorldSectorRender 304
// (wave144), HeapFreeBlocksNewEntry 220,
// MOB_ConfigValueStr_KeyStr 200,
// CreateCarColourTexture 248, saudara
// SetCustomCarPlateCB 56 + AfterUpgradeCB 52
// (wave127), CObject::CObject C1/C2 64, CHud::
// Initialise 244 / RenderEffects 236 /
// Render2dStuff 296 / FrontendIdle 304,
// CPedStats::Initialise 144, FurnitureManager_c::
// Init 184, _CalcDistanceSqrToEntity 184,
// GetNearestDistanceOfPedSphere 204,
// openglDefaultAtomicReinstanceCB 64 / pipeline
// init 80/88 / DrawStored 116,
// InitializeShaderCloset 64, RemoveRefsForAtomic
// 16 / GetGTA3ImgSize 12, CStreaming::
// RequestSpecialChar 8, CAEAudioHardware::
// LoadSoundBank 20 / LoadSound 20 / PlayTrack 24
// / StartTrackPlayback 32, CCustomBuilding
// Renderer::Shutdown 20 / Initialise 36,
// GetModelFromName 20, CFileMgr::CloseFile 28,
// CFileLoader::AddTexDictionaries 28,
// CPostEffects::NightVisionSetLights 40 /
// InfraredVision*Lights 40, textureCompare 40,
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 / NvCreateTextureFromHHDDSImage 432 (mahal
// case tak-terlihat), Models tersisa 20 baris
// jangan paksa, kantong kecil sisa (gate/
// skeleton/dtor D0 4-112 byte, CCheat 8-byte,
// Rs* stub, CFileLoader/Interior SetupPeds-
// UpdatePeds 132 direct-bl), dan sisa daftar
// hindari wave39-170 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL selain OALSource::Update wave163,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers/Initialize selain
// badan daun rqShutdown wave151 + Kill wave155,
// CdStream selain Sync wave156/CStreaming
// sebagai klaim -- MakeSpaceFor tetap ditolak
// per simbol direct-bl di atas,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader selain badan daun emu_ClearAltRender
// Target wave167 + Bind/Shutdown wave168 +
// BindShadow/glViewport ini,
// Interior Shop/BreakObject selain
// BreakablePluginAttach wave158 + Destructor
// wave160/clouds/fluff selain badan daun
// Shutdown wave152, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader selain badan
// daun rqTargetDelete wave167 + Select/Scissor
// wave169 + MipMode/Aniso wave170, CGlass/C3dMarkers/
// CMirrors selain badan daun wave152/161/164/
// 165, im3dpipe, callback traversal Clump/Ped/
// Models, CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151 --
// _ColEntityCache_Add tetap ditolak per simbol
// direct-bl di atas, WaterLevel selain badan
// daun wave160-162, CFileLoader, CAEAudio
// Hardware selain PauseAllSounds wave154, p2core
// selain _rxPipelineClose wave163, MP3Bank,
// AEStream selain Pause wave159, ColStore/
// IplStore selain AddCollisionNeededAtPosn
// wave150 + badan daun wave166, Shopping, D0
// deleting-dtor, CRope/CRopes selain Remove
// wave157, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo selain badan
// daun wave150-153/156, Fire selain
// CreateFxSysForStrength wave159/Projectile/
// Coronas selain badan daun wave165/
// InteriorOffice, Main/Entity selain
// RenderEffects wave157 + utilitas bebas +
// ProcessPedsAfterPreRender wave154/Renderer/
// World, Roadsign selain Initialise wave155/
// MobileMenu, nested Init/FxInit, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon
// selain ProcessLineOfSight wave162/CShadows/
// CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update,
// TexelToColor8888, SecuromStateDisplay,
// DoGameState, AND_SystemInitialize,
// CAEStreamingChannel selain Pause wave159,
// CAESoundManager::Service, nvGetSystem
// Capabilities, MenuScreen, CPlayerSkin,
// CAEStreamThread, TextureDatabaseEntry,
// CPlantColEntEntry, C3dMarker selain
// DeleteMarkerObject wave141, DrawBorderAround
// Texture/GetShadowRwTexture, StalacAlloc/
// textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections selain badan
// daun wave165, CUserDisplay::Process,
// CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/Invalidate
// RState, PerformanceWarning, Breakable* selain
// PluginAttach wave158 + Destructor wave160,
// HasLoadTask/AddLoaderTask, RenderStuffInBuffer/
// CPlaneTrails::Render, CSkidmarks::Shutdown,
// SurfaceInfos_c::Init, Fx_c::Init,
// GetModelFromName, CCollisionPlugin::
// SetModelInfo, CCustomBuildingRenderer gate,
// emu_Shutdown, RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-170 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.287
// ala wave92/111/114/117-171; CStreaming::
// MakeSpaceFor 108 + CPlantMgr::
// _ColEntityCache_Add 112 tetap ditolak
// direct-bl per simbol wave166 tanpa alasan
// baru, OALSource::SetZero 108 + SetVolume 108
// tetap ditolak direct-bl per simbol wave165
// tanpa alasan baru, TextureDatabaseRuntime::
// FullyLoad 164 + CAEAudioHardware::Service 172
// tetap ditolak direct-bl per simbol wave161
// tanpa alasan baru, SetWorldOnFire 140 +
// WindowRespondsToExplosion 144 + RenderQueue::
// Initialize 144 + Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 tetap ditolak
// direct-bl/tail tanpa alasan baru, CdStreamOpen
// 148 tetap mahal loop/OOB, HDSkipInputData 16
// tetap gate forwarding, SetRenderModeFor
// ShadowType 148 / SetTargetCoords 156 /
// ClumpAtomicGtaStreamRead 268 / LoadEvent
// Indices 288 / WorldSectorRender 304 tetap
// ditolak tanpa alasan baru, jpeg_fdct_float 444
// + jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Kantong blanket
// berikut belum ditolak per simbol (alasan baru
// sah bila badan daun terbukti disasm, belum
// dinilai gelombang ini): RQ_Command_rqTexture
// Wrap 236. Simbol besar berikut tetap keluarga
// hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: isi seberang sink tidak diklaim
// (perekam menggantikannya), sink memutasi slot
// GOT itu sendiri, global/fabrikasi yang beralias
// satu sama lain (fabrikasi terpisah), reentransi
// lintas klaim (BindShadow di sink glViewport
// atau sebaliknya tidak diskrip), slot GOT/
// global rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w171_emu_bind_shadow_render_target
//     _Z26emu_BindShadowRenderTargetv 0x24FD78
//   w171_emu_gl_viewport
//     _Z14emu_glViewportiiii 0x24E9B4
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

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

namespace wave171 {

constexpr size_t kTgtSize = 0x40;
enum Claim { kBindShadow = 0, kViewport = 1 };
enum Global {
    kNoRT = 0,
    kBack = 1,
    kShadow = 2,
    kRenderW = 3,
    kRenderH = 4,
    kFlushed = 5,
    kNumGlobals = 6
};

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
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
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}

alignas(8) static unsigned char g_tgt[2][4][kTgtSize];
void* g_global[2][kNumGlobals] = {};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kBindShadow;
int32_t g_args[4] = {0, 0, 0, 0};

unsigned char& byteRef(int side, int i) {
    return *reinterpret_cast<unsigned char*>(g_global[side][i]);
}
void*& ptrRef(int side, int i) {
    return *reinterpret_cast<void**>(g_global[side][i]);
}
int32_t& intRef(int side, int i) {
    return *reinterpret_cast<int32_t*>(g_global[side][i]);
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    // Indeks fabrikasi target hasil Create per
    // panggilan Create (kedua overload berbagi
    // urutan); -1 = NULL. Nilai ditangkap sebelum
    // mutasi perekam.
    int createRet[4] = {2, 2, 2, 2};
    // Nilai kembali OS_ScreenGet* per panggilan
    // sink itu; ditangkap sebelum mutasi.
    uint32_t widthRet[4] = {1024, 1024, 1024, 1024};
    uint32_t heightRet[4] = {768, 768, 768, 768};
};
Preset g_pre;
int g_createDepthCount = 0, g_createSharedCount = 0,
    g_selectCount = 0, g_clearCount = 0,
    g_viewportCount = 0, g_osWCount = 0, g_osHCount = 0;

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    for (int i = 0; i < 4; ++i)
        fillPattern(g_tgt[side][i], kTgtSize, 71 + i);
    byteRef(side, kNoRT) = 0;
    ptrRef(side, kBack) = g_tgt[side][0];
    ptrRef(side, kShadow) = nullptr;
    intRef(side, kRenderW) = 800;
    intRef(side, kRenderH) = 600;
    byteRef(side, kFlushed) = 0;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < 4; ++i)
        if (q == g_tgt[g_side][i]) return "TGT" + num(i);
    return "asing";
}
std::string snap() {
    std::string s =
        "noRT=" + num(byteRef(g_side, kNoRT)) +
        ",flushed=" + num(byteRef(g_side, kFlushed)) +
        ",renderW=" + num(intRef(g_side, kRenderW)) +
        ",renderH=" + num(intRef(g_side, kRenderH)) +
        ",back=" + ptrTag(ptrRef(g_side, kBack)) +
        ",shadow=" + ptrTag(ptrRef(g_side, kShadow));
    for (int i = 0; i < 4; ++i)
        s += ",tgtHash" + num(i) + "=" +
             hashBytes(g_tgt[g_side][i], kTgtSize);
    return s;
}
void dumpState() {
    out("state createDepth=" + num(g_createDepthCount) +
        " createShared=" + num(g_createSharedCount) +
        " select=" + num(g_selectCount) +
        " clear=" + num(g_clearCount) +
        " viewport=" + num(g_viewportCount) +
        " osW=" + num(g_osWCount) +
        " osH=" + num(g_osHCount) + " " + snap());
}
void invokeClaim() {
    // Flag disimpan/dipulihkan: sink luar sesudah
    // reentransi tetap terekam.
    bool saved = g_inClaim;
    g_inClaim = true;
    if (g_curClaim == kBindShadow) {
        using Fn = void (*)();
        reinterpret_cast<Fn>(
            g_claimFn[g_curClaim][g_side])();
    } else {
        using Fn = void (*)(int32_t, int32_t, int32_t,
                            int32_t);
        reinterpret_cast<Fn>(g_claimFn[g_curClaim]
                                      [g_side])(
            g_args[0], g_args[1], g_args[2], g_args[3]);
    }
    g_inClaim = saved;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-20 + 31-40. Mode hanya
// dikonsumsi sink pemiliknya, pada hitungan sink
// yang dinyatakan, dan selalu pada fabrikasi/
// global klaim yang sedang jalan.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11:
    case 13:
        ptrRef(g_side, kShadow) = g_tgt[g_side][3];
        if (mode == 13) byteRef(g_side, kNoRT) = 1;
        break;
    case 12:
        ptrRef(g_side, kBack) = g_tgt[g_side][3];
        intRef(g_side, kRenderW) = 320;
        intRef(g_side, kRenderH) = 240;
        break;
    case 14:
        ptrRef(g_side, kShadow) = nullptr;
        break;
    case 19:
        ptrRef(g_side, kBack) = g_tgt[g_side][3];
        break;
    case 20:
    case 36:
        intRef(g_side, kRenderW) = 111;
        intRef(g_side, kRenderH) = 222;
        if (mode == 36) byteRef(g_side, kNoRT) = 1;
        break;
    case 31:
    case 39:
        intRef(g_side, kRenderW) = 400;
        break;
    case 32:
    case 40:
        intRef(g_side, kRenderH) = 300;
        break;
    case 33:
        g_pre.widthRet[1] = 512;
        break;
    case 34:
        g_pre.heightRet[1] = 384;
        break;
    case 35:
        byteRef(g_side, kNoRT) = 1;
        ptrRef(g_side, kBack) = nullptr;
        byteRef(g_side, kFlushed) = 1;
        break;
    case 16:
    case 17:
    case 18:
    case 37:
    case 38:
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    default:
        break;
    }
}
void tryMutate(std::initializer_list<int> modes) {
    if (g_pre.mutated) return;
    for (int m : modes)
        if (g_pre.mutateMode == m) doMutate(m);
}
bool recActive() { return g_inClaim && !g_inRecorder; }

void* createReturn() {
    int idx = g_createDepthCount + g_createSharedCount;
    if (idx > 3) idx = 3;
    int tag = g_pre.createRet[idx];
    return tag < 0 ? nullptr : g_tgt[g_side][tag];
}
void* rec_CreateDepth(uint32_t w, uint32_t h, int color,
                      int depthType) {
    if (!recActive()) return nullptr;
    void* ret = createReturn();
    ++g_createDepthCount;
    g_inRecorder = true;
    out("CreateDepth[sink](w=" + hex32(w) +
        ",h=" + hex32(h) + ",color=" + num(color) +
        ",depthType=" + num(depthType) +
        ",ret=" + ptrTag(ret) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_createDepthCount == 1) tryMutate({12});
    return ret;
}
void* rec_CreateShared(uint32_t w, uint32_t h, int color,
                       void* depth) {
    if (!recActive()) return nullptr;
    void* ret = createReturn();
    ++g_createSharedCount;
    g_inRecorder = true;
    out("CreateShared[sink](w=" + hex32(w) +
        ",h=" + hex32(h) + ",color=" + num(color) +
        ",depth=" + ptrTag(depth) +
        ",ret=" + ptrTag(ret) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_createSharedCount == 1)
        tryMutate({11, 16, 19, 20});
    return ret;
}
void rec_Select(void* target, int force) {
    if (!recActive()) return;
    ++g_selectCount;
    g_inRecorder = true;
    out("Select[sink](target=" + ptrTag(target) +
        ",force=" + num(force) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_selectCount == 1) tryMutate({13, 17});
}
void rec_Clear(uint32_t flags, float* color, float depth,
               int stencil) {
    if (!recActive()) return;
    ++g_clearCount;
    uint32_t bits[5] = {0, 0, 0, 0, 0};
    if (color) std::memcpy(bits, color, 16);
    std::memcpy(&bits[4], &depth, 4);
    g_inRecorder = true;
    out("Clear[sink](flags=" + num(flags) + ",color=" +
        (color ? hex32(bits[0]) + "/" + hex32(bits[1]) +
                     "/" + hex32(bits[2]) + "/" +
                     hex32(bits[3])
               : std::string("NULL")) +
        ",depth=" + hex32(bits[4]) +
        ",stencil=" + num(stencil) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_clearCount == 1 && g_pre.mutateMode == 15 &&
        !g_pre.mutated && color) {
        // Warna stack ditukar di sink: badan tidak
        // membacanya sesudah Clear kembali.
        g_pre.mutated = true;
        g_inRecorder = true;
        out("mutasi(mode=15)");
        g_inRecorder = false;
        uint32_t swapped[4] = {0xDEADBEEFu, 0x01020304u,
                               0x7FC00001u, 0x00000000u};
        std::memcpy(color, swapped, sizeof swapped);
        return;
    }
    if (g_clearCount == 1) tryMutate({14, 18});
}
uint32_t rec_OSWidth() {
    if (!recActive()) return 0;
    int idx = g_osWCount > 3 ? 3 : g_osWCount;
    uint32_t ret = g_pre.widthRet[idx];
    ++g_osWCount;
    g_inRecorder = true;
    out("OSWidth[sink](ret=" + hex32(ret) + "," + snap() +
        ")");
    g_inRecorder = false;
    if (g_osWCount == 1) tryMutate({31, 33, 35, 37});
    if (g_osWCount == 2) tryMutate({39});
    return ret;
}
uint32_t rec_OSHeight() {
    if (!recActive()) return 0;
    int idx = g_osHCount > 3 ? 3 : g_osHCount;
    uint32_t ret = g_pre.heightRet[idx];
    ++g_osHCount;
    g_inRecorder = true;
    out("OSHeight[sink](ret=" + hex32(ret) + "," + snap() +
        ")");
    g_inRecorder = false;
    if (g_osHCount == 1) tryMutate({32, 34});
    if (g_osHCount == 2) tryMutate({40});
    return ret;
}
void rec_Viewport(int32_t x, int32_t y, uint32_t w,
                  uint32_t h) {
    if (!recActive()) return;
    ++g_viewportCount;
    g_inRecorder = true;
    out("Viewport[sink](x=" +
        hex32(static_cast<uint32_t>(x)) +
        ",y=" + hex32(static_cast<uint32_t>(y)) +
        ",w=" + hex32(w) + ",h=" + hex32(h) + "," +
        snap() + ")");
    g_inRecorder = false;
    if (g_viewportCount == 1) tryMutate({36, 38});
}

// ------------------------------------------------------------ GOT patch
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
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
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
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[2] = {
        "_Z26emu_BindShadowRenderTargetv",
        "_Z14emu_glViewportiiii"};
    const uintptr_t addr[2] = {0x24FD78u, 0x24E9B4u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w171 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w171 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat ledger/
    // symtab, rev rev_<nama>; slot GOT data orig
    // harus menunjuk storage itu sebelum di-seed.
    const uintptr_t globalAddr[kNumGlobals] = {
        0x891010u, 0x891018u, 0x891028u,
        0x891048u, 0x89104Cu, 0x891050u};
    const char* revGlobalName[kNumGlobals] = {
        "rev_NoRenderTarget", "rev_backTarget",
        "rev_shadowTarget", "rev_renderWidth",
        "rev_renderHeight", "rev_flushedSinceSwap"};
    const size_t globalSize[kNumGlobals] = {1, 8, 8, 4, 4, 1};
    for (int i = 0; i < kNumGlobals; ++i) {
        g_global[0][i] =
            reinterpret_cast<void*>(base + globalAddr[i]);
        g_global[1][i] = c.revNamedFn(revGlobalName[i]);
        if (!g_global[1][i]) ok = false;
    }
    // Rentang storage keenam global tidak tumpang-
    // tindih per sisi (seed satu tidak menimpa
    // lain; renderWidth/Height/flushed berdekatan).
    for (int side = 0; side < 2 && ok; ++side) {
        for (int i = 0; i < kNumGlobals; ++i) {
            uintptr_t a = reinterpret_cast<uintptr_t>(
                g_global[side][i]);
            for (int j = i + 1; j < kNumGlobals; ++j) {
                uintptr_t b = reinterpret_cast<uintptr_t>(
                    g_global[side][j]);
                if (a < b + globalSize[j] &&
                    b < a + globalSize[i])
                    ok = false;
            }
        }
    }
    const uintptr_t dataSlot[kNumGlobals] = {
        0x84D038u, 0x84D998u, 0x850D38u,
        0x84F0C0u, 0x84E488u, 0x84EEB8u};
    for (int i = 0; i < kNumGlobals; ++i)
        ok = ok &&
             *reinterpret_cast<void**>(base + dataSlot[i]) ==
                 g_global[0][i];
    c.check(ok, "w171 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    // Slot GOT fungsi orig menunjuk target ledger
    // persis sebelum dipatch perekam.
    ok = *reinterpret_cast<void**>(base + 0x8474D0u) ==
             reinterpret_cast<void*>(base + 0x265D88u) &&
         *reinterpret_cast<void**>(base + 0x83F408u) ==
             reinterpret_cast<void*>(base + 0x265ED4u) &&
         *reinterpret_cast<void**>(base + 0x843868u) ==
             reinterpret_cast<void*>(base + 0x266024u) &&
         *reinterpret_cast<void**>(base + 0x845178u) ==
             reinterpret_cast<void*>(base + 0x269840u) &&
         *reinterpret_cast<void**>(base + 0x83F420u) ==
             reinterpret_cast<void*>(base + 0x269728u) &&
         *reinterpret_cast<void**>(base + 0x8489F8u) ==
             reinterpret_cast<void*>(base + 0x31E0B8u) &&
         *reinterpret_cast<void**>(base + 0x8470A0u) ==
             reinterpret_cast<void*>(base + 0x31E0C8u);
    c.check(ok, "w171 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    // Slot GOT data keenam global: orig nama polos
    // semua menunjuk storage orig; rev nama rev_
    // ada dan semua menunjuk storage rev, nama
    // polos di DSO rev (bila ada) wajib menunjuk
    // storage rev juga -- selain itu badan rev
    // bisa membaca global orig, setup gagal
    // eksplisit.
    {
        const char* dataName[kNumGlobals] = {
            "NoRenderTarget", "backTarget",
            "shadowTarget", "renderWidth",
            "renderHeight", "flushedSinceSwap"};
        for (int i = 0; i < kNumGlobals; ++i) {
            int foundOrig = 0, foundRev = 0;
            for (void** slot :
                 findGotSlots(g_claimFn[0][0], dataName[i])) {
                ++foundOrig;
                if (*slot != g_global[0][i]) ok = false;
            }
            const std::string revName =
                std::string("rev_") + dataName[i];
            for (void** slot : findGotSlots(g_claimFn[0][1],
                                            revName.c_str())) {
                ++foundRev;
                if (*slot != g_global[1][i]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[0][1], dataName[i])) {
                if (*slot != g_global[1][i]) ok = false;
            }
            if (foundOrig < 1 || foundRev < 1) ok = false;
        }
    }
    c.check(ok, "w171 slot GOT data global kedua DSO");
    if (!ok) return false;
    auto patchSink = [&](std::initializer_list<const char*> aliases,
                         void* value, int found[2]) {
        for (const char* name : aliases) {
            for (int side = 0; side < 2; ++side) {
                const std::string names[2] = {
                    name, std::string("rev_") + name};
                for (const std::string& n : names) {
                    for (void** slot : findGotSlots(
                             g_claimFn[0][side], n.c_str())) {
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
    requireSink(
        {"_ZN14RQRenderTarget6CreateEjj17RQTargetColorType"
         "17RQTargetDepthType"},
        reinterpret_cast<void*>(&rec_CreateDepth),
        "w171 slot GOT CreateDepth");
    requireSink(
        {"_ZN14RQRenderTarget6CreateEjj17RQTargetColorTypePS_"},
        reinterpret_cast<void*>(&rec_CreateShared),
        "w171 slot GOT CreateShared");
    requireSink({"_ZN14RQRenderTarget6SelectEPS_b"},
                reinterpret_cast<void*>(&rec_Select),
                "w171 slot GOT Select");
    requireSink({"_ZN14RQRenderTarget5ClearEjPffi"},
                reinterpret_cast<void*>(&rec_Clear),
                "w171 slot GOT Clear");
    requireSink({"_ZN14RQRenderTarget8ViewportEiijj"},
                reinterpret_cast<void*>(&rec_Viewport),
                "w171 slot GOT Viewport");
    requireSink({"_Z17OS_ScreenGetWidthv"},
                reinterpret_cast<void*>(&rec_OSWidth),
                "w171 slot GOT OSWidth");
    requireSink({"_Z18OS_ScreenGetHeightv"},
                reinterpret_cast<void*>(&rec_OSHeight),
                "w171 slot GOT OSHeight");
    c.check(ok, "w171 GOT patch wave171");
    return ok;
}

struct SavedGlobals {
    unsigned char noRT[2] = {0, 0};
    unsigned char flushed[2] = {0, 0};
    void* back[2] = {nullptr, nullptr};
    void* shadow[2] = {nullptr, nullptr};
    int32_t renderW[2] = {0, 0};
    int32_t renderH[2] = {0, 0};
    void save() {
        for (int side = 0; side < 2; ++side) {
            noRT[side] = byteRef(side, kNoRT);
            flushed[side] = byteRef(side, kFlushed);
            back[side] = ptrRef(side, kBack);
            shadow[side] = ptrRef(side, kShadow);
            renderW[side] = intRef(side, kRenderW);
            renderH[side] = intRef(side, kRenderH);
        }
    }
    void restore() {
        for (int side = 0; side < 2; ++side) {
            byteRef(side, kNoRT) = noRT[side];
            byteRef(side, kFlushed) = flushed[side];
            ptrRef(side, kBack) = back[side];
            ptrRef(side, kShadow) = shadow[side];
            intRef(side, kRenderW) = renderW[side];
            intRef(side, kRenderH) = renderH[side];
        }
    }
};

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_createDepthCount = g_createSharedCount =
            g_selectCount = g_clearCount =
                g_viewportCount = g_osWCount =
                    g_osHCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        seedAll(side);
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

void runBindShadow(dt::Ctx& c) {
    g_curClaim = kBindShadow;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int depth, int shared, int sel,
                     int clr) {
        return "state createDepth=" + num(depth) +
               " createShared=" + num(shared) +
               " select=" + num(sel) +
               " clear=" + num(clr) +
               " viewport=0 osW=0 osH=0 ";
    };
    const std::string kWhite =
        "Clear[sink](flags=1,color=3f800000/3f800000/"
        "3f800000/3f800000,depth=00000000,stencil=0,";
    // Dasar dua kali NoRT=0 shadow null: Create
    // shared (800,600,0,back) -> TGT2, Select,
    // Clear putih; kedua tanpa Create.
    script(c,
           {"CreateShared[sink](w=00000320,h=00000258,"
            "color=0,depth=TGT0,ret=TGT2,",
            "Select[sink](target=TGT2,force=0,", kWhite,
            counts(0, 1, 2, 2), "shadow=TGT2,",
            "back=TGT0,"},
           {"asing", "CreateDepth[sink]",
            "Viewport[sink]"},
           "w171 bindshadow dasar",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Shadow sudah ada: tanpa Create, NoRT 0 lalu 1.
    script(c,
           {"Select[sink](target=TGT1,force=0,", kWhite,
            counts(0, 0, 2, 2), "noRT=1,",
            "shadow=TGT1,"},
           {"asing", "CreateDepth[sink]",
            "CreateShared[sink]"},
           "w171 bindshadow shadow ada",
           [&](int side) {
               ptrRef(side, kShadow) = g_tgt[side][1];
               invoke(side);
               byteRef(side, kNoRT) = 1;
               invoke(side);
           });
    // NoRT=1 shadow null: Create depth 16x16 saja;
    // kedua tanpa Create.
    script(c,
           {"CreateDepth[sink](w=00000010,h=00000010,"
            "color=0,depthType=0,ret=TGT2,",
            "Select[sink](target=TGT2,force=0,",
            counts(1, 0, 2, 2), "noRT=1,"},
           {"asing", "CreateShared[sink]"},
           "w171 bindshadow nort dummy",
           [&](int side) {
               byteRef(side, kNoRT) = 1;
               invoke(side);
               invoke(side);
           });
    // Byte NoRT bukan-nol lain (2 lalu 0x80),
    // shadow dinullkan antar panggilan: dummy
    // dibuat dua kali (ldrb + cbz).
    script(c,
           {counts(2, 0, 2, 2), "noRT=128,",
            "shadow=TGT3,"},
           {"asing", "CreateShared[sink]"},
           "w171 bindshadow nort bukan-nol",
           [&](int side) {
               byteRef(side, kNoRT) = 2;
               invoke(side);
               ptrRef(side, kShadow) = nullptr;
               byteRef(side, kNoRT) = 0x80;
               g_pre.createRet[1] = 3;
               invoke(side);
           });
    // Quirk: dummy NoRT mengembalikan NULL ->
    // jatuh ke Create shared ukuran render.
    script(c,
           {"CreateDepth[sink](w=00000010,h=00000010,"
            "color=0,depthType=0,ret=NULL,",
            "CreateShared[sink](w=00000320,h=00000258,"
            "color=0,depth=TGT0,ret=TGT2,",
            counts(1, 1, 1, 1), "shadow=TGT2,"},
           {"asing"},
           "w171 bindshadow dummy null jatuh",
           [&](int side) {
               byteRef(side, kNoRT) = 1;
               g_pre.createRet[0] = -1;
               invoke(side);
           });
    // Create shared NULL: Select(NULL) + Clear
    // tetap, panggilan kedua Create lagi.
    script(c,
           {"Select[sink](target=NULL,force=0,", kWhite,
            counts(0, 2, 2, 2), "shadow=NULL,"},
           {"asing", "CreateDepth[sink]"},
           "w171 bindshadow shared null",
           [&](int side) {
               g_pre.createRet[0] = -1;
               g_pre.createRet[1] = -1;
               invoke(side);
               invoke(side);
           });
    // Dummy NULL + shared NULL di bawah NoRT.
    script(c,
           {"Select[sink](target=NULL,force=0,",
            counts(1, 1, 1, 1), "shadow=NULL,"},
           {"asing"},
           "w171 bindshadow dua null",
           [&](int side) {
               byteRef(side, kNoRT) = 1;
               g_pre.createRet[0] = -1;
               g_pre.createRet[1] = -1;
               invoke(side);
           });
    // Ukuran render ekstrem + back null diteruskan
    // apa adanya ke Create shared (uint32).
    script(c,
           {"CreateShared[sink](w=ffffffff,h=00000000,"
            "color=0,depth=NULL,ret=TGT2,",
            counts(0, 1, 1, 1), "renderW=-1,",
            "renderH=0,", "back=NULL,"},
           {"asing", "CreateDepth[sink]"},
           "w171 bindshadow ukuran ekstrem",
           [&](int side) {
               intRef(side, kRenderW) = -1;
               intRef(side, kRenderH) = 0;
               ptrRef(side, kBack) = nullptr;
               invoke(side);
           });
    // Mutasi 11 shadow ditukar di Create shared:
    // simpanan hasil Create menimpanya. Mutasi 19
    // back ditukar di Create shared: argumen depth
    // nilai lama, state nilai baru. Mutasi 20
    // ukuran ditukar di Create shared: argumen
    // lama.
    script(c,
           {"mutasi(mode=11)", counts(0, 1, 1, 1),
            "shadow=TGT2,"},
           {"Select[sink](target=TGT3", "asing"},
           "w171 bindshadow mutasi 11",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=19)",
            "CreateShared[sink](w=00000320,h=00000258,"
            "color=0,depth=TGT0,",
            counts(0, 1, 1, 1), "back=TGT3,"},
           {"asing"},
           "w171 bindshadow mutasi 19",
           [&](int side) {
               g_pre.mutateMode = 19;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=20)",
            "CreateShared[sink](w=00000320,h=00000258,",
            counts(0, 1, 1, 1), "renderW=111,",
            "renderH=222,"},
           {"asing"},
           "w171 bindshadow mutasi 20",
           [&](int side) {
               g_pre.mutateMode = 20;
               invoke(side);
           });
    // Mutasi 12 back/ukuran ditukar di Create
    // depth (hasil NULL): Create shared membaca
    // nilai baru semuanya.
    script(c,
           {"mutasi(mode=12)",
            "CreateShared[sink](w=00000140,h=000000f0,"
            "color=0,depth=TGT3,ret=TGT2,",
            counts(1, 1, 1, 1), "back=TGT3,",
            "renderW=320,"},
           {"asing"},
           "w171 bindshadow mutasi 12",
           [&](int side) {
               byteRef(side, kNoRT) = 1;
               g_pre.createRet[0] = -1;
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13 NoRT/shadow ditukar di Select:
    // tidak dibaca ulang, Clear tetap. Mutasi 15
    // warna stack ditukar di Clear.
    script(c,
           {"mutasi(mode=13)", kWhite,
            counts(0, 1, 1, 1), "noRT=1,",
            "shadow=TGT3,"},
           {"Select[sink](target=TGT3", "asing"},
           "w171 bindshadow mutasi 13",
           [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=15)", counts(0, 1, 1, 1),
            "shadow=TGT2,"},
           {"color=deadbeef", "asing"},
           "w171 bindshadow mutasi 15",
           [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    // Mutasi 14 shadow dinullkan di Clear:
    // panggilan kedua Create shared lagi.
    script(c,
           {"mutasi(mode=14)", counts(0, 2, 2, 2),
            "shadow=TGT2,"},
           {"asing"},
           "w171 bindshadow mutasi 14",
           [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
               invoke(side);
           });
    // Reentransi 16 di Create shared: dalam
    // membuat TGT3 (shadow masih null), luar
    // menyimpan TGT2 menimpanya. Reentransi 17 di
    // Select / 18 di Clear: BindShadow penuh
    // bersarang tanpa Create lagi.
    script(c,
           {"mutasi(mode=16)", "reentransi-selesai",
            "Select[sink](target=TGT3,force=0,",
            "Select[sink](target=TGT2,force=0,",
            counts(0, 2, 2, 2), "shadow=TGT2,"},
           {"asing"},
           "w171 bindshadow reentransi create",
           [&](int side) {
               g_pre.createRet[1] = 3;
               g_pre.mutateMode = 16;
               invoke(side);
           });
    for (int mode : {17, 18}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai",
                counts(0, 1, 2, 2), "shadow=TGT2,"},
               {"asing"},
               mode == 17
                   ? "w171 bindshadow reentransi select"
                   : "w171 bindshadow reentransi clear",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
}

void runViewport(dt::Ctx& c) {
    g_curClaim = kViewport;
    auto invoke = [&](int side, int32_t x, int32_t y,
                      int32_t w, int32_t h) {
        (void)side;
        g_args[0] = x;
        g_args[1] = y;
        g_args[2] = w;
        g_args[3] = h;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int vp, int ow, int oh) {
        return "state createDepth=0 createShared=0 "
               "select=0 clear=0 viewport=" +
               num(vp) + " osW=" + num(ow) +
               " osH=" + num(oh) + " ";
    };
    // Dasar dua kali: skala 800/1024 + 600/768
    // (x=7,y=15,w=78,h=39), OS W/H dua kali per
    // panggilan.
    script(c,
           {"OSWidth[sink](ret=00000400,",
            "OSHeight[sink](ret=00000300,",
            "Viewport[sink](x=00000007,y=0000000f,"
            "w=0000004e,h=00000027,",
            counts(2, 4, 4), "back=TGT0,"},
           {"asing", "CreateShared[sink]",
            "Select[sink]"},
           "w171 viewport dasar",
           [&](int side) {
               invoke(side, 10, 20, 100, 50);
               invoke(side, 10, 20, 100, 50);
           });
    // NoRT=1 (flushed=1 juga): passthrough, OS
    // tidak dipanggil, flushed tidak dibaca.
    script(c,
           {"Viewport[sink](x=0000000a,y=00000014,"
            "w=00000064,h=00000032,",
            counts(1, 0, 0), "noRT=1,", "flushed=1,"},
           {"asing", "OSWidth[sink]"},
           "w171 viewport nort passthrough",
           [&](int side) {
               byteRef(side, kNoRT) = 1;
               byteRef(side, kFlushed) = 1;
               invoke(side, 10, 20, 100, 50);
           });
    // back null: passthrough tanpa OS.
    script(c,
           {"Viewport[sink](x=0000000a,y=00000014,"
            "w=00000064,h=00000032,",
            counts(1, 0, 0), "back=NULL,"},
           {"asing", "OSWidth[sink]"},
           "w171 viewport back null",
           [&](int side) {
               ptrRef(side, kBack) = nullptr;
               invoke(side, 10, 20, 100, 50);
           });
    // flushed=1 di alt target: kembali tanpa OS/
    // Viewport; flushed=0 sesudahnya skala normal.
    script(c,
           {"Viewport[sink](x=00000007,y=0000000f,",
            counts(1, 2, 2), "flushed=0,"},
           {"asing"},
           "w171 viewport flushed kembali",
           [&](int side) {
               byteRef(side, kFlushed) = 1;
               invoke(side, 10, 20, 100, 50);
               byteRef(side, kFlushed) = 0;
               invoke(side, 10, 20, 100, 50);
           });
    // Byte bukan-nol lain: NoRT=2 passthrough,
    // flushed=0x80 kembali (ldrb + cbz/cbnz).
    script(c,
           {"Viewport[sink](x=0000000a,y=00000014,",
            counts(1, 0, 0), "noRT=0,", "flushed=128,"},
           {"asing", "OSWidth[sink]"},
           "w171 viewport byte bukan-nol",
           [&](int side) {
               byteRef(side, kNoRT) = 2;
               invoke(side, 10, 20, 100, 50);
               byteRef(side, kNoRT) = 0;
               byteRef(side, kFlushed) = 0x80;
               invoke(side, 10, 20, 100, 50);
           });
    // OS mengembalikan 0: udiv nol = 0 semua.
    script(c,
           {"Viewport[sink](x=00000000,y=00000000,"
            "w=00000000,h=00000000,",
            counts(1, 2, 2)},
           {"asing"},
           "w171 viewport os nol",
           [&](int side) {
               for (int i = 0; i < 4; ++i) {
                   g_pre.widthRet[i] = 0;
                   g_pre.heightRet[i] = 0;
               }
               invoke(side, 10, 20, 100, 50);
           });
    // OS berubah antar panggilan: x memakai
    // Width pertama, w kedua; y Height pertama,
    // h kedua.
    script(c,
           {"Viewport[sink](x=00000008,y=00000018,"
            "w=000000a0,h=00000078,",
            counts(1, 2, 2)},
           {"asing"},
           "w171 viewport os berubah",
           [&](int side) {
               g_pre.widthRet[0] = 1000;
               g_pre.widthRet[1] = 500;
               g_pre.heightRet[0] = 500;
               g_pre.heightRet[1] = 250;
               invoke(side, 10, 20, 100, 50);
           });
    // Argumen negatif: mul/udiv unsigned wrapping.
    script(c,
           {"Viewport[sink](x=003ffff8,y=00555545,"
            "w=003fffb1,h=0055552e,",
            counts(1, 2, 2)},
           {"asing"},
           "w171 viewport negatif",
           [&](int side) {
               invoke(side, -10, -20, -100, -50);
           });
    // renderWidth=-1 + OS kecil: wrapping persis.
    script(c,
           {"Viewport[sink](x=00000000,y=0000000f,"
            "w=24924916,h=00000027,",
            counts(1, 2, 2), "renderW=-1,"},
           {"asing"},
           "w171 viewport render ekstrem",
           [&](int side) {
               intRef(side, kRenderW) = -1;
               g_pre.widthRet[0] = 1024;
               g_pre.widthRet[1] = 7;
               invoke(side, -1, 20, 100, 50);
           });
    // Mutasi 31 renderWidth ditukar di OSWidth
    // pertama: x lama, w baru. Mutasi 32
    // renderHeight di OSHeight pertama: y lama,
    // h baru.
    script(c,
           {"mutasi(mode=31)",
            "Viewport[sink](x=00000007,y=0000000f,"
            "w=00000027,h=00000027,",
            counts(1, 2, 2), "renderW=400,"},
           {"asing"},
           "w171 viewport mutasi 31",
           [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side, 10, 20, 100, 50);
           });
    script(c,
           {"mutasi(mode=32)",
            "Viewport[sink](x=00000007,y=0000000f,"
            "w=0000004e,h=00000013,",
            counts(1, 2, 2), "renderH=300,"},
           {"asing"},
           "w171 viewport mutasi 32",
           [&](int side) {
               g_pre.mutateMode = 32;
               invoke(side, 10, 20, 100, 50);
           });
    // Mutasi 33/34 preset OS ditukar di panggilan
    // pertama: nilai kembali pertama yang
    // ditangkap tetap, panggilan kedua preset
    // baru.
    script(c,
           {"mutasi(mode=33)",
            "Viewport[sink](x=00000007,y=0000000f,"
            "w=0000009c,h=00000027,",
            counts(1, 2, 2)},
           {"asing"},
           "w171 viewport mutasi 33",
           [&](int side) {
               g_pre.mutateMode = 33;
               invoke(side, 10, 20, 100, 50);
           });
    script(c,
           {"mutasi(mode=34)",
            "Viewport[sink](x=00000007,y=0000000f,"
            "w=0000004e,h=0000004e,",
            counts(1, 2, 2)},
           {"asing"},
           "w171 viewport mutasi 34",
           [&](int side) {
               g_pre.mutateMode = 34;
               invoke(side, 10, 20, 100, 50);
           });
    // Mutasi 35 NoRT/back/flushed ditukar di
    // OSWidth pertama: skala tetap lanjut (tidak
    // dibaca ulang).
    script(c,
           {"mutasi(mode=35)",
            "Viewport[sink](x=00000007,y=0000000f,"
            "w=0000004e,h=00000027,",
            counts(1, 2, 2), "noRT=1,", "back=NULL,",
            "flushed=1,"},
           {"asing"},
           "w171 viewport mutasi 35",
           [&](int side) {
               g_pre.mutateMode = 35;
               invoke(side, 10, 20, 100, 50);
           });
    // Mutasi 36 ukuran/NoRT ditukar di Viewport:
    // tidak dibaca sesudahnya.
    script(c,
           {"mutasi(mode=36)",
            "Viewport[sink](x=00000007,y=0000000f,",
            counts(1, 2, 2), "renderW=111,", "noRT=1,"},
           {"asing"},
           "w171 viewport mutasi 36",
           [&](int side) {
               g_pre.mutateMode = 36;
               invoke(side, 10, 20, 100, 50);
           });
    // Mutasi 39 renderWidth ditukar di OSWidth
    // kedua: w panggilan ini lama (mul sebelum
    // sink), panggilan kedua x/w baru. Mutasi 40
    // sama untuk renderHeight/OSHeight kedua.
    script(c,
           {"mutasi(mode=39)",
            "Viewport[sink](x=00000007,y=0000000f,"
            "w=0000004e,h=00000027,",
            "Viewport[sink](x=00000003,y=0000000f,"
            "w=00000027,h=00000027,",
            counts(2, 4, 4), "renderW=400,"},
           {"asing"},
           "w171 viewport mutasi 39",
           [&](int side) {
               g_pre.mutateMode = 39;
               invoke(side, 10, 20, 100, 50);
               invoke(side, 10, 20, 100, 50);
           });
    script(c,
           {"mutasi(mode=40)",
            "Viewport[sink](x=00000007,y=00000007,"
            "w=0000004e,h=00000013,",
            counts(2, 4, 4), "renderH=300,"},
           {"asing"},
           "w171 viewport mutasi 40",
           [&](int side) {
               g_pre.mutateMode = 40;
               invoke(side, 10, 20, 100, 50);
               invoke(side, 10, 20, 100, 50);
           });
    // Reentransi 37 di OSWidth pertama: dalam
    // skala penuh argumen sama, luar lanjut;
    // total OS W/H 4/4, Viewport 2. Reentransi
    // 38 di Viewport: dalam skala + Viewport
    // lagi.
    for (int mode : {37, 38}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai",
                "Viewport[sink](x=00000007,y=0000000f,"
                "w=0000004e,h=00000027,",
                counts(2, 4, 4), "back=TGT0,"},
               {"asing"},
               mode == 37
                   ? "w171 viewport reentransi oswidth"
                   : "w171 viewport reentransi viewport",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side, 10, 20, 100, 50);
               });
    }
}

} // namespace wave171

// ------------------------------------------------------------- case
DT_TEST(wave171, w171_emu_bind_shadow_render_target,
        "_Z26emu_BindShadowRenderTargetv") {
    using namespace wave171;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runBindShadow(c);
    saved.restore();
}

DT_TEST(wave171, w171_emu_gl_viewport,
        "_Z14emu_glViewportiiii") {
    using namespace wave171;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runViewport(c);
    saved.restore();
}
