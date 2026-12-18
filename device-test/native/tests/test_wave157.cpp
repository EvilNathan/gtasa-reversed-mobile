// Differential A/B wave 157: audit ulang sisa
// sesudah wave156 menilai ulang kantong
// blanket-label (preseden wave140-156) dan
// jujur -- CEntity::RenderEffects (140, TU
// asal Core/Entity.cpp, rev
// source/game/Core/Entity.cpp) + CRope::
// Remove (148, TU asal Core/Ropes.cpp, rev
// source/game/Core/Rope.cpp) = 2 simbol,
// 288 byte, 2 badan, 2 case. HEAD c9e8f08
// (wave156), verified 12.636/18.265 (69,18%),
// cases 15.347, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.317 baris / 1.293 nama
// unik / 888.988 byte, semuanya `reversed`;
// sesudah file ini 1.315 / 1.291 / 888.700,
// cases 15.347 -> 15.349. Rekonsiliasi: klaim
// DT_TEST menutup 16.948 baris (12.636 verified
// + 4.312 reversed menunggu lulus perangkat);
// sesudah file ini 16.950 (12.636 + 4.314).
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
// blanket Entity dan CRope/CRopes di daftar
// hindari wave39-156; kedua simbol tidak pernah
// ditolak per simbol -- grep header wave39-156
// kosong untuk RenderEffects dan CRope::Remove):
// badan RenderEffects bukan orkestrasi Entity --
// byte flag this+0x2B bit 0 mati -> ret; model =
// ms_modelInfoPtrs[(int16)this+0x32] (global GOT,
// indeks bertanda), count = byte model+0x27
// dimuat SEKALI sebelum loop (cache register);
// loop i=0..count-1: sink PLT Get2dEffect(model,
// i), byte effect+0x0C == 7 -> sink PLT
// RenderRoadsignAtomic(effect+0x30, ref posisi
// kamera: TheCamera+0x18 matrix non-null ?
// matrix+0x30 : TheCamera+0x08, csel tanpa copy;
// basis TheCamera di-cache register, matrix
// dimuat ulang tiap iterasi). Badan CRope::
// Remove bukan orkestrasi Rope -- byte type
// this+0x339 = 0; bila carried this+0x328
// non-null: ReleasePickedUpObject ter-inline di
// orig (flags carried+0x64 &= ~bit25 lalu muat
// ulang carried &= ~bit31, hook this+0x320
// flags +0x28 |= 1 tanpa cek null, carried =
// null, byte disabled this+0x33A = 60); bila
// hook non-null: sink PLT CWorld::Remove(hook),
// hook DIMUAT ULANG, bila non-null callback
// virtual vtbl slot +0x08 (deleting-dtor literal
// perekam fabrikasi vtbl per sisi), hook = null.
// Seluruh kedua badan teramati persis di perekam
// GOT kedua DSO + fabrikasi per sisi + global
// di-seed in-place per sisi; isi seberang sink
// (Get2dEffect/RenderRoadsignAtomic/CWorld::
// Remove sungguhan, termasuk hasil kembali
// preset perekam yang diabaikan badan) tidak
// diklaim. Byte fabrikasi di luar field/global
// tidak disentuh badan (sentinel + hash
// fabrikasi di oracle). Tanpa cek null model
// hasil ms_modelInfoPtrs (crash saat count
// dibaca -- tidak diskrip), tanpa cek batas
// modelIndex (hanya -1/0/100/19999 diskrip di
// slot yang di-seed+ dipulihkan; indeks lain
// membaca storage global lain -- tidak
// diskrip), tanpa cek null effect hasil
// Get2dEffect (crash saat type dibaca -- tidak
// diskrip), tanpa cek null hook saat carried
// non-null (crash saat hook flags dibaca, quirk
// ReleasePickedUpObject -- tidak diskrip),
// tanpa cek null hook hasil muat-ulang sesudah
// CWorld::Remove selain cbz yang ada (null
// diskrip, aman).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev):
// orig RenderEffects 0x4CCE98: ldrb w8,
// [this,#0x2B], tbz #0 ret, ldrsh modelIndex
// +0x32, ldr x19,[GOT 0x850DB8 -> ms_modelInfo
// Ptrs 0xB666E0] lalu [x9,x8,lsl#3], ldrb w21,
// [model,#0x27] (count cache), cbz ret, ldr
// x22,[GOT 0x851738 -> TheCamera 0xBBA8D0]
// (cache), loop bl PLT Get2dEffect (JUMP_SLOT
// 0x8468D8), ldrb type +0x0C cmp #7, ldr
// x8,[x22,#0x18], ldr x0,[effect,#0x30], add
// x9,x22,#8, add x10,x8,#0x30, csel x1, bl PLT
// RenderRoadsignAtomic (JUMP_SLOT 0x83F338),
// add i, cmp w21,w20, b.ne loop. Orig Remove
// 0x4F9644: ldr carried +0x328, strb wzr type
// +0x339, cbz carried lompat; ldr w9,[carried,
// #0x64] and #0xFDFFFFFF str, ldr carried ulang,
// and #0x7FFFFFFF str, ldr hook +0x320, str xzr
// carried, ldr x9,[hook,#0x28] orr #1 str (word
// dimuat sebagai x9, disimpan x9 -- 8 byte),
// strb 60 disabled +0x33A; ldr hook, cbz ret,
// bl PLT CWorld::Remove (JUMP_SLOT 0x848400),
// ldr hook ulang, cbz simpan-null, ldr vtbl,
// ldr slot +0x08, blr, str xzr hook, ret.
// DIVERGENSI TERBUKTI + FIX gelombang ini
// (source/game/Core/Entity.cpp + host test
// tests/test_entity.cpp): rev lama RenderEffects
// memuat ulang m_num2dEffects tiap iterasi
// (cmp/b.hs) dan mengikat CameraPosition()
// by-value ke copy stack untuk parameter
// const CVector& RenderRoadsignAtomic --
// mutasi count di sink mengubah trip count rev
// tapi tidak orig, dan identitas pointer ref
// kamera beda (copy vs storage kamera; mutasi
// lewat ref tak terlihat). Fix: count di-cache
// ke variabel lokal sebelum loop + helper
// CameraPositionRef() mengembalikan ref storage
// persis (matrix+0x30 / camera+0x08), badan rev
// sesudah fix 0x94 byte setara orig modulo frame
// dan layout b.eq/b.ne loop yang tak teramati.
// Host test jujur: stub Get2dEffect memutasi
// count (shrink 3->1 tetap 3 panggilan, grow
// 1->5 tetap 1) + stub RenderRoadsignAtomic
// menangkap pointer ref == camera+0x08 /
// matrix+0x30 persis; test_entity hijau.
// Rev Remove 0x84 byte setara orig modulo frame
// (ReleasePickedUpObject ter-inline di kedua
// sisi, urutan muat/simpan sama; hook flags
// rev word 4 byte vs orig 8 byte di +0x28 --
// fabrikasi hook flags di-seed word penuh dan
// qword +0x28 dicatat oracle, byte +0x2C..0x2F
// ikut hash fabrikasi: orig menulis ulang
// qword yang sama persis kecuali bit 0, jadi
// tak teramati beda). Tanpa divergensi lain.
// Sink GOT diganti perekam kedua DSO (rev
// dicoba nama rev_ + nama polos, semua slot
// bernama itu dipatch dan dipulihkan sesudah
// case; kode lain pemakai slot tidak jalan
// selama case kecuali kode test sendiri yang
// berbagi slot rev -- perekam bukan-klaim
// mengembalikan preset skrip, di luar klaim;
// setup gagal eksplisit bila slot/global rev
// hilang, slot GOT data orig tidak menunjuk
// storage global ledger, atau fn orig bukan
// base+alamat ledger persis). Global orig
// di-seed in-place base+0xB666E0
// (ms_modelInfoPtrs, hanya slot -1/0/100/19999
// yang di-seed dan dipulihkan) + base+0xBBA8D0
// (TheCamera, hanya +0x08..0x20 yang di-seed
// dan dipulihkan), bukan slotnya yang dipatch;
// rev via revNamedFn
// rev__ZN10CModelInfo16ms_modelInfoPtrsE /
// rev_TheCamera; semuanya kedua sisi disimpan
// dan dipulihkan utuh sesudah case. Asimetri
// dinyatakan: alamat storage global + fabrikasi
// berbeda antar sisi secara inheren, perekam
// hanya mencatat tag fabrikasi + isi/hash
// persis. Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Remove 11 hook
// ditukar HOOK1 di CWorld::Remove (dtor HOOK1),
// 12 hook ditukar null (tanpa dtor), 13 carried
// ditukar CARR1 di WorldRemove, 14 type ditukar
// 9, 15 disabled ditukar 7, 16 slot vtbl +0x08
// ditukar perekam alt, 17 hook flags ditukar 0,
// 18 reentransi Remove di WorldRemove pertama
// (bersarang: WorldRemove+dtor, luar tanpa
// dtor), 19 carried phys ditukar 0xFFFFFFFF di
// WorldRemove, 21 hook ditukar HOOK1 di callback
// virtual (akhir null ditimpa), 22 type ditukar
// 9 di callback, 23 carried ditukar CARR1 di
// callback, 24 reentransi Remove di callback
// pertama (bersarang WorldRemove+dtor lagi), 25
// disabled ditukar 7 di callback. RenderEffects
// 111 count ditukar 1 di Get2dEffect pertama
// (cache: loop tetap 3), 112 count ditukar 0
// (tetap 3), 113 count ditukar 4 dari preset 2
// (tetap 2), 114 ms_modelInfoPtrs[100] ditukar
// MODEL1 di Get2dEffect (model cache), 115 flag
// byte ditukar 0 (gate tak dibaca ulang), 116
// modelIndex ditukar 0, 117 fx1 type ditukar 7
// (terlihat iterasi 1), 118 fx2 atomic ditukar
// ATOM3, 119 camera matrix ditukar MAT1 (ref
// MAT1POS), 120 posisi transform kamera ditukar
// di Get2dEffect (ref melihat nilai baru), 121
// reentransi RenderEffects di Get2dEffect
// pertama, 131 count ditukar 0 di
// RenderRoadsign pertama (loop tetap), 132
// camera matrix ditukar null (iterasi berikut
// ref transform), 133 *camPos.x ditukar 999.0f
// lewat ref (terlihat snapshot + iterasi
// berikut), 134 fx1 type ditukar 1 (tanpa
// roadsign iterasi 1), 135 ptrs[100] ditukar
// MODEL1 di RenderRoadsign, 136 reentransi
// RenderEffects di RenderRoadsign pertama, 137
// flag+modelIndex ditukar di RenderRoadsign,
// 138 fx1 atomic ditukar ATOM3 di
// RenderRoadsign. Jadwal/reload lain tidak
// diskrip.
//
// Yang ditolak gelombang ini:
// CGlass::WindowRespondsToExplosion 144 (tail
// b direct 0x6D14F4 WindowRespondsToCollision
// se-TU -- TERAMATI disasm gelombang ini,
// ditolak per simbol), CCheat::JetpackCheat
// 140 (6 sink PLT + operator new 0x90 + event
// stack + dtor event, mahal relatif cluster
// ini, kandidat), CAEStreamingChannel::Pause
// 156 / BreakablePluginAttach 156 / CFire::
// CreateFxSysForStrength 160 (semua PLT-only
// TERAMATI disasm gelombang ini, kandidat
// berikut, kalah murah dari 140+148),
// RenderQueue::Initialize 144 (direct-bl ctor
// RenderQueue 0x266F94 se-TU, ditolak wave156
// per simbol), CdStreamOpen 148 /
// CdStreamRemoveImages 148 / CdStreamShutdown
// 172 / CdStreamRead 200 (CdStream sisa mahal),
// CPlayerInfo Clear 260 / StreamParachuteWeapon
// 296 / Save 332 / EvaluateCarPosition 296
// (CPlayerInfo sisa), CPlayerSkin::Shutdown 16
// (forwarding gate), Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 (direct-bl, ditolak
// wave154 per simbol), CSkidmarks::Shutdown 40,
// CGlass::Update 64, CWaterLevel::
// HandleBeachToysStuff 72, emu_DropAltRender
// Target 76, RQ_Command_rqCleanup 108,
// OALSource::Pause 36, RasterCreatePostEffects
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
// (metode state Entity lain, ditolak wave145;
// RenderEffects ini badan daun loop sink),
// CWaterLevel::Shutdown 96, SetIfInteriorIplIs
// Required 108, CProjectileInfo::RemoveNotAdd
// 112, JPegCompressScreenToFile 120 / ToBuffer
// 128 / DecompressToVramFromBuffer 164 /
// CompressScreen 292, PluginAttach 184,
// DoGameRestart 240 / DoGameState 800, load_file
// 320, CEntity::Add 76, C3dMarkers::
// PlaceMarkerSet 72, Interior_c::Furnish 64 /
// Exit 84 / Bedroom 148 / Lounge 156+168 / Shop
// 172, TheGame 48 / Render2dStuffAfterFade 52 /
// RenderMenus 68 / InitialiseGame 68 /
// DoRWStuffEndOfFrame 72, CWeapon::
// InitialiseWeapons 60 / ShutdownWeapons 44 /
// UpdateWeapons 28, CEntity::SetModelIndex 52,
// RxRenderStateVectorGetDefaultRenderState
// Vector 104, _rwGLHandleBlend 248,
// ClumpCollisionStreamRead 272, android_
// sigaction 124, ES2RQShaderBinding::Setup 44,
// VerifyContext 164 / ReleaseContext 292,
// CShadows::SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 (ditolak wave145 tanpa alasan baru),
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
// / StartTrackPlayback 32, CCustomBuilding
// Renderer::Shutdown 20 / Initialise 36,
// GetModelFromName 20, CFileMgr::CloseFile 28,
// CFileLoader::AddTexDictionaries 28,
// CPostEffects::NightVisionSetLights 40 /
// InfraredVision*Lights 40, textureCompare 40,
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 / NvCreateTextureFromHHDDSImage 432
// (mahal case tak-terlihat), Models tersisa 20
// baris jangan paksa, kantong kecil sisa
// (gate/skeleton/dtor D0 4-112 byte, CCheat
// 8-byte, Rs* stub, CFileLoader/Interior
// SetupPeds-UpdatePeds 132 direct-bl), dan sisa
// daftar hindari wave39-156 utuh (CCheat selain
// Jetpack kandidat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL selain Pause kandidat, NvAPKInit/
// Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers/Initialize selain badan
// daun rqShutdown wave151 + Kill wave155,
// CdStream selain Sync wave156/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject selain BreakablePluginAttach
// kandidat/clouds/fluff selain badan daun
// Shutdown wave152, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader, CGlass/
// C3dMarkers/CMirrors selain badan daun ShutDown
// wave152, im3dpipe, callback traversal Clump/
// Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel, CFileLoader, CAEAudioHardware
// selain PauseAllSounds wave154, p2core, MP3Bank,
// AEStream, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150, Shopping,
// D0 deleting-dtor, CRope/CRopes selain Remove
// ini, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo selain
// DeletePlayerSkin wave150 + LoadPlayerSkin
// wave151 + ArrestPlayer wave152 + KillPlayer/
// SetPlayerSkin wave153 + BlowUpRCBuggy wave156,
// Fire selain CreateFxSys kandidat/Projectile/
// Coronas/InteriorOffice, Main/Entity selain
// RenderEffects ini + utilitas bebas +
// ProcessPedsAfterPreRender wave154/Renderer/
// World, Roadsign selain Initialise wave155/
// MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update,
// TexelToColor8888, SecuromStateDisplay,
// DoGameState, AND_SystemInitialize,
// CAEStreamingChannel selain Pause kandidat,
// CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen,
// CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker selain DeleteMarkerObject wave141,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown,
// HandleSwimWake, FlowScreen::OnBack, CFileMgr::
// CloseFile gate, CAEStaticChannel::SetAudioBuffer,
// IsOnScreen, CGrassRenderer::FlushTriPlantBuffer
// gate, DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable* selain
// PluginAttach kandidat, HasLoadTask/AddLoaderTask,
// RenderStuffInBuffer/CPlaneTrails::Render,
// CSkidmarks::Shutdown, SurfaceInfos_c::Init,
// Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-156 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.315
// ala wave92/111/114/117-157; CCheat::
// JetpackCheat 140 (PLT-only, 6 sink + alokasi
// + event stack), CAEStreamingChannel::Pause
// 156 (4 sink PLT, store this+0x24058),
// BreakablePluginAttach 156 (2 sink PLT,
// argumen callback GOT), CFire::
// CreateFxSysForStrength 160 (3 sink PLT,
// pilihan string rodata), WindowRespondsTo
// Explosion 144 + RenderQueue::Initialize 144 +
// Pump_SwapBuffers 88 + SetupRoadsignAtomic 84
// tetap ditolak direct-bl/tail tanpa alasan
// baru, CdStreamOpen 148 / CdStreamRemoveImages
// 148 tetap mahal loop/OOB, HDSkipInputData 16
// tetap gate forwarding, SetRenderModeForShadow
// Type 148 / SetTargetCoords 156 /
// ClumpAtomicGtaStreamRead 268 / LoadEventIndices
// 288 / WorldSectorRender 304 tetap ditolak
// tanpa alasan baru, jpeg_fdct_float 444 +
// jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: model null RenderEffects (crash
// saat count dibaca -- tidak diskrip),
// modelIndex di luar -1/0/100/19999 (baca
// storage global lain -- tidak diskrip), effect
// null hasil Get2dEffect (crash saat type dibaca
// -- tidak diskrip), hook null saat carried
// non-null Remove (crash saat hook flags dibaca
// -- tidak diskrip), isi seberang sink tidak
// diklaim (perekam menggantikannya; sink
// sungguhan dan hasil kembali preset yang
// diabaikan badan), slot GOT/global rev di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip
// jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w157_rope_remove
//     _ZN5CRope6RemoveEv
//     0x4F9644
//   w157_entity_render_effects
//     _ZN7CEntity13RenderEffectsEv
//     0x4CCE98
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

