// Differential A/B wave 167: audit ulang sisa
// sesudah wave166 menilai ulang kantong
// blanket-label (preseden wave140-166) dan
// jujur -- emu_ClearAltRenderTarget(float,
// float, float) (108, TU asal
// RWMBR/SDK/gl2toes2/EmuRenderTarget.cpp, rev
// source/game/Renderer/EmuRenderTarget.cpp) +
// RQ_Command_rqTargetDelete(char*&) (112, TU
// asal RWMBR/SDK/rq/es2/RQES2Texture.cpp, rev
// source/game/Renderer/RQES2Texture.cpp) = 2
// simbol, 220 byte, 2 badan, 2 case. HEAD
// 02ede64 (wave166), verified 12.636/18.265
// (69,18%), cases 15.367, ADB offline saat
// ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.297 baris / 1.273 nama
// unik / 886.052 byte, semuanya `reversed`;
// sesudah file ini 1.295 / 1.271 / 885.832,
// cases 15.367 -> 15.369. Rekonsiliasi: klaim
// DT_TEST menutup 16.968 baris (12.636 verified
// + 4.332 reversed menunggu lulus perangkat);
// sesudah file ini 16.970 (12.636 + 4.334).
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
// blanket EmuRenderTarget/RQES2Texture di daftar
// hindari wave39-166; keduanya hanya kandidat
// wave166, tidak pernah ditolak per simbol
// direct-bl/gate): kedua badan adalah daun
// render-target, bukan orkestrasi keluarga itu.
// emu_ClearAltRenderTarget: tepat 2 sink PLT
// berurutan Select(backTarget, 1) lalu
// Clear(1, {r,g,b,1.0f} di stack, 0.0f, 0);
// backTarget dimuat sekali sebelum Select dan
// tidak dibaca ulang, target tidak dideref
// badan ini, warna dibangun dari register
// tersimpan sesudah Select. backTarget null
// tetap diteruskan apa adanya ke Select.
// RQ_Command_rqTargetDelete: target = qword di
// cursor, cursor += 8 SEBELUM sink mana pun,
// tex = target[0x00]; tex non-null -> tepat 1
// panggilan virtual vtable tex slot +8
// (deleting dtor, callback literal fabrikasi
// vtable per sisi), lalu tepat 3 sink PLT
// glDeleteFramebuffers(1, &target[0x20]),
// glDeleteRenderbuffers(1, &target[0x18]),
// glDeleteRenderbuffers(1, &target[0x1C]) --
// nilai buffer dibaca perekam di sink, bukan
// badan -- lalu tail PLT operator delete
// (target). Seluruh kedua badan teramati persis
// di perekam GOT kedua DSO + global backTarget
// di-seed in-place per sisi + fabrikasi target/
// tex/vtable/payload per sisi (2 target + 2 tex
// + 2 payload per sisi untuk mutasi tukar dan
// reentransi). Isi seberang sink (Select/Clear/
// deleting dtor tex/glDelete*/operator delete
// sungguhan, termasuk pembebasan memori yang
// perekam operator delete sengaja tidak lakukan
// atas fabrikasi statis) tidak diklaim.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix gelombang ini (TERAMATI disasm/dynsym/
// relokasi libGTASA.so ab39a4ce di samptest,
// alamat+ukuran sama ledger; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini
// + kompilasi NDK clang -O2 -fPIC TU rev
// EmuRenderTarget.cpp/RQES2Texture.cpp): orig
// emu_ClearAltRenderTarget 0x24ED30: x8=[GOT
// 0x84D998 -> backTarget 0x891018], x0=[x8],
// w1=1, bl PLT Select (JUMP_SLOT 0x843868 ->
// 0x266024); warna stack {s10=r,s9=g,s8=b,
// 0x3F800000}, w0=1, x1=sp, s0=0, w2=0, bl PLT
// Clear (JUMP_SLOT 0x845178 -> 0x269840). Rev
// badan 0x6C byte urutan/argumen sama persis.
// Orig rqTargetDelete 0x266744: x8=[x0],
// x19=[x8],x8+=8, [x0]=x8; x0=[x19] tex, cbz
// lewati; x8=[[x0]+8], blr x8; x1=x19+0x20
// w0=1 bl PLT glDeleteFramebuffers (JUMP_SLOT
// 0x83EBD8, UND), x1=x19+0x18 lalu +0x1C w0=1
// bl PLT glDeleteRenderbuffers (JUMP_SLOT
// 0x846F30, UND); cbz x19 ret, selain itu tail
// b PLT operator delete _ZdlPv (JUMP_SLOT
// 0x841580, UND). Rev badan 0x60 byte urutan
// sink/offset sama; satu beda jadwal: rev
// membuang cbz x19 + ret karena target sudah
// dideref di [x19] sebelumnya -- target null
// crash di muat tex yang sama di kedua sisi
// sebelum sink mana pun (tidak diskrip), jadi
// cek mati itu tidak teramati beda pada domain
// fabrikasi. Sink GOT diganti perekam kedua
// DSO (rev dicoba nama rev_ + nama polos/
// mangled, semua slot bernama itu dipatch dan
// dipulihkan sesudah case; kode lain pemakai
// slot tidak jalan selama case kecuali kode
// test sendiri yang berbagi slot rev --
// perekam bukan-klaim di luar klaim; setup
// gagal eksplisit bila slot/global rev hilang,
// slot GOT data/fungsi orig tidak menunjuk
// target ledger, slot polos backTarget di DSO
// rev menunjuk storage selain rev, slot UND
// orig null, atau fn orig bukan base+alamat
// ledger persis). Global orig di-seed in-place
// base+0x891018, bukan slotnya yang dipatch;
// rev via revNamedFn rev_backTarget; nilai
// global kedua sisi disimpan dan dipulihkan
// utuh sesudah case. Asimetri dinyatakan:
// alamat storage global, fabrikasi, vtable,
// dan warna stack berbeda antar sisi secara
// inheren, perekam hanya mencatat tag
// fabrikasi + bit/isi/hash ternormalisasi
// persis (field pointer dinormalisasi sebelum
// hash). Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode pertama, pada fabrikasi klaim yang sedang
// jalan; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): emu -- 11 backTarget
// ditukar target kedua di Select (Clear tetap,
// global akhir target kedua), 12 byte fabrikasi
// target ditukar di Select (badan tidak
// menderefnya), 13 reentransi klaim yang sama
// rgb lain di Select, 14 warna stack ditukar di
// Clear (tidak dibaca sesudahnya), 15
// backTarget dinullkan di Clear, 16 reentransi
// rgb lain di Clear, 17 backTarget dinullkan di
// Select. rqTargetDelete -- 21 nilai
// frame/color/depth ditukar di deleting dtor
// tex (glDelete membaca nilai baru), 22 ptr tex
// target ditukar tex kedua di dtor (dtor tetap
// sekali tex pertama), 23 cursor payload
// digeser +24 di dtor (badan tidak membacanya
// ulang), 24 nilai color/depth ditukar di
// glDeleteFramebuffers (renderbuffer membaca
// nilai baru), 25 nilai depth ditukar di
// glDeleteRenderbuffers pertama (kedua membaca
// nilai baru), 26 reentransi target/tex/payload
// kedua di dtor, 27 reentransi di
// glDeleteFramebuffers, 28 reentransi di
// operator delete (tail), 29 qword+byte payload
// ditukar di dtor (target sudah dimuat), 30 ptr
// tex target ditukar di glDeleteFramebuffers
// (tidak dibaca ulang). Jadwal/reload lain
// tidak diskrip.
// Yang ditolak gelombang ini:
// CStreaming::MakeSpaceFor 108 +
// CPlantMgr::_ColEntityCache_Add 112 (direct-bl,
// ditolak per simbol wave166, tetap tanpa
// alasan baru), OALSource::SetZero 108 +
// SetVolume 108 (direct-bl, ditolak per simbol
// wave165, tetap tanpa alasan baru),
// TextureDatabaseRuntime::FullyLoad 164 +
// CAEAudioHardware::Service 172 (direct-bl,
// ditolak wave161), CWorld::SetWorldOnFire 140
// (wave159), CGlass::WindowRespondsToExplosion
// 144 (tail direct, wave157), RenderQueue::
// Initialize 144 (wave156), Pump_SwapBuffers 88
// + SetupRoadsignAtomic 84 (wave154),
// CdStreamOpen 148 (mahal loop/OOB) /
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
// Read 268 (wave145), CDecisionMakerTypes::
// LoadEventIndices 288 / WorldSectorRender 304
// (wave144), HeapFreeBlocksNewEntry 220,
// MOB_ConfigValueStr_KeyStr 200,
// CreateCarColourTexture 248, saudara
// SetCustomCarPlateCB 56 + AfterUpgradeCB 52
// (wave127), CObject::CObject C1/C2 64, CHud::
// Initialise 244 / RenderEffects 236 /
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
// hindari wave39-166 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL selain OALSource::Update wave163,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers/Initialize selain
// badan daun rqShutdown wave151 + Kill wave155,
// CdStream selain Sync wave156/CStreaming
// sebagai klaim -- MakeSpaceFor tetap ditolak
// per simbol direct-bl di atas,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader selain badan daun emu_ClearAltRender
// Target ini + kandidat emu_BindAltRenderTarget/
// emu_ShutdownAltRenderTarget di bawah, Interior
// Shop/BreakObject selain BreakablePluginAttach
// wave158 + Destructor wave160/clouds/fluff
// selain badan daun Shutdown wave152, Rs*/
// skeleton, baintogl/basprigl, RQES2Texture/
// Shader selain badan daun rqTargetDelete ini +
// kandidat rqTargetSelect/rqTargetScissor di
// bawah, CGlass/C3dMarkers/CMirrors selain badan
// daun wave152/161/164/165, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding
// gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects selain badan daun
// Close wave151 -- _ColEntityCache_Add tetap
// ditolak per simbol direct-bl di atas,
// WaterLevel selain badan daun wave160-162,
// CFileLoader, CAEAudioHardware selain
// PauseAllSounds wave154, p2core selain
// _rxPipelineClose wave163, MP3Bank, AEStream
// selain Pause wave159, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150 + badan daun
// wave166, Shopping, D0 deleting-dtor, CRope/
// CRopes selain Remove wave157, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo
// selain badan daun wave150-153/156, Fire selain
// CreateFxSysForStrength wave159/Projectile/
// Coronas selain badan daun wave165/
// InteriorOffice, Main/Entity selain
// RenderEffects wave157 + utilitas bebas +
// ProcessPedsAfterPreRender wave154/Renderer/
// World, Roadsign selain Initialise wave155/
// MobileMenu, nested Init/FxInit, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/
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
// daun wave165, CUserDisplay::Process,
// CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/Invalidate
// RState, PerformanceWarning, Breakable* selain
// PluginAttach wave158 + Destructor wave160,
// HasLoadTask/AddLoaderTask, RenderStuffInBuffer/
// CPlaneTrails::Render, CSkidmarks::Shutdown,
// SurfaceInfos_c::Init, Fx_c::Init,
// GetModelFromName, CCollisionPlugin::
// SetModelInfo, CCustomBuildingRenderer gate,
// emu_Shutdown, RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-166 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.295
// ala wave92/111/114/117-167; CStreaming::
// MakeSpaceFor 108 + CPlantMgr::
// _ColEntityCache_Add 112 tetap ditolak
// direct-bl per simbol wave166 tanpa alasan
// baru, OALSource::SetZero 108 + SetVolume 108
// tetap ditolak direct-bl per simbol wave165
// tanpa alasan baru, TextureDatabaseRuntime::
// FullyLoad 164 + CAEAudioHardware::Service 172
// tetap ditolak direct-bl per simbol wave161
// tanpa alasan baru, SetWorldOnFire 140 +
// WindowRespondsToExplosion 144 + RenderQueue::
// Initialize 144 + Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 tetap ditolak
// direct-bl/tail tanpa alasan baru, CdStreamOpen
// 148 tetap mahal loop/OOB, HDSkipInputData 16
// tetap gate forwarding, SetRenderModeFor
// ShadowType 148 / SetTargetCoords 156 /
// ClumpAtomicGtaStreamRead 268 / LoadEvent
// Indices 288 / WorldSectorRender 304 tetap
// ditolak tanpa alasan baru, jpeg_fdct_float 444
// + jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Kantong blanket
// berikut belum ditolak per simbol (alasan baru
// sah bila badan daun terbukti disasm, belum
// dinilai gelombang ini): emu_BindAltRender
// Target 116, RQ_Command_rqTargetSelect 168,
// emu_ShutdownAltRenderTarget 168, RQ_Command_
// rqTargetScissor 176. Simbol besar berikut
// tetap keluarga hindari: CCamera::CamControl
// 13048, NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: target null di rqTargetDelete
// (crash muat tex sebelum sink, cek cbz mati
// orig tidak diskrip), cursor payload null/
// qword target asing (deref crash/OOB -- hanya
// fabrikasi dalam guard yang diskrip), tex
// dengan vtable asing (blr slot +8 apa adanya),
// isi seberang sink tidak diklaim (perekam
// menggantikannya; sink sungguhan termasuk
// pembebasan operator delete/deleting dtor),
// sink memutasi slot GOT itu sendiri, slot
// GOT/global rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w167_emu_clear_alt_render_target
//     _Z24emu_ClearAltRenderTargetfff 0x24ED30
//   w167_rq_target_delete
//     _Z25RQ_Command_rqTargetDeleteRPc 0x266744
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

