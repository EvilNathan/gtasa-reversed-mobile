// Differential A/B wave 153: audit ulang sisa
// sesudah wave152 menilai ulang kantong
// blanket-label (preseden wave140-152) dan
// jujur -- CPlayerInfo::KillPlayer (88, TU
// asal Core/player.cpp, rev source/game/Core/
// PlayerInfo.cpp) + CPlayerInfo::SetPlayerSkin
// (72, TU yang sama) = 2 simbol, 160 byte, 2
// badan, 2 case. HEAD 2405219 (wave152),
// verified 12.636/18.265 (69,18%), cases
// 15.339, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.325 baris / 1.301 nama
// unik / 889.892 byte, semuanya `reversed`;
// sesudah file ini 1.323 / 1.299 / 889.732,
// cases 15.339 -> 15.341. Rekonsiliasi: klaim
// DT_TEST menutup 16.940 baris (12.636 verified
// + 4.304 reversed menunggu lulus perangkat);
// sesudah file ini 16.942 (12.636 + 4.306).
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
// blanket CPlayerInfo di daftar hindari
// wave39-152; kedua simbol ini tidak pernah
// ditolak per simbol, hanya kena label
// keluarganya, dan keduanya kandidat eksplisit
// header wave151+152): badan KillPlayer bukan
// orkestrasi CPlayerInfo -- gate byte
// PlayerState +0x118 (bukan nol = ret tanpa
// sink), lalu PlayerState=1 dan tepat 5 sink
// PLT berurutan CDarkel::ResetOnPlayerDeath(),
// CText::Get("DEAD") pada global TheText,
// CMessages::AddBigMessage(hasil Get, 4000, 2),
// CStats::IncrementStat(0x87, 1.0f),
// CGangWars::EndGangWar(false) tail; pola
// ArrestPlayer wave152 ditambah pasangan
// Get/AddBigMessage. Badan SetPlayerSkin bukan
// orkestrasi CPlayerInfo/CPlayerSkin --
// strncpy(m_skinName +0x1A1, name, 0x20) lalu
// DeletePlayerSkin ter-inline di kedua sisi
// (if (m_pSkinTexture +0x1C8) {
// RwTextureDestroy(field); field = nullptr; })
// dan field = CPlayerSkin::GetSkinTexture(
// m_skinName); pola LoadPlayerSkin wave151
// ditambah penulisan nama 32 byte di depan.
// ASIMETRI SINK LIBC DINYATAKAN EKSPLISIT:
// orig memanggil strncpy PLT, rev mengeja loop
// salin byte-per-byte + memset PLT untuk
// padding NUL (kompilasi NDK di bawah) --
// strncpy/memset TIDAK dipatch perekam (slot
// libc bersama, rev tidak memanggil strncpy di
// badan ini), kesetaraan dibuktikan oracle
// state m_skinName 32 byte persis (termasuk
// padding NUL, truncasi 32 tanpa NUL, nama
// kosong/31/32/40 byte, byte tinggi, junk
// sesudah NUL sumber, alias name==m_skinName)
// + snapshot nama di sink destroy/GetSkinTexture
// (destroy melihat nama BARU: salin mendahului
// delete, mutasi 62 membuktikannya). Seluruh
// kedua badan teramati persis di sink perekam
// GOT kedua DSO + fabrikasi per sisi + global
// TheText di-seed in-place per sisi; isi
// seberang sink (ResetOnPlayerDeath/Get/
// AddBigMessage/IncrementStat/EndGangWar/
// RwTextureDestroy/GetSkinTexture sungguhan,
// termasuk hasil kembali destroy yang diabaikan
// badan) tidak diklaim. Byte fabrikasi di luar
// field/global tidak disentuh badan (sentinel
// + hash fabrikasi di oracle). Tanpa cek null
// this (crash saat byte +0x118 / m_skinName
// disentuh) dan tanpa cek null name
// SetPlayerSkin (strncpy/loop membaca name[0]
// -- quirk, tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// PlayerInfo.cpp: badan rev KillPlayer 0x5C
// byte (4 byte lebih besar dari orig 0x58
// karena frame di prolog sebelum gate, tidak
// teramati perekam), SetPlayerSkin 0x7C byte
// (loop + memset padding, asimetri di atas);
// setara modulo frame/GOT/sink libc): orig
// KillPlayer 0x4F07A0: ldrb w8,[x0,#0x118],
// cbz lanjut, ret; orr w8,#1, strb [x0,#0x118],
// bl PLT ResetOnPlayerDeath (JUMP_SLOT
// 0x845FA0, _ZN7CDarkel18ResetOnPlayerDeathEv),
// ldr x0,[GOT 0x84C1A0] (GLOB_DAT -> TheText
// 0xCA0888), add x1,"DEAD" 0x75D076 (byte
// "DEAD\0" TERAMATI), bl PLT CText::Get
// (JUMP_SLOT 0x83DC48, _ZN5CText3GetEPKc), mov
// w1,#0xFA0, orr w2,#2, bl PLT AddBigMessage
// (JUMP_SLOT 0x844950,
// _ZN9CMessages13AddBigMessageEPtjt), fmov
// s0,#1.0, mov w0,#0x87, bl PLT IncrementStat
// (JUMP_SLOT 0x843368, _ZN6CStats13Increment
// StatEtf), mov w0,wzr, tail b PLT EndGangWar
// (JUMP_SLOT 0x845778,
// _ZN9CGangWars10EndGangWarEb). Orig
// SetPlayerSkin 0x4F0BE8: add x20,x19,#0x1A1,
// orr w2,#0x20, mov x0,x20, bl PLT strncpy
// (JUMP_SLOT 0x848CF8, strncpy@LIBC; x1=name
// apa adanya), ldr x0,[x19,#0x1C8], cbz lewati
// bl PLT RwTextureDestroy (JUMP_SLOT 0x8456F0,
// _Z16RwTextureDestroyP9RwTexture) + str xzr,
// [x19,#0x1C8]; mov x0,x20, bl PLT GetSkin
// Texture (JUMP_SLOT 0x847A20, _ZN11CPlayerSkin
// 14GetSkinTextureEPKc), str x0,[x19,#0x1C8],
// ret. Tanpa divergensi terbukti, tanpa fix
// source. Sink GOT diganti perekam kedua DSO
// (rev dicoba nama rev_ + nama polos, semua
// slot bernama itu dipatch dan dipulihkan
// sesudah case; kode lain pemakai slot tidak
// jalan selama case kecuali kode test sendiri
// yang berbagi slot rev -- perekam bukan-klaim
// Get/GetSkinTexture mengembalikan null dan
// destroy mengembalikan argumen apa adanya, di
// luar klaim; setup gagal eksplisit bila
// slot/global rev hilang, slot GOT data orig
// tidak menunjuk storage global ledger, atau fn
// orig bukan base+alamat ledger persis).
// Global orig di-seed in-place base+0xCA0888
// (storage TheText 0xAB0 byte, bukan slotnya
// yang dipatch); rev via revNamedFn
// rev_TheText; 0xAB0 byte kedua sisi disimpan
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
// sama tanpa seed ulang): KillPlayer 11 state
// ditukar 0 di ResetOnPlayerDeath (sink
// berikutnya tetap jalan, state akhir 0), 12
// byte TheText[0] diganti di Reset (hash di Get
// berubah), 13 reentransi klaim player yang
// sama di Reset (gate state=1 menahan
// bersarang, tanpa sink tambahan), 14
// reentransi klaim player nested state=0 di
// Reset (bersarang penuh 5 sink sebelum Get
// luar), 21 state ditukar 7 di Get, 22 unit
// wide[0] diganti di Get (AddBigMessage melihat
// isi termutasi), 23 reentransi nested di Get,
// 31 state ditukar 9 di AddBigMessage, 32
// reentransi nested di AddBigMessage, 41 state
// ditukar 5 di IncrementStat, 51 state ditukar
// 9 di EndGangWar. Hasil kembali Get di-preset
// per skrip (wide/null/sentinel) dan diteruskan
// badan ke AddBigMessage apa adanya (sentinel
// tidak di-deref perekam). SetPlayerSkin 61
// byte m_skinName[0] diganti di RwTextureDestroy
// (GetSkinTexture melihat nama termutasi), 62
// byte name sumber[0] diganti di destroy
// (m_skinName tidak berubah -- salin sudah
// selesai), 63 field ditukar TEX2 di destroy
// lalu ditimpa null store badan (GetSkinTexture
// melihat field=NULL), 64 reentransi klaim
// player nested nama lain di destroy pertama
// (bersarang penuh sebelum GetSkinTexture
// luar), 65 reentransi klaim player yang sama
// nama lain di destroy pertama (bersarang
// menyalin nama baru, menghancurkan TEX0 yang
// sama lagi, menyimpan hasil; luar lalu store
// null + GetSkinTexture nama baru + store), 71
// byte m_skinName[0] diganti di GetSkinTexture,
// 72 field ditukar TEX2 di GetSkinTexture lalu
// ditimpa store hasil (preset null), 73
// reentransi klaim nested di GetSkinTexture
// pertama. Hasil kembali GetSkinTexture
// di-preset per skrip (TEX2/null/sentinel) dan
// disimpan badan ke field; hasil kembali
// perekam destroy di-preset dan diabaikan
// badan. Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// CPlayerSkin::Shutdown 16 (forwarding gate
// RemoveTxdSlot(m_txdSlot), CPlayerSkin),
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
// 44 / RenderQueue::Kill 132 (RQ), VerifyContext
// 164 / ReleaseContext 292 (OpenAL),
// CShadows::SetRenderModeForShadowType 148
// (dispatch render-state murni, ditolak wave145
// tanpa alasan baru), SetTargetCoords 156
// (EmuRenderTarget + gradeBlur, ditolak wave145
// tanpa alasan baru), ClumpAtomicGtaStreamRead
// 268 (8 sink stream, ditolak wave145 tanpa
// alasan baru), CDecisionMakerTypes::
// LoadEventIndices 288 (sink file + sscanf tanpa
// cek batas, ditolak wave144 tanpa alasan baru),
// WorldSectorRender 304 (traversal callback,
// ditolak wave144 tanpa alasan baru),
// HeapFreeBlocksNewEntry 220 (p2core),
// MOB_ConfigValueStr_KeyStr 200 (OpenAL),
// CreateCarColourTexture 248 (CFileLoader),
// saudara SetCustomCarPlateCB 56 +
// AfterUpgradeCB 52 (traversal murni, ditolak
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
// wave39-152 utuh (CCheat, NVEvent/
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
// WaterLevel, CFileLoader, CAEAudioHardware,
// p2core, MP3Bank, AEStream, ColStore/IplStore
// selain AddCollisionNeededAtPosn wave150,
// Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision sisa, CAEPedSpeech, Interior_c/
// Group, CPlayerInfo selain DeletePlayerSkin
// wave150 + LoadPlayerSkin wave151 +
// ArrestPlayer wave152 + KillPlayer/SetPlayer
// Skin ini, Fire/Projectile/Coronas/
// InteriorOffice, Main/Entity/Renderer/World
// selain utilitas bebas, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen,
// CPlayerSkin selain kandidat Initialise di
// bawah, CAEStreamThread, TextureDatabaseEntry,
// CPlantColEntEntry, C3dMarker selain
// DeleteMarkerObject wave141,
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
// kantong wave92-152 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.323
// ala wave92/111/114/117-153; CPlayerSkin::
// Initialise 68 (label blanket CPlayerSkin,
// belum ditolak per simbol: AddTxdSlot("skin",
// "player", false) return di-store m_txdSlot
// 0xCE9C0C lalu Create(slot) + AddRef(m_txdSlot
// reload) -- global + string literal, belum
// diaudit disasm gelombang ini),
// CCustomRoadsignMgr::SetupRoadsignAtomic 84 /
// Initialise 132 (label blanket Roadsign),
// CWorld::ProcessPedsAfterPreRender 88 (World),
// Pump_SwapBuffers 88 (Main),
// CAEAudioHardware::PauseAllSounds 96
// (CAEAudioHardware), RenderQueue::Kill 132
// (RQ), CPlayerInfo::BlowUpRCBuggy 152 tetap
// mahal virtual/FocusPed, HDSkipInputData 16
// tetap gate forwarding walau saudara callback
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
// Unchecked: this null kedua badan (crash saat
// byte +0x118 / m_skinName disentuh -- tidak
// diskrip), name null SetPlayerSkin (crash saat
// name[0] dibaca strncpy/loop -- tidak
// diskrip), overlap name/m_skinName selain alias
// persis (UB strncpy, tidak diskrip), isi
// seberang sink tidak diklaim (perekam
// menggantikannya; Reset/Get/AddBigMessage/
// Increment/EndGangWar/destroy/GetSkinTexture
// sungguhan dan hasil kembali destroy preset
// diabaikan badan), sink libc strncpy orig vs
// loop+memset rev tidak dipatch (kesetaraan
// hanya oracle state 32 byte), slot GOT/global
// rev di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w153_kill_player
//     _ZN11CPlayerInfo10KillPlayerEv
//     0x4F07A0
//   w153_set_player_skin
//     _ZN11CPlayerInfo13SetPlayerSkinEPKc
//     0x4F0BE8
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

