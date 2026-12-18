// Differential A/B wave 168: audit ulang sisa
// sesudah wave167 menilai ulang kantong
// blanket-label (preseden wave140-167) dan
// jujur -- emu_BindAltRenderTarget() (116, TU
// asal RWMBR/SDK/gl2toes2/EmuRenderTarget.cpp,
// rev source/game/Renderer/EmuRenderTarget.cpp)
// + emu_ShutdownAltRenderTarget() (168, TU asal
// sama, rev sama) = 2 simbol, 284 byte, 2 badan,
// 2 case. HEAD 630334f (wave167), verified
// 12.636/18.265 (69,18%), cases 15.369, ADB
// offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.295 baris / 1.271 nama
// unik / 885.832 byte, semuanya `reversed`;
// sesudah file ini 1.293 / 1.269 / 885.548,
// cases 15.369 -> 15.371. Rekonsiliasi: klaim
// DT_TEST menutup 16.970 baris (12.636 verified
// + 4.334 reversed menunggu lulus perangkat);
// sesudah file ini 16.972 (12.636 + 4.336).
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
// wave39-167; keduanya hanya kandidat wave167,
// tidak pernah ditolak per simbol direct-bl/
// gate): kedua badan adalah daun render-target
// satu TU yang sama, bukan orkestrasi keluarga
// itu, dan berbagi global/sink yang sama
// sehingga satu setup jujur menutup keduanya --
// lebih murah daripada pasangan lintas-TU
// rqTargetSelect/rqTargetScissor (tetap
// kandidat, bukan ditolak). emu_BindAltRender
// Target: RQCaps[12] dibaca sekali (ldrb);
// bukan-nol -> Select(hackTarget, 0) lalu
// Clear(1, {0,0,0,1} di stack, 1.0f, 0)
// (ClearHackTarget ter-inline kedua sisi);
// selalu diakhiri Select(backTarget, 0) dengan
// backTarget dibaca sesudah Clear. Target tidak
// dideref badan ini; hack/back null diteruskan
// apa adanya. emu_ShutdownAltRenderTarget:
// Select(nullptr, 0), lalu enam langkah
// kondisional berurutan hack/back/shadow ->
// Delete + null, contrast/grading/
// shadowResolve -> emu_CustomShaderDelete +
// null; blurShader tidak pernah dibaca/dihapus
// (quirk). Global tiap langkah dibaca tepat
// sebelum sink-nya dan penulisan null sesudah
// sink menimpa mutasi sink atas global yang
// sama. Seluruh kedua badan teramati persis di
// perekam GOT kedua DSO + global RQCaps/hack/
// back/shadow/contrast/grading/blur/resolve
// di-seed in-place per sisi + fabrikasi target/
// shader per sisi (4 target + 5 shader per sisi
// untuk mutasi tukar dan reentransi). Isi
// seberang sink (Select/Clear/Delete/
// CustomShaderDelete sungguhan) tidak diklaim.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix gelombang ini (TERAMATI disasm/dynsym/
// symtab/relokasi libGTASA.so ab39a4ce di
// samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian
// slot ini + kompilasi NDK clang -O2 -fPIC TU
// rev EmuRenderTarget.cpp, badan rev 116/168
// byte urutan sink/global sama persis): orig
// emu_BindAltRenderTarget 0x24F544: x8=[GOT
// 0x84BE58 -> RQCaps 0x896130], ldrb w8,[x8,#12],
// cbz lewati; x8=[GOT 0x851110 -> hackTarget
// 0x891020], x0=[x8], w1=0, bl PLT Select
// (JUMP_SLOT 0x843868 -> 0x266024); warna stack
// dari konstanta 0x70C194 {0,0,0,1}, w0=1,
// x1=sp, s0=1.0f, w2=0, bl PLT Clear (JUMP_SLOT
// 0x845178 -> 0x269840); x8=[GOT 0x84D998 ->
// backTarget 0x891018], x0=[x8], w1=0, bl PLT
// Select. Orig emu_ShutdownAltRenderTarget
// 0x24FE30: x0=0,w1=0, bl PLT Select; hack
// (GOT 0x851110), back (GOT 0x84D998), shadow
// (GOT 0x850D38 -> 0x891028): x0=[global], cbz
// lewati, bl PLT Delete (JUMP_SLOT 0x8467E0 ->
// 0x266250), str xzr,[global]; contrast
// 0x891058, grading 0x891060, shadowResolve
// 0x891070 (adrp langsung, statik _ZL...; blur
// 0x891068 dilewati): pola sama dengan bl PLT
// emu_CustomShaderDelete (JUMP_SLOT 0x83DBB8 ->
// 0x248044). Sink GOT diganti perekam kedua DSO
// (rev dicoba nama rev_ + nama polos, semua slot
// bernama itu dipatch dan dipulihkan sesudah
// case; kode lain pemakai slot tidak jalan
// selama case kecuali kode test sendiri yang
// berbagi slot rev -- perekam bukan-klaim di
// luar klaim; setup gagal eksplisit bila slot/
// global rev hilang, slot GOT data/fungsi orig
// tidak menunjuk target ledger, slot polos
// RQCaps/hack/back/shadow di DSO rev menunjuk
// storage selain rev, storage global tidak
// berbeda semua, atau fn orig bukan base+alamat
// ledger persis). Global orig di-seed in-place
// base+alamat di atas, bukan slotnya yang
// dipatch; rev via revNamedFn rev_RQCaps/
// rev_hackTarget/rev_backTarget/rev_shadowTarget
// + rev__ZL14contrastShader/rev__ZL13grading
// Shader/rev__ZL10blurShader/rev__ZL19shadow
// ResolveShader (statik satu definisi,
// terglobalisasi build); nilai ketujuh global +
// 16 byte RQCaps kedua sisi disimpan dan
// dipulihkan utuh sesudah case. Flag reentransi
// perekam disimpan/dipulihkan di invokeClaim
// agar sink luar sesudah reentransi tetap
// terekam. Asimetri dinyatakan: alamat storage
// global/fabrikasi dan warna stack berbeda antar
// sisi secara inheren, perekam hanya mencatat
// tag fabrikasi + bit/hash ternormalisasi
// persis. Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode pada hitungan yang dinyatakan, pada
// fabrikasi/global klaim yang sedang jalan;
// panggilan kedua memakai fabrikasi yang sama
// tanpa seed ulang): Bind -- 11 backTarget
// ditukar target keempat di Select hack (Select
// akhir membacanya), 12 RQCaps[12] dinolkan di
// Select hack (Clear tetap), 13 hackTarget
// ditukar di Select hack (tidak dibaca ulang),
// 19 byte fabrikasi hack ditukar di Select hack
// (badan tidak menderefnya), 14 backTarget
// dinullkan di Clear (Select akhir null), 15
// warna stack ditukar di Clear (tidak dibaca
// sesudahnya), 18 RQCaps[12]+hackTarget ditukar
// di Select akhir (tidak dibaca sesudahnya), 16
// reentransi Bind di Select hack, 17 reentransi
// di Clear. Shutdown -- 21 hackTarget ditukar
// di Select awal (Delete membaca nilai baru),
// 22 contrastShader dinullkan di Select awal
// (dilewati), 32 blurShader ditukar di Select
// awal (tetap tak terdelete), 23 backTarget
// ditukar di Delete hack, 24 backTarget
// dinullkan di Delete hack (dilewati), 25
// hackTarget ditukar di Delete hack (ditulis
// null sesudah sink), 33 shadowTarget ditukar
// di Delete back, 28 contrastShader dinullkan
// di Delete shadow, 26 gradingShader ditukar di
// ShaderDelete contrast, 27 contrastShader
// ditukar di ShaderDelete contrast (ditulis
// null sesudah sink), 29 reentransi Shutdown di
// Select awal, 30 reentransi di Delete hack
// (dalam menghapus hack yang sama lagi), 31
// reentransi di ShaderDelete contrast (dalam
// menghapus contrast yang sama lagi). Jadwal/
// reload lain tidak diskrip.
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
// hindari wave39-167 utuh (CCheat selain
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
// Target wave167 + Bind/Shutdown ini, Interior
// Shop/BreakObject selain BreakablePluginAttach
// wave158 + Destructor wave160/clouds/fluff
// selain badan daun Shutdown wave152, Rs*/
// skeleton, baintogl/basprigl, RQES2Texture/
// Shader selain badan daun rqTargetDelete wave167 +
// kandidat rqTargetSelect/rqTargetScissor di
// bawah, CGlass/C3dMarkers/CMirrors selain badan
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
// kantong wave92-167 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.293
// ala wave92/111/114/117-168; CStreaming::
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
// diambil gelombang ini karena pasangan satu-TU
// di atas lebih murah): RQ_Command_
// rqTargetSelect 168, RQ_Command_rqTargetScissor
// 176. Simbol besar berikut tetap keluarga
// hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: isi seberang sink tidak diklaim
// (perekam menggantikannya; sink sungguhan
// termasuk pembebasan Delete/CustomShaderDelete
// atas fabrikasi statis yang perekam sengaja
// tidak lakukan), sink memutasi slot GOT itu
// sendiri, RQCaps selain byte 12 tidak dibaca
// kedua badan (di-seed pola + hash saja),
// slot GOT/global rev di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w168_emu_bind_alt_render_target
//     _Z23emu_BindAltRenderTargetv 0x24F544
//   w168_emu_shutdown_alt_render_target
//     _Z27emu_ShutdownAltRenderTargetv 0x24FE30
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