namespace wave167 {

constexpr size_t kTgtSize = 0x40;
constexpr size_t kRqSize = 0x28;
constexpr size_t kTexSize = 0x30;
constexpr size_t kPaySize = 64;
enum Claim { kEmu = 0, kRq = 1 };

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

alignas(8) static unsigned char g_tgt[2][2][kTgtSize];
alignas(8) static unsigned char g_rq[2][2][kRqSize];
alignas(8) static unsigned char g_tex[2][2][kTexSize];
alignas(8) static unsigned char g_pay[2][2][kPaySize];
void** g_backGlobal[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kEmu;
uint32_t g_rgbBits[3] = {0, 0, 0};
int g_curRq = 0;
int g_curPay = 0;
int g_paySlotOff = 0;
char** g_cursorSlot = nullptr;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_selectCount = 0, g_clearCount = 0, g_dtorCount = 0,
    g_fbCount = 0, g_rbCount = 0, g_opDelCount = 0;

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
void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void rec_TexDtor(void* tex);
void rec_VtableSlot0(void*) {
    if (g_inClaim && !g_inRecorder) {
        g_inRecorder = true;
        out("vtable-slot0-terpanggil");
        g_inRecorder = false;
    }
}
void* g_vtable[2] = {
    reinterpret_cast<void*>(&rec_VtableSlot0),
    reinterpret_cast<void*>(&rec_TexDtor)};

void seedAll(int side) {
    for (int i = 0; i < 2; ++i) {
        fillPattern(g_tgt[side][i], kTgtSize, 71 + i);
        fillPattern(g_rq[side][i], kRqSize, 73 + i);
        fillPattern(g_tex[side][i], kTexSize, 79 + i);
        fillPattern(g_pay[side][i], kPaySize, 83 + i);
        setPtrAt(g_tex[side][i], 0x00, g_vtable);
        setPtrAt(g_rq[side][i], 0x00, g_tex[side][i]);
        setPtrAt(g_rq[side][i], 0x10, nullptr);
        setU32At(g_rq[side][i], 0x18, 0x22222222u + i);
        setU32At(g_rq[side][i], 0x1C, 0x33333333u + i);
        setU32At(g_rq[side][i], 0x20, 0x11111111u + i);
        setPtrAt(g_pay[side][i], 0x00, g_rq[side][i]);
    }
    if (g_backGlobal[side])
        *g_backGlobal[side] = g_tgt[side][0];
    g_rgbBits[0] = 0x3E800000u;
    g_rgbBits[1] = 0x3F000000u;
    g_rgbBits[2] = 0x3F400000u;
    g_curRq = 0;
    g_curPay = 0;
    g_paySlotOff = 0;
    g_cursorSlot = nullptr;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < 2; ++i) {
        if (q == g_tgt[g_side][i]) return "TGT" + num(i);
        if (q == g_rq[g_side][i]) return "RQT" + num(i);
        if (q == g_tex[g_side][i]) return "TEX" + num(i);
        if (q > g_rq[g_side][i] &&
            q < g_rq[g_side][i] + kRqSize) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "RQT%d+0x%zx", i,
                          (size_t)(q - g_rq[g_side][i]));
            return buf;
        }
        if (q >= g_pay[g_side][i] &&
            q < g_pay[g_side][i] + kPaySize) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "PAY%d+%zd", i,
                          (ptrdiff_t)(q - g_pay[g_side][i]));
            return buf;
        }
    }
    return "asing";
}
std::string payHash(int pay) {
    // Qword target di slot ternormalisasi keluar
    // hash (alamat fabrikasi beda antar sisi);
    // tag-nya dicatat terpisah di snap.
    std::string a = hashBytes(g_pay[g_side][pay],
                              (size_t)g_paySlotOff);
    std::string b = hashBytes(
        g_pay[g_side][pay] + g_paySlotOff + 8,
        kPaySize - (size_t)g_paySlotOff - 8);
    return a + "/" + b;
}
std::string snap() {
    std::string s =
        "global=" +
        ptrTag(g_backGlobal[g_side] ? *g_backGlobal[g_side]
                                    : nullptr);
    for (int i = 0; i < 2; ++i) {
        s += ",tgtHash" + num(i) + "=" +
             hashBytes(g_tgt[g_side][i], kTgtSize) +
             ",rqt" + num(i) + ".tex=" +
             ptrTag(ptrAt(g_rq[g_side][i], 0x00)) +
             ",rqt" + num(i) + ".color=" +
             hex32(u32At(g_rq[g_side][i], 0x18)) +
             ",rqt" + num(i) + ".depth=" +
             hex32(u32At(g_rq[g_side][i], 0x1C)) +
             ",rqt" + num(i) + ".frame=" +
             hex32(u32At(g_rq[g_side][i], 0x20)) +
             ",rqtTailHash" + num(i) + "=" +
             hashBytes(g_rq[g_side][i] + 0x08, 0x10) + "/" +
             hashBytes(g_rq[g_side][i] + 0x24, 0x04) +
             ",texHash" + num(i) + "=" +
             hashBytes(g_tex[g_side][i] + 0x08,
                       kTexSize - 0x08);
    }
    s += ",paySlot=" +
         ptrTag(ptrAt(g_pay[g_side][g_curPay],
                      (size_t)g_paySlotOff)) +
         ",payHash=" + payHash(g_curPay) + ",cursor=" +
         (g_cursorSlot && *g_cursorSlot
              ? ptrTag(*g_cursorSlot)
              : std::string("none"));
    return s;
}
void dumpState() {
    out("state select=" + num(g_selectCount) +
        " clear=" + num(g_clearCount) +
        " dtor=" + num(g_dtorCount) +
        " fb=" + num(g_fbCount) + " rb=" + num(g_rbCount) +
        " opdel=" + num(g_opDelCount) + " " + snap());
}
void invokeClaim() {
    // Perbaikan wave169: flag disimpan/dipulihkan
    // (seperti wave168) -- sebelumnya invokeClaim
    // mengosongkan g_inClaim tanpa simpan/pulih,
    // sehingga sink luar sesudah reentransi mode
    // 13/26/27 tidak terekam dan model-check
    // counts(2,2)/counts(2,2,4,2) gagal di
    // perangkat walau log kedua sisi sama.
    bool saved = g_inClaim;
    g_inClaim = true;
    if (g_curClaim == kEmu) {
        using Fn = void (*)(float, float, float);
        float rgb[3];
        std::memcpy(rgb, g_rgbBits, sizeof rgb);
        reinterpret_cast<Fn>(g_claimFn[kEmu][g_side])(
            rgb[0], rgb[1], rgb[2]);
    } else {
        using Fn = void (*)(char*&);
        reinterpret_cast<Fn>(g_claimFn[kRq][g_side])(
            *g_cursorSlot);
    }
    g_inClaim = saved;
}
void invokeRq(int pay, int slotOff) {
    char* cursor = reinterpret_cast<char*>(g_pay[g_side][pay]) +
                   slotOff;
    char** savedSlot = g_cursorSlot;
    int savedPay = g_curPay, savedOff = g_paySlotOff,
        savedRq = g_curRq;
    g_cursorSlot = &cursor;
    g_curPay = pay;
    g_paySlotOff = slotOff;
    g_curRq = pay;
    invokeClaim();
    dumpState();
    g_cursorSlot = savedSlot;
    g_curPay = savedPay;
    g_paySlotOff = savedOff;
    g_curRq = savedRq;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-17 + 21-30. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama, dan selalu pada fabrikasi klaim yang
// sedang jalan.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11:
        *g_backGlobal[g_side] = g_tgt[g_side][1];
        break;
    case 12: g_tgt[g_side][0][0x10] ^= 0xFF; break;
    case 15:
    case 17: *g_backGlobal[g_side] = nullptr; break;
    case 21:
        setU32At(g_rq[g_side][g_curRq], 0x20, 0x44444444u);
        setU32At(g_rq[g_side][g_curRq], 0x18, 0x55555555u);
        setU32At(g_rq[g_side][g_curRq], 0x1C, 0x66666666u);
        break;
    case 22:
    case 30:
        setPtrAt(g_rq[g_side][g_curRq], 0x00,
                 g_tex[g_side][1 - g_curRq]);
        break;
    case 23: *g_cursorSlot += 24; break;
    case 24:
        setU32At(g_rq[g_side][g_curRq], 0x18, 0x77777777u);
        setU32At(g_rq[g_side][g_curRq], 0x1C, 0x11112222u);
        break;
    case 25:
        setU32At(g_rq[g_side][g_curRq], 0x1C, 0x33334444u);
        break;
    case 29:
        setPtrAt(g_pay[g_side][g_curPay],
                 (size_t)g_paySlotOff, g_rq[g_side][1]);
        g_pay[g_side][g_curPay][40] ^= 0xFF;
        break;
    case 13:
    case 16: {
        uint32_t saved[3];
        std::memcpy(saved, g_rgbBits, sizeof saved);
        g_rgbBits[0] = 0x3F800000u;
        g_rgbBits[1] = 0xBF800000u;
        g_rgbBits[2] = 0x00000000u;
        invokeClaim();
        std::memcpy(g_rgbBits, saved, sizeof saved);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 26:
    case 27:
    case 28: {
        invokeRq(1, 0);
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

void rec_Select(void* target, int force) {
    if (!recActive()) return;
    ++g_selectCount;
    g_inRecorder = true;
    out("Select[sink](target=" + ptrTag(target) +
        ",force=" + num(force) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_selectCount == 1) tryMutate({11, 12, 13, 17});
}
void rec_Clear(uint32_t flags, float* color, float depth,
               int stencil) {
    if (!recActive()) return;
    ++g_clearCount;
    uint32_t bits[5] = {0, 0, 0, 0, 0};
    if (color) std::memcpy(bits, color, 16);
    std::memcpy(&bits[4], &depth, 4);
    g_inRecorder = true;
    out("Clear[sink](flags=" + num(flags) + ",color=" +
        (color ? hex32(bits[0]) + "/" + hex32(bits[1]) +
                     "/" + hex32(bits[2]) + "/" +
                     hex32(bits[3])
               : std::string("NULL")) +
        ",depth=" + hex32(bits[4]) +
        ",stencil=" + num(stencil) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_clearCount == 1 && g_pre.mutateMode == 14 &&
        !g_pre.mutated && color) {
        // Warna stack ditukar di sink: badan tidak
        // membacanya sesudah Clear kembali.
        g_pre.mutated = true;
        g_inRecorder = true;
        out("mutasi(mode=14)");
        g_inRecorder = false;
        uint32_t swapped[4] = {0xDEADBEEFu, 0x01020304u,
                               0x7FC00001u, 0x00000000u};
        std::memcpy(color, swapped, sizeof swapped);
        return;
    }
    if (g_clearCount == 1) tryMutate({15, 16});
}
void rec_TexDtor(void* tex) {
    if (!recActive()) return;
    ++g_dtorCount;
    g_inRecorder = true;
    out("TexDtor[sink](tex=" + ptrTag(tex) + "," + snap() +
        ")");
    g_inRecorder = false;
    if (g_dtorCount == 1) tryMutate({21, 22, 23, 26, 29});
}
void rec_GlDeleteFramebuffers(int n, uint32_t* p) {
    if (!recActive()) return;
    ++g_fbCount;
    g_inRecorder = true;
    out("glDeleteFramebuffers[sink](n=" + num(n) +
        ",ptr=" + ptrTag(p) +
        ",val=" + (p ? hex32(*p) : std::string("NULL")) +
        "," + snap() + ")");
    g_inRecorder = false;
    if (g_fbCount == 1) tryMutate({24, 27, 30});
}
void rec_GlDeleteRenderbuffers(int n, uint32_t* p) {
    if (!recActive()) return;
    ++g_rbCount;
    g_inRecorder = true;
    out("glDeleteRenderbuffers[sink](n=" + num(n) +
        ",ptr=" + ptrTag(p) +
        ",val=" + (p ? hex32(*p) : std::string("NULL")) +
        "," + snap() + ")");
    g_inRecorder = false;
    if (g_rbCount == 1) tryMutate({25});
}
void rec_OperatorDelete(void* p) {
    if (!recActive()) return;
    ++g_opDelCount;
    g_inRecorder = true;
    out("OperatorDelete[sink](ptr=" + ptrTag(p) + "," +
        snap() + ")");
    g_inRecorder = false;
    if (g_opDelCount == 1) tryMutate({28});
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
        "_Z24emu_ClearAltRenderTargetfff",
        "_Z25RQ_Command_rqTargetDeleteRPc"};
    const uintptr_t addr[2] = {0x24ED30u, 0x266744u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w167 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w167 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat ledger,
    // rev rev_backTarget; slot GOT data orig harus
    // menunjuk storage itu sebelum di-seed.
    const char* gname = "backTarget";
    g_backGlobal[0] =
        reinterpret_cast<void**>(base + 0x891018u);
    g_backGlobal[1] = reinterpret_cast<void**>(
        c.revNamedFn((std::string("rev_") + gname).c_str()));
    if (!g_backGlobal[1]) ok = false;
    if (*reinterpret_cast<void**>(base + 0x84D998u) !=
        reinterpret_cast<void*>(g_backGlobal[0]))
        ok = false;
    c.check(ok, "w167 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    // Slot GOT fungsi orig: Select/Clear menunjuk
    // target ledger persis; glDelete*/operator
    // delete UND wajib non-null sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x843868u) ==
             reinterpret_cast<void*>(base + 0x266024u) &&
         *reinterpret_cast<void**>(base + 0x845178u) ==
             reinterpret_cast<void*>(base + 0x269840u) &&
         *reinterpret_cast<void**>(base + 0x83EBD8u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x846F30u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x841580u) !=
             nullptr;
    c.check(ok, "w167 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    // Slot GOT data backTarget: orig nama polos
    // semua menunjuk storage orig; rev nama rev_
    // ada dan semua menunjuk storage rev, nama
    // polos di DSO rev (bila ada) wajib menunjuk
    // storage rev juga -- selain itu badan rev
    // bisa membaca global orig, setup gagal
    // eksplisit.
    {
        int foundOrig = 0, foundRev = 0;
        for (void** slot :
             findGotSlots(g_claimFn[0][0], gname)) {
            ++foundOrig;
            if (*slot !=
                reinterpret_cast<void*>(g_backGlobal[0]))
                ok = false;
        }
        const std::string revName =
            std::string("rev_") + gname;
        for (void** slot : findGotSlots(g_claimFn[0][1],
                                        revName.c_str())) {
            ++foundRev;
            if (*slot !=
                reinterpret_cast<void*>(g_backGlobal[1]))
                ok = false;
        }
        for (void** slot :
             findGotSlots(g_claimFn[0][1], gname)) {
            if (*slot !=
                reinterpret_cast<void*>(g_backGlobal[1]))
                ok = false;
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
    }
    c.check(ok, "w167 slot GOT data global kedua DSO");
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
    requireSink({"_ZN14RQRenderTarget6SelectEPS_b"},
                reinterpret_cast<void*>(&rec_Select),
                "w167 slot GOT Select");
    requireSink({"_ZN14RQRenderTarget5ClearEjPffi"},
                reinterpret_cast<void*>(&rec_Clear),
                "w167 slot GOT Clear");
    requireSink({"glDeleteFramebuffers"},
                reinterpret_cast<void*>(
                    &rec_GlDeleteFramebuffers),
                "w167 slot GOT glDeleteFramebuffers");
    requireSink({"glDeleteRenderbuffers"},
                reinterpret_cast<void*>(
                    &rec_GlDeleteRenderbuffers),
                "w167 slot GOT glDeleteRenderbuffers");
    requireSink({"_ZdlPv"},
                reinterpret_cast<void*>(&rec_OperatorDelete),
                "w167 slot GOT operator delete");
    c.check(ok, "w167 GOT patch wave167");
    return ok;
}

struct SavedGlobals {
    void* back[2];
    void save() {
        for (int side = 0; side < 2; ++side)
            back[side] = *g_backGlobal[side];
    }
    void restore() {
        for (int side = 0; side < 2; ++side)
            *g_backGlobal[side] = back[side];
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
        g_selectCount = g_clearCount = g_dtorCount =
            g_fbCount = g_rbCount = g_opDelCount = 0;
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

void runEmu(dt::Ctx& c) {
    g_curClaim = kEmu;
    auto invoke = [&](int side, uint32_t r, uint32_t g,
                      uint32_t b) {
        (void)side;
        g_rgbBits[0] = r;
        g_rgbBits[1] = g;
        g_rgbBits[2] = b;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int sel, int clr) {
        return "state select=" + num(sel) +
               " clear=" + num(clr) +
               " dtor=0 fb=0 rb=0 opdel=0 ";
    };
    // Dasar dua kali: Select(TGT0,1) lalu
    // Clear(1,{r,g,b,1},0,0) bit persis.
    script(c,
           {"Select[sink](target=TGT0,force=1,",
            "Clear[sink](flags=1,color=3e800000/3f000000/"
            "3f400000/3f800000,depth=00000000,stencil=0,",
            counts(2, 2), "global=TGT0,"},
           {"asing", "vtable-slot0"},
           "w167 emu dasar",
           [&](int side) {
               invoke(side, 0x3E800000u, 0x3F000000u,
                      0x3F400000u);
               invoke(side, 0x3E800000u, 0x3F000000u,
                      0x3F400000u);
           });
    // backTarget null diteruskan apa adanya;
    // rgb 0/-0/1 bit persis, alpha tetap 1.
    script(c,
           {"Select[sink](target=NULL,force=1,",
            "color=00000000/80000000/3f800000/3f800000",
            counts(1, 1), "global=NULL,"},
           {"asing"},
           "w167 emu backtarget null",
           [&](int side) {
               *g_backGlobal[side] = nullptr;
               invoke(side, 0x00000000u, 0x80000000u,
                      0x3F800000u);
           });
    // Bit rgb ekstrem NaN/inf/denormal lalu
    // -inf/pola sembarang: diteruskan bit persis
    // tanpa aritmetika float di badan.
    script(c,
           {"color=7fc00001/7f800000/00000001/3f800000",
            "color=ff800000/deadbeef/01020304/3f800000",
            counts(2, 2)},
           {"asing"},
           "w167 emu rgb ekstrem",
           [&](int side) {
               invoke(side, 0x7FC00001u, 0x7F800000u,
                      0x00000001u);
               invoke(side, 0xFF800000u, 0xDEADBEEFu,
                      0x01020304u);
           });
    // Mutasi 11 backTarget ditukar di Select:
    // Clear tetap jalan, global akhir TGT1.
    // Mutasi 17 dinullkan di Select.
    script(c,
           {"mutasi(mode=11)", counts(1, 1), "global=TGT1,"},
           {"asing"},
           "w167 emu mutasi 11",
           [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side, 0x3E800000u, 0x3F000000u,
                      0x3F400000u);
           });
    script(c,
           {"mutasi(mode=17)", counts(1, 1), "global=NULL,"},
           {"asing"},
           "w167 emu mutasi 17",
           [&](int side) {
               g_pre.mutateMode = 17;
               invoke(side, 0x3E800000u, 0x3F000000u,
                      0x3F400000u);
           });
    // Mutasi 12 byte fabrikasi target ditukar di
    // Select: badan tidak menderef target, hash
    // berubah tapi urutan sink sama.
    script(c,
           {"mutasi(mode=12)", counts(1, 1), "global=TGT0,"},
           {"asing"},
           "w167 emu mutasi 12",
           [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side, 0x3E800000u, 0x3F000000u,
                      0x3F400000u);
           });
    // Mutasi 14 warna stack ditukar di Clear:
    // tidak dibaca sesudahnya. Mutasi 15
    // backTarget dinullkan di Clear.
    script(c,
           {"mutasi(mode=14)", counts(1, 1), "global=TGT0,"},
           {"asing", "color=deadbeef"},
           "w167 emu mutasi 14",
           [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side, 0x3E800000u, 0x3F000000u,
                      0x3F400000u);
           });
    script(c,
           {"mutasi(mode=15)", counts(1, 1), "global=NULL,"},
           {"asing"},
           "w167 emu mutasi 15",
           [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side, 0x3E800000u, 0x3F000000u,
                      0x3F400000u);
           });
    // Reentransi di Select / Clear rgb lain:
    // bersarang Select+Clear warna dalam, luar
    // Clear warna luar; total 2+2 sink.
    for (int mode : {13, 16}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai",
                "color=3f800000/bf800000/00000000/3f800000",
                "color=3e800000/3f000000/3f400000/3f800000",
                counts(2, 2)},
               {"asing"},
               mode == 13 ? "w167 emu reentransi select"
                          : "w167 emu reentransi clear",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side, 0x3E800000u, 0x3F000000u,
                          0x3F400000u);
               });
    }
}

