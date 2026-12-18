// Differential A/B wave 152: audit ulang sisa
// sesudah wave151 menilai ulang kantong
// blanket-label (preseden wave140-151) dan
// jujur -- CPlayerInfo::ArrestPlayer (60, TU
// asal Core/player.cpp, rev source/game/Core/
// PlayerInfo.cpp) + CMirrors::ShutDown (72, TU
// asal Renderer/specialfx.cpp, rev
// source/game/Renderer/Mirrors.cpp) +
// CClouds::Shutdown (76, TU asal
// Renderer/clouds.cpp, rev source/game/
// Renderer/Clouds.cpp) = 3 simbol, 208 byte, 3
// badan, 3 case. HEAD ab2f926 (wave151),
// verified 12.636/18.265 (69,18%), cases
// 15.336, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.328 baris / 1.304 nama
// unik / 890.100 byte, semuanya `reversed`;
// sesudah file ini 1.325 / 1.301 / 889.892,
// cases 15.336 -> 15.339. Rekonsiliasi: klaim
// DT_TEST menutup 16.937 baris (12.636 verified
// + 4.301 reversed menunggu lulus perangkat);
// sesudah file ini 16.940 (12.636 + 4.304).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan ketiga simbol
// di bawah tidak ada di case tak-terlihat mana
// pun. Masing-masing tepat 1 baris ledger.
//
// Penilaian ulang (alasan baru terhadap label
// blanket CPlayerInfo, CMirrors, dan clouds di
// daftar hindari wave39-151; ketiga simbol ini
// tidak pernah ditolak per simbol, hanya kena
// label keluarganya -- CPlayerInfo wave150/151
// pun hanya mengecualikan DeletePlayerSkin/
// LoadPlayerSkin, dan ketiganya kandidat
// eksplisit header wave151): badan ArrestPlayer
// bukan orkestrasi CPlayerInfo -- gate byte
// PlayerState +0x118 (bukan nol = ret tanpa
// sink), lalu PlayerState=2, byte +0x190=0, dan
// tepat 3 sink PLT berurutan
// CDarkel::ResetOnPlayerDeath(),
// CStats::IncrementStat(0x85, 1.0f),
// CGangWars::EndGangWar(false) tail. Badan
// ShutDown bukan orkestrasi CMirrors -- dua blok
// if (global) { RwRasterDestroy(global);
// global = nullptr; } untuk pBuffer lalu
// pZBuffer (reflBuffer tidak disentuh, quirk),
// persis pola CPostEffects::Close wave151 pada
// dua global kelas. Badan Shutdown bukan
// orkestrasi CClouds -- tiga
// RwTextureDestroy TANPA cek null (null pun
// diteruskan ke sink, quirk) atas gpCloudTex[0],
// gpCloudTex[1], ms_vc.pTexture[0] dengan store
// null sesudah masing-masing (gpMoonMask tidak
// disentuh, quirk); gpCloudTex[1] dimuat SESUDAH
// destroy pertama dan pTexture[0] dimuat sesudah
// destroy kedua (mutasi 51/52/57 membuktikannya).
// Seluruh ketiga badan teramati persis di sink
// perekam GOT kedua DSO + fabrikasi per sisi +
// global di-seed in-place per sisi; isi seberang
// sink (ResetOnPlayerDeath/IncrementStat/
// EndGangWar/RwRasterDestroy/RwTextureDestroy
// sungguhan, termasuk hasil kembali destroy yang
// diabaikan badan) tidak diklaim. Byte fabrikasi
// di luar field/global tidak disentuh badan
// (sentinel + hash fabrikasi di oracle). Tanpa
// cek null this ArrestPlayer (quirk: crash saat
// byte +0x118 dibaca, tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC ketiga TU rev:
// badan rev 0x40/0x48/0x4C byte, Mirrors/Clouds
// ukuran identik orig, ArrestPlayer 4 byte
// lebih besar karena frame di prolog sebelum
// gate dan urutan store +0x190 sebelum +0x118
// -- keduanya sebelum sink pertama, jadi tidak
// teramati perekam; setara modulo frame/urutan
// store/GOT): orig ArrestPlayer 0x4F07F8: ldrb
// w8,[x0,#0x118], cbz lanjut, ret; orr w8,#2,
// strb [x0,#0x118], strb wzr,[x0,#0x190], bl PLT
// ResetOnPlayerDeath (JUMP_SLOT 0x845FA0,
// _ZN7CDarkel18ResetOnPlayerDeathEv), fmov
// s0,#1.0, mov w0,#0x85, bl PLT IncrementStat
// (JUMP_SLOT 0x843368,
// _ZN6CStats13IncrementStatEtf), mov w0,wzr,
// tail b PLT EndGangWar (JUMP_SLOT 0x845778,
// _ZN9CGangWars10EndGangWarEb). Orig ShutDown
// 0x6E46B0: ldr x19,[GOT 0x84F6B0] (GLOB_DAT ->
// _ZN8CMirrors7pBufferE 0xCFE640), ldr x0,[x19],
// cbz lewati bl PLT RwRasterDestroy (JUMP_SLOT
// 0x83E470, _Z15RwRasterDestroyP8RwRaster) +
// str xzr,[x19]; sama untuk pZBuffer (GOT
// 0x84E9E0 -> _ZN8CMirrors8pZBufferE 0xCFE648).
// Orig Shutdown 0x6C2A10: ldr x19,[GOT 0x84C9B0]
// (GLOB_DAT -> gpCloudTex 0xCC4CD8), ldr x0,
// [x19], bl PLT RwTextureDestroy (JUMP_SLOT
// 0x8456F0, _Z16RwTextureDestroyP9RwTexture),
// ldr x0,[x19,#8], str xzr,[x19], bl destroy,
// ldr x20,[GOT 0x84BBD0] (GLOB_DAT ->
// _ZN7CClouds5ms_vcE 0xCC4D28), str xzr,[x19,#8],
// ldr x0,[x20,#0x1518], bl destroy, str
// xzr,[x20,#0x1518], ret. Tanpa divergensi
// terbukti, tanpa fix source. Sink GOT diganti
// perekam kedua DSO (rev dicoba nama rev_ +
// nama polos, semua slot bernama itu dipatch
// dan dipulihkan sesudah case; kode lain
// pemakai slot tidak jalan selama case kecuali
// kode test sendiri yang berbagi slot rev --
// perekam bukan-klaim mengembalikan argumen apa
// adanya, di luar klaim; setup gagal eksplisit
// bila slot/global rev hilang, slot GOT data
// orig tidak menunjuk storage global ledger,
// atau fn orig bukan base+alamat ledger persis).
// Global orig di-seed in-place base+0xCFE640 /
// base+0xCFE648 / base+0xCC4CD8 (+8) /
// base+0xCC4D28+0x1518 (storage adrp/GOT, bukan
// slotnya yang dipatch); rev via revNamedFn
// rev__ZN8CMirrors7pBufferE /
// rev__ZN8CMirrors8pZBufferE / rev_gpCloudTex /
// rev__ZN7CClouds5ms_vcE; kelima qword disimpan
// dan dipulihkan utuh sesudah case. Asimetri
// dinyatakan: alamat storage global + fabrikasi
// berbeda antar sisi secara inheren, perekam
// hanya mencatat tag fabrikasi + isi/hash persis.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): ArrestPlayer 11 byte
// state ditukar 0 di ResetOnPlayerDeath (sink
// berikutnya tetap jalan, state akhir 0), 12
// byte +0x190 ditukar 0x5A di Reset, 13
// reentransi klaim player yang sama di Reset
// (gate state=2 menahan bersarang, tanpa sink
// tambahan), 14 reentransi klaim player nested
// state=0 di Reset (bersarang penuh 3 sink
// sebelum IncrementStat luar), 21 state ditukar
// 7 di IncrementStat, 22 reentransi nested di
// IncrementStat, 31 state ditukar 9 + byte
// +0x190 ditukar 0xA5 di EndGangWar. ShutDown 41
// pZBuffer ditukar RAST2 di destroy pertama
// (destroy kedua RAST2 -- bukti load pZBuffer
// sesudah sink pertama), 42 pBuffer ditukar
// RAST2 di destroy pertama lalu ditimpa null
// store badan, 43 byte raster[0] diganti, 44
// reentransi klaim di destroy pertama (pBuffer
// di-preset RAST2 di dalam sink, bersarang
// menghancurkan RAST2 + pZBuffer + null sebelum
// store luar), 45 pBuffer ditukar RAST2 di
// destroy kedua (tidak ditimpa lagi, state
// akhir RAST2). Shutdown 51 gpCloudTex[1]
// ditukar TEX2 di destroy pertama (destroy
// kedua TEX2), 52 ms_vc.pTexture[0] ditukar TEX2
// di destroy pertama (destroy ketiga TEX2), 53
// gpCloudTex[0] ditukar TEX2 di destroy pertama
// lalu ditimpa null store badan, 54 byte
// texture[0] diganti, 55 reentransi klaim di
// destroy pertama (bersarang penuh menghancur-
// kan ketiga global + null sebelum load luar
// berikutnya, destroy null dua kali sesudahnya),
// 57 pTexture[0] ditukar TEX2 di destroy kedua,
// 56 gpCloudTex[0] ditukar TEX2 di destroy
// ketiga (tidak ditimpa lagi, state akhir TEX2).
// Hasil kembali perekam destroy di-preset dan
// diabaikan badan. Jadwal/reload lain tidak
// diskrip.
//
// Yang ditolak gelombang ini:
// CPlayerInfo::SetPlayerSkin 72 (kandidat
// berikutnya, bukan ditolak: strncpy PLT orig
// vs loop spelled-out rev -- asimetri sink
// libc perlu oracle state m_skinName tersendiri,
// lebih mahal dari Shutdown), KillPlayer 88
// (kandidat berikutnya, bukan ditolak: global
// TheText + Get + CMessages::AddBigMessage di
// atas pola ArrestPlayer), CSkidmarks::Shutdown
// 40 (daftar hindari wave151), CGlass::Update 64
// (CGlass), CWaterLevel::HandleBeachToysStuff
// 72 (WaterLevel), emu_DropAltRenderTarget 76
// (EmuRenderTarget), RQ_Command_rqCleanup 108
// (RQ), OALSource::Pause 36 (gate
// ObtainSource direct-bl se-TU + alSourcePause,
// OpenAL), RasterCreatePostEffects 40 (gate
// return ext_RwRasterCreate + load depth
// camRaster, PostEffects), RQ_Command_
// rqSwapBuffers 4 / rqDebugMarker 12 (gate
// tail/glHint, RQ), CCollision::
// SortOutCollisionAfterLoad 48 (orkestrasi sink
// murni: load CVector TheCamera+0x9A0 lalu
// LoadCollision + LoadAllRequestedModels,
// CCollision sisa), CPlantMgr::
// _ColEntityCache_Remove 48 (gate direct-bl
// FindInCache/ReleaseEntry se-TU, PlantMgr),
// CShopping::FindSectionInSection 68 (gate &&
// dua direct-bl FindSection se-TU, Shopping),
// CStreaming::LoadZoneVehicle 60 /
// LoadSceneCollision 64 (orkestrasi sink +
// direct-bl RequestModel/LoadAllRequestedModels
// se-TU, CStreaming sebagai klaim),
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
// tion 32 (gate + direct-bl WaterLevelInitialise,
// WaterLevel), Java_..._NativeNotifyNetwork
// Change 56 (gate OS_ApplicationEvent, ditolak
// wave32), CEntity::UpdateRpHAnim 80 /
// PreRenderForGlassWindow 84 (metode state
// Entity, ditolak wave145), CWaterLevel::
// Shutdown 96 (state tekstur global, ditolak
// wave145), SetIfInteriorIplIsRequired 108
// (IplStore), CProjectileInfo::RemoveNotAdd 112
// (dispatch Projectile), JPegCompressScreenTo
// File 120 / ToBuffer 128 (direct-bl
// JPegCompressScreen se-TU), JPegDecompressTo
// VramFromBuffer 164 (direct-bl JPegDecompress
// ToRaster + memcpy 0x32000 + global
// FrontEndMenuManager), JPegCompressScreen 292
// (orkestrasi kompresi), PluginAttach 184
// (rantai orkestrasi 16 PluginAttach),
// DoGameRestart 240 / DoGameState 800 (orkestrasi
// GameState), load_file 320 (nv libs + alokasi +
// AAsset/ftell), CEntity::Add 76 (gate direct-bl
// GetBoundRect/Add(rect) se-TU), C3dMarkers::
// PlaceMarkerSet 72 (gate direct-bl PlaceMarker
// se-TU), Interior_c::Furnish 64 (dispatch
// direct-bl) / Exit 84 (direct-bl Unfurnish),
// TheGame 48 / Render2dStuffAfterFade 52 /
// RenderMenus 68 / InitialiseGame 68 /
// DoRWStuffEndOfFrame 72 (orkestrasi Main),
// CWeapon::InitialiseWeapons 60 /
// ShutdownWeapons 44 / UpdateWeapons 28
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
// wave39-151 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper selain badan daun
// callback wave146-149, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers selain badan daun rqShutdown
// wave151, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff selain badan daun Shutdown ini,
// Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors selain badan daun ShutDown ini,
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
// ArrestPlayer ini, Fire/Projectile/
// Coronas/InteriorOffice, Main/Entity/Renderer/
// World selain utilitas bebas, Roadsign/
// MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/
// CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update,
// TexelToColor8888, SecuromStateDisplay,
// DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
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
// kantong wave92-151 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.325
// ala wave92/111/114/117-152; CPlayerInfo::
// SetPlayerSkin 72 (strncpy PLT + delete
// ter-inline + GetSkinTexture, oracle state
// nama) / KillPlayer 88 (gate state + TheText
// Get + AddBigMessage + 3 sink ArrestPlayer)
// saudara TU yang sama belum ditolak per
// simbol, HDSkipInputData 16 tetap gate
// forwarding walau saudara callback tuntas,
// SetRenderModeForShadowType 148 /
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
// Unchecked: this null ArrestPlayer (crash saat
// byte +0x118 dibaca -- tidak diskrip), urutan
// store +0x118/+0x190 rev terbalik dari orig
// (keduanya sebelum sink pertama, tidak
// teramati perekam), isi seberang sink tidak
// diklaim (perekam menggantikannya; destroy/
// Reset/Increment/EndGangWar sungguhan dan hasil
// kembali destroy preset diabaikan badan), slot
// GOT/global rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 3 simbol, 3 case, `reversed`,
// dipanggil literal di body case-nya:
//   w152_arrest_player
//     _ZN11CPlayerInfo12ArrestPlayerEv
//     0x4F07F8
//   w152_mirrors_shutdown
//     _ZN8CMirrors8ShutDownEv
//     0x6E46B0
//   w152_clouds_shutdown
//     _ZN7CClouds8ShutdownEv
//     0x6C2A10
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

