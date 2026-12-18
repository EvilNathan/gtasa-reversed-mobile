// Differential A/B wave 151: audit ulang sisa
// sesudah wave150 menilai ulang kantong
// blanket-label (preseden wave140-150) dan
// jujur -- RQ_Command_rqShutdown (44, callback
// tabel perintah RQ, TU asal
// RWMBR/SDK/rq/es2/RQES2Misc.cpp, rev
// source/game/Renderer/RQES2MiscFree.cpp) +
// CPostEffects::Close (48, TU asal
// Renderer/PostEffects.cpp, rev
// source/game/Renderer/PostEffects.cpp) +
// CPlayerInfo::LoadPlayerSkin (56, TU asal
// Core/player.cpp, rev source/game/Core/
// PlayerInfo.cpp) = 3 simbol, 148 byte, 3
// badan, 3 case. HEAD 0dc9055 (wave150),
// verified 12.636/18.265 (69,18%), cases
// 15.333.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.331 baris / 1.307 nama
// unik / 890.248 byte, semuanya `reversed`;
// sesudah file ini 1.328 / 1.304 / 890.100,
// cases 15.333 -> 15.336. Rekonsiliasi: klaim
// DT_TEST menutup 16.934 baris (12.636 verified
// + 4.298 reversed menunggu lulus perangkat);
// sesudah file ini 16.937 (12.636 + 4.301).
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
// blanket RQ, PostEffects, dan CPlayerInfo di
// daftar hindari wave39-150; ketiga simbol ini
// tidak pernah ditolak per simbol, hanya kena
// label keluarganya -- CPlayerInfo wave150 pun
// hanya mengecualikan DeletePlayerSkin):
// badan rqShutdown bukan orkestrasi RQ (tanpa
// dispatch, shader, atau target) -- hanya
// free(rqVendor); free(rqRenderer) dengan
// argumen char*& p tidak disentuh sama sekali
// dan kedua global TIDAK di-null-kan (quirk:
// panggilan kedua mem-free pointer yang sama
// lagi, diskrip). rqRenderer dimuat SESUDAH
// free pertama (mutasi 11 membuktikannya).
// Badan Close bukan orkestrasi PostEffects --
// hanya if (pRasterFrontBuffer) {
// RwRasterDestroy(pRasterFrontBuffer);
// pRasterFrontBuffer = nullptr; } persis pola
// DeletePlayerSkin wave150 pada global kelas.
// Badan LoadPlayerSkin bukan orkestrasi
// CPlayerInfo/CPlayerSkin -- DeletePlayerSkin
// ter-inline di kedua sisi (tanpa direct-bl):
// if (m_pSkinTexture) { RwTextureDestroy(
// m_pSkinTexture); m_pSkinTexture = nullptr; }
// m_pSkinTexture = CPlayerSkin::GetSkinTexture(
// m_skinName) dengan m_skinName di +0x1A1
// (32 byte, diteruskan apa adanya termasuk
// tanpa NUL dalam 32 byte -- perekam membaca
// tepat 32 byte, tidak bergantung NUL) dan
// field di +0x1C8. Seluruh ketiga badan
// teramati persis di sink perekam GOT kedua
// DSO + fabrikasi per sisi + global di-seed
// in-place per sisi; isi seberang sink (free
// libc, RwRasterDestroy/RwTextureDestroy/
// GetSkinTexture sungguhan, termasuk hasil
// kembali destroy yang diabaikan badan) tidak
// diklaim. Byte fabrikasi di luar field/global
// tidak disentuh badan (sentinel + hash
// fabrikasi di oracle). Tanpa cek null this
// LoadPlayerSkin (quirk: crash saat field
// dibaca, tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC ketiga TU rev:
// badan rev 0x2C/0x30/0x38 byte, ukuran identik
// orig, setara modulo frame/GOT): orig
// rqShutdown 0x261470: ldr x8,[GOT 0x84E3F0]
// (GLOB_DAT -> rqVendor 0x896148), ldr x0,[x8],
// bl PLT free (JUMP_SLOT 0x847F38, plus slot
// GLOB_DAT free 0x850B60); ldr x8,[GOT
// 0x84CDF0] (-> rqRenderer 0x896150), ldr
// x0,[x8], tail b PLT free -- p (x0 masuk)
// tidak pernah dibaca. Orig Close 0x6D71A4:
// ldr x19,[GOT 0x851028] (GLOB_DAT ->
// _ZN12CPostEffects18pRasterFrontBufferE
// 0xCEA718), ldr x0,[x19], cbz -> ret; bl PLT
// RwRasterDestroy (JUMP_SLOT 0x83E470,
// _Z15RwRasterDestroyP8RwRaster); str
// xzr,[x19], ret. Orig LoadPlayerSkin
// 0x4F0C30: ldr x0,[x19,#0x1C8], cbz lewati
// bl PLT RwTextureDestroy (JUMP_SLOT 0x8456F0)
// + str xzr,[x19,#0x1C8]; add x0,x19,#0x1A1,
// bl PLT GetSkinTexture (JUMP_SLOT 0x847A20,
// _ZN11CPlayerSkin14GetSkinTextureEPKc); str
// x0,[x19,#0x1C8], ret. Tanpa divergensi
// terbukti, tanpa fix source. Sink GOT diganti
// perekam kedua DSO (rev dicoba nama rev_ +
// nama polos, semua slot bernama itu dipatch
// dan dipulihkan sesudah case; kode lain
// pemakai slot tidak jalan selama case kecuali
// kode test sendiri yang berbagi slot rev --
// perekam free meneruskan panggilan bukan-klaim
// dan panggilan di dalam perekam sendiri ke
// free asli yang disimpan dari slot sebelum
// patch, dengan cek eksplisit semua slot free
// lama menunjuk free asli yang sama, dinyatakan;
// perekam destroy bukan-klaim mengembalikan
// argumen apa adanya dan GetSkinTexture
// bukan-klaim mengembalikan null, keduanya di
// luar klaim; setup gagal eksplisit bila
// slot/global rev hilang, slot GOT data orig
// tidak menunjuk storage global ledger, atau fn
// orig bukan base+alamat ledger persis).
// Global orig di-seed in-place base+0x896148 /
// base+0x896150 / base+0xCEA718 (storage adrp/
// GOT, bukan slotnya yang dipatch); rev via
// revNamedFn rev_rqVendor / rev_rqRenderer /
// rev__ZN12CPostEffects18pRasterFrontBufferE;
// ketiganya disimpan dan dipulihkan utuh
// sesudah case. Asimetri dinyatakan: alamat
// storage global + fabrikasi berbeda antar sisi
// secara inheren, perekam hanya mencatat tag
// fabrikasi + isi/hash persis. Oracle log+state
// persis + model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pertama
// masing-masing; panggilan kedua memakai
// fabrikasi yang sama tanpa seed ulang):
// rqShutdown 11 rqRenderer ditukar REND2 di
// free pertama (free kedua REND2 -- bukti load
// renderer sesudah free pertama), 12 rqVendor
// ditukar VEND2 (free kedua tetap REND, state
// vendor VEND2), 13 p di-reseat ke PBUF2 di
// dalam sink (badan tidak menyentuhnya), 15
// byte vendor[0] diganti, 14 reentransi klaim
// di free pertama (bersarang penuh mem-free
// VEND+REND sebelum free renderer luar; urutan
// VEND,VEND,REND,REND). Close 21 global
// ditukar RAST2 di dalam sink lalu ditimpa
// null store badan, 22 byte raster[0] diganti,
// 23 reentransi klaim di sink pertama (global
// di-preset RAST2 di dalam sink, bersarang
// menghancurkan RAST2 + null sebelum store
// luar). LoadPlayerSkin 31 field ditukar TEX2
// di RwTextureDestroy lalu ditimpa store
// null+hasil (hasil preset null membuktikannya),
// 32 byte m_skinName[0] diganti di destroy
// (GetSkinTexture melihat nama termutasi), 34
// byte texture[0] diganti, 33 reentransi klaim
// di destroy pertama (player nested penuh
// sebelum GetSkinTexture luar), 41 field
// ditukar TEX2 di GetSkinTexture lalu ditimpa
// store hasil (preset null), 42 byte
// m_skinName[0] diganti di GetSkinTexture, 43
// reentransi klaim di GetSkinTexture pertama.
// Hasil kembali GetSkinTexture di-preset per
// skrip (TEX2/null/sentinel) dan disimpan
// badan ke field; hasil kembali perekam
// destroy di-preset dan diabaikan badan.
// Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// OALSource::Pause 36 (gate ObtainSource
// direct-bl se-TU + alSourcePause, OpenAL),
// RasterCreatePostEffects 40 (gate return
// ext_RwRasterCreate + load depth camRaster,
// PostEffects), RQ_Command_rqSwapBuffers 4 /
// rqDebugMarker 12 (gate tail/glHint, RQ),
// CCollision::SortOutCollisionAfterLoad 48
// (orkestrasi sink murni: load CVector
// TheCamera+0x9A0 lalu LoadCollision +
// LoadAllRequestedModels, CCollision sisa),
// CPlantMgr::_ColEntityCache_Remove 48 (gate
// direct-bl FindInCache/ReleaseEntry se-TU,
// PlantMgr), CShopping::FindSectionInSection
// 68 (gate && dua direct-bl FindSection se-TU,
// Shopping), CStreaming::LoadZoneVehicle 60 /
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
// wave39-150 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper selain badan daun
// callback wave146-149, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers selain badan daun rqShutdown ini,
// CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close ini/
// WaterLevel, CFileLoader, CAEAudioHardware,
// p2core, MP3Bank, AEStream, ColStore/IplStore
// selain AddCollisionNeededAtPosn wave150,
// Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision sisa, CAEPedSpeech, Interior_c/
// Group, CPlayerInfo selain DeletePlayerSkin
// wave150 + LoadPlayerSkin ini, Fire/Projectile/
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
// PerformanceWarning, Breakable*, HasLoadTask/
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
// kantong wave92-150 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.328
// ala wave92/111/114/117-151; CPlayerInfo::
// ArrestPlayer 60 (gate state + 3 sink PLT) /
// SetPlayerSkin 72 (strncpy PLT + delete
// ter-inline + GetSkinTexture) / KillPlayer 88
// saudara TU yang sama belum ditolak per
// simbol, CClouds::Shutdown 76 / CMirrors::
// ShutDown 72 badan daun shutdown global
// berikutnya, HDSkipInputData 16 tetap gate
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
// Unchecked: this null LoadPlayerSkin (crash
// saat field dibaca -- tidak diskrip), isi
// seberang sink tidak diklaim (perekam
// menggantikannya; free asli atas fabrikasi/
// pointer asing, destroy/GetSkinTexture
// sungguhan, dan hasil kembali destroy preset
// diabaikan badan), slot GOT/global rev di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip
// jadi tidak bergantung padanya.
//
// Klaim file ini: 3 simbol, 3 case, `reversed`,
// dipanggil literal di body case-nya:
//   w151_rq_command_rq_shutdown
//     _Z21RQ_Command_rqShutdownRPc
//     0x261470
//   w151_post_effects_close
//     _ZN12CPostEffects5CloseEv
//     0x6D71A4
//   w151_load_player_skin
//     _ZN11CPlayerInfo14LoadPlayerSkinEv
//     0x4F0C30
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

