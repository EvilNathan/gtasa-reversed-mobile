// Differential A/B wave 159: audit ulang sisa
// sesudah wave158 menilai ulang kantong
// blanket-label (preseden wave140-158) dan
// jujur -- CAEStreamingChannel::Pause (156, TU
// asal Audio/AEStreamingChannel.cpp, rev source/
// game/Audio/AEStreamingChannel.cpp) + CFire::
// CreateFxSysForStrength (160, TU asal Core/
// Fire.cpp, rev source/game/Core/Fire.cpp) = 2
// simbol, 316 byte, 2 badan, 2 case. HEAD
// 73297ca (wave158), verified 12.636/18.265
// (69,18%), cases 15.351, ADB offline saat
// ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.313 baris / 1.289 nama
// unik / 888.404 byte, semuanya `reversed`;
// sesudah file ini 1.311 / 1.287 / 888.088,
// cases 15.351 -> 15.353. Rekonsiliasi: klaim
// DT_TEST menutup 16.952 baris (12.636 verified
// + 4.316 reversed menunggu lulus perangkat);
// sesudah file ini 16.954 (12.636 + 4.318).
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
// blanket CAEStreamingChannel/AEStream dan
// Fire di daftar hindari wave39-158; Pause hanya
// pernah disebut wave64 sebagai keluarga AEStream
// dan wave157-158 sebagai kandidat PLT-only,
// CreateFxSysForStrength hanya kandidat wave157-
// 158 -- tidak pernah ditolak per simbol
// direct-bl/gate): badan Pause bukan orkestrasi
// streaming -- tepat 4 sink PLT: oalSource
// (this+0x8) null -> ret; IsBufferPlaying(this)
// hasil & 0xFF nol -> ret; RequestFade(
// AESmoothFadeThread, oalSource DIMUAT ULANG
// sesudah IsBufferPlaying, -100.0f, 0x23, true)
// bit0 hasil menyala -> lompat store status;
// selain itu oalSource DIMUAT ULANG lagi, type
// (src+0x10) == 2 -> UnqueueBuffers(src),
// alSourceStop(sourceId src+0xC DIMUAT sesudah
// UnqueueBuffers), posOffset src+0x30 = 0,
// curState src+0x38 = 0x1014, wasStopped
// src+0x3C = 1 (store ke src yang di-cache,
// bukan muat ulang this+0x8); m_trackStatus
// this+0x24058 = -7 di semua jalur yang lolos
// gate. Badan CreateFxSysForStrength bukan
// orkestrasi Fire -- tepat 3 sink PLT: fx
// (fire+0x30) non-null -> Kill(fx) lalu store
// null SESUDAH Kill kembali; strength
// (fire+0x24) DIMUAT SESUDAH Kill, nama rodata
// "fire_large" (> 2) / "fire_med" (> 1) / "fire"
// (selain itu, termasuk NaN), CreateFxSystem(
// g_fxMan, nama, pos, matrix, 1) hasil disimpan
// fire+0x30, non-null -> tail PLT Play(hasil).
// Seluruh kedua badan teramati persis di perekam
// GOT kedua DSO + fabrikasi per sisi; global
// AESmoothFadeThread/g_fxMan hanya diteruskan
// alamatnya sebagai argumen this sink, tidak
// pernah di-deref badan, jadi tidak di-seed --
// identitasnya dibuktikan slot GOT data kedua
// DSO menunjuk storage global per sisi (orig
// base+alamat ledger, rev rev_AESmoothFadeThread
// / rev_g_fxMan). Isi seberang sink
// (IsBufferPlaying/RequestFade/UnqueueBuffers/
// alSourceStop/Kill/CreateFxSystem/Play
// sungguhan, termasuk hasil kembali preset
// perekam yang diabaikan badan) tidak diklaim.
// Byte fabrikasi di luar field tidak disentuh
// badan (sentinel + hash fabrikasi di oracle;
// channel fabrikasi utuh 0x24090 byte sesuai
// VALIDATE_SIZE rev, fire 0x38). Tanpa cek null
// this/fire (crash -- tidak diskrip); oalSource
// ditukar null di IsBufferPlaying diskrip hanya
// dengan RequestFade bit0 menyala (jalur stop
// akan deref null -- tidak diskrip), begitu pula
// RequestFade menukar oalSource null + bit0 mati
// tidak diskrip.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev:
// badan rev Pause 0x98 byte, CreateFxSysFor
// Strength 0xA0 byte, setara modulo frame):
// orig Pause 0x4868B8: ldr x8,[x19,#8] cbz ret,
// bl PLT IsBufferPlaying (JUMP_SLOT), and
// w8,w0,#0xff cbz ret, x0=[GOT 0x84CF08 ->
// AESmoothFadeThread 0xBAA3D8], x1=[x19,#8]
// muat ulang, s0=[rodata 0x73AB6C] = -100.0f,
// w2=0x23 w3=1, bl PLT RequestFade, tbnz w0,#0
// ke store status; x20=[x19,#8] muat ulang,
// w8=[x20,#0x10] cmp 2 b.ne, bl PLT
// UnqueueBuffers, w0=[x20,#0xC], bl PLT
// alSourceStop, str wzr,[x20,#0x30], str
// 0x1014,[x20,#0x38], strb 1,[x20,#0x3C]; str
// -7,[x19+0x24058], ret. Orig CreateFxSysFor
// Strength 0x4D4840: x0=[x19,#0x30] cbz, bl PLT
// FxSystem_c::Kill, str xzr,[x19,#0x30]; s0=
// [x19,#0x24] sesudah Kill, x0=[GOT 0x84C078 ->
// g_fxMan 0xA06380], string rodata 0x7447C0
// "fire_med" / 0x7447C9 "fire_large" / 0x746C00
// "fire" dipilih fcmp+csel (>2 large, >1 med,
// selain itu fire, NaN fire), x2=pos x3=matrix
// w4=1, bl PLT FxManager_c::CreateFxSystem, str
// x0,[x19,#0x30], cbz ret, tail b PLT
// FxSystem_c::Play. Rev Pause memakai tst
// w0,#0xff + tbnz w0,#0 yang sama; rev
// CreateFxSysForStrength fcmp/csel gt dua kali
// dengan string .rodata.str1.1 yang sama persis
// isinya. Tanpa divergensi terbukti, tanpa fix
// source gelombang ini. Sink GOT diganti perekam
// kedua DSO (rev dicoba nama rev_ + nama polos,
// semua slot bernama itu dipatch dan dipulihkan
// sesudah case; kode lain pemakai slot tidak
// jalan selama case kecuali kode test sendiri
// yang berbagi slot rev -- perekam bukan-klaim
// mengembalikan preset skrip, di luar klaim;
// setup gagal eksplisit bila slot/global rev
// hilang, slot GOT data kedua DSO tidak menunjuk
// storage global per sisi, atau fn orig bukan
// base+alamat ledger persis). Asimetri
// dinyatakan: alamat storage global dan
// fabrikasi berbeda antar sisi secara inheren,
// perekam hanya mencatat tag fabrikasi/global +
// isi/hash persis (nama fx dibaca isinya dari
// rodata per sisi). Oracle log+state persis +
// model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Pause 11 oalSource
// ditukar SRC1 di IsBufferPlaying (RequestFade
// + stop SRC1), 12 oalSource ditukar null di
// IsBufferPlaying dengan fade bit0 menyala
// (RequestFade null, status -7), 13 reentransi
// Pause di IsBufferPlaying, 14 m_trackStatus
// ditukar 555 di IsBufferPlaying yang mengembalikan
// 0 (tanpa store, 555 bertahan), 21 oalSource
// ditukar SRC1 di RequestFade bit0 mati (stop
// muat ulang SRC1), 22 oalSource ditukar SRC1 di
// RequestFade bit0 menyala (tanpa stop), 23
// reentransi di RequestFade, 24 m_trackStatus
// ditukar 555 di RequestFade (ditimpa -7), 31
// sourceId SRC0 ditukar di UnqueueBuffers
// (alSourceStop melihatnya), 32 oalSource
// ditukar SRC1 di UnqueueBuffers (store tetap ke
// SRC0 yang di-cache), 33 reentransi di
// UnqueueBuffers, 41 field stop SRC0 ditukar di
// alSourceStop (ditimpa store sesudahnya, byte
// lain bertahan di hash), 42 oalSource ditukar
// SRC1 + m_trackStatus 555 di alSourceStop
// (status ditimpa -7), 43 reentransi di
// alSourceStop. Fire 111 fx ditukar FXNEW1 di
// Kill (ditimpa store null, terlihat di field
// saat CreateFxSystem), 112 strength ditukar
// 2.5 di Kill (nama fire_large), 113 reentransi
// CreateFxSysForStrength di Kill, 114 byte
// pos/matrix ditukar di Kill (hash), 121
// strength ditukar di CreateFxSystem (nama sudah
// dipilih, hash akhir), 122 fx ditukar FXNEW1
// di CreateFxSystem (ditimpa store hasil), 123
// reentransi di CreateFxSystem, 131 fx ditukar
// FXNEW1 di Play (bertahan, tanpa store
// sesudahnya), 132 reentransi di Play, 133
// strength + byte pos ditukar di Play.
// Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// CWorld::SetWorldOnFire 140 (direct bl
// TestSphereAgainstWorld 0x50FC18 se-TU, bukan
// PLT -- ditolak per simbol wave159, alasan
// baru TERAMATI disasm gelombang ini), CGlass::
// WindowRespondsToExplosion 144 (tail b direct
// WindowRespondsToCollision se-TU, ditolak
// wave157 per simbol), RenderQueue::Initialize
// 144 (direct-bl ctor RenderQueue se-TU, ditolak
// wave156 per simbol), CdStreamOpen 148 (mahal
// loop/OOB) / CdStreamRemoveImages 172 /
// CdStreamShutdown 172 / CdStreamRead 200
// (CdStream sisa mahal), CPlayerInfo Clear 260 /
// StreamParachuteWeapon 296 / Save 332 /
// EvaluateCarPosition 296 (CPlayerInfo sisa),
// CPlayerSkin::Shutdown 16 (forwarding gate),
// Pump_SwapBuffers 88 + SetupRoadsignAtomic 84
// (direct-bl, ditolak wave154 per simbol),
// CSkidmarks::Shutdown 40, CGlass::Update 64,
// CWaterLevel::HandleBeachToysStuff 72,
// emu_DropAltRenderTarget 76, RQ_Command_rqCleanup
// 108, OALSource::Pause 36, RasterCreatePostEffects
// 40, CCollision::SortOutCollisionAfterLoad 48,
// CPlantMgr::_ColEntityCache_Remove 48,
// CShopping::FindSectionInSection 68,
// CStreaming::LoadZoneVehicle 60 /
// LoadSceneCollision 64 / GetDiscInDrive 148,
// HDSkipInputData 16 (forwarding gate),
// jpeg controller finish_input_pass 20 s.d.
// read_restart_marker 188, CRenderer::
// RenderFadingInUnderwaterEntities 24 /
// RenderFadingInEntities 60, CWaterLevel::
// ChangeWaterConfiguration 32, Java_..._
// NativeNotifyNetworkChange 56, CEntity::
// UpdateRpHAnim 80 / PreRenderForGlassWindow 84
// (metode state Entity lain, ditolak wave145),
// CWaterLevel::Shutdown 96, SetIfInteriorIplIs
// Required 108, CProjectileInfo::RemoveNotAdd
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
// CEntity::SetModelIndex 52,
// RxRenderStateVectorGetDefaultRenderStateVector
// 104, _rwGLHandleBlend 248,
// ClumpCollisionStreamRead 272, android_sigaction
// 124, ES2RQShaderBinding::Setup 44, VerifyContext
// 164 / ReleaseContext 292, CShadows::
// SetRenderModeForShadowType 148 / SetTargetCoords
// 156 / ClumpAtomicGtaStreamRead 268 (ditolak
// wave145 tanpa alasan baru),
// CDecisionMakerTypes::LoadEventIndices 288 /
// WorldSectorRender 304 (ditolak wave144 tanpa
// alasan baru), HeapFreeBlocksNewEntry 220,
// MOB_ConfigValueStr_KeyStr 200,
// CreateCarColourTexture 248, saudara
// SetCustomCarPlateCB 56 + AfterUpgradeCB 52
// (ditolak wave127), CObject::CObject C1/C2 64,
// CHud::Initialise 244 / RenderEffects 236 /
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
// / StartTrackPlayback 32, CCustomBuildingRenderer::
// Shutdown 20 / Initialise 36, GetModelFromName
// 20, CFileMgr::CloseFile 28, CFileLoader::
// AddTexDictionaries 28, CPostEffects::
// NightVisionSetLights 40 / InfraredVision*Lights
// 40, textureCompare 40, jpeg_fdct_float 444 /
// jpeg_make_c_derived_tbl 644 /
// NvCreateTextureFromHHDDSImage 432 (mahal case
// tak-terlihat), Models tersisa 20 baris jangan
// paksa, kantong kecil sisa (gate/skeleton/dtor
// D0 4-112 byte, CCheat 8-byte, Rs* stub,
// CFileLoader/Interior SetupPeds-UpdatePeds 132
// direct-bl), dan sisa daftar hindari wave39-158
// utuh (CCheat selain JetpackCheat wave158,
// NVEvent/AppEventHandler/RsEventHandler,
// RwIm2D/CFont, jpeg controller/wrapper selain
// badan daun callback wave146-149, deflate/trees,
// png_image, mpg123, OpenAL/OAL selain Pause
// kandidat, NvAPKInit/Size/Close, RQ
// draw/texture-target-shader/rqInit/SwapBuffers/
// Initialize selain badan daun rqShutdown wave151
// + Kill wave155, CdStream selain Sync wave156/
// CStreaming sebagai klaim, EmuRenderTarget/
// barstate/ImplShader/EmuShader/ES2Shader,
// InteriorShop/BreakObject selain
// BreakablePluginAttach wave158/clouds/fluff
// selain badan daun Shutdown wave152, Rs*/
// skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/CMirrors
// selain badan daun ShutDown wave152, im3dpipe,
// callback traversal Clump/Ped/Models,
// CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel selain GetGroundLevel kandidat,
// CFileLoader, CAEAudioHardware selain
// PauseAllSounds wave154, p2core, MP3Bank,
// AEStream selain Pause ini, ColStore/IplStore
// selain AddCollisionNeededAtPosn wave150,
// Shopping, D0 deleting-dtor, CRope/CRopes selain
// Remove wave157, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo selain
// DeletePlayerSkin wave150 + LoadPlayerSkin
// wave151 + ArrestPlayer wave152 + KillPlayer/
// SetPlayerSkin wave153 + BlowUpRCBuggy wave156,
// Fire selain CreateFxSysForStrength ini/
// Projectile/Coronas/InteriorOffice, Main/Entity
// selain RenderEffects wave157 + utilitas bebas +
// ProcessPedsAfterPreRender wave154/Renderer/
// World, Roadsign selain Initialise wave155/
// MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/
// CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update,
// TexelToColor8888, SecuromStateDisplay,
// DoGameState, AND_SystemInitialize,
// CAEStreamingChannel selain Pause ini,
// CAESoundManager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker selain DeleteMarkerObject wave141,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable* selain
// PluginAttach wave158, HasLoadTask/AddLoaderTask,
// RenderStuffInBuffer/CPlaneTrails::Render,
// CSkidmarks::Shutdown, SurfaceInfos_c::Init,
// Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB,
// CreateCustomOpenGLObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-158 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.311
// ala wave92/111/114/117-159; CWaterLevel::
// GetGroundLevel 164 (1 sink PLT
// ProcessVerticalLine + fabrikasi stack
// CVector/CColPoint, PLT-only TERAMATI disasm
// wave159, label blanket WaterLevel belum ditolak
// per simbol), SetWorldOnFire 140 +
// WindowRespondsToExplosion 144 +
// RenderQueue::Initialize 144 + Pump_SwapBuffers
// 88 + SetupRoadsignAtomic 84 tetap ditolak
// direct-bl/tail tanpa alasan baru, CdStreamOpen
// 148 tetap mahal loop/OOB, HDSkipInputData 16
// tetap gate forwarding, SetRenderModeForShadowType
// 148 / SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 / LoadEventIndices 288 / WorldSectorRender
// 304 tetap ditolak tanpa alasan baru,
// jpeg_fdct_float 444 + jpeg_make_c_derived_tbl
// 644 + NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: this/fire null (crash -- tidak
// diskrip), oalSource null hasil mutasi di jalur
// stop (crash deref type -- tidak diskrip), isi
// seberang sink tidak diklaim (perekam
// menggantikannya; sink sungguhan dan hasil
// kembali preset yang diabaikan badan), slot
// GOT/global rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra, fabrikasi
// di-seed per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w159_streaming_channel_pause
//     _ZN19CAEStreamingChannel5PauseEv
//     0x4868B8
//   w159_fire_create_fx_sys_for_strength
//     _ZN5CFire22CreateFxSysForStrengthEP5RwV3dP11RwMatrixTag
//     0x4D4840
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
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave159 {

constexpr size_t kChanSize = 0x24090;
constexpr size_t kOalOff = 0x8;
constexpr size_t kTrackOff = 0x24058;
constexpr size_t kSrcSize = 0x40;
constexpr size_t kFireSize = 0x38;
constexpr size_t kStrengthOff = 0x24;
constexpr size_t kFxOff = 0x30;
constexpr size_t kFxSize = 0x20;
constexpr size_t kPosSize = 0xC;
constexpr size_t kMatSize = 0x40;
enum Claim { kPause = 0, kFire = 1 };

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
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

alignas(8) static unsigned char g_chan[2][kChanSize];
alignas(8) static unsigned char g_src[2][2][kSrcSize];
alignas(8) static unsigned char g_fire[2][kFireSize];
alignas(8) static unsigned char g_fx[2][3][kFxSize];
alignas(8) static unsigned char g_pos[2][kPosSize];
alignas(8) static unsigned char g_mat[2][kMatSize];
void* g_fadeThread[2] = {nullptr, nullptr};
void* g_fxMan[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kPause;
void* g_curPos = nullptr;
void* g_curMat = nullptr;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int isPlayingRet = 1;
    int fadeRet = 0;
    int unqueueRet = 0x111;
    int stopRet = 0x222;
    int killRet = 0x333;
    int playRet = 0x444;
    int createRetSel = 1; // -1 null, 0 FXOLD, 1/2 FXNEW0/1
};
Preset g_pre;
int g_isPlayingCount = 0, g_fadeCount = 0;
int g_unqueueCount = 0, g_stopCount = 0;
int g_killCount = 0, g_createCount = 0, g_playCount = 0;

void* ptrAt(unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setPtrAt(unsigned char* base, size_t off, void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
int32_t i32At(unsigned char* base, size_t off) {
    int32_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setI32At(unsigned char* base, size_t off, int32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
uint32_t u32At(unsigned char* base, size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
void setF32At(unsigned char* base, size_t off, float v) {
    std::memcpy(base + off, &v, sizeof v);
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    fillPattern(g_chan[side], kChanSize, 1);
    setPtrAt(g_chan[side], kOalOff, g_src[side][0]);
    setI32At(g_chan[side], kTrackOff, 12345);
    for (int i = 0; i < 2; ++i) {
        fillPattern(g_src[side][i], kSrcSize, 2 + i);
        setU32At(g_src[side][i], 0xC, i == 0 ? 0x1111u : 0x4444u);
        setI32At(g_src[side][i], 0x10, i == 0 ? 2 : 7);
        setU32At(g_src[side][i], 0x30, 0x2222u + (uint32_t)i);
        setI32At(g_src[side][i], 0x38, 0x3333 + i);
        g_src[side][i][0x3C] = 0;
    }
    fillPattern(g_fire[side], kFireSize, 5);
    setF32At(g_fire[side], kStrengthOff, 1.5f);
    setPtrAt(g_fire[side], kFxOff, g_fx[side][0]);
    for (int i = 0; i < 3; ++i)
        fillPattern(g_fx[side][i], kFxSize, 6 + i);
    fillPattern(g_pos[side], kPosSize, 10);
    fillPattern(g_mat[side], kMatSize, 11);
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (p == g_chan[g_side]) return "CHAN";
    for (int i = 0; i < 2; ++i)
        if (p == g_src[g_side][i]) return "SRC" + num(i);
    if (p == g_fadeThread[g_side]) return "FADETHREAD";
    if (p == g_fxMan[g_side]) return "FXMAN";
    if (p == g_fire[g_side]) return "FIRE";
    if (p == g_fx[g_side][0]) return "FXOLD";
    if (p == g_fx[g_side][1]) return "FXNEW0";
    if (p == g_fx[g_side][2]) return "FXNEW1";
    if (p == g_pos[g_side]) return "POS";
    if (p == g_mat[g_side]) return "MAT";
    return "asing";
}
std::string chanHash() {
    unsigned char* c = g_chan[g_side];
    return hashBytes(c, kOalOff) + "/" +
           hashBytes(c + kOalOff + sizeof(void*),
                     kTrackOff - kOalOff - sizeof(void*)) +
           "/" +
           hashBytes(c + kTrackOff + 4,
                     kChanSize - kTrackOff - 4);
}
std::string pauseSnap() {
    std::string s = "oal=" +
                    ptrTag(ptrAt(g_chan[g_side], kOalOff)) +
                    ",track=" +
                    num(i32At(g_chan[g_side], kTrackOff)) + ",";
    for (int i = 0; i < 2; ++i)
        s += "src" + num(i) + "hash=" +
             hashBytes(g_src[g_side][i], kSrcSize) + ",";
    s += "chanHash=" + chanHash();
    return s;
}
std::string fireSnap() {
    unsigned char* f = g_fire[g_side];
    std::string s =
        "fx=" + ptrTag(ptrAt(f, kFxOff)) + ",strength=" +
        hex32(u32At(f, kStrengthOff)) + ",fireHash=" +
        hashBytes(f, kStrengthOff) + "/" +
        hashBytes(f + kStrengthOff + 4,
                  kFxOff - kStrengthOff - 4) +
        ",posHash=" + hashBytes(g_pos[g_side], kPosSize) +
        ",matHash=" + hashBytes(g_mat[g_side], kMatSize) + ",";
    for (int i = 0; i < 3; ++i)
        s += "fx" + num(i) + "hash=" +
             hashBytes(g_fx[g_side][i], kFxSize) + ",";
    return s;
}
void dumpPauseState() {
    out("state isPlaying=" + num(g_isPlayingCount) +
        " fade=" + num(g_fadeCount) +
        " unqueue=" + num(g_unqueueCount) +
        " stop=" + num(g_stopCount) + " " + pauseSnap());
}
void dumpFireState() {
    out("state kill=" + num(g_killCount) +
        " create=" + num(g_createCount) +
        " play=" + num(g_playCount) + " " + fireSnap());
}
void invokeClaim() {
    g_inClaim = true;
    if (g_curClaim == kPause) {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kPause][g_side])(
            g_chan[g_side]);
    } else {
        using Fn = void (*)(void*, void*, void*);
        reinterpret_cast<Fn>(g_claimFn[kFire][g_side])(
            g_fire[g_side], g_curPos, g_curMat);
    }
    g_inClaim = false;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-43, 111-133. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    unsigned char* chan = g_chan[g_side];
    unsigned char* fire = g_fire[g_side];
    switch (mode) {
    case 11: case 21: case 22: case 32: case 42:
        setPtrAt(chan, kOalOff, g_src[g_side][1]);
        break;
    case 12:
        setPtrAt(chan, kOalOff, nullptr);
        break;
    case 14: case 24:
        setI32At(chan, kTrackOff, 555);
        break;
    case 31:
        setU32At(g_src[g_side][0], 0xC, 0x9999u);
        g_src[g_side][0][0x14] ^= 0xFF;
        break;
    case 41:
        setU32At(g_src[g_side][0], 0x30, 0x7777u);
        setI32At(g_src[g_side][0], 0x38, 0x6666);
        g_src[g_side][0][0x3C] = 0;
        g_src[g_side][0][0x14] ^= 0xFF;
        break;
    case 111: case 122: case 131:
        setPtrAt(fire, kFxOff, g_fx[g_side][2]);
        break;
    case 112:
        setF32At(fire, kStrengthOff, 2.5f);
        break;
    case 114:
        g_pos[g_side][0] ^= 0xFF;
        g_mat[g_side][0] ^= 0xFF;
        break;
    case 121: case 133:
        setF32At(fire, kStrengthOff, 0.25f);
        if (mode == 133) g_pos[g_side][1] ^= 0xFF;
        break;
    case 13: case 23: case 33: case 43:
    case 113: case 123: case 132: { // reentransi klaim
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    default:
        break;
    }
    if (mode == 42) setI32At(chan, kTrackOff, 555);
}
void tryMutate(int lo, int hi) {
    if (!g_pre.mutated && g_pre.mutateMode >= lo &&
        g_pre.mutateMode <= hi)
        doMutate(g_pre.mutateMode);
}
bool recActive() { return g_inClaim && !g_inRecorder; }

int rec_IsBufferPlaying(void* chan) {
    if (!recActive()) return 0;
    ++g_isPlayingCount;
    g_inRecorder = true;
    out("IsBufferPlaying[sink](chan=" + ptrTag(chan) +
        ",ret=" + num(g_pre.isPlayingRet) + "," + pauseSnap() +
        ")");
    g_inRecorder = false;
    if (g_isPlayingCount == 1) tryMutate(11, 14);
    return g_pre.isPlayingRet;
}
int rec_RequestFade(void* self, void* src, float vol, int time,
                    int stop) {
    if (!recActive()) return 0;
    ++g_fadeCount;
    uint32_t bits = 0;
    std::memcpy(&bits, &vol, 4);
    g_inRecorder = true;
    out("RequestFade[sink](self=" + ptrTag(self) +
        ",src=" + ptrTag(src) + ",vol=" + hex32(bits) +
        ",time=" + num(time) + ",stop=" + num(stop) +
        ",ret=" + num(g_pre.fadeRet) + "," + pauseSnap() + ")");
    g_inRecorder = false;
    if (g_fadeCount == 1) tryMutate(21, 24);
    return g_pre.fadeRet;
}
int rec_UnqueueBuffers(void* src) {
    if (!recActive()) return 0;
    ++g_unqueueCount;
    g_inRecorder = true;
    out("UnqueueBuffers[sink](src=" + ptrTag(src) +
        ",ret=" + num(g_pre.unqueueRet) + "," + pauseSnap() +
        ")");
    g_inRecorder = false;
    if (g_unqueueCount == 1) tryMutate(31, 33);
    return g_pre.unqueueRet;
}
int rec_AlSourceStop(uint32_t id) {
    if (!recActive()) return 0;
    ++g_stopCount;
    g_inRecorder = true;
    out("alSourceStop[sink](id=" + num((long long)id) +
        ",ret=" + num(g_pre.stopRet) + "," + pauseSnap() + ")");
    g_inRecorder = false;
    if (g_stopCount == 1) tryMutate(41, 43);
    return g_pre.stopRet;
}
int rec_FxKill(void* fx) {
    if (!recActive()) return 0;
    ++g_killCount;
    g_inRecorder = true;
    out("FxKill[sink](fx=" + ptrTag(fx) +
        ",ret=" + num(g_pre.killRet) + "," + fireSnap() + ")");
    g_inRecorder = false;
    if (g_killCount == 1) tryMutate(111, 114);
    return g_pre.killRet;
}
std::string nameTag(const char* name) {
    if (!name) return "NULLNAME";
    std::string s;
    for (int i = 0; i < 24 && name[i]; ++i) s += name[i];
    return s;
}
void* rec_CreateFxSystem(void* self, const char* name, void* pos,
                         void* mat, int flag) {
    if (!recActive()) return nullptr;
    ++g_createCount;
    void* ret = g_pre.createRetSel < 0
                    ? nullptr
                    : static_cast<void*>(
                          g_fx[g_side][g_pre.createRetSel]);
    g_inRecorder = true;
    out("CreateFxSystem[sink](self=" + ptrTag(self) +
        ",name=" + nameTag(name) + ",pos=" + ptrTag(pos) +
        ",mat=" + ptrTag(mat) + ",flag=" + num(flag) +
        ",ret=" + ptrTag(ret) + "," + fireSnap() + ")");
    g_inRecorder = false;
    if (g_createCount == 1) tryMutate(121, 123);
    return ret;
}
int rec_FxPlay(void* fx) {
    if (!recActive()) return 0;
    ++g_playCount;
    g_inRecorder = true;
    out("FxPlay[sink](fx=" + ptrTag(fx) +
        ",ret=" + num(g_pre.playRet) + "," + fireSnap() + ")");
    g_inRecorder = false;
    if (g_playCount == 1) tryMutate(131, 133);
    return g_pre.playRet;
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
        "_ZN19CAEStreamingChannel5PauseEv",
        "_ZN5CFire22CreateFxSysForStrengthEP5RwV3dP11RwMatrixTag"};
    const uintptr_t addr[2] = {0x4868B8u, 0x4D4840u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w159 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w159 orig alamat ledger");
    if (!ok) return false;
    g_fadeThread[0] = reinterpret_cast<void*>(base + 0xBAA3D8);
    g_fxMan[0] = reinterpret_cast<void*>(base + 0xA06380);
    // Slot GOT data orig harus menunjuk storage
    // global itu (slot badan + semua slot bernama).
    ok = *reinterpret_cast<void**>(base + 0x84CF08) ==
             g_fadeThread[0] &&
         *reinterpret_cast<void**>(base + 0x84C078) == g_fxMan[0];
    c.check(ok, "w159 slot GOT data orig global");
    if (!ok) return false;
    g_fadeThread[1] = c.revNamedFn("rev_AESmoothFadeThread");
    g_fxMan[1] = c.revNamedFn("rev_g_fxMan");
    ok = g_fadeThread[1] != nullptr && g_fxMan[1] != nullptr;
    c.check(ok, "w159 global rev");
    if (!ok) return false;
    // Semua slot GOT data bernama global di kedua
    // DSO harus menunjuk storage per sisi.
    const char* globalName[2] = {"AESmoothFadeThread", "g_fxMan"};
    void* globalPtr[2][2] = {{g_fadeThread[0], g_fadeThread[1]},
                             {g_fxMan[0], g_fxMan[1]}};
    for (int g = 0; g < 2; ++g) {
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                globalName[g],
                std::string("rev_") + globalName[g]};
            int found = 0;
            for (const std::string& n : names)
                for (void** slot :
                     findGotSlots(g_claimFn[0][side], n.c_str())) {
                    ++found;
                    if (*slot != globalPtr[g][side]) ok = false;
                }
            if (found < 1) ok = false;
        }
    }
    c.check(ok, "w159 slot GOT data global kedua DSO");
    if (!ok) return false;
    auto patchSink = [&](const char* name, void* value,
                         int found[2]) {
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
    };
    auto requireSink = [&](const char* name, void* value,
                           const char* what) {
        int found[2] = {0, 0};
        patchSink(name, value, found);
        bool good = found[0] >= 1 && found[1] >= 1;
        c.check(good, what);
        if (!good) ok = false;
    };
    requireSink("_ZN15CAEAudioChannel15IsBufferPlayingEv",
                reinterpret_cast<void*>(&rec_IsBufferPlaying),
                "w159 slot GOT IsBufferPlaying");
    requireSink("_ZN19CAESmoothFadeThread11RequestFadeEP9OALSourcefsb",
                reinterpret_cast<void*>(&rec_RequestFade),
                "w159 slot GOT RequestFade");
    requireSink("_ZN9OALSource14UnqueueBuffersEv",
                reinterpret_cast<void*>(&rec_UnqueueBuffers),
                "w159 slot GOT UnqueueBuffers");
    requireSink("alSourceStop",
                reinterpret_cast<void*>(&rec_AlSourceStop),
                "w159 slot GOT alSourceStop");
    requireSink("_ZN10FxSystem_c4KillEv",
                reinterpret_cast<void*>(&rec_FxKill),
                "w159 slot GOT FxKill");
    requireSink(
        "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
        reinterpret_cast<void*>(&rec_CreateFxSystem),
        "w159 slot GOT CreateFxSystem");
    requireSink("_ZN10FxSystem_c4PlayEv",
                reinterpret_cast<void*>(&rec_FxPlay),
                "w159 slot GOT FxPlay");
    c.check(ok, "w159 GOT patch wave159");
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
        g_isPlayingCount = g_fadeCount = 0;
        g_unqueueCount = g_stopCount = 0;
        g_killCount = g_createCount = g_playCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        g_curPos = g_pos[side];
        g_curMat = g_mat[side];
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

void runPause(dt::Ctx& c) {
    g_curClaim = kPause;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpPauseState();
    };
    // Dasar jalur stop type 2: gate lolos,
    // RequestFade(FADETHREAD,SRC0,-100.0f,35,1)
    // bit0 mati, Unqueue SRC0, alSourceStop 0x1111,
    // store stop, track -7; panggilan kedua tanpa
    // seed ulang mengulang persis.
    script(c,
           {"IsBufferPlaying[sink](chan=CHAN,ret=1,",
            "RequestFade[sink](self=FADETHREAD,src=SRC0,"
            "vol=c2c80000,time=35,stop=1,ret=0,",
            "UnqueueBuffers[sink](src=SRC0,ret=273,",
            "alSourceStop[sink](id=4369,ret=546,",
            "state isPlaying=2 fade=2 unqueue=2 stop=2 "
            "oal=SRC0,track=-7,"},
           {"asing"},
           "w159 pause dasar stop", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Fade bit0 menyala (1/3/0x101/-1): tanpa
    // unqueue/stop, track tetap -7.
    script(c,
           {"state isPlaying=4 fade=4 unqueue=0 stop=0 "
            "oal=SRC0,track=-7,"},
           {"UnqueueBuffers[sink]", "alSourceStop[sink]"},
           "w159 pause fade diterima", [&](int side) {
               for (int r : {1, 3, 0x101, -1}) {
                   seedAll(side);
                   g_pre.fadeRet = r;
                   invoke(side);
               }
           });
    // Fade bit0 mati (2/0x100/-2): jalur stop
    // walau hasil bukan nol.
    script(c,
           {"state isPlaying=3 fade=3 unqueue=3 stop=3 "
            "oal=SRC0,track=-7,"},
           {},
           "w159 pause fade bit0 mati", [&](int side) {
               for (int r : {2, 0x100, -2}) {
                   seedAll(side);
                   g_pre.fadeRet = r;
                   invoke(side);
               }
           });
    // oalSource null: tanpa sink, track bertahan.
    script(c,
           {"state isPlaying=0 fade=0 unqueue=0 stop=0 "
            "oal=NULL,track=12345,"},
           {"[sink]"},
           "w159 pause oal null", [&](int side) {
               setPtrAt(g_chan[side], kOalOff, nullptr);
               invoke(side);
           });
    // IsBufferPlaying & 0xFF nol (0/0x100/0xFF00/
    // -256): ret awal, track bertahan.
    script(c,
           {"state isPlaying=4 fade=0 unqueue=0 stop=0 "
            "oal=SRC0,track=12345,"},
           {"RequestFade[sink]"},
           "w159 pause tidak playing", [&](int side) {
               for (int r : {0, 0x100, 0xFF00, -256}) {
                   seedAll(side);
                   g_pre.isPlayingRet = r;
                   invoke(side);
               }
           });
    // IsBufferPlaying & 0xFF menyala (2/0x101/-1):
    // lanjut, fade diterima.
    script(c,
           {"state isPlaying=3 fade=3 unqueue=0 stop=0 "
            "oal=SRC0,track=-7,"},
           {},
           "w159 pause playing varian", [&](int side) {
               g_pre.fadeRet = 1;
               for (int r : {2, 0x101, -1}) {
                   seedAll(side);
                   g_pre.isPlayingRet = r;
                   invoke(side);
               }
           });
    // Type bukan 2 (7/0/-1/3): tanpa unqueue,
    // stop + store tetap.
    script(c,
           {"state isPlaying=4 fade=4 unqueue=0 stop=4 "
            "oal=SRC0,track=-7,"},
           {"UnqueueBuffers[sink]"},
           "w159 pause type bukan 2", [&](int side) {
               for (int t : {7, 0, -1, 3}) {
                   seedAll(side);
                   setI32At(g_src[side][0], 0x10, t);
                   invoke(side);
               }
           });
    // oalSource SRC1 (type 7): fade + stop SRC1,
    // id 0x4444.
    script(c,
           {"RequestFade[sink](self=FADETHREAD,src=SRC1,",
            "alSourceStop[sink](id=17476,",
            "state isPlaying=1 fade=1 unqueue=0 stop=1 "
            "oal=SRC1,track=-7,"},
           {"UnqueueBuffers[sink]"},
           "w159 pause src1", [&](int side) {
               setPtrAt(g_chan[side], kOalOff, g_src[side][1]);
               invoke(side);
           });
    // Track awal varian ditimpa -7 di jalur fade.
    script(c,
           {"state isPlaying=3 fade=3 unqueue=0 stop=0 "
            "oal=SRC0,track=-7,"},
           {},
           "w159 pause track varian", [&](int side) {
               g_pre.fadeRet = 1;
               for (int t : {-7, 0, -2147483647 - 1}) {
                   seedAll(side);
                   setI32At(g_chan[side], kTrackOff, t);
                   invoke(side);
               }
           });
    // Mutasi 11 oal ditukar SRC1 di IsBufferPlaying:
    // RequestFade + stop SRC1 (muat ulang).
    script(c,
           {"mutasi(mode=11)",
            "RequestFade[sink](self=FADETHREAD,src=SRC1,",
            "alSourceStop[sink](id=17476,",
            "state isPlaying=1 fade=1 unqueue=0 stop=1 "
            "oal=SRC1,track=-7,"},
           {},
           "w159 pause mutasi 11", [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12 oal ditukar null di IsBufferPlaying,
    // fade bit0 menyala: RequestFade null, -7.
    script(c,
           {"mutasi(mode=12)",
            "RequestFade[sink](self=FADETHREAD,src=NULL,",
            "state isPlaying=1 fade=1 unqueue=0 stop=0 "
            "oal=NULL,track=-7,"},
           {"alSourceStop[sink]"},
           "w159 pause mutasi 12", [&](int side) {
               g_pre.fadeRet = 1;
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 14 track 555 di IsBufferPlaying ret 0:
    // tanpa store, 555 bertahan.
    script(c,
           {"mutasi(mode=14)",
            "state isPlaying=1 fade=0 unqueue=0 stop=0 "
            "oal=SRC0,track=555,"},
           {"RequestFade[sink]"},
           "w159 pause mutasi 14", [&](int side) {
               g_pre.isPlayingRet = 0;
               g_pre.mutateMode = 14;
               invoke(side);
           });
    // Mutasi 21 oal ditukar SRC1 di RequestFade
    // bit0 mati: stop muat ulang SRC1.
    script(c,
           {"mutasi(mode=21)",
            "RequestFade[sink](self=FADETHREAD,src=SRC0,",
            "alSourceStop[sink](id=17476,",
            "state isPlaying=1 fade=1 unqueue=0 stop=1 "
            "oal=SRC1,track=-7,"},
           {},
           "w159 pause mutasi 21", [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    // Mutasi 22 oal ditukar SRC1 di RequestFade
    // bit0 menyala: tanpa stop.
    script(c,
           {"mutasi(mode=22)",
            "state isPlaying=1 fade=1 unqueue=0 stop=0 "
            "oal=SRC1,track=-7,"},
           {"alSourceStop[sink]"},
           "w159 pause mutasi 22", [&](int side) {
               g_pre.fadeRet = 1;
               g_pre.mutateMode = 22;
               invoke(side);
           });
    // Mutasi 24 track 555 di RequestFade: ditimpa -7.
    script(c,
           {"mutasi(mode=24)",
            "state isPlaying=1 fade=1 unqueue=1 stop=1 "
            "oal=SRC0,track=-7,"},
           {},
           "w159 pause mutasi 24", [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
    // Mutasi 31 sourceId ditukar di UnqueueBuffers:
    // alSourceStop melihat 0x9999.
    script(c,
           {"mutasi(mode=31)", "alSourceStop[sink](id=39321,",
            "state isPlaying=1 fade=1 unqueue=1 stop=1 "
            "oal=SRC0,track=-7,"},
           {},
           "w159 pause mutasi 31", [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side);
           });
    // Mutasi 32 oal ditukar SRC1 di UnqueueBuffers:
    // store stop tetap ke SRC0 yang di-cache.
    script(c,
           {"mutasi(mode=32)", "alSourceStop[sink](id=4369,",
            "state isPlaying=1 fade=1 unqueue=1 stop=1 "
            "oal=SRC1,track=-7,"},
           {},
           "w159 pause mutasi 32", [&](int side) {
               g_pre.mutateMode = 32;
               invoke(side);
           });
    // Mutasi 41 field stop ditukar di alSourceStop:
    // ditimpa store sesudahnya.
    script(c,
           {"mutasi(mode=41)",
            "state isPlaying=1 fade=1 unqueue=1 stop=1 "
            "oal=SRC0,track=-7,"},
           {},
           "w159 pause mutasi 41", [&](int side) {
               g_pre.mutateMode = 41;
               invoke(side);
           });
    // Mutasi 42 oal SRC1 + track 555 di
    // alSourceStop: track ditimpa -7.
    script(c,
           {"mutasi(mode=42)",
            "state isPlaying=1 fade=1 unqueue=1 stop=1 "
            "oal=SRC1,track=-7,"},
           {},
           "w159 pause mutasi 42", [&](int side) {
               g_pre.mutateMode = 42;
               invoke(side);
           });
    // Reentransi Pause di tiap sink: bersarang
    // penuh jalur stop, luar lanjut sampai -7.
    for (int mode : {13, 23, 33, 43}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai",
                "state isPlaying=2 fade=2 unqueue=2 stop=2 "
                "oal=SRC0,track=-7,"},
               {"asing"},
               "w159 pause reentransi", [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
}

void runFire(dt::Ctx& c) {
    g_curClaim = kFire;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpFireState();
    };
    // Dasar strength 1.5 fx FXOLD: Kill FXOLD,
    // CreateFxSystem(FXMAN,fire_med,POS,MAT,1)
    // field fx NULL saat create, hasil FXNEW0
    // disimpan, Play FXNEW0; panggilan kedua
    // tanpa seed ulang Kill FXNEW0 lalu ulangi.
    script(c,
           {"FxKill[sink](fx=FXOLD,ret=819,",
            "CreateFxSystem[sink](self=FXMAN,name=fire_med,"
            "pos=POS,mat=MAT,flag=1,ret=FXNEW0,fx=NULL,",
            "FxPlay[sink](fx=FXNEW0,ret=1092,",
            "FxKill[sink](fx=FXNEW0,ret=819,",
            "state kill=2 create=2 play=2 fx=FXNEW0,"
            "strength=3fc00000,"},
           {"asing"},
           "w159 fire dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Pilihan nama per strength: <=1 fire
    // (termasuk -1/0/-0/NaN/-inf), (1,2] fire_med,
    // >2 fire_large (termasuk inf).
    script(c,
           {"name=fire,", "name=fire_med,", "name=fire_large,",
            "state kill=11 create=11 play=11 fx=FXNEW0,"},
           {},
           "w159 fire strength varian", [&](int side) {
               const uint32_t bits[11] = {
                   0xBF800000u, // -1
                   0x00000000u, // 0
                   0x80000000u, // -0
                   0x3F800000u, // 1
                   0x3F800001u, // 1+ulp
                   0x40000000u, // 2
                   0x40000001u, // 2+ulp
                   0x40600000u, // 3.5
                   0x7F800000u, // inf
                   0xFF800000u, // -inf
                   0x7FC00000u, // NaN
               };
               for (uint32_t b : bits) {
                   seedAll(side);
                   setU32At(g_fire[side], kStrengthOff, b);
                   invoke(side);
               }
           });
    // fx awal null: tanpa Kill.
    script(c,
           {"CreateFxSystem[sink](self=FXMAN,name=fire_med,",
            "state kill=0 create=1 play=1 fx=FXNEW0,"},
           {"FxKill[sink]"},
           "w159 fire fx null", [&](int side) {
               setPtrAt(g_fire[side], kFxOff, nullptr);
               invoke(side);
           });
    // Hasil create null: tanpa Play, fx NULL.
    // Hasil FXNEW1/FXOLD: Play hasil itu.
    script(c,
           {"ret=NULL,", "state kill=1 create=1 play=0 fx=NULL,"},
           {"FxPlay[sink]"},
           "w159 fire create null", [&](int side) {
               g_pre.createRetSel = -1;
               invoke(side);
           });
    script(c,
           {"FxPlay[sink](fx=FXNEW1,", "FxPlay[sink](fx=FXOLD,",
            "state kill=2 create=2 play=2 fx=FXOLD,"},
           {},
           "w159 fire create varian", [&](int side) {
               g_pre.createRetSel = 2;
               invoke(side);
               seedAll(side);
               g_pre.createRetSel = 0;
               invoke(side);
           });
    // pos/matrix null diteruskan apa adanya.
    script(c,
           {"pos=NULL,mat=MAT,", "pos=POS,mat=NULL,",
            "pos=NULL,mat=NULL,",
            "state kill=3 create=3 play=3 fx=FXNEW0,"},
           {},
           "w159 fire pos mat null", [&](int side) {
               g_curPos = nullptr;
               invoke(side);
               seedAll(side);
               g_curPos = g_pos[side];
               g_curMat = nullptr;
               invoke(side);
               seedAll(side);
               g_curPos = nullptr;
               invoke(side);
           });
    // Hasil kembali Kill/Play sampah diabaikan.
    script(c,
           {"FxKill[sink](fx=FXOLD,ret=-12345,",
            "FxPlay[sink](fx=FXNEW0,ret=2147483647,",
            "state kill=1 create=1 play=1 fx=FXNEW0,"},
           {},
           "w159 fire ret diabaikan", [&](int side) {
               g_pre.killRet = -12345;
               g_pre.playRet = 2147483647;
               invoke(side);
           });
    // Mutasi 111 fx ditukar FXNEW1 di Kill: ditimpa
    // store null (field NULL saat create).
    script(c,
           {"mutasi(mode=111)", "ret=FXNEW0,fx=NULL,",
            "state kill=1 create=1 play=1 fx=FXNEW0,"},
           {},
           "w159 fire mutasi 111", [&](int side) {
               g_pre.mutateMode = 111;
               invoke(side);
           });
    // Mutasi 112 strength 0.5 -> 2.5 di Kill:
    // dimuat sesudah Kill, nama fire_large.
    script(c,
           {"mutasi(mode=112)", "name=fire_large,",
            "state kill=1 create=1 play=1 fx=FXNEW0,"
            "strength=40200000,"},
           {},
           "w159 fire mutasi 112", [&](int side) {
               setF32At(g_fire[side], kStrengthOff, 0.5f);
               g_pre.mutateMode = 112;
               invoke(side);
           });
    // Mutasi 114 byte pos/matrix ditukar di Kill:
    // hash berubah, ptr passthrough sama.
    script(c,
           {"mutasi(mode=114)", "pos=POS,mat=MAT,",
            "state kill=1 create=1 play=1 fx=FXNEW0,"},
           {},
           "w159 fire mutasi 114", [&](int side) {
               g_pre.mutateMode = 114;
               invoke(side);
           });
    // Mutasi 121 strength ditukar di CreateFxSystem:
    // nama sudah fire_med, hash akhir 0.25.
    script(c,
           {"mutasi(mode=121)", "name=fire_med,",
            "state kill=1 create=1 play=1 fx=FXNEW0,"
            "strength=3e800000,"},
           {},
           "w159 fire mutasi 121", [&](int side) {
               g_pre.mutateMode = 121;
               invoke(side);
           });
    // Mutasi 122 fx ditukar FXNEW1 di
    // CreateFxSystem: ditimpa store hasil.
    script(c,
           {"mutasi(mode=122)",
            "state kill=1 create=1 play=1 fx=FXNEW0,"},
           {},
           "w159 fire mutasi 122", [&](int side) {
               g_pre.mutateMode = 122;
               invoke(side);
           });
    // Mutasi 131 fx ditukar FXNEW1 di Play:
    // bertahan, tanpa store sesudahnya.
    script(c,
           {"mutasi(mode=131)",
            "state kill=1 create=1 play=1 fx=FXNEW1,"},
           {},
           "w159 fire mutasi 131", [&](int side) {
               g_pre.mutateMode = 131;
               invoke(side);
           });
    // Mutasi 133 strength + byte pos ditukar di Play.
    script(c,
           {"mutasi(mode=133)",
            "state kill=1 create=1 play=1 fx=FXNEW0,"
            "strength=3e800000,"},
           {},
           "w159 fire mutasi 133", [&](int side) {
               g_pre.mutateMode = 133;
               invoke(side);
           });
    // Reentransi di Kill: bersarang Kill FXOLD lagi
    // + create + play, luar store null menimpa
    // hasil bersarang lalu create + play lagi.
    script(c,
           {"mutasi(mode=113)", "reentransi-selesai",
            "state kill=2 create=2 play=2 fx=FXNEW0,"},
           {"asing"},
           "w159 fire reentransi kill", [&](int side) {
               g_pre.mutateMode = 113;
               invoke(side);
           });
    // Reentransi di CreateFxSystem: bersarang tanpa
    // Kill (field null) + create + play, luar
    // store hasil + play.
    script(c,
           {"mutasi(mode=123)", "reentransi-selesai",
            "state kill=1 create=2 play=2 fx=FXNEW0,"},
           {"asing"},
           "w159 fire reentransi create", [&](int side) {
               g_pre.mutateMode = 123;
               invoke(side);
           });
    // Reentransi di Play: bersarang Kill FXNEW0 +
    // create + play, luar selesai tanpa store.
    script(c,
           {"mutasi(mode=132)", "reentransi-selesai",
            "state kill=2 create=2 play=2 fx=FXNEW0,"},
           {"asing"},
           "w159 fire reentransi play", [&](int side) {
               g_pre.mutateMode = 132;
               invoke(side);
           });
}

} // namespace wave159

// ------------------------------------------------------------- case
DT_TEST(wave159, w159_streaming_channel_pause,
        "_ZN19CAEStreamingChannel5PauseEv") {
    using namespace wave159;
    Sides sides;
    if (!setup(c, sides)) return;
    runPause(c);
}

DT_TEST(wave159, w159_fire_create_fx_sys_for_strength,
        "_ZN5CFire22CreateFxSysForStrengthEP5RwV3dP11RwMatrixTag") {
    using namespace wave159;
    Sides sides;
    if (!setup(c, sides)) return;
    runFire(c);
}