namespace wave152 {

constexpr size_t kBufSize = 0x40;
constexpr size_t kPlayerSize = 0x200;
constexpr size_t kStateOff = 0x118;  // PlayerState
constexpr size_t kBustedOff = 0x190; // m_nBustedAudioStatus
constexpr size_t kPTexOff = 0x1518; // ms_vc.pTexture[0]
enum Claim { kArrest = 0, kMirrors = 1, kClouds = 2 };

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

alignas(8) static unsigned char g_player[2][kPlayerSize];
alignas(8) static unsigned char g_playerNested[kPlayerSize];
// Fabrikasi pointer: 0 RAST, 1 ZBUF, 2 RAST2,
// 3 TEX0, 4 TEX1, 5 PTEX, 6 TEX2.
alignas(8) static unsigned char g_buf[2][7][kBufSize];
void** g_pBuffer[2] = {nullptr, nullptr};
void** g_pZBuffer[2] = {nullptr, nullptr};
void** g_cloudTex[2] = {nullptr, nullptr}; // [0],[1]
void** g_pTex[2] = {nullptr, nullptr};     // ms_vc+0x1518
int g_side = 0;
void* g_claimFn[3][2] = {};
unsigned char* g_curPlayer = nullptr;
bool g_inClaim = false;
bool g_inRecorder = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int destroyReturnMode = 0; // 0 arg, 1 null, 2 sentinel
};
Preset g_pre;
int g_resetCount = 0;
int g_statCount = 0;
int g_gangCount = 0;
int g_rasterDestroyCount = 0;
int g_texDestroyCount = 0;

