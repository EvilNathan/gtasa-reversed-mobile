// Differential A/B wave 169: audit ulang sisa
// sesudah wave168 menilai ulang kantong
// blanket-label (preseden wave140-168) dan
// jujur -- RQ_Command_rqTargetSelect(char*&)
// (168, TU asal RWMBR/SDK/rq/es2/RQES2Texture.cpp,
// rev source/game/Renderer/RQES2Texture.cpp) +
// RQ_Command_rqTargetScissor(char*&) (176, TU
// asal sama, rev sama) = 2 simbol, 344 byte,
// 2 badan, 2 case. HEAD c240683 (wave168),
// verified 12.636/18.265 (69,18%), cases 15.371,
// ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.293 baris / 1.269 nama
// unik / 885.548 byte, semuanya `reversed`;
// sesudah file ini 1.291 / 1.267 / 885.204,
// cases 15.371 -> 15.373. Rekonsiliasi: klaim
// DT_TEST menutup 16.972 baris (12.636 verified
// + 4.336 reversed menunggu lulus perangkat);
// sesudah file ini 16.974 (12.636 + 4.338).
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
// Perbaikan file wave167 (bagian gelombang ini,
// terbukti dari kode): invokeClaim wave167
// mengosongkan g_inClaim=false tanpa simpan/
// pulih, sehingga pada reentransi mode 13
// (Select), 26 (dtor), 27 (glDeleteFramebuffers)
// sink luar sesudah panggilan dalam tidak
// terekam (recActive() false) dan model-check
// counts(2,2)/counts(2,2,4,2) + warna/opdel luar
// yang dinyatakan wave167 gagal di perangkat,
// walau log orig/rev sama-sama kehilangan sink
// itu. invokeClaim wave167 kini menyimpan/
// memulihkan flag seperti wave168; tidak ada
// klaim/skrip wave167 yang berubah.
//
// Penilaian ulang (alasan baru terhadap label
// blanket RQES2Texture di daftar hindari
// wave39-168; keduanya kandidat wave167-168,
// tidak pernah ditolak per simbol direct-bl/
// gate): kedua badan adalah daun render-target
// satu TU yang sama, berbagi global currentTarget
// dan sink GL yang sama, bukan orkestrasi
// keluarga itu. rqTargetSelect: target=qword di
// cursor, cursor+=8, currentTarget=target
// SEBELUM sink mana pun; target non-null ->
// glBindFramebuffer(0x8D40, target->frameBuffer
// +0x20) lalu glViewport(0,0,tex->width,tex->
// height) dengan tex=target[0x00] dimuat SESUDAH
// Bind (mutasi tex di Bind teramati, frameBuffer
// tidak dibaca ulang); target null -> latch
// backBuffer (bila -1: glGetIntegerv(0x8CA6,
// &stack) lalu backBuffer=stack, menimpa mutasi
// sink atas backBuffer), glBindFramebuffer
// (0x8D40, back), OS_ScreenGetWidth(),
// OS_ScreenGetHeight(), glViewport(0,0,w,h)
// dengan w disimpan melintasi panggilan height.
// rqTargetScissor: x/y/w/h int32 di cursor,
// cursor+=16; x+y+w+h wrapping == 0 ->
// glDisable(0xC11) saja (currentTarget/OS tidak
// dibaca); selain itu refH = currentTarget ?
// currentTarget->tex->height : OS_ScreenGet
// Height(), glScissor(x, refH-(h+y) wrapping,
// w, h), glEnable(0xC11). Seluruh kedua badan
// teramati persis di perekam GOT kedua DSO +
// global currentTarget/backBuffer di-seed
// in-place per sisi + fabrikasi target/tex/
// payload per sisi (3 target + 3 tex + 2 payload
// per sisi untuk mutasi tukar dan reentransi).
// Isi seberang sink (gl*/OS_ScreenGet* sungguhan)
// tidak diklaim.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix source gelombang ini (TERAMATI disasm/
// dynsym/relokasi libGTASA.so ab39a4ce di
// samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian
// slot ini + kompilasi NDK clang -O2 -fPIC TU
// rev RQES2Texture.cpp, badan rev Select 172 /
// Scissor 144 byte urutan sink/global sama;
// beda jadwal tak teramati pada domain fabrikasi:
// rev membaca payload Scissor ldp + cursor
// sekali, orig muat terpisah + simpan cursor
// antara; rev slot stack latch diisi -1 sebelum
// glGetIntegerv, orig tak terinisialisasi --
// perekam selalu menulis *params; flipped rev
// (refH-h)-y == orig refH-(h+y) wrapping):
// orig rqTargetSelect 0x26669C: x8=[x0],
// x19=[x8],x8+=8,[x0]=x8, str x19,[adrp
// 0x89A000+0x1F0] currentTarget 0x89A1F0
// (_ZL13currentTarget lokal); cbz null; w1=
// [x19,#0x20], w0=0x8D40, bl PLT glBindFrame
// buffer (JUMP_SLOT 0x840520, UND); x8=[x19],
// ldp w2,w3,[x8,#8], w0=w1=0, tail PLT
// glViewport (JUMP_SLOT 0x83ED48, UND). Null:
// x19=[GOT 0x84BE48 -> backBuffer 0x85248C
// _ZN15ES2RenderTarget10backBufferE], w1=[x19],
// cmn w1,#1, b.ne lewati; w0=0x8CA6, x1=stack,
// bl PLT glGetIntegerv (JUMP_SLOT 0x843488,
// UND), w1=stack, str w1,[x19]; w0=0x8D40 bl
// PLT glBindFramebuffer; bl PLT OS_ScreenGet
// Width (JUMP_SLOT 0x8489F8 -> 0x31E0B8),
// w19=w0, bl PLT OS_ScreenGetHeight (JUMP_SLOT
// 0x8470A0 -> 0x31E0C8), glViewport(0,0,w19,w0).
// Orig rqTargetScissor 0x2667F0: w19/w22/w20/
// w21 = x/y/w/h di cursor, cursor+=16 tersimpan
// sebelum cabang; add/add/cmn jumlah wrapping,
// b.ne bukan-nol; nol: w0=0xC11 tail PLT
// glDisable (JUMP_SLOT 0x83ED10, UND); bukan-
// nol: x8=[adrp currentTarget], cbz -> bl PLT
// OS_ScreenGetHeight, selain itu x8=[x8],
// w0=[x8,#0xC]; w8=h+y, w1=w0-w8, glScissor
// (x,w1,w,h) PLT (JUMP_SLOT 0x842E48, UND),
// w0=0xC11 tail PLT glEnable (JUMP_SLOT
// 0x843230, UND). Sink GOT diganti perekam kedua
// DSO (rev dicoba nama rev_ + nama polos, semua
// slot bernama itu dipatch dan dipulihkan
// sesudah case; kode lain pemakai slot tidak
// jalan selama case kecuali kode test sendiri
// yang berbagi slot rev -- perekam bukan-klaim
// di luar klaim; setup gagal eksplisit bila
// slot/global rev hilang, slot GOT data/fungsi
// orig tidak menunjuk target ledger, slot
// backBuffer/currentTarget polos di DSO rev
// menunjuk storage selain rev, storage global
// tidak berbeda, slot UND orig null, atau fn
// orig bukan base+alamat ledger persis). Global
// orig di-seed in-place base+0x89A1F0 (adrp
// langsung) dan base+0x85248C, bukan slotnya
// yang dipatch; rev via revNamedFn
// rev__ZL13currentTarget (statik satu definisi,
// terglobalisasi build) +
// rev__ZN15ES2RenderTarget10backBufferE; nilai
// kedua global kedua sisi disimpan dan
// dipulihkan utuh sesudah case. Flag reentransi
// perekam disimpan/dipulihkan di invokeClaim
// agar sink luar sesudah reentransi tetap
// terekam (pelajaran wave167 di atas). Asimetri
// dinyatakan: alamat storage global/fabrikasi
// berbeda antar sisi secara inheren, perekam
// hanya mencatat tag fabrikasi + nilai/hash
// ternormalisasi persis. Oracle log+state persis
// + model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode pada hitungan pertama, pada fabrikasi/
// global klaim yang sedang jalan; panggilan
// kedua memakai fabrikasi yang sama tanpa seed
// ulang; perekam glGetIntegerv selalu menulis
// preset ke *params sebelum mutasi, perekam
// OS_ScreenGet* mengembalikan preset yang
// ditangkap sebelum mutasi): Select -- 11 tex
// target0 ditukar TEX1 di Bind (Viewport membaca
// tex baru), 12 frameBuffer target0 ditukar di
// Bind (tidak dibaca ulang), 13 currentTarget
// ditukar di Bind (tetap nilai mutasi), 14
// width/height tex0 + currentTarget ditukar di
// Viewport (tidak dibaca sesudahnya), 15
// reentransi Select target1 di Bind, 16
// reentransi Select null di Viewport, 17
// backBuffer ditukar di glGetIntegerv (ditulis
// ulang nilai stack sesudah sink), 18 backBuffer
// + currentTarget ditukar di Bind jalur null
// (tidak dibaca ulang), 19 preset height +
// currentTarget ditukar di OS_ScreenGetWidth
// (height sink mengembalikan preset baru), 20
// preset width + backBuffer ditukar di
// OS_ScreenGetHeight (width tersimpan tetap),
// 21 reentransi Select target1 di glGetIntegerv,
// 22 reentransi Select target1 di
// OS_ScreenGetWidth. Scissor -- 31 currentTarget
// + preset height ditukar di OS_ScreenGetHeight
// (refH yang dikembalikan tetap), 32
// currentTarget dinullkan + height tex0 ditukar
// di glScissor (flipped sudah dihitung, Enable
// tetap), 33 currentTarget + int payload ditukar
// di glEnable, 34 reentransi Scissor payload
// kedua di glScissor, 35 reentransi Select
// target1 di OS_ScreenGetHeight, 36
// currentTarget + int payload ditukar di
// glDisable, 37 reentransi Scissor bukan-nol di
// glDisable, 38 int payload + currentTarget
// ditukar di glScissor. Jadwal/reload lain tidak
// diskrip.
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
// hindari wave39-168 utuh (CCheat selain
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
// Target wave167 + Bind/Shutdown wave168,
// Interior Shop/BreakObject selain
// BreakablePluginAttach wave158 + Destructor
// wave160/clouds/fluff selain badan daun
// Shutdown wave152, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader selain badan
// daun rqTargetDelete wave167 + Select/Scissor
// ini, CGlass/C3dMarkers/CMirrors selain badan
// daun wave152/161/164/165, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding
// gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects selain badan daun
// Close wave151 -- _ColEntityCache_Add tetap
// ditolak per simbol direct-bl di atas,
// WaterLevel selain badan daun wave160-162,
// CFileLoader, CAEAudioHardware selain
// PauseAllSounds wave154, p2core selain
// _rxPipelineClose wave163, MP3Bank, AEStream
// selain Pause wave159, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150 + badan daun
// wave166, Shopping, D0 deleting-dtor, CRope/
// CRopes selain Remove wave157, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo
// selain badan daun wave150-153/156, Fire selain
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
// kantong wave92-168 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.291
// ala wave92/111/114/117-169; CStreaming::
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
// dinilai gelombang ini): RQ_Command_
// rqTextureAniso 172, emu_BindShadowRenderTarget
// 184, RQ_Command_rqTextureMipMode 220. Simbol
// besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit
// 8912, CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: isi seberang sink tidak diklaim
// (perekam menggantikannya), sink memutasi slot
// GOT itu sendiri, payload/cursor/global yang
// beralias satu sama lain (fabrikasi terpisah;
// muat payload tak-sejajar tidak diskrip),
// target non-null dengan tex null (crash muat
// width yang sama kedua sisi, tidak diskrip),
// slot GOT/global rev di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w169_rq_target_select
//     _Z25RQ_Command_rqTargetSelectRPc 0x26669C
//   w169_rq_target_scissor
//     _Z26RQ_Command_rqTargetScissorRPc 0x2667F0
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