namespace wave151 {

constexpr size_t kBufSize = 0x40;
constexpr size_t kPlayerSize = 0x200;
constexpr size_t kNameOff = 0x1A1;  // m_skinName[32]
constexpr size_t kFieldOff = 0x1C8; // m_pSkinTexture
enum Claim { kRq = 0, kClose = 1, kLoad = 2 };

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string escapeBytes(const unsigned char* p, size_t n) {
    std::string s = "\"";
    for (size_t i = 0; i < n; ++i) {
        unsigned char ch = p[i];
        if (ch == '\n') s += "\\n";
        else if (ch == '\r') s += "\\r";
        else if (ch == '\t') s += "\\t";
        else if (ch == '"') s += "\\\"";
        else if (ch == '\\') s += "\\\\";
        else if (ch >= 0x20 && ch <= 0x7E) s += (char)ch;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            s += buf;
        }
    }
    return s + "\"";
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

alignas(8) static unsigned char g_vend[2][kBufSize];
alignas(8) static unsigned char g_rend[2][kBufSize];
alignas(8) static unsigned char g_vend2[kBufSize];
alignas(8) static unsigned char g_rend2[kBufSize];
alignas(8) static unsigned char g_pbuf[2][kBufSize];
alignas(8) static unsigned char g_pbuf2[kBufSize];
alignas(8) static unsigned char g_rast[2][kBufSize];
alignas(8) static unsigned char g_rast2[2][kBufSize];
alignas(8) static unsigned char g_player[2][kPlayerSize];
alignas(8) static unsigned char g_playerNested[kPlayerSize];
alignas(8) static unsigned char g_tex[2][kBufSize];
alignas(8) static unsigned char g_tex2[2][kBufSize];
void** g_vendor[2] = {nullptr, nullptr};   // rqVendor storage
void** g_renderer[2] = {nullptr, nullptr}; // rqRenderer storage
void** g_raster[2] = {nullptr, nullptr};   // pRasterFrontBuffer
char* g_pval[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[3][2] = {};
unsigned char* g_curPlayer = nullptr;
bool g_inClaim = false;
bool g_inRecorder = false;
void (*g_realFree)(void*) = nullptr;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int getReturnMode = 0;     // 0 TEX2, 1 null, 2 sentinel
    int destroyReturnMode = 0; // 0 arg, 1 null, 2 sentinel
};
Preset g_pre;
int g_freeCount = 0;
int g_rasterDestroyCount = 0;
int g_texDestroyCount = 0;
int g_getCount = 0;

void seedBuf(unsigned char* p, unsigned char base) {
    for (size_t i = 0; i < kBufSize; ++i)
        p[i] = (unsigned char)((i * 23 + base) & 0xFF);
}
void seedPlayer(unsigned char* player, unsigned char* tex,
                const unsigned char name[32]) {
    for (size_t i = 0; i < kPlayerSize; ++i)
        player[i] = (unsigned char)((i * 19 + 3) & 0xFF);
    std::memcpy(player + kNameOff, name, 32);
    std::memcpy(player + kFieldOff, &tex, sizeof tex);
}
void makeName(unsigned char name[32], const char* s) {
    std::memset(name, 0, 32);
    size_t n = std::strlen(s);
    if (n > 32) n = 32;
    std::memcpy(name, s, n);
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    if (p == g_vend[g_side]) return "VEND";
    if (p == g_rend[g_side]) return "REND";
    if (p == g_vend2) return "VEND2";
    if (p == g_rend2) return "REND2";
    if (p == g_pbuf[g_side]) return "PBUF";
    if (p == g_pbuf2) return "PBUF2";
    if (p == g_rast[g_side]) return "RAST";
    if (p == g_rast2[g_side]) return "RAST2";
    if (p == g_tex[g_side]) return "TEX";
    if (p == g_tex2[g_side]) return "TEX2";
    if (p == reinterpret_cast<const void*>(
                 static_cast<uintptr_t>(0xDEAD0000u)))
        return "SENTINEL";
    return "asing";
}
unsigned char* fieldOf(unsigned char* player) {
    unsigned char* tex = nullptr;
    std::memcpy(&tex, player + kFieldOff, sizeof tex);
    return tex;
}
std::string playerHash(const unsigned char* player) {
    return hashBytes(player, kFieldOff) + "/" +
           hashBytes(player + kFieldOff + 8,
                     kPlayerSize - kFieldOff - 8);
}
void dumpRqState() {
    out("state free=" + num(g_freeCount) +
        " vendor=" + ptrTag(*g_vendor[g_side]) +
        " renderer=" + ptrTag(*g_renderer[g_side]) +
        " p=" + ptrTag(g_pval[g_side]) +
        " vendHash=" + hashBytes(g_vend[g_side], kBufSize) +
        " rendHash=" + hashBytes(g_rend[g_side], kBufSize) +
        " pbufHash=" + hashBytes(g_pbuf[g_side], kBufSize));
}
void dumpCloseState() {
    out("state destroy=" + num(g_rasterDestroyCount) +
        " global=" + ptrTag(*g_raster[g_side]) +
        " rastHash=" + hashBytes(g_rast[g_side], kBufSize) +
        " rast2Hash=" +
        hashBytes(g_rast2[g_side], kBufSize));
}
void dumpLoadState() {
    out("state destroy=" + num(g_texDestroyCount) +
        " get=" + num(g_getCount) +
        " field=" + ptrTag(fieldOf(g_player[g_side])) +
        " nestedField=" + ptrTag(fieldOf(g_playerNested)) +
        " name=" +
        escapeBytes(g_player[g_side] + kNameOff, 32) +
        " playerHash=" + playerHash(g_player[g_side]) +
        " nestedHash=" + playerHash(g_playerNested) +
        " texHash=" + hashBytes(g_tex[g_side], kBufSize) +
        " tex2Hash=" + hashBytes(g_tex2[g_side], kBufSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-15/21-23/31-34/41-43. Mode hanya
// dikonsumsi perekam pemilik rentangnya.
void maybeMutate(int lo, int hi) {
    if (g_pre.mutated || g_pre.mutateMode < lo ||
        g_pre.mutateMode > hi)
        return;
    g_pre.mutated = true;
    int mode = g_pre.mutateMode;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: // rqRenderer ditukar di free pertama
        *g_renderer[g_side] = g_rend2;
        break;
    case 12: // rqVendor ditukar di free pertama
        *g_vendor[g_side] = g_vend2;
        break;
    case 13: // p di-reseat di dalam sink
        g_pval[g_side] =
            reinterpret_cast<char*>(g_pbuf2);
        break;
    case 15: // byte vendor[0] diganti
        g_vend[g_side][0] ^= 0xFF;
        break;
    case 14: { // reentransi rqShutdown
        using Fn = void (*)(char**);
        reinterpret_cast<Fn>(g_claimFn[kRq][g_side])(
            &g_pval[g_side]);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 21: // global raster ditukar di dalam sink
        *g_raster[g_side] = g_rast2[g_side];
        break;
    case 22: // byte raster[0] diganti
        g_rast[g_side][0] ^= 0xFF;
        break;
    case 23: { // reentransi Close, global RAST2
        *g_raster[g_side] = g_rast2[g_side];
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kClose][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 31: // field ditukar TEX2 di destroy
    case 41: { // field ditukar TEX2 di GetSkinTexture
        unsigned char* tex = g_tex2[g_side];
        std::memcpy(g_curPlayer + kFieldOff, &tex,
                    sizeof tex);
        break;
    }
    case 32: // byte m_skinName[0] diganti di destroy
    case 42: // byte m_skinName[0] diganti di Get
        g_curPlayer[kNameOff] ^= 0xFF;
        break;
    case 34: // byte texture[0] diganti
        g_tex[g_side][0] ^= 0xFF;
        break;
    case 33: // reentransi Load di destroy pertama
    case 43: { // reentransi Load di Get pertama
        unsigned char name[32];
        makeName(name, "nested");
        seedPlayer(g_playerNested, g_tex2[g_side], name);
        unsigned char* saved = g_curPlayer;
        g_curPlayer = g_playerNested;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kLoad][g_side])(
            g_playerNested);
        g_curPlayer = saved;
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    default:
        break;
    }
}
void* destroyReturn(void* arg) {
    if (g_pre.destroyReturnMode == 1) return nullptr;
    if (g_pre.destroyReturnMode == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return arg;
}
void rec_free(void* p) {
    // Panggilan bukan-klaim / di dalam perekam yang
    // berbagi slot rev diteruskan ke free asli
    // (isi seberang sink tidak diklaim).
    if (!g_inClaim || g_inRecorder) {
        if (g_realFree) g_realFree(p);
        return;
    }
    ++g_freeCount;
    g_inRecorder = true;
    out("free[sink](arg=" + ptrTag(p) +
        ",vendor=" + ptrTag(*g_vendor[g_side]) +
        ",renderer=" + ptrTag(*g_renderer[g_side]) +
        ",p=" + ptrTag(g_pval[g_side]) + ")");
    g_inRecorder = false;
    maybeMutate(11, 15);
}
void* rec_RwRasterDestroy(void* raster) {
    if (!g_inClaim || g_inRecorder) return raster;
    ++g_rasterDestroyCount;
    g_inRecorder = true;
    out("RwRasterDestroy[sink](raster=" + ptrTag(raster) +
        ",globalSaatMasuk=" +
        ptrTag(*g_raster[g_side]) + ")");
    g_inRecorder = false;
    maybeMutate(21, 23);
    return destroyReturn(raster);
}
void* rec_RwTextureDestroy(void* tex) {
    if (!g_inClaim || g_inRecorder) return tex;
    ++g_texDestroyCount;
    g_inRecorder = true;
    out("RwTextureDestroy[sink](tex=" + ptrTag(tex) +
        ",fieldSaatMasuk=" +
        ptrTag(fieldOf(g_curPlayer)) + ")");
    g_inRecorder = false;
    maybeMutate(31, 34);
    return destroyReturn(tex);
}
void* rec_GetSkinTexture(const char* name) {
    if (!g_inClaim || g_inRecorder) return nullptr;
    ++g_getCount;
    std::string nameTag = "asing";
    std::string nameBytes = "NULL";
    if (name) {
        if (name == reinterpret_cast<const char*>(
                        g_playerNested + kNameOff))
            nameTag = "NESTED-SKINNAME";
        else if (name == reinterpret_cast<const char*>(
                             g_curPlayer + kNameOff))
            nameTag = "SKINNAME";
        nameBytes = escapeBytes(
            reinterpret_cast<const unsigned char*>(name),
            32);
    }
    g_inRecorder = true;
    out("GetSkinTexture[sink](name=" + nameTag +
        ",isi32=" + nameBytes +
        ",fieldSaatMasuk=" +
        ptrTag(fieldOf(g_curPlayer)) + ")");
    g_inRecorder = false;
    maybeMutate(41, 43);
    if (g_pre.getReturnMode == 1) return nullptr;
    if (g_pre.getReturnMode == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return static_cast<void*>(g_tex2[g_side]);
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
    void* savedVendor[2] = {nullptr, nullptr};
    void* savedRenderer[2] = {nullptr, nullptr};
    void* savedRaster[2] = {nullptr, nullptr};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                *g_vendor[i] = savedVendor[i];
                *g_renderer[i] = savedRenderer[i];
                *g_raster[i] = savedRaster[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[3] = {
        "_Z21RQ_Command_rqShutdownRPc",
        "_ZN12CPostEffects5CloseEv",
        "_ZN11CPlayerInfo14LoadPlayerSkinEv"};
    const uintptr_t addr[3] = {0x261470u, 0x6D71A4u,
                               0x4F0C30u};
    for (int i = 0; i < 3; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w151 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 3; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w151 orig alamat ledger");
    if (!ok) return false;
    g_vendor[0] =
        reinterpret_cast<void**>(base + 0x896148);
    g_renderer[0] =
        reinterpret_cast<void**>(base + 0x896150);
    g_raster[0] =
        reinterpret_cast<void**>(base + 0xCEA718);
    // Slot GOT data orig harus menunjuk storage itu.
    ok = *reinterpret_cast<void**>(base + 0x84E3F0) ==
             static_cast<void*>(g_vendor[0]) &&
         *reinterpret_cast<void**>(base + 0x84CDF0) ==
             static_cast<void*>(g_renderer[0]) &&
         *reinterpret_cast<void**>(base + 0x851028) ==
             static_cast<void*>(g_raster[0]);
    c.check(ok, "w151 slot GOT data orig rqVendor/"
                "rqRenderer/pRasterFrontBuffer");
    if (!ok) return false;
    g_vendor[1] =
        static_cast<void**>(c.revNamedFn("rev_rqVendor"));
    g_renderer[1] = static_cast<void**>(
        c.revNamedFn("rev_rqRenderer"));
    g_raster[1] = static_cast<void**>(c.revNamedFn(
        "rev__ZN12CPostEffects18pRasterFrontBufferE"));
    ok = g_vendor[1] && g_renderer[1] && g_raster[1];
    c.check(ok, "w151 global rev rqVendor/rqRenderer/"
                "pRasterFrontBuffer");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        s.savedVendor[i] = *g_vendor[i];
        s.savedRenderer[i] = *g_renderer[i];
        s.savedRaster[i] = *g_raster[i];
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
    patchSink("_Z15RwRasterDestroyP8RwRaster",
              reinterpret_cast<void*>(&rec_RwRasterDestroy),
              "w151 slot GOT RwRasterDestroy");
    patchSink("_Z16RwTextureDestroyP9RwTexture",
              reinterpret_cast<void*>(&rec_RwTextureDestroy),
              "w151 slot GOT RwTextureDestroy");
    patchSink("_ZN11CPlayerSkin14GetSkinTextureEPKc",
              reinterpret_cast<void*>(&rec_GetSkinTexture),
              "w151 slot GOT GetSkinTexture");
    // free terakhir: intip semua slot lama dulu,
    // semuanya harus free asli yang sama, baru
    // patch (perekam meneruskan bukan-klaim ke
    // free asli itu).
    {
        std::vector<void**> slots[2];
        void* realFree = nullptr;
        bool same = true;
        for (int side = 0; side < 2; ++side) {
            const char* names[2] = {"free", "rev_free"};
            for (const char* n : names)
                for (void** slot : findGotSlots(
                         g_claimFn[0][side], n))
                    slots[side].push_back(slot);
            c.check(!slots[side].empty(),
                    "w151 slot GOT free");
            if (slots[side].empty()) ok = false;
            for (void** slot : slots[side]) {
                if (!realFree) realFree = *slot;
                else if (*slot != realFree) same = false;
            }
        }
        c.check(same && realFree != nullptr,
                "w151 slot free lama satu free asli");
        if (!same || !realFree) ok = false;
        g_realFree =
            reinterpret_cast<void (*)(void*)>(realFree);
        for (int side = 0; side < 2; ++side)
            for (void** slot : slots[side]) {
                bool dup = false;
                for (auto& p : s.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(
                        slot, reinterpret_cast<void*>(
                                  &rec_free)))
                    ok = false;
            }
    }
    c.check(ok, "w151 GOT patch wave151");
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
        g_freeCount = 0;
        g_rasterDestroyCount = 0;
        g_texDestroyCount = 0;
        g_getCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        seedBuf(g_vend[side], 7);
        seedBuf(g_rend[side], 41);
        seedBuf(g_vend2, 83);
        seedBuf(g_rend2, 97);
        seedBuf(g_pbuf[side], 13);
        seedBuf(g_pbuf2, 59);
        seedBuf(g_rast[side], 29);
        seedBuf(g_rast2[side], 71);
        seedBuf(g_tex[side], 7);
        seedBuf(g_tex2[side], 41);
        unsigned char name[32];
        makeName(name, "player");
        seedPlayer(g_player[side], g_tex[side], name);
        makeName(name, "nested");
        seedPlayer(g_playerNested, g_tex2[side], name);
        *g_vendor[side] = g_vend[side];
        *g_renderer[side] = g_rend[side];
        *g_raster[side] = g_rast[side];
        g_pval[side] =
            reinterpret_cast<char*>(g_pbuf[side]);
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

void runRqShutdown(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)(char**);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kRq][side])(
            &g_pval[side]);
        g_inClaim = false;
        dumpRqState();
    };
    auto call = [&](int side, void* vendor, void* renderer) {
        seedBuf(g_vend[side], 7);
        seedBuf(g_rend[side], 41);
        seedBuf(g_pbuf[side], 13);
        *g_vendor[side] = vendor;
        *g_renderer[side] = renderer;
        g_pval[side] =
            reinterpret_cast<char*>(g_pbuf[side]);
        invoke(side);
    };
    // Dasar: free VEND lalu REND, p tidak disentuh,
    // global tidak di-null-kan (quirk); panggilan
    // kedua fabrikasi yang sama mem-free pointer
    // yang sama lagi.
    script(c,
           {"free[sink](arg=VEND,vendor=VEND,"
            "renderer=REND,p=PBUF)",
            "free[sink](arg=REND,vendor=VEND,"
            "renderer=REND,p=PBUF)",
            "state free=4 vendor=VEND renderer=REND "
            "p=PBUF"},
           {"vendor=NULL", "renderer=NULL"},
           "w151 rq dasar", [&](int side) {
               call(side, g_vend[side], g_rend[side]);
               invoke(side);
           });
    // Null di satu/kedua global diteruskan apa
    // adanya ke free, urutan tetap vendor dulu.
    script(c,
           {"free[sink](arg=NULL,vendor=NULL,"
            "renderer=REND,p=PBUF)",
            "free[sink](arg=VEND,vendor=VEND,"
            "renderer=NULL,p=PBUF)",
            "state free=6 vendor=NULL renderer=NULL"},
           {},
           "w151 rq null", [&](int side) {
               call(side, nullptr, g_rend[side]);
               call(side, g_vend[side], nullptr);
               call(side, nullptr, nullptr);
           });
    // Pointer yang sama di kedua global di-free
    // dua kali per panggilan, apa adanya.
    script(c,
           {"state free=2 vendor=VEND renderer=VEND"},
           {"arg=REND"},
           "w151 rq pointer sama", [&](int side) {
               call(side, g_vend[side], g_vend[side]);
           });
    // Mutasi 11 di free pertama: rqRenderer
    // ditukar REND2, free kedua REND2 (load
    // renderer sesudah free pertama).
    script(c,
           {"mutasi(mode=11)",
            "free[sink](arg=REND2,vendor=VEND,"
            "renderer=REND2,p=PBUF)",
            "state free=2 vendor=VEND renderer=REND2"},
           {"arg=REND,"},
           "w151 rq mutasi renderer", [&](int side) {
               g_pre.mutateMode = 11;
               call(side, g_vend[side], g_rend[side]);
           });
    // Mutasi 12 di free pertama: rqVendor ditukar
    // VEND2, free kedua tetap REND.
    script(c,
           {"mutasi(mode=12)",
            "free[sink](arg=REND,vendor=VEND2,"
            "renderer=REND,p=PBUF)",
            "state free=2 vendor=VEND2 renderer=REND"},
           {"arg=VEND2"},
           "w151 rq mutasi vendor", [&](int side) {
               g_pre.mutateMode = 12;
               call(side, g_vend[side], g_rend[side]);
           });
    // Mutasi 13 di free pertama: p di-reseat
    // PBUF2 di dalam sink; badan tidak
    // menyentuhnya, isi PBUF utuh (hash).
    script(c,
           {"mutasi(mode=13)",
            "state free=2 vendor=VEND renderer=REND "
            "p=PBUF2"},
           {},
           "w151 rq mutasi p", [&](int side) {
               g_pre.mutateMode = 13;
               call(side, g_vend[side], g_rend[side]);
           });
    // Mutasi 15 di free pertama: byte vendor
    // diganti (hash berubah), urutan free tetap.
    script(c,
           {"mutasi(mode=15)",
            "state free=2 vendor=VEND renderer=REND"},
           {},
           "w151 rq mutasi byte vendor", [&](int side) {
               g_pre.mutateMode = 15;
               call(side, g_vend[side], g_rend[side]);
           });
    // Mutasi 14 reentransi di free pertama:
    // bersarang penuh VEND+REND sebelum free
    // renderer luar; global akhir tidak berubah.
    script(c,
           {"mutasi(mode=14)",
            "reentransi-selesai",
            "state free=4 vendor=VEND renderer=REND"},
           {},
           "w151 rq reentransi", [&](int side) {
               g_pre.mutateMode = 14;
               call(side, g_vend[side], g_rend[side]);
           });
}

void runPostEffectsClose(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)();
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kClose][side])();
        g_inClaim = false;
        dumpCloseState();
    };
    auto call = [&](int side, void* raster) {
        seedBuf(g_rast[side], 29);
        seedBuf(g_rast2[side], 71);
        *g_raster[side] = raster;
        invoke(side);
    };
    // Global null: sink tidak jalan; panggilan
    // kedua fabrikasi yang sama juga tanpa sink.
    script(c,
           {"state destroy=0 global=NULL"},
           {"RwRasterDestroy[sink]"},
           "w151 close null", [&](int side) {
               call(side, nullptr);
               invoke(side);
           });
    // Dasar: sink sekali RAST dengan global saat
    // masuk masih RAST (store null sesudah sink),
    // global akhir null; panggilan kedua tanpa
    // seed ulang tidak menyink lagi. Hasil
    // kembali perekam preset sentinel diabaikan.
    script(c,
           {"RwRasterDestroy[sink](raster=RAST,"
            "globalSaatMasuk=RAST)",
            "state destroy=1 global=NULL"},
           {"destroy=2"},
           "w151 close dasar", [&](int side) {
               g_pre.destroyReturnMode = 2;
               call(side, g_rast[side]);
               invoke(side);
           });
    // Mutasi 21 di sink: global ditukar RAST2
    // lalu ditimpa null store badan.
    script(c,
           {"mutasi(mode=21)",
            "state destroy=1 global=NULL"},
           {"global=RAST2"},
           "w151 close mutasi global", [&](int side) {
               g_pre.mutateMode = 21;
               call(side, g_rast[side]);
           });
    // Mutasi 22 di sink: byte raster diganti
    // (hash berubah), global tetap null.
    script(c,
           {"mutasi(mode=22)",
            "state destroy=1 global=NULL"},
           {},
           "w151 close mutasi raster", [&](int side) {
               g_pre.mutateMode = 22;
               call(side, g_rast[side]);
           });
    // Mutasi 23 reentransi di sink pertama:
    // global di-preset RAST2, bersarang
    // menghancurkan RAST2 + null sebelum store
    // luar; destroy RAST lalu RAST2.
    script(c,
           {"mutasi(mode=23)",
            "RwRasterDestroy[sink](raster=RAST2,"
            "globalSaatMasuk=RAST2)",
            "reentransi-selesai",
            "state destroy=2 global=NULL"},
           {},
           "w151 close reentransi", [&](int side) {
               g_pre.mutateMode = 23;
               call(side, g_rast[side]);
           });
}

void runLoadPlayerSkin(dt::Ctx& c) {
    auto invoke = [&](int side) {
        g_curPlayer = g_player[side];
        using Fn = void (*)(void*);
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kLoad][side])(
            g_player[side]);
        g_inClaim = false;
        dumpLoadState();
    };
    auto call = [&](int side, unsigned char* tex,
                    const unsigned char name[32]) {
        seedBuf(g_tex[side], 7);
        seedBuf(g_tex2[side], 41);
        seedPlayer(g_player[side], tex, name);
        unsigned char nestedName[32];
        makeName(nestedName, "nested");
        seedPlayer(g_playerNested, g_tex2[side],
                   nestedName);
        invoke(side);
    };
    unsigned char name[32];
    // Dasar: destroy TEX (field saat masuk TEX),
    // GetSkinTexture(m_skinName persis +0x1A1)
    // mengembalikan TEX2 preset, field=TEX2;
    // panggilan kedua tanpa seed ulang
    // menghancurkan TEX2 lalu Get lagi.
    script(c,
           {"RwTextureDestroy[sink](tex=TEX,"
            "fieldSaatMasuk=TEX)",
            "GetSkinTexture[sink](name=SKINNAME,",
            "state destroy=2 get=2 field=TEX2"},
           {},
           "w151 load dasar", [&](int side) {
               makeName(name, "player");
               call(side, g_tex[side], name);
               invoke(side);
           });
    // Field null + nama kosong + hasil Get null:
    // destroy tidak jalan, field tetap null.
    script(c,
           {"GetSkinTexture[sink](name=SKINNAME,",
            "state destroy=0 get=1 field=NULL"},
           {"RwTextureDestroy[sink]"},
           "w151 load field null", [&](int side) {
               g_pre.getReturnMode = 1;
               makeName(name, "");
               call(side, nullptr, name);
           });
    // Nama 32 byte tanpa NUL diteruskan apa
    // adanya (perekam membaca tepat 32 byte);
    // hasil Get sentinel disimpan ke field.
    script(c,
           {"isi32=\"0123456789abcdefghijklmnopqrstuv\"",
            "state destroy=1 get=1 field=SENTINEL"},
           {},
           "w151 load nama 32 tanpa nul",
           [&](int side) {
               g_pre.getReturnMode = 2;
               std::memcpy(name,
                           "0123456789abcdefghijklmnopqrstuv",
                           32);
               call(side, g_tex[side], name);
           });
    // Nama dengan NUL tertanam + sampah sesudahnya
    // diteruskan utuh 32 byte ke sink.
    script(c,
           {"state destroy=0 get=1 field=TEX2"},
           {},
           "w151 load nama nul tertanam",
           [&](int side) {
               std::memset(name, 0x5A, 32);
               std::memcpy(name, "ab\0cd", 5);
               call(side, nullptr, name);
           });
    // Mutasi 31 di destroy: field ditukar TEX2
    // lalu ditimpa store null+hasil (preset
    // null), field akhir null.
    script(c,
           {"mutasi(mode=31)",
            "state destroy=1 get=1 field=NULL"},
           {"field=TEX2"},
           "w151 load mutasi field destroy",
           [&](int side) {
               g_pre.mutateMode = 31;
               g_pre.getReturnMode = 1;
               makeName(name, "player");
               call(side, g_tex[side], name);
           });
    // Mutasi 32 di destroy: byte nama diganti,
    // GetSkinTexture melihat nama termutasi.
    script(c,
           {"mutasi(mode=32)",
            "state destroy=1 get=1 field=TEX2"},
           {},
           "w151 load mutasi nama destroy",
           [&](int side) {
               g_pre.mutateMode = 32;
               makeName(name, "player");
               call(side, g_tex[side], name);
           });
    // Mutasi 34 di destroy: byte texture diganti
    // (hash berubah), alur tetap.
    script(c,
           {"mutasi(mode=34)",
            "state destroy=1 get=1 field=TEX2"},
           {},
           "w151 load mutasi texture", [&](int side) {
               g_pre.mutateMode = 34;
               makeName(name, "player");
               call(side, g_tex[side], name);
           });
    // Mutasi 41 di Get: field ditukar TEX2 lalu
    // ditimpa store hasil preset null.
    script(c,
           {"mutasi(mode=41)",
            "state destroy=1 get=1 field=NULL"},
           {"field=TEX2"},
           "w151 load mutasi field get", [&](int side) {
               g_pre.mutateMode = 41;
               g_pre.getReturnMode = 1;
               makeName(name, "player");
               call(side, g_tex[side], name);
           });
    // Mutasi 42 di Get: byte nama diganti
    // sesudah sink membaca nama, state nama
    // termutasi, field hasil TEX2.
    script(c,
           {"mutasi(mode=42)",
            "state destroy=1 get=1 field=TEX2"},
           {},
           "w151 load mutasi nama get", [&](int side) {
               g_pre.mutateMode = 42;
               makeName(name, "player");
               call(side, g_tex[side], name);
           });
    // Mutasi 33 reentransi di destroy pertama:
    // bersarang penuh player nested (destroy
    // TEX2 + Get nested) sebelum Get luar.
    script(c,
           {"mutasi(mode=33)",
            "GetSkinTexture[sink](name=NESTED-SKINNAME,",
            "reentransi-selesai",
            "state destroy=2 get=2 field=TEX2 "
            "nestedField=TEX2"},
           {},
           "w151 load reentransi destroy",
           [&](int side) {
               g_pre.mutateMode = 33;
               makeName(name, "player");
               call(side, g_tex[side], name);
           });
    // Mutasi 43 reentransi di Get pertama:
    // bersarang penuh sebelum store hasil luar.
    script(c,
           {"mutasi(mode=43)",
            "GetSkinTexture[sink](name=NESTED-SKINNAME,",
            "reentransi-selesai",
            "state destroy=2 get=2 field=TEX2 "
            "nestedField=TEX2"},
           {},
           "w151 load reentransi get", [&](int side) {
               g_pre.mutateMode = 43;
               makeName(name, "player");
               call(side, g_tex[side], name);
           });
}

} // namespace wave151

// ------------------------------------------------------------- case
DT_TEST(wave151, w151_rq_command_rq_shutdown,
        "_Z21RQ_Command_rqShutdownRPc") {
    using namespace wave151;
    Sides sides;
    if (!setup(c, sides)) return;
    runRqShutdown(c);
}

DT_TEST(wave151, w151_post_effects_close,
        "_ZN12CPostEffects5CloseEv") {
    using namespace wave151;
    Sides sides;
    if (!setup(c, sides)) return;
    runPostEffectsClose(c);
}

DT_TEST(wave151, w151_load_player_skin,
        "_ZN11CPlayerInfo14LoadPlayerSkinEv") {
    using namespace wave151;
    Sides sides;
    if (!setup(c, sides)) return;
    runLoadPlayerSkin(c);
}