void seedBuf(unsigned char* p, unsigned char base) {
    for (size_t i = 0; i < kBufSize; ++i)
        p[i] = (unsigned char)((i * 23 + base) & 0xFF);
}
void seedPlayer(unsigned char* player, unsigned char state,
                unsigned char busted) {
    for (size_t i = 0; i < kPlayerSize; ++i)
        player[i] = (unsigned char)((i * 19 + 3) & 0xFF);
    player[kStateOff] = state;
    player[kBustedOff] = busted;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    static const char* names[7] = {"RAST", "ZBUF", "RAST2",
                                   "TEX0", "TEX1", "PTEX",
                                   "TEX2"};
    for (int i = 0; i < 7; ++i)
        if (p == g_buf[g_side][i]) return names[i];
    if (p == reinterpret_cast<const void*>(
                 static_cast<uintptr_t>(0xDEAD0000u)))
        return "SENTINEL";
    return "asing";
}
std::string playerTag() {
    return g_curPlayer == g_playerNested ? "NESTED"
                                         : "OUTER";
}
std::string playerState(const unsigned char* player) {
    return "state=" + num(player[kStateOff]) +
           ",busted=" + num(player[kBustedOff]);
}
std::string playerHash(const unsigned char* player) {
    // Hash di luar dua byte field yang diklaim.
    return hashBytes(player, kStateOff) + "/" +
           hashBytes(player + kStateOff + 1,
                     kBustedOff - kStateOff - 1) +
           "/" +
           hashBytes(player + kBustedOff + 1,
                     kPlayerSize - kBustedOff - 1);
}
void dumpArrestState() {
    out("state reset=" + num(g_resetCount) +
        " stat=" + num(g_statCount) +
        " gang=" + num(g_gangCount) + " outer{" +
        playerState(g_player[g_side]) + "} nested{" +
        playerState(g_playerNested) +
        "} outerHash=" + playerHash(g_player[g_side]) +
        " nestedHash=" + playerHash(g_playerNested));
}
void dumpMirrorsState() {
    out("state destroy=" + num(g_rasterDestroyCount) +
        " pBuffer=" + ptrTag(*g_pBuffer[g_side]) +
        " pZBuffer=" + ptrTag(*g_pZBuffer[g_side]) +
        " rastHash=" + hashBytes(g_buf[g_side][0], kBufSize) +
        " zbufHash=" + hashBytes(g_buf[g_side][1], kBufSize) +
        " rast2Hash=" +
        hashBytes(g_buf[g_side][2], kBufSize));
}
void dumpCloudsState() {
    out("state destroy=" + num(g_texDestroyCount) +
        " tex0=" + ptrTag(g_cloudTex[g_side][0]) +
        " tex1=" + ptrTag(g_cloudTex[g_side][1]) +
        " pTex=" + ptrTag(*g_pTex[g_side]) +
        " tex0Hash=" + hashBytes(g_buf[g_side][3], kBufSize) +
        " tex1Hash=" + hashBytes(g_buf[g_side][4], kBufSize) +
        " pTexHash=" + hashBytes(g_buf[g_side][5], kBufSize) +
        " tex2Hash=" +
        hashBytes(g_buf[g_side][6], kBufSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-14/21-22/31, 41-45, 51-57. Mode hanya
// dikonsumsi sink pemiliknya pada hitungan yang
// dinyatakan.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: // state ditukar 0 di Reset
        g_curPlayer[kStateOff] = 0;
        break;
    case 12: // byte +0x190 ditukar di Reset
        g_curPlayer[kBustedOff] = 0x5A;
        break;
    case 13: { // reentransi Arrest player sama
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kArrest][g_side])(
            g_curPlayer);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 14:   // reentransi Arrest nested di Reset
    case 22: { // reentransi Arrest nested di stat
        unsigned char* saved = g_curPlayer;
        g_curPlayer = g_playerNested;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kArrest][g_side])(
            g_playerNested);
        g_curPlayer = saved;
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 21: // state ditukar 7 di IncrementStat
        g_curPlayer[kStateOff] = 7;
        break;
    case 31: // state+busted ditukar di EndGangWar
        g_curPlayer[kStateOff] = 9;
        g_curPlayer[kBustedOff] = 0xA5;
        break;
    case 41: // pZBuffer ditukar di destroy pertama
        *g_pZBuffer[g_side] = g_buf[g_side][2];
        break;
    case 42: // pBuffer ditukar di destroy pertama
    case 45: // pBuffer ditukar di destroy kedua
        *g_pBuffer[g_side] = g_buf[g_side][2];
        break;
    case 43: // byte raster[0] diganti
        g_buf[g_side][0][0] ^= 0xFF;
        break;
    case 44: { // reentransi ShutDown, pBuffer RAST2
        *g_pBuffer[g_side] = g_buf[g_side][2];
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kMirrors][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 51: // gpCloudTex[1] ditukar destroy pertama
        g_cloudTex[g_side][1] = g_buf[g_side][6];
        break;
    case 52: // pTexture[0] ditukar destroy pertama
    case 57: // pTexture[0] ditukar destroy kedua
        *g_pTex[g_side] = g_buf[g_side][6];
        break;
    case 53: // gpCloudTex[0] ditukar destroy pertama
    case 56: // gpCloudTex[0] ditukar destroy ketiga
        g_cloudTex[g_side][0] = g_buf[g_side][6];
        break;
    case 54: // byte texture[0] diganti
        g_buf[g_side][3][0] ^= 0xFF;
        break;
    case 55: { // reentransi Shutdown destroy pertama
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kClouds][g_side])();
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
void* destroyReturn(void* arg) {
    if (g_pre.destroyReturnMode == 1) return nullptr;
    if (g_pre.destroyReturnMode == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return arg;
}
void rec_ResetOnPlayerDeath() {
    if (!g_inClaim || g_inRecorder) return;
    ++g_resetCount;
    g_inRecorder = true;
    out("ResetOnPlayerDeath[sink](player=" + playerTag() +
        "," + playerState(g_curPlayer) + ")");
    g_inRecorder = false;
    tryMutate(11, 14);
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
        ",stat=" + num(stat) + ",nilaiBits=" + buf + "," +
        playerState(g_curPlayer) + ")");
    g_inRecorder = false;
    tryMutate(21, 22);
}
void rec_EndGangWar(uint32_t arg) {
    if (!g_inClaim || g_inRecorder) return;
    ++g_gangCount;
    g_inRecorder = true;
    out("EndGangWar[sink](player=" + playerTag() +
        ",arg=" + num(arg) + "," +
        playerState(g_curPlayer) + ")");
    g_inRecorder = false;
    tryMutate(31, 31);
}
void* rec_RwRasterDestroy(void* raster) {
    if (!g_inClaim || g_inRecorder) return raster;
    ++g_rasterDestroyCount;
    g_inRecorder = true;
    out("RwRasterDestroy[sink](raster=" + ptrTag(raster) +
        ",pBuffer=" + ptrTag(*g_pBuffer[g_side]) +
        ",pZBuffer=" + ptrTag(*g_pZBuffer[g_side]) + ")");
    g_inRecorder = false;
    if (g_rasterDestroyCount == 1)
        tryMutate(41, 44);
    else if (g_rasterDestroyCount == 2)
        tryMutate(45, 45);
    return destroyReturn(raster);
}
void* rec_RwTextureDestroy(void* tex) {
    if (!g_inClaim || g_inRecorder) return tex;
    ++g_texDestroyCount;
    g_inRecorder = true;
    out("RwTextureDestroy[sink](tex=" + ptrTag(tex) +
        ",tex0=" + ptrTag(g_cloudTex[g_side][0]) +
        ",tex1=" + ptrTag(g_cloudTex[g_side][1]) +
        ",pTex=" + ptrTag(*g_pTex[g_side]) + ")");
    g_inRecorder = false;
    if (g_texDestroyCount == 1)
        tryMutate(51, 55);
    else if (g_texDestroyCount == 2)
        tryMutate(57, 57);
    else if (g_texDestroyCount == 3)
        tryMutate(56, 56);
    return destroyReturn(tex);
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
    void* savedPBuffer[2] = {nullptr, nullptr};
    void* savedPZBuffer[2] = {nullptr, nullptr};
    void* savedCloudTex[2][2] = {};
    void* savedPTex[2] = {nullptr, nullptr};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                *g_pBuffer[i] = savedPBuffer[i];
                *g_pZBuffer[i] = savedPZBuffer[i];
                g_cloudTex[i][0] = savedCloudTex[i][0];
                g_cloudTex[i][1] = savedCloudTex[i][1];
                *g_pTex[i] = savedPTex[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[3] = {
        "_ZN11CPlayerInfo12ArrestPlayerEv",
        "_ZN8CMirrors8ShutDownEv",
        "_ZN7CClouds8ShutdownEv"};
    const uintptr_t addr[3] = {0x4F07F8u, 0x6E46B0u,
                               0x6C2A10u};
    for (int i = 0; i < 3; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w152 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 3; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w152 orig alamat ledger");
    if (!ok) return false;
    g_pBuffer[0] =
        reinterpret_cast<void**>(base + 0xCFE640);
    g_pZBuffer[0] =
        reinterpret_cast<void**>(base + 0xCFE648);
    g_cloudTex[0] =
        reinterpret_cast<void**>(base + 0xCC4CD8);
    g_pTex[0] = reinterpret_cast<void**>(
        base + 0xCC4D28 + kPTexOff);
    // Slot GOT data orig harus menunjuk storage itu.
    ok = *reinterpret_cast<void**>(base + 0x84F6B0) ==
             static_cast<void*>(g_pBuffer[0]) &&
         *reinterpret_cast<void**>(base + 0x84E9E0) ==
             static_cast<void*>(g_pZBuffer[0]) &&
         *reinterpret_cast<void**>(base + 0x84C9B0) ==
             static_cast<void*>(g_cloudTex[0]) &&
         *reinterpret_cast<void**>(base + 0x84BBD0) ==
             reinterpret_cast<void*>(base + 0xCC4D28);
    c.check(ok, "w152 slot GOT data orig pBuffer/"
                "pZBuffer/gpCloudTex/ms_vc");
    if (!ok) return false;
    g_pBuffer[1] = static_cast<void**>(
        c.revNamedFn("rev__ZN8CMirrors7pBufferE"));
    g_pZBuffer[1] = static_cast<void**>(
        c.revNamedFn("rev__ZN8CMirrors8pZBufferE"));
    g_cloudTex[1] =
        static_cast<void**>(c.revNamedFn("rev_gpCloudTex"));
    void* msVc = c.revNamedFn("rev__ZN7CClouds5ms_vcE");
    g_pTex[1] = msVc ? reinterpret_cast<void**>(
                           static_cast<char*>(msVc) + kPTexOff)
                     : nullptr;
    ok = g_pBuffer[1] && g_pZBuffer[1] && g_cloudTex[1] &&
         g_pTex[1];
    c.check(ok, "w152 global rev pBuffer/pZBuffer/"
                "gpCloudTex/ms_vc");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        s.savedPBuffer[i] = *g_pBuffer[i];
        s.savedPZBuffer[i] = *g_pZBuffer[i];
        s.savedCloudTex[i][0] = g_cloudTex[i][0];
        s.savedCloudTex[i][1] = g_cloudTex[i][1];
        s.savedPTex[i] = *g_pTex[i];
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
    patchSink("_ZN7CDarkel18ResetOnPlayerDeathEv",
              reinterpret_cast<void*>(
                  &rec_ResetOnPlayerDeath),
              "w152 slot GOT ResetOnPlayerDeath");
    patchSink("_ZN6CStats13IncrementStatEtf",
              reinterpret_cast<void*>(&rec_IncrementStat),
              "w152 slot GOT IncrementStat");
    patchSink("_ZN9CGangWars10EndGangWarEb",
              reinterpret_cast<void*>(&rec_EndGangWar),
              "w152 slot GOT EndGangWar");
    patchSink("_Z15RwRasterDestroyP8RwRaster",
              reinterpret_cast<void*>(&rec_RwRasterDestroy),
              "w152 slot GOT RwRasterDestroy");
    patchSink("_Z16RwTextureDestroyP9RwTexture",
              reinterpret_cast<void*>(&rec_RwTextureDestroy),
              "w152 slot GOT RwTextureDestroy");
    c.check(ok, "w152 GOT patch wave152");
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
        g_statCount = 0;
        g_gangCount = 0;
        g_rasterDestroyCount = 0;
        g_texDestroyCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        for (int i = 0; i < 7; ++i)
            seedBuf(g_buf[side][i],
                    (unsigned char)(7 + i * 34));
        seedPlayer(g_player[side], 0, 0x77);
        seedPlayer(g_playerNested, 0, 0x77);
        *g_pBuffer[side] = g_buf[side][0];
        *g_pZBuffer[side] = g_buf[side][1];
        g_cloudTex[side][0] = g_buf[side][3];
        g_cloudTex[side][1] = g_buf[side][4];
        *g_pTex[side] = g_buf[side][5];
        g_curPlayer = g_player[side];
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

void runArrestPlayer(dt::Ctx& c) {
    auto invoke = [&](int side) {
        g_curPlayer = g_player[side];
        using Fn = void (*)(void*);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kArrest][side])(
            g_player[side]);
        g_inClaim = false;
        dumpArrestState();
    };
    auto call = [&](int side, unsigned char state,
                    unsigned char busted) {
        seedPlayer(g_player[side], state, busted);
        seedPlayer(g_playerNested, 0, 0x77);
        invoke(side);
    };
    // Dasar: state=0 -> state=2, busted=0 sebelum
    // sink pertama, 3 sink berurutan argumen
    // persis; panggilan kedua tanpa seed ulang
    // kena gate state=2, tanpa sink tambahan.
    script(c,
           {"ResetOnPlayerDeath[sink](player=OUTER,"
            "state=2,busted=0)",
            "IncrementStat[sink](player=OUTER,stat=133,"
            "nilaiBits=3f800000,state=2,busted=0)",
            "EndGangWar[sink](player=OUTER,arg=0,"
            "state=2,busted=0)",
            "state reset=1 stat=1 gang=1 outer{state=2,"
            "busted=0}"},
           {"reset=2"},
           "w152 arrest dasar", [&](int side) {
               call(side, 0, 0x77);
               invoke(side);
           });
    // Gate: state bukan nol (1/2/255) ret tanpa
    // sink, kedua byte tidak disentuh.
    script(c,
           {"state reset=0 stat=0 gang=0 outer{state=255,"
            "busted=119}"},
           {"[sink]"},
           "w152 arrest gate", [&](int side) {
               call(side, 1, 0x77);
               call(side, 2, 0x77);
               call(side, 255, 0x77);
           });
    // Mutasi 11 di Reset: state ditukar 0, sink
    // berikutnya tetap jalan, state akhir 0.
    script(c,
           {"mutasi(mode=11)",
            "IncrementStat[sink](player=OUTER,stat=133,"
            "nilaiBits=3f800000,state=0,busted=0)",
            "state reset=1 stat=1 gang=1 outer{state=0,"
            "busted=0}"},
           {},
           "w152 arrest mutasi state reset",
           [&](int side) {
               g_pre.mutateMode = 11;
               call(side, 0, 0x77);
           });
    // Mutasi 12 di Reset: byte busted ditukar
    // sesudah store badan, state akhir tetap 2.
    script(c,
           {"mutasi(mode=12)",
            "state reset=1 stat=1 gang=1 outer{state=2,"
            "busted=90}"},
           {},
           "w152 arrest mutasi busted reset",
           [&](int side) {
               g_pre.mutateMode = 12;
               call(side, 0, 0x77);
           });
    // Mutasi 13 reentransi player sama di Reset:
    // gate state=2 menahan bersarang.
    script(c,
           {"mutasi(mode=13)", "reentransi-selesai",
            "state reset=1 stat=1 gang=1 outer{state=2,"
            "busted=0}"},
           {"player=NESTED"},
           "w152 arrest reentransi sama",
           [&](int side) {
               g_pre.mutateMode = 13;
               call(side, 0, 0x77);
           });
    // Mutasi 14 reentransi nested di Reset:
    // bersarang penuh 3 sink sebelum stat luar.
    script(c,
           {"mutasi(mode=14)",
            "ResetOnPlayerDeath[sink](player=NESTED,"
            "state=2,busted=0)",
            "EndGangWar[sink](player=NESTED,arg=0,",
            "reentransi-selesai",
            "state reset=2 stat=2 gang=2 outer{state=2,"
            "busted=0} nested{state=2,busted=0}"},
           {},
           "w152 arrest reentransi nested reset",
           [&](int side) {
               g_pre.mutateMode = 14;
               call(side, 0, 0x77);
           });
    // Mutasi 21 di IncrementStat: state ditukar 7,
    // EndGangWar melihatnya, state akhir 7.
    script(c,
           {"mutasi(mode=21)",
            "EndGangWar[sink](player=OUTER,arg=0,"
            "state=7,busted=0)",
            "state reset=1 stat=1 gang=1 outer{state=7,"
            "busted=0}"},
           {},
           "w152 arrest mutasi state stat",
           [&](int side) {
               g_pre.mutateMode = 21;
               call(side, 0, 0x77);
           });
    // Mutasi 22 reentransi nested di IncrementStat.
    script(c,
           {"mutasi(mode=22)",
            "ResetOnPlayerDeath[sink](player=NESTED,",
            "reentransi-selesai",
            "state reset=2 stat=2 gang=2"},
           {},
           "w152 arrest reentransi nested stat",
           [&](int side) {
               g_pre.mutateMode = 22;
               call(side, 0, 0x77);
           });
    // Mutasi 31 di EndGangWar (tail): kedua byte
    // ditukar di sink terakhir, tidak ditimpa lagi.
    script(c,
           {"mutasi(mode=31)",
            "state reset=1 stat=1 gang=1 outer{state=9,"
            "busted=165}"},
           {},
           "w152 arrest mutasi gang", [&](int side) {
               g_pre.mutateMode = 31;
               call(side, 0, 0x77);
           });
}

void runMirrorsShutDown(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)();
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kMirrors][side])();
        g_inClaim = false;
        dumpMirrorsState();
    };
    auto call = [&](int side, void* buffer, void* zbuffer) {
        for (int i = 0; i < 3; ++i)
            seedBuf(g_buf[side][i],
                    (unsigned char)(7 + i * 34));
        *g_pBuffer[side] = buffer;
        *g_pZBuffer[side] = zbuffer;
        invoke(side);
    };
    // Kedua global null: sink tidak jalan;
    // panggilan kedua juga tanpa sink.
    script(c,
           {"state destroy=0 pBuffer=NULL pZBuffer=NULL"},
           {"RwRasterDestroy[sink]"},
           "w152 mirrors null", [&](int side) {
               call(side, nullptr, nullptr);
               invoke(side);
           });
    // Dasar: destroy RAST lalu ZBUF (global saat
    // masuk masih terisi, store null sesudah sink),
    // kedua global akhir null; panggilan kedua
    // tanpa seed ulang tidak menyink lagi. Hasil
    // kembali perekam preset sentinel diabaikan.
    script(c,
           {"RwRasterDestroy[sink](raster=RAST,"
            "pBuffer=RAST,pZBuffer=ZBUF)",
            "RwRasterDestroy[sink](raster=ZBUF,"
            "pBuffer=NULL,pZBuffer=ZBUF)",
            "state destroy=2 pBuffer=NULL pZBuffer=NULL"},
           {"destroy=3"},
           "w152 mirrors dasar", [&](int side) {
               g_pre.destroyReturnMode = 2;
               call(side, g_buf[side][0], g_buf[side][1]);
               invoke(side);
           });
    // Satu global saja terisi, dua arah.
    script(c,
           {"state destroy=2 pBuffer=NULL pZBuffer=NULL"},
           {"raster=RAST2"},
           "w152 mirrors satu sisi", [&](int side) {
               call(side, g_buf[side][0], nullptr);
               call(side, nullptr, g_buf[side][1]);
           });
    // Pointer yang sama di kedua global
    // dihancurkan dua kali, apa adanya.
    script(c,
           {"state destroy=2 pBuffer=NULL pZBuffer=NULL"},
           {"raster=ZBUF"},
           "w152 mirrors pointer sama", [&](int side) {
               call(side, g_buf[side][0], g_buf[side][0]);
           });
    // Mutasi 41 di destroy pertama: pZBuffer
    // ditukar RAST2, destroy kedua RAST2.
    script(c,
           {"mutasi(mode=41)",
            "RwRasterDestroy[sink](raster=RAST2,"
            "pBuffer=NULL,pZBuffer=RAST2)",
            "state destroy=2 pBuffer=NULL pZBuffer=NULL"},
           {"raster=ZBUF"},
           "w152 mirrors mutasi zbuffer",
           [&](int side) {
               g_pre.mutateMode = 41;
               call(side, g_buf[side][0], g_buf[side][1]);
           });
    // Mutasi 42 di destroy pertama: pBuffer
    // ditukar RAST2 lalu ditimpa null store badan.
    script(c,
           {"mutasi(mode=42)",
            "state destroy=2 pBuffer=NULL pZBuffer=NULL"},
           {"pBuffer=RAST2"},
           "w152 mirrors mutasi buffer",
           [&](int side) {
               g_pre.mutateMode = 42;
               call(side, g_buf[side][0], g_buf[side][1]);
           });
    // Mutasi 43 di destroy pertama: byte raster
    // diganti (hash berubah), alur tetap.
    script(c,
           {"mutasi(mode=43)",
            "state destroy=2 pBuffer=NULL pZBuffer=NULL"},
           {},
           "w152 mirrors mutasi raster", [&](int side) {
               g_pre.mutateMode = 43;
               call(side, g_buf[side][0], g_buf[side][1]);
           });
    // Mutasi 44 reentransi di destroy pertama:
    // pBuffer di-preset RAST2, bersarang
    // menghancurkan RAST2 + ZBUF + null sebelum
    // store luar; destroy RAST, RAST2, ZBUF.
    script(c,
           {"mutasi(mode=44)",
            "RwRasterDestroy[sink](raster=RAST2,"
            "pBuffer=RAST2,pZBuffer=ZBUF)",
            "reentransi-selesai",
            "state destroy=3 pBuffer=NULL pZBuffer=NULL"},
           {},
           "w152 mirrors reentransi", [&](int side) {
               g_pre.mutateMode = 44;
               call(side, g_buf[side][0], g_buf[side][1]);
           });
    // Mutasi 45 di destroy kedua: pBuffer ditukar
    // RAST2 sesudah store null-nya, tidak ditimpa.
    script(c,
           {"mutasi(mode=45)",
            "state destroy=2 pBuffer=RAST2 pZBuffer=NULL"},
           {},
           "w152 mirrors mutasi buffer kedua",
           [&](int side) {
               g_pre.mutateMode = 45;
               call(side, g_buf[side][0], g_buf[side][1]);
           });
}