namespace wave168 {

constexpr size_t kTgtSize = 0x40;
constexpr size_t kShSize = 0x20;
enum Claim { kBind = 0, kShutdown = 1 };
enum Global {
    kHack = 0,
    kBack = 1,
    kShadow = 2,
    kContrast = 3,
    kGrading = 4,
    kBlur = 5,
    kResolve = 6,
    kNumGlobals = 7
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
alignas(8) static unsigned char g_sh[2][5][kShSize];
void** g_global[2][kNumGlobals] = {};
unsigned char* g_caps[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kBind;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_selectCount = 0, g_clearCount = 0, g_deleteCount = 0,
    g_shaderCount = 0;

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    for (int i = 0; i < 4; ++i)
        fillPattern(g_tgt[side][i], kTgtSize, 71 + i);
    for (int i = 0; i < 5; ++i)
        fillPattern(g_sh[side][i], kShSize, 83 + i);
    for (int i = 0; i < 16; ++i)
        g_caps[side][i] = (unsigned char)((i * 7 + 3) & 0xFF);
    g_caps[side][12] = 1;
    *g_global[side][kHack] = g_tgt[side][0];
    *g_global[side][kBack] = g_tgt[side][1];
    *g_global[side][kShadow] = g_tgt[side][2];
    *g_global[side][kContrast] = g_sh[side][0];
    *g_global[side][kGrading] = g_sh[side][1];
    *g_global[side][kBlur] = g_sh[side][2];
    *g_global[side][kResolve] = g_sh[side][3];
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < 4; ++i)
        if (q == g_tgt[g_side][i]) return "TGT" + num(i);
    for (int i = 0; i < 5; ++i)
        if (q == g_sh[g_side][i]) return "SH" + num(i);
    return "asing";
}
std::string snap() {
    static const char* names[kNumGlobals] = {
        "hack", "back", "shadow", "contrast",
        "grading", "blur", "resolve"};
    std::string s = "caps12=" + num(g_caps[g_side][12]) +
                    ",capsHash=" +
                    hashBytes(g_caps[g_side], 16);
    for (int i = 0; i < kNumGlobals; ++i)
        s += "," + std::string(names[i]) + "=" +
             ptrTag(*g_global[g_side][i]);
    for (int i = 0; i < 4; ++i)
        s += ",tgtHash" + num(i) + "=" +
             hashBytes(g_tgt[g_side][i], kTgtSize);
    for (int i = 0; i < 5; ++i)
        s += ",shHash" + num(i) + "=" +
             hashBytes(g_sh[g_side][i], kShSize);
    return s;
}
void dumpState() {
    out("state select=" + num(g_selectCount) +
        " clear=" + num(g_clearCount) +
        " delete=" + num(g_deleteCount) +
        " shader=" + num(g_shaderCount) + " " + snap());
}
void invokeClaim() {
    // Flag disimpan/dipulihkan: sink luar sesudah
    // reentransi tetap terekam.
    bool saved = g_inClaim;
    g_inClaim = true;
    using Fn = void (*)();
    reinterpret_cast<Fn>(g_claimFn[g_curClaim][g_side])();
    g_inClaim = saved;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-19 + 21-33. Mode hanya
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
    case 23:
        *g_global[g_side][kBack] = g_tgt[g_side][3];
        break;
    case 12:
    case 18:
        g_caps[g_side][12] = 0;
        if (mode == 18) *g_global[g_side][kHack] = nullptr;
        break;
    case 13:
    case 21:
    case 25:
        *g_global[g_side][kHack] = g_tgt[g_side][3];
        break;
    case 14:
    case 24:
        *g_global[g_side][kBack] = nullptr;
        break;
    case 19: g_tgt[g_side][0][0x10] ^= 0xFF; break;
    case 22:
    case 28:
        *g_global[g_side][kContrast] = nullptr;
        break;
    case 26:
        *g_global[g_side][kGrading] = g_sh[g_side][4];
        break;
    case 27:
        *g_global[g_side][kContrast] = g_sh[g_side][4];
        break;
    case 32:
        *g_global[g_side][kBlur] = g_sh[g_side][4];
        break;
    case 33:
        *g_global[g_side][kShadow] = g_tgt[g_side][3];
        break;
    case 16:
    case 17:
    case 29:
    case 30:
    case 31:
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

void rec_Select(void* target, int force) {
    if (!recActive()) return;
    ++g_selectCount;
    g_inRecorder = true;
    out("Select[sink](target=" + ptrTag(target) +
        ",force=" + num(force) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_selectCount == 1)
        tryMutate({11, 12, 13, 16, 19, 21, 22, 29, 32});
    if (g_selectCount == 2) tryMutate({18});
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
    if (g_clearCount == 1) tryMutate({14, 17});
}
void rec_Delete(void* target) {
    if (!recActive()) return;
    ++g_deleteCount;
    g_inRecorder = true;
    out("Delete[sink](target=" + ptrTag(target) + "," +
        snap() + ")");
    g_inRecorder = false;
    if (g_deleteCount == 1) tryMutate({23, 24, 25, 30});
    if (g_deleteCount == 2) tryMutate({33});
    if (g_deleteCount == 3) tryMutate({28});
}
void rec_ShaderDelete(void* shader) {
    if (!recActive()) return;
    ++g_shaderCount;
    g_inRecorder = true;
    out("ShaderDelete[sink](shader=" + ptrTag(shader) +
        "," + snap() + ")");
    g_inRecorder = false;
    if (g_shaderCount == 1) tryMutate({26, 27, 31});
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
        "_Z23emu_BindAltRenderTargetv",
        "_Z27emu_ShutdownAltRenderTargetv"};
    const uintptr_t addr[2] = {0x24F544u, 0x24FE30u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w168 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w168 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat ledger/
    // symtab, rev rev_<nama> (shader statik
    // rev__ZL... terglobalisasi build, satu
    // definisi); slot GOT data orig harus menunjuk
    // storage itu sebelum di-seed.
    const uintptr_t globalAddr[kNumGlobals] = {
        0x891020u, 0x891018u, 0x891028u, 0x891058u,
        0x891060u, 0x891068u, 0x891070u};
    const char* revGlobalName[kNumGlobals] = {
        "rev_hackTarget", "rev_backTarget",
        "rev_shadowTarget", "rev__ZL14contrastShader",
        "rev__ZL13gradingShader", "rev__ZL10blurShader",
        "rev__ZL19shadowResolveShader"};
    for (int i = 0; i < kNumGlobals; ++i) {
        g_global[0][i] =
            reinterpret_cast<void**>(base + globalAddr[i]);
        g_global[1][i] = reinterpret_cast<void**>(
            c.revNamedFn(revGlobalName[i]));
        if (!g_global[1][i]) ok = false;
    }
    g_caps[0] =
        reinterpret_cast<unsigned char*>(base + 0x896130u);
    g_caps[1] = reinterpret_cast<unsigned char*>(
        c.revNamedFn("rev_RQCaps"));
    if (!g_caps[1]) ok = false;
    // Storage ketujuh global + RQCaps berbeda
    // semua per sisi (seed satu tidak menimpa lain).
    for (int side = 0; side < 2 && ok; ++side) {
        for (int i = 0; i < kNumGlobals; ++i) {
            if (reinterpret_cast<void*>(g_global[side][i]) ==
                reinterpret_cast<void*>(g_caps[side]))
                ok = false;
            for (int j = i + 1; j < kNumGlobals; ++j)
                if (g_global[side][i] == g_global[side][j])
                    ok = false;
        }
    }
    ok = ok &&
         *reinterpret_cast<void**>(base + 0x84BE58u) ==
             reinterpret_cast<void*>(g_caps[0]) &&
         *reinterpret_cast<void**>(base + 0x851110u) ==
             reinterpret_cast<void*>(g_global[0][kHack]) &&
         *reinterpret_cast<void**>(base + 0x84D998u) ==
             reinterpret_cast<void*>(g_global[0][kBack]) &&
         *reinterpret_cast<void**>(base + 0x850D38u) ==
             reinterpret_cast<void*>(g_global[0][kShadow]);
    c.check(ok, "w168 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    // Slot GOT fungsi orig menunjuk target ledger
    // persis sebelum dipatch perekam.
    ok = *reinterpret_cast<void**>(base + 0x843868u) ==
             reinterpret_cast<void*>(base + 0x266024u) &&
         *reinterpret_cast<void**>(base + 0x845178u) ==
             reinterpret_cast<void*>(base + 0x269840u) &&
         *reinterpret_cast<void**>(base + 0x8467E0u) ==
             reinterpret_cast<void*>(base + 0x266250u) &&
         *reinterpret_cast<void**>(base + 0x83DBB8u) ==
             reinterpret_cast<void*>(base + 0x248044u);
    c.check(ok, "w168 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    // Slot GOT data RQCaps/hack/back/shadow: orig
    // nama polos semua menunjuk storage orig; rev
    // nama rev_ ada dan semua menunjuk storage rev,
    // nama polos di DSO rev (bila ada) wajib
    // menunjuk storage rev juga -- selain itu badan
    // rev bisa membaca global orig, setup gagal
    // eksplisit. Shader statik diakses adrp
    // langsung kedua sisi, tanpa slot GOT.
    {
        const char* dataName[4] = {"RQCaps", "hackTarget",
                                   "backTarget",
                                   "shadowTarget"};
        void* storage[2][4] = {
            {reinterpret_cast<void*>(g_caps[0]),
             reinterpret_cast<void*>(g_global[0][kHack]),
             reinterpret_cast<void*>(g_global[0][kBack]),
             reinterpret_cast<void*>(g_global[0][kShadow])},
            {reinterpret_cast<void*>(g_caps[1]),
             reinterpret_cast<void*>(g_global[1][kHack]),
             reinterpret_cast<void*>(g_global[1][kBack]),
             reinterpret_cast<void*>(g_global[1][kShadow])}};
        for (int i = 0; i < 4; ++i) {
            int foundOrig = 0, foundRev = 0;
            for (void** slot :
                 findGotSlots(g_claimFn[0][0], dataName[i])) {
                ++foundOrig;
                if (*slot != storage[0][i]) ok = false;
            }
            const std::string revName =
                std::string("rev_") + dataName[i];
            for (void** slot : findGotSlots(g_claimFn[0][1],
                                            revName.c_str())) {
                ++foundRev;
                if (*slot != storage[1][i]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[0][1], dataName[i])) {
                if (*slot != storage[1][i]) ok = false;
            }
            if (foundOrig < 1 || foundRev < 1) ok = false;
        }
    }
    c.check(ok, "w168 slot GOT data global kedua DSO");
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
    requireSink({"_ZN14RQRenderTarget6SelectEPS_b"},
                reinterpret_cast<void*>(&rec_Select),
                "w168 slot GOT Select");
    requireSink({"_ZN14RQRenderTarget5ClearEjPffi"},
                reinterpret_cast<void*>(&rec_Clear),
                "w168 slot GOT Clear");
    requireSink({"_ZN14RQRenderTarget6DeleteEPS_"},
                reinterpret_cast<void*>(&rec_Delete),
                "w168 slot GOT Delete");
    requireSink({"_Z22emu_CustomShaderDeletePv"},
                reinterpret_cast<void*>(&rec_ShaderDelete),
                "w168 slot GOT CustomShaderDelete");
    c.check(ok, "w168 GOT patch wave168");
    return ok;
}

struct SavedGlobals {
    void* vals[2][kNumGlobals];
    unsigned char caps[2][16];
    void save() {
        for (int side = 0; side < 2; ++side) {
            for (int i = 0; i < kNumGlobals; ++i)
                vals[side][i] = *g_global[side][i];
            std::memcpy(caps[side], g_caps[side], 16);
        }
    }
    void restore() {
        for (int side = 0; side < 2; ++side) {
            for (int i = 0; i < kNumGlobals; ++i)
                *g_global[side][i] = vals[side][i];
            std::memcpy(g_caps[side], caps[side], 16);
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
        g_selectCount = g_clearCount = g_deleteCount =
            g_shaderCount = 0;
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

void runBind(dt::Ctx& c) {
    g_curClaim = kBind;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int sel, int clr) {
        return "state select=" + num(sel) +
               " clear=" + num(clr) +
               " delete=0 shader=0 ";
    };
    // Dasar dua kali caps[12]=1: Select(hack,0),
    // Clear(1,{0,0,0,1},1,0), Select(back,0).
    script(c,
           {"Select[sink](target=TGT0,force=0,",
            "Clear[sink](flags=1,color=00000000/00000000/"
            "00000000/3f800000,depth=3f800000,stencil=0,",
            "Select[sink](target=TGT1,force=0,",
            counts(4, 2), "caps12=1,", "hack=TGT0,",
            "back=TGT1,", "blur=SH2,"},
           {"asing", "Delete[sink]", "ShaderDelete[sink]"},
           "w168 bind dasar",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    // caps[12]=0: hack/Clear dilewati, hanya
    // Select(back,0).
    script(c,
           {"Select[sink](target=TGT1,force=0,",
            counts(1, 0), "caps12=0,"},
           {"Clear[sink]", "Select[sink](target=TGT0",
            "asing"},
           "w168 bind caps nol",
           [&](int side) {
               g_caps[side][12] = 0;
               invoke(side);
           });
    // Byte caps[12] bukan-nol lain (2 lalu 0x80):
    // jalur hack tetap diambil (ldrb + cbz).
    script(c,
           {"Select[sink](target=TGT0,force=0,",
            counts(4, 2), "caps12=128,"},
           {"asing"},
           "w168 bind caps bukan-nol",
           [&](int side) {
               g_caps[side][12] = 2;
               invoke(side);
               g_caps[side][12] = 0x80;
               invoke(side);
           });
    // hack null caps=1 diteruskan apa adanya +
    // Clear tetap; lalu back null caps=0.
    script(c,
           {"Select[sink](target=NULL,force=0,",
            "Clear[sink](flags=1,",
            counts(3, 1), "hack=NULL,", "back=NULL,",
            "caps12=0,"},
           {"asing"},
           "w168 bind target null",
           [&](int side) {
               *g_global[side][kHack] = nullptr;
               invoke(side);
               g_caps[side][12] = 0;
               *g_global[side][kBack] = nullptr;
               invoke(side);
           });
    // Mutasi 11 back ditukar di Select hack:
    // Select akhir TGT3 (back dibaca sesudah
    // Clear). Mutasi 14 back dinullkan di Clear.
    script(c,
           {"mutasi(mode=11)",
            "Select[sink](target=TGT3,force=0,",
            counts(2, 1), "back=TGT3,"},
           {"asing"},
           "w168 bind mutasi 11",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=14)",
            "Select[sink](target=NULL,force=0,",
            counts(2, 1), "back=NULL,"},
           {"asing"},
           "w168 bind mutasi 14",
           [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
    // Mutasi 12 caps[12] dinolkan di Select hack:
    // Clear tetap jalan (caps dibaca sekali di
    // awal). Mutasi 13 hack ditukar di Select
    // hack: tidak dibaca ulang.
    script(c,
           {"mutasi(mode=12)", "Clear[sink](flags=1,",
            counts(2, 1), "caps12=0,"},
           {"asing"},
           "w168 bind mutasi 12",
           [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=13)", counts(2, 1),
            "hack=TGT3,"},
           {"Select[sink](target=TGT3", "asing"},
           "w168 bind mutasi 13",
           [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    // Mutasi 19 byte fabrikasi hack ditukar di
    // Select hack: badan tidak menderef target.
    // Mutasi 15 warna stack ditukar di Clear:
    // tidak dibaca sesudahnya.
    script(c,
           {"mutasi(mode=19)", counts(2, 1),
            "hack=TGT0,"},
           {"asing"},
           "w168 bind mutasi 19",
           [&](int side) {
               g_pre.mutateMode = 19;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=15)", counts(2, 1),
            "back=TGT1,"},
           {"color=deadbeef", "asing"},
           "w168 bind mutasi 15",
           [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    // Mutasi 18 caps/hack ditukar di Select akhir:
    // tidak dibaca sesudahnya.
    script(c,
           {"mutasi(mode=18)", counts(2, 1),
            "caps12=0,", "hack=NULL,"},
           {"asing"},
           "w168 bind mutasi 18",
           [&](int side) {
               g_pre.mutateMode = 18;
               invoke(side);
           });
    // Reentransi di Select hack / Clear: bersarang
    // Bind penuh, luar lanjut; total select4
    // clear2 kedua mode.
    for (int mode : {16, 17}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai", counts(4, 2),
                "hack=TGT0,", "back=TGT1,"},
               {"asing"},
               mode == 16 ? "w168 bind reentransi select"
                          : "w168 bind reentransi clear",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
}

void runShutdown(dt::Ctx& c) {
    g_curClaim = kShutdown;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int sel, int del, int sh) {
        return "state select=" + num(sel) +
               " clear=0 delete=" + num(del) +
               " shader=" + num(sh) + " ";
    };
    // Dasar + panggilan kedua: Select(NULL,0),
    // Delete hack/back/shadow, ShaderDelete
    // contrast/grading/resolve, blur dilewati
    // (quirk); kedua hanya Select lagi.
    script(c,
           {"Select[sink](target=NULL,force=0,",
            "Delete[sink](target=TGT0,",
            "Delete[sink](target=TGT1,",
            "Delete[sink](target=TGT2,",
            "ShaderDelete[sink](shader=SH0,",
            "ShaderDelete[sink](shader=SH1,",
            "ShaderDelete[sink](shader=SH3,",
            counts(2, 3, 3), "hack=NULL,", "back=NULL,",
            "shadow=NULL,", "contrast=NULL,",
            "grading=NULL,", "blur=SH2,", "resolve=NULL,"},
           {"ShaderDelete[sink](shader=SH2", "Clear[sink]",
            "asing"},
           "w168 shutdown dasar",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Semua null kecuali blur: hanya Select.
    script(c,
           {"Select[sink](target=NULL,force=0,",
            counts(1, 0, 0), "blur=SH2,"},
           {"Delete[sink]", "ShaderDelete[sink]", "asing"},
           "w168 shutdown semua null",
           [&](int side) {
               for (int i = 0; i < kNumGlobals; ++i)
                   if (i != kBlur)
                       *g_global[side][i] = nullptr;
               invoke(side);
           });
    // Pola campuran A: hack/shadow/contrast null.
    // Pola B: back/grading/resolve/blur null.
    script(c,
           {"Delete[sink](target=TGT1,",
            "ShaderDelete[sink](shader=SH1,",
            "ShaderDelete[sink](shader=SH3,",
            counts(1, 1, 2), "blur=SH2,"},
           {"Delete[sink](target=TGT0",
            "Delete[sink](target=TGT2",
            "ShaderDelete[sink](shader=SH0", "asing"},
           "w168 shutdown campuran a",
           [&](int side) {
               *g_global[side][kHack] = nullptr;
               *g_global[side][kShadow] = nullptr;
               *g_global[side][kContrast] = nullptr;
               invoke(side);
           });
    script(c,
           {"Delete[sink](target=TGT0,",
            "Delete[sink](target=TGT2,",
            "ShaderDelete[sink](shader=SH0,",
            counts(1, 2, 1), "blur=NULL,"},
           {"Delete[sink](target=TGT1",
            "ShaderDelete[sink](shader=SH1",
            "ShaderDelete[sink](shader=SH3", "asing"},
           "w168 shutdown campuran b",
           [&](int side) {
               *g_global[side][kBack] = nullptr;
               *g_global[side][kGrading] = nullptr;
               *g_global[side][kResolve] = nullptr;
               *g_global[side][kBlur] = nullptr;
               invoke(side);
           });
    // Mutasi 21 hack ditukar di Select awal:
    // Delete(TGT3). Mutasi 22 contrast dinullkan
    // di Select: dilewati. Mutasi 32 blur ditukar
    // di Select: tetap tak terdelete.
    script(c,
           {"mutasi(mode=21)",
            "Delete[sink](target=TGT3,", counts(1, 3, 3),
            "hack=NULL,"},
           {"Delete[sink](target=TGT0", "asing"},
           "w168 shutdown mutasi 21",
           [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=22)", counts(1, 3, 2),
            "contrast=NULL,"},
           {"ShaderDelete[sink](shader=SH0", "asing"},
           "w168 shutdown mutasi 22",
           [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=32)", counts(1, 3, 3),
            "blur=SH4,"},
           {"ShaderDelete[sink](shader=SH4",
            "ShaderDelete[sink](shader=SH2", "asing"},
           "w168 shutdown mutasi 32",
           [&](int side) {
               g_pre.mutateMode = 32;
               invoke(side);
           });
    // Mutasi 23 back ditukar di Delete hack;
    // 24 back dinullkan di Delete hack (dilewati,
    // shadow tetap); 33 shadow ditukar di Delete
    // back; 28 contrast dinullkan di Delete
    // shadow.
    script(c,
           {"mutasi(mode=23)",
            "Delete[sink](target=TGT3,", counts(1, 3, 3)},
           {"Delete[sink](target=TGT1", "asing"},
           "w168 shutdown mutasi 23",
           [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=24)",
            "Delete[sink](target=TGT2,", counts(1, 2, 3),
            "back=NULL,"},
           {"Delete[sink](target=TGT1", "asing"},
           "w168 shutdown mutasi 24",
           [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=33)",
            "Delete[sink](target=TGT3,", counts(1, 3, 3),
            "shadow=NULL,"},
           {"Delete[sink](target=TGT2", "asing"},
           "w168 shutdown mutasi 33",
           [&](int side) {
               g_pre.mutateMode = 33;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=28)", counts(1, 3, 2),
            "contrast=NULL,"},
           {"ShaderDelete[sink](shader=SH0", "asing"},
           "w168 shutdown mutasi 28",
           [&](int side) {
               g_pre.mutateMode = 28;
               invoke(side);
           });
    // Mutasi 25 hack ditukar di Delete hack:
    // penulisan NULL sesudah sink menimpanya.
    // Mutasi 27 sama untuk contrast di
    // ShaderDelete-nya. Mutasi 26 grading ditukar
    // di ShaderDelete contrast: SH4 terdelete.
    script(c,
           {"mutasi(mode=25)", counts(1, 3, 3),
            "hack=NULL,"},
           {"Delete[sink](target=TGT3", "asing"},
           "w168 shutdown mutasi 25",
           [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=27)", counts(1, 3, 3),
            "contrast=NULL,"},
           {"ShaderDelete[sink](shader=SH4", "asing"},
           "w168 shutdown mutasi 27",
           [&](int side) {
               g_pre.mutateMode = 27;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=26)",
            "ShaderDelete[sink](shader=SH4,",
            counts(1, 3, 3), "grading=NULL,"},
           {"ShaderDelete[sink](shader=SH1", "asing"},
           "w168 shutdown mutasi 26",
           [&](int side) {
               g_pre.mutateMode = 26;
               invoke(side);
           });
    // Reentransi Shutdown di Select awal (dalam
    // menghapus semua, luar melewati semua), di
    // Delete hack (dalam menghapus hack lagi +
    // sisanya), di ShaderDelete contrast (dalam
    // menghapus contrast lagi + grading/resolve).
    script(c,
           {"mutasi(mode=29)", "reentransi-selesai",
            counts(2, 3, 3), "blur=SH2,", "hack=NULL,"},
           {"asing"},
           "w168 shutdown reentransi select",
           [&](int side) {
               g_pre.mutateMode = 29;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=30)", "reentransi-selesai",
            counts(2, 4, 3), "blur=SH2,", "hack=NULL,"},
           {"asing"},
           "w168 shutdown reentransi delete",
           [&](int side) {
               g_pre.mutateMode = 30;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=31)", "reentransi-selesai",
            counts(2, 3, 4), "blur=SH2,",
            "contrast=NULL,"},
           {"asing"},
           "w168 shutdown reentransi shader",
           [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side);
           });
}

} // namespace wave168

// ------------------------------------------------------------- case
DT_TEST(wave168, w168_emu_bind_alt_render_target,
        "_Z23emu_BindAltRenderTargetv") {
    using namespace wave168;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runBind(c);
    saved.restore();
}

DT_TEST(wave168, w168_emu_shutdown_alt_render_target,
        "_Z27emu_ShutdownAltRenderTargetv") {
    using namespace wave168;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runShutdown(c);
    saved.restore();
}
