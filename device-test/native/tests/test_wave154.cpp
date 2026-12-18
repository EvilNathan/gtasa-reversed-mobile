// Differential A/B wave 154: audit ulang sisa
// sesudah wave153 menilai ulang kantong
// blanket-label (preseden wave140-153) dan
// jujur -- CWorld::ProcessPedsAfterPreRender
// (88, TU asal Core/World.cpp, rev
// source/game/Core/World.cpp) +
// CAEAudioHardware::PauseAllSounds (96, TU asal
// Audio/AEAudioHardware.cpp, rev
// source/game/Audio/AEAudioHardware.cpp) = 2
// simbol, 184 byte, 2 badan, 2 case. HEAD
// 871d5d5 (wave153), verified 12.636/18.265
// (69,18%), cases 15.341, ADB offline saat
// ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.323 baris / 1.299 nama
// unik / 889.732 byte, semuanya `reversed`;
// sesudah file ini 1.321 / 1.297 / 889.548,
// cases 15.341 -> 15.343. Rekonsiliasi: klaim
// DT_TEST menutup 16.942 baris (12.636 verified
// + 4.306 reversed menunggu lulus perangkat);
// sesudah file ini 16.944 (12.636 + 4.308).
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
// KOREKSI kandidat header wave153:
// CPlayerSkin::Initialise 68 yang disebut
// kandidat di sana SUDAH terklaim wave63
// (w63_skin_init, regex-terlihat) -- bukan sisa,
// tidak diklaim ulang gelombang ini.
//
// Penilaian ulang (alasan baru terhadap label
// blanket World dan CAEAudioHardware di daftar
// hindari wave39-153; kedua simbol ini tidak
// pernah ditolak per simbol, hanya kena label
// keluarganya, dan keduanya kandidat eksplisit
// header wave153): badan
// ProcessPedsAfterPreRender bukan orkestrasi
// CWorld -- gate byte global
// CTimer::bSkipProcessThisFrame (bukan nol =
// ret tanpa sink), lalu traversal daftar
// ms_listMovingEntityPtrs: node {entity +0,
// next +8}, next dimuat SEBELUM sink (ldp orig
// / next-first ForEachInList rev), entity yang
// (byte +0x5A & 7) == 3 diteruskan field
// +0x538-nya ke satu sink PLT
// CPedIntelligence::ProcessAfterPreRender;
// urutan muat itu teramati mutasi 41-47. Badan
// PauseAllSounds bukan orkestrasi
// CAEAudioHardware -- gate byte m_bInitialised
// +0, lalu loop i < m_nNumAudioChannels
// (uint16 +0x4A dimuat ulang TIAP iterasi
// sesudah sink) memanggil virtual slot vtable
// +0x48 SetFrequencyScalingFactor(0.0f) pada
// m_pPhysicalAudioChannels[i] (+0xBF8) tanpa
// cek null; reload count itu teramati mutasi
// 11-13. Seluruh kedua badan teramati persis di
// perekam kedua DSO (sink PLT ProcessPeds via
// GOT, sink virtual PauseAllSounds via vtable
// fabrikasi per sisi dengan slot +0x48 =
// perekam yang sama dan slot lain perekam
// tak-terduga) + fabrikasi per sisi + global
// ProcessPeds di-seed in-place per sisi; isi
// seberang sink (ProcessAfterPreRender/
// SetFrequencyScalingFactor sungguhan, termasuk
// hasil kembali preset perekam yang diabaikan
// badan) tidak diklaim. Byte fabrikasi di luar
// field/global tidak disentuh badan (sentinel +
// hash fabrikasi di oracle). Tanpa cek null
// entity node (crash saat byte +0x5A dibaca --
// quirk, tidak diskrip), tanpa cek null intel
// +0x538 (null/sentinel diteruskan apa adanya),
// tanpa cek null channel/vptr PauseAllSounds
// (crash saat vtable dibaca -- tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev:
// badan rev ProcessPeds 0x60 byte (frame + muat
// head spekulatif sebelum cabang gate -- muat
// global yang sama, tidak teramati perekam
// selama storage global valid), PauseAllSounds
// 0x60 byte identik ukuran orig (b.lo rev vs
// b.lt orig pada index/count tak-negatif, movi
// d0 rev vs fmov s0,wzr orig -- bit 0.0f sama);
// setara modulo frame/muat spekulatif/GOT):
// orig ProcessPedsAfterPreRender 0x50CDC8: ldr
// x8,[GOT 0x8504B8] (GLOB_DAT ->
// CTimer::bSkipProcessThisFrame 0xBDC597), ldrb
// w8,[x8], cbnz ret; ldr x8,[GOT 0x84FD58]
// (GLOB_DAT -> ms_listMovingEntityPtrs
// 0xC18340), ldr x19,[x8] (head), cbz ret; loop
// ldp x8,x19,[x19] (entity,next dimuat bersama
// sebelum sink), ldrb w9,[x8,#0x5A], and w9,#7,
// cmp #3, b.ne lanjut; ldr x0,[x8,#0x538], bl
// PLT ProcessAfterPreRender (JUMP_SLOT
// 0x846268, _ZN16CPedIntelligence21ProcessAfter
// PreRenderEv); cbnz x19 loop. Orig
// PauseAllSounds 0x46DB58: ldrb w8,[x0], cbz
// ret; ldrh w8,[x19,#0x4A], cbz ret; add x21,
// x19,#0xBF8; loop ldr x0,[x21,x20,lsl #3],
// fmov s0,wzr, ldr x8,[x0], ldr x8,[x8,#0x48],
// blr x8; ldrh w8,[x19,#0x4A] (count dimuat
// ulang), add x20,#1, cmp x20,x8, b.lt loop.
// Tanpa divergensi terbukti, tanpa fix source.
// Sink PLT GOT diganti perekam kedua DSO (rev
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
// di-seed in-place base+0xBDC597 (bSkip 1 byte)
// + base+0xC18340 (head daftar 8 byte), bukan
// slotnya yang dipatch; rev via revNamedFn
// rev__ZN6CTimer21bSkipProcessThisFrameE /
// rev__ZN6CWorld23ms_listMovingEntityPtrsE;
// keduanya kedua sisi disimpan dan dipulihkan
// utuh sesudah case. Asimetri dinyatakan:
// alamat storage global + fabrikasi berbeda
// antar sisi secara inheren, perekam hanya
// mencatat tag fabrikasi + isi/hash persis.
// Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): PauseAllSounds 11
// count ditukar 2 di sink pertama (loop berhenti
// sesudah channel1), 12 count ditukar 6 (loop
// memanjang ke channel5), 13 count ditukar 0
// (berhenti sesudah channel0), 14 byte
// m_bInitialised ditukar 0 di sink pertama
// (tidak terlihat: gate dibaca sekali), 15
// array[1] ditukar CHAN5 di sink pertama
// (terlihat panggilan berikutnya), 16 array[0]
// ditukar CHAN5 di sink pertama (tidak terlihat:
// sudah dimuat), 17 vptr channel1 ditukar
// vtable-alt di sink pertama (sink berikutnya
// perekam-alt), 18 reentransi PauseAllSounds hw
// yang sama di sink pertama (bersarang penuh
// 0-3, luar lanjut 1-3), 19 byte initialised
// diset 0 lalu reentransi di sink pertama
// (bersarang kena gate, luar tetap lanjut).
// ProcessPeds 41 node0.next ditukar node5 di
// sink pertama (TIDAK terlihat: next sudah
// dimuat, traversal tetap 0/2/4), 42 node1.next
// ditukar node4 di sink pertama (terlihat:
// node2/3 terlewati), 43 byte tipe entity1 jadi
// 3 dan entity2 jadi 1 di sink pertama
// (terlihat), 44 field intel entity2 ditukar
// INTEL5 di sink pertama (terlihat), 45 head
// global ditukar null di sink pertama (tidak
// terlihat: head dimuat sekali), 46 byte skip
// ditukar 1 di sink pertama (tidak terlihat:
// gate dibaca sekali), 47 node2.entity ditukar
// entity5 bertipe 3 di sink pertama (terlihat
// dua kali: node2 + node5), 48 reentransi
// ProcessPeds daftar yang sama di sink pertama
// (bersarang penuh 0/2/4, luar lanjut 2/4), 49
// skip diset 1 lalu reentransi di sink pertama
// (bersarang kena gate, luar tetap lanjut).
// Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// CPlayerSkin::Initialise 68 (sudah terklaim
// wave63 w63_skin_init, kandidat header wave153
// keliru), Pump_SwapBuffers 88 (kandidat
// wave153, sekarang ditolak per simbol: Idle
// direct-bl 0x4D8E60 se-TU, sink tidak bisa
// perekam GOT), CCustomRoadsignMgr::
// SetupRoadsignAtomic 84 (kandidat wave153,
// sekarang ditolak per simbol:
// CreateRoadsignTexture direct-bl 0x6C9168
// se-TU), CPlayerSkin::Shutdown 16 (forwarding
// gate RemoveTxdSlot(m_txdSlot), CPlayerSkin),
// CPlayerSkin::EndFrontendSkinEdit 4 (skeleton
// ret), CPlayerInfo::BlowUpRCBuggy 152
// (virtual call slot 0x150 + FocusPed global,
// mahal), Clear 260 / StreamParachuteWeapon 296
// / Save 332 (orkestrasi CPlayerInfo sisa),
// CSkidmarks::Shutdown 40 (daftar hindari
// wave151), CGlass::Update 64 (CGlass),
// CWaterLevel::HandleBeachToysStuff 72
// (WaterLevel), emu_DropAltRenderTarget 76
// (EmuRenderTarget), RQ_Command_rqCleanup 108
// (RQ), OALSource::Pause 36 (gate ObtainSource
// direct-bl se-TU + alSourcePause, OpenAL),
// RasterCreatePostEffects 40 (gate return
// ext_RwRasterCreate + load depth camRaster,
// PostEffects), RQ_Command_rqSwapBuffers 4 /
// rqDebugMarker 12 (gate tail/glHint, RQ),
// CCollision::SortOutCollisionAfterLoad 48
// (orkestrasi sink murni, CCollision sisa),
// CPlantMgr::_ColEntityCache_Remove 48 (gate
// direct-bl FindInCache/ReleaseEntry se-TU,
// PlantMgr), CShopping::FindSectionInSection 68
// (gate && dua direct-bl FindSection se-TU,
// Shopping), CStreaming::LoadZoneVehicle 60 /
// LoadSceneCollision 64 (orkestrasi sink +
// direct-bl se-TU, CStreaming sebagai klaim),
// HDSkipInputData 16 (forwarding gate Seek +
// handle global; penugasan literalnya juga
// tidak ditemukan, dan badannya gate murni),
// finish_input_pass 20 / reset_marker_reader
// 32 / finish_output_pass 60 / start_pass_main
// 72 / start_pass_prep 72 / reset_input_
// controller 88 / start_pass_dpost 140 /
// post_process_1pass 148 / process_data_simple
// _main 184 / read_restart_marker 188 (jpeg
// controller), CRenderer::RenderFadingInUnder
// waterEntities 24 / RenderFadingInEntities 60
// (Renderer, direct-bl ext_ se-TU, ditolak
// wave140), CWaterLevel::ChangeWaterConfigura
// tion 32 (gate + direct-bl, WaterLevel),
// Java_..._NativeNotifyNetworkChange 56 (gate
// OS_ApplicationEvent, ditolak wave32),
// CEntity::UpdateRpHAnim 80 /
// PreRenderForGlassWindow 84 (metode state
// Entity, ditolak wave145), CWaterLevel::
// Shutdown 96 (state tekstur global, ditolak
// wave145), SetIfInteriorIplIsRequired 108
// (IplStore), CProjectileInfo::RemoveNotAdd 112
// (dispatch Projectile), JPegCompressScreenTo
// File 120 / ToBuffer 128 (direct-bl
// JPegCompressScreen se-TU), JPegDecompressTo
// VramFromBuffer 164 (direct-bl + memcpy
// 0x32000 + global FrontEndMenuManager),
// JPegCompressScreen 292 (orkestrasi kompresi),
// PluginAttach 184 (rantai orkestrasi 16
// PluginAttach), DoGameRestart 240 / DoGameState
// 800 (orkestrasi GameState), load_file 320 (nv
// libs + alokasi + AAsset/ftell), CEntity::Add
// 76 (gate direct-bl GetBoundRect/Add(rect)
// se-TU), C3dMarkers::PlaceMarkerSet 72 (gate
// direct-bl PlaceMarker se-TU), Interior_c::
// Furnish 64 (dispatch direct-bl) / Exit 84
// (direct-bl Unfurnish), TheGame 48 /
// Render2dStuffAfterFade 52 / RenderMenus 68 /
// InitialiseGame 68 / DoRWStuffEndOfFrame 72
// (orkestrasi Main), CWeapon::InitialiseWeapons
// 60 / ShutdownWeapons 44 / UpdateWeapons 28
// (orkestrasi sink), CEntity::SetModelIndex 52
// (gate direct-bl), RxRenderStateVectorGet
// DefaultRenderStateVector 104 (gate p2core/
// RwRenderState), _rwGLHandleBlend 248
// (RwRenderState), ClumpCollisionStreamRead 272
// (ColStore + alokasi CColModel + scratchpad),
// android_sigaction 124 (NVEvent + tabel
// callback old_sa), ES2RQShaderBinding::Setup
// 44 / RenderQueue::Kill 132 (RQ),
// VerifyContext 164 / ReleaseContext 292
// (OpenAL), CShadows::SetRenderModeForShadowType
// 148 (dispatch render-state murni, ditolak
// wave145 tanpa alasan baru), SetTargetCoords
// 156 (EmuRenderTarget + gradeBlur, ditolak
// wave145 tanpa alasan baru),
// ClumpAtomicGtaStreamRead 268 (8 sink stream,
// ditolak wave145 tanpa alasan baru),
// CDecisionMakerTypes::LoadEventIndices 288
// (sink file + sscanf tanpa cek batas, ditolak
// wave144 tanpa alasan baru), WorldSectorRender
// 304 (traversal callback, ditolak wave144
// tanpa alasan baru), HeapFreeBlocksNewEntry
// 220 (p2core), MOB_ConfigValueStr_KeyStr 200
// (OpenAL), CreateCarColourTexture 248
// (CFileLoader), saudara SetCustomCarPlateCB 56
// + AfterUpgradeCB 52 (traversal murni, ditolak
// wave127), CObject::CObject C1/C2 64 (gate:
// base ctor PLT + direct-bl Init), CHud::
// Initialise 244 / RenderEffects 236 /
// Render2dStuff 296 / FrontendIdle 304
// (orkestrasi sink murni), CPedStats::
// Initialise 144 (direct-bl LoadPedStats/
// LoadDefaultDecisionMaker), FurnitureManager
// _c::Init 184 (loop pool + direct-bl
// LoadFurniture), _CalcDistanceSqrToEntity 184
// (PlantMgr, wave138), GetNearestDistanceOf
// PedSphere 204 (Camera), openglDefaultAtomic
// ReinstanceCB 64 / pipeline init 80/88 /
// DrawStored 116 (pipeline), InitializeShader
// Closet 64 (ImplShader), RemoveRefsForAtomic
// 16 / GetGTA3ImgSize 12 (forwarding gate),
// CStreaming::RequestSpecialChar 8 (gate
// direct tail RequestSpecialModel se-TU),
// CAEAudioHardware::LoadSoundBank 20 /
// LoadSound 20 / PlayTrack 24 /
// StartTrackPlayback 32 (gate member sink,
// CAEAudioHardware), CCustomBuildingRenderer::
// Shutdown 20 / Initialise 36 (direct-bl
// CreatePipe/DestroyPipe se-TU), GetModelFrom
// Name 20 (tail gate + store global),
// CFileMgr::CloseFile 28 (gate sink, ditolak
// wave149), CFileLoader::AddTexDictionaries 28
// (tail gate, CFileLoader), CPostEffects::
// NightVisionSetLights 40 / InfraredVision*
// Lights 40 (gate ext_ sink, PostEffects),
// textureCompare 40 (staticOffsets null orig,
// beban dari alamat 0x8, ditolak wave149),
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal),
// NvCreateTextureFromHHDDSImage 432 (mahal),
// Models tersisa 20 baris jangan paksa, kantong
// kecil sisa (gate/skeleton/dtor D0 4-112 byte,
// CCheat 8-byte, Rs* stub, RenderQueue/
// CFileLoader/Interior SetupPeds-UpdatePeds 132
// direct-bl), dan sisa daftar hindari
// wave39-153 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper selain badan daun
// callback wave146-149, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers selain badan daun rqShutdown
// wave151, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff selain badan daun Shutdown
// wave152, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors selain badan daun ShutDown wave152,
// im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel, CFileLoader, CAEAudioHardware
// selain PauseAllSounds ini, p2core, MP3Bank,
// AEStream, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150, Shopping,
// D0 deleting-dtor, CRope/CRopes, CCollision
// sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo selain DeletePlayerSkin wave150 +
// LoadPlayerSkin wave151 + ArrestPlayer wave152
// + KillPlayer/SetPlayerSkin wave153,
// Fire/Projectile/Coronas/InteriorOffice,
// Main/Entity/Renderer/World selain utilitas
// bebas + ProcessPedsAfterPreRender ini,
// Roadsign/MobileMenu, nested Init/Fx Init,
// loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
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
// PerformanceWarning, Breakable*,
// HasLoadTask/AddLoaderTask, RenderStuffInBuffer/
// CPlaneTrails::Render, CSkidmarks::Shutdown,
// SurfaceInfos_c::Init, Fx_c::Init,
// GetModelFromName, CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-153 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.321
// ala wave92/111/114/117-154;
// CCustomRoadsignMgr::Initialise 132 (label
// blanket Roadsign, belum ditolak per simbol:
// FindTxdSlot("particle")/Push/SetCurrentTxd/
// RwTextureRead("roadsignfont")/store 0x3301 ke
// texture+0x60 tanpa cek null/pCharsetTex/Pop/
// RwRasterLock(raster,0,2) ke static
// pLockedCharsetRaster adrp 0xCC7EE8 -- global
// static + string literal, belum diaudit penuh
// gelombang ini), RenderQueue::Kill 132 (RQ),
// CPlayerInfo::BlowUpRCBuggy 152 tetap mahal
// virtual/FocusPed, Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 tetap ditolak direct-bl
// tanpa alasan baru, HDSkipInputData 16 tetap
// gate forwarding walau saudara callback
// tuntas, SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 tetap ditolak tanpa alasan baru,
// LoadEventIndices 288 / WorldSectorRender 304
// tetap ditolak tanpa alasan baru,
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
// Unchecked: entity node null ProcessPeds
// (crash saat byte +0x5A dibaca -- tidak
// diskrip), daftar siklus (loop tak berujung
// kedua sisi -- tidak diskrip), channel/vptr
// null PauseAllSounds (crash saat vtable dibaca
// -- tidak diskrip), count PauseAllSounds
// melebihi fabrikasi array (baca di luar
// fabrikasi -- tidak diskrip), isi seberang
// sink tidak diklaim (perekam menggantikannya;
// ProcessAfterPreRender/SetFrequencyScalingFactor
// sungguhan dan hasil kembali preset diabaikan
// badan), muat head spekulatif rev sebelum gate
// tidak teramati selama storage head valid,
// slot GOT/global rev di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w154_process_peds_after_pre_render
//     _ZN6CWorld25ProcessPedsAfterPreRenderEv
//     0x50CDC8
//   w154_pause_all_sounds
//     _ZN16CAEAudioHardware14PauseAllSoundsEv
//     0x46DB58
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