void runRq(dt::Ctx& c) {
    g_curClaim = kRq;
    auto counts = [](int dtor, int fb, int rb, int opdel) {
        return "state select=0 clear=0 dtor=" + num(dtor) +
               " fb=" + num(fb) + " rb=" + num(rb) +
               " opdel=" + num(opdel) + " ";
    };
    // Dasar dua payload: dtor tex, frame+0x20,
    // color+0x18, depth+0x1C, operator delete;
    // cursor maju 8 tiap panggilan.
    script(c,
           {"TexDtor[sink](tex=TEX0,",
            "glDeleteFramebuffers[sink](n=1,ptr=RQT0+0x20,"
            "val=11111111,",
            "glDeleteRenderbuffers[sink](n=1,ptr=RQT0+0x18,"
            "val=22222222,",
            "glDeleteRenderbuffers[sink](n=1,ptr=RQT0+0x1c,"
            "val=33333333,",
            "OperatorDelete[sink](ptr=RQT0,",
            "TexDtor[sink](tex=TEX1,",
            "OperatorDelete[sink](ptr=RQT1,",
            counts(2, 2, 4, 2), "cursor=PAY1+8"},
           {"asing", "vtable-slot0"},
           "w167 rq dasar",
           [&](int side) {
               (void)side;
               invokeRq(0, 0);
               invokeRq(1, 0);
           });
    // Tex null: tanpa dtor, tiga glDelete +
    // operator delete tetap; cursor di offset 16
    // maju ke 24, nilai buffer ekstrem persis.
    script(c,
           {"glDeleteFramebuffers[sink](n=1,ptr=RQT0+0x20,"
            "val=00000000,",
            "val=ffffffff,", "val=7fffffff,",
            "OperatorDelete[sink](ptr=RQT0,",
            counts(0, 1, 2, 1), "cursor=PAY0+24"},
           {"TexDtor[sink]", "asing"},
           "w167 rq tex null cursor offset",
           [&](int side) {
               setPtrAt(g_rq[side][0], 0x00, nullptr);
               setU32At(g_rq[side][0], 0x20, 0x00000000u);
               setU32At(g_rq[side][0], 0x18, 0xFFFFFFFFu);
               setU32At(g_rq[side][0], 0x1C, 0x7FFFFFFFu);
               setPtrAt(g_pay[side][0], 16, g_rq[side][0]);
               invokeRq(0, 16);
           });
    // Mutasi 21 nilai buffer ditukar di dtor:
    // glDelete membaca nilai baru semua.
    script(c,
           {"mutasi(mode=21)", "val=44444444,",
            "val=55555555,", "val=66666666,",
            counts(1, 1, 2, 1)},
           {"asing"},
           "w167 rq mutasi 21",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 21;
               invokeRq(0, 0);
           });
    // Mutasi 22 ptr tex ditukar di dtor: dtor
    // tetap sekali TEX0, akhir rqt0.tex=TEX1.
    // Mutasi 30 ptr tex ditukar di framebuffer.
    script(c,
           {"mutasi(mode=22)", "TexDtor[sink](tex=TEX0,",
            counts(1, 1, 2, 1), "rqt0.tex=TEX1,"},
           {"TexDtor[sink](tex=TEX1,", "asing"},
           "w167 rq mutasi 22",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 22;
               invokeRq(0, 0);
           });
    script(c,
           {"mutasi(mode=30)", counts(1, 1, 2, 1),
            "rqt0.tex=TEX1,"},
           {"TexDtor[sink](tex=TEX1,", "asing"},
           "w167 rq mutasi 30",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 30;
               invokeRq(0, 0);
           });
    // Mutasi 23 cursor digeser +24 di dtor:
    // cursor akhir PAY0+32, badan tidak
    // membacanya ulang.
    script(c,
           {"mutasi(mode=23)", counts(1, 1, 2, 1),
            "cursor=PAY0+32"},
           {"asing"},
           "w167 rq mutasi 23",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 23;
               invokeRq(0, 0);
           });
    // Mutasi 24 color/depth ditukar di
    // framebuffer; 25 depth ditukar di
    // renderbuffer pertama.
    script(c,
           {"mutasi(mode=24)", "val=11111111,",
            "val=77777777,", "val=11112222,",
            counts(1, 1, 2, 1)},
           {"asing"},
           "w167 rq mutasi 24",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 24;
               invokeRq(0, 0);
           });
    script(c,
           {"mutasi(mode=25)", "val=22222222,",
            "val=33334444,", counts(1, 1, 2, 1)},
           {"asing"},
           "w167 rq mutasi 25",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 25;
               invokeRq(0, 0);
           });
    // Mutasi 29 qword+byte payload ditukar di
    // dtor: target sudah dimuat, sink tetap
    // RQT0, paySlot akhir RQT1.
    script(c,
           {"mutasi(mode=29)",
            "OperatorDelete[sink](ptr=RQT0,",
            counts(1, 1, 2, 1), "paySlot=RQT1,"},
           {"OperatorDelete[sink](ptr=RQT1,", "asing"},
           "w167 rq mutasi 29",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 29;
               invokeRq(0, 0);
           });
    // Reentransi di dtor / framebuffer / operator
    // delete: bersarang target kedua penuh, luar
    // lanjut; total dtor2 fb2 rb4 opdel2.
    for (int mode : {26, 27, 28}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai",
                "TexDtor[sink](tex=TEX1,",
                "OperatorDelete[sink](ptr=RQT1,",
                "OperatorDelete[sink](ptr=RQT0,",
                counts(2, 2, 4, 2)},
               {"asing", "vtable-slot0"},
               mode == 26 ? "w167 rq reentransi dtor"
               : mode == 27 ? "w167 rq reentransi fb"
                            : "w167 rq reentransi opdel",
               [&](int side) {
                   (void)side;
                   g_pre.mutateMode = mode;
                   invokeRq(0, 0);
               });
    }
}

} // namespace wave167

// ------------------------------------------------------------- case
DT_TEST(wave167, w167_emu_clear_alt_render_target,
        "_Z24emu_ClearAltRenderTargetfff") {
    using namespace wave167;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runEmu(c);
    saved.restore();
}

DT_TEST(wave167, w167_rq_target_delete,
        "_Z25RQ_Command_rqTargetDeleteRPc") {
    using namespace wave167;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runRq(c);
    saved.restore();
}
