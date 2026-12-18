// Differential A/B wave 164: audit ulang sisa
// sesudah wave163 menilai ulang kantong
// blanket-label (preseden wave140-163) dan
// jujur -- CGlass::RenderShatteredPolys (192,
// TU asal Renderer/glass.cpp, rev source/game/
// Renderer/Glass.cpp) + CGlass::RenderReflection
// Polys (200, TU asal sama, rev sama) = 2
// simbol, 392 byte, 2 badan, 2 case. HEAD
// 2a2d658 (wave163), verified 12.636/18.265
// (69,18%), cases 15.361, ADB offline saat
// ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.303 baris / 1.279 nama
// unik / 886.868 byte, semuanya `reversed`;
// sesudah file ini 1.301 / 1.277 / 886.476,
// cases 15.361 -> 15.363. Rekonsiliasi: klaim
// DT_TEST menutup 16.962 baris (12.636 verified
// + 4.326 reversed menunggu lulus perangkat);
// sesudah file ini 16.964 (12.636 + 4.328).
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
// blanket CGlass di daftar hindari wave39-163;
// keduanya hanya kandidat wave161-163, tidak
// pernah ditolak per simbol direct-bl/gate):
// kedua badan adalah flush temp-buffer daun
// saudara RenderHiLightPolys wave161, bukan
// orkestrasi CGlass. Tepat 5 sink PLT per badan
// bukan-kosong: counter vertices == basis
// (Shattered 0x400, Reflection 0x600) -> return
// tanpa sink dan counter indices TIDAK direset;
// != basis (termasuk di bawah basis/negatif) ->
// gp*Tex (gpCrackedGlassTex / gpShadowHead
// LightsTex) DAN kata pertamanya (raster)
// dimuat SEBELUM sink pertama, lalu RwRender
// StateSet(1, raster), RwRenderStateSet(10, 5),
// RwRenderStateSet(11, 6), RwIm3DTransform
// (TempVertexBuffer + basisVerts*0x24 (0x9000 /
// 0xD800), (uint32)(vertices DIMUAT ULANG
// sesudah ketiga render state - basisVerts),
// nullptr, 1) hasil null -> lewati gambar;
// selain itu RwIm3DRenderIndexedPrimitive(3,
// TempBufferRenderIndexList + basisIndices*2
// (0x1000 / 0x1800), indices DIMUAT sesudah
// Transform - basisIndices (0x800 / 0xC00))
// lalu RwIm3DEnd(); kedua counter direset ke
// basisnya sesudah jalur bukan-kosong, termasuk
// Transform null. Seluruh kedua badan teramati
// persis di perekam GOT kedua DSO + global
// di-seed in-place per sisi + fabrikasi texture
// per sisi. Isi seberang sink (RwRenderStateSet/
// RwIm3D* sungguhan, termasuk hasil kembali
// preset perekam yang diabaikan badan) tidak
// diklaim. Isi TempVertexBuffer/TempBuffer
// RenderIndexList tidak ditulis badan (hash
// kepala segmen kedua segmen di oracle; hanya
// alamat segmen diteruskan sink). gp*Tex null
// hanya diskrip di jalur kosong (jalur bukan-
// kosong deref null -- crash, tidak diskrip),
// begitu pula texture null.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix gelombang ini (TERAMATI disasm/dynsym/
// relokasi libGTASA.so ab39a4ce di samptest,
// alamat+ukuran sama ledger; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini
// + kompilasi NDK clang -O2 -fPIC TU rev
// Glass.cpp): orig RenderShatteredPolys
// 0x6D0D84: x19=[GOT 0x84FF60 -> TempBuffer
// VerticesStoredShattered 0xCE31D4], ldr w8,
// [x19] cmp #0x400 b.eq ret (tanpa reset);
// x8=[GOT 0x84E030 -> gpCrackedGlassTex
// 0xCEB210], ldr x8,[x8], ldr x1,[x8], render
// state 1 lalu 10/5 + 11/6 via PLT RwRender
// StateSet mangled (JUMP_SLOT 0x842050 ->
// 0x27D668); w8=[x19] muat ulang, w1=w8-0x400,
// x0=[GOT 0x8515C0 -> TempVertexBuffer
// 0xCFE6F8]+0x9000, x2=0 w3=1, bl PLT RwIm3D
// Transform mangled (JUMP_SLOT 0x83D938 ->
// 0x275D54), cbz x0 ke reset; x8=[GOT 0x84C510
// -> TempBufferIndicesStoredShattered
// 0xCE31D0], w2=[x8]-0x800, x1=[GOT 0x849E30 ->
// TempBufferRenderIndexList 0xD1E6F8]+0x1000,
// w0=3, bl PLT RwIm3DRenderIndexedPrimitive
// mangled (JUMP_SLOT 0x844190 -> 0x275E70), bl
// PLT RwIm3DEnd mangled (JUMP_SLOT 0x83F6A0 ->
// 0x275E20); str 0x400,[x19], str 0x800,
// [indices]. Orig RenderReflectionPolys
// 0x6D0E44 sama persis dengan basis 0x600/0xC00:
// x19=[GOT 0x84DF08 -> TempBufferVertices
// StoredReflection 0xCE31DC], cmp #0x600 b.eq
// ret; x8=[GOT 0x84A078 -> gpShadowHeadLights
// Tex 0xCEB1F0], raster dimuat sebelum sink,
// state 1 + 10/5 + 11/6; vertices muat ulang
// -0x600, Transform(TempVertexBuffer+0xD800,
// count, 0, 1), cbz ke reset; x8=[GOT 0x84BA60
// -> TempBufferIndicesStoredReflection
// 0xCE31D8], w2=[x8]-0xC00, Indexed(3, index
// list+0x1800, w2), End; str 0x600/0xC00 kedua
// counter. Rev: wrapper 40 byte tail ke
// renderPolys lokal (bukan klaim) yang memuat
// *slot gp + raster sebelum sink pertama di
// cabang bukan-hiLight (beda timing RenderHi
// LightPolys wave161 yang memuat sesudah state
// 10/11), counter vertices/indices dimuat ulang
// di Transform/Indexed, alamat segmen basis*
// 0x24 / basis*2, reset basis yang sama persis.
// Sink GOT diganti perekam kedua DSO (rev
// dicoba nama rev_ + nama polos/mangled, semua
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
// dipulihkan utuh sesudah case (keempat
// counter, kedua gp, kepala kedua segmen kedua
// buffer). Asimetri dinyatakan: alamat storage
// global dan fabrikasi berbeda antar sisi
// secara inheren, perekam hanya mencatat tag
// global/fabrikasi/segmen + isi/hash persis.
// Oracle log+state persis + model-check hadir/
// absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode, pada klaim yang sedang jalan; panggilan
// kedua memakai fabrikasi yang sama tanpa seed
// ulang): 11 gp ditukar TEX1 di render state
// pertama (raster TEX0 yang diteruskan --
// bukti muat-sebelum-sink, beda wave161), 12
// kata pertama TEX0 ditukar di render state
// pertama (raster lama diteruskan), 13 vertices
// ditukar basis+4 di render state pertama
// (count Transform 4), 20 vertices ditukar
// basis di render state pertama (Transform
// tetap dipanggil count 0), 21 indices ditukar
// basis+9 di render state pertama (count
// Indexed 9), 26 kedua counter ditukar
// basis+7/basis+8 di render state pertama,
// 17 reentransi klaim yang sama di render state
// pertama (bersarang penuh+reset basis, luar
// lanjut state 10/11, Transform/Indexed count
// muat-ulang 0), 14 indices ditukar basis-5 di
// Transform, 19 gp ditukar TEX1 di Transform
// (tanpa efek, raster sudah diteruskan), 22
// byte kepala segmen vertex ditukar di
// Transform (hash berubah, badan tidak menulis
// buffer), 18 reentransi di Transform (luar
// Indexed indices muat-ulang basis, count 0),
// 15 kedua counter ditukar 55/66 di Indexed,
// 23 byte kepala segmen index ditukar di
// Indexed, 24 reentransi di Indexed (bersarang
// penuh karena counter luar belum direset, luar
// End lalu reset basis), 16 kedua counter
// ditukar 77/88 di End, 25 reentransi di End
// (bersarang penuh, luar reset basis). Jadwal/
// reload lain tidak diskrip.
// Yang ditolak gelombang ini:
// TextureDatabaseRuntime::FullyLoad 164
// (direct bl LoadFullTexture 0x28582C se-TU di
// dalam loop -- direct-bl tidak diklaim, ditolak
// per simbol wave161, tetap tanpa alasan baru),
// CAEAudioHardware::Service 172 (direct bl
// RescaleChannelVolumes 0x46CC48 se-TU + dua loop
// virtual blr -- ditolak per simbol wave161,
// tetap tanpa alasan baru), CWorld::SetWorldOn
// Fire 140 (direct bl se-TU, ditolak wave159),
// CGlass::WindowRespondsToExplosion 144 (tail
// direct, ditolak wave157), RenderQueue::
// Initialize 144 (direct-bl, ditolak wave156),
// Pump_SwapBuffers 88 + SetupRoadsignAtomic 84
// (direct-bl, ditolak wave154), CdStreamOpen 148
// (mahal loop/OOB) / CdStreamRemoveImages 172 /
// CdStreamShutdown 172 / CdStreamRead 200,
// CPlayerInfo Clear 260 / StreamParachuteWeapon
// 296 / Save 332 / EvaluateCarPosition 296,
// CPlayerSkin::Shutdown 16 + HDSkipInputData 16
// (forwarding gate), CSkidmarks::Shutdown 40,
// CGlass::Update 64, CWaterLevel::HandleBeach
// ToysStuff 72 / ChangeWaterConfiguration 32 /
// Shutdown 96, emu_DropAltRenderTarget 76,
// RQ_Command_rqCleanup 108, OALSource::Pause 36,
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
// hindari wave39-163 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL selain OALSource::Update wave163,
// NvAPKInit/Size/Close, RQ draw/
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
// RenderHiLightPolys wave161 + RenderShattered
// Polys/RenderReflectionPolys ini, im3dpipe,
// callback traversal Clump/Ped/Models,
// CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel selain GetGroundLevel wave160 +
// RenderAndEmpty wave161 + GetGroundLevel_WS
// wave162, CFileLoader, CAEAudioHardware selain
// PauseAllSounds wave154, p2core selain
// _rxPipelineClose wave163, MP3Bank, AEStream
// selain Pause wave159, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150, Shopping,
// D0 deleting-dtor, CRope/CRopes selain Remove
// wave157, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo selain
// DeletePlayerSkin wave150 + LoadPlayerSkin
// wave151 + ArrestPlayer wave152 + KillPlayer/
// SetPlayerSkin wave153 + BlowUpRCBuggy wave156,
// Fire selain CreateFxSysForStrength wave159/
// Projectile/Coronas/InteriorOffice, Main/Entity
// selain RenderEffects wave157 + utilitas bebas +
// ProcessPedsAfterPreRender wave154/Renderer/
// World, Roadsign selain Initialise wave155/
// MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon selain
// ProcessLineOfSight wave162/CShadows/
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
// kantong wave92-163 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.301
// ala wave92/111/114/117-164; TextureDatabase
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
// sah bila badan daun terbukti disasm, belum
// dinilai gelombang ini): OALSource::SetZero 108
// / SetVolume 108 (saudara Update wave163),
// CGlass::WindowRespondsToSoftCollision 108,
// CCoronas::RenderOutGeometryBufferFor
// Reflections 112. Simbol besar berikut tetap
// keluarga hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: gp*Tex/texture null jalur bukan-
// kosong (crash -- tidak diskrip), isi seberang
// sink tidak diklaim (perekam menggantikannya;
// sink sungguhan dan hasil kembali preset yang
// diabaikan badan), sink memutasi slot GOT itu
// sendiri, slot GOT/global rev di DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit
// bila hilang), dynamic-init libdtrev dineuter
// infra, fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w164_glass_render_shattered
//     _ZN6CGlass20RenderShatteredPolysEv 0x6D0D84
//   w164_glass_render_reflection
//     _ZN6CGlass21RenderReflectionPolysEv 0x6D0E44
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

