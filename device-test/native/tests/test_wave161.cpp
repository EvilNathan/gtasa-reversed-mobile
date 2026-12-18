// Differential A/B wave 161: audit ulang sisa
// sesudah wave160 menilai ulang kantong
// blanket-label (preseden wave140-160) dan
// jujur -- CWaterLevel::RenderAndEmptyRender
// Buffer (120, TU asal Vehicles/WaterLevel.cpp,
// rev source/game/Core/WaterLevel.cpp) +
// CGlass::RenderHiLightPolys (164, TU asal
// Renderer/glass.cpp, rev source/game/Renderer/
// Glass.cpp) = 2 simbol, 284 byte, 2 badan,
// 2 case. HEAD 71be41a (wave160), verified
// 12.636/18.265 (69,18%), cases 15.355, ADB
// offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.309 baris / 1.285 nama
// unik / 887.800 byte, semuanya `reversed`;
// sesudah file ini 1.307 / 1.283 / 887.516,
// cases 15.355 -> 15.357. Rekonsiliasi: klaim
// DT_TEST menutup 16.956 baris (12.636 verified
// + 4.320 reversed menunggu lulus perangkat);
// sesudah file ini 16.958 (12.636 + 4.322).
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
// blanket WaterLevel dan CGlass di daftar
// hindari wave39-160; RenderAndEmptyRenderBuffer
// hanya kandidat wave160 yang kalah mahal dari
// BreakableDestructor, bukan ditolak permanen,
// RenderHiLightPolys hanya label keluarga
// CGlass + kandidat wave160 -- tidak pernah
// ditolak per simbol direct-bl/gate): kedua
// badan adalah flush temp-buffer daun, bukan
// orkestrasi WaterLevel/CGlass. RenderAndEmpty
// tepat 4 sink PLT: TempBufferVerticesStored
// == 0 -> tanpa sink, tetapi kedua counter
// TETAP direset 0; != 0 (termasuk negatif) ->
// LittleTest(), RwIm3DTransform(TempVertex
// Buffer, (uint32)vertices DIMUAT ULANG sesudah
// LittleTest, nullptr, 1) hasil null -> lewati
// gambar; selain itu RwIm3DRenderIndexed
// Primitive(3, TempBufferRenderIndexList,
// indices DIMUAT sesudah Transform) lalu
// RwIm3DEnd(); kedua counter direset 0 di semua
// jalur. RenderHiLight tepat 4 sink PLT:
// TempBufferVerticesStoredHiLight == 0 ->
// return tanpa sink dan indicesHi TIDAK
// direset; != 0 -> RwRenderStateSet(10, 2),
// RwRenderStateSet(11, 2), gpShadowExplosionTex
// DIMUAT SESUDAH kedua render state itu lalu
// kata pertamanya (raster) diteruskan
// RwRenderStateSet(1, raster), RwIm3DTransform
// (TempVertexBuffer, (uint32)verticesHi DIMUAT
// ULANG, nullptr, 1) null -> lewati gambar;
// selain itu RwIm3DRenderIndexedPrimitive(3,
// TempBufferRenderIndexList, indicesHi DIMUAT
// sesudah Transform) + RwIm3DEnd(); kedua
// counter HiLight direset 0 sesudah jalur
// bukan-kosong. Seluruh kedua badan teramati
// persis di perekam GOT kedua DSO + global
// di-seed in-place per sisi + fabrikasi texture
// per sisi. Isi seberang sink (LittleTest/
// RwRenderStateSet/RwIm3D* sungguhan, termasuk
// hasil kembali preset perekam yang diabaikan
// badan) tidak diklaim. Isi TempVertexBuffer/
// TempBufferRenderIndexList tidak ditulis badan
// (hash kepala buffer di oracle; hanya alamatnya
// diteruskan sink). gpShadowExplosionTex null
// hanya diskrip di jalur kosong (jalur
// bukan-kosong deref null -- crash, tidak
// diskrip), begitu pula texture null.
//
// Bukti badan + DUA divergensi terbukti disasm
// ab39a4ce, keduanya di-fix gelombang ini
// (TERAMATI disasm/dynsym/relokasi libGTASA.so
// ab39a4ce di samptest, alamat+ukuran sama
// ledger; hash terkunci 12527bfd BELUM TERBUKTI
// untuk rincian slot ini + kompilasi NDK clang
// -O2 -fPIC kedua TU rev): orig RenderAndEmpty
// 0x6BC678: x19=[GOT 0x851A20 -> TempBuffer
// VerticesStored 0xD206FC], ldr w8,[x19] cbz
// ke reset; bl PLT LittleTest (JUMP_SLOT
// 0x8402F0 -> 0x4E0224); w1=[x19] muat ulang,
// x0=[GOT 0x8515C0 -> TempVertexBuffer
// 0xCFE6F8], x2=0 w3=1, bl PLT RwIm3DTransform
// mangled (JUMP_SLOT 0x83D938 -> 0x275D54), cbz
// x0 ke reset; x8=[GOT 0x84AA78 -> TempBuffer
// IndicesStored 0xD206F8], w2=[x8], x1=[GOT
// 0x849E30 -> TempBufferRenderIndexList
// 0xD1E6F8], w0=3, bl PLT RwIm3DRenderIndexed
// Primitive mangled (JUMP_SLOT 0x844190 ->
// 0x275E70), bl PLT RwIm3DEnd mangled (JUMP_
// SLOT 0x83F6A0 -> 0x275E20); str wzr,[x19],
// str wzr,[indices]. DIVERGENSI 1: rev
// FlushTempBuffer memakai > 0 (cmp w8,#1 b.lt)
// sedangkan orig cbz != 0, jadi counter negatif
// orig flush, rev lama tidak. FIX: helper
// bersama FlushTempBuffer > 0 -> != 0 di
// WaterLevel.cpp. Bukti pemanggil inline lain
// tidak berubah menjauhi orig: kesembilan
// salinan inline FlushTempBuffer di TU
// WaterLevel orig semuanya cbz pada counter
// yang sama sebelum bl LittleTest -- RenderWater
// 0x6BC008 + 0x6BC51C, RenderAndEmpty 0x6BC690,
// RenderBoatWakes 0x6BCDE0, RenderHighDetail
// WaterTriangle_OneLayer 0x6BD768, RenderFlat
// WaterTriangle_OneLayer 0x6BDEE0, RenderHigh
// DetailWaterRectangle_OneLayer 0x6BE7F0,
// RenderFlatWaterRectangle_OneLayer 0x6BF20C,
// RenderWakeSegment 0x6BFBB8 (21 situs bl
// LittleTest se-binary dipindai; 9 di TU ini,
// sisanya TU lain dengan counter sendiri).
// Sesudah fix badan rev 112 byte cbz yang sama,
// muat-ulang counter sama persis. Orig
// RenderHiLight 0x6D0CE0: x19=[GOT 0x84D338 ->
// TempBufferVerticesStoredHiLight 0xCE31CC],
// ldr w8,[x19] cbz ret (tanpa reset); render
// state 10/2 + 11/2 via PLT RwRenderStateSet
// (JUMP_SLOT 0x842050 -> 0x27D668); x8=[GOT
// 0x84F800 -> gpShadowExplosionTex 0xCEB1E8],
// ldr x8,[x8], ldr x1,[x8], render state 1;
// w1=[x19] muat ulang, Transform(TempVertex
// Buffer, w1, 0, 1), cbz ke reset; x8=[GOT
// 0x8512E8 -> TempBufferIndicesStoredHiLight
// 0xCE31C8], w2=[x8], Indexed(3, index list,
// w2), End; str wzr kedua counter HiLight.
// DIVERGENSI 2: rev lama meng-cache nilai
// gpShadowExplosionTex di wrapper sebelum
// renderPolys, jadi mutasi global itu di dalam
// RwRenderStateSet(10, 2) tidak terlihat rev,
// sedangkan orig memuatnya sesudah kedua render
// state. FIX: renderPolys Glass.cpp kini
// menerima alamat global gp*Tex (void* const*)
// dan memuat *slot di titik pakai; saudara
// RenderShatteredPolys 0x6D0D84 + Render
// ReflectionPolys 0x6D0E44 memuat texture
// sebelum sink pertama, jadi timing mereka
// tidak berubah. Sesudah fix badan rev wrapper
// 40 byte tail ke renderPolys lokal (bukan
// klaim) yang memuat *slot sesudah render state
// 10/11 persis orig, counter dimuat ulang di
// Transform/Indexed sama. Asimetri nama sink
// dinyatakan: TU WaterLevel rev mengacu sink
// RwIm3D* nama polos (asm label), TU Glass rev
// + orig nama mangled -- perekam dipasang ke
// semua slot GOT kedua nama di kedua DSO
// (rev dicoba rev_ + nama polos/mangled, semua
// slot bernama itu dipatch dan dipulihkan
// sesudah case; kode lain pemakai slot tidak
// jalan selama case kecuali kode test sendiri
// yang berbagi slot rev -- perekam bukan-klaim
// mengembalikan preset skrip, di luar klaim;
// setup gagal eksplisit bila slot/global rev
// hilang, slot GOT data/fungsi orig tidak
// menunjuk target ledger, atau fn orig bukan
// base+alamat ledger persis). Global orig
// di-seed in-place base+alamat ledger, bukan
// slotnya yang dipatch; rev via revNamedFn
// rev_<nama>; kedua sisi disimpan dan
// dipulihkan utuh sesudah case (counter, gp,
// kepala kedua buffer). Asimetri dinyatakan:
// alamat storage global dan fabrikasi berbeda
// antar sisi secara inheren, perekam hanya
// mencatat tag global/fabrikasi + isi/hash
// persis. Oracle log+state persis + model-check
// hadir/absen per skrip. Host test jujur:
// tests/test_water_level.cpp (counter negatif
// flush + nol reset-tanpa-sink; stub storage
// dobel yang sudah didefinisikan WaterLevel.cpp
// dijadikan extern agar test bisa link lagi)
// dan tests/test_glass.cpp (gp ditukar di dalam
// RwRenderStateSet(10,2) mengubah raster state
// 1; fixture texture dibuat objek berkata-
// pertama raster) -- keduanya hijau.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Water 11 vertices
// ditukar 7 di LittleTest (count Transform 7),
// 12 vertices ditukar 0 di LittleTest (Transform
// tetap dipanggil count 0), 13 indices ditukar
// -3 di Transform (count Indexed -3), 14
// vertices ditukar 99 di Transform (ditimpa
// reset), 15 kedua counter ditukar 55/66 di
// Indexed (End lalu reset menimpa), 16 counter
// ditukar 77/88 di End (reset menimpa), 17
// reentransi RenderAndEmpty di LittleTest
// (bersarang flush+reset, luar Transform count
// muat-ulang 0 + Indexed count 0), 18 reentransi
// di Transform (luar Indexed indices muat-ulang
// 0). Glass 21 gp ditukar TEX1 di render state
// pertama (raster TEX1 yang diteruskan --
// bukti fix divergensi 2), 22 kata pertama TEX0
// ditukar di render state pertama, 23 verticesHi
// ditukar 4 di render state pertama (count
// Transform 4), 24 indicesHi ditukar -5 di
// Transform, 25 counter HiLight ditukar 55/66
// di Indexed, 26 counter ditukar 77/88 di End,
// 27 reentransi RenderHiLight di render state
// pertama (bersarang penuh+reset, luar lanjut
// state 11/1, Transform count 0, Indexed 0),
// 28 reentransi di Transform (luar Indexed
// indicesHi muat-ulang 0), 29 gp ditukar TEX1
// di Transform (tanpa efek, raster sudah
// diteruskan). Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// TextureDatabaseRuntime::FullyLoad 164
// (direct bl LoadFullTexture 0x28582C se-TU di
// dalam loop -- direct-bl tidak diklaim, ditolak
// per simbol gelombang ini), CAEAudioHardware::
// Service 172 (direct bl RescaleChannelVolumes
// 0x46CC48 se-TU + dua loop virtual blr --
// ditolak per simbol), CWeapon::ProcessLineOf
// Sight 172 (BUKAN ditolak: divergensi baru
// TERAMATI gelombang ini -- orig menyimpan
// incoming shootThrough&1 ke slot stack keluar
// ke-2 dan tidak pernah memuat seeThrough,
// sedangkan rev meneruskan seeThrough dan
// mengabaikan shootThrough; kandidat berikut
// dengan fix tukar see/shoot + host test, kalah
// murah dari pasangan temp-buffer ini),
// GetGroundLevel_WS 232 (1 sink sama wave160 +
// gerbang sektor floor, kandidat berikut),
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
// hindari wave39-160 utuh (CCheat selain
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
// RenderHiLightPolys ini, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding
// gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects selain badan daun
// Close wave151/WaterLevel selain GetGroundLevel
// wave160 + RenderAndEmpty ini, CFileLoader,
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
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/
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
// kantong wave92-160 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.307
// ala wave92/111/114/117-161; CWeapon::Process
// LineOfSight 172 (divergensi see/shoot di atas,
// perlu fix tukar + host test), GetGroundLevel_
// WS 232 (sink sama wave160 + gerbang sektor
// floor), TextureDatabaseRuntime::FullyLoad 164
// + CAEAudioHardware::Service 172 tetap ditolak
// direct-bl per simbol gelombang ini,
// SetWorldOnFire 140 + WindowRespondsToExplosion
// 144 + RenderQueue::Initialize 144 +
// Pump_SwapBuffers 88 + SetupRoadsignAtomic 84
// tetap ditolak direct-bl/tail tanpa alasan
// baru, CdStreamOpen 148 tetap mahal loop/OOB,
// HDSkipInputData 16 tetap gate forwarding,
// SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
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
// Unchecked: gpShadowExplosionTex/texture null
// jalur bukan-kosong (crash -- tidak diskrip),
// isi seberang sink tidak diklaim (perekam
// menggantikannya; sink sungguhan dan hasil
// kembali preset yang diabaikan badan), slot
// GOT/global rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w161_water_render_and_empty
//     _ZN11CWaterLevel26RenderAndEmptyRenderBufferEv
//     0x6BC678
//   w161_glass_render_hilight
//     _ZN6CGlass18RenderHiLightPolysEv
//     0x6D0CE0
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