namespace wave157 {

constexpr size_t kRopeSize = 0x348;
constexpr size_t kHookOff = 0x320;
constexpr size_t kCarriedOff = 0x328;
constexpr size_t kTypeOff = 0x339;
constexpr size_t kDisabledOff = 0x33A;
constexpr size_t kHookSize = 0x40;
constexpr size_t kHookFlagsOff = 0x28;
constexpr size_t kCarrSize = 0x80;
constexpr size_t kPhysOff = 0x64;
constexpr size_t kEntSize = 0x60;
constexpr size_t kFlagOff = 0x2B;
constexpr size_t kModelIdxOff = 0x32;
constexpr size_t kModelSize = 0x40;
constexpr size_t kCountOff = 0x27;
constexpr size_t kFxSize = 0x40;
constexpr int kFxCount = 4;
constexpr size_t kFxTypeOff = 0x0C;
constexpr size_t kFxAtomicOff = 0x30;
constexpr size_t kAtomSize = 0x20;
constexpr size_t kMatSize = 0x40;
constexpr size_t kMatPosOff = 0x30;
constexpr int kIdxSlots[4] = {-1, 0, 100, 19999};
enum Claim { kRope = 0, kFx = 1 };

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

alignas(8) static unsigned char g_rope[2][kRopeSize];
alignas(8) static unsigned char g_hook[2][2][kHookSize];
alignas(8) static void* g_vtbl[2][2][2];
alignas(8) static unsigned char g_carr[2][2][kCarrSize];
alignas(8) static unsigned char g_ent[2][kEntSize];
alignas(8) static unsigned char g_model[2][2][kModelSize];
alignas(8) static unsigned char g_fx[2][kFxCount][kFxSize];
alignas(8) static unsigned char g_atom[2][kFxCount][kAtomSize];
alignas(8) static unsigned char g_mat[2][2][kMatSize];
void** g_ptrs[2] = {nullptr, nullptr};
unsigned char* g_cam[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int fxSel[kFxCount] = {0, 1, 2, 3};
};
Preset g_pre;
int g_worldCount = 0, g_virtCount = 0, g_virtAltCount = 0;
int g_get2dCount = 0, g_roadsignCount = 0;

void* ptrAt(unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setPtrAt(unsigned char* base, size_t off, void* v) {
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
uint64_t u64At(unsigned char* base, size_t off) {
    uint64_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
int16_t i16At(unsigned char* base, size_t off) {
    int16_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setI16At(unsigned char* base, size_t off, int16_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
void setF32At(unsigned char* base, size_t off, float v) {
    std::memcpy(base + off, &v, sizeof v);
}
std::string f32Bits(unsigned char* base, size_t off) {
    return hex32(u32At(base, off));
}
std::string posBits(unsigned char* base, size_t off) {
    return f32Bits(base, off) + "/" + f32Bits(base, off + 4) +
           "/" + f32Bits(base, off + 8);
}

int rec_VirtualDtor(void* hook);
int rec_VirtualDtorAlt(void* hook);

void seedAll(int side) {
    for (size_t j = 0; j < kRopeSize; ++j)
        g_rope[side][j] = (unsigned char)((j * 17 + 9) & 0xFF);
    setPtrAt(g_rope[side], kHookOff, g_hook[side][0]);
    setPtrAt(g_rope[side], kCarriedOff, g_carr[side][0]);
    g_rope[side][kTypeOff] = 5;
    g_rope[side][kDisabledOff] = 3;
    for (int i = 0; i < 2; ++i) {
        for (size_t j = 0; j < kHookSize; ++j)
            g_hook[side][i][j] =
                (unsigned char)((j * 37 + i * 41 + 1) & 0xFF);
        setPtrAt(g_hook[side][i], 0, g_vtbl[side][i]);
        setU32At(g_hook[side][i], kHookFlagsOff,
                 i == 0 ? 0xFFFFFFFEu : 0x12345678u);
        g_vtbl[side][i][0] = reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD1000u));
        g_vtbl[side][i][1] =
            reinterpret_cast<void*>(&rec_VirtualDtor);
        for (size_t j = 0; j < kCarrSize; ++j)
            g_carr[side][i][j] =
                (unsigned char)((j * 29 + i * 13 + 5) & 0xFF);
        setU32At(g_carr[side][i], kPhysOff,
                 i == 0 ? 0xFFFFFFFFu : 0xA5A5A5A5u);
        for (size_t j = 0; j < kModelSize; ++j)
            g_model[side][i][j] =
                (unsigned char)((j * 19 + i * 7 + 3) & 0xFF);
        g_model[side][i][kCountOff] = (unsigned char)(i == 0 ? 3 : 2);
        for (size_t j = 0; j < kMatSize; ++j)
            g_mat[side][i][j] =
                (unsigned char)((j * 23 + i * 11 + 9) & 0xFF);
        setF32At(g_mat[side][i], kMatPosOff, 10.0f + i);
        setF32At(g_mat[side][i], kMatPosOff + 4, 20.0f + i);
        setF32At(g_mat[side][i], kMatPosOff + 8, 30.0f + i);
    }
    for (size_t j = 0; j < kEntSize; ++j)
        g_ent[side][j] = (unsigned char)((j * 31 + 7) & 0xFF);
    g_ent[side][kFlagOff] = 1;
    setI16At(g_ent[side], kModelIdxOff, 100);
    const unsigned char fxTypes[kFxCount] = {7, 1, 7, 7};
    for (int i = 0; i < kFxCount; ++i) {
        for (size_t j = 0; j < kFxSize; ++j)
            g_fx[side][i][j] =
                (unsigned char)((j * 43 + i * 19 + 3) & 0xFF);
        g_fx[side][i][kFxTypeOff] = fxTypes[i];
        setPtrAt(g_fx[side][i], kFxAtomicOff, g_atom[side][i]);
        for (size_t j = 0; j < kAtomSize; ++j)
            g_atom[side][i][j] =
                (unsigned char)((j * 53 + i * 17 + 1) & 0xFF);
    }
    g_ptrs[side][-1] = g_model[side][1];
    g_ptrs[side][0] = g_model[side][1];
    g_ptrs[side][100] = g_model[side][0];
    g_ptrs[side][19999] = g_model[side][1];
    setF32At(g_cam[side], 0x08, 1.0f);
    setF32At(g_cam[side], 0x0C, 2.0f);
    setF32At(g_cam[side], 0x10, 3.0f);
    setU32At(g_cam[side], 0x14, 0x11223344u);
    setPtrAt(g_cam[side], 0x18, g_mat[side][0]);
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    if (p == reinterpret_cast<const void*>(
                 static_cast<uintptr_t>(0xDEAD0000u)))
        return "SENTINEL";
    if (p == reinterpret_cast<const void*>(&rec_VirtualDtor))
        return "VIRTUAL";
    if (p == reinterpret_cast<const void*>(&rec_VirtualDtorAlt))
        return "VIRTUALALT";
    if (p == g_rope[g_side]) return "ROPE";
    if (p == g_ent[g_side]) return "ENT";
    if (p == g_cam[g_side]) return "CAM";
    if (p == g_cam[g_side] + 0x08) return "CAMTRANS";
    for (int i = 0; i < 2; ++i) {
        if (p == g_hook[g_side][i]) return "HOOK" + num(i);
        if (p == g_vtbl[g_side][i]) return "VTBL" + num(i);
        if (p == g_carr[g_side][i]) return "CARR" + num(i);
        if (p == g_model[g_side][i]) return "MODEL" + num(i);
        if (p == g_mat[g_side][i]) return "MAT" + num(i);
        if (p == g_mat[g_side][i] + kMatPosOff)
            return "MAT" + num(i) + "POS";
    }
    for (int i = 0; i < kFxCount; ++i) {
        if (p == g_fx[g_side][i]) return "FX" + num(i);
        if (p == g_atom[g_side][i]) return "ATOM" + num(i);
    }
    return "asing";
}
std::string ropeSnap() {
    std::string s =
        "hook=" + ptrTag(ptrAt(g_rope[g_side], kHookOff)) +
        ",carried=" + ptrTag(ptrAt(g_rope[g_side], kCarriedOff)) +
        ",type=" + num(g_rope[g_side][kTypeOff]) +
        ",disabled=" + num(g_rope[g_side][kDisabledOff]);
    for (int i = 0; i < 2; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%016llx",
                      (unsigned long long)u64At(
                          g_hook[g_side][i], kHookFlagsOff));
        s += ",hook" + num(i) + "(flags=" + buf +
             ",slot1=" + ptrTag(g_vtbl[g_side][i][1]) + ")" +
             ",carr" + num(i) + "phys=" +
             hex32(u32At(g_carr[g_side][i], kPhysOff));
    }
    return s;
}
std::string fxSnap() {
    std::string s =
        "flag=" + num(g_ent[g_side][kFlagOff]) +
        ",modelIdx=" + num(i16At(g_ent[g_side], kModelIdxOff));
    for (int idx : kIdxSlots)
        s += ",ptrs[" + num(idx) +
             "]=" + ptrTag(g_ptrs[g_side][idx]);
    for (int i = 0; i < 2; ++i)
        s += ",model" + num(i) + "count=" +
             num(g_model[g_side][i][kCountOff]);
    for (int i = 0; i < kFxCount; ++i)
        s += ",fx" + num(i) + "(type=" +
             num(g_fx[g_side][i][kFxTypeOff]) + ",atomic=" +
             ptrTag(ptrAt(g_fx[g_side][i], kFxAtomicOff)) + ")";
    s += ",camMat=" + ptrTag(ptrAt(g_cam[g_side], 0x18)) +
         ",camPos=" + posBits(g_cam[g_side], 0x08) +
         ",camGap=" + hex32(u32At(g_cam[g_side], 0x14));
    for (int i = 0; i < 2; ++i)
        s += ",mat" + num(i) + "Pos=" +
             posBits(g_mat[g_side][i], kMatPosOff);
    return s;
}
std::string fabHash() {
    std::string s;
    s += hashBytes(g_rope[g_side], kHookOff) + "/" +
         hashBytes(g_rope[g_side] + 0x330, kTypeOff - 0x330) +
         "/" +
         hashBytes(g_rope[g_side] + kDisabledOff + 1,
                   kRopeSize - kDisabledOff - 1) +
         ";";
    for (int i = 0; i < 2; ++i) {
        s += hashBytes(g_hook[g_side][i] + sizeof(void*),
                       kHookFlagsOff - sizeof(void*)) +
             "/" +
             hashBytes(g_hook[g_side][i] + kHookFlagsOff + 8,
                       kHookSize - kHookFlagsOff - 8) +
             "/" +
             hashBytes(reinterpret_cast<const unsigned char*>(
                           &g_vtbl[g_side][i][0]),
                       sizeof(void*)) +
             "/" + hashBytes(g_carr[g_side][i], kPhysOff) + "/" +
             hashBytes(g_carr[g_side][i] + kPhysOff + 4,
                       kCarrSize - kPhysOff - 4) +
             "/" + hashBytes(g_model[g_side][i], kCountOff) + "/" +
             hashBytes(g_model[g_side][i] + kCountOff + 1,
                       kModelSize - kCountOff - 1) +
             "/" + hashBytes(g_mat[g_side][i], kMatPosOff) + "/" +
             hashBytes(g_mat[g_side][i] + kMatPosOff + 12,
                       kMatSize - kMatPosOff - 12) +
             ";";
    }
    s += hashBytes(g_ent[g_side], kFlagOff) + "/" +
         hashBytes(g_ent[g_side] + kFlagOff + 1,
                   kModelIdxOff - kFlagOff - 1) +
         "/" +
         hashBytes(g_ent[g_side] + kModelIdxOff + 2,
                   kEntSize - kModelIdxOff - 2) +
         ";";
    for (int i = 0; i < kFxCount; ++i)
        s += hashBytes(g_fx[g_side][i], kFxTypeOff) + "/" +
             hashBytes(g_fx[g_side][i] + kFxTypeOff + 1,
                       kFxAtomicOff - kFxTypeOff - 1) +
             "/" +
             hashBytes(g_fx[g_side][i] + kFxAtomicOff +
                           sizeof(void*),
                       kFxSize - kFxAtomicOff - sizeof(void*)) +
             "/" + hashBytes(g_atom[g_side][i], kAtomSize) + ";";
    return s;
}
void dumpRopeState() {
    out("state world=" + num(g_worldCount) +
        " virt=" + num(g_virtCount) +
        " virtAlt=" + num(g_virtAltCount) + " " + ropeSnap() +
        " fabHash=" + fabHash());
}
void dumpFxState() {
    out("state get2d=" + num(g_get2dCount) +
        " roadsign=" + num(g_roadsignCount) + " " + fxSnap() +
        " fabHash=" + fabHash());
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-25, 111-138. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: case 21:
        setPtrAt(g_rope[g_side], kHookOff, g_hook[g_side][1]);
        break;
    case 12:
        setPtrAt(g_rope[g_side], kHookOff, nullptr);
        break;
    case 13: case 23:
        setPtrAt(g_rope[g_side], kCarriedOff, g_carr[g_side][1]);
        break;
    case 14: case 22:
        g_rope[g_side][kTypeOff] = 9;
        break;
    case 15: case 25:
        g_rope[g_side][kDisabledOff] = 7;
        break;
    case 16:
        g_vtbl[g_side][0][1] =
            reinterpret_cast<void*>(&rec_VirtualDtorAlt);
        break;
    case 17:
        setU32At(g_hook[g_side][0], kHookFlagsOff, 0);
        break;
    case 18: case 24: { // reentransi CRope::Remove
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kRope][g_side])(
            g_rope[g_side]);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 19:
        setU32At(g_carr[g_side][0], kPhysOff, 0xFFFFFFFFu);
        break;
    case 111:
        g_model[g_side][0][kCountOff] = 1;
        break;
    case 112: case 131:
        g_model[g_side][0][kCountOff] = 0;
        break;
    case 113:
        g_model[g_side][0][kCountOff] = 4;
        break;
    case 114: case 135:
        g_ptrs[g_side][100] = g_model[g_side][1];
        break;
    case 115:
        g_ent[g_side][kFlagOff] = 0;
        break;
    case 116:
        setI16At(g_ent[g_side], kModelIdxOff, 0);
        break;
    case 117:
        g_fx[g_side][1][kFxTypeOff] = 7;
        break;
    case 118:
        setPtrAt(g_fx[g_side][2], kFxAtomicOff,
                 g_atom[g_side][3]);
        break;
    case 119:
        setPtrAt(g_cam[g_side], 0x18, g_mat[g_side][1]);
        break;
    case 120:
        setF32At(g_cam[g_side], 0x08, 99.0f);
        break;
    case 121: case 136: { // reentransi RenderEffects
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kFx][g_side])(
            g_ent[g_side]);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 132:
        setPtrAt(g_cam[g_side], 0x18, nullptr);
        break;
    case 133: {
        // Mutasi lewat ref camPos yang sedang
        // dipegang perekam RenderRoadsign.
        float v = 999.0f;
        unsigned char* pos =
            static_cast<unsigned char*>(ptrAt(g_cam[g_side], 0x18));
        if (pos) setF32At(pos, kMatPosOff, v);
        break;
    }
    case 134:
        g_fx[g_side][1][kFxTypeOff] = 1;
        break;
    case 137:
        g_ent[g_side][kFlagOff] = 0;
        setI16At(g_ent[g_side], kModelIdxOff, 0);
        break;
    case 138:
        setPtrAt(g_fx[g_side][1], kFxAtomicOff,
                 g_atom[g_side][3]);
        break;
    default:
        break;
    }
}
void tryMutate(int lo, int hi) {
    if (!g_pre.mutated && g_pre.mutateMode >= lo &&
        g_pre.mutateMode <= hi)
        doMutate(g_pre.mutateMode);
}
bool recActive() { return g_inClaim && !g_inRecorder; }