namespace wave169 {

constexpr size_t kTgtSize = 0x40;
constexpr size_t kTexSize = 0x38;
constexpr size_t kPaySize = 0x40;
enum Claim { kSelect = 0, kScissor = 1 };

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

alignas(8) static unsigned char g_tgt[2][3][kTgtSize];
alignas(8) static unsigned char g_tex[2][3][kTexSize];
alignas(8) static unsigned char g_pay[2][2][kPaySize];
void** g_current[2] = {nullptr, nullptr};
uint32_t* g_back[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
char** g_cursorSlot = nullptr;
int g_curPay = 0;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int32_t screenW = 1280;
    int32_t screenH = 720;
    uint32_t getInt = 0x33333333u;
};
Preset g_pre;
int g_bindCount = 0, g_viewCount = 0, g_getIntCount = 0,
    g_screenWCount = 0, g_screenHCount = 0,
    g_scissorCount = 0, g_enableCount = 0,
    g_disableCount = 0;

void setPtrAt(unsigned char* base, size_t off, const void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
void* getPtrAt(const unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
uint32_t getU32At(const unsigned char* base, size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    static const uint32_t dims[3][2] = {
        {640, 480}, {320, 240}, {1024, 768}};
    for (int i = 0; i < 3; ++i) {
        fillPattern(g_tgt[side][i], kTgtSize, 71 + i);
        fillPattern(g_tex[side][i], kTexSize, 79 + i);
        setPtrAt(g_tgt[side][i], 0x00, g_tex[side][i]);
        setU32At(g_tgt[side][i], 0x20, 0xA0000001u + (uint32_t)i);
        setU32At(g_tex[side][i], 0x08, dims[i][0]);
        setU32At(g_tex[side][i], 0x0C, dims[i][1]);
    }
    for (int i = 0; i < 2; ++i)
        fillPattern(g_pay[side][i], kPaySize, 83 + i);
    *g_current[side] = g_tgt[side][2];
    *g_back[side] = 0x22222222u;
    g_curPay = 0;
    g_cursorSlot = nullptr;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < 3; ++i)
        if (q == g_tgt[g_side][i]) return "TGT" + num(i);
    for (int i = 0; i < 3; ++i)
        if (q == g_tex[g_side][i]) return "TEX" + num(i);
    return "asing";
}
std::string snap() {
    std::string s = "current=" + ptrTag(*g_current[g_side]) +
                    ",back=" + hex32(*g_back[g_side]) +
                    ",cursor=";
    if (g_cursorSlot && *g_cursorSlot) {
        long off = (long)(reinterpret_cast<unsigned char*>(
                              *g_cursorSlot) -
                          g_pay[g_side][g_curPay]);
        s += "PAY" + num(g_curPay) + "+" + num(off);
    } else {
        s += "none";
    }
    for (int i = 0; i < 3; ++i)
        s += ",tgt" + num(i) + "tex=" +
             ptrTag(getPtrAt(g_tgt[g_side][i], 0x00)) +
             ",tgt" + num(i) + "fb=" +
             hex32(getU32At(g_tgt[g_side][i], 0x20)) +
             ",tex" + num(i) + "wh=" +
             num((int32_t)getU32At(g_tex[g_side][i], 0x08)) +
             "x" +
             num((int32_t)getU32At(g_tex[g_side][i], 0x0C));
    // Hash ternormalisasi: qword sejajar yang
    // menunjuk fabrikasi sisi ini diganti indeks
    // tag-nya, agar alamat fabrikasi yang berbeda
    // antar sisi tidak membedakan log.
    auto hashNorm = [](const unsigned char* src, size_t n) {
        unsigned char buf[kPaySize];
        std::memcpy(buf, src, n);
        for (size_t off = 0; off + 8 <= n; off += 8) {
            void* q = getPtrAt(buf, off);
            uint64_t tag = 0;
            for (int i = 0; i < 3; ++i) {
                if (q == (void*)g_tgt[g_side][i])
                    tag = 0x1000 + (uint64_t)i;
                if (q == (void*)g_tex[g_side][i])
                    tag = 0x2000 + (uint64_t)i;
            }
            for (int i = 0; i < 2; ++i)
                if (q == (void*)g_pay[g_side][i])
                    tag = 0x3000 + (uint64_t)i;
            if (tag) std::memcpy(buf + off, &tag, 8);
        }
        return hashBytes(buf, n);
    };
    for (int i = 0; i < 3; ++i)
        s += ",tgtHash" + num(i) + "=" +
             hashNorm(g_tgt[g_side][i], kTgtSize) +
             ",texHash" + num(i) + "=" +
             hashNorm(g_tex[g_side][i], kTexSize);
    for (int i = 0; i < 2; ++i)
        s += ",payHash" + num(i) + "=" +
             hashNorm(g_pay[g_side][i], kPaySize);
    return s;
}
void dumpState() {
    out("state bind=" + num(g_bindCount) +
        " viewport=" + num(g_viewCount) +
        " getint=" + num(g_getIntCount) +
        " screenw=" + num(g_screenWCount) +
        " screenh=" + num(g_screenHCount) +
        " scissor=" + num(g_scissorCount) +
        " enable=" + num(g_enableCount) +
        " disable=" + num(g_disableCount) + " " + snap());
}
void invokeClaim(int claim) {
    // Flag disimpan/dipulihkan: sink luar sesudah
    // reentransi tetap terekam.
    bool saved = g_inClaim;
    g_inClaim = true;
    using Fn = void (*)(char*&);
    reinterpret_cast<Fn>(g_claimFn[claim][g_side])(
        *g_cursorSlot);
    g_inClaim = saved;
}
void invoke(int claim, int pay, int off) {
    char* cursor =
        reinterpret_cast<char*>(g_pay[g_side][pay]) + off;
    char** savedSlot = g_cursorSlot;
    int savedPay = g_curPay;
    g_cursorSlot = &cursor;
    g_curPay = pay;
    invokeClaim(claim);
    dumpState();
    g_cursorSlot = savedSlot;
    g_curPay = savedPay;
}
void setSelectPayload(int pay, int off, int tgt) {
    setPtrAt(g_pay[g_side][pay], (size_t)off,
             tgt < 0 ? nullptr
                     : (const void*)g_tgt[g_side][tgt]);
}
void setScissorPayload(int pay, int off, int32_t x, int32_t y,
                       int32_t w, int32_t h) {
    const int32_t vals[4] = {x, y, w, h};
    std::memcpy(g_pay[g_side][pay] + off, vals, sizeof vals);
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-22 + 31-38. Mode hanya
// dikonsumsi sink pemiliknya, pada hitungan
// pertama, dan selalu pada fabrikasi/global
// klaim yang sedang jalan.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11:
        setPtrAt(g_tgt[g_side][0], 0x00, g_tex[g_side][1]);
        break;
    case 12:
        setU32At(g_tgt[g_side][0], 0x20, 0x66666666u);
        break;
    case 13:
        *g_current[g_side] = g_tgt[g_side][1];
        break;
    case 14:
        setU32At(g_tex[g_side][0], 0x08, 999);
        setU32At(g_tex[g_side][0], 0x0C, 888);
        *g_current[g_side] = nullptr;
        break;
    case 17:
        *g_back[g_side] = 0x44444444u;
        break;
    case 18:
        *g_back[g_side] = 0x55555555u;
        *g_current[g_side] = g_tgt[g_side][0];
        break;
    case 19:
        g_pre.screenH = 999;
        *g_current[g_side] = g_tgt[g_side][2];
        break;
    case 20:
        g_pre.screenW = 111;
        *g_back[g_side] = 0x77777777u;
        break;
    case 31:
        *g_current[g_side] = g_tgt[g_side][0];
        g_pre.screenH = 999;
        break;
    case 32:
        *g_current[g_side] = nullptr;
        setU32At(g_tex[g_side][0], 0x0C, 111);
        break;
    case 33:
    case 36:
        *g_current[g_side] =
            mode == 33 ? (void*)g_tgt[g_side][2]
                       : (void*)g_tgt[g_side][0];
        setScissorPayload(0, 0, 7, 8, 9, 10);
        break;
    case 38:
        setScissorPayload(0, 0, 7, 8, 9, 10);
        *g_current[g_side] = g_tgt[g_side][1];
        break;
    case 15:
    case 16:
    case 21:
    case 22:
    case 35:
        invoke(kSelect, 1, 0);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    case 34:
    case 37:
        invoke(kScissor, 1, 0);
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

void rec_Bind(uint32_t target, uint32_t fb) {
    if (!recActive()) return;
    ++g_bindCount;
    g_inRecorder = true;
    out("glBindFramebuffer[sink](target=" + hex32(target) +
        ",fb=" + hex32(fb) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_bindCount == 1) tryMutate({11, 12, 13, 15, 18});
}
void rec_Viewport(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!recActive()) return;
    ++g_viewCount;
    g_inRecorder = true;
    out("glViewport[sink](x=" + num(x) + ",y=" + num(y) +
        ",w=" + num(w) + ",h=" + num(h) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_viewCount == 1) tryMutate({14, 16});
}
void rec_GetIntegerv(uint32_t pname, int32_t* params) {
    if (!recActive()) return;
    ++g_getIntCount;
    g_inRecorder = true;
    out("glGetIntegerv[sink](pname=" + hex32(pname) +
        ",hasil=" + hex32(g_pre.getInt) + "," + snap() + ")");
    g_inRecorder = false;
    if (params)
        *params = (int32_t)g_pre.getInt;
    if (g_getIntCount == 1) tryMutate({17, 21});
}
int32_t rec_ScreenW() {
    if (!recActive()) return g_pre.screenW;
    ++g_screenWCount;
    int32_t result = g_pre.screenW;
    g_inRecorder = true;
    out("OS_ScreenGetWidth[sink](hasil=" + num(result) + "," +
        snap() + ")");
    g_inRecorder = false;
    if (g_screenWCount == 1) tryMutate({19, 22});
    return result;
}
int32_t rec_ScreenH() {
    if (!recActive()) return g_pre.screenH;
    ++g_screenHCount;
    int32_t result = g_pre.screenH;
    g_inRecorder = true;
    out("OS_ScreenGetHeight[sink](hasil=" + num(result) + "," +
        snap() + ")");
    g_inRecorder = false;
    if (g_screenHCount == 1) tryMutate({20, 31, 35});
    return result;
}
void rec_Scissor(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!recActive()) return;
    ++g_scissorCount;
    g_inRecorder = true;
    out("glScissor[sink](x=" + num(x) + ",y=" + num(y) +
        ",w=" + num(w) + ",h=" + num(h) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_scissorCount == 1) tryMutate({32, 34, 38});
}
void rec_Enable(uint32_t cap) {
    if (!recActive()) return;
    ++g_enableCount;
    g_inRecorder = true;
    out("glEnable[sink](cap=" + hex32(cap) + "," + snap() +
        ")");
    g_inRecorder = false;
    if (g_enableCount == 1) tryMutate({33});
}
void rec_Disable(uint32_t cap) {
    if (!recActive()) return;
    ++g_disableCount;
    g_inRecorder = true;
    out("glDisable[sink](cap=" + hex32(cap) + "," + snap() +
        ")");
    g_inRecorder = false;
    if (g_disableCount == 1) tryMutate({36, 37});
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
        "_Z25RQ_Command_rqTargetSelectRPc",
        "_Z26RQ_Command_rqTargetScissorRPc"};
    const uintptr_t addr[2] = {0x26669Cu, 0x2667F0u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w169 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w169 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat symtab
    // (currentTarget adrp langsung, backBuffer via
    // GOT), rev rev_<nama> (currentTarget statik
    // terglobalisasi build, satu definisi); slot
    // GOT data backBuffer orig harus menunjuk
    // storage itu sebelum di-seed.
    g_current[0] =
        reinterpret_cast<void**>(base + 0x89A1F0u);
    g_back[0] =
        reinterpret_cast<uint32_t*>(base + 0x85248Cu);
    g_current[1] = reinterpret_cast<void**>(
        c.revNamedFn("rev__ZL13currentTarget"));
    g_back[1] = reinterpret_cast<uint32_t*>(c.revNamedFn(
        "rev__ZN15ES2RenderTarget10backBufferE"));
    if (!g_current[1] || !g_back[1]) ok = false;
    // Storage kedua global berbeda semua (seed
    // satu tidak menimpa lain, rev bukan orig).
    if (ok) {
        void* storage[4] = {
            reinterpret_cast<void*>(g_current[0]),
            reinterpret_cast<void*>(g_back[0]),
            reinterpret_cast<void*>(g_current[1]),
            reinterpret_cast<void*>(g_back[1])};
        for (int i = 0; i < 4; ++i)
            for (int j = i + 1; j < 4; ++j)
                if (storage[i] == storage[j]) ok = false;
    }
    ok = ok &&
         *reinterpret_cast<void**>(base + 0x84BE48u) ==
             reinterpret_cast<void*>(g_back[0]);
    c.check(ok, "w169 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    // Slot GOT fungsi orig: OS_ScreenGet* menunjuk
    // target ledger persis; gl* UND wajib non-null
    // sebelum dipatch perekam.
    ok = *reinterpret_cast<void**>(base + 0x8489F8u) ==
             reinterpret_cast<void*>(base + 0x31E0B8u) &&
         *reinterpret_cast<void**>(base + 0x8470A0u) ==
             reinterpret_cast<void*>(base + 0x31E0C8u) &&
         *reinterpret_cast<void**>(base + 0x840520u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x83ED48u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x843488u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x842E48u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x843230u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x83ED10u) !=
             nullptr;
    c.check(ok, "w169 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    // Slot GOT data global: backBuffer orig nama
    // mangled semua menunjuk storage orig, rev nama
    // rev_ ada dan semua menunjuk storage rev, nama
    // polos di DSO rev (bila ada) wajib menunjuk
    // storage rev juga -- selain itu badan rev bisa
    // membaca global orig, setup gagal eksplisit.
    // currentTarget diakses adrp langsung kedua
    // sisi; slot bernama itu (bila ada) wajib
    // menunjuk storage sisinya juga.
    {
        struct DataName {
            const char* orig;
            const char* rev;
            void* storage[2];
            bool requireRev;
        };
        const DataName data[2] = {
            {"_ZN15ES2RenderTarget10backBufferE",
             "rev__ZN15ES2RenderTarget10backBufferE",
             {reinterpret_cast<void*>(g_back[0]),
              reinterpret_cast<void*>(g_back[1])},
             true},
            {"_ZL13currentTarget", "rev__ZL13currentTarget",
             {reinterpret_cast<void*>(g_current[0]),
              reinterpret_cast<void*>(g_current[1])},
             false}};
        for (const DataName& d : data) {
            int foundOrig = 0, foundRev = 0;
            for (void** slot :
                 findGotSlots(g_claimFn[0][0], d.orig)) {
                ++foundOrig;
                if (*slot != d.storage[0]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[0][1], d.rev)) {
                ++foundRev;
                if (*slot != d.storage[1]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[0][1], d.orig)) {
                if (*slot != d.storage[1]) ok = false;
            }
            if (d.requireRev &&
                (foundOrig < 1 || foundRev < 1))
                ok = false;
        }
    }
    c.check(ok, "w169 slot GOT data global kedua DSO");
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
    requireSink({"glBindFramebuffer"},
                reinterpret_cast<void*>(&rec_Bind),
                "w169 slot GOT glBindFramebuffer");
    requireSink({"glViewport"},
                reinterpret_cast<void*>(&rec_Viewport),
                "w169 slot GOT glViewport");
    requireSink({"glGetIntegerv"},
                reinterpret_cast<void*>(&rec_GetIntegerv),
                "w169 slot GOT glGetIntegerv");
    requireSink({"_Z17OS_ScreenGetWidthv"},
                reinterpret_cast<void*>(&rec_ScreenW),
                "w169 slot GOT OS_ScreenGetWidth");
    requireSink({"_Z18OS_ScreenGetHeightv"},
                reinterpret_cast<void*>(&rec_ScreenH),
                "w169 slot GOT OS_ScreenGetHeight");
    requireSink({"glScissor"},
                reinterpret_cast<void*>(&rec_Scissor),
                "w169 slot GOT glScissor");
    requireSink({"glEnable"},
                reinterpret_cast<void*>(&rec_Enable),
                "w169 slot GOT glEnable");
    requireSink({"glDisable"},
                reinterpret_cast<void*>(&rec_Disable),
                "w169 slot GOT glDisable");
    c.check(ok, "w169 GOT patch wave169");
    return ok;
}

struct SavedGlobals {
    void* current[2];
    uint32_t back[2];
    void save() {
        for (int side = 0; side < 2; ++side) {
            current[side] = *g_current[side];
            back[side] = *g_back[side];
        }
    }
    void restore() {
        for (int side = 0; side < 2; ++side) {
            *g_current[side] = current[side];
            *g_back[side] = back[side];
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
        g_bindCount = g_viewCount = g_getIntCount =
            g_screenWCount = g_screenHCount =
                g_scissorCount = g_enableCount =
                    g_disableCount = 0;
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

void runSelect(dt::Ctx& c) {
    auto counts = [](int bind, int view, int getint, int sw,
                     int sh) {
        return "state bind=" + num(bind) +
               " viewport=" + num(view) +
               " getint=" + num(getint) +
               " screenw=" + num(sw) +
               " screenh=" + num(sh) +
               " scissor=0 enable=0 disable=0 ";
    };
    // Dasar dua target: currentTarget ditulis
    // sebelum Bind, Viewport dari tex target.
    script(c,
           {"glBindFramebuffer[sink](target=00008d40,"
            "fb=a0000001,current=TGT0,",
            "glViewport[sink](x=0,y=0,w=640,h=480,",
            "glBindFramebuffer[sink](target=00008d40,"
            "fb=a0000002,current=TGT1,",
            "glViewport[sink](x=0,y=0,w=320,h=240,",
            counts(2, 2, 0, 0, 0), "current=TGT1,",
            "back=22222222,", "cursor=PAY0+16,"},
           {"asing", "glGetIntegerv[sink]",
            "OS_ScreenGetWidth[sink]"},
           "w169 select dasar",
           [&](int side) {
               (void)side;
               setSelectPayload(0, 0, 0);
               setSelectPayload(0, 8, 1);
               invoke(kSelect, 0, 0);
               invoke(kSelect, 0, 8);
           });
    // Null dengan backBuffer sudah ter-latch:
    // Bind nilai latch, viewport layar, tanpa
    // glGetIntegerv; dua kali.
    script(c,
           {"glBindFramebuffer[sink](target=00008d40,"
            "fb=22222222,current=NULL,",
            "OS_ScreenGetWidth[sink](hasil=1280,",
            "OS_ScreenGetHeight[sink](hasil=720,",
            "glViewport[sink](x=0,y=0,w=1280,h=720,",
            counts(2, 2, 0, 2, 2), "current=NULL,",
            "back=22222222,"},
           {"asing", "glGetIntegerv[sink]"},
           "w169 select null latch",
           [&](int side) {
               (void)side;
               setSelectPayload(0, 0, -1);
               setSelectPayload(0, 8, -1);
               invoke(kSelect, 0, 0);
               invoke(kSelect, 0, 8);
           });
    // Null dengan backBuffer -1: glGetIntegerv
    // sekali, hasil ter-latch untuk panggilan
    // kedua.
    script(c,
           {"glGetIntegerv[sink](pname=00008ca6,"
            "hasil=33333333,current=NULL,back=ffffffff,",
            "glBindFramebuffer[sink](target=00008d40,"
            "fb=33333333,",
            counts(2, 2, 1, 2, 2), "back=33333333,"},
           {"asing"},
           "w169 select null getint latch",
           [&](int side) {
               *g_back[side] = 0xFFFFFFFFu;
               setSelectPayload(0, 0, -1);
               setSelectPayload(0, 8, -1);
               invoke(kSelect, 0, 0);
               invoke(kSelect, 0, 8);
           });
    // Hasil glGetIntegerv -1: backBuffer tetap -1
    // (quirk), panggilan kedua bertanya lagi;
    // hasil 0 ter-latch apa adanya.
    script(c,
           {"fb=ffffffff,", counts(2, 2, 2, 2, 2),
            "back=ffffffff,"},
           {"asing"},
           "w169 select getint minus satu",
           [&](int side) {
               *g_back[side] = 0xFFFFFFFFu;
               g_pre.getInt = 0xFFFFFFFFu;
               setSelectPayload(0, 0, -1);
               setSelectPayload(0, 8, -1);
               invoke(kSelect, 0, 0);
               invoke(kSelect, 0, 8);
           });
    script(c,
           {"fb=00000000,", counts(2, 2, 1, 2, 2),
            "back=00000000,"},
           {"asing"},
           "w169 select getint nol",
           [&](int side) {
               *g_back[side] = 0xFFFFFFFFu;
               g_pre.getInt = 0;
               setSelectPayload(0, 0, -1);
               setSelectPayload(0, 8, -1);
               invoke(kSelect, 0, 0);
               invoke(kSelect, 0, 8);
           });
    // Dimensi tex ekstrem diteruskan bit persis
    // sebagai int32 viewport.
    script(c,
           {"glViewport[sink](x=0,y=0,w=-1,"
            "h=-2147483648,",
            counts(1, 1, 0, 0, 0), "current=TGT0,"},
           {"asing"},
           "w169 select dimensi ekstrem",
           [&](int side) {
               setU32At(g_tex[side][0], 0x08, 0xFFFFFFFFu);
               setU32At(g_tex[side][0], 0x0C, 0x80000000u);
               setSelectPayload(0, 0, 0);
               invoke(kSelect, 0, 0);
           });
    // Mutasi 11 tex ditukar di Bind: Viewport
    // membaca tex baru (tex dimuat sesudah Bind).
    // Mutasi 12 frameBuffer ditukar di Bind: arg
    // Bind sudah nilai lama, tidak dibaca ulang.
    script(c,
           {"mutasi(mode=11)",
            "glViewport[sink](x=0,y=0,w=320,h=240,",
            counts(1, 1, 0, 0, 0), "tgt0tex=TEX1,"},
           {"asing", "w=640"},
           "w169 select mutasi 11",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 11;
               setSelectPayload(0, 0, 0);
               invoke(kSelect, 0, 0);
           });
    script(c,
           {"mutasi(mode=12)", "fb=a0000001,",
            counts(1, 1, 0, 0, 0), "tgt0fb=66666666,"},
           {",fb=66666666,", "asing"},
           "w169 select mutasi 12",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 12;
               setSelectPayload(0, 0, 0);
               invoke(kSelect, 0, 0);
           });
    // Mutasi 13 currentTarget ditukar di Bind:
    // tetap nilai mutasi, Viewport tetap target0.
    // Mutasi 14 dimensi/current ditukar di
    // Viewport: tidak dibaca sesudahnya.
    script(c,
           {"mutasi(mode=13)",
            "glViewport[sink](x=0,y=0,w=640,h=480,",
            counts(1, 1, 0, 0, 0), "current=TGT1,"},
           {"asing"},
           "w169 select mutasi 13",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 13;
               setSelectPayload(0, 0, 0);
               invoke(kSelect, 0, 0);
           });
    script(c,
           {"mutasi(mode=14)", counts(1, 1, 0, 0, 0),
            "current=NULL,", "tex0wh=999x888"},
           {"asing", "w=999"},
           "w169 select mutasi 14",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 14;
               setSelectPayload(0, 0, 0);
               invoke(kSelect, 0, 0);
           });
    // Mutasi 17 backBuffer ditukar di
    // glGetIntegerv: ditulis ulang nilai stack.
    // Mutasi 18 backBuffer/current ditukar di Bind
    // jalur null: tidak dibaca ulang.
    script(c,
           {"mutasi(mode=17)", "fb=33333333,",
            counts(1, 1, 1, 1, 1), "back=33333333,"},
           {",fb=44444444,", "asing"},
           "w169 select mutasi 17",
           [&](int side) {
               *g_back[side] = 0xFFFFFFFFu;
               g_pre.mutateMode = 17;
               setSelectPayload(0, 0, -1);
               invoke(kSelect, 0, 0);
           });
    script(c,
           {"mutasi(mode=18)", "fb=22222222,",
            counts(1, 1, 0, 1, 1), "back=55555555,",
            "current=TGT0,"},
           {"asing"},
           "w169 select mutasi 18",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 18;
               setSelectPayload(0, 0, -1);
               invoke(kSelect, 0, 0);
           });
    // Mutasi 19 preset height ditukar di Width:
    // Height mengembalikan preset baru. Mutasi 20
    // preset width ditukar di Height: width
    // tersimpan tetap nilai lama.
    script(c,
           {"mutasi(mode=19)",
            "OS_ScreenGetHeight[sink](hasil=999,",
            "glViewport[sink](x=0,y=0,w=1280,h=999,",
            counts(1, 1, 0, 1, 1), "current=TGT2,"},
           {"asing"},
           "w169 select mutasi 19",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 19;
               setSelectPayload(0, 0, -1);
               invoke(kSelect, 0, 0);
           });
    script(c,
           {"mutasi(mode=20)",
            "glViewport[sink](x=0,y=0,w=1280,h=720,",
            counts(1, 1, 0, 1, 1), "back=77777777,"},
           {"w=111", "asing"},
           "w169 select mutasi 20",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 20;
               setSelectPayload(0, 0, -1);
               invoke(kSelect, 0, 0);
           });
    // Reentransi di Bind / Viewport: bersarang
    // Select penuh, luar lanjut; sink luar sesudah
    // reentransi tetap terekam.
    script(c,
           {"mutasi(mode=15)", "reentransi-selesai",
            "glViewport[sink](x=0,y=0,w=320,h=240,",
            "glViewport[sink](x=0,y=0,w=640,h=480,",
            counts(2, 2, 0, 0, 0), "current=TGT1,"},
           {"asing"},
           "w169 select reentransi bind",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 15;
               setSelectPayload(0, 0, 0);
               setSelectPayload(1, 0, 1);
               invoke(kSelect, 0, 0);
           });
    script(c,
           {"mutasi(mode=16)", "reentransi-selesai",
            "glBindFramebuffer[sink](target=00008d40,"
            "fb=22222222,current=NULL,",
            counts(2, 2, 0, 1, 1), "current=NULL,"},
           {"asing", "glGetIntegerv[sink]"},
           "w169 select reentransi viewport",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 16;
               setSelectPayload(0, 0, 0);
               setSelectPayload(1, 0, -1);
               invoke(kSelect, 0, 0);
           });
    // Reentransi di glGetIntegerv / Width jalur
    // null: dalam Select target1, luar tetap
    // latch/Bind/viewport layar.
    for (int mode : {21, 22}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai",
                "glViewport[sink](x=0,y=0,w=320,h=240,",
                "glViewport[sink](x=0,y=0,w=1280,h=720,",
                counts(2, 2, mode == 21 ? 1 : 0, 1, 1),
                "current=TGT1,",
                mode == 21 ? "back=33333333,"
                           : "back=22222222,"},
               {"asing"},
               mode == 21 ? "w169 select reentransi getint"
                          : "w169 select reentransi width",
               [&](int side) {
                   if (mode == 21)
                       *g_back[side] = 0xFFFFFFFFu;
                   g_pre.mutateMode = mode;
                   setSelectPayload(0, 0, -1);
                   setSelectPayload(1, 0, 1);
                   invoke(kSelect, 0, 0);
               });
    }
}