namespace wave164 {

constexpr size_t kVBufHead = 0x60;
constexpr size_t kIBufHead = 0x40;
constexpr size_t kTexSize = 0x20;
enum Claim { kShat = 0, kRefl = 1 };
constexpr int32_t kBaseVerts[2] = {0x400, 0x600};
constexpr int32_t kBaseIndices[2] = {0x800, 0xC00};
constexpr size_t kVertOff[2] = {0x9000, 0xD800};
constexpr size_t kIdxOff[2] = {0x1000, 0x1800};

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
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
int32_t* g_verts[2][2] = {};
int32_t* g_indices[2][2] = {};
void** g_gpTex[2][2] = {};
unsigned char* g_vbuf[2] = {nullptr, nullptr};
unsigned char* g_ibuf[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kShat;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int transformSel = 0; // -1 null, 0 sentinel, 1 small
};
Preset g_pre;
int g_stateCount = 0, g_transformCount = 0, g_indexedCount = 0,
    g_endCount = 0;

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
    for (int i = 0; i < 2; ++i) {
        if (g_vbuf[side])
            fillPattern(g_vbuf[side] + kVertOff[i], kVBufHead,
                        41 + i);
        if (g_ibuf[side])
            fillPattern(g_ibuf[side] + kIdxOff[i], kIBufHead,
                        43 + i);
        fillPattern(g_tex[side][i], kTexSize, 45 + i);
        setPtrAt(g_tex[side][i], 0,
                 reinterpret_cast<void*>(
                     (uintptr_t)(i == 0 ? 0x11110000u
                                         : 0x22220000u)));
        if (g_verts[side][i])
            *g_verts[side][i] = kBaseVerts[i] + 3;
        if (g_indices[side][i])
            *g_indices[side][i] = kBaseIndices[i] + 6;
        if (g_gpTex[side][i]) *g_gpTex[side][i] = g_tex[side][0];
    }
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (v == 1) return "ONE";
    if (g_vbuf[g_side]) {
        if (p == g_vbuf[g_side] + kVertOff[0]) return "VBUF_S";
        if (p == g_vbuf[g_side] + kVertOff[1]) return "VBUF_R";
    }
    if (g_ibuf[g_side]) {
        if (p == g_ibuf[g_side] + kIdxOff[0]) return "IBUF_S";
        if (p == g_ibuf[g_side] + kIdxOff[1]) return "IBUF_R";
    }
    for (int i = 0; i < 2; ++i)
        if (p == g_tex[g_side][i]) return "TEX" + num(i);
    return "asing";
}
std::string snap() {
    std::string s;
    const char* names[2] = {"S", "R"};
    for (int i = 0; i < 2; ++i) {
        s += "verts" + std::string(names[i]) + "=" +
             num(g_verts[g_side][i] ? *g_verts[g_side][i]
                                    : -99999) +
             ",indices" + names[i] + "=" +
             num(g_indices[g_side][i] ? *g_indices[g_side][i]
                                      : -99999) +
             ",gp" + names[i] + "=" +
             ptrTag(g_gpTex[g_side][i] ? *g_gpTex[g_side][i]
                                       : nullptr) +
             ",";
    }
    s += "tex0word=" +
         hex64((uint64_t)reinterpret_cast<uintptr_t>(
             ptrAt(g_tex[g_side][0], 0))) +
         ",tex1word=" +
         hex64((uint64_t)reinterpret_cast<uintptr_t>(
             ptrAt(g_tex[g_side][1], 0)));
    for (int i = 0; i < 2; ++i) {
        s += ",vbuf" + std::string(names[i]) + "Hash=" +
             (g_vbuf[g_side]
                  ? hashBytes(g_vbuf[g_side] + kVertOff[i],
                              kVBufHead)
                  : std::string("?")) +
             ",ibuf" + names[i] + "Hash=" +
             (g_ibuf[g_side]
                  ? hashBytes(g_ibuf[g_side] + kIdxOff[i],
                              kIBufHead)
                  : std::string("?"));
    }
    s += ",texHash=" + hashBytes(g_tex[g_side][0] + 8,
                                 kTexSize - 8) +
         "/" + hashBytes(g_tex[g_side][1] + 8, kTexSize - 8);
    return s;
}
void dumpState() {
    out("state state=" + num(g_stateCount) +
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
// lihat header 11-26. Mode hanya dikonsumsi
// sink pemiliknya, hanya di sink pertama, dan
// selalu pada counter/gp klaim yang sedang jalan.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    const int cl = g_curClaim;
    switch (mode) {
    case 11: case 19:
        *g_gpTex[g_side][cl] = g_tex[g_side][1];
        break;
    case 12:
        setPtrAt(g_tex[g_side][0], 0,
                 reinterpret_cast<void*>((uintptr_t)0x33330000u));
        break;
    case 13: *g_verts[g_side][cl] = kBaseVerts[cl] + 4; break;
    case 20: *g_verts[g_side][cl] = kBaseVerts[cl]; break;
    case 21: *g_indices[g_side][cl] = kBaseIndices[cl] + 9; break;
    case 26:
        *g_verts[g_side][cl] = kBaseVerts[cl] + 7;
        *g_indices[g_side][cl] = kBaseIndices[cl] + 8;
        break;
    case 14: *g_indices[g_side][cl] = kBaseIndices[cl] - 5; break;
    case 15:
        *g_verts[g_side][cl] = 55;
        *g_indices[g_side][cl] = 66;
        break;
    case 16:
        *g_verts[g_side][cl] = 77;
        *g_indices[g_side][cl] = 88;
        break;
    case 22:
        g_vbuf[g_side][kVertOff[cl]] ^= 0xFF;
        break;
    case 23:
        g_ibuf[g_side][kIdxOff[cl]] ^= 0xFF;
        break;
    case 17: case 18: case 24: case 25: { // reentransi klaim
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

int rec_RwRenderStateSet(int state, void* value) {
    if (!recActive()) return 0;
    ++g_stateCount;
    g_inRecorder = true;
    out("RwRenderStateSet[sink](state=" + num(state) +
        ",value=" +
        hex64((uint64_t)reinterpret_cast<uintptr_t>(value)) +
        ",ret=1365," + snap() + ")");
    g_inRecorder = false;
    if (g_stateCount == 1)
        tryMutate({11, 12, 13, 17, 20, 21, 26});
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
    if (g_transformCount == 1) tryMutate({14, 18, 19, 22});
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
    if (g_indexedCount == 1) tryMutate({15, 23, 24});
    return 1193;
}
int rec_RwIm3DEnd() {
    if (!recActive()) return 0;
    ++g_endCount;
    g_inRecorder = true;
    out("RwIm3DEnd[sink](ret=1021," + snap() + ")");
    g_inRecorder = false;
    if (g_endCount == 1) tryMutate({16, 25});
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
        "_ZN6CGlass20RenderShatteredPolysEv",
        "_ZN6CGlass21RenderReflectionPolysEv"};
    const uintptr_t addr[2] = {0x6D0D84u, 0x6D0E44u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w164 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w164 orig alamat ledger");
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
    G globals[8] = {
        {"TempBufferVerticesStoredShattered", 0xCE31D4u,
         0x84FF60u, {}},
        {"TempBufferIndicesStoredShattered", 0xCE31D0u,
         0x84C510u, {}},
        {"TempBufferVerticesStoredReflection", 0xCE31DCu,
         0x84DF08u, {}},
        {"TempBufferIndicesStoredReflection", 0xCE31D8u,
         0x84BA60u, {}},
        {"gpCrackedGlassTex", 0xCEB210u, 0x84E030u, {}},
        {"gpShadowHeadLightsTex", 0xCEB1F0u, 0x84A078u, {}},
        {"TempVertexBuffer", 0xCFE6F8u, 0x8515C0u, {}},
        {"TempBufferRenderIndexList", 0xD1E6F8u, 0x849E30u, {}},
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
    c.check(ok, "w164 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    g_verts[0][0] = (int32_t*)globals[0].dst[0];
    g_verts[1][0] = (int32_t*)globals[0].dst[1];
    g_indices[0][0] = (int32_t*)globals[1].dst[0];
    g_indices[1][0] = (int32_t*)globals[1].dst[1];
    g_verts[0][1] = (int32_t*)globals[2].dst[0];
    g_verts[1][1] = (int32_t*)globals[2].dst[1];
    g_indices[0][1] = (int32_t*)globals[3].dst[0];
    g_indices[1][1] = (int32_t*)globals[3].dst[1];
    g_gpTex[0][0] = (void**)globals[4].dst[0];
    g_gpTex[1][0] = (void**)globals[4].dst[1];
    g_gpTex[0][1] = (void**)globals[5].dst[0];
    g_gpTex[1][1] = (void**)globals[5].dst[1];
    g_vbuf[0] = (unsigned char*)globals[6].dst[0];
    g_vbuf[1] = (unsigned char*)globals[6].dst[1];
    g_ibuf[0] = (unsigned char*)globals[7].dst[0];
    g_ibuf[1] = (unsigned char*)globals[7].dst[1];
    // Slot GOT fungsi orig harus menunjuk target
    // ledger persis sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x842050) ==
             reinterpret_cast<void*>(base + 0x27D668) &&
         *reinterpret_cast<void**>(base + 0x83D938) ==
             reinterpret_cast<void*>(base + 0x275D54) &&
         *reinterpret_cast<void**>(base + 0x844190) ==
             reinterpret_cast<void*>(base + 0x275E70) &&
         *reinterpret_cast<void**>(base + 0x83F6A0) ==
             reinterpret_cast<void*>(base + 0x275E20);
    c.check(ok, "w164 slot GOT fungsi orig target ledger");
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
    c.check(ok, "w164 slot GOT data global kedua DSO");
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
    requireSink({"_Z16RwRenderStateSet13RwRenderStatePv"},
                reinterpret_cast<void*>(&rec_RwRenderStateSet),
                "w164 slot GOT RwRenderStateSet");
    // TU Glass rev + orig nama mangled; nama polos
    // ikut dipatch bila ada slotnya di DSO rev
    // (TU lain), perekam bukan-klaim di luar klaim.
    requireSink({"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11"
                 "RwMatrixTagj",
                 "RwIm3DTransform"},
                reinterpret_cast<void*>(&rec_RwIm3DTransform),
                "w164 slot GOT RwIm3DTransform");
    requireSink({"_Z28RwIm3DRenderIndexedPrimitive15"
                 "RwPrimitiveTypePti",
                 "RwIm3DRenderIndexedPrimitive"},
                reinterpret_cast<void*>(
                    &rec_RwIm3DRenderIndexedPrimitive),
                "w164 slot GOT RwIm3DRenderIndexedPrimitive");
    requireSink({"_Z9RwIm3DEndv", "RwIm3DEnd"},
                reinterpret_cast<void*>(&rec_RwIm3DEnd),
                "w164 slot GOT RwIm3DEnd");
    c.check(ok, "w164 GOT patch wave164");
    return ok;
}

struct SavedGlobals {
    int32_t counters[2][2][2];
    void* gp[2][2];
    unsigned char vbuf[2][2][kVBufHead];
    unsigned char ibuf[2][2][kIBufHead];
    void save() {
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < 2; ++i) {
                counters[side][i][0] = *g_verts[side][i];
                counters[side][i][1] = *g_indices[side][i];
                gp[side][i] = *g_gpTex[side][i];
                std::memcpy(vbuf[side][i],
                            g_vbuf[side] + kVertOff[i], kVBufHead);
                std::memcpy(ibuf[side][i],
                            g_ibuf[side] + kIdxOff[i], kIBufHead);
            }
    }
    void restore() {
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < 2; ++i) {
                *g_verts[side][i] = counters[side][i][0];
                *g_indices[side][i] = counters[side][i][1];
                *g_gpTex[side][i] = gp[side][i];
                std::memcpy(g_vbuf[side] + kVertOff[i],
                            vbuf[side][i], kVBufHead);
                std::memcpy(g_ibuf[side] + kIdxOff[i],
                            ibuf[side][i], kIBufHead);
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
        g_stateCount = g_transformCount = g_indexedCount =
            g_endCount = 0;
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

void runClaim(dt::Ctx& c, int cl) {
    g_curClaim = cl;
    const int32_t bv = kBaseVerts[cl];
    const int32_t bi = kBaseIndices[cl];
    const std::string tag = cl == kShat ? "S" : "R";
    const std::string vtag = "VBUF_" + tag;
    const std::string itag = "IBUF_" + tag;
    const std::string base =
        "verts" + tag + "=" + num(bv) + ",indices" + tag + "=" +
        num(bi) + ",";
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int st, int tr, int ix, int en) {
        return "state state=" + num(st) +
               " transform=" + num(tr) +
               " indexed=" + num(ix) + " end=" + num(en) + " ";
    };
    // Dasar verts basis+3 indices basis+6: state
    // 1/raster TEX0, 10/5, 11/6, Transform segmen
    // count 3, Indexed 3/6, End, counter basis;
    // panggilan kedua indices basis+9 tanpa sink
    // dan indices BERTAHAN basis+9.
    script(c,
           {"RwRenderStateSet[sink](state=1,"
            "value=0000000011110000,",
            "RwRenderStateSet[sink](state=10,"
            "value=0000000000000005,",
            "RwRenderStateSet[sink](state=11,"
            "value=0000000000000006,",
            "RwIm3DTransform[sink](verts=" + vtag +
                ",count=3,matrix=NULL,flags=1,ret=SENTINEL,",
            "RwIm3DRenderIndexedPrimitive[sink](type=3,"
            "indices=" +
                itag + ",count=6,",
            counts(3, 1, 1, 1), "verts" + tag + "=" + num(bv) +
                ",indices" + tag + "=" + num(bi + 9) + ","},
           {"asing"},
           cl == kShat ? "w164 shattered dasar"
                       : "w164 reflection dasar",
           [&](int side) {
               invoke(side);
               *g_indices[side][cl] = bi + 9;
               invoke(side);
           });
    // Kosong verts basis indices basis+9 gp null:
    // tanpa sink, indices + gp bertahan.
    script(c,
           {counts(0, 0, 0, 0), "verts" + tag + "=" + num(bv) +
            ",indices" + tag + "=" + num(bi + 9) + ",gp" + tag +
            "=NULL,"},
           {"[sink]"},
           cl == kShat ? "w164 shattered kosong"
                       : "w164 reflection kosong",
           [&](int side) {
               *g_verts[side][cl] = bv;
               *g_indices[side][cl] = bi + 9;
               *g_gpTex[side][cl] = nullptr;
               invoke(side);
           });
    // Di bawah basis flush: count uint32 persis,
    // indices di bawah basis lolos negatif.
    script(c,
           {"RwIm3DTransform[sink](verts=" + vtag +
                ",count=4294967292,",
            "indices=" + itag + ",count=-6,",
            counts(3, 1, 1, 1), base},
           {"asing"},
           cl == kShat ? "w164 shattered bawah basis"
                       : "w164 reflection bawah basis",
           [&](int side) {
               *g_verts[side][cl] = bv - 4;
               *g_indices[side][cl] = bi - 6;
               invoke(side);
           });
    // Transform null: state+Transform saja, reset.
    // gp preset TEX1 + hasil kecil 1: raster TEX1,
    // gambar lanjut.
    script(c,
           {"ret=NULL,", "value=0000000022220000,", "ret=ONE,",
            counts(6, 2, 1, 1), base},
           {"asing"},
           cl == kShat ? "w164 shattered transform hasil"
                       : "w164 reflection transform hasil",
           [&](int side) {
               g_pre.transformSel = -1;
               invoke(side);
               seedAll(side);
               *g_gpTex[side][cl] = g_tex[side][1];
               g_pre.transformSel = 1;
               invoke(side);
           });
    // Indices basis / INT_MAX diteruskan persis
    // sesudah dikurang basis.
    script(c,
           {"indices=" + itag + ",count=0,",
            "indices=" + itag + ",count=" +
                num(2147483647LL - bi) + ",",
            counts(6, 2, 2, 2), base},
           {},
           cl == kShat ? "w164 shattered indices varian"
                       : "w164 reflection indices varian",
           [&](int side) {
               *g_indices[side][cl] = bi;
               invoke(side);
               seedAll(side);
               *g_indices[side][cl] = 2147483647;
               invoke(side);
           });
    // Verts basis+1 / INT_MAX / INT_MIN: count
    // Transform persis sesudah dikurang basis.
    script(c,
           {"RwIm3DTransform[sink](verts=" + vtag + ",count=1,",
            "count=" + num(2147483647LL - bv) + ",",
            "count=" +
                num((long long)(uint32_t)(0u - 2147483648u -
                                          (uint32_t)bv)) +
                ",",
            counts(9, 3, 3, 3), base},
           {"asing"},
           cl == kShat ? "w164 shattered verts varian"
                       : "w164 reflection verts varian",
           [&](int side) {
               *g_verts[side][cl] = bv + 1;
               invoke(side);
               seedAll(side);
               *g_verts[side][cl] = 2147483647;
               invoke(side);
               seedAll(side);
               *g_verts[side][cl] = -2147483647 - 1;
               invoke(side);
           });
    // Mutasi 11 gp TEX1 di render state pertama:
    // raster TEX0 tetap diteruskan (bukti muat
    // sebelum sink), gp akhir TEX1.
    script(c,
           {"mutasi(mode=11)",
            "RwRenderStateSet[sink](state=1,"
            "value=0000000011110000,",
            counts(3, 1, 1, 1), base + "gp" + tag + "=TEX1,"},
           {"value=0000000022220000"},
           cl == kShat ? "w164 shattered mutasi 11"
                       : "w164 reflection mutasi 11",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12 kata pertama TEX0 ditukar di
    // render state pertama: raster lama.
    script(c,
           {"mutasi(mode=12)", "value=0000000011110000,",
            counts(3, 1, 1, 1), base},
           {"value=0000000033330000"},
           cl == kShat ? "w164 shattered mutasi 12"
                       : "w164 reflection mutasi 12",
           [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13 verts basis+4 di render state
    // pertama: count Transform muat-ulang 4.
    script(c,
           {"mutasi(mode=13)",
            "RwIm3DTransform[sink](verts=" + vtag + ",count=4,",
            counts(3, 1, 1, 1), base},
           {},
           cl == kShat ? "w164 shattered mutasi 13"
                       : "w164 reflection mutasi 13",
           [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    // Mutasi 20 verts basis di render state
    // pertama: Transform tetap dipanggil count 0.
    script(c,
           {"mutasi(mode=20)",
            "RwIm3DTransform[sink](verts=" + vtag + ",count=0,",
            counts(3, 1, 1, 1), base},
           {},
           cl == kShat ? "w164 shattered mutasi 20"
                       : "w164 reflection mutasi 20",
           [&](int side) {
               g_pre.mutateMode = 20;
               invoke(side);
           });
    // Mutasi 21 indices basis+9 / 26 counter
    // basis+7+8 di render state pertama.
    script(c,
           {"mutasi(mode=21)", "indices=" + itag + ",count=9,",
            counts(3, 1, 1, 1), base},
           {},
           cl == kShat ? "w164 shattered mutasi 21"
                       : "w164 reflection mutasi 21",
           [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=26)",
            "RwIm3DTransform[sink](verts=" + vtag + ",count=7,",
            "indices=" + itag + ",count=8,",
            counts(3, 1, 1, 1), base},
           {},
           cl == kShat ? "w164 shattered mutasi 26"
                       : "w164 reflection mutasi 26",
           [&](int side) {
               g_pre.mutateMode = 26;
               invoke(side);
           });
    // Mutasi 14 indices basis-5 di Transform.
    script(c,
           {"mutasi(mode=14)", "indices=" + itag + ",count=-5,",
            counts(3, 1, 1, 1), base},
           {},
           cl == kShat ? "w164 shattered mutasi 14"
                       : "w164 reflection mutasi 14",
           [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
    // Mutasi 19 gp TEX1 di Transform: raster TEX0
    // sudah diteruskan, gp akhir TEX1. Mutasi 22
    // byte segmen vertex ditukar di Transform.
    script(c,
           {"mutasi(mode=19)", "value=0000000011110000,",
            counts(3, 1, 1, 1), base + "gp" + tag + "=TEX1,"},
           {},
           cl == kShat ? "w164 shattered mutasi 19"
                       : "w164 reflection mutasi 19",
           [&](int side) {
               g_pre.mutateMode = 19;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=22)", counts(3, 1, 1, 1), base},
           {"asing"},
           cl == kShat ? "w164 shattered mutasi 22"
                       : "w164 reflection mutasi 22",
           [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    // Mutasi 15 counter 55/66 di Indexed, 23 byte
    // segmen index ditukar di Indexed, 16 counter
    // 77/88 di End: reset basis menimpa.
    script(c,
           {"mutasi(mode=15)", counts(3, 1, 1, 1), base},
           {},
           cl == kShat ? "w164 shattered mutasi 15"
                       : "w164 reflection mutasi 15",
           [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=23)", counts(3, 1, 1, 1), base},
           {"asing"},
           cl == kShat ? "w164 shattered mutasi 23"
                       : "w164 reflection mutasi 23",
           [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=16)", counts(3, 1, 1, 1), base},
           {},
           cl == kShat ? "w164 shattered mutasi 16"
                       : "w164 reflection mutasi 16",
           [&](int side) {
               g_pre.mutateMode = 16;
               invoke(side);
           });
    // Reentransi di render state pertama:
    // bersarang penuh+reset basis, luar lanjut
    // state 10/11, Transform/Indexed count 0.
    script(c,
           {"mutasi(mode=17)", "reentransi-selesai",
            "RwIm3DTransform[sink](verts=" + vtag + ",count=0,",
            "indices=" + itag + ",count=0,",
            counts(6, 2, 2, 2), base},
           {"asing"},
           cl == kShat ? "w164 shattered reentransi state"
                       : "w164 reflection reentransi state",
           [&](int side) {
               g_pre.mutateMode = 17;
               invoke(side);
           });
    // Reentransi di Transform: bersarang penuh,
    // luar Indexed indices muat-ulang basis.
    script(c,
           {"mutasi(mode=18)", "reentransi-selesai",
            "indices=" + itag + ",count=0,",
            counts(6, 2, 2, 2), base},
           {"asing"},
           cl == kShat ? "w164 shattered reentransi transform"
                       : "w164 reflection reentransi transform",
           [&](int side) {
               g_pre.mutateMode = 18;
               invoke(side);
           });
    // Reentransi di Indexed / di End: bersarang
    // penuh (counter luar belum direset), luar
    // End/reset basis.
    script(c,
           {"mutasi(mode=24)", "reentransi-selesai",
            counts(6, 2, 2, 2), base},
           {"asing"},
           cl == kShat ? "w164 shattered reentransi indexed"
                       : "w164 reflection reentransi indexed",
           [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=25)", "reentransi-selesai",
            counts(6, 2, 2, 2), base},
           {"asing"},
           cl == kShat ? "w164 shattered reentransi end"
                       : "w164 reflection reentransi end",
           [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side);
           });
}

} // namespace wave164

// ------------------------------------------------------------- case
DT_TEST(wave164, w164_glass_render_shattered,
        "_ZN6CGlass20RenderShatteredPolysEv") {
    using namespace wave164;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runClaim(c, kShat);
    saved.restore();
}

DT_TEST(wave164, w164_glass_render_reflection,
        "_ZN6CGlass21RenderReflectionPolysEv") {
    using namespace wave164;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runClaim(c, kRefl);
    saved.restore();
}