namespace wave153 {

constexpr size_t kBufSize = 0x40;
constexpr size_t kPlayerSize = 0x200;
constexpr size_t kStateOff = 0x118;  // PlayerState
constexpr size_t kSkinOff = 0x1A1;   // m_skinName[32]
constexpr size_t kSkinSize = 0x20;
constexpr size_t kFieldOff = 0x1C8;  // m_pSkinTexture
constexpr size_t kTheTextSize = 0xAB0;
enum Claim { kKill = 0, kSetSkin = 1 };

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
std::string hexBytes(const unsigned char* p, size_t n) {
    std::string s;
    char buf[4];
    for (size_t i = 0; i < n; ++i) {
        std::snprintf(buf, sizeof buf, "%02x", p[i]);
        s += buf;
    }
    return s;
}

alignas(8) static unsigned char g_player[2][kPlayerSize];
alignas(8) static unsigned char g_playerNested[kPlayerSize];
// Fabrikasi pointer: 0 TEX0, 1 TEX2.
alignas(8) static unsigned char g_buf[2][2][kBufSize];
alignas(8) static unsigned char g_name[2][kBufSize];
alignas(8) static unsigned char g_nameNested[kBufSize];
alignas(2) static uint16_t g_wide[2][16];
unsigned char* g_theText[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
unsigned char* g_curPlayer = nullptr;
unsigned char* g_curName = nullptr;
bool g_inClaim = false;
bool g_inRecorder = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int getReturnMode = 0;    // 0 wide, 1 null, 2 sentinel
    int skinReturnMode = 0;   // 0 TEX2, 1 null, 2 sentinel
    int destroyReturnMode = 0; // 0 arg, 1 null, 2 sentinel
};
Preset g_pre;
int g_resetCount = 0;
int g_getCount = 0;
int g_bigCount = 0;
int g_statCount = 0;
int g_gangCount = 0;
int g_destroyCount = 0;
int g_skinCount = 0;

void seedBuf(unsigned char* p, unsigned char base) {
    for (size_t i = 0; i < kBufSize; ++i)
        p[i] = (unsigned char)((i * 23 + base) & 0xFF);
}
void seedPlayer(unsigned char* player, unsigned char state) {
    for (size_t i = 0; i < kPlayerSize; ++i)
        player[i] = (unsigned char)((i * 19 + 3) & 0xFF);
    player[kStateOff] = state;
    // m_skinName lama "lama" + junk sesudah NUL.
    const char* old = "lama";
    for (size_t i = 0; i < kSkinSize; ++i)
        player[kSkinOff + i] =
            (unsigned char)(0xA0 + i);
    std::memcpy(player + kSkinOff, old, 5);
    void* field = nullptr;
    std::memcpy(player + kFieldOff, &field, sizeof field);
}
void seedName(unsigned char* buf, const std::string& name) {
    seedBuf(buf, 0x51);
    size_t n = name.size();
    if (n > kBufSize - 1) n = kBufSize - 1;
    std::memcpy(buf, name.data(), n);
    buf[n] = 0;
}
void seedWide(int side) {
    const uint16_t units[16] = {0x44, 0x45, 0x41, 0x44,
                                0x21, 0,    0x777, 0x888,
                                1,    2,    3,     4,
                                5,    6,    7,     8};
    std::memcpy(g_wide[side], units, sizeof units);
}
void seedTheText(int side) {
    for (size_t i = 0; i < kTheTextSize; ++i)
        g_theText[side][i] =
            (unsigned char)((i * 29 + 11) & 0xFF);
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    if (p == g_buf[g_side][0]) return "TEX0";
    if (p == g_buf[g_side][1]) return "TEX2";
    if (p == g_wide[g_side]) return "WIDE";
    if (p == reinterpret_cast<const void*>(
                 static_cast<uintptr_t>(0xDEAD0000u)))
        return "SENTINEL";
    return "asing";
}
void* fieldOf(unsigned char* player) {
    void* field = nullptr;
    std::memcpy(&field, player + kFieldOff, sizeof field);
    return field;
}
void setField(unsigned char* player, void* field) {
    std::memcpy(player + kFieldOff, &field, sizeof field);
}
std::string playerTag() {
    return g_curPlayer == g_playerNested ? "NESTED"
                                         : "OUTER";
}
std::string skinHex(const unsigned char* player) {
    return hexBytes(player + kSkinOff, kSkinSize);
}
std::string playerHash(const unsigned char* player) {
    // Hash di luar state/m_skinName/field.
    return hashBytes(player, kStateOff) + "/" +
           hashBytes(player + kStateOff + 1,
                     kSkinOff - kStateOff - 1) +
           "/" +
           hashBytes(player + kSkinOff + kSkinSize,
                     kFieldOff - kSkinOff - kSkinSize) +
           "/" +
           hashBytes(player + kFieldOff + sizeof(void*),
                     kPlayerSize - kFieldOff -
                         sizeof(void*));
}
std::string keyStr(const char* key) {
    if (!key) return "NULL";
    std::string s;
    for (size_t i = 0; i < 16 && key[i]; ++i) {
        unsigned char ch = (unsigned char)key[i];
        if (ch >= 0x20 && ch < 0x7F) {
            s += (char)ch;
        } else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            s += buf;
        }
    }
    return s;
}
std::string wideStr(const uint16_t* wide) {
    std::string s;
    char buf[8];
    for (size_t i = 0; i < 16 && wide[i]; ++i) {
        if (i) s += ",";
        std::snprintf(buf, sizeof buf, "%04x", wide[i]);
        s += buf;
    }
    return s;
}
void dumpKillState() {
    out("state reset=" + num(g_resetCount) +
        " get=" + num(g_getCount) +
        " big=" + num(g_bigCount) +
        " stat=" + num(g_statCount) +
        " gang=" + num(g_gangCount) +
        " outerState=" + num(g_player[g_side][kStateOff]) +
        " nestedState=" + num(g_playerNested[kStateOff]) +
        " theTextHash=" +
        hashBytes(g_theText[g_side], kTheTextSize) +
        " wideHash=" +
        hashBytes(reinterpret_cast<unsigned char*>(
                      g_wide[g_side]),
                  sizeof g_wide[g_side]) +
        " outerHash=" + playerHash(g_player[g_side]) +
        " nestedHash=" + playerHash(g_playerNested));
}
void dumpSetState() {
    out("state destroy=" + num(g_destroyCount) +
        " getSkin=" + num(g_skinCount) +
        " skin=" + skinHex(g_player[g_side]) +
        " field=" + ptrTag(fieldOf(g_player[g_side])) +
        " nestedSkin=" + skinHex(g_playerNested) +
        " nestedField=" + ptrTag(fieldOf(g_playerNested)) +
        " nameHash=" + hashBytes(g_name[g_side], kBufSize) +
        " outerHash=" + playerHash(g_player[g_side]) +
        " nestedHash=" + playerHash(g_playerNested));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-14/21-23/31-32/41/51, 61-65/71-73.
// Mode hanya dikonsumsi sink pemiliknya.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: // state ditukar 0 di Reset
        g_curPlayer[kStateOff] = 0;
        break;
    case 12: // byte TheText[0] diganti di Reset
        g_theText[g_side][0] ^= 0xFF;
        break;
    case 13: { // reentransi Kill player sama
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kKill][g_side])(
            g_curPlayer);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 14:   // reentransi Kill nested di Reset
    case 23:   // reentransi Kill nested di Get
    case 32: { // reentransi Kill nested di AddBig
        unsigned char* saved = g_curPlayer;
        g_curPlayer = g_playerNested;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kKill][g_side])(
            g_playerNested);
        g_curPlayer = saved;
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 21: // state ditukar 7 di Get
        g_curPlayer[kStateOff] = 7;
        break;
    case 22: // unit wide[0] diganti di Get
        g_wide[g_side][0] = 0x5A5A;
        break;
    case 31: // state ditukar 9 di AddBigMessage
    case 51: // state ditukar 9 di EndGangWar
        g_curPlayer[kStateOff] = 9;
        break;
    case 41: // state ditukar 5 di IncrementStat
        g_curPlayer[kStateOff] = 5;
        break;
    case 61: // m_skinName[0] diganti di destroy
    case 71: // m_skinName[0] diganti di GetSkin
        g_curPlayer[kSkinOff] ^= 0xFF;
        break;
    case 62: // name sumber[0] diganti di destroy
        g_curName[0] ^= 0xFF;
        break;
    case 63: // field ditukar TEX2 di destroy
    case 72: // field ditukar TEX2 di GetSkin
        setField(g_curPlayer, g_buf[g_side][1]);
        break;
    case 64:   // reentransi Set nested di destroy
    case 73: { // reentransi Set nested di GetSkin
        unsigned char* savedPlayer = g_curPlayer;
        unsigned char* savedName = g_curName;
        g_curPlayer = g_playerNested;
        g_curName = g_nameNested;
        using Fn = void (*)(void*, const char*);
        reinterpret_cast<Fn>(g_claimFn[kSetSkin][g_side])(
            g_playerNested,
            reinterpret_cast<const char*>(g_nameNested));
        g_curPlayer = savedPlayer;
        g_curName = savedName;
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 65: { // reentransi Set sama di destroy
        unsigned char* savedName = g_curName;
        g_curName = g_nameNested;
        using Fn = void (*)(void*, const char*);
        reinterpret_cast<Fn>(g_claimFn[kSetSkin][g_side])(
            g_curPlayer,
            reinterpret_cast<const char*>(g_nameNested));
        g_curName = savedName;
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
void rec_ResetOnPlayerDeath() {
    if (!g_inClaim || g_inRecorder) return;
    ++g_resetCount;
    g_inRecorder = true;
    out("ResetOnPlayerDeath[sink](player=" + playerTag() +
        ",state=" + num(g_curPlayer[kStateOff]) + ")");
    g_inRecorder = false;
    tryMutate(11, 14);
}
void* rec_CTextGet(void* self, const char* key) {
    if (!g_inClaim || g_inRecorder) return nullptr;
    ++g_getCount;
    g_inRecorder = true;
    out("CTextGet[sink](player=" + playerTag() +
        ",this=" +
        std::string(self == g_theText[g_side] ? "THETEXT"
                                              : "asing") +
        ",key=" + keyStr(key) +
        ",state=" + num(g_curPlayer[kStateOff]) +
        ",theTextHash=" +
        hashBytes(g_theText[g_side], kTheTextSize) + ")");
    g_inRecorder = false;
    tryMutate(21, 23);
    if (g_pre.getReturnMode == 1) return nullptr;
    if (g_pre.getReturnMode == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return g_wide[g_side];
}
void rec_AddBigMessage(void* text, uint32_t time,
                       uint32_t style) {
    if (!g_inClaim || g_inRecorder) return;
    ++g_bigCount;
    g_inRecorder = true;
    out("AddBigMessage[sink](player=" + playerTag() +
        ",text=" + ptrTag(text) + ",isi=" +
        (text == g_wide[g_side] ? wideStr(g_wide[g_side])
                                : std::string("-")) +
        ",time=" + num(time) + ",style=" + num(style) +
        ",state=" + num(g_curPlayer[kStateOff]) + ")");
    g_inRecorder = false;
    tryMutate(31, 32);
}
void rec_IncrementStat(uint32_t stat, float value) {
    if (!g_inClaim || g_inRecorder) return;
    ++g_statCount;
    uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof bits);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", bits);
    g_inRecorder = true;
    out("IncrementStat[sink](player=" + playerTag() +
        ",stat=" + num(stat) + ",nilaiBits=" + buf +
        ",state=" + num(g_curPlayer[kStateOff]) + ")");
    g_inRecorder = false;
    tryMutate(41, 41);
}
void rec_EndGangWar(uint32_t arg) {
    if (!g_inClaim || g_inRecorder) return;
    ++g_gangCount;
    g_inRecorder = true;
    out("EndGangWar[sink](player=" + playerTag() +
        ",arg=" + num(arg) +
        ",state=" + num(g_curPlayer[kStateOff]) + ")");
    g_inRecorder = false;
    tryMutate(51, 51);
}
void* rec_RwTextureDestroy(void* tex) {
    if (!g_inClaim || g_inRecorder) return tex;
    ++g_destroyCount;
    g_inRecorder = true;
    out("RwTextureDestroy[sink](player=" + playerTag() +
        ",tex=" + ptrTag(tex) +
        ",skin=" + skinHex(g_curPlayer) +
        ",field=" + ptrTag(fieldOf(g_curPlayer)) + ")");
    g_inRecorder = false;
    if (g_destroyCount == 1) tryMutate(61, 65);
    if (g_pre.destroyReturnMode == 1) return nullptr;
    if (g_pre.destroyReturnMode == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return tex;
}
void* rec_GetSkinTexture(const char* name) {
    if (!g_inClaim || g_inRecorder) return nullptr;
    ++g_skinCount;
    const unsigned char* player =
        name == reinterpret_cast<const char*>(
                    g_playerNested + kSkinOff)
            ? g_playerNested
            : g_player[g_side];
    g_inRecorder = true;
    out("GetSkinTexture[sink](player=" +
        std::string(player == g_playerNested ? "NESTED"
                                             : "OUTER") +
        ",nama=" +
        (name ? hexBytes(
                    reinterpret_cast<const unsigned char*>(
                        name),
                    kSkinSize)
              : std::string("NULL")) +
        ",field=" + ptrTag(fieldOf(
                        const_cast<unsigned char*>(player))) +
        ")");
    g_inRecorder = false;
    if (g_skinCount == 1) tryMutate(71, 73);
    if (g_pre.skinReturnMode == 1) return nullptr;
    if (g_pre.skinReturnMode == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return g_buf[g_side][1];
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
    unsigned char savedTheText[2][kTheTextSize] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i)
                std::memcpy(g_theText[i], savedTheText[i],
                            kTheTextSize);
        }
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[2] = {
        "_ZN11CPlayerInfo10KillPlayerEv",
        "_ZN11CPlayerInfo13SetPlayerSkinEPKc"};
    const uintptr_t addr[2] = {0x4F07A0u, 0x4F0BE8u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w153 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w153 orig alamat ledger");
    if (!ok) return false;
    g_theText[0] =
        reinterpret_cast<unsigned char*>(base + 0xCA0888);
    // Slot GOT data orig harus menunjuk storage itu.
    ok = *reinterpret_cast<void**>(base + 0x84C1A0) ==
         static_cast<void*>(g_theText[0]);
    c.check(ok, "w153 slot GOT data orig TheText");
    if (!ok) return false;
    g_theText[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev_TheText"));
    ok = g_theText[1] != nullptr;
    c.check(ok, "w153 global rev TheText");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i)
        std::memcpy(s.savedTheText[i], g_theText[i],
                    kTheTextSize);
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
    patchSink("_ZN7CDarkel18ResetOnPlayerDeathEv",
              reinterpret_cast<void*>(
                  &rec_ResetOnPlayerDeath),
              "w153 slot GOT ResetOnPlayerDeath");
    patchSink("_ZN5CText3GetEPKc",
              reinterpret_cast<void*>(&rec_CTextGet),
              "w153 slot GOT CTextGet");
    patchSink("_ZN9CMessages13AddBigMessageEPtjt",
              reinterpret_cast<void*>(&rec_AddBigMessage),
              "w153 slot GOT AddBigMessage");
    patchSink("_ZN6CStats13IncrementStatEtf",
              reinterpret_cast<void*>(&rec_IncrementStat),
              "w153 slot GOT IncrementStat");
    patchSink("_ZN9CGangWars10EndGangWarEb",
              reinterpret_cast<void*>(&rec_EndGangWar),
              "w153 slot GOT EndGangWar");
    patchSink("_Z16RwTextureDestroyP9RwTexture",
              reinterpret_cast<void*>(&rec_RwTextureDestroy),
              "w153 slot GOT RwTextureDestroy");
    patchSink("_ZN11CPlayerSkin14GetSkinTextureEPKc",
              reinterpret_cast<void*>(&rec_GetSkinTexture),
              "w153 slot GOT GetSkinTexture");
    c.check(ok, "w153 GOT patch wave153");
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
        g_resetCount = 0;
        g_getCount = 0;
        g_bigCount = 0;
        g_statCount = 0;
        g_gangCount = 0;
        g_destroyCount = 0;
        g_skinCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        for (int i = 0; i < 2; ++i)
            seedBuf(g_buf[side][i],
                    (unsigned char)(7 + i * 34));
        seedPlayer(g_player[side], 0);
        seedPlayer(g_playerNested, 0);
        setField(g_player[side], g_buf[side][0]);
        setField(g_playerNested, g_buf[side][0]);
        seedName(g_name[side], "skin_abc");
        seedName(g_nameNested, "nested_skin");
        seedWide(side);
        seedTheText(side);
        g_curPlayer = g_player[side];
        g_curName = g_name[side];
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

void runKillPlayer(dt::Ctx& c) {
    auto invoke = [&](int side) {
        g_curPlayer = g_player[side];
        using Fn = void (*)(void*);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kKill][side])(
            g_player[side]);
        g_inClaim = false;
        dumpKillState();
    };
    auto call = [&](int side, unsigned char state) {
        seedPlayer(g_player[side], state);
        seedPlayer(g_playerNested, 0);
        invoke(side);
    };
    // Dasar: state=0 -> state=1 sebelum sink
    // pertama, 5 sink berurutan argumen persis;
    // panggilan kedua tanpa seed ulang kena gate
    // state=1, tanpa sink tambahan.
    script(c,
           {"ResetOnPlayerDeath[sink](player=OUTER,state=1)",
            "CTextGet[sink](player=OUTER,this=THETEXT,"
            "key=DEAD,state=1,",
            "AddBigMessage[sink](player=OUTER,text=WIDE,"
            "isi=0044,0045,0041,0044,0021,time=4000,"
            "style=2,state=1)",
            "IncrementStat[sink](player=OUTER,stat=135,"
            "nilaiBits=3f800000,state=1)",
            "EndGangWar[sink](player=OUTER,arg=0,state=1)",
            "state reset=1 get=1 big=1 stat=1 gang=1 "
            "outerState=1"},
           {"reset=2"},
           "w153 kill dasar", [&](int side) {
               call(side, 0);
               invoke(side);
           });
    // Gate: state bukan nol (1/2/255) ret tanpa
    // sink, byte tidak disentuh.
    script(c,
           {"state reset=0 get=0 big=0 stat=0 gang=0 "
            "outerState=255"},
           {"[sink]"},
           "w153 kill gate", [&](int side) {
               call(side, 1);
               call(side, 2);
               call(side, 255);
           });
    // Hasil Get preset null diteruskan apa adanya.
    script(c,
           {"AddBigMessage[sink](player=OUTER,text=NULL,"
            "isi=-,time=4000,style=2,state=1)"},
           {"text=WIDE"},
           "w153 kill get null", [&](int side) {
               g_pre.getReturnMode = 1;
               call(side, 0);
           });
    // Hasil Get preset sentinel diteruskan apa
    // adanya, tidak di-deref perekam.
    script(c,
           {"AddBigMessage[sink](player=OUTER,"
            "text=SENTINEL,isi=-,time=4000,style=2,"
            "state=1)"},
           {"text=WIDE"},
           "w153 kill get sentinel", [&](int side) {
               g_pre.getReturnMode = 2;
               call(side, 0);
           });
    // Mutasi 11 di Reset: state ditukar 0, sink
    // berikutnya tetap jalan, state akhir 0.
    script(c,
           {"mutasi(mode=11)",
            "CTextGet[sink](player=OUTER,this=THETEXT,"
            "key=DEAD,state=0,",
            "state reset=1 get=1 big=1 stat=1 gang=1 "
            "outerState=0"},
           {},
           "w153 kill mutasi state reset",
           [&](int side) {
               g_pre.mutateMode = 11;
               call(side, 0);
           });
    // Mutasi 12 di Reset: byte TheText diganti
    // sebelum Get membaca global yang sama.
    script(c,
           {"mutasi(mode=12)",
            "state reset=1 get=1 big=1 stat=1 gang=1 "
            "outerState=1"},
           {},
           "w153 kill mutasi thetext", [&](int side) {
               g_pre.mutateMode = 12;
               call(side, 0);
           });
    // Mutasi 13 reentransi player sama di Reset:
    // gate state=1 menahan bersarang.
    script(c,
           {"mutasi(mode=13)", "reentransi-selesai",
            "state reset=1 get=1 big=1 stat=1 gang=1 "
            "outerState=1"},
           {"player=NESTED"},
           "w153 kill reentransi sama", [&](int side) {
               g_pre.mutateMode = 13;
               call(side, 0);
           });
    // Mutasi 14 reentransi nested di Reset:
    // bersarang penuh 5 sink sebelum Get luar.
    script(c,
           {"mutasi(mode=14)",
            "ResetOnPlayerDeath[sink](player=NESTED,"
            "state=1)",
            "EndGangWar[sink](player=NESTED,arg=0,",
            "reentransi-selesai",
            "state reset=2 get=2 big=2 stat=2 gang=2 "
            "outerState=1 nestedState=1"},
           {},
           "w153 kill reentransi nested reset",
           [&](int side) {
               g_pre.mutateMode = 14;
               call(side, 0);
           });
    // Mutasi 21 di Get: state ditukar 7, sink
    // berikutnya melihatnya, state akhir 7.
    script(c,
           {"mutasi(mode=21)",
            "AddBigMessage[sink](player=OUTER,text=WIDE,",
            "state reset=1 get=1 big=1 stat=1 gang=1 "
            "outerState=7"},
           {},
           "w153 kill mutasi state get", [&](int side) {
               g_pre.mutateMode = 21;
               call(side, 0);
           });
    // Mutasi 22 di Get: unit wide diganti sebelum
    // AddBigMessage menerima pointer yang sama.
    script(c,
           {"mutasi(mode=22)",
            "isi=5a5a,0045,0041,0044,0021,time=4000"},
           {},
           "w153 kill mutasi wide", [&](int side) {
               g_pre.mutateMode = 22;
               call(side, 0);
           });
    // Mutasi 23 reentransi nested di Get.
    script(c,
           {"mutasi(mode=23)",
            "ResetOnPlayerDeath[sink](player=NESTED,",
            "reentransi-selesai",
            "state reset=2 get=2 big=2 stat=2 gang=2"},
           {},
           "w153 kill reentransi nested get",
           [&](int side) {
               g_pre.mutateMode = 23;
               call(side, 0);
           });
    // Mutasi 31 di AddBigMessage: state ditukar 9.
    script(c,
           {"mutasi(mode=31)",
            "IncrementStat[sink](player=OUTER,stat=135,"
            "nilaiBits=3f800000,state=9)",
            "outerState=9"},
           {},
           "w153 kill mutasi state big", [&](int side) {
               g_pre.mutateMode = 31;
               call(side, 0);
           });
    // Mutasi 32 reentransi nested di AddBigMessage.
    script(c,
           {"mutasi(mode=32)",
            "ResetOnPlayerDeath[sink](player=NESTED,",
            "reentransi-selesai",
            "state reset=2 get=2 big=2 stat=2 gang=2"},
           {},
           "w153 kill reentransi nested big",
           [&](int side) {
               g_pre.mutateMode = 32;
               call(side, 0);
           });
    // Mutasi 41 di IncrementStat: state ditukar 5,
    // EndGangWar melihatnya.
    script(c,
           {"mutasi(mode=41)",
            "EndGangWar[sink](player=OUTER,arg=0,state=5)",
            "outerState=5"},
           {},
           "w153 kill mutasi state stat",
           [&](int side) {
               g_pre.mutateMode = 41;
               call(side, 0);
           });
    // Mutasi 51 di EndGangWar (tail): state
    // ditukar di sink terakhir, tidak ditimpa lagi.
    script(c,
           {"mutasi(mode=51)",
            "state reset=1 get=1 big=1 stat=1 gang=1 "
            "outerState=9"},
           {},
           "w153 kill mutasi gang", [&](int side) {
               g_pre.mutateMode = 51;
               call(side, 0);
           });
}

void runSetPlayerSkin(dt::Ctx& c) {
    auto invoke = [&](int side, const char* name) {
        g_curPlayer = g_player[side];
        g_curName = g_name[side];
        using Fn = void (*)(void*, const char*);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kSetSkin][side])(
            g_player[side], name);
        g_inClaim = false;
        dumpSetState();
    };
    auto call = [&](int side, const std::string& name,
                    void* field) {
        seedPlayer(g_player[side], 0);
        seedPlayer(g_playerNested, 0);
        setField(g_player[side], field);
        setField(g_playerNested, g_buf[side][0]);
        seedName(g_name[side], name);
        seedName(g_nameNested, "nested_skin");
        invoke(side,
               reinterpret_cast<const char*>(g_name[side]));
    };
    // Dasar: nama baru tersalin 32 byte (padding
    // NUL) SEBELUM destroy melihatnya, destroy
    // TEX0, GetSkinTexture nama yang sama dengan
    // field sudah null, hasil TEX2 disimpan;
    // panggilan kedua tanpa seed ulang menghancur-
    // kan TEX2 dan menyimpan TEX2 lagi. Hasil
    // kembali perekam destroy preset sentinel
    // diabaikan.
    script(c,
           {"RwTextureDestroy[sink](player=OUTER,tex=TEX0,"
            "skin=736b696e5f6162630000000000000000"
            "00000000000000000000000000000000,"
            "field=TEX0)",
            "GetSkinTexture[sink](player=OUTER,"
            "nama=736b696e5f6162630000000000000000"
            "00000000000000000000000000000000,"
            "field=NULL)",
            "state destroy=2 getSkin=2 "
            "skin=736b696e5f6162630000000000000000"
            "00000000000000000000000000000000 "
            "field=TEX2"},
           {},
           "w153 setskin dasar", [&](int side) {
               g_pre.destroyReturnMode = 2;
               call(side, "skin_abc", g_buf[side][0]);
               invoke(side, reinterpret_cast<const char*>(
                                g_name[side]));
           });
    // Field null: destroy tidak jalan, nama tetap
    // tersalin dan hasil disimpan.
    script(c,
           {"state destroy=0 getSkin=1", "field=TEX2"},
           {"RwTextureDestroy[sink]"},
           "w153 setskin field null", [&](int side) {
               call(side, "skin_abc", nullptr);
           });
    // Nama kosong: m_skinName 32 byte nol semua
    // (junk lama tertimpa padding).
    script(c,
           {"skin=00000000000000000000000000000000"
            "00000000000000000000000000000000 "
            "field=TEX2"},
           {},
           "w153 setskin kosong", [&](int side) {
               call(side, "", g_buf[side][0]);
           });
    // Nama 31 byte: tepat satu NUL padding.
    script(c,
           {"skin=61616161616161616161616161616161"
            "61616161616161616161616161616100 "
            "field=TEX2"},
           {},
           "w153 setskin 31", [&](int side) {
               call(side, std::string(31, 'a'),
                    g_buf[side][0]);
           });
    // Nama 32 byte: tanpa NUL dalam 32 byte.
    script(c,
           {"skin=62626262626262626262626262626262"
            "62626262626262626262626262626262 "
            "field=TEX2"},
           {},
           "w153 setskin 32", [&](int side) {
               call(side, std::string(32, 'b'),
                    g_buf[side][0]);
           });
    // Nama 40 byte: tertruncasi 32 byte pertama.
    script(c,
           {"skin=63636363636363636363636363636363"
            "63636363636363636363636363636363 "
            "field=TEX2"},
           {},
           "w153 setskin truncasi", [&](int side) {
               call(side, std::string(40, 'c'),
                    g_buf[side][0]);
           });
    // Byte tinggi apa adanya + padding NUL.
    script(c,
           {"skin=80ff6162630000000000000000000000"
            "00000000000000000000000000000000 "
            "field=TEX2"},
           {},
           "w153 setskin byte tinggi", [&](int side) {
               call(side,
                    std::string("\x80\xff", 2) + "abc",
                    g_buf[side][0]);
           });
    // Alias persis name==m_skinName berisi
    // "alias" + junk sesudah NUL: padding nol
    // menimpa junk, destroy/GetSkin nama alias.
    script(c,
           {"skin=616c6961730000000000000000000000"
            "00000000000000000000000000000000 "
            "field=TEX2"},
           {},
           "w153 setskin alias", [&](int side) {
               seedPlayer(g_player[side], 0);
               seedPlayer(g_playerNested, 0);
               setField(g_player[side], g_buf[side][0]);
               setField(g_playerNested, g_buf[side][0]);
               std::memcpy(g_player[side] + kSkinOff,
                           "alias", 6);
               invoke(side, reinterpret_cast<const char*>(
                                g_player[side] + kSkinOff));
           });
    // Alias persis tanpa NUL dalam 32 byte:
    // identitas 32 byte apa adanya.
    script(c,
           {"skin=64646464646464646464646464646464"
            "64646464646464646464646464646464 "
            "field=TEX2"},
           {},
           "w153 setskin alias penuh", [&](int side) {
               seedPlayer(g_player[side], 0);
               seedPlayer(g_playerNested, 0);
               setField(g_player[side], g_buf[side][0]);
               setField(g_playerNested, g_buf[side][0]);
               std::memset(g_player[side] + kSkinOff, 'd',
                           kSkinSize);
               invoke(side, reinterpret_cast<const char*>(
                                g_player[side] + kSkinOff));
           });
    // Hasil GetSkinTexture preset null disimpan.
    script(c,
           {"state destroy=1 getSkin=1", "field=NULL"},
           {"field=TEX2"},
           "w153 setskin hasil null", [&](int side) {
               g_pre.skinReturnMode = 1;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Hasil GetSkinTexture preset sentinel disimpan
    // apa adanya.
    script(c,
           {"state destroy=1 getSkin=1", "field=SENTINEL"},
           {},
           "w153 setskin hasil sentinel", [&](int side) {
               g_pre.skinReturnMode = 2;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 61 di destroy: m_skinName[0] diganti,
    // GetSkinTexture melihat nama termutasi.
    script(c,
           {"mutasi(mode=61)",
            "GetSkinTexture[sink](player=OUTER,"
            "nama=8c6b696e5f6162630000000000000000"},
           {},
           "w153 setskin mutasi skin destroy",
           [&](int side) {
               g_pre.mutateMode = 61;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 62 di destroy: name sumber diganti
    // sesudah salin selesai, m_skinName utuh.
    script(c,
           {"mutasi(mode=62)",
            "skin=736b696e5f6162630000000000000000"
            "00000000000000000000000000000000 "
            "field=TEX2"},
           {},
           "w153 setskin mutasi sumber destroy",
           [&](int side) {
               g_pre.mutateMode = 62;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 63 di destroy: field ditukar TEX2
    // lalu ditimpa null store badan.
    script(c,
           {"mutasi(mode=63)",
            "GetSkinTexture[sink](player=OUTER,",
            "field=NULL)"},
           {},
           "w153 setskin mutasi field destroy",
           [&](int side) {
               g_pre.mutateMode = 63;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 64 reentransi nested di destroy:
    // bersarang penuh nama nested sebelum
    // GetSkinTexture luar.
    script(c,
           {"mutasi(mode=64)",
            "RwTextureDestroy[sink](player=NESTED,",
            "GetSkinTexture[sink](player=NESTED,",
            "reentransi-selesai",
            "state destroy=2 getSkin=2"},
           {},
           "w153 setskin reentransi nested destroy",
           [&](int side) {
               g_pre.mutateMode = 64;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 65 reentransi player sama di destroy:
    // bersarang menyalin nama nested, menghancur-
    // kan TEX0 lagi, menyimpan TEX2; luar store
    // null lalu GetSkinTexture nama nested.
    script(c,
           {"mutasi(mode=65)", "reentransi-selesai",
            "state destroy=2 getSkin=2 "
            "skin=6e65737465645f736b696e0000000000"
            "00000000000000000000000000000000 "
            "field=TEX2"},
           {},
           "w153 setskin reentransi sama destroy",
           [&](int side) {
               g_pre.mutateMode = 65;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 71 di GetSkinTexture: m_skinName[0]
    // diganti sesudah argumen dibaca perekam.
    script(c,
           {"mutasi(mode=71)",
            "skin=8c6b696e5f6162630000000000000000"
            "00000000000000000000000000000000 "
            "field=TEX2"},
           {},
           "w153 setskin mutasi skin getskin",
           [&](int side) {
               g_pre.mutateMode = 71;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 72 di GetSkinTexture: field ditukar
    // TEX2 lalu ditimpa store hasil preset null.
    script(c,
           {"mutasi(mode=72)", "field=NULL"},
           {"field=TEX2"},
           "w153 setskin mutasi field getskin",
           [&](int side) {
               g_pre.mutateMode = 72;
               g_pre.skinReturnMode = 1;
               call(side, "skin_abc", g_buf[side][0]);
           });
    // Mutasi 73 reentransi nested di
    // GetSkinTexture pertama.
    script(c,
           {"mutasi(mode=73)",
            "GetSkinTexture[sink](player=NESTED,",
            "reentransi-selesai",
            "state destroy=2 getSkin=2"},
           {},
           "w153 setskin reentransi nested getskin",
           [&](int side) {
               g_pre.mutateMode = 73;
               call(side, "skin_abc", g_buf[side][0]);
           });
}

} // namespace wave153

// ------------------------------------------------------------- case
DT_TEST(wave153, w153_kill_player,
        "_ZN11CPlayerInfo10KillPlayerEv") {
    using namespace wave153;
    Sides sides;
    if (!setup(c, sides)) return;
    runKillPlayer(c);
}

DT_TEST(wave153, w153_set_player_skin,
        "_ZN11CPlayerInfo13SetPlayerSkinEPKc") {
    using namespace wave153;
    Sides sides;
    if (!setup(c, sides)) return;
    runSetPlayerSkin(c);
}
