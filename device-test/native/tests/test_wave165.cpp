// Differential A/B wave 165: audit ulang sisa
// sesudah wave164 menilai ulang kantong
// blanket-label (preseden wave140-164) dan
// jujur -- CGlass::WindowRespondsToSoftCollision
// (108, TU asal Renderer/glass.cpp, rev source/
// game/Renderer/Glass.cpp) + CCoronas::
// RenderOutGeometryBufferForReflections (112, TU
// asal Renderer/Coronas.cpp, rev source/game/
// Renderer/Coronas.cpp) = 2 simbol, 220 byte, 2
// badan, 2 case. HEAD fb86ba5 (wave164),
// verified 12.636/18.265 (69,18%), cases 15.363,
// ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.301 baris / 1.277 nama
// unik / 886.476 byte, semuanya `reversed`;
// sesudah file ini 1.299 / 1.275 / 886.256,
// cases 15.363 -> 15.365. Rekonsiliasi: klaim
// DT_TEST menutup 16.964 baris (12.636 verified
// + 4.328 reversed menunggu lulus perangkat);
// sesudah file ini 16.966 (12.636 + 4.330).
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
// blanket CGlass/CCoronas-reflections di daftar
// hindari wave39-164; keduanya hanya kandidat
// wave164, tidak pernah ditolak per simbol
// direct-bl/gate): WindowRespondsToSoft
// Collision adalah badan daun 1 sink PLT, bukan
// orkestrasi CGlass: force <= 50.0f (fcmp/b.le,
// jadi NaN ikut jalur ini) -> return tanpa
// membaca entity sama sekali; force > 50 ->
// bit0 kata entity+0x28 (bUsesCollision) 0 ->
// return; bit4 byte entity+0x1A4 (objectFlags
// bGlassShattered) 1 -> return; selain itu
// tepat 1 sink ReportGlassCollisionEvent
// (AudioEngine, 123, pos) dengan pos =
// m_pMat (entity+0x18) ? (char*)m_pMat+0x30 :
// entity+8, lalu objectFlags (kata penuh
// +0x1A4) dimuat ulang sesudah sink dan di-OR
// 0x10. RenderOutGeometryBufferForReflections
// adalah flush temp-buffer daun saudara
// RenderHiLightPolys wave161 / RenderShattered
// +Reflection wave164, bukan orkestrasi
// CCoronas: TempBufferIndicesStored == 0 ->
// return tanpa sink dan TempBufferVertices
// Stored TIDAK direset; != 0 (termasuk negatif)
// -> LittleTest(), RwIm3DTransform(TempVertex
// Buffer, (uint32)TempBufferVerticesStored
// DIMUAT sesudah LittleTest, nullptr, 1) hasil
// null -> lewati gambar; selain itu
// RwIm3DRenderIndexedPrimitive(3, TempBuffer
// RenderIndexList, TempBufferIndicesStored
// DIMUAT sesudah Transform) lalu RwIm3DEnd();
// kedua counter di-nol-kan sesudah jalur
// bukan-kosong, termasuk Transform null.
// Seluruh kedua badan teramati persis di
// perekam GOT kedua DSO + global di-seed
// in-place per sisi + fabrikasi entity/matrix
// per sisi. Isi seberang sink (ReportGlass
// CollisionEvent/LittleTest/RwIm3D* sungguhan,
// termasuk hasil kembali preset perekam yang
// diabaikan badan) tidak diklaim. Isi
// TempVertexBuffer/TempBufferRenderIndexList
// tidak ditulis badan (hash kepala di oracle;
// hanya alamat diteruskan sink). Isi
// AudioEngine tidak dibaca badan (hanya alamat
// diteruskan; tidak di-seed/dihash). Entity
// null hanya diskrip force <= 50/NaN (jalur
// force > 50 deref null -- crash, tidak
// diskrip).
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix gelombang ini (TERAMATI disasm/dynsym/
// relokasi libGTASA.so ab39a4ce di samptest,
// alamat+ukuran sama ledger; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini
// + kompilasi NDK clang -O2 -fPIC TU rev
// Glass.cpp + Coronas.cpp): orig Window
// RespondsToSoftCollision 0x6D1820: s1=[0x73ABB0]
// = 50.0f, fcmp s0,s1 b.le ret; ldr x8,[x19,
// #0x28] tbz w8,#0 ret; ldrb w8,[x19,#0x1a4]
// tbnz w8,#4 ret; ldr x8,[x19,#0x18], x0=[GOT
// 0x849F58 -> AudioEngine 0xBB65F8], x9=x19+8,
// x10=x8+0x30, cmp x8,#0 csel x2,x9,x10,eq,
// w1=0x7b, bl PLT ReportGlassCollisionEvent
// mangled (JUMP_SLOT 0x8427D8 -> 0x49B378);
// ldr w8,[x19,#0x1a4] orr #0x10 str. Rev badan
// 0x6C byte sama persis (konstanta 50.0f
// immediate 0x42480000; ldrb +0x28 alih-alih
// ldr x -- bit0 yang sama; csel pos sama;
// muat-ulang objectFlags sesudah sink sama).
// Orig RenderOutGeometryBufferForReflections
// 0x6C6880: x19=[GOT 0x84AA78 -> TempBuffer
// IndicesStored 0xD206F8], ldr w8,[x19] cbz ret
// (tanpa reset vertices); bl PLT LittleTest
// mangled (JUMP_SLOT 0x8402F0 -> 0x4E0224);
// x20=[GOT 0x851A20 -> TempBufferVerticesStored
// 0xD206FC], w1=[x20], x0=[GOT 0x8515C0 ->
// TempVertexBuffer 0xCFE6F8], x2=0 w3=1, bl PLT
// RwIm3DTransform mangled (JUMP_SLOT 0x83D938 ->
// 0x275D54), cbz x0 ke reset; w2=[x19] muat
// ulang, x1=[GOT 0x849E30 -> TempBufferRender
// IndexList 0xD1E6F8], w0=3, bl PLT RwIm3D
// RenderIndexedPrimitive mangled (JUMP_SLOT
// 0x844190 -> 0x275E70), bl PLT RwIm3DEnd
// mangled (JUMP_SLOT 0x83F6A0 -> 0x275E20);
// str wzr [x20], str wzr [x19]. Rev badan 0x70
// byte urutan muat/store/sink sama persis. Sink
// GOT diganti perekam kedua DSO (rev dicoba nama
// rev_ + nama polos/mangled, semua slot bernama
// itu dipatch dan dipulihkan sesudah case; kode
// lain pemakai slot tidak jalan selama case
// kecuali kode test sendiri yang berbagi slot
// rev -- perekam bukan-klaim mengembalikan
// preset skrip, di luar klaim; setup gagal
// eksplisit bila slot/global rev hilang, slot
// GOT data/fungsi orig tidak menunjuk target
// ledger, atau fn orig bukan base+alamat ledger
// persis). Global orig di-seed in-place
// base+alamat ledger, bukan slotnya yang
// dipatch; rev via revNamedFn rev_<nama> untuk
// counter/buffer; AudioEngine rev tidak
// didefinisikan TU rev mana pun yang dikenal --
// alamatnya diturunkan dari slot GOT rev bernama
// AudioEngine/rev_AudioEngine dan wajib sama di
// semua slot serta menunjuk storage orig atau
// rev_AudioEngine bila ada (setup gagal eksplisit
// selain itu); kedua sisi counter/kepala buffer
// disimpan dan dipulihkan utuh sesudah case.
// Asimetri dinyatakan: alamat storage global dan
// fabrikasi berbeda antar sisi secara inheren,
// perekam hanya mencatat tag global/fabrikasi +
// isi/hash persis. Oracle log+state persis +
// model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode, pada klaim yang sedang jalan; panggilan
// kedua memakai fabrikasi yang sama tanpa seed
// ulang): Window -- 11 objectFlags di-nol-kan
// di sink (OR sesudah sink tetap memasang 0x10),
// 12 objectFlags ditukar 0xFFFFFFEF di sink (OR
// menghasilkan 0xFFFFFFFF), 13 kata +0x28
// di-nol-kan di sink (tanpa efek, sudah dibaca),
// 14 m_pMat ditukar matrix kedua di sink (pos
// yang diteruskan tetap matrix pertama), 15
// float pos ditukar di sink (badan tidak
// membacanya lagi), 16 reentransi klaim yang
// sama di sink (bersarang melaporkan lagi karena
// bit4 luar belum dipasang, bersarang memasang
// 0x10, luar OR lagi). Coronas -- 21 indices
// ditukar 0 di LittleTest (Transform tetap,
// Indexed count muat-ulang 0), 22 vertices
// ditukar 99 di LittleTest (count Transform 99),
// 23 reentransi di LittleTest (bersarang flush
// penuh+reset, luar Transform/Indexed count
// muat-ulang 0), 24 indices ditukar 44 di
// Transform (count Indexed 44), 25 vertices
// ditukar 55 di Transform (reset menimpa), 31
// byte kepala TempVertexBuffer ditukar di
// Transform (hash berubah, badan tidak menulis
// buffer), 26 reentransi di Transform (bersarang
// penuh, luar Indexed count muat-ulang 0), 27
// kedua counter ditukar 55/66 di Indexed, 28
// reentransi di Indexed (bersarang penuh karena
// counter luar belum direset, luar End lalu
// reset), 29 kedua counter ditukar 77/88 di End,
// 30 reentransi di End (bersarang penuh, luar
// reset). Jadwal/reload lain tidak diskrip.
// Yang ditolak gelombang ini:
// OALSource::SetZero 108 (direct bl SetData
// 0x33A47C se-TU sesudah malloc/memset PLT --
// direct-bl tidak diklaim; kandidat blanket
// wave164, kini ditolak per simbol) +
// OALSource::SetVolume 108 (direct bl
// ObtainSource 0x33A378 se-TU sebelum exp2f PLT
// + alSourcef tail PLT -- direct-bl tidak
// diklaim; kandidat blanket wave164, kini
// ditolak per simbol), TextureDatabaseRuntime::
// FullyLoad 164 + CAEAudioHardware::Service 172
// (direct-bl, ditolak per simbol wave161, tetap
// tanpa alasan baru), CWorld::SetWorldOnFire 140
// (ditolak wave159), CGlass::WindowRespondsTo
// Explosion 144 (tail direct, ditolak wave157),
// RenderQueue::Initialize 144 (ditolak wave156),
// Pump_SwapBuffers 88 + SetupRoadsignAtomic 84
// (ditolak wave154), CdStreamOpen 148 (mahal
// loop/OOB) / CdStreamRemoveImages 172 /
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
// hindari wave39-164 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL selain OALSource::Update wave163
// -- SetZero/SetVolume kini ditolak per simbol
// direct-bl di atas, NvAPKInit/Size/Close, RQ
// draw/texture-target-shader/rqInit/SwapBuffers/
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
// Polys/RenderReflectionPolys wave164 + Window
// RespondsToSoftCollision ini, im3dpipe,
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
// Projectile/Coronas selain RenderOutGeometry
// BufferForReflections ini/InteriorOffice,
// Main/Entity selain RenderEffects wave157 +
// utilitas bebas + ProcessPedsAfterPreRender
// wave154/Renderer/World, Roadsign selain
// Initialise wave155/MobileMenu, nested Init/Fx
// Init, loader Init_overlay, sisa besar CObject/
// CCarCtrl/CCamera/CCam/CVehicleModelInfo/Models/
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
// daun ini, CUserDisplay::Process, CTempCol
// Models::Shutdown, HandleSwimWake, FlowScreen::
// OnBack, CFileMgr::CloseFile gate, CAEStatic
// Channel::SetAudioBuffer, IsOnScreen, CGrass
// Renderer::FlushTriPlantBuffer gate, DrawTri
// Plants, ES2BindActiveTextures, customCar
// PipelineSetupAtomicCB, IdleThread/Render_
// BeforeClouds, RxHeapGetGlobalHeap, RwRaster
// SetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable* selain Plugin
// Attach wave158 + Destructor wave160, HasLoad
// Task/AddLoaderTask, RenderStuffInBuffer/CPlane
// Trails::Render, CSkidmarks::Shutdown, Surface
// Infos_c::Init, Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-164 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.299
// ala wave92/111/114/117-165; OALSource::SetZero
// 108 + SetVolume 108 tetap ditolak direct-bl per
// simbol gelombang ini tanpa alasan baru,
// TextureDatabaseRuntime::FullyLoad 164 +
// CAEAudioHardware::Service 172 tetap ditolak
// direct-bl per simbol wave161 tanpa alasan baru,
// SetWorldOnFire 140 + WindowRespondsToExplosion
// 144 + RenderQueue::Initialize 144 +
// Pump_SwapBuffers 88 + SetupRoadsignAtomic 84
// tetap ditolak direct-bl/tail tanpa alasan baru,
// CdStreamOpen 148 tetap mahal loop/OOB,
// HDSkipInputData 16 tetap gate forwarding,
// SetRenderModeForShadowType 148 / SetTarget
// Coords 156 / ClumpAtomicGtaStreamRead 268 /
// LoadEventIndices 288 / WorldSectorRender 304
// tetap ditolak tanpa alasan baru, jpeg_fdct
// _float 444 + jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Kantong blanket
// berikut belum ditolak per simbol (alasan baru
// sah bila badan daun terbukti disasm, belum
// dinilai gelombang ini): CColStore::LoadCol 96 /
// LoadAllCollision 108, CStreaming::MakeSpaceFor
// 108, emu_ClearAltRenderTarget 108,
// RQ_Command_rqTargetDelete 112, CPlantMgr::
// _ColEntityCache_Add 112. Simbol besar berikut
// tetap keluarga hindari: CCamera::CamControl
// 13048, NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: entity null force > 50 (crash --
// tidak diskrip), isi seberang sink tidak
// diklaim (perekam menggantikannya; sink
// sungguhan dan hasil kembali preset yang
// diabaikan badan), sink memutasi slot GOT itu
// sendiri, slot GOT/global rev di DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit
// bila hilang), dynamic-init libdtrev dineuter
// infra, fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w165_glass_window_soft
//     _ZN6CGlass29WindowRespondsToSoftCollisionEP7CEntityf 0x6D1820
//   w165_coronas_render_out_reflections
//     _ZN8CCoronas37RenderOutGeometryBufferForReflectionsEv 0x6C6880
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

namespace wave165 {

constexpr size_t kEntSize = 0x1B0;
constexpr size_t kMatSize = 0x40;
constexpr size_t kVBufHead = 0x60;
constexpr size_t kIBufHead = 0x40;
enum Claim { kGlass = 0, kCoronas = 1 };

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

alignas(8) static unsigned char g_ent[2][kEntSize];
alignas(8) static unsigned char g_mat[2][2][kMatSize];
void* g_audio[2] = {nullptr, nullptr};
int32_t* g_verts[2] = {nullptr, nullptr};
int32_t* g_indices[2] = {nullptr, nullptr};
unsigned char* g_vbuf[2] = {nullptr, nullptr};
unsigned char* g_ibuf[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kGlass;
uint32_t g_forceBits = 0;
bool g_entNull = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int transformSel = 0; // -1 null, 0 sentinel, 1 small
};
Preset g_pre;
int g_reportCount = 0, g_littleCount = 0,
    g_transformCount = 0, g_indexedCount = 0,
    g_endCount = 0;

void setPtrAt(unsigned char* base, size_t off, void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
void* ptrAt(const unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
uint32_t u32At(const unsigned char* base, size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
uint64_t u64At(const unsigned char* base, size_t off) {
    uint64_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
void setU64At(unsigned char* base, size_t off, uint64_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    fillPattern(g_ent[side], kEntSize, 51);
    for (int i = 0; i < 2; ++i)
        fillPattern(g_mat[side][i], kMatSize, 53 + i);
    // Pos sederhana entity+8 dan pos matrix+0x30:
    // bit float persis, berbeda antar sumber.
    setU32At(g_ent[side], 0x08, 0x3F800000u);  // 1.0f
    setU32At(g_ent[side], 0x0C, 0xC0000000u);  // -2.0f
    setU32At(g_ent[side], 0x10, 0x40400000u);  // 3.0f
    setU32At(g_mat[side][0], 0x30, 0x40800000u); // 4.0f
    setU32At(g_mat[side][0], 0x34, 0xC0A00000u); // -5.0f
    setU32At(g_mat[side][0], 0x38, 0x40C00000u); // 6.0f
    setU32At(g_mat[side][1], 0x30, 0x40E00000u); // 7.0f
    setU32At(g_mat[side][1], 0x34, 0xC1000000u); // -8.0f
    setU32At(g_mat[side][1], 0x38, 0x41100000u); // 9.0f
    setPtrAt(g_ent[side], 0x18, g_mat[side][0]);
    setU64At(g_ent[side], 0x28, 0xA5A5A5A5A5A5A5A5ull); // bit0=1
    setU32At(g_ent[side], 0x1A4, 0x12345620u); // bit4=0
    if (g_vbuf[side]) fillPattern(g_vbuf[side], kVBufHead, 57);
    if (g_ibuf[side]) fillPattern(g_ibuf[side], kIBufHead, 59);
    if (g_verts[side]) *g_verts[side] = 7;
    if (g_indices[side]) *g_indices[side] = 6;
    g_forceBits = 0x42480004u; // 50.000004f, tepat di atas 50
    g_entNull = false;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (v == 1) return "ONE";
    if (p == g_audio[g_side]) return "AUDIO";
    if (p == g_ent[g_side]) return "ENT";
    if (p == g_ent[g_side] + 8) return "ENT_POS";
    for (int i = 0; i < 2; ++i) {
        if (p == g_mat[g_side][i])
            return "MAT" + num(i);
        if (p == g_mat[g_side][i] + 0x30)
            return "MAT" + num(i) + "_POS";
    }
    if (g_vbuf[g_side] && p == g_vbuf[g_side]) return "VBUF";
    if (g_ibuf[g_side] && p == g_ibuf[g_side]) return "IBUF";
    return "asing";
}
std::string posBits(const void* p) {
    if (!p) return "null";
    const auto* b = reinterpret_cast<const unsigned char*>(p);
    return hex32(u32At(b, 0)) + "/" + hex32(u32At(b, 4)) +
           "/" + hex32(u32At(b, 8));
}
std::string snap() {
    std::string s =
        "flags28=" + hex64(u64At(g_ent[g_side], 0x28)) +
        ",objFlags=" + hex32(u32At(g_ent[g_side], 0x1A4)) +
        ",mat=" + ptrTag(ptrAt(g_ent[g_side], 0x18)) +
        ",entPos=" + posBits(g_ent[g_side] + 8) +
        ",mat0Pos=" + posBits(g_mat[g_side][0] + 0x30) +
        ",mat1Pos=" + posBits(g_mat[g_side][1] + 0x30) +
        ",verts=" +
        num(g_verts[g_side] ? *g_verts[g_side] : -99999) +
        ",indices=" +
        num(g_indices[g_side] ? *g_indices[g_side] : -99999);
    // Hash fabrikasi utuh; slot m_pMat dinolkan di
    // salinan agar alamat per sisi tidak bocor.
    unsigned char entCopy[kEntSize];
    std::memcpy(entCopy, g_ent[g_side], kEntSize);
    setPtrAt(entCopy, 0x18, nullptr);
    s += ",entHash=" + hashBytes(entCopy, kEntSize) +
         ",matHash=" + hashBytes(g_mat[g_side][0], kMatSize) +
         "/" + hashBytes(g_mat[g_side][1], kMatSize) +
         ",vbufHash=" +
         (g_vbuf[g_side] ? hashBytes(g_vbuf[g_side], kVBufHead)
                         : std::string("?")) +
         ",ibufHash=" +
         (g_ibuf[g_side] ? hashBytes(g_ibuf[g_side], kIBufHead)
                         : std::string("?"));
    return s;
}
void dumpState() {
    out("state report=" + num(g_reportCount) +
        " little=" + num(g_littleCount) +
        " transform=" + num(g_transformCount) +
        " indexed=" + num(g_indexedCount) +
        " end=" + num(g_endCount) + " " + snap());
}
void invokeClaim() {
    g_inClaim = true;
    if (g_curClaim == kGlass) {
        using Fn = void (*)(void*, float);
        float force = 0.0f;
        std::memcpy(&force, &g_forceBits, sizeof force);
        reinterpret_cast<Fn>(g_claimFn[kGlass][g_side])(
            g_entNull ? nullptr
                      : reinterpret_cast<void*>(g_ent[g_side]),
            force);
    } else {
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kCoronas][g_side])();
    }
    g_inClaim = false;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-16 + 21-31. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama, dan selalu pada fabrikasi/counter
// klaim yang sedang jalan.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: setU32At(g_ent[g_side], 0x1A4, 0); break;
    case 12: setU32At(g_ent[g_side], 0x1A4, 0xFFFFFFEFu); break;
    case 13: setU64At(g_ent[g_side], 0x28, 0); break;
    case 14:
        setPtrAt(g_ent[g_side], 0x18, g_mat[g_side][1]);
        break;
    case 15: {
        unsigned char* pos =
            reinterpret_cast<unsigned char*>(
                ptrAt(g_ent[g_side], 0x18)) + 0x30;
        setU32At(pos, 0, 0x41200000u); // 10.0f
        break;
    }
    case 21: *g_indices[g_side] = 0; break;
    case 22: *g_verts[g_side] = 99; break;
    case 24: *g_indices[g_side] = 44; break;
    case 25: *g_verts[g_side] = 55; break;
    case 31: g_vbuf[g_side][0] ^= 0xFF; break;
    case 27:
        *g_verts[g_side] = 55;
        *g_indices[g_side] = 66;
        break;
    case 29:
        *g_verts[g_side] = 77;
        *g_indices[g_side] = 88;
        break;
    case 16: case 23: case 26: case 28: case 30: {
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

int rec_ReportGlassCollisionEvent(void* self, int event,
                                  void* pos) {
    if (!recActive()) return 0;
    ++g_reportCount;
    g_inRecorder = true;
    out("ReportGlassCollisionEvent[sink](self=" +
        ptrTag(self) + ",event=" + num(event) +
        ",pos=" + ptrTag(pos) + ",posBits=" + posBits(pos) +
        ",ret=1379," + snap() + ")");
    g_inRecorder = false;
    if (g_reportCount == 1)
        tryMutate({11, 12, 13, 14, 15, 16});
    return 1379;
}
int rec_LittleTest() {
    if (!recActive()) return 0;
    ++g_littleCount;
    g_inRecorder = true;
    out("LittleTest[sink](ret=1031," + snap() + ")");
    g_inRecorder = false;
    if (g_littleCount == 1) tryMutate({21, 22, 23});
    return 1031;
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
    if (g_transformCount == 1) tryMutate({24, 25, 26, 31});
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
    if (g_indexedCount == 1) tryMutate({27, 28});
    return 1193;
}
int rec_RwIm3DEnd() {
    if (!recActive()) return 0;
    ++g_endCount;
    g_inRecorder = true;
    out("RwIm3DEnd[sink](ret=1021," + snap() + ")");
    g_inRecorder = false;
    if (g_endCount == 1) tryMutate({29, 30});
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
        "_ZN6CGlass29WindowRespondsToSoftCollisionEP7CEntityf",
        "_ZN8CCoronas37RenderOutGeometryBufferForReflectionsEv"};
    const uintptr_t addr[2] = {0x6D1820u, 0x6C6880u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w165 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w165 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat ledger,
    // rev rev_<nama>; slot GOT data orig harus
    // menunjuk storage itu sebelum di-seed.
    // AudioEngine ditangani terpisah di bawah.
    struct G {
        const char* name;
        uintptr_t origAddr;
        uintptr_t gotSlot;
        void* dst[2];
    };
    G globals[4] = {
        {"TempBufferVerticesStored", 0xD206FCu, 0x851A20u, {}},
        {"TempBufferIndicesStored", 0xD206F8u, 0x84AA78u, {}},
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
    // AudioEngine: orig storage + slot GOT-nya;
    // rev dari slot GOT rev bernama AudioEngine /
    // rev_AudioEngine, wajib konsisten dan
    // menunjuk storage orig atau rev_AudioEngine.
    g_audio[0] = reinterpret_cast<void*>(base + 0xBB65F8u);
    if (*reinterpret_cast<void**>(base + 0x849F58) !=
        g_audio[0])
        ok = false;
    void* revAudioNamed = c.revNamedFn("rev_AudioEngine");
    g_audio[1] = nullptr;
    int audioSlots = 0;
    for (const char* n : {"AudioEngine", "rev_AudioEngine"}) {
        for (void** slot : findGotSlots(g_claimFn[0][1], n)) {
            ++audioSlots;
            if (!g_audio[1]) g_audio[1] = *slot;
            if (*slot != g_audio[1]) ok = false;
        }
    }
    if (audioSlots < 1 || !g_audio[1] ||
        (g_audio[1] != g_audio[0] &&
         g_audio[1] != revAudioNamed))
        ok = false;
    c.check(ok, "w165 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    g_verts[0] = (int32_t*)globals[0].dst[0];
    g_verts[1] = (int32_t*)globals[0].dst[1];
    g_indices[0] = (int32_t*)globals[1].dst[0];
    g_indices[1] = (int32_t*)globals[1].dst[1];
    g_vbuf[0] = (unsigned char*)globals[2].dst[0];
    g_vbuf[1] = (unsigned char*)globals[2].dst[1];
    g_ibuf[0] = (unsigned char*)globals[3].dst[0];
    g_ibuf[1] = (unsigned char*)globals[3].dst[1];
    // Slot GOT fungsi orig harus menunjuk target
    // ledger persis sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x8427D8) ==
             reinterpret_cast<void*>(base + 0x49B378) &&
         *reinterpret_cast<void**>(base + 0x8402F0) ==
             reinterpret_cast<void*>(base + 0x4E0224) &&
         *reinterpret_cast<void**>(base + 0x83D938) ==
             reinterpret_cast<void*>(base + 0x275D54) &&
         *reinterpret_cast<void**>(base + 0x844190) ==
             reinterpret_cast<void*>(base + 0x275E70) &&
         *reinterpret_cast<void**>(base + 0x83F6A0) ==
             reinterpret_cast<void*>(base + 0x275E20);
    c.check(ok, "w165 slot GOT fungsi orig target ledger");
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
    // Slot GOT AudioEngine orig menunjuk storage
    // orig; rev sudah diperiksa di atas.
    {
        int found = 0;
        for (const char* n : {"AudioEngine", "rev_AudioEngine"})
            for (void** slot : findGotSlots(g_claimFn[0][0], n)) {
                ++found;
                if (*slot != g_audio[0]) ok = false;
            }
        if (found < 1) ok = false;
    }
    c.check(ok, "w165 slot GOT data global kedua DSO");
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
    requireSink({"_ZN12CAudioEngine25ReportGlassCollisionEventEi"
                 "R7CVector"},
                reinterpret_cast<void*>(
                    &rec_ReportGlassCollisionEvent),
                "w165 slot GOT ReportGlassCollisionEvent");
    requireSink({"_Z10LittleTestv", "LittleTest"},
                reinterpret_cast<void*>(&rec_LittleTest),
                "w165 slot GOT LittleTest");
    // TU Coronas rev + orig nama mangled; nama
    // polos ikut dipatch bila ada slotnya di DSO
    // rev (TU lain), perekam bukan-klaim di luar
    // klaim.
    requireSink({"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11"
                 "RwMatrixTagj",
                 "RwIm3DTransform"},
                reinterpret_cast<void*>(&rec_RwIm3DTransform),
                "w165 slot GOT RwIm3DTransform");
    requireSink({"_Z28RwIm3DRenderIndexedPrimitive15"
                 "RwPrimitiveTypePti",
                 "RwIm3DRenderIndexedPrimitive"},
                reinterpret_cast<void*>(
                    &rec_RwIm3DRenderIndexedPrimitive),
                "w165 slot GOT RwIm3DRenderIndexedPrimitive");
    requireSink({"_Z9RwIm3DEndv", "RwIm3DEnd"},
                reinterpret_cast<void*>(&rec_RwIm3DEnd),
                "w165 slot GOT RwIm3DEnd");
    c.check(ok, "w165 GOT patch wave165");
    return ok;
}

struct SavedGlobals {
    int32_t counters[2][2];
    unsigned char vbuf[2][kVBufHead];
    unsigned char ibuf[2][kIBufHead];
    void save() {
        for (int side = 0; side < 2; ++side) {
            counters[side][0] = *g_verts[side];
            counters[side][1] = *g_indices[side];
            std::memcpy(vbuf[side], g_vbuf[side], kVBufHead);
            std::memcpy(ibuf[side], g_ibuf[side], kIBufHead);
        }
    }
    void restore() {
        for (int side = 0; side < 2; ++side) {
            *g_verts[side] = counters[side][0];
            *g_indices[side] = counters[side][1];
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
        g_reportCount = g_littleCount = g_transformCount =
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

void runGlass(dt::Ctx& c) {
    g_curClaim = kGlass;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int rp) {
        return "state report=" + num(rp) +
               " little=0 transform=0 indexed=0 end=0 ";
    };
    // Dasar force tepat di atas 50, matrix ada:
    // 1 sink AUDIO/123/MAT0_POS, objFlags OR 0x10;
    // panggilan kedua bit4 sudah terpasang, tanpa
    // sink.
    script(c,
           {"ReportGlassCollisionEvent[sink](self=AUDIO,"
            "event=123,pos=MAT0_POS,"
            "posBits=40800000/c0a00000/40c00000,",
            counts(1), "objFlags=12345630,", "mat=MAT0,"},
           {"asing"},
           "w165 glass dasar",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Matrix null: pos ENT_POS. Force +inf juga
    // melaporkan sesudah seed ulang.
    script(c,
           {"pos=ENT_POS,posBits=3f800000/c0000000/40400000,",
            "pos=MAT0_POS,", counts(2), "objFlags=12345630,"},
           {"asing"},
           "w165 glass pos sederhana + inf",
           [&](int side) {
               setPtrAt(g_ent[side], 0x18, nullptr);
               invoke(side);
               seedAll(side);
               g_forceBits = 0x7F800000u; // +inf
               invoke(side);
           });
    // Ambang: 50.0 persis / di bawah / NaN / -inf
    // tanpa sink dan tanpa perubahan, termasuk
    // entity null pada 50.0 + NaN (entity tidak
    // dibaca di jalur ini).
    script(c,
           {counts(0), "objFlags=12345620,"},
           {"[sink]"},
           "w165 glass ambang",
           [&](int side) {
               g_forceBits = 0x42480000u; // 50.0f
               invoke(side);
               g_forceBits = 0x4247FFFFu; // tepat di bawah
               invoke(side);
               g_forceBits = 0x7FC00000u; // NaN
               invoke(side);
               g_forceBits = 0xFF800000u; // -inf
               invoke(side);
               g_entNull = true;
               g_forceBits = 0x42480000u;
               invoke(side);
               g_forceBits = 0x7FC00000u;
               invoke(side);
           });
    // Gerbang bit: bUsesCollision 0 (bit lain
    // terpasang) dan bit4 terpasang (bit lain
    // bebas) sama-sama tanpa sink; bit0 saja +
    // objFlags 0xFFFFFFEF... bit4 terpasang tetap
    // gerbang, jadi pakai 0xFFFFFFEF ^ 0x10.
    script(c,
           {counts(1), "objFlags=ffffffff,"},
           {"asing"},
           "w165 glass gerbang bit",
           [&](int side) {
               setU64At(g_ent[side], 0x28,
                        0xA5A5A5A5A5A5A5A4ull); // bit0=0
               invoke(side);
               seedAll(side);
               setU32At(g_ent[side], 0x1A4, 0x12345630u);
               invoke(side);
               seedAll(side);
               setU64At(g_ent[side], 0x28, 1ull);
               setU32At(g_ent[side], 0x1A4, 0xFFFFFFEFu);
               invoke(side);
           });
    // Mutasi 11 objFlags di-nol-kan di sink: OR
    // sesudah sink tetap 0x10. Mutasi 12 objFlags
    // 0xFFFFFFEF di sink: hasil 0xFFFFFFFF (bukti
    // muat-ulang sesudah sink).
    script(c,
           {"mutasi(mode=11)", counts(1), "objFlags=00000010,"},
           {"asing"},
           "w165 glass mutasi 11",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=12)", counts(1), "objFlags=ffffffff,"},
           {"asing"},
           "w165 glass mutasi 12",
           [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13 kata +0x28 di-nol-kan di sink:
    // tanpa efek. Mutasi 14 m_pMat ditukar di
    // sink: pos tetap MAT0_POS, mat akhir MAT1.
    script(c,
           {"mutasi(mode=13)", counts(1),
            "flags28=0000000000000000,", "objFlags=12345630,"},
           {"asing"},
           "w165 glass mutasi 13",
           [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=14)", "pos=MAT0_POS,", counts(1),
            "mat=MAT1,"},
           {"pos=MAT1_POS"},
           "w165 glass mutasi 14",
           [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
    // Mutasi 15 float pos ditukar di sink: badan
    // tidak membacanya lagi, pos akhir berubah.
    script(c,
           {"mutasi(mode=15)",
            "posBits=40800000/c0a00000/40c00000,", counts(1),
            "mat0Pos=41200000/c0a00000/40c00000,"},
           {"asing"},
           "w165 glass mutasi 15",
           [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    // Reentransi di sink: bersarang melaporkan
    // lagi (bit4 luar belum dipasang), bersarang
    // memasang 0x10, luar OR lagi; total 2 sink.
    script(c,
           {"mutasi(mode=16)", "reentransi-selesai", counts(2),
            "objFlags=12345630,"},
           {"asing"},
           "w165 glass reentransi",
           [&](int side) {
               g_pre.mutateMode = 16;
               invoke(side);
           });
}

void runCoronas(dt::Ctx& c) {
    g_curClaim = kCoronas;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int li, int tr, int ix, int en) {
        return "state report=0 little=" + num(li) +
               " transform=" + num(tr) +
               " indexed=" + num(ix) + " end=" + num(en) + " ";
    };
    // Dasar verts 7 indices 6: LittleTest,
    // Transform VBUF count 7, Indexed 3/IBUF/6,
    // End, kedua counter 0; panggilan kedua
    // indices 0 tanpa sink.
    script(c,
           {"LittleTest[sink](",
            "RwIm3DTransform[sink](verts=VBUF,count=7,"
            "matrix=NULL,flags=1,ret=SENTINEL,",
            "RwIm3DRenderIndexedPrimitive[sink](type=3,"
            "indices=IBUF,count=6,",
            counts(1, 1, 1, 1), "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas dasar",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Kosong indices 0 verts 7: tanpa sink, verts
    // BERTAHAN 7.
    script(c,
           {counts(0, 0, 0, 0), "verts=7,indices=0,"},
           {"[sink]"},
           "w165 coronas kosong",
           [&](int side) {
               *g_indices[side] = 0;
               invoke(side);
           });
    // Indices negatif flush: count Indexed persis
    // negatif; verts negatif count uint32 persis.
    script(c,
           {"RwIm3DTransform[sink](verts=VBUF,"
            "count=4294967292,",
            "indices=IBUF,count=-6,", counts(1, 1, 1, 1),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas negatif",
           [&](int side) {
               *g_verts[side] = -4;
               *g_indices[side] = -6;
               invoke(side);
           });
    // Transform null: LittleTest+Transform saja,
    // reset. Hasil kecil 1: gambar lanjut.
    script(c,
           {"ret=NULL,", "ret=ONE,", counts(2, 2, 1, 1),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas transform hasil",
           [&](int side) {
               g_pre.transformSel = -1;
               invoke(side);
               seedAll(side);
               g_pre.transformSel = 1;
               invoke(side);
           });
    // Verts 0 / INT_MAX / INT_MIN diteruskan
    // persis sebagai uint32; indices INT_MAX
    // persis.
    script(c,
           {"RwIm3DTransform[sink](verts=VBUF,count=0,",
            "count=2147483647,", "count=2147483648,",
            "indices=IBUF,count=2147483647,",
            counts(3, 3, 3, 3), "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas counter varian",
           [&](int side) {
               *g_verts[side] = 0;
               invoke(side);
               seedAll(side);
               *g_verts[side] = 2147483647;
               *g_indices[side] = 2147483647;
               invoke(side);
               seedAll(side);
               *g_verts[side] = -2147483647 - 1;
               invoke(side);
           });
    // Mutasi 21 indices 0 di LittleTest:
    // Transform tetap, Indexed count muat-ulang
    // 0. Mutasi 22 verts 99 di LittleTest.
    script(c,
           {"mutasi(mode=21)", "indices=IBUF,count=0,",
            counts(1, 1, 1, 1), "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas mutasi 21",
           [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=22)",
            "RwIm3DTransform[sink](verts=VBUF,count=99,",
            counts(1, 1, 1, 1), "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas mutasi 22",
           [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    // Mutasi 24 indices 44 di Transform, 25 verts
    // 55 di Transform (reset menimpa), 31 byte
    // kepala VBUF ditukar di Transform.
    script(c,
           {"mutasi(mode=24)", "indices=IBUF,count=44,",
            counts(1, 1, 1, 1), "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas mutasi 24",
           [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=25)", counts(1, 1, 1, 1),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas mutasi 25",
           [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=31)", counts(1, 1, 1, 1),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas mutasi 31",
           [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side);
           });
    // Mutasi 27 counter 55/66 di Indexed, 29
    // counter 77/88 di End: reset menimpa.
    script(c,
           {"mutasi(mode=27)", counts(1, 1, 1, 1),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas mutasi 27",
           [&](int side) {
               g_pre.mutateMode = 27;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=29)", counts(1, 1, 1, 1),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas mutasi 29",
           [&](int side) {
               g_pre.mutateMode = 29;
               invoke(side);
           });
    // Reentransi di LittleTest: bersarang flush
    // penuh+reset, luar Transform/Indexed count
    // muat-ulang 0.
    script(c,
           {"mutasi(mode=23)", "reentransi-selesai",
            "RwIm3DTransform[sink](verts=VBUF,count=0,",
            "indices=IBUF,count=0,", counts(2, 2, 2, 2),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas reentransi little",
           [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
    // Reentransi di Transform: bersarang penuh,
    // luar Indexed count muat-ulang 0.
    script(c,
           {"mutasi(mode=26)", "reentransi-selesai",
            "indices=IBUF,count=0,", counts(2, 2, 2, 2),
            "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas reentransi transform",
           [&](int side) {
               g_pre.mutateMode = 26;
               invoke(side);
           });
    // Reentransi di Indexed / di End: bersarang
    // penuh (counter luar belum direset), luar
    // End/reset.
    script(c,
           {"mutasi(mode=28)", "reentransi-selesai",
            counts(2, 2, 2, 2), "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas reentransi indexed",
           [&](int side) {
               g_pre.mutateMode = 28;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=30)", "reentransi-selesai",
            counts(2, 2, 2, 2), "verts=0,indices=0,"},
           {"asing"},
           "w165 coronas reentransi end",
           [&](int side) {
               g_pre.mutateMode = 30;
               invoke(side);
           });
}

} // namespace wave165

// ------------------------------------------------------------- case
DT_TEST(wave165, w165_glass_window_soft,
        "_ZN6CGlass29WindowRespondsToSoftCollisionEP7CEntityf") {
    using namespace wave165;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runGlass(c);
    saved.restore();
}

DT_TEST(wave165, w165_coronas_render_out_reflections,
        "_ZN8CCoronas37RenderOutGeometryBufferForReflectionsEv") {
    using namespace wave165;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runCoronas(c);
    saved.restore();
}
