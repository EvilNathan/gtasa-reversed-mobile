// Differential A/B wave 162: audit ulang sisa
// sesudah wave161 menilai ulang kantong
// blanket-label (preseden wave140-161) dan
// jujur -- CWeapon::ProcessLineOfSight (172,
// TU asal Weapons/Weapon.cpp, rev source/game/
// Weapons/Weapon.cpp) + CWaterLevel::
// GetGroundLevel_WS (232, TU asal Vehicles/
// WaterLevel.cpp, rev source/game/Core/
// WaterLevel.cpp) = 2 simbol, 404 byte, 2 badan,
// 2 case. HEAD f1f3f3e (wave161), verified
// 12.636/18.265 (69,18%), cases 15.357, ADB
// offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.307 baris / 1.283 nama
// unik / 887.516 byte, semuanya `reversed`;
// sesudah file ini 1.305 / 1.281 / 887.112,
// cases 15.357 -> 15.359. Rekonsiliasi: klaim
// DT_TEST menutup 16.958 baris (12.636 verified
// + 4.322 reversed menunggu lulus perangkat);
// sesudah file ini 16.960 (12.636 + 4.324).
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
// blanket CWeapon/CWaterLevel di daftar hindari
// wave39-161; keduanya hanya kandidat wave161,
// tidak pernah ditolak per simbol direct-bl/
// gate): ProcessLineOfSight bukan orkestrasi
// CWeapon -- tepat 3 sink PLT: HandleGunShot
// (&start,&end), GunShotSetsOilOnFire(&start,
// &end), lalu tail CWorld::ProcessLineOfSight
// (start,end,colPoint,entity, buildings,
// vehicles, peds, objects, dummies, false,
// shootThrough, true); weaponType/ignoreEntity/
// seeThrough diabaikan, hasil tail diteruskan
// mentah. GetGroundLevel_WS bukan orkestrasi
// WaterLevel -- gerbang sektor floor(pos.x/50
// +60) lalu floor(pos.y/50+60), masing-masing
// unsigned > 119 -> return false tanpa sink
// (pos.y hanya dimuat sesudah x lolos); lolos
// -> tepat 1 sink PLT sama wave160:
// ProcessVerticalLine(start stack (pos.x+0.0f,
// pos.y+0.0f, pos.z+range), -range, colPoint
// stack, &entity stack, true,false,false,false,
// true,false, nullptr), bit0 hasil mati ->
// return false tanpa store; menyala -> *pfLevel
// = colPoint z (+0x8), pColData non-null ->
// surface +0x23 / piece +0x24 disalin, return
// true. Seluruh kedua badan teramati persis di
// perekam GOT kedua DSO + fabrikasi per sisi;
// tanpa global. Isi seberang sink (HandleGun
// Shot/GunShotSetsOilOnFire/CWorld::ProcessLine
// OfSight/ProcessVerticalLine sungguhan,
// termasuk hasil kembali preset perekam yang
// diabaikan badan) tidak diklaim. Stack colPoint/
// entity GetGroundLevel_WS orig TIDAK
// diinisialisasi (rev menolkan) -- perekam tidak
// membaca isi awal keduanya, selalu menulis pola
// colPoint 0x40 byte + entity preset sebelum
// kembali. Tanpa cek null start/end/colPoint/
// entity/pos (crash -- tidak diskrip), pfLevel
// null hanya diskrip di jalur gagal/gate (jalur
// sukses store ke null -- crash, tidak diskrip).
// Bool ProcessLineOfSight diskrip dalam domain
// bool 0/1 saja: orig mem-mask and #1 tiap bool
// yang diteruskan, rev meneruskan byte/register
// apa adanya (kompiler menganggap bool sudah
// 0/1) -- byte bool tidak valid (mis. 2/3) di
// luar domain masuk unchecked, bukan diklaim
// sama (preseden wave126).
//
// Bukti badan + SATU divergensi terbukti disasm
// ab39a4ce, di-fix gelombang ini (TERAMATI
// disasm/dynsym/relokasi libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk
// rincian slot ini + kompilasi NDK clang -O2
// -fPIC kedua TU rev): orig ProcessLineOfSight
// 0x704988: ldrb stack masuk peds [x29+0x10],
// objects [+0x18], dummies [+0x20], shootThrough
// [+0x30] SEBELUM sink pertama (seeThrough di
// [+0x28] tidak pernah dimuat), w19=w7 vehicles,
// w20=w6 buildings; bl PLT HandleGunShot
// (JUMP_SLOT 0x8401F8 -> 0x6C23EC), bl PLT
// GunShotSetsOilOnFire (JUMP_SLOT 0x840FF8 ->
// 0x6E20D8); strb shootThrough&1 ke slot keluar
// ke-3 [x29+0x20], 1 ke [+0x28] extra, 0 ke
// [+0x18] seeThrough, dummies&1 ke [+0x10];
// w4=buildings&1 w5=vehicles&1 w6=peds&1
// w7=objects&1; tail b PLT CWorld::ProcessLine
// OfSight (JUMP_SLOT 0x843650 -> 0x508C7C).
// DIVERGENSI: rev lama meneruskan seeThrough ke
// slot shootThrough keluar dan mengabaikan
// shootThrough (ldrb [x29+0x78] = seeThrough
// masuk, strb ke slot keluar shootThrough).
// FIX: Weapon.cpp kini meneruskan shootThrough,
// seeThrough diabaikan; komentar Weapon.h
// diselaraskan. Sesudah fix badan rev 0xA4 byte
// ldrb shootThrough masuk [x29+0x80] sebelum
// sink pertama, strb ke slot keluar yang sama
// persis orig. Host test jujur:
// tests/test_weapon.cpp kedua kombinasi see/
// shoot (see=0/shoot=1 -> keluar 0/1/1;
// see=1/shoot=0 -> keluar 0/0/1; cek itu lulus,
// test_weapon menyisakan 2 FAIL lama teargas
// StopWeaponEffect yang sama persis di HEAD
// f1f3f3e tanpa perubahan gelombang ini,
// terverifikasi stash). Orig
// GetGroundLevel_WS 0x6C0028: s3=50.0f
// (konstanta .rodata 0x73ABB0), s4=60.0f
// (0x73B970), fdiv/fadd/fcvtms pos.x, cmp
// #0x77 b.hi return 0; sama pos.y b.ls lanjut;
// start sp+0x18 (x+0.0f,y+0.0f,z+range),
// colPoint sp+0x30, entity sp+0x28, w3=1
// w4-w6=0 w7=1, stack [sp]=0 [sp+8]=0, bl PLT
// ProcessVerticalLine (JUMP_SLOT 0x840FE0 ->
// 0x50A700), tbz w0,#0 return 0; ldr [sp+0x38]
// str [x20] (*pfLevel), cbz x19 (pColData),
// ldrb [sp+0x53]/[sp+0x54] strb [x19]/[x19+1],
// return 1. Rev badan 0xF8 byte: fcvtms/cmp/
// b.hi yang sama (konstanta 50/60 immediate),
// layout stack sama, colPoint+entity ditolkan,
// salin surface/piece satu strh, return and
// w0,#1 -- setara teramati, termasuk NaN
// (fcvtms NaN = 0, sektor lolos) dan saturasi
// inf/besar (fcvtms -> INT_MAX/INT_MIN, unsigned
// hi -> gate gagal). Tanpa divergensi lain
// terbukti, tanpa fix WaterLevel gelombang ini.
// Sink GOT diganti perekam kedua DSO (rev
// dicoba nama rev_ + nama polos, semua slot
// bernama itu dipatch dan dipulihkan sesudah
// case; kode lain pemakai slot tidak jalan
// selama case kecuali kode test sendiri yang
// berbagi slot rev -- perekam bukan-klaim
// mengembalikan preset skrip, di luar klaim;
// setup gagal eksplisit bila slot rev hilang,
// slot GOT fungsi orig tidak menunjuk target
// ledger, atau fn orig bukan base+alamat ledger
// persis). Asimetri dinyatakan: alamat fabrikasi
// dan stack berbeda antar sisi secara inheren,
// perekam hanya mencatat tag fabrikasi/stack +
// isi/hash persis. Oracle log+state persis +
// model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Weapon 11 byte start
// ditukar di HandleGunShot, 12 byte end ditukar
// di GunShotSetsOilOnFire, 13 byte colPoint
// +0x50 ditukar di HandleGunShot (di luar pola
// 0x40 yang ditulis perekam World, bertahan),
// 14 entity ditukar IGNORE di HandleGunShot
// (ditimpa preset perekam World), 15 reentransi
// ProcessLineOfSight di HandleGunShot, 21
// reentransi di GunShotSetsOilOnFire, 22 byte
// start ditukar di CWorld::ProcessLineOfSight,
// 23 reentransi di CWorld::ProcessLineOfSight.
// GroundWS 31 byte pos ditukar di Process
// VerticalLine (gate+start sudah dibangun, hash
// akhir berubah), 32 *pfLevel ditukar 999.0f di
// sink (ditimpa salinan z), 33 byte surface/
// piece colData ditukar di sink (ditimpa
// salinan), 34 reentransi GetGroundLevel_WS di
// sink. Jadwal/reload lain tidak diskrip; bool
// masuk sudah di-cache sebelum sink pertama di
// kedua sisi, jadi mutasi fabrikasi tidak
// mengubah bool yang diteruskan.
// Yang ditolak gelombang ini:
// TextureDatabaseRuntime::FullyLoad 164
// (direct bl LoadFullTexture 0x28582C se-TU di
// dalam loop -- direct-bl tidak diklaim, ditolak
// per simbol wave161, tetap tanpa alasan baru), CAEAudioHardware::
// Service 172 (direct bl RescaleChannelVolumes
// 0x46CC48 se-TU + dua loop virtual blr --
// ditolak per simbol wave161, tetap tanpa
// alasan baru), // CWeapon::ProcessLineOfSight 172 +
// GetGroundLevel_WS 232 kini diklaim gelombang
// ini (bukan ditolak),
// _rxPipelineClose 120 / CAnimBlendAssociation
// D0 120 / OALSource::Update 124 /
// aluHandleDisconnect 120 / SetRTPriority 120
// (kantong blanket p2core/dtor/OpenAL tanpa
// alasan baru per simbol gelombang ini),
// CWorld::SetWorldOnFire 140 (direct bl se-TU,
// ditolak wave159), CGlass::WindowRespondsTo
// Explosion 144 (tail direct, ditolak wave157),
// RenderQueue::Initialize 144 (direct-bl,
// ditolak wave156), Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 (direct-bl, ditolak
// wave154), CdStreamOpen 148 (mahal loop/OOB) /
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
// Read 268 (ditolak wave145), CDecisionMaker
// Types::LoadEventIndices 288 / WorldSector
// Render 304 (ditolak wave144), HeapFreeBlocks
// NewEntry 220, MOB_ConfigValueStr_KeyStr 200,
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
// hindari wave39-161 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers/
// Initialize selain badan daun rqShutdown
// wave151 + Kill wave155, CdStream selain Sync
// wave156/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject selain
// BreakablePluginAttach wave158 + Destructor
// wave160/clouds/fluff selain badan daun Shutdown
// wave152, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/CMirrors
// selain badan daun ShutDown wave152 +
// RenderHiLightPolys wave161, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding
// gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects selain badan daun
// Close wave151/WaterLevel selain GetGroundLevel
// wave160 + RenderAndEmpty wave161 +
// GetGroundLevel_WS ini, CFileLoader,
// CAEAudioHardware selain PauseAllSounds wave154,
// p2core, MP3Bank, AEStream selain Pause wave159,
// ColStore/IplStore selain AddCollisionNeededAt
// Posn wave150, Shopping, D0 deleting-dtor,
// CRope/CRopes selain Remove wave157, CCollision
// sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo selain DeletePlayerSkin wave150 +
// LoadPlayerSkin wave151 + ArrestPlayer wave152
// + KillPlayer/SetPlayerSkin wave153 +
// BlowUpRCBuggy wave156, Fire selain
// CreateFxSysForStrength wave159/Projectile/
// Coronas/InteriorOffice, Main/Entity selain
// RenderEffects wave157 + utilitas bebas +
// ProcessPedsAfterPreRender wave154/Renderer/
// World, Roadsign selain Initialise wave155/
// MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon selain ProcessLineOfSight ini/
// CShadows/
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
// Render2DFXs, CCoronas reflections,
// CUserDisplay::Process, CTempColModels::
// Shutdown, HandleSwimWake, FlowScreen::OnBack,
// CFileMgr::CloseFile gate, CAEStaticChannel::
// SetAudioBuffer, IsOnScreen, CGrassRenderer::
// FlushTriPlantBuffer gate, DrawTriPlants,
// ES2BindActiveTextures, customCarPipelineSetup
// AtomicCB, IdleThread/Render_BeforeClouds,
// RxHeapGetGlobalHeap, RwRasterSetKeepCPU,
// ResetBlend/InvalidateRState, Performance
// Warning, Breakable* selain PluginAttach
// wave158 + Destructor wave160, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::
// Init, Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-161 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.305
// ala wave92/111/114/117-162; TextureDatabase
// Runtime::FullyLoad 164 + CAEAudioHardware::
// Service 172 tetap ditolak direct-bl per simbol
// wave161 tanpa alasan baru, SetWorldOnFire 140
// + WindowRespondsToExplosion 144 + RenderQueue::
// Initialize 144 + Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 tetap ditolak direct-bl/
// tail tanpa alasan baru, CdStreamOpen 148 tetap
// mahal loop/OOB, HDSkipInputData 16 tetap gate
// forwarding, SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 / LoadEventIndices 288 / WorldSectorRender
// 304 tetap ditolak tanpa alasan baru,
// jpeg_fdct_float 444 + jpeg_make_c_derived_tbl
// 644 + NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Kantong blanket
// berikut belum ditolak per simbol (alasan baru
// sah bila badan daun terbukti): _rxPipelineClose
// 120, OALSource::Update 124, CGlass::Render
// ShatteredPolys 192 / RenderReflectionPolys 200
// (saudara RenderHiLightPolys wave161, texture
// dimuat sebelum sink pertama). Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: byte bool tidak valid di luar
// domain 0/1 (orig mask and #1, rev teruskan
// apa adanya), start/end/colPoint/entity/pos
// null (crash -- tidak diskrip), pfLevel null
// jalur sukses GetGroundLevel_WS (crash), isi
// seberang sink tidak diklaim (perekam
// menggantikannya; sink sungguhan dan hasil
// kembali preset yang diabaikan badan), slot
// GOT rev di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w162_weapon_process_line_of_sight
//     _ZN7CWeapon18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntity11eWeaponTypeS6_bbbbbbb
//     0x704988
//   w162_water_get_ground_level_ws
//     _ZN11CWaterLevel17GetGroundLevel_WSERK7CVectorPfP7ColDataf
//     0x6C0028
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