int rec_WorldRemove(void* ent) {
    if (!recActive()) return 0;
    ++g_worldCount;
    g_inRecorder = true;
    out("WorldRemove[sink](ent=" + ptrTag(ent) + "," +
        ropeSnap() + ")");
    g_inRecorder = false;
    if (g_worldCount == 1) tryMutate(11, 19);
    return 0x111;
}
int rec_VirtualDtor(void* hook) {
    if (!recActive()) return 0;
    ++g_virtCount;
    g_inRecorder = true;
    out("VirtualDtor[sink](hook=" + ptrTag(hook) + "," +
        ropeSnap() + ")");
    g_inRecorder = false;
    if (g_virtCount == 1) tryMutate(21, 25);
    return 0x222;
}
int rec_VirtualDtorAlt(void* hook) {
    if (!recActive()) return 0;
    ++g_virtAltCount;
    g_inRecorder = true;
    out("VirtualDtorAlt[sink](hook=" + ptrTag(hook) + "," +
        ropeSnap() + ")");
    g_inRecorder = false;
    return 0x333;
}
void* rec_Get2dEffect(void* model, int idx) {
    if (!recActive()) return nullptr;
    ++g_get2dCount;
    g_inRecorder = true;
    out("Get2dEffect[sink](model=" + ptrTag(model) +
        ",idx=" + num(idx) + "," + fxSnap() + ")");
    g_inRecorder = false;
    if (g_get2dCount == 1) tryMutate(111, 121);
    int sel = (idx >= 0 && idx < kFxCount) ? g_pre.fxSel[idx] : 3;
    return g_fx[g_side][sel];
}
void* rec_RenderRoadsign(void* atomic, const float* camPos) {
    if (!recActive()) return nullptr;
    ++g_roadsignCount;
    g_inRecorder = true;
    out("RenderRoadsign[sink](atomic=" + ptrTag(atomic) +
        ",cam=" + ptrTag(camPos) + ",camVal=" +
        posBits(reinterpret_cast<unsigned char*>(
                    const_cast<float*>(camPos)),
                0) +
        "," + fxSnap() + ")");
    g_inRecorder = false;
    if (g_roadsignCount == 1) tryMutate(131, 138);
    return atomic;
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
    // Global kedua sisi disimpan/dipulihkan utuh
    // (ms_modelInfoPtrs hanya slot -1/0/100/19999,
    // TheCamera hanya +0x08..0x20).
    void* savedPtrs[2][4] = {};
    unsigned char savedCam[2][0x18] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int side = 0; side < 2; ++side) {
                for (int i = 0; i < 4; ++i)
                    g_ptrs[side][kIdxSlots[i]] = savedPtrs[side][i];
                std::memcpy(g_cam[side] + 0x08, savedCam[side],
                            0x18);
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[2] = {
        "_ZN5CRope6RemoveEv",
        "_ZN7CEntity13RenderEffectsEv"};
    const uintptr_t addr[2] = {0x4F9644u, 0x4CCE98u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w157 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w157 orig alamat ledger");
    if (!ok) return false;
    g_ptrs[0] = reinterpret_cast<void**>(base + 0xB666E0);
    g_cam[0] = reinterpret_cast<unsigned char*>(base + 0xBBA8D0);
    // Slot GOT data orig RenderEffects harus
    // menunjuk storage itu.
    ok = *reinterpret_cast<void**>(base + 0x850DB8) ==
             static_cast<void*>(g_ptrs[0]) &&
         *reinterpret_cast<void**>(base + 0x851738) ==
             static_cast<void*>(g_cam[0]);
    c.check(ok, "w157 slot GOT data orig global");
    if (!ok) return false;
    g_ptrs[1] = static_cast<void**>(
        c.revNamedFn("rev__ZN10CModelInfo16ms_modelInfoPtrsE"));
    g_cam[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev_TheCamera"));
    ok = g_ptrs[1] && g_cam[1];
    c.check(ok, "w157 global rev");
    if (!ok) return false;
    for (int side = 0; side < 2; ++side) {
        for (int i = 0; i < 4; ++i)
            s.savedPtrs[side][i] = g_ptrs[side][kIdxSlots[i]];
        std::memcpy(s.savedCam[side], g_cam[side] + 0x08, 0x18);
    }
    s.saved = true;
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
    requireSink("_ZN6CWorld6RemoveEP7CEntity",
                reinterpret_cast<void*>(&rec_WorldRemove),
                "w157 slot GOT CWorld::Remove");
    requireSink("_ZN14CBaseModelInfo11Get2dEffectEi",
                reinterpret_cast<void*>(&rec_Get2dEffect),
                "w157 slot GOT Get2dEffect");
    requireSink(
        "_ZN18CCustomRoadsignMgr20RenderRoadsignAtomicEP8RpAtomic"
        "RK7CVector",
        reinterpret_cast<void*>(&rec_RenderRoadsign),
        "w157 slot GOT RenderRoadsignAtomic");
    c.check(ok, "w157 GOT patch wave157");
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
        g_worldCount = g_virtCount = g_virtAltCount = 0;
        g_get2dCount = g_roadsignCount = 0;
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

void runRope(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)(void*);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kRope][side])(g_rope[side]);
        g_inClaim = false;
        dumpRopeState();
    };
    // Dasar hook+carried: release inline terlihat
    // di WorldRemove (carried null, phys bit25/31
    // bersih, hook flags bit0 menyala, disabled
    // 60, type 0), dtor virtual HOOK0, akhir
    // hook null; panggilan kedua tanpa seed ulang
    // no-op persis.
    script(c,
           {"WorldRemove[sink](ent=HOOK0,hook=HOOK0,"
            "carried=NULL,type=0,disabled=60,",
            "hook0(flags=cca7825dffffffff,slot1=VIRTUAL),"
            "carr0phys=7dffffff",
            "VirtualDtor[sink](hook=HOOK0,",
            "state world=1 virt=1 virtAlt=0 hook=NULL,"
            "carried=NULL,type=0,disabled=60,"},
           {"VirtualDtorAlt[sink]"},
           "w157 rope dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Tanpa carried: disabled tidak disentuh,
    // type tetap 0, WorldRemove+dtor jalan.
    script(c,
           {"WorldRemove[sink](ent=HOOK0,hook=HOOK0,"
            "carried=NULL,type=0,disabled=3,",
            "state world=1 virt=1 virtAlt=0 hook=NULL,"
            "carried=NULL,type=0,disabled=3,"},
           {},
           "w157 rope tanpa carried", [&](int side) {
               setPtrAt(g_rope[side], kCarriedOff, nullptr);
               invoke(side);
           });
    // Keduanya null: hanya type=0.
    script(c,
           {"state world=0 virt=0 virtAlt=0 hook=NULL,"
            "carried=NULL,type=0,disabled=3,"},
           {"WorldRemove[sink]", "VirtualDtor[sink]"},
           "w157 rope null semua", [&](int side) {
               setPtrAt(g_rope[side], kHookOff, nullptr);
               setPtrAt(g_rope[side], kCarriedOff, nullptr);
               g_rope[side][kTypeOff] = 255;
               invoke(side);
           });
    // Hook1+carried1: tag dan flags masing-masing;
    // phys 0xA5A5A5A5 -> bit25/31 bersih.
    script(c,
           {"WorldRemove[sink](ent=HOOK1,",
            "VirtualDtor[sink](hook=HOOK1,",
            "carr1phys=25a5a5a5"},
           {},
           "w157 rope hook1 carried1", [&](int side) {
               setPtrAt(g_rope[side], kHookOff, g_hook[side][1]);
               setPtrAt(g_rope[side], kCarriedOff,
                        g_carr[side][1]);
               invoke(side);
           });
    // Phys variants: hanya bit25, hanya bit31, 0;
    // hook flags bit0 sudah menyala.
    script(c,
           {"carr0phys=00000000", "state world=3 virt=3"},
           {},
           "w157 rope phys variants", [&](int side) {
               const uint32_t phys[3] = {0x02000000u,
                                         0x80000000u, 0u};
               for (int i = 0; i < 3; ++i) {
                   seedAll(side);
                   setU32At(g_carr[side][0], kPhysOff, phys[i]);
                   setU32At(g_hook[side][0], kHookFlagsOff,
                            0xFFFFFFFFu);
                   invoke(side);
               }
           });
    // Mutasi 11 di WorldRemove: hook ditukar
    // HOOK1, dtor HOOK1 (muat ulang).
    script(c,
           {"mutasi(mode=11)", "VirtualDtor[sink](hook=HOOK1,",
            "state world=1 virt=1 virtAlt=0 hook=NULL,"},
           {"VirtualDtor[sink](hook=HOOK0,"},
           "w157 rope mutasi world hook", [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12: hook ditukar null, tanpa dtor.
    script(c,
           {"mutasi(mode=12)",
            "state world=1 virt=0 virtAlt=0 hook=NULL,"},
           {"VirtualDtor[sink]"},
           "w157 rope mutasi world hook null", [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13: carried ditukar CARR1 di
    // WorldRemove, akhir CARR1.
    script(c,
           {"mutasi(mode=13)", "carried=CARR1,type=0,"},
           {},
           "w157 rope mutasi world carried", [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    // Mutasi 14/15/19: type/disabled/phys ditukar
    // di WorldRemove, akhir nilai mutasi.
    script(c,
           {"mutasi(mode=14)", "type=9,disabled=60,"},
           {},
           "w157 rope mutasi world type", [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=15)", "type=0,disabled=7,"},
           {},
           "w157 rope mutasi world disabled", [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=19)", "carr0phys=ffffffff"},
           {},
           "w157 rope mutasi world phys", [&](int side) {
               g_pre.mutateMode = 19;
               invoke(side);
           });
    // Mutasi 16: slot vtbl ditukar alt.
    script(c,
           {"mutasi(mode=16)", "VirtualDtorAlt[sink](hook=HOOK0,",
            "state world=1 virt=0 virtAlt=1"},
           {"VirtualDtor[sink]"},
           "w157 rope mutasi world slot", [&](int side) {
               g_pre.mutateMode = 16;
               invoke(side);
           });
    // Mutasi 17: hook flags ditukar 0 di
    // WorldRemove (store bit0 sudah lewat).
    script(c,
           {"mutasi(mode=17)", "hook0(flags=cca7825d00000000,"},
           {},
           "w157 rope mutasi world flags", [&](int side) {
               g_pre.mutateMode = 17;
               invoke(side);
           });
    // Mutasi 18 reentransi di WorldRemove pertama:
    // bersarang WorldRemove+dtor, luar muat ulang
    // hook null tanpa dtor kedua.
    script(c,
           {"mutasi(mode=18)", "reentransi-selesai",
            "state world=2 virt=1 virtAlt=0 hook=NULL,"},
           {},
           "w157 rope reentransi world", [&](int side) {
               g_pre.mutateMode = 18;
               invoke(side);
           });
    // Mutasi 21 di callback: hook ditukar HOOK1,
    // akhir null ditimpa store badan.
    script(c,
           {"mutasi(mode=21)",
            "state world=1 virt=1 virtAlt=0 hook=NULL,"},
           {},
           "w157 rope mutasi virt hook", [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    // Mutasi 22/23/25 di callback.
    script(c,
           {"mutasi(mode=22)", "type=9,disabled=60,"},
           {},
           "w157 rope mutasi virt type", [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=23)", "carried=CARR1,type=0,"},
           {},
           "w157 rope mutasi virt carried", [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=25)", "type=0,disabled=7,"},
           {},
           "w157 rope mutasi virt disabled", [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side);
           });
    // Mutasi 24 reentransi di callback pertama:
    // bersarang WorldRemove+dtor lagi.
    script(c,
           {"mutasi(mode=24)", "reentransi-selesai",
            "state world=2 virt=2 virtAlt=0 hook=NULL,"},
           {},
           "w157 rope reentransi virt", [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
}

void runFx(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)(void*);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kFx][side])(g_ent[side]);
        g_inClaim = false;
        dumpFxState();
    };
    // Dasar count 3 type 7,1,7 matrix MAT0:
    // Get2dEffect idx 0,1,2 model MODEL0,
    // roadsign ATOM0+ATOM2 ref MAT0POS; panggilan
    // kedua tanpa seed ulang mengulang persis.
    script(c,
           {"Get2dEffect[sink](model=MODEL0,idx=0,",
            "Get2dEffect[sink](model=MODEL0,idx=2,",
            "RenderRoadsign[sink](atomic=ATOM0,cam=MAT0POS,"
            "camVal=41200000/41a00000/41f00000,",
            "RenderRoadsign[sink](atomic=ATOM2,cam=MAT0POS,",
            "state get2d=6 roadsign=4 flag=1,modelIdx=100,"},
           {},
           "w157 fx dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Flag mati (0 dan 0xFE): tanpa sink. Flag
    // 0xFF: jalan.
    script(c,
           {"state get2d=0 roadsign=0 flag=254,",
            "state get2d=3 roadsign=2 flag=255,"},
           {},
           "w157 fx flag", [&](int side) {
               g_ent[side][kFlagOff] = 0;
               invoke(side);
               g_ent[side][kFlagOff] = 0xFE;
               invoke(side);
               g_ent[side][kFlagOff] = 0xFF;
               invoke(side);
           });
    // Count 0: tanpa sink. Count 1 type 1: tanpa
    // roadsign. Count 4 semua type 7.
    script(c,
           {"state get2d=0 roadsign=0",
            "state get2d=1 roadsign=0",
            "state get2d=5 roadsign=4"},
           {},
           "w157 fx count", [&](int side) {
               g_model[side][0][kCountOff] = 0;
               invoke(side);
               g_model[side][0][kCountOff] = 1;
               g_fx[side][0][kFxTypeOff] = 1;
               invoke(side);
               seedAll(side);
               g_model[side][0][kCountOff] = 4;
               g_fx[side][1][kFxTypeOff] = 7;
               invoke(side);
           });
    // modelIndex -1/0/19999 -> MODEL1 count 2.
    script(c,
           {"Get2dEffect[sink](model=MODEL1,idx=0,",
            "state get2d=6 roadsign=3 flag=1,modelIdx=19999,"},
           {},
           "w157 fx model index", [&](int side) {
               const int16_t idx[3] = {-1, 0, 19999};
               for (int i = 0; i < 3; ++i) {
                   setI16At(g_ent[side], kModelIdxOff, idx[i]);
                   invoke(side);
               }
           });
    // Matrix null: ref transform kamera.
    script(c,
           {"RenderRoadsign[sink](atomic=ATOM0,cam=CAMTRANS,"
            "camVal=3f800000/40000000/40400000,",
            "camMat=NULL,"},
           {"cam=MAT0POS"},
           "w157 fx matrix null", [&](int side) {
               setPtrAt(g_cam[side], 0x18, nullptr);
               invoke(side);
           });
    // Matrix MAT1 sejak awal.
    script(c,
           {"RenderRoadsign[sink](atomic=ATOM0,cam=MAT1POS,"
            "camVal=41300000/41a80000/41f80000,"},
           {},
           "w157 fx matrix1", [&](int side) {
               setPtrAt(g_cam[side], 0x18, g_mat[side][1]);
               invoke(side);
           });
    // Effect sama berulang (fxSel) + atomic
    // null/sentinel diteruskan apa adanya.
    script(c,
           {"RenderRoadsign[sink](atomic=NULL,cam=MAT0POS,",
            "RenderRoadsign[sink](atomic=SENTINEL,cam=MAT0POS,",
            "state get2d=3 roadsign=3"},
           {},
           "w157 fx effect ulang atomic", [&](int side) {
               g_pre.fxSel[0] = 0;
               g_pre.fxSel[1] = 0;
               g_pre.fxSel[2] = 0;
               setPtrAt(g_fx[side][0], kFxAtomicOff, nullptr);
               invoke(side);
               seedAll(side);
               g_pre.fxSel[0] = 0;
               g_pre.fxSel[1] = 0;
               g_pre.fxSel[2] = 0;
               setPtrAt(g_fx[side][0], kFxAtomicOff,
                        reinterpret_cast<void*>(
                            static_cast<uintptr_t>(0xDEAD0000u)));
               g_model[side][0][kCountOff] = 1;
               invoke(side);
           });
    // Mutasi 111/112 count shrink di Get2dEffect
    // pertama: cache, loop tetap 3.
    script(c,
           {"mutasi(mode=111)", "model0count=1,",
            "state get2d=3 roadsign=2"},
           {},
           "w157 fx mutasi get2d count1", [&](int side) {
               g_pre.mutateMode = 111;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=112)", "model0count=0,",
            "state get2d=3 roadsign=2"},
           {},
           "w157 fx mutasi get2d count0", [&](int side) {
               g_pre.mutateMode = 112;
               invoke(side);
           });
    // Mutasi 113 count grow dari preset 2: tetap 2.
    script(c,
           {"mutasi(mode=113)", "model0count=4,",
            "state get2d=2 roadsign=1"},
           {},
           "w157 fx mutasi get2d count grow", [&](int side) {
               g_model[side][0][kCountOff] = 2;
               g_pre.mutateMode = 113;
               invoke(side);
           });
    // Mutasi 114 ptrs[100] ditukar MODEL1:
    // model cache, Get2dEffect tetap MODEL0.
    script(c,
           {"mutasi(mode=114)", "ptrs[100]=MODEL1,",
            "Get2dEffect[sink](model=MODEL0,idx=2,"},
           {"model=MODEL1"},
           "w157 fx mutasi get2d ptrs", [&](int side) {
               g_pre.mutateMode = 114;
               invoke(side);
           });
    // Mutasi 115/116 flag/modelIndex ditukar:
    // gate/indeks tak dibaca ulang.
    script(c,
           {"mutasi(mode=115)", "flag=0,modelIdx=100,",
            "state get2d=3 roadsign=2"},
           {},
           "w157 fx mutasi get2d flag", [&](int side) {
               g_pre.mutateMode = 115;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=116)", "flag=1,modelIdx=0,",
            "state get2d=3 roadsign=2"},
           {},
           "w157 fx mutasi get2d index", [&](int side) {
               g_pre.mutateMode = 116;
               invoke(side);
           });
    // Mutasi 117 fx1 type jadi 7: roadsign 3.
    script(c,
           {"mutasi(mode=117)",
            "RenderRoadsign[sink](atomic=ATOM1,cam=MAT0POS,",
            "state get2d=3 roadsign=3"},
           {},
           "w157 fx mutasi get2d type", [&](int side) {
               g_pre.mutateMode = 117;
               invoke(side);
           });
    // Mutasi 118 fx2 atomic ditukar ATOM3.
    script(c,
           {"mutasi(mode=118)",
            "RenderRoadsign[sink](atomic=ATOM3,cam=MAT0POS,"},
           {"atomic=ATOM2"},
           "w157 fx mutasi get2d atomic", [&](int side) {
               g_pre.mutateMode = 118;
               invoke(side);
           });
    // Mutasi 119 matrix ditukar MAT1 di
    // Get2dEffect: ref roadsign MAT1POS (matrix
    // dimuat ulang tiap iterasi).
    script(c,
           {"mutasi(mode=119)",
            "RenderRoadsign[sink](atomic=ATOM0,cam=MAT1POS,"},
           {"cam=MAT0POS"},
           "w157 fx mutasi get2d matrix", [&](int side) {
               g_pre.mutateMode = 119;
               invoke(side);
           });
    // Mutasi 120 posisi transform ditukar,
    // matrix null: ref melihat 99.0f.
    script(c,
           {"mutasi(mode=120)",
            "cam=CAMTRANS,camVal=42c60000/40000000/40400000,"},
           {},
           "w157 fx mutasi get2d cam pos", [&](int side) {
               setPtrAt(g_cam[side], 0x18, nullptr);
               g_pre.mutateMode = 120;
               invoke(side);
           });
    // Mutasi 121 reentransi di Get2dEffect
    // pertama, preset count 2 type 7,7.
    script(c,
           {"mutasi(mode=121)", "reentransi-selesai",
            "state get2d=4 roadsign=4"},
           {},
           "w157 fx reentransi get2d", [&](int side) {
               g_model[side][0][kCountOff] = 2;
               g_fx[side][1][kFxTypeOff] = 7;
               g_pre.mutateMode = 121;
               invoke(side);
           });
    // Mutasi 131 count ditukar 0 di roadsign
    // pertama: loop tetap 3.
    script(c,
           {"mutasi(mode=131)", "model0count=0,",
            "state get2d=3 roadsign=2"},
           {},
           "w157 fx mutasi roadsign count", [&](int side) {
               g_pre.mutateMode = 131;
               invoke(side);
           });
    // Mutasi 132 matrix ditukar null di roadsign
    // pertama, preset count 2 type 7,7: iterasi
    // berikut ref transform.
    script(c,
           {"mutasi(mode=132)",
            "RenderRoadsign[sink](atomic=ATOM1,cam=CAMTRANS,"},
           {},
           "w157 fx mutasi roadsign matrix", [&](int side) {
               g_model[side][0][kCountOff] = 2;
               g_fx[side][1][kFxTypeOff] = 7;
               g_pre.mutateMode = 132;
               invoke(side);
           });
    // Mutasi 133 *camPos.x ditukar 999 lewat ref:
    // terlihat snapshot + roadsign berikut.
    script(c,
           {"mutasi(mode=133)", "mat0Pos=4479c000/",
            "camVal=4479c000/41a00000/41f00000,"},
           {},
           "w157 fx mutasi roadsign camref", [&](int side) {
               g_pre.mutateMode = 133;
               invoke(side);
           });
    // Mutasi 134 fx1 type jadi 1 di roadsign
    // pertama (preset fx1 type 7): tanpa roadsign
    // iterasi 1.
    script(c,
           {"mutasi(mode=134)", "state get2d=3 roadsign=2"},
           {"atomic=ATOM1"},
           "w157 fx mutasi roadsign type", [&](int side) {
               g_fx[side][1][kFxTypeOff] = 7;
               g_pre.mutateMode = 134;
               invoke(side);
           });
    // Mutasi 135 ptrs[100] ditukar di roadsign.
    script(c,
           {"mutasi(mode=135)", "ptrs[100]=MODEL1,",
            "state get2d=3 roadsign=2"},
           {"model=MODEL1"},
           "w157 fx mutasi roadsign ptrs", [&](int side) {
               g_pre.mutateMode = 135;
               invoke(side);
           });
    // Mutasi 136 reentransi di roadsign pertama,
    // preset count 2 type 7,7: bersarang penuh,
    // luar lanjut iterasi 1.
    script(c,
           {"mutasi(mode=136)", "reentransi-selesai",
            "state get2d=4 roadsign=4"},
           {},
           "w157 fx reentransi roadsign", [&](int side) {
               g_model[side][0][kCountOff] = 2;
               g_fx[side][1][kFxTypeOff] = 7;
               g_pre.mutateMode = 136;
               invoke(side);
           });
    // Mutasi 137 flag+index ditukar di roadsign.
    script(c,
           {"mutasi(mode=137)", "flag=0,modelIdx=0,",
            "state get2d=3 roadsign=2"},
           {},
           "w157 fx mutasi roadsign flag index",
           [&](int side) {
               g_pre.mutateMode = 137;
               invoke(side);
           });
    // Mutasi 138 fx1 atomic ditukar ATOM3 di
    // roadsign pertama, preset fx1 type 7.
    script(c,
           {"mutasi(mode=138)",
            "RenderRoadsign[sink](atomic=ATOM3,cam=MAT0POS,"},
           {"atomic=ATOM1"},
           "w157 fx mutasi roadsign atomic", [&](int side) {
               g_fx[side][1][kFxTypeOff] = 7;
               g_pre.mutateMode = 138;
               invoke(side);
           });
}

} // namespace wave157

// ------------------------------------------------------------- case
DT_TEST(wave157, w157_rope_remove,
        "_ZN5CRope6RemoveEv") {
    using namespace wave157;
    Sides sides;
    if (!setup(c, sides)) return;
    runRope(c);
}

DT_TEST(wave157, w157_entity_render_effects,
        "_ZN7CEntity13RenderEffectsEv") {
    using namespace wave157;
    Sides sides;
    if (!setup(c, sides)) return;
    runFx(c);
}