void runCloudsShutdown(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)();
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kClouds][side])();
        g_inClaim = false;
        dumpCloudsState();
    };
    auto call = [&](int side, void* tex0, void* tex1,
                    void* pTex) {
        for (int i = 3; i < 7; ++i)
            seedBuf(g_buf[side][i],
                    (unsigned char)(7 + i * 34));
        g_cloudTex[side][0] = tex0;
        g_cloudTex[side][1] = tex1;
        *g_pTex[side] = pTex;
        invoke(side);
    };
    // Dasar: destroy TEX0, TEX1, PTEX tanpa cek
    // null, global saat masuk menunjukkan jadwal
    // load/store; ketiga global akhir null;
    // panggilan kedua tanpa seed ulang menghancur-
    // kan null tiga kali lagi (quirk tanpa cek).
    // Hasil kembali perekam preset sentinel
    // diabaikan.
    script(c,
           {"RwTextureDestroy[sink](tex=TEX0,tex0=TEX0,"
            "tex1=TEX1,pTex=PTEX)",
            "RwTextureDestroy[sink](tex=TEX1,tex0=NULL,"
            "tex1=TEX1,pTex=PTEX)",
            "RwTextureDestroy[sink](tex=PTEX,tex0=NULL,"
            "tex1=NULL,pTex=PTEX)",
            "RwTextureDestroy[sink](tex=NULL,tex0=NULL,"
            "tex1=NULL,pTex=NULL)",
            "state destroy=6 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {},
           "w152 clouds dasar", [&](int side) {
               g_pre.destroyReturnMode = 2;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
               invoke(side);
           });
    // Ketiga global null sejak awal: destroy null
    // tiga kali tetap jalan.
    script(c,
           {"state destroy=3 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {"tex=TEX"},
           "w152 clouds null", [&](int side) {
               call(side, nullptr, nullptr, nullptr);
           });
    // Pointer yang sama di ketiga global
    // dihancurkan tiga kali, apa adanya.
    script(c,
           {"state destroy=3 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {"tex=TEX1", "tex=PTEX"},
           "w152 clouds pointer sama", [&](int side) {
               call(side, g_buf[side][3], g_buf[side][3],
                    g_buf[side][3]);
           });
    // Mutasi 51 di destroy pertama: gpCloudTex[1]
    // ditukar TEX2, destroy kedua TEX2.
    script(c,
           {"mutasi(mode=51)",
            "RwTextureDestroy[sink](tex=TEX2,tex0=NULL,"
            "tex1=TEX2,pTex=PTEX)",
            "state destroy=3 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {"tex=TEX1"},
           "w152 clouds mutasi tex1", [&](int side) {
               g_pre.mutateMode = 51;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
           });
    // Mutasi 52 di destroy pertama: pTexture[0]
    // ditukar TEX2, destroy ketiga TEX2.
    script(c,
           {"mutasi(mode=52)",
            "RwTextureDestroy[sink](tex=TEX2,tex0=NULL,"
            "tex1=NULL,pTex=TEX2)",
            "state destroy=3 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {"tex=PTEX"},
           "w152 clouds mutasi ptex pertama",
           [&](int side) {
               g_pre.mutateMode = 52;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
           });
    // Mutasi 53 di destroy pertama: gpCloudTex[0]
    // ditukar TEX2 lalu ditimpa null store badan.
    script(c,
           {"mutasi(mode=53)",
            "state destroy=3 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {"tex0=TEX2"},
           "w152 clouds mutasi tex0", [&](int side) {
               g_pre.mutateMode = 53;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
           });
    // Mutasi 54 di destroy pertama: byte texture
    // diganti (hash berubah), alur tetap.
    script(c,
           {"mutasi(mode=54)",
            "state destroy=3 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {},
           "w152 clouds mutasi texture", [&](int side) {
               g_pre.mutateMode = 54;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
           });
    // Mutasi 55 reentransi di destroy pertama:
    // bersarang penuh menghancurkan TEX0/TEX1/PTEX
    // + null, lalu luar memuat null dan menghancur-
    // kan null dua kali; total 6 destroy.
    script(c,
           {"mutasi(mode=55)", "reentransi-selesai",
            "state destroy=6 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {},
           "w152 clouds reentransi", [&](int side) {
               g_pre.mutateMode = 55;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
           });
    // Mutasi 57 di destroy kedua: pTexture[0]
    // ditukar TEX2, destroy ketiga TEX2.
    script(c,
           {"mutasi(mode=57)",
            "RwTextureDestroy[sink](tex=TEX2,tex0=NULL,"
            "tex1=NULL,pTex=TEX2)",
            "state destroy=3 tex0=NULL tex1=NULL "
            "pTex=NULL"},
           {"tex=PTEX"},
           "w152 clouds mutasi ptex kedua",
           [&](int side) {
               g_pre.mutateMode = 57;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
           });
    // Mutasi 56 di destroy ketiga: gpCloudTex[0]
    // ditukar TEX2 sesudah store null-nya, tidak
    // ditimpa lagi.
    script(c,
           {"mutasi(mode=56)",
            "state destroy=3 tex0=TEX2 tex1=NULL "
            "pTex=NULL"},
           {},
           "w152 clouds mutasi tex0 ketiga",
           [&](int side) {
               g_pre.mutateMode = 56;
               call(side, g_buf[side][3], g_buf[side][4],
                    g_buf[side][5]);
           });
}

} // namespace wave152

// ------------------------------------------------------------- case
DT_TEST(wave152, w152_arrest_player,
        "_ZN11CPlayerInfo12ArrestPlayerEv") {
    using namespace wave152;
    Sides sides;
    if (!setup(c, sides)) return;
    runArrestPlayer(c);
}

DT_TEST(wave152, w152_mirrors_shutdown,
        "_ZN8CMirrors8ShutDownEv") {
    using namespace wave152;
    Sides sides;
    if (!setup(c, sides)) return;
    runMirrorsShutDown(c);
}

DT_TEST(wave152, w152_clouds_shutdown,
        "_ZN7CClouds8ShutdownEv") {
    using namespace wave152;
    Sides sides;
    if (!setup(c, sides)) return;
    runCloudsShutdown(c);
}