namespace wave162 {

constexpr size_t kVecSize = 0x20;
constexpr size_t kColSize = 0x60;
constexpr size_t kEntSize = 0x20;
constexpr size_t kPosSize = 0x20;
constexpr size_t kLevelSize = 0x10;
constexpr size_t kColDataSize = 0x10;
enum Claim { kWeapon = 0, kGround = 1 };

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

alignas(8) static unsigned char g_start[2][kVecSize];
alignas(8) static unsigned char g_end[2][kVecSize];
alignas(8) static unsigned char g_col[2][kColSize];
alignas(8) static unsigned char g_ent[2][kEntSize];
alignas(8) static unsigned char g_ignore[2][kEntSize];
alignas(8) static unsigned char g_pos[2][kPosSize];
alignas(8) static unsigned char g_level[2][kLevelSize];
alignas(8) static unsigned char g_colData[2][kColDataSize];
void* g_entitySlot[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kWeapon;
int g_lastRet = 0;
// Argumen klaim saat ini (di-seed ulang per skrip).
int g_curWeaponType = 22;
void* g_curIgnore = nullptr;
bool g_curBools[7] = {true, false, true, false,
                      true, false, true};
void* g_curLevel = nullptr;
void* g_curColData = nullptr;
uint32_t g_curRangeBits = 0;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int worldRet = 1;
    int lineRet = 1;
    float colZ = 3.25f;
    int entSel = 0; // -1 null, 0 ENT, 1 sentinel
};
Preset g_pre;
int g_handleCount = 0, g_oilCount = 0, g_worldCount = 0,
    g_lineCount = 0;

void setF32At(unsigned char* base, size_t off, float v) {
    std::memcpy(base + off, &v, 4);
}
void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, 4);
}
uint32_t u32At(unsigned char* base, size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, base + off, 4);
    return v;
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    fillPattern(g_start[side], kVecSize, 1);
    setF32At(g_start[side], 0, 1.5f);
    setF32At(g_start[side], 4, -2.25f);
    setF32At(g_start[side], 8, 10.0f);
    fillPattern(g_end[side], kVecSize, 2);
    setF32At(g_end[side], 0, 100.0f);
    setF32At(g_end[side], 4, 200.0f);
    setF32At(g_end[side], 8, -50.0f);
    fillPattern(g_col[side], kColSize, 3);
    fillPattern(g_ent[side], kEntSize, 4);
    fillPattern(g_ignore[side], kEntSize, 5);
    g_entitySlot[side] = g_ignore[side];
    fillPattern(g_pos[side], kPosSize, 6);
    setF32At(g_pos[side], 0, 1.5f);
    setF32At(g_pos[side], 4, -2.25f);
    setF32At(g_pos[side], 8, 10.0f);
    fillPattern(g_level[side], kLevelSize, 7);
    setF32At(g_level[side], 4, -777.0f);
    fillPattern(g_colData[side], kColDataSize, 8);
    g_colData[side][4] = 0x11;
    g_colData[side][5] = 0x22;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (p == g_start[g_side]) return "START";
    if (p == g_end[g_side]) return "END";
    if (p == g_col[g_side]) return "COL";
    if (p == &g_entitySlot[g_side]) return "ENTITYSLOT";
    if (p == g_ent[g_side]) return "ENT";
    if (p == g_ignore[g_side]) return "IGNORE";
    if (p == g_pos[g_side]) return "POS";
    if (p == g_level[g_side] + 4) return "LEVEL";
    if (p == g_colData[g_side] + 4) return "COLDATA";
    return "asing";
}
std::string snap() {
    return "startHash=" + hashBytes(g_start[g_side], kVecSize) +
           ",endHash=" + hashBytes(g_end[g_side], kVecSize) +
           ",colHash=" + hashBytes(g_col[g_side], kColSize) +
           ",entity=" + ptrTag(g_entitySlot[g_side]) +
           ",ignoreHash=" + hashBytes(g_ignore[g_side], kEntSize) +
           ",posHash=" + hashBytes(g_pos[g_side], kPosSize) +
           ",level=" + hex32(u32At(g_level[g_side], 4)) +
           ",surf=" + num(g_colData[g_side][4]) +
           ",piece=" + num(g_colData[g_side][5]);
}
void dumpWeaponState() {
    out("state handle=" + num(g_handleCount) +
        " oil=" + num(g_oilCount) +
        " world=" + num(g_worldCount) +
        " ret=" + num(g_lastRet) + " " + snap());
}
void dumpGroundState() {
    out("state line=" + num(g_lineCount) +
        " ret=" + num(g_lastRet) + " " + snap());
}
void invokeClaim() {
    g_inClaim = true;
    if (g_curClaim == kWeapon) {
        using Fn = int (*)(void*, void*, void*, void**, int, void*,
                           bool, bool, bool, bool, bool, bool,
                           bool);
        g_lastRet = reinterpret_cast<Fn>(g_claimFn[kWeapon][g_side])(
            g_start[g_side], g_end[g_side], g_col[g_side],
            &g_entitySlot[g_side], g_curWeaponType, g_curIgnore,
            g_curBools[0], g_curBools[1], g_curBools[2],
            g_curBools[3], g_curBools[4], g_curBools[5],
            g_curBools[6]);
    } else {
        using Fn = int (*)(void*, void*, void*, float);
        float range = 0.0f;
        std::memcpy(&range, &g_curRangeBits, 4);
        g_lastRet = reinterpret_cast<Fn>(g_claimFn[kGround][g_side])(
            g_pos[g_side], g_curLevel, g_curColData, range);
    }
    g_inClaim = false;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-15, 21-23, 31-34. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: case 22:
        g_start[g_side][0] ^= 0xFF;
        break;
    case 12:
        g_end[g_side][0] ^= 0xFF;
        break;
    case 13:
        g_col[g_side][0x50] ^= 0xFF;
        break;
    case 14:
        g_entitySlot[g_side] = g_ignore[g_side];
        break;
    case 31:
        g_pos[g_side][0] ^= 0xFF;
        break;
    case 32:
        setF32At(g_level[g_side], 4, 999.0f);
        break;
    case 33:
        g_colData[g_side][4] = 0xEE;
        g_colData[g_side][5] = 0xDD;
        break;
    case 15: case 21: case 23: case 34: { // reentransi klaim
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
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
void* entWritten() {
    return g_pre.entSel < 0
               ? nullptr
               : g_pre.entSel > 0
                     ? reinterpret_cast<void*>((uintptr_t)0xDEAD0000u)
                     : static_cast<void*>(g_ent[g_side]);
}

int rec_HandleGunShot(void* start, void* end) {
    if (!recActive()) return 0;
    ++g_handleCount;
    g_inRecorder = true;
    out("HandleGunShot[sink](start=" + ptrTag(start) +
        ",end=" + ptrTag(end) + ",ret=1638," + snap() + ")");
    g_inRecorder = false;
    if (g_handleCount == 1) tryMutate({11, 13, 14, 15});
    return 1638;
}
int rec_GunShotSetsOilOnFire(void* start, void* end) {
    if (!recActive()) return 0;
    ++g_oilCount;
    g_inRecorder = true;
    out("GunShotSetsOilOnFire[sink](start=" + ptrTag(start) +
        ",end=" + ptrTag(end) + ",ret=1365," + snap() + ")");
    g_inRecorder = false;
    if (g_oilCount == 1) tryMutate({12, 21});
    return 1365;
}
// Bool register dicatat int penuh, bool stack
// sebagai byte (slot stack strb kedua sisi).
int rec_WorldProcessLineOfSight(void* start, void* end, void* col,
                                void** entity, int b1, int b2,
                                int b3, int b4, unsigned char b5,
                                unsigned char b6, unsigned char b7,
                                unsigned char b8) {
    if (!recActive()) return 0;
    ++g_worldCount;
    void* written = entWritten();
    g_inRecorder = true;
    out("WorldProcessLineOfSight[sink](start=" + ptrTag(start) +
        ",end=" + ptrTag(end) + ",col=" + ptrTag(col) +
        ",entity=" +
        std::string(entity ? ptrTag(entity) : "NULL") +
        ",entityIn=" +
        std::string(entity ? ptrTag(*entity) : "NULL") +
        ",bools=" + num(b1) + "/" + num(b2) + "/" + num(b3) +
        "/" + num(b4) + "/" + num(b5) + "/" + num(b6) + "/" +
        num(b7) + "/" + num(b8) +
        ",entWritten=" + ptrTag(written) +
        ",ret=" + num(g_pre.worldRet) + "," + snap() + ")");
    g_inRecorder = false;
    if (col) fillPattern(static_cast<unsigned char*>(col), 0x40, 77);
    if (entity) *entity = written;
    if (g_worldCount == 1) tryMutate({22, 23});
    return g_pre.worldRet;
}
int rec_ProcessVerticalLine(const void* start, float range,
                            void* colPoint, void** entity, int a,
                            int b, int c, int d, int e, int f,
                            void* poly) {
    if (!recActive()) return 0;
    ++g_lineCount;
    uint32_t sbits[3] = {0, 0, 0};
    if (start) std::memcpy(sbits, start, sizeof sbits);
    uint32_t rbits = 0;
    std::memcpy(&rbits, &range, 4);
    void* written = entWritten();
    g_inRecorder = true;
    out("ProcessVerticalLine[sink](start=" +
        std::string(start ? "STACK" : "NULL") +
        ",sx=" + hex32(sbits[0]) + ",sy=" + hex32(sbits[1]) +
        ",sz=" + hex32(sbits[2]) + ",range=" + hex32(rbits) +
        ",col=" + std::string(colPoint ? "STACK" : "NULL") +
        ",ent=" + std::string(entity ? "STACK" : "NULL") +
        ",bools=" + num(a) + "/" + num(b) + "/" + num(c) + "/" +
        num(d) + "/" + num(e) + "/" + num(f) +
        ",poly=" + ptrTag(poly) +
        ",entWritten=" + ptrTag(written) +
        ",ret=" + num(g_pre.lineRet) + "," + snap() + ")");
    g_inRecorder = false;
    // Isi awal colPoint/entity tidak dibaca
    // (stack orig tak terinisialisasi); perekam
    // selalu menulis pola penuh + entity preset.
    if (colPoint) {
        unsigned char* cp = static_cast<unsigned char*>(colPoint);
        fillPattern(cp, 0x40, 77);
        setF32At(cp, 8, g_pre.colZ);
        cp[0x23] = 0xAB;
        cp[0x24] = 0xCD;
    }
    if (entity) *entity = written;
    if (g_lineCount == 1) tryMutate({31, 32, 33, 34});
    return g_pre.lineRet;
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
        "_ZN7CWeapon18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
        "RP7CEntity11eWeaponTypeS6_bbbbbbb",
        "_ZN11CWaterLevel17GetGroundLevel_WSERK7CVectorPfP7ColDataf"};
    const uintptr_t addr[2] = {0x704988u, 0x6C0028u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w162 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(g_claimFn[i][0]) ==
                       base + addr[i];
    c.check(ok, "w162 orig alamat ledger");
    if (!ok) return false;
    // Slot GOT fungsi orig harus menunjuk target
    // ledger persis sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x8401F8) ==
             reinterpret_cast<void*>(base + 0x6C23EC) &&
         *reinterpret_cast<void**>(base + 0x840FF8) ==
             reinterpret_cast<void*>(base + 0x6E20D8) &&
         *reinterpret_cast<void**>(base + 0x843650) ==
             reinterpret_cast<void*>(base + 0x508C7C) &&
         *reinterpret_cast<void**>(base + 0x840FE0) ==
             reinterpret_cast<void*>(base + 0x50A700);
    c.check(ok, "w162 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    auto patchSink = [&](const char* name, void* value,
                         int found[2]) {
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                name, std::string("rev_") + name};
            for (const std::string& n : names) {
                for (void** slot : findGotSlots(g_claimFn[0][side],
                                                n.c_str())) {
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
    requireSink("_ZN6CBirds13HandleGunShotEPK7CVectorS2_",
                reinterpret_cast<void*>(&rec_HandleGunShot),
                "w162 slot GOT HandleGunShot");
    requireSink("_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_",
                reinterpret_cast<void*>(&rec_GunShotSetsOilOnFire),
                "w162 slot GOT GunShotSetsOilOnFire");
    requireSink("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_"
                "R9CColPointRP7CEntitybbbbbbbb",
                reinterpret_cast<void*>(
                    &rec_WorldProcessLineOfSight),
                "w162 slot GOT WorldProcessLineOfSight");
    requireSink("_ZN6CWorld19ProcessVerticalLineERK7CVectorf"
                "R9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
                reinterpret_cast<void*>(&rec_ProcessVerticalLine),
                "w162 slot GOT ProcessVerticalLine");
    c.check(ok, "w162 GOT patch wave162");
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
        g_handleCount = g_oilCount = g_worldCount = g_lineCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        g_curWeaponType = 22;
        g_curIgnore = g_ignore[side];
        const bool bools[7] = {true, false, true, false,
                               true, false, true};
        for (int i = 0; i < 7; ++i) g_curBools[i] = bools[i];
        g_curLevel = g_level[side] + 4;
        g_curColData = g_colData[side] + 4;
        float range = 30.0f;
        std::memcpy(&g_curRangeBits, &range, 4);
        g_lastRet = -999;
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

void setBools(bool b1, bool b2, bool b3, bool b4, bool b5,
              bool see, bool shoot) {
    g_curBools[0] = b1;
    g_curBools[1] = b2;
    g_curBools[2] = b3;
    g_curBools[3] = b4;
    g_curBools[4] = b5;
    g_curBools[5] = see;
    g_curBools[6] = shoot;
}

void runWeapon(dt::Ctx& c) {
    g_curClaim = kWeapon;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpWeaponState();
    };
    // Dasar bools 1/0/1/0/1 see=0 shoot=1:
    // Handle, Oil, World bools 1/0/1/0/1/0/1/1,
    // entity IGNORE -> ENT, ret 1; panggilan
    // kedua tanpa seed ulang sama.
    script(c,
           {"HandleGunShot[sink](start=START,end=END,ret=1638,",
            "GunShotSetsOilOnFire[sink](start=START,end=END,"
            "ret=1365,",
            "WorldProcessLineOfSight[sink](start=START,end=END,"
            "col=COL,entity=ENTITYSLOT,entityIn=IGNORE,"
            "bools=1/0/1/0/1/0/1/1,entWritten=ENT,ret=1,",
            "state handle=2 oil=2 world=2 ret=1 "},
           {"asing", "ProcessVerticalLine[sink]"},
           "w162 weapon dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Bukti tukar see/shoot: see=1/shoot=0 ->
    // keluar seeThrough=0 shootThrough=0 extra=1;
    // see=1/shoot=1 -> 0/1/1; see=0/shoot=0 ->
    // 0/0/1. seeThrough tidak pernah diteruskan.
    script(c,
           {"bools=1/0/1/0/1/0/0/1,",
            "bools=1/0/1/0/1/0/1/1,",
            "state handle=3 oil=3 world=3 ret=1 "},
           {"asing", "bools=1/0/1/0/1/1/"},
           "w162 weapon tukar see shoot", [&](int side) {
               setBools(true, false, true, false, true, true,
                        false);
               invoke(side);
               seedAll(side);
               setBools(true, false, true, false, true, true,
                        true);
               invoke(side);
               seedAll(side);
               setBools(true, false, true, false, true, false,
                        false);
               invoke(side);
           });
    // Bool varian semua 0 / semua 1 + weaponType
    // -1/INT_MAX + ignore NULL/SENTINEL diabaikan.
    script(c,
           {"bools=0/0/0/0/0/0/0/1,",
            "bools=1/1/1/1/1/0/1/1,",
            "state handle=2 oil=2 world=2 ret=1 "},
           {"asing"},
           "w162 weapon bool varian", [&](int side) {
               setBools(false, false, false, false, false, false,
                        false);
               g_curWeaponType = -1;
               g_curIgnore = nullptr;
               invoke(side);
               seedAll(side);
               setBools(true, true, true, true, true, true, true);
               g_curWeaponType = 2147483647;
               g_curIgnore =
                   reinterpret_cast<void*>((uintptr_t)0xDEAD0000u);
               invoke(side);
           });
    // Hasil tail mentah 0/2/-1/0x100 + entity
    // preset null/sentinel ditulis perekam.
    script(c,
           {"entWritten=NULL,ret=0,", "entWritten=SENTINEL,ret=2,",
            "ret=-1,", "ret=256,",
            "state handle=4 oil=4 world=4 ret=256 "},
           {"asing"},
           "w162 weapon hasil varian", [&](int side) {
               g_pre.worldRet = 0;
               g_pre.entSel = -1;
               invoke(side);
               seedAll(side);
               g_pre.worldRet = 2;
               g_pre.entSel = 1;
               invoke(side);
               seedAll(side);
               g_pre.worldRet = -1;
               invoke(side);
               seedAll(side);
               g_pre.worldRet = 0x100;
               invoke(side);
           });
    // Mutasi 11 byte start di Handle, 12 byte end
    // di Oil, 13 byte col +0x50 di Handle, 14
    // entity IGNORE di Handle ditimpa preset.
    script(c,
           {"mutasi(mode=11)",
            "state handle=1 oil=1 world=1 ret=1 "},
           {"asing"}, "w162 weapon mutasi 11",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=12)",
            "state handle=1 oil=1 world=1 ret=1 "},
           {"asing"}, "w162 weapon mutasi 12",
           [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=13)",
            "state handle=1 oil=1 world=1 ret=1 "},
           {"asing"}, "w162 weapon mutasi 13",
           [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=14)", "entityIn=IGNORE,",
            "state handle=1 oil=1 world=1 ret=1 "},
           {"asing"}, "w162 weapon mutasi 14",
           [&](int side) {
               g_entitySlot[side] = g_ent[side];
               g_pre.mutateMode = 14;
               invoke(side);
           });
    // Reentransi di Handle / Oil / World:
    // bersarang penuh 3 sink, luar lanjut.
    script(c,
           {"mutasi(mode=15)", "reentransi-selesai",
            "state handle=2 oil=2 world=2 ret=1 "},
           {"asing"}, "w162 weapon reentransi handle",
           [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=21)", "reentransi-selesai",
            "state handle=2 oil=2 world=2 ret=1 "},
           {"asing"}, "w162 weapon reentransi oil",
           [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    // Mutasi 22 byte start di World.
    script(c,
           {"mutasi(mode=22)",
            "state handle=1 oil=1 world=1 ret=1 "},
           {"asing"}, "w162 weapon mutasi 22",
           [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=23)", "reentransi-selesai",
            "state handle=2 oil=2 world=2 ret=1 "},
           {"asing"}, "w162 weapon reentransi world",
           [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
}

void runGround(dt::Ctx& c) {
    g_curClaim = kGround;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpGroundState();
    };
    // Dasar sukses: start (1.5,-2.25,40), range
    // -30, bools 1/0/0/0/1/0, poly NULL, level
    // 3.25, surface 0xAB piece 0xCD; panggilan
    // kedua tanpa seed ulang.
    script(c,
           {"ProcessVerticalLine[sink](start=STACK,"
            "sx=3fc00000,sy=c0100000,sz=42200000,"
            "range=c1f00000,col=STACK,ent=STACK,"
            "bools=1/0/0/0/1/0,poly=NULL,entWritten=ENT,ret=1,",
            "state line=2 ret=1 "},
           {"asing", "HandleGunShot[sink]"},
           "w162 ground dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Gerbang x: -3000 sektor 0 lolos, 2975
    // sektor 119 lolos, 3025 sektor 120 gagal,
    // -3025 sektor -1 gagal; gagal tanpa sink,
    // level/colData bertahan.
    script(c,
           {"state line=2 ret=0 "},
           {"asing"},
           "w162 ground gate x", [&](int side) {
               setF32At(g_pos[side], 0, -3000.0f);
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 0, 2975.0f);
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 0, 3025.0f);
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 0, -3025.0f);
               invoke(side);
           });
    // Gerbang y sama; x gagal + y NaN tetap
    // gagal tanpa sink (y tidak menentukan).
    script(c,
           {"state line=2 ret=0 "},
           {"asing"},
           "w162 ground gate y", [&](int side) {
               setF32At(g_pos[side], 4, -3000.0f);
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 4, 2975.0f);
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 4, 3025.0f);
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 0, 3025.0f);
               setU32At(g_pos[side], 4, 0x7FC00000u); // NaN y
               invoke(side);
           });
    // NaN x/y: fcvtms NaN = 0 sektor lolos ke
    // sink. inf/-inf/1e30/-1e30: saturasi
    // fcvtms, unsigned hi, gate gagal tanpa sink.
    script(c,
           {"state line=2 ret=1 "},
           {"asing"},
           "w162 ground nan lolos", [&](int side) {
               setU32At(g_pos[side], 0, 0x7FC00000u); // NaN x
               invoke(side);
               seedAll(side);
               setU32At(g_pos[side], 4, 0x7FC00000u); // NaN y
               invoke(side);
           });
    script(c,
           {"state line=0 ret=0 "},
           {"[sink]"},
           "w162 ground inf gate", [&](int side) {
               setU32At(g_pos[side], 0, 0x7F800000u); // inf x
               invoke(side);
               seedAll(side);
               setU32At(g_pos[side], 0, 0xFF800000u); // -inf x
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 4, 1.0e30f);
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 4, -1.0e30f);
               invoke(side);
           });
    // Bit0 mati (0/2/0x100/-2): return 0, level/
    // colData bertahan walau perekam menulis pola.
    // Bit0 menyala (3/0x101/-1): return 1 persis.
    script(c,
           {"state line=4 ret=0 "},
           {},
           "w162 ground gagal", [&](int side) {
               for (int r : {0, 2, 0x100, -2}) {
                   seedAll(side);
                   g_pre.lineRet = r;
                   invoke(side);
               }
           });
    script(c,
           {"state line=3 ret=1 "},
           {},
           "w162 ground bit0 varian", [&](int side) {
               for (int r : {3, 0x101, -1}) {
                   seedAll(side);
                   g_pre.lineRet = r;
                   invoke(side);
               }
           });
    // pColData null sukses + gagal + gate gagal;
    // pfLevel null jalur gagal + gate saja.
    script(c,
           {"state line=2 ret=0 "},
           {},
           "w162 ground coldata null", [&](int side) {
               g_curColData = nullptr;
               invoke(side);
               g_pre.lineRet = 0;
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 0, 3025.0f);
               invoke(side);
           });
    script(c,
           {"state line=1 ret=0 "},
           {},
           "w162 ground level null gagal", [&](int side) {
               g_curLevel = nullptr;
               g_pre.lineRet = 0;
               invoke(side);
               seedAll(side);
               setF32At(g_pos[side], 0, 3025.0f);
               g_pre.lineRet = 1;
               invoke(side);
           });
    // Entity preset null/sentinel ditulis perekam,
    // diabaikan badan. colZ varian disalin persis.
    script(c,
           {"entWritten=NULL,", "entWritten=SENTINEL,",
            "state line=2 ret=1 "},
           {},
           "w162 ground entity varian", [&](int side) {
               g_pre.entSel = -1;
               invoke(side);
               seedAll(side);
               g_pre.entSel = 1;
               invoke(side);
           });
    script(c,
           {"level=00000000,", "level=80000000,",
            "level=7f800000,", "level=ff800000,",
            "state line=4 ret=1 "},
           {},
           "w162 ground colz varian", [&](int side) {
               const uint32_t bits[4] = {0x00000000u, 0x80000000u,
                                         0x7F800000u, 0xFF800000u};
               for (uint32_t b : bits) {
                   seedAll(side);
                   std::memcpy(&g_pre.colZ, &b, 4);
                   invoke(side);
               }
           });
    // Range varian: -0/0/negatif/NaN/inf
    // diteruskan -range persis; pos z inf.
    script(c,
           {"range=00000000,", "range=80000000,",
            "range=40a00000,", "state line=5 ret=1 "},
           {"asing"},
           "w162 ground range varian", [&](int side) {
               g_curRangeBits = 0x80000000u; // range -0
               invoke(side);
               seedAll(side);
               g_curRangeBits = 0x00000000u; // range 0
               invoke(side);
               seedAll(side);
               g_curRangeBits = 0xC0A00000u; // range -5
               invoke(side);
               seedAll(side);
               g_curRangeBits = 0x7FC00000u; // range NaN
               invoke(side);
               seedAll(side);
               setU32At(g_pos[side], 8, 0x7F800000u); // inf z
               g_curRangeBits = 0x7F800000u;          // range inf
               invoke(side);
           });
    // Mutasi 31 byte pos di sink, 32 level 999
    // ditimpa salinan, 33 surface/piece ditimpa,
    // 34 reentransi di sink.
    script(c,
           {"mutasi(mode=31)", "sx=3fc00000,",
            "state line=1 ret=1 "},
           {},
           "w162 ground mutasi 31", [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=32)", "level=40500000,",
            "state line=1 ret=1 "},
           {},
           "w162 ground mutasi 32", [&](int side) {
               g_pre.mutateMode = 32;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=33)", "surf=171,", "piece=205,",
            "state line=1 ret=1 "},
           {},
           "w162 ground mutasi 33", [&](int side) {
               g_pre.mutateMode = 33;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=34)", "reentransi-selesai",
            "state line=2 ret=1 "},
           {"asing"},
           "w162 ground reentransi", [&](int side) {
               g_pre.mutateMode = 34;
               invoke(side);
           });
}

} // namespace wave162

// ------------------------------------------------------------- case
DT_TEST(wave162, w162_weapon_process_line_of_sight,
        "_ZN7CWeapon18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntity11eWeaponTypeS6_bbbbbbb") {
    using namespace wave162;
    Sides sides;
    if (!setup(c, sides)) return;
    runWeapon(c);
}

DT_TEST(wave162, w162_water_get_ground_level_ws,
        "_ZN11CWaterLevel17GetGroundLevel_WSERK7CVectorPfP7ColDataf") {
    using namespace wave162;
    Sides sides;
    if (!setup(c, sides)) return;
    runGround(c);
}