void runScissor(dt::Ctx& c) {
    auto counts = [](int sh, int scissor, int enable,
                     int disable) {
        return "state bind=0 viewport=0 getint=0 "
               "screenw=0 screenh=" +
               num(sh) + " scissor=" + num(scissor) +
               " enable=" + num(enable) +
               " disable=" + num(disable) + " ";
    };
    // Dasar current target: refH height tex,
    // flipped = refH-(h+y); dua panggilan.
    script(c,
           {"glScissor[sink](x=10,y=410,w=100,h=50,",
            "glEnable[sink](cap=00000c11,",
            "glScissor[sink](x=0,y=480,w=640,h=0,",
            counts(0, 2, 2, 0), "current=TGT0,",
            "cursor=PAY0+32,"},
           {"asing", "glDisable[sink]",
            "OS_ScreenGetHeight[sink]"},
           "w169 scissor dasar target",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               setScissorPayload(0, 0, 10, 20, 100, 50);
               setScissorPayload(0, 16, 0, 0, 640, 0);
               invoke(kScissor, 0, 0);
               invoke(kScissor, 0, 16);
           });
    // Current null: refH dari OS_ScreenGetHeight,
    // Width tidak pernah ditanya.
    script(c,
           {"OS_ScreenGetHeight[sink](hasil=720,",
            "glScissor[sink](x=10,y=650,w=100,h=50,",
            counts(1, 1, 1, 0), "current=NULL,"},
           {"asing", "glDisable[sink]"},
           "w169 scissor dasar layar",
           [&](int side) {
               *g_current[side] = nullptr;
               setScissorPayload(0, 0, 10, 20, 100, 50);
               invoke(kScissor, 0, 0);
           });
    // Jumlah nol persis: Disable saja, current/OS
    // tidak dibaca walau current null.
    script(c,
           {"glDisable[sink](cap=00000c11,",
            counts(0, 0, 0, 1), "current=NULL,",
            "cursor=PAY0+16,"},
           {"asing", "glScissor[sink]", "glEnable[sink]",
            "OS_ScreenGetHeight[sink]"},
           "w169 scissor nol",
           [&](int side) {
               *g_current[side] = nullptr;
               setScissorPayload(0, 0, 0, 0, 0, 0);
               invoke(kScissor, 0, 0);
           });
    // Jumlah nol wrapping dari nilai bukan-nol:
    // 1+2+3-6 dan INT_MAX+1+0+INT_MIN.
    script(c,
           {"glDisable[sink](cap=00000c11,",
            counts(0, 0, 0, 2), "current=TGT0,"},
           {"asing", "glScissor[sink]", "glEnable[sink]"},
           "w169 scissor nol wrapping",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               setScissorPayload(0, 0, 1, 2, 3, -6);
               setScissorPayload(0, 16, 2147483647, 1, 0,
                                 -2147483647 - 1);
               invoke(kScissor, 0, 0);
               invoke(kScissor, 0, 16);
           });
    // Nilai negatif bukan-nol: flipped melewati
    // refH, diteruskan apa adanya.
    script(c,
           {"glScissor[sink](x=-5,y=490,w=0,h=0,",
            counts(0, 1, 1, 0), "current=TGT0,"},
           {"asing", "glDisable[sink]"},
           "w169 scissor negatif",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               setScissorPayload(0, 0, -5, -10, 0, 0);
               invoke(kScissor, 0, 0);
           });
    // Flipped wrapping ekstrem: refH -1 (height
    // tex 0xFFFFFFFF), y=h=INT_MIN, x=1.
    script(c,
           {"glScissor[sink](x=1,y=-1,w=0,"
            "h=-2147483648,",
            counts(0, 1, 1, 0), "tex0wh=640x-1"},
           {"asing", "glDisable[sink]"},
           "w169 scissor flipped wrapping",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               setU32At(g_tex[side][0], 0x0C, 0xFFFFFFFFu);
               setScissorPayload(0, 0, 1, -2147483647 - 1,
                                 0, -2147483647 - 1);
               invoke(kScissor, 0, 0);
           });
    // Height tex nol: flipped = -(h+y).
    script(c,
           {"glScissor[sink](x=3,y=-70,w=100,h=50,",
            counts(0, 1, 1, 0), "current=TGT0,"},
           {"asing"},
           "w169 scissor height nol",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               setU32At(g_tex[side][0], 0x0C, 0);
               setScissorPayload(0, 0, 3, 20, 100, 50);
               invoke(kScissor, 0, 0);
           });
    // Mutasi 31 current/preset ditukar di Height:
    // refH yang dikembalikan tetap 720.
    script(c,
           {"mutasi(mode=31)",
            "glScissor[sink](x=10,y=650,w=100,h=50,",
            counts(1, 1, 1, 0), "current=TGT0,"},
           {"y=929", "asing"},
           "w169 scissor mutasi 31",
           [&](int side) {
               *g_current[side] = nullptr;
               g_pre.mutateMode = 31;
               setScissorPayload(0, 0, 10, 20, 100, 50);
               invoke(kScissor, 0, 0);
           });
    // Mutasi 32 current dinullkan + height tex
    // ditukar di Scissor: Enable tetap jalan.
    // Mutasi 38 payload/current ditukar di
    // Scissor: argumen sudah dimuat.
    script(c,
           {"mutasi(mode=32)",
            "glScissor[sink](x=10,y=410,w=100,h=50,",
            "glEnable[sink](cap=00000c11,",
            counts(0, 1, 1, 0), "current=NULL,",
            "tex0wh=640x111"},
           {"asing"},
           "w169 scissor mutasi 32",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               g_pre.mutateMode = 32;
               setScissorPayload(0, 0, 10, 20, 100, 50);
               invoke(kScissor, 0, 0);
           });
    script(c,
           {"mutasi(mode=38)",
            "glScissor[sink](x=10,y=410,w=100,h=50,",
            counts(0, 1, 1, 0), "current=TGT1,"},
           {"x=7", "asing"},
           "w169 scissor mutasi 38",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               g_pre.mutateMode = 38;
               setScissorPayload(0, 0, 10, 20, 100, 50);
               invoke(kScissor, 0, 0);
           });
    // Mutasi 33 current/payload ditukar di Enable;
    // 36 di Disable: tidak dibaca sesudahnya.
    script(c,
           {"mutasi(mode=33)", counts(0, 1, 1, 0),
            "current=TGT2,"},
           {"asing"},
           "w169 scissor mutasi 33",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               g_pre.mutateMode = 33;
               setScissorPayload(0, 0, 10, 20, 100, 50);
               invoke(kScissor, 0, 0);
           });
    script(c,
           {"mutasi(mode=36)", counts(0, 0, 0, 1),
            "current=TGT0,"},
           {"asing", "glEnable[sink]"},
           "w169 scissor mutasi 36",
           [&](int side) {
               *g_current[side] = nullptr;
               g_pre.mutateMode = 36;
               setScissorPayload(0, 0, 0, 0, 0, 0);
               invoke(kScissor, 0, 0);
           });
    // Reentransi di Scissor: bersarang Scissor
    // payload kedua, luar Enable tetap terekam.
    script(c,
           {"mutasi(mode=34)", "reentransi-selesai",
            "glScissor[sink](x=1,y=475,w=2,h=3,",
            counts(0, 2, 2, 0), "current=TGT0,"},
           {"asing", "glDisable[sink]"},
           "w169 scissor reentransi scissor",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               g_pre.mutateMode = 34;
               setScissorPayload(0, 0, 10, 20, 100, 50);
               setScissorPayload(1, 0, 1, 2, 2, 3);
               invoke(kScissor, 0, 0);
           });
    // Reentransi di Height: dalam Select target1,
    // luar Scissor tetap refH layar 720.
    script(c,
           {"mutasi(mode=35)", "reentransi-selesai",
            "glBindFramebuffer[sink](target=00008d40,"
            "fb=a0000002,current=TGT1,",
            "glScissor[sink](x=10,y=650,w=100,h=50,",
            "state bind=1 viewport=1 getint=0 "
            "screenw=0 screenh=1 scissor=1 enable=1 "
            "disable=0 ",
            "current=TGT1,"},
           {"asing"},
           "w169 scissor reentransi height",
           [&](int side) {
               *g_current[side] = nullptr;
               g_pre.mutateMode = 35;
               setScissorPayload(0, 0, 10, 20, 100, 50);
               setSelectPayload(1, 0, 1);
               invoke(kScissor, 0, 0);
           });
    // Reentransi di Disable: dalam Scissor
    // bukan-nol penuh, luar selesai sesudahnya.
    script(c,
           {"mutasi(mode=37)", "reentransi-selesai",
            "glScissor[sink](x=1,y=475,w=2,h=3,",
            counts(0, 1, 1, 1), "current=TGT0,"},
           {"asing"},
           "w169 scissor reentransi disable",
           [&](int side) {
               *g_current[side] = g_tgt[side][0];
               g_pre.mutateMode = 37;
               setScissorPayload(0, 0, 0, 0, 0, 0);
               setScissorPayload(1, 0, 1, 2, 2, 3);
               invoke(kScissor, 0, 0);
           });
}

} // namespace wave169

// ------------------------------------------------------------- case
DT_TEST(wave169, w169_rq_target_select,
        "_Z25RQ_Command_rqTargetSelectRPc") {
    using namespace wave169;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runSelect(c);
    saved.restore();
}

DT_TEST(wave169, w169_rq_target_scissor,
        "_Z26RQ_Command_rqTargetScissorRPc") {
    using namespace wave169;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runScissor(c);
    saved.restore();
}