namespace wave161 {

constexpr size_t kVBufHead = 0x60;
constexpr size_t kIBufHead = 0x40;
constexpr size_t kTexSize = 0x20;
enum Claim { kWater = 0, kGlass = 1 };

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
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

alignas(8) static unsigned char g_tex[2][2][kTexSize];
int32_t* g_verts[2] = {nullptr, nullptr};
int32_t* g_indices[2] = {nullptr, nullptr};
int32_t* g_vertsHi[2] = {nullptr, nullptr};
int32_t* g_indicesHi[2] = {nullptr, nullptr};
unsigned char* g_vbuf[2] = {nullptr, nullptr};
unsigned char* g_ibuf[2] = {nullptr, nullptr};
void** g_gpTex[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kWater;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int transformSel = 0; // -1 null, 0 sentinel, 1 small
};
Preset g_pre;
int g_littleCount = 0, g_stateCount = 0, g_transformCount = 0,
    g_indexedCount = 0, g_endCount = 0;

void setPtrAt(unsigned char* base, size_t off, void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
void* ptrAt(unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    if (g_vbuf[side]) fillPattern(g_vbuf[side], kVBufHead, 31);
    if (g_ibuf[side]) fillPattern(g_ibuf[side], kIBufHead, 32);
    for (int i = 0; i < 2; ++i) {
        fillPattern(g_tex[side][i], kTexSize, 33 + i);
        setPtrAt(g_tex[side][i], 0,
                 reinterpret_cast<void*>(
                     (uintptr_t)(i == 0 ? 0x11110000u
                                         : 0x22220000u)));
    }
    if (g_verts[side]) *g_verts[side] = 3;
    if (g_indices[side]) *g_indices[side] = 6;
    if (g_vertsHi[side]) *g_vertsHi[side] = 3;
    if (g_indicesHi[side]) *g_indicesHi[side] = 6;
    if (g_gpTex[side]) *g_gpTex[side] = g_tex[side][0];
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (v == 1) return "ONE";
    if (p == g_vbuf[g_side]) return "VBUF";
    if (p == g_ibuf[g_side]) return "IBUF";
    for (int i = 0; i < 2; ++i)
        if (p == g_tex[g_side][i]) return "TEX" + num(i);
    return "asing";
}
std::string snap() {
    return "verts=" +
           num(g_verts[g_side] ? *g_verts[g_side] : -99999) +
           ",indices=" +
           num(g_indices[g_side] ? *g_indices[g_side] : -99999) +
           ",vertsHi=" +
           num(g_vertsHi[g_side] ? *g_vertsHi[g_side] : -99999) +
           ",indicesHi=" +
           num(g_indicesHi[g_side] ? *g_indicesHi[g_side]
                                   : -99999) +
           ",gp=" +
           ptrTag(g_gpTex[g_side] ? *g_gpTex[g_side] : nullptr) +
           ",tex0word=" +
           hex64((uint64_t)reinterpret_cast<uintptr_t>(
               ptrAt(g_tex[g_side][0], 0))) +
           ",tex1word=" +
           hex64((uint64_t)reinterpret_cast<uintptr_t>(
               ptrAt(g_tex[g_side][1], 0))) +
           ",vbufHash=" +
           (g_vbuf[g_side] ? hashBytes(g_vbuf[g_side], kVBufHead)
                           : std::string("?")) +
           ",ibufHash=" +
           (g_ibuf[g_side] ? hashBytes(g_ibuf[g_side], kIBufHead)
                           : std::string("?")) +
           ",texHash=" + hashBytes(g_tex[g_side][0] + 8,
                                   kTexSize - 8) +
           "/" + hashBytes(g_tex[g_side][1] + 8, kTexSize - 8);
}
void dumpState() {
    out("state little=" + num(g_littleCount) +
        " state=" + num(g_stateCount) +
        " transform=" + num(g_transformCount) +
        " indexed=" + num(g_indexedCount) +
        " end=" + num(g_endCount) + " " + snap());
}
void invokeClaim() {
    g_inClaim = true;
    using Fn = void (*)();
    reinterpret_cast<Fn>(g_claimFn[g_curClaim][g_side])();
    g_inClaim = false;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-18, 21-29. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: *g_verts[g_side] = 7; break;
    case 12: *g_verts[g_side] = 0; break;
    case 13: *g_indices[g_side] = -3; break;
    case 14: *g_verts[g_side] = 99; break;
    case 15:
        *g_verts[g_side] = 55;
        *g_indices[g_side] = 66;
        break;
    case 16:
        *g_verts[g_side] = 77;
        *g_indices[g_side] = 88;
        break;
    case 21: case 29:
        *g_gpTex[g_side] = g_tex[g_side][1];
        break;
    case 22:
        setPtrAt(g_tex[g_side][0], 0,
                 reinterpret_cast<void*>((uintptr_t)0x33330000u));
        break;
    case 23: *g_vertsHi[g_side] = 4; break;
    case 24: *g_indicesHi[g_side] = -5; break;
    case 25:
        *g_vertsHi[g_side] = 55;
        *g_indicesHi[g_side] = 66;
        break;
    case 26:
        *g_vertsHi[g_side] = 77;
        *g_indicesHi[g_side] = 88;
        break;
    case 17: case 18: case 27: case 28: { // reentransi klaim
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

int rec_LittleTest() {
    if (!recActive()) return 0;
    ++g_littleCount;
    g_inRecorder = true;
    out("LittleTest[sink](ret=1638," + snap() + ")");
    g_inRecorder = false;
    if (g_littleCount == 1) tryMutate({11, 12, 17});
    return 1638;
}
int rec_RwRenderStateSet(int state, void* value) {
    if (!recActive()) return 0;
    ++g_stateCount;
    g_inRecorder = true;
    out("RwRenderStateSet[sink](state=" + num(state) +
        ",value=" +
        hex64((uint64_t)reinterpret_cast<uintptr_t>(value)) +
        ",ret=1365," + snap() + ")");
    g_inRecorder = false;
    if (g_stateCount == 1) tryMutate({21, 22, 23, 27});
    return 1365;
}
void* rec_RwIm3DTransform(void* verts, uint32_t count,
                          void* matrix, uint32_t flags) {
    if (!recActive()) return nullptr;
    ++g_transformCount;
    void* ret = g_pre.transformSel < 0
                    ? nullptr
                    : g_pre.transformSel > 0
                          ? reinterpret_cast<void*>((uintptr_t)1)
                          : reinterpret_cast<void*>(
                                (uintptr_t)0xDEAD0000u);
    g_inRecorder = true;
    out("RwIm3DTransform[sink](verts=" + ptrTag(verts) +
        ",count=" + num((long long)count) +
        ",matrix=" + ptrTag(matrix) +
        ",flags=" + num((long long)flags) +
        ",ret=" + ptrTag(ret) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_transformCount == 1) {
        if (g_curClaim == kWater)
            tryMutate({13, 14, 18});
        else
            tryMutate({24, 28, 29});
    }
    return ret;
}
int rec_RwIm3DRenderIndexedPrimitive(int type, void* indices,
                                     int count) {
    if (!recActive()) return 0;
    ++g_indexedCount;
    g_inRecorder = true;
    out("RwIm3DRenderIndexedPrimitive[sink](type=" + num(type) +
        ",indices=" + ptrTag(indices) +
        ",count=" + num(count) + ",ret=1193," + snap() + ")");
    g_inRecorder = false;
    if (g_indexedCount == 1) tryMutate({15, 25});
    return 1193;
}
int rec_RwIm3DEnd() {
    if (!recActive()) return 0;
    ++g_endCount;
    g_inRecorder = true;
    out("RwIm3DEnd[sink](ret=1021," + snap() + ")");
    g_inRecorder = false;
    if (g_endCount == 1) tryMutate({16, 26});
    return 1021;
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
        "_ZN11CWaterLevel26RenderAndEmptyRenderBufferEv",
        "_ZN6CGlass18RenderHiLightPolysEv"};
    const uintptr_t addr[2] = {0x6BC678u, 0x6D0CE0u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w161 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w161 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat ledger,
    // rev rev_<nama>; slot GOT data orig harus
    // menunjuk storage itu sebelum di-seed.
    struct G {
        const char* name;
        uintptr_t origAddr;
        uintptr_t gotSlot;
        void* dst[2];
    };
    G globals[7] = {
        {"TempBufferVerticesStored", 0xD206FCu, 0x851A20u, {}},
        {"TempBufferIndicesStored", 0xD206F8u, 0x84AA78u, {}},
        {"TempVertexBuffer", 0xCFE6F8u, 0x8515C0u, {}},
        {"TempBufferRenderIndexList", 0xD1E6F8u, 0x849E30u, {}},
        {"TempBufferVerticesStoredHiLight", 0xCE31CCu,
         0x84D338u, {}},
        {"TempBufferIndicesStoredHiLight", 0xCE31C8u,
         0x8512E8u, {}},
        {"gpShadowExplosionTex", 0xCEB1E8u, 0x84F800u, {}},
    };
    for (auto& g : globals) {
        g.dst[0] = reinterpret_cast<void*>(base + g.origAddr);
        g.dst[1] = c.revNamedFn(
            (std::string("rev_") + g.name).c_str());
        if (!g.dst[1]) ok = false;
        if (*reinterpret_cast<void**>(base + g.gotSlot) !=
            g.dst[0])
            ok = false;
    }
    c.check(ok, "w161 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    g_verts[0] = (int32_t*)globals[0].dst[0];
    g_verts[1] = (int32_t*)globals[0].dst[1];
    g_indices[0] = (int32_t*)globals[1].dst[0];
    g_indices[1] = (int32_t*)globals[1].dst[1];
    g_vbuf[0] = (unsigned char*)globals[2].dst[0];
    g_vbuf[1] = (unsigned char*)globals[2].dst[1];
    g_ibuf[0] = (unsigned char*)globals[3].dst[0];
    g_ibuf[1] = (unsigned char*)globals[3].dst[1];
    g_vertsHi[0] = (int32_t*)globals[4].dst[0];
    g_vertsHi[1] = (int32_t*)globals[4].dst[1];
    g_indicesHi[0] = (int32_t*)globals[5].dst[0];
    g_indicesHi[1] = (int32_t*)globals[5].dst[1];
    g_gpTex[0] = (void**)globals[6].dst[0];
    g_gpTex[1] = (void**)globals[6].dst[1];
    // Slot GOT fungsi orig harus menunjuk target
    // ledger persis sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x8402F0) ==
             reinterpret_cast<void*>(base + 0x4E0224) &&
         *reinterpret_cast<void**>(base + 0x842050) ==
             reinterpret_cast<void*>(base + 0x27D668) &&
         *reinterpret_cast<void**>(base + 0x83D938) ==
             reinterpret_cast<void*>(base + 0x275D54) &&
         *reinterpret_cast<void**>(base + 0x844190) ==
             reinterpret_cast<void*>(base + 0x275E70) &&
         *reinterpret_cast<void**>(base + 0x83F6A0) ==
             reinterpret_cast<void*>(base + 0x275E20);
    c.check(ok, "w161 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    // Semua slot GOT data bernama global di kedua
    // DSO harus menunjuk storage per sisi.
    for (auto& g : globals) {
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                g.name, std::string("rev_") + g.name};
            int found = 0;
            for (const std::string& n : names)
                for (void** slot : findGotSlots(
                         g_claimFn[0][side], n.c_str())) {
                    ++found;
                    if (*slot != g.dst[side]) ok = false;
                }
            if (found < 1) ok = false;
        }
    }
    c.check(ok, "w161 slot GOT data global kedua DSO");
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
    requireSink({"_Z10LittleTestv"},
                reinterpret_cast<void*>(&rec_LittleTest),
                "w161 slot GOT LittleTest");
    requireSink({"_Z16RwRenderStateSet13RwRenderStatePv"},
                reinterpret_cast<void*>(&rec_RwRenderStateSet),
                "w161 slot GOT RwRenderStateSet");
    // Asimetri nama: TU WaterLevel rev polos,
    // TU Glass rev + orig mangled.
    requireSink({"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11"
                 "RwMatrixTagj",
                 "RwIm3DTransform"},
                reinterpret_cast<void*>(&rec_RwIm3DTransform),
                "w161 slot GOT RwIm3DTransform");
    requireSink({"_Z28RwIm3DRenderIndexedPrimitive15"
                 "RwPrimitiveTypePti",
                 "RwIm3DRenderIndexedPrimitive"},
                reinterpret_cast<void*>(
                    &rec_RwIm3DRenderIndexedPrimitive),
                "w161 slot GOT RwIm3DRenderIndexedPrimitive");
    requireSink({"_Z9RwIm3DEndv", "RwIm3DEnd"},
                reinterpret_cast<void*>(&rec_RwIm3DEnd),
                "w161 slot GOT RwIm3DEnd");
    c.check(ok, "w161 GOT patch wave161");
    return ok;
}

struct SavedGlobals {
    int32_t counters[2][4];
    void* gp[2];
    unsigned char vbuf[2][kVBufHead];
    unsigned char ibuf[2][kIBufHead];
    void save() {
        for (int side = 0; side < 2; ++side) {
            counters[side][0] = *g_verts[side];
            counters[side][1] = *g_indices[side];
            counters[side][2] = *g_vertsHi[side];
            counters[side][3] = *g_indicesHi[side];
            gp[side] = *g_gpTex[side];
            std::memcpy(vbuf[side], g_vbuf[side], kVBufHead);
            std::memcpy(ibuf[side], g_ibuf[side], kIBufHead);
        }
    }
    void restore() {
        for (int side = 0; side < 2; ++side) {
            *g_verts[side] = counters[side][0];
            *g_indices[side] = counters[side][1];
            *g_vertsHi[side] = counters[side][2];
            *g_indicesHi[side] = counters[side][3];
            *g_gpTex[side] = gp[side];
            std::memcpy(g_vbuf[side], vbuf[side], kVBufHead);
            std::memcpy(g_ibuf[side], ibuf[side], kIBufHead);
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
        g_littleCount = g_stateCount = g_transformCount =
            g_indexedCount = g_endCount = 0;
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

void runWater(dt::Ctx& c) {
    g_curClaim = kWater;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    // Dasar verts 3 indices 6: LittleTest,
    // Transform count 3, Indexed type 3 count 6,
    // End, counter 0/0; panggilan kedua tanpa
    // seed ulang tanpa sink.
    script(c,
           {"LittleTest[sink](ret=1638,verts=3,indices=6,",
            "RwIm3DTransform[sink](verts=VBUF,count=3,"
            "matrix=NULL,flags=1,ret=SENTINEL,",
            "RwIm3DRenderIndexedPrimitive[sink](type=3,"
            "indices=IBUF,count=6,",
            "state little=1 state=0 transform=1 indexed=1 "
            "end=1 verts=0,indices=0,vertsHi=3,indicesHi=6,"
            "gp=TEX0,"},
           {"asing", "RwRenderStateSet[sink]"},
           "w161 water dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Verts 0 indices 9: tanpa sink, indices
    // TETAP direset 0 (beda jalur kosong Glass).
    script(c,
           {"state little=0 state=0 transform=0 indexed=0 "
            "end=0 verts=0,indices=0,"},
           {"[sink]"},
           "w161 water kosong", [&](int side) {
               *g_verts[side] = 0;
               *g_indices[side] = 9;
               invoke(side);
           });
    // Verts negatif flush (bukti fix cbz):
    // count uint32 persis, indices negatif lolos.
    script(c,
           {"RwIm3DTransform[sink](verts=VBUF,"
            "count=4294967295,",
            "count=2147483648,",
            "RwIm3DRenderIndexedPrimitive[sink](type=3,"
            "indices=IBUF,count=-2,",
            "state little=2 state=0 transform=2 indexed=2 "
            "end=2 verts=0,indices=0,"},
           {"asing"},
           "w161 water negatif", [&](int side) {
               *g_verts[side] = -1;
               *g_indices[side] = -2;
               invoke(side);
               seedAll(side);
               *g_verts[side] = -2147483647 - 1;
               invoke(side);
           });
    // Transform null: tanpa Indexed/End, reset.
    // Transform hasil kecil 1: gambar lanjut.
    script(c,
           {"ret=NULL,", "ret=ONE,",
            "state little=2 state=0 transform=2 indexed=1 "
            "end=1 verts=0,indices=0,"},
           {"asing"},
           "w161 water transform hasil", [&](int side) {
               g_pre.transformSel = -1;
               invoke(side);
               seedAll(side);
               g_pre.transformSel = 1;
               invoke(side);
           });
    // Indices 0 / INT_MAX diteruskan persis.
    script(c,
           {"indices=IBUF,count=0,",
            "indices=IBUF,count=2147483647,",
            "state little=2 state=0 transform=2 indexed=2 "
            "end=2 verts=0,indices=0,"},
           {},
           "w161 water indices varian", [&](int side) {
               *g_indices[side] = 0;
               invoke(side);
               seedAll(side);
               *g_indices[side] = 2147483647;
               invoke(side);
           });
    // Mutasi 11 verts 7 di LittleTest: count
    // Transform muat-ulang 7.
    script(c,
           {"mutasi(mode=11)",
            "RwIm3DTransform[sink](verts=VBUF,count=7,",
            "state little=1 state=0 transform=1 indexed=1 "
            "end=1 verts=0,indices=0,"},
           {},
           "w161 water mutasi 11", [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12 verts 0 di LittleTest: Transform
    // tetap dipanggil count 0.
    script(c,
           {"mutasi(mode=12)",
            "RwIm3DTransform[sink](verts=VBUF,count=0,",
            "state little=1 state=0 transform=1 indexed=1 "
            "end=1 verts=0,indices=0,"},
           {},
           "w161 water mutasi 12", [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13 indices -3 di Transform.
    script(c,
           {"mutasi(mode=13)", "indices=IBUF,count=-3,",
            "state little=1 state=0 transform=1 indexed=1 "
            "end=1 verts=0,indices=0,"},
           {},
           "w161 water mutasi 13", [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    // Mutasi 14 verts 99 di Transform: reset
    // menimpa.
    script(c,
           {"mutasi(mode=14)",
            "state little=1 state=0 transform=1 indexed=1 "
            "end=1 verts=0,indices=0,"},
           {},
           "w161 water mutasi 14", [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
    // Mutasi 15 counter 55/66 di Indexed, 16
    // counter 77/88 di End: reset menimpa.
    script(c,
           {"mutasi(mode=15)",
            "state little=1 state=0 transform=1 indexed=1 "
            "end=1 verts=0,indices=0,"},
           {},
           "w161 water mutasi 15", [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=16)",
            "state little=1 state=0 transform=1 indexed=1 "
            "end=1 verts=0,indices=0,"},
           {},
           "w161 water mutasi 16", [&](int side) {
               g_pre.mutateMode = 16;
               invoke(side);
           });
    // Reentransi di LittleTest: bersarang flush
    // penuh+reset, luar Transform/Indexed count
    // muat-ulang 0.
    script(c,
           {"mutasi(mode=17)", "reentransi-selesai",
            "RwIm3DTransform[sink](verts=VBUF,count=0,",
            "state little=2 state=0 transform=2 indexed=2 "
            "end=2 verts=0,indices=0,"},
           {"asing"},
           "w161 water reentransi little", [&](int side) {
               g_pre.mutateMode = 17;
               invoke(side);
           });
    // Reentransi di Transform: bersarang penuh,
    // luar Indexed indices muat-ulang 0.
    script(c,
           {"mutasi(mode=18)", "reentransi-selesai",
            "indices=IBUF,count=0,",
            "state little=2 state=0 transform=2 indexed=2 "
            "end=2 verts=0,indices=0,"},
           {"asing"},
           "w161 water reentransi transform", [&](int side) {
               g_pre.mutateMode = 18;
               invoke(side);
           });
}

void runGlass(dt::Ctx& c) {
    g_curClaim = kGlass;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    // Dasar vertsHi 3 indicesHi 6: state 10/2,
    // 11/2, 1/raster TEX0, Transform count 3,
    // Indexed 3/6, End, counter HiLight 0;
    // panggilan kedua indicesHi 9 tanpa sink dan
    // indicesHi BERTAHAN 9.
    script(c,
           {"RwRenderStateSet[sink](state=10,"
            "value=0000000000000002,",
            "RwRenderStateSet[sink](state=11,"
            "value=0000000000000002,",
            "RwRenderStateSet[sink](state=1,"
            "value=0000000011110000,",
            "RwIm3DTransform[sink](verts=VBUF,count=3,"
            "matrix=NULL,flags=1,ret=SENTINEL,",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=9,"
            "gp=TEX0,"},
           {"asing", "LittleTest[sink]"},
           "w161 glass dasar", [&](int side) {
               invoke(side);
               *g_indicesHi[side] = 9;
               invoke(side);
           });
    // Kosong vertsHi 0 indicesHi 9 gp null:
    // tanpa sink, indicesHi + gp bertahan.
    script(c,
           {"state little=0 state=0 transform=0 indexed=0 "
            "end=0 verts=3,indices=6,vertsHi=0,indicesHi=9,"
            "gp=NULL,"},
           {"[sink]"},
           "w161 glass kosong", [&](int side) {
               *g_vertsHi[side] = 0;
               *g_indicesHi[side] = 9;
               *g_gpTex[side] = nullptr;
               invoke(side);
           });
    // VertsHi negatif flush: count uint32 persis,
    // indicesHi negatif lolos.
    script(c,
           {"RwIm3DTransform[sink](verts=VBUF,"
            "count=4294967292,",
            "indices=IBUF,count=-6,",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {"asing"},
           "w161 glass negatif", [&](int side) {
               *g_vertsHi[side] = -4;
               *g_indicesHi[side] = -6;
               invoke(side);
           });
    // Transform null: state+Transform saja,
    // reset. gp preset TEX1: raster TEX1.
    script(c,
           {"ret=NULL,", "value=0000000022220000,",
            "state little=0 state=6 transform=2 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"
            "gp=TEX1,"},
           {"asing"},
           "w161 glass transform hasil + tex1",
           [&](int side) {
               g_pre.transformSel = -1;
               invoke(side);
               seedAll(side);
               *g_gpTex[side] = g_tex[side][1];
               invoke(side);
           });
    // Mutasi 21 gp TEX1 di render state pertama:
    // raster TEX1 diteruskan (bukti fix reload).
    script(c,
           {"mutasi(mode=21)",
            "RwRenderStateSet[sink](state=1,"
            "value=0000000022220000,",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"
            "gp=TEX1,"},
           {"value=0000000011110000"},
           "w161 glass mutasi 21", [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    // Mutasi 22 kata pertama TEX0 ditukar di
    // render state pertama.
    script(c,
           {"mutasi(mode=22)",
            "value=0000000033330000,",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {},
           "w161 glass mutasi 22", [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    // Mutasi 23 vertsHi 4 di render state
    // pertama: count Transform muat-ulang 4.
    script(c,
           {"mutasi(mode=23)",
            "RwIm3DTransform[sink](verts=VBUF,count=4,",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {},
           "w161 glass mutasi 23", [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
    // Mutasi 24 indicesHi -5 di Transform.
    script(c,
           {"mutasi(mode=24)", "indices=IBUF,count=-5,",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {},
           "w161 glass mutasi 24", [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
    // Mutasi 25 counter 55/66 di Indexed, 26
    // counter 77/88 di End: reset menimpa.
    script(c,
           {"mutasi(mode=25)",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {},
           "w161 glass mutasi 25", [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=26)",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {},
           "w161 glass mutasi 26", [&](int side) {
               g_pre.mutateMode = 26;
               invoke(side);
           });
    // Reentransi di render state pertama:
    // bersarang penuh+reset, luar lanjut state
    // 11/1, Transform/Indexed count muat-ulang 0.
    script(c,
           {"mutasi(mode=27)", "reentransi-selesai",
            "RwIm3DTransform[sink](verts=VBUF,count=0,",
            "state little=0 state=6 transform=2 indexed=2 "
            "end=2 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {"asing"},
           "w161 glass reentransi state", [&](int side) {
               g_pre.mutateMode = 27;
               invoke(side);
           });
    // Reentransi di Transform: bersarang penuh,
    // luar Indexed indicesHi muat-ulang 0.
    script(c,
           {"mutasi(mode=28)", "reentransi-selesai",
            "indices=IBUF,count=0,",
            "state little=0 state=6 transform=2 indexed=2 "
            "end=2 verts=3,indices=6,vertsHi=0,indicesHi=0,"},
           {"asing"},
           "w161 glass reentransi transform", [&](int side) {
               g_pre.mutateMode = 28;
               invoke(side);
           });
    // Mutasi 29 gp TEX1 di Transform: raster
    // TEX0 sudah diteruskan, gp akhir TEX1.
    script(c,
           {"mutasi(mode=29)",
            "value=0000000011110000,",
            "state little=0 state=3 transform=1 indexed=1 "
            "end=1 verts=3,indices=6,vertsHi=0,indicesHi=0,"
            "gp=TEX1,"},
           {},
           "w161 glass mutasi 29", [&](int side) {
               g_pre.mutateMode = 29;
               invoke(side);
           });
}

} // namespace wave161

// ------------------------------------------------------------- case
DT_TEST(wave161, w161_water_render_and_empty,
        "_ZN11CWaterLevel26RenderAndEmptyRenderBufferEv") {
    using namespace wave161;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runWater(c);
    saved.restore();
}

DT_TEST(wave161, w161_glass_render_hilight,
        "_ZN6CGlass18RenderHiLightPolysEv") {
    using namespace wave161;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runGlass(c);
    saved.restore();
}