namespace wave154 {

constexpr size_t kEntSize = 0x548;
constexpr size_t kTypeOff = 0x5A;
constexpr size_t kIntelOff = 0x538;
constexpr size_t kBufSize = 0x40;
constexpr int kNodes = 6;
constexpr size_t kHwSize = 0xC28; // +0xBF8 array[6]
constexpr size_t kCountOff = 0x4A;
constexpr size_t kArrayOff = 0xBF8;
enum Claim { kPeds = 0, kPause = 1 };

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

struct Node {
    void* ent;
    void* next;
};
alignas(8) static Node g_node[2][kNodes];
alignas(8) static unsigned char g_ent[2][kNodes][kEntSize];
alignas(8) static unsigned char g_intel[2][kNodes][kBufSize];
alignas(8) static unsigned char g_hw[2][kHwSize];
alignas(8) static unsigned char g_chan[2][kNodes][kBufSize];
alignas(8) static void* g_vtable[2][16];
alignas(8) static void* g_vtableAlt[2][16];
unsigned char* g_skip[2] = {nullptr, nullptr};
void** g_head[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int processReturn = 0x333;
    int setFreqReturn = 0x444;
};
Preset g_pre;
int g_processCount = 0;
int g_setFreqCount = 0;

int rec_SetFreq(void* self, float factor);
int rec_SetFreqAlt(void* self, float factor);
int rec_Unexpected(void* self, float factor);

void seedAll(int side) {
    // Tipe: 3,1,3,0,0xFB (&7=3, bit tinggi junk),2.
    const unsigned char types[kNodes] = {3, 1, 3, 0, 0xFB, 2};
    for (int i = 0; i < kNodes; ++i) {
        for (size_t j = 0; j < kEntSize; ++j)
            g_ent[side][i][j] =
                (unsigned char)((j * 19 + i * 7 + 3) & 0xFF);
        g_ent[side][i][kTypeOff] = types[i];
        void* intel = g_intel[side][i];
        std::memcpy(g_ent[side][i] + kIntelOff, &intel,
                    sizeof intel);
        for (size_t j = 0; j < kBufSize; ++j) {
            g_intel[side][i][j] =
                (unsigned char)((j * 23 + i * 34 + 7) & 0xFF);
            g_chan[side][i][j] =
                (unsigned char)((j * 29 + i * 11 + 5) & 0xFF);
        }
        void* vptr = g_vtable[side];
        std::memcpy(g_chan[side][i], &vptr, sizeof vptr);
        g_node[side][i].ent = g_ent[side][i];
        g_node[side][i].next =
            i + 1 < kNodes ? (void*)&g_node[side][i + 1]
                           : nullptr;
    }
    for (int i = 0; i < 16; ++i) {
        g_vtable[side][i] =
            reinterpret_cast<void*>(&rec_Unexpected);
        g_vtableAlt[side][i] =
            reinterpret_cast<void*>(&rec_Unexpected);
    }
    g_vtable[side][9] =
        reinterpret_cast<void*>(&rec_SetFreq);
    g_vtableAlt[side][9] =
        reinterpret_cast<void*>(&rec_SetFreqAlt);
    for (size_t j = 0; j < kHwSize; ++j)
        g_hw[side][j] = (unsigned char)((j * 17 + 9) & 0xFF);
    g_hw[side][0] = 1;
    uint16_t count = 4;
    std::memcpy(g_hw[side] + kCountOff, &count, sizeof count);
    for (int i = 0; i < kNodes; ++i) {
        void* chan = g_chan[side][i];
        std::memcpy(g_hw[side] + kArrayOff + i * sizeof(void*),
                    &chan, sizeof chan);
    }
    *g_skip[side] = 0;
    *g_head[side] = &g_node[side][0];
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    if (p == reinterpret_cast<const void*>(
                 static_cast<uintptr_t>(0xDEAD0000u)))
        return "SENTINEL";
    if (p == g_hw[g_side]) return "HW";
    if (p == g_vtable[g_side]) return "VTABLE";
    if (p == g_vtableAlt[g_side]) return "VTABLEALT";
    for (int i = 0; i < kNodes; ++i) {
        if (p == &g_node[g_side][i]) return "NODE" + num(i);
        if (p == g_ent[g_side][i]) return "ENT" + num(i);
        if (p == g_intel[g_side][i]) return "INTEL" + num(i);
        if (p == g_chan[g_side][i]) return "CHAN" + num(i);
    }
    return "asing";
}
void* intelOf(int side, int i) {
    void* v = nullptr;
    std::memcpy(&v, g_ent[side][i] + kIntelOff, sizeof v);
    return v;
}
void setIntel(int side, int i, void* v) {
    std::memcpy(g_ent[side][i] + kIntelOff, &v, sizeof v);
}
uint16_t countOf(int side) {
    uint16_t v = 0;
    std::memcpy(&v, g_hw[side] + kCountOff, sizeof v);
    return v;
}
void setCount(int side, uint16_t v) {
    std::memcpy(g_hw[side] + kCountOff, &v, sizeof v);
}
void* chanOf(int side, int i) {
    void* v = nullptr;
    std::memcpy(&v, g_hw[side] + kArrayOff + i * sizeof(void*),
                sizeof v);
    return v;
}
void setChan(int side, int i, void* v) {
    std::memcpy(g_hw[side] + kArrayOff + i * sizeof(void*), &v,
                sizeof v);
}
std::string snapshot() {
    std::string s;
    for (int i = 0; i < kNodes; ++i) {
        if (i) s += ";";
        char buf[8];
        std::snprintf(buf, sizeof buf, "%02x",
                      g_ent[g_side][i][kTypeOff]);
        s += "n" + num(i) + ":" + ptrTag(g_node[g_side][i].ent) +
             ">" + ptrTag(g_node[g_side][i].next) + ",t" + buf +
             "," + ptrTag(intelOf(g_side, i));
    }
    return s;
}
std::string hwSnapshot() {
    std::string s = "init=" + num(g_hw[g_side][0]) +
                    ",count=" + num(countOf(g_side)) + ",array=";
    for (int i = 0; i < kNodes; ++i) {
        if (i) s += "/";
        void* vptr = nullptr;
        void* chan = chanOf(g_side, i);
        if (chan == g_chan[g_side][i])
            std::memcpy(&vptr, g_chan[g_side][i], sizeof vptr);
        s += ptrTag(chan) + "(" + ptrTag(vptr) + ")";
    }
    return s;
}
std::string fabHash() {
    std::string s;
    for (int i = 0; i < kNodes; ++i) {
        s += hashBytes(g_ent[g_side][i], kTypeOff) + "/" +
             hashBytes(g_ent[g_side][i] + kTypeOff + 1,
                       kIntelOff - kTypeOff - 1) +
             "/" +
             hashBytes(g_ent[g_side][i] + kIntelOff +
                           sizeof(void*),
                       kEntSize - kIntelOff - sizeof(void*)) +
             "/" + hashBytes(g_intel[g_side][i], kBufSize) +
             "/" +
             hashBytes(g_chan[g_side][i] + sizeof(void*),
                       kBufSize - sizeof(void*)) +
             ";";
    }
    s += hashBytes(g_hw[g_side] + 1, kCountOff - 1) + "/" +
         hashBytes(g_hw[g_side] + kCountOff + 2,
                   kArrayOff - kCountOff - 2);
    return s;
}
void dumpPedsState() {
    out("state process=" + num(g_processCount) +
        " skip=" + num(*g_skip[g_side]) +
        " head=" + ptrTag(*g_head[g_side]) +
        " list=" + snapshot() + " fabHash=" + fabHash());
}
void dumpPauseState() {
    out("state setFreq=" + num(g_setFreqCount) + " hw=" +
        hwSnapshot() + " fabHash=" + fabHash());
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-19, 41-49. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: // count ditukar 2 di sink pertama
        setCount(g_side, 2);
        break;
    case 12: // count ditukar 6
        setCount(g_side, 6);
        break;
    case 13: // count ditukar 0
        setCount(g_side, 0);
        break;
    case 14: // initialised ditukar 0
        g_hw[g_side][0] = 0;
        break;
    case 15: // array[1] ditukar CHAN5
        setChan(g_side, 1, g_chan[g_side][5]);
        break;
    case 16: // array[0] ditukar CHAN5
        setChan(g_side, 0, g_chan[g_side][5]);
        break;
    case 17: { // vptr channel1 ditukar alt
        void* vptr = g_vtableAlt[g_side];
        std::memcpy(g_chan[g_side][1], &vptr, sizeof vptr);
        break;
    }
    case 18: { // reentransi Pause hw sama
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kPause][g_side])(
            g_hw[g_side]);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 19: { // initialised=0 lalu reentransi
        g_hw[g_side][0] = 0;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kPause][g_side])(
            g_hw[g_side]);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 41: // node0.next ditukar (sudah dimuat)
        g_node[g_side][0].next = &g_node[g_side][5];
        break;
    case 42: // node1.next ditukar (belum dimuat)
        g_node[g_side][1].next = &g_node[g_side][4];
        break;
    case 43: // tipe entity1/entity2 ditukar
        g_ent[g_side][1][kTypeOff] = 3;
        g_ent[g_side][2][kTypeOff] = 1;
        break;
    case 44: // intel entity2 ditukar
        setIntel(g_side, 2, g_intel[g_side][5]);
        break;
    case 45: // head global ditukar null
        *g_head[g_side] = nullptr;
        break;
    case 46: // skip ditukar 1
        *g_skip[g_side] = 1;
        break;
    case 47: // node2.entity ditukar entity5
        g_node[g_side][2].ent = g_ent[g_side][5];
        break;
    case 48: { // reentransi ProcessPeds sama
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kPeds][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 49: { // skip=1 lalu reentransi (gate)
        *g_skip[g_side] = 1;
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kPeds][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    default:
        break;
    }
}
void tryMutate(int lo, int hi) {
    if (!g_pre.mutated && g_pre.mutateMode >= lo &&
        g_pre.mutateMode <= hi)
        doMutate(g_pre.mutateMode);
}
int rec_SetFreqImpl(const char* tag, void* self, float factor) {
    if (!g_inClaim || g_inRecorder) return 0;
    ++g_setFreqCount;
    uint32_t bits = 0;
    std::memcpy(&bits, &factor, sizeof bits);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", bits);
    g_inRecorder = true;
    out(std::string(tag) + "[sink](chan=" + ptrTag(self) +
        ",factorBits=" + buf + ",hw=" + hwSnapshot() + ")");
    g_inRecorder = false;
    if (g_setFreqCount == 1) tryMutate(11, 19);
    return g_pre.setFreqReturn;
}
int rec_SetFreq(void* self, float factor) {
    return rec_SetFreqImpl("SetFrequencyScalingFactor", self,
                           factor);
}
int rec_SetFreqAlt(void* self, float factor) {
    return rec_SetFreqImpl("SetFrequencyScalingFactorAlt",
                           self, factor);
}
int rec_Unexpected(void* self, float factor) {
    (void)factor;
    if (!g_inClaim || g_inRecorder) return 0;
    g_inRecorder = true;
    out("UnexpectedVirtual[sink](chan=" + ptrTag(self) + ")");
    g_inRecorder = false;
    return 0;
}
int rec_ProcessAfterPreRender(void* intel) {
    if (!g_inClaim || g_inRecorder) return 0;
    ++g_processCount;
    g_inRecorder = true;
    out("ProcessAfterPreRender[sink](intel=" + ptrTag(intel) +
        ",skip=" + num(*g_skip[g_side]) +
        ",head=" + ptrTag(*g_head[g_side]) +
        ",list=" + snapshot() + ")");
    g_inRecorder = false;
    if (g_processCount == 1) tryMutate(41, 49);
    return g_pre.processReturn;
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
    // Global kedua sisi disimpan/dipulihkan utuh.
    unsigned char savedSkip[2] = {};
    void* savedHead[2] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                *g_skip[i] = savedSkip[i];
                *g_head[i] = savedHead[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[2] = {
        "_ZN6CWorld25ProcessPedsAfterPreRenderEv",
        "_ZN16CAEAudioHardware14PauseAllSoundsEv"};
    const uintptr_t addr[2] = {0x50CDC8u, 0x46DB58u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w154 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w154 orig alamat ledger");
    if (!ok) return false;
    g_skip[0] =
        reinterpret_cast<unsigned char*>(base + 0xBDC597);
    g_head[0] = reinterpret_cast<void**>(base + 0xC18340);
    // Slot GOT data orig harus menunjuk storage itu.
    ok = *reinterpret_cast<void**>(base + 0x8504B8) ==
             static_cast<void*>(g_skip[0]) &&
         *reinterpret_cast<void**>(base + 0x84FD58) ==
             static_cast<void*>(g_head[0]);
    c.check(ok, "w154 slot GOT data orig global");
    if (!ok) return false;
    g_skip[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZN6CTimer21bSkipProcessThisFrameE"));
    g_head[1] = static_cast<void**>(c.revNamedFn(
        "rev__ZN6CWorld23ms_listMovingEntityPtrsE"));
    ok = g_skip[1] && g_head[1];
    c.check(ok, "w154 global rev");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        s.savedSkip[i] = *g_skip[i];
        s.savedHead[i] = *g_head[i];
    }
    s.saved = true;
    auto patchSink = [&](const char* name, void* value,
                         const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            const std::string names[2] = {
                name, std::string("rev_") + name};
            for (const std::string& n : names) {
                for (void** slot : findGotSlots(
                         g_claimFn[0][side], n.c_str())) {
                    ++found;
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, value))
                        ok = false;
                }
            }
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    patchSink("_ZN16CPedIntelligence21ProcessAfterPreRenderEv",
              reinterpret_cast<void*>(
                  &rec_ProcessAfterPreRender),
              "w154 slot GOT ProcessAfterPreRender");
    c.check(ok, "w154 GOT patch wave154");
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
        g_processCount = 0;
        g_setFreqCount = 0;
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

void runProcessPeds(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)();
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kPeds][side])();
        g_inClaim = false;
        dumpPedsState();
    };
    // Dasar: tipe 3,1,3,0,0xFB,2 -> sink INTEL0,
    // INTEL2, INTEL4 berurutan; panggilan kedua
    // tanpa seed ulang mengulang persis.
    script(c,
           {"ProcessAfterPreRender[sink](intel=INTEL0,",
            "ProcessAfterPreRender[sink](intel=INTEL2,",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=6 skip=0 head=NODE0"},
           {"intel=INTEL1", "intel=INTEL3", "intel=INTEL5"},
           "w154 peds dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Gate: skip 1 dan 255 ret tanpa sink; head
    // null skip 0 juga tanpa sink.
    script(c,
           {"state process=0 skip=255 head=NODE0",
            "state process=0 skip=0 head=NULL"},
           {"[sink]"},
           "w154 peds gate", [&](int side) {
               *g_skip[side] = 1;
               invoke(side);
               *g_skip[side] = 255;
               invoke(side);
               *g_skip[side] = 0;
               *g_head[side] = nullptr;
               invoke(side);
           });
    // Daftar satu node bukan ped, lalu satu node
    // ped (next null).
    script(c,
           {"state process=0 skip=0 head=NODE5",
            "ProcessAfterPreRender[sink](intel=INTEL0,",
            "state process=1 skip=0 head=NODE0"},
           {"intel=INTEL5"},
           "w154 peds tunggal", [&](int side) {
               *g_head[side] = &g_node[side][5];
               invoke(side);
               seedAll(side);
               g_node[side][0].next = nullptr;
               invoke(side);
           });
    // Intel null/sentinel diteruskan apa adanya.
    script(c,
           {"ProcessAfterPreRender[sink](intel=NULL,",
            "ProcessAfterPreRender[sink](intel=SENTINEL,",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=3"},
           {"intel=INTEL0", "intel=INTEL2"},
           "w154 peds intel null sentinel",
           [&](int side) {
               setIntel(side, 0, nullptr);
               setIntel(side, 2,
                        reinterpret_cast<void*>(
                            static_cast<uintptr_t>(
                                0xDEAD0000u)));
               invoke(side);
           });
    // Mutasi 41 di sink pertama: node0.next
    // ditukar node5, TIDAK terlihat (next sudah
    // dimuat) -- traversal tetap 0/2/4.
    script(c,
           {"mutasi(mode=41)",
            "ProcessAfterPreRender[sink](intel=INTEL2,",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=3"},
           {"intel=INTEL5"},
           "w154 peds mutasi next termuat",
           [&](int side) {
               g_pre.mutateMode = 41;
               invoke(side);
           });
    // Mutasi 42 di sink pertama: node1.next
    // ditukar node4, terlihat -- node2/3 terlewati.
    script(c,
           {"mutasi(mode=42)",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=2"},
           {"intel=INTEL2"},
           "w154 peds mutasi next belum termuat",
           [&](int side) {
               g_pre.mutateMode = 42;
               invoke(side);
           });
    // Mutasi 43 di sink pertama: tipe entity1
    // jadi 3, entity2 jadi 1 -- sink 0/1/4.
    script(c,
           {"mutasi(mode=43)",
            "ProcessAfterPreRender[sink](intel=INTEL1,",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=3"},
           {"intel=INTEL2"},
           "w154 peds mutasi tipe", [&](int side) {
               g_pre.mutateMode = 43;
               invoke(side);
           });
    // Mutasi 44 di sink pertama: intel entity2
    // ditukar INTEL5 -- sink kedua INTEL5.
    script(c,
           {"mutasi(mode=44)",
            "ProcessAfterPreRender[sink](intel=INTEL5,",
            "state process=3"},
           {"intel=INTEL2"},
           "w154 peds mutasi intel", [&](int side) {
               g_pre.mutateMode = 44;
               invoke(side);
           });
    // Mutasi 45 di sink pertama: head global
    // ditukar null, tidak terlihat traversal.
    script(c,
           {"mutasi(mode=45)",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=3 skip=0 head=NULL"},
           {},
           "w154 peds mutasi head", [&](int side) {
               g_pre.mutateMode = 45;
               invoke(side);
           });
    // Mutasi 46 di sink pertama: skip ditukar 1,
    // gate tidak dibaca ulang.
    script(c,
           {"mutasi(mode=46)",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=3 skip=1 head=NODE0"},
           {},
           "w154 peds mutasi skip", [&](int side) {
               g_pre.mutateMode = 46;
               invoke(side);
           });
    // Mutasi 47 di sink pertama: node2.entity
    // ditukar entity5 (tipe diset 3 sebelum
    // panggilan) -- INTEL5 di node2 dan node5.
    script(c,
           {"mutasi(mode=47)",
            "ProcessAfterPreRender[sink](intel=INTEL5,",
            "ProcessAfterPreRender[sink](intel=INTEL4,",
            "state process=4"},
           {"intel=INTEL2"},
           "w154 peds mutasi entity node",
           [&](int side) {
               g_ent[side][5][kTypeOff] = 3;
               g_pre.mutateMode = 47;
               invoke(side);
           });
    // Mutasi 48 reentransi daftar sama di sink
    // pertama: bersarang 0/2/4, luar lanjut 2/4.
    script(c,
           {"mutasi(mode=48)", "reentransi-selesai",
            "state process=6 skip=0 head=NODE0"},
           {},
           "w154 peds reentransi", [&](int side) {
               g_pre.mutateMode = 48;
               invoke(side);
           });
    // Mutasi 49 skip=1 lalu reentransi di sink
    // pertama: bersarang kena gate, luar lanjut.
    script(c,
           {"mutasi(mode=49)", "reentransi-selesai",
            "state process=3 skip=1 head=NODE0"},
           {},
           "w154 peds reentransi gate", [&](int side) {
               g_pre.mutateMode = 49;
               invoke(side);
           });
}

void runPauseAllSounds(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)(void*);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kPause][side])(
            g_hw[side]);
        g_inClaim = false;
        dumpPauseState();
    };
    // Dasar: count=4 -> virtual slot +0x48 pada
    // CHAN0..3 berurutan factorBits 0; panggilan
    // kedua tanpa seed ulang mengulang persis.
    script(c,
           {"SetFrequencyScalingFactor[sink](chan=CHAN0,"
            "factorBits=00000000,",
            "SetFrequencyScalingFactor[sink](chan=CHAN3,"
            "factorBits=00000000,",
            "state setFreq=8 hw=init=1,count=4"},
           {"chan=CHAN4", "chan=CHAN5", "UnexpectedVirtual"},
           "w154 pause dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Gate: initialised 0 count 4 tanpa sink;
    // initialised 255 count 0 tanpa sink.
    script(c,
           {"state setFreq=0 hw=init=0,count=4",
            "state setFreq=0 hw=init=255,count=0"},
           {"[sink]"},
           "w154 pause gate", [&](int side) {
               g_hw[side][0] = 0;
               invoke(side);
               seedAll(side);
               g_hw[side][0] = 255;
               setCount(side, 0);
               invoke(side);
           });
    // Count 1 dan count 6 (seluruh fabrikasi).
    script(c,
           {"state setFreq=1 hw=init=1,count=1",
            "SetFrequencyScalingFactor[sink](chan=CHAN5,",
            "state setFreq=7 hw=init=1,count=6"},
           {"UnexpectedVirtual"},
           "w154 pause count 1 dan 6", [&](int side) {
               setCount(side, 1);
               invoke(side);
               seedAll(side);
               setCount(side, 6);
               invoke(side);
           });
    // Mutasi 11 di sink pertama: count ditukar 2,
    // loop berhenti sesudah CHAN1 (reload count).
    script(c,
           {"mutasi(mode=11)",
            "SetFrequencyScalingFactor[sink](chan=CHAN1,",
            "state setFreq=2 hw=init=1,count=2"},
           {"chan=CHAN2"},
           "w154 pause mutasi count 2", [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12 di sink pertama: count ditukar 6,
    // loop memanjang sampai CHAN5.
    script(c,
           {"mutasi(mode=12)",
            "SetFrequencyScalingFactor[sink](chan=CHAN5,",
            "state setFreq=6 hw=init=1,count=6"},
           {},
           "w154 pause mutasi count 6", [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13 di sink pertama: count ditukar 0,
    // berhenti sesudah CHAN0.
    script(c,
           {"mutasi(mode=13)",
            "state setFreq=1 hw=init=1,count=0"},
           {"chan=CHAN1"},
           "w154 pause mutasi count 0", [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    // Mutasi 14 di sink pertama: initialised
    // ditukar 0, gate tidak dibaca ulang.
    script(c,
           {"mutasi(mode=14)",
            "SetFrequencyScalingFactor[sink](chan=CHAN3,",
            "state setFreq=4 hw=init=0,count=4"},
           {},
           "w154 pause mutasi initialised",
           [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
    // Mutasi 15 di sink pertama: array[1] ditukar
    // CHAN5, terlihat panggilan berikutnya.
    script(c,
           {"mutasi(mode=15)",
            "SetFrequencyScalingFactor[sink](chan=CHAN5,",
            "state setFreq=4"},
           {"chan=CHAN1,"},
           "w154 pause mutasi array1", [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    // Mutasi 16 di sink pertama: array[0] ditukar
    // CHAN5, tidak terlihat (sudah dimuat).
    script(c,
           {"mutasi(mode=16)",
            "SetFrequencyScalingFactor[sink](chan=CHAN1,",
            "state setFreq=4"},
           {"chan=CHAN5,"},
           "w154 pause mutasi array0", [&](int side) {
               g_pre.mutateMode = 16;
               invoke(side);
           });
    // Mutasi 17 di sink pertama: vptr CHAN1
    // ditukar vtable-alt, sink CHAN1 perekam-alt.
    script(c,
           {"mutasi(mode=17)",
            "SetFrequencyScalingFactorAlt[sink]"
            "(chan=CHAN1,",
            "state setFreq=4"},
           {"UnexpectedVirtual"},
           "w154 pause mutasi vptr", [&](int side) {
               g_pre.mutateMode = 17;
               invoke(side);
           });
    // Mutasi 18 reentransi hw sama di sink
    // pertama: bersarang CHAN0..3, luar lanjut
    // CHAN1..3.
    script(c,
           {"mutasi(mode=18)", "reentransi-selesai",
            "state setFreq=8 hw=init=1,count=4"},
           {},
           "w154 pause reentransi", [&](int side) {
               g_pre.mutateMode = 18;
               invoke(side);
           });
    // Mutasi 19 initialised=0 lalu reentransi di
    // sink pertama: bersarang kena gate, luar
    // tetap lanjut CHAN1..3.
    script(c,
           {"mutasi(mode=19)", "reentransi-selesai",
            "state setFreq=4 hw=init=0,count=4"},
           {},
           "w154 pause reentransi gate", [&](int side) {
               g_pre.mutateMode = 19;
               invoke(side);
           });
}

} // namespace wave154

// ------------------------------------------------------------- case
DT_TEST(wave154, w154_process_peds_after_pre_render,
        "_ZN6CWorld25ProcessPedsAfterPreRenderEv") {
    using namespace wave154;
    Sides sides;
    if (!setup(c, sides)) return;
    runProcessPeds(c);
}

DT_TEST(wave154, w154_pause_all_sounds,
        "_ZN16CAEAudioHardware14PauseAllSoundsEv") {
    using namespace wave154;
    Sides sides;
    if (!setup(c, sides)) return;
    runPauseAllSounds(c);
}
