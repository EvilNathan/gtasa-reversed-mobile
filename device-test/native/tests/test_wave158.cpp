// Differential A/B wave 158: audit ulang sisa
// sesudah wave157 menilai ulang kantong
// blanket-label (preseden wave140-157) dan
// jujur -- CCheat::JetpackCheat (140, TU asal
// Control/cheat.cpp, rev source/game/Core/
// Cheat.cpp) + BreakablePluginAttach (156, TU
// asal Objects/BreakObject.cpp, rev source/
// game/Objects/BreakObjectFree.cpp) = 2 simbol,
// 296 byte, 2 badan, 2 case. HEAD 97332cb
// (wave157), verified 12.636/18.265 (69,18%),
// cases 15.349, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.315 baris / 1.291 nama
// unik / 888.700 byte, semuanya `reversed`;
// sesudah file ini 1.313 / 1.289 / 888.404,
// cases 15.349 -> 15.351. Rekonsiliasi: klaim
// DT_TEST menutup 16.950 baris (12.636 verified
// + 4.314 reversed menunggu lulus perangkat);
// sesudah file ini 16.952 (12.636 + 4.316).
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
// blanket CCheat dan BreakObject di daftar
// hindari wave39-157; kedua simbol tidak pernah
// ditolak per simbol -- grep header wave39-156
// kosong untuk keduanya, wave157 hanya menyebut
// kandidat termurah berikutnya, bukan penolakan
// direct-bl/gate): badan JetpackCheat bukan
// orkestrasi CCheat -- tepat 7 sink PLT:
// ped = FindPlayerPed(-1), intelligence =
// ped+0x538 dimuat sesudah sink pertama, bila
// GetTaskJetPack(intelligence) non-null ret;
// mem = CTask::operator new(0x90), ctor
// CTaskSimpleJetPack(mem, nullptr, 10.0f, 0,
// nullptr) (hasil kembali ctor diabaikan, task
// yang diteruskan adalah mem hasil alokasi),
// ctor CEventScriptCommand(event stack, 3,
// task, false), ped DIMUAT ULANG lewat
// FindPlayerPed(-1) kedua + intelligence+0x538
// dimuat ulang, CEventGroup::Add(intelligence
// +0xC8, event, false), dtor event. Badan
// BreakablePluginAttach bukan orkestrasi
// BreakObject -- tepat 2 sink PLT: hasil
// RpGeometryRegisterPlugin(8, 0x0253F2FD,
// BreakableConstructor, BreakableDestructor,
// nullptr) disimpan ke global g_BreakablePlugin
// SESUDAH sink kembali (mutasi global di sink
// ditimpa store), == -1 -> return 0; hasil
// RpGeometryRegisterPluginStream(0x0253F2FD,
// BreakableStreamRead, BreakableStreamWrite,
// BreakableStreamGetSize) negatif (tbnz bit31)
// -> g_BreakablePlugin = -1, return 0; selain
// itu return g_BreakablePlugin DIMUAT ULANG
// != -1 (mutasi global di sink stream teramati
// di nilai kembali). Argumen callback adalah
// literal alamat fungsi per sisi (orig
// base+alamat ledger callback, rev simbol rev_
// callback; badan callback tidak diklaim dan
// tidak dipanggil). Seluruh kedua badan
// teramati persis di perekam GOT kedua DSO +
// fabrikasi per sisi + global di-seed in-place
// per sisi; isi seberang sink (FindPlayerPed/
// GetTaskJetPack/operator new/ctor task/ctor+
// dtor event/Add/RegisterPlugin/RegisterStream
// sungguhan, termasuk hasil kembali preset
// perekam yang diabaikan badan) tidak diklaim.
// Byte fabrikasi di luar field/global tidak
// disentuh badan (sentinel + hash fabrikasi di
// oracle; event stack tidak di-hash sebelum
// ctor perekam menulis pola 0x38 byte -- ukuran
// CEventScriptCommand VALIDATE_SIZE rev dan
// frame orig event sp+8..sp+0x40 persis).
// Tanpa cek null ped hasil FindPlayerPed (crash
// saat +0x538 dibaca -- tidak diskrip), tanpa
// cek null intelligence (diskrip: GetTaskJetPack
// menerima null dan Add menerima null+0xC8,
// keduanya sink perekam), tanpa cek null hasil
// alokasi (diskrip: ctor task + ctor event
// menerima null).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev:
// badan rev JetpackCheat 0xA0 byte termasuk
// landing-pad unwind, BreakablePluginAttach
// 0x9C byte, setara modulo frame/landing-pad
// yang tak teramati di jalur normal): orig
// JetpackCheat 0x3C2A40: mov w0,#-1, bl PLT
// FindPlayerPed (JUMP_SLOT 0x845090), ldr
// x0,[x0,#0x538], bl PLT GetTaskJetPack
// (0x83F4A8), cbnz ret, mov w0,#0x90, bl PLT
// CTask::operator new (0x8472E0), fmov s0,10.0,
// x1/w2/x3 nol, x19=mem, bl PLT ctor JetPack
// (0x83F438), event=sp+8 w1=3 x2=x19 w3=0, bl
// PLT ctor event (0x83DE78), FindPlayerPed(-1)
// lagi, ldr intelligence +0x538, x0=intel+0xC8
// x1=event w2=0, bl PLT Add (0x83DC20), bl PLT
// dtor event (0x846E20), ret. Orig
// BreakablePluginAttach 0x5397A8: x2=[GOT
// 0x84F300 -> BreakableConstructor 0x539370],
// x3=[GOT 0x84FEC8 -> BreakableDestructor
// 0x53938C], w0=8 w1=0x0253F2FD x4=null, bl PLT
// RpGeometryRegisterPlugin (JUMP_SLOT
// 0x840FC0), x19=[GOT 0x84B9B8 ->
// g_BreakablePlugin 0xC326F0], cmn w0,#1, str
// w0,[x19], b.eq return 0; x1=[GOT 0x84C150 ->
// BreakableStreamRead 0x53950C], x2=[GOT
// 0x84C620 -> BreakableStreamWrite 0x539408],
// x3=[GOT 0x84E858 -> BreakableStreamGetSize
// 0x539764], w0=0x0253F2FD, bl PLT
// RpGeometryRegisterPluginStream (0x840F18),
// tbnz w0,#31 jalur gagal (return 0, store -1),
// ldr w8,[x19] muat ulang, cmn, cset ne, ret.
// Tanpa divergensi terbukti, tanpa fix source
// gelombang ini. Sink GOT diganti perekam kedua
// DSO (rev dicoba nama rev_ + nama polos, semua
// slot bernama itu dipatch dan dipulihkan
// sesudah case; kode lain pemakai slot tidak
// jalan selama case kecuali kode test sendiri
// yang berbagi slot rev -- perekam bukan-klaim
// mengembalikan preset skrip, di luar klaim;
// setup gagal eksplisit bila slot/global/
// callback rev hilang, slot GOT data orig tidak
// menunjuk storage global/callback ledger, atau
// fn orig bukan base+alamat ledger persis).
// Global orig di-seed in-place base+0xC326F0
// (g_BreakablePlugin), bukan slotnya yang
// dipatch; rev via revNamedFn
// rev_g_BreakablePlugin; kedua sisi disimpan
// dan dipulihkan utuh sesudah case. Asimetri
// dinyatakan: alamat storage global, callback,
// fabrikasi, dan event stack berbeda antar sisi
// secara inheren, perekam hanya mencatat tag
// fabrikasi/callback/event (urutan kemunculan
// pertama per skrip) + isi/hash persis. Oracle
// log+state persis + model-check hadir/absen
// per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Jetpack 11 intel ped0
// ditukar INTEL1 di FindPlayerPed pertama
// (GetTaskJetPack INTEL1), 12 FindPlayerPed
// kedua ditukar PED1, 13 reentransi JetpackCheat
// di FindPlayerPed pertama, 21 intel ditukar
// INTEL1 di GetTaskJetPack (Add GROUP1), 22
// Find kedua PED1 di GetTaskJetPack, 23
// reentransi di GetTaskJetPack, 31 Find kedua
// PED1 di operator new, 32 intel INTEL1 di
// operator new, 33 reentransi di operator new
// (alokasi bersarang TASK0 yang sama), 41 byte
// task ditukar di ctor JetPack (hash event/Add
// melihatnya), 42 Find kedua PED1 di ctor
// JetPack, 43 intel INTEL1 di ctor JetPack, 44
// reentransi di ctor JetPack, 51 byte event
// ditukar di ctor event (hash Add/dtor), 52 Find
// kedua PED1 di ctor event, 53 byte task ditukar
// di ctor event, 54 reentransi di ctor event
// (event bersarang EVENT1), 61 intel PED hasil
// Find kedua ditukar INTEL1 di Find kedua (Add
// GROUP1), 62 byte event ditukar di Find kedua,
// 63 reentransi di Find kedua, 71 byte event
// ditukar di Add (hash dtor), 72 byte task
// ditukar di Add, 73 intel ditukar INTEL1 di Add
// (tanpa muat ulang sesudahnya), 74 reentransi
// di Add, 81 reentransi di dtor event, 82 intel
// ditukar INTEL1 di dtor event. Breakable 111
// global ditukar 999 di RegisterPlugin (ditimpa
// store hasil), 112 global ditukar -1 di
// RegisterPlugin (ditimpa), 113 reentransi
// BreakablePluginAttach di RegisterPlugin
// pertama, 121 global ditukar -1 di
// RegisterStream (return 0 walau stream sukses),
// 122 global ditukar 42 di RegisterStream
// (return 1, akhir 42), 123 reentransi di
// RegisterStream pertama, 124 global ditukar
// 999 di RegisterStream gagal (ditimpa -1).
// Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// CAEStreamingChannel::Pause 156 / CFire::
// CreateFxSysForStrength 160 (semua PLT-only
// TERAMATI disasm wave157, kandidat berikut,
// kalah murah dari 140+156), CGlass::
// WindowRespondsToExplosion 144 (tail b direct
// WindowRespondsToCollision se-TU, ditolak
// wave157 per simbol), RenderQueue::Initialize
// 144 (direct-bl ctor RenderQueue se-TU, ditolak
// wave156 per simbol), CdStreamOpen 148 /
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
// (metode state Entity lain, ditolak wave145),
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
// daftar hindari wave39-157 utuh (CCheat selain
// JetpackCheat ini, NVEvent/AppEventHandler/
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
// BreakObject selain BreakablePluginAttach ini/
// clouds/fluff selain badan daun Shutdown
// wave152, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors selain badan daun ShutDown wave152,
// im3dpipe, callback traversal Clump/Ped/Models,
// CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel, CFileLoader, CAEAudioHardware
// selain PauseAllSounds wave154, p2core, MP3Bank,
// AEStream, ColStore/IplStore selain
// AddCollisionNeededAtPosn wave150, Shopping,
// D0 deleting-dtor, CRope/CRopes selain Remove
// wave157, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo selain
// DeletePlayerSkin wave150 + LoadPlayerSkin
// wave151 + ArrestPlayer wave152 + KillPlayer/
// SetPlayerSkin wave153 + BlowUpRCBuggy wave156,
// Fire selain CreateFxSys kandidat/Projectile/
// Coronas/InteriorOffice, Main/Entity selain
// RenderEffects wave157 + utilitas bebas +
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
// PluginAttach ini, HasLoadTask/AddLoaderTask,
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
// kantong wave92-157 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.313
// ala wave92/111/114/117-158;
// CAEStreamingChannel::Pause 156 (4 sink PLT,
// store this+0x24058), CFire::
// CreateFxSysForStrength 160 (3 sink PLT
// termasuk tail PLT FxSystem_c::Play, pilihan
// string rodata fire/fire_med/fire_large),
// WindowRespondsToExplosion 144 +
// RenderQueue::Initialize 144 + Pump_SwapBuffers
// 88 + SetupRoadsignAtomic 84 tetap ditolak
// direct-bl/tail tanpa alasan baru, CdStreamOpen
// 148 / CdStreamRemoveImages 148 tetap mahal
// loop/OOB, HDSkipInputData 16 tetap gate
// forwarding, SetRenderModeForShadowType 148 /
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
// Unchecked: ped null JetpackCheat (crash saat
// +0x538 dibaca -- tidak diskrip), isi seberang
// sink tidak diklaim (perekam menggantikannya;
// sink sungguhan, badan callback Breakable, dan
// hasil kembali preset yang diabaikan badan),
// slot GOT/global/callback rev di DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit
// bila hilang), dynamic-init libdtrev dineuter
// infra, fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w158_cheat_jetpack
//     _ZN6CCheat12JetpackCheatEv
//     0x3C2A40
//   w158_breakable_plugin_attach
//     _Z21BreakablePluginAttachv
//     0x5397A8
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

namespace wave158 {

constexpr size_t kPedSize = 0x550;
constexpr size_t kIntelOff = 0x538;
constexpr size_t kIntelSize = 0x180;
constexpr size_t kGroupOff = 0xC8;
constexpr size_t kTaskSize = 0x90;
constexpr size_t kExistSize = 0x20;
constexpr size_t kEventSize = 0x38;
enum Claim { kJet = 0, kBreak = 1 };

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

alignas(8) static unsigned char g_ped[2][2][kPedSize];
alignas(8) static unsigned char g_intel[2][2][kIntelSize];
alignas(8) static unsigned char g_task[2][2][kTaskSize];
alignas(8) static unsigned char g_exist[2][kExistSize];
int32_t* g_plugin[2] = {nullptr, nullptr};
void* g_cb[2][5] = {};
const char* kCbTag[5] = {"CB_CTOR", "CB_DTOR", "CB_READ",
                         "CB_WRITE", "CB_GETSIZE"};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
void* g_eventPtrs[8] = {};
int g_eventTags = 0;
void* g_lastEvent = nullptr;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int pedSeq[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int existingSel = -1; // -1 null, 0 EXIST, 1 SENTINEL
    int allocSel = 0;     // -1 null, 0/1 TASK
    int ctorRetSel = 0;   // 0 this, 1 null, 2 TASK1, 3 EXIST
    int regRet = 5;
    int streamRet = 0;
};
Preset g_pre;
int g_findCount = 0, g_getTaskCount = 0, g_allocCount = 0;
int g_jetCtorCount = 0, g_eventCtorCount = 0, g_addCount = 0;
int g_eventDtorCount = 0, g_regCount = 0, g_streamCount = 0;

void* ptrAt(unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setPtrAt(unsigned char* base, size_t off, void* v) {
    std::memcpy(base + off, &v, sizeof v);
}

void seedAll(int side) {
    for (int i = 0; i < 2; ++i) {
        for (size_t j = 0; j < kPedSize; ++j)
            g_ped[side][i][j] =
                (unsigned char)((j * 17 + i * 41 + 9) & 0xFF);
        setPtrAt(g_ped[side][i], kIntelOff, g_intel[side][i]);
        for (size_t j = 0; j < kIntelSize; ++j)
            g_intel[side][i][j] =
                (unsigned char)((j * 29 + i * 13 + 5) & 0xFF);
        for (size_t j = 0; j < kTaskSize; ++j)
            g_task[side][i][j] =
                (unsigned char)((j * 37 + i * 53 + 1) & 0xFF);
    }
    for (size_t j = 0; j < kExistSize; ++j)
        g_exist[side][j] = (unsigned char)((j * 43 + 3) & 0xFF);
    if (g_plugin[side]) *g_plugin[side] = 777;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (v == kGroupOff) return "GROUPNULL";
    if (v == 0xDEAD0000u + kGroupOff) return "GROUPSENT";
    if (p == g_exist[g_side]) return "EXIST";
    for (int i = 0; i < 2; ++i) {
        if (p == g_ped[g_side][i]) return "PED" + num(i);
        if (p == g_intel[g_side][i]) return "INTEL" + num(i);
        if (p == g_intel[g_side][i] + kGroupOff)
            return "GROUP" + num(i);
        if (p == g_task[g_side][i]) return "TASK" + num(i);
    }
    for (int i = 0; i < 5; ++i)
        if (p == g_cb[g_side][i]) return kCbTag[i];
    for (int i = 0; i < g_eventTags; ++i)
        if (p == g_eventPtrs[i]) return "EVENT" + num(i);
    return "asing";
}
std::string eventTag(void* p) {
    for (int i = 0; i < g_eventTags; ++i)
        if (p == g_eventPtrs[i]) return "EVENT" + num(i);
    if (g_eventTags < 8) {
        g_eventPtrs[g_eventTags] = p;
        return "EVENT" + num(g_eventTags++);
    }
    return "EVENT?";
}
std::string jetSnap() {
    std::string s;
    for (int i = 0; i < 2; ++i)
        s += "ped" + num(i) + "intel=" +
             ptrTag(ptrAt(g_ped[g_side][i], kIntelOff)) + ",";
    for (int i = 0; i < 2; ++i)
        s += "task" + num(i) + "hash=" +
             hashBytes(g_task[g_side][i], kTaskSize) + ",";
    s += "plugin=" +
         num(g_plugin[g_side] ? *g_plugin[g_side] : -99999);
    return s;
}
std::string fabHash() {
    std::string s;
    for (int i = 0; i < 2; ++i) {
        s += hashBytes(g_ped[g_side][i], kIntelOff) + "/" +
             hashBytes(g_ped[g_side][i] + kIntelOff +
                           sizeof(void*),
                       kPedSize - kIntelOff - sizeof(void*)) +
             "/" + hashBytes(g_intel[g_side][i], kIntelSize) +
             ";";
    }
    s += hashBytes(g_exist[g_side], kExistSize);
    return s;
}
void dumpJetState() {
    out("state find=" + num(g_findCount) +
        " getTask=" + num(g_getTaskCount) +
        " alloc=" + num(g_allocCount) +
        " jetCtor=" + num(g_jetCtorCount) +
        " eventCtor=" + num(g_eventCtorCount) +
        " add=" + num(g_addCount) +
        " eventDtor=" + num(g_eventDtorCount) + " " + jetSnap() +
        " fabHash=" + fabHash());
}
void dumpBreakState() {
    out("state reg=" + num(g_regCount) +
        " stream=" + num(g_streamCount) + " " + jetSnap() +
        " fabHash=" + fabHash());
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-82, 111-124. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama (FindPlayerPed: pertama 11-13, kedua
// 61-63).
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: case 21: case 32: case 43: case 73: case 82:
        setPtrAt(g_ped[g_side][0], kIntelOff, g_intel[g_side][1]);
        break;
    case 12: case 22: case 31: case 42: case 52:
        g_pre.pedSeq[1] = 1;
        break;
    case 41: case 53: case 72:
        g_task[g_side][0][0] = 0xEE;
        break;
    case 51: case 62: case 71:
        if (g_lastEvent)
            static_cast<unsigned char*>(g_lastEvent)[0] ^= 0xFF;
        break;
    case 61:
        setPtrAt(g_ped[g_side][g_pre.pedSeq[1]], kIntelOff,
                 g_intel[g_side][1]);
        break;
    case 13: case 23: case 33: case 44: case 54:
    case 63: case 74: case 81: { // reentransi JetpackCheat
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kJet][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 111: case 124:
        if (g_plugin[g_side]) *g_plugin[g_side] = 999;
        break;
    case 112: case 121:
        if (g_plugin[g_side]) *g_plugin[g_side] = -1;
        break;
    case 122:
        if (g_plugin[g_side]) *g_plugin[g_side] = 42;
        break;
    case 113: case 123: { // reentransi BreakablePluginAttach
        using Fn = int (*)();
        int r = reinterpret_cast<Fn>(g_claimFn[kBreak][g_side])();
        g_inRecorder = true;
        out("reentransi-selesai ret=" + num(r));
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
bool recActive() { return g_inClaim && !g_inRecorder; }

void* rec_FindPlayerPed(int player) {
    if (!recActive()) return nullptr;
    ++g_findCount;
    int sel = g_pre.pedSeq[(g_findCount - 1) & 7];
    g_inRecorder = true;
    out("FindPlayerPed[sink](player=" + num(player) +
        ",ret=PED" + num(sel) + "," + jetSnap() + ")");
    g_inRecorder = false;
    if (g_findCount == 1) tryMutate(11, 13);
    if (g_findCount == 2) tryMutate(61, 63);
    return g_ped[g_side][sel];
}
void* rec_GetTaskJetPack(void* intel) {
    if (!recActive()) return nullptr;
    ++g_getTaskCount;
    void* ret = g_pre.existingSel == 0
                    ? static_cast<void*>(g_exist[g_side])
                : g_pre.existingSel == 1
                    ? reinterpret_cast<void*>(
                          static_cast<uintptr_t>(0xDEAD0000u))
                    : nullptr;
    g_inRecorder = true;
    out("GetTaskJetPack[sink](intel=" + ptrTag(intel) +
        ",ret=" + ptrTag(ret) + "," + jetSnap() + ")");
    g_inRecorder = false;
    if (g_getTaskCount == 1) tryMutate(21, 23);
    return ret;
}
void* rec_TaskNew(size_t size) {
    if (!recActive()) return nullptr;
    ++g_allocCount;
    void* ret = g_pre.allocSel < 0
                    ? nullptr
                    : static_cast<void*>(
                          g_task[g_side][g_pre.allocSel]);
    g_inRecorder = true;
    out("TaskNew[sink](size=" + num((long long)size) +
        ",ret=" + ptrTag(ret) + "," + jetSnap() + ")");
    g_inRecorder = false;
    if (g_allocCount == 1) tryMutate(31, 33);
    return ret;
}
void* rec_JetPackCtor(void* task, void* pos, float a, int b,
                      void* ent) {
    if (!recActive()) return nullptr;
    ++g_jetCtorCount;
    uint32_t bits = 0;
    std::memcpy(&bits, &a, 4);
    void* ret = g_pre.ctorRetSel == 1
                    ? nullptr
                : g_pre.ctorRetSel == 2
                    ? static_cast<void*>(g_task[g_side][1])
                : g_pre.ctorRetSel == 3
                    ? static_cast<void*>(g_exist[g_side])
                    : task;
    g_inRecorder = true;
    out("JetPackCtor[sink](task=" + ptrTag(task) +
        ",pos=" + ptrTag(pos) + ",a=" + hex32(bits) +
        ",b=" + num(b) + ",ent=" + ptrTag(ent) +
        ",ret=" + ptrTag(ret) + "," + jetSnap() + ")");
    g_inRecorder = false;
    // Perekam menulis pola ctor ke task fabrikasi
    // (isi seberang sink, bukan klaim) agar
    // identitas task terlihat di hash berikut.
    for (int i = 0; i < 2; ++i)
        if (task == g_task[g_side][i])
            for (size_t j = 0; j < kTaskSize; ++j)
                g_task[g_side][i][j] =
                    (unsigned char)((j * 31 + i * 7 + 3) & 0xFF);
    if (g_jetCtorCount == 1) tryMutate(41, 44);
    return ret;
}
void* rec_EventCtor(void* event, int type, void* task, int a) {
    if (!recActive()) return nullptr;
    ++g_eventCtorCount;
    g_lastEvent = event;
    g_inRecorder = true;
    out("EventCtor[sink](event=" + eventTag(event) +
        ",type=" + num(type) + ",task=" + ptrTag(task) +
        ",a=" + num(a) + "," + jetSnap() + ")");
    g_inRecorder = false;
    // Pola ctor perekam 0x38 byte (ukuran event);
    // byte stack sebelum ini tidak di-hash.
    for (size_t j = 0; j < kEventSize; ++j)
        static_cast<unsigned char*>(event)[j] =
            (unsigned char)((j * 41 + 7) & 0xFF);
    if (g_eventCtorCount == 1) tryMutate(51, 54);
    return event;
}
int rec_EventGroupAdd(void* group, void* event, int a) {
    if (!recActive()) return 0;
    ++g_addCount;
    g_lastEvent = event;
    g_inRecorder = true;
    out("EventGroupAdd[sink](group=" + ptrTag(group) +
        ",event=" + eventTag(event) + ",a=" + num(a) +
        ",eventHash=" +
        hashBytes(static_cast<const unsigned char*>(event),
                  kEventSize) +
        "," + jetSnap() + ")");
    g_inRecorder = false;
    if (g_addCount == 1) tryMutate(71, 74);
    return 0x123;
}
int rec_EventDtor(void* event) {
    if (!recActive()) return 0;
    ++g_eventDtorCount;
    g_lastEvent = event;
    g_inRecorder = true;
    out("EventDtor[sink](event=" + eventTag(event) +
        ",eventHash=" +
        hashBytes(static_cast<const unsigned char*>(event),
                  kEventSize) +
        "," + jetSnap() + ")");
    g_inRecorder = false;
    if (g_eventDtorCount == 1) tryMutate(81, 82);
    return 0x234;
}
int rec_RegisterPlugin(int size, unsigned id, void* ctor,
                       void* dtor, void* copy) {
    if (!recActive()) return 0;
    ++g_regCount;
    g_inRecorder = true;
    out("RegisterPlugin[sink](size=" + num(size) +
        ",id=" + hex32(id) + ",ctor=" + ptrTag(ctor) +
        ",dtor=" + ptrTag(dtor) + ",copy=" + ptrTag(copy) +
        ",ret=" + num(g_pre.regRet) + "," + jetSnap() + ")");
    g_inRecorder = false;
    if (g_regCount == 1) tryMutate(111, 113);
    return g_pre.regRet;
}
int rec_RegisterStream(unsigned id, void* read, void* write,
                       void* getSize) {
    if (!recActive()) return 0;
    ++g_streamCount;
    g_inRecorder = true;
    out("RegisterStream[sink](id=" + hex32(id) +
        ",read=" + ptrTag(read) + ",write=" + ptrTag(write) +
        ",getSize=" + ptrTag(getSize) +
        ",ret=" + num(g_pre.streamRet) + "," + jetSnap() + ")");
    g_inRecorder = false;
    if (g_streamCount == 1) tryMutate(121, 124);
    return g_pre.streamRet;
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
    int32_t savedPlugin[2] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved)
            for (int side = 0; side < 2; ++side)
                if (g_plugin[side]) *g_plugin[side] = savedPlugin[side];
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled[2] = {
        "_ZN6CCheat12JetpackCheatEv",
        "_Z21BreakablePluginAttachv"};
    const uintptr_t addr[2] = {0x3C2A40u, 0x5397A8u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w158 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w158 orig alamat ledger");
    if (!ok) return false;
    g_plugin[0] =
        reinterpret_cast<int32_t*>(base + 0xC326F0);
    const uintptr_t cbAddr[5] = {0x539370u, 0x53938Cu, 0x53950Cu,
                                 0x539408u, 0x539764u};
    const uintptr_t cbSlot[5] = {0x84F300u, 0x84FEC8u, 0x84C150u,
                                 0x84C620u, 0x84E858u};
    for (int i = 0; i < 5; ++i)
        g_cb[0][i] = reinterpret_cast<void*>(base + cbAddr[i]);
    // Slot GOT data orig BreakablePluginAttach
    // harus menunjuk storage global/callback itu.
    ok = *reinterpret_cast<void**>(base + 0x84B9B8) ==
             static_cast<void*>(g_plugin[0]);
    for (int i = 0; i < 5; ++i)
        ok = ok && *reinterpret_cast<void**>(base + cbSlot[i]) ==
                       g_cb[0][i];
    c.check(ok, "w158 slot GOT data orig global/callback");
    if (!ok) return false;
    g_plugin[1] =
        static_cast<int32_t*>(c.revNamedFn("rev_g_BreakablePlugin"));
    const char* cbRev[5] = {
        "rev__Z20BreakableConstructorPvii",
        "rev__Z19BreakableDestructorPvii",
        "rev__Z19BreakableStreamReadP8RwStreamiPvii",
        "rev__Z20BreakableStreamWriteP8RwStreamiPKvii",
        "rev__Z22BreakableStreamGetSizePKvii"};
    for (int i = 0; i < 5; ++i) g_cb[1][i] = c.revNamedFn(cbRev[i]);
    ok = g_plugin[1] != nullptr;
    for (int i = 0; i < 5; ++i) ok = ok && g_cb[1][i] != nullptr;
    c.check(ok, "w158 global/callback rev");
    if (!ok) return false;
    for (int side = 0; side < 2; ++side)
        s.savedPlugin[side] = *g_plugin[side];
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
    requireSink("_Z13FindPlayerPedi",
                reinterpret_cast<void*>(&rec_FindPlayerPed),
                "w158 slot GOT FindPlayerPed");
    requireSink("_ZNK16CPedIntelligence14GetTaskJetPackEv",
                reinterpret_cast<void*>(&rec_GetTaskJetPack),
                "w158 slot GOT GetTaskJetPack");
    requireSink("_ZN5CTasknwEm",
                reinterpret_cast<void*>(&rec_TaskNew),
                "w158 slot GOT CTask operator new");
    requireSink(
        "_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity",
        reinterpret_cast<void*>(&rec_JetPackCtor),
        "w158 slot GOT ctor JetPack");
    requireSink("_ZN19CEventScriptCommandC1EiP5CTaskb",
                reinterpret_cast<void*>(&rec_EventCtor),
                "w158 slot GOT ctor event");
    requireSink("_ZN11CEventGroup3AddER6CEventb",
                reinterpret_cast<void*>(&rec_EventGroupAdd),
                "w158 slot GOT EventGroup Add");
    requireSink("_ZN19CEventScriptCommandD1Ev",
                reinterpret_cast<void*>(&rec_EventDtor),
                "w158 slot GOT dtor event");
    requireSink(
        "_Z24RpGeometryRegisterPluginijPFPvS_iiES1_"
        "PFS_S_PKviiE",
        reinterpret_cast<void*>(&rec_RegisterPlugin),
        "w158 slot GOT RegisterPlugin");
    requireSink(
        "_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_"
        "iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        reinterpret_cast<void*>(&rec_RegisterStream),
        "w158 slot GOT RegisterStream");
    c.check(ok, "w158 GOT patch wave158");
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
        g_findCount = g_getTaskCount = g_allocCount = 0;
        g_jetCtorCount = g_eventCtorCount = g_addCount = 0;
        g_eventDtorCount = g_regCount = g_streamCount = 0;
        g_eventTags = 0;
        g_lastEvent = nullptr;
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

void runJet(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = void (*)();
        (void)side;
        g_inClaim = true;
        reinterpret_cast<Fn>(g_claimFn[kJet][g_side])();
        g_inClaim = false;
        dumpJetState();
    };
    // Dasar: Find(-1) PED0, GetTask INTEL0 null,
    // alokasi 0x90 TASK0, ctor JetPack a=10.0f,
    // ctor event type 3 task TASK0, Find kedua
    // PED0, Add GROUP0 EVENT0, dtor EVENT0;
    // panggilan kedua tanpa seed ulang mengulang
    // persis (event stack sama EVENT0).
    script(c,
           {"FindPlayerPed[sink](player=-1,ret=PED0,",
            "GetTaskJetPack[sink](intel=INTEL0,ret=NULL,",
            "TaskNew[sink](size=144,ret=TASK0,",
            "JetPackCtor[sink](task=TASK0,pos=NULL,"
            "a=41200000,b=0,ent=NULL,ret=TASK0,",
            "EventCtor[sink](event=EVENT0,type=3,task=TASK0,"
            "a=0,",
            "EventGroupAdd[sink](group=GROUP0,event=EVENT0,"
            "a=0,eventHash=",
            "EventDtor[sink](event=EVENT0,eventHash=",
            "state find=4 getTask=2 alloc=2 jetCtor=2 "
            "eventCtor=2 add=2 eventDtor=2 ped0intel=INTEL0,"},
           {"asing"},
           "w158 jet dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Task jetpack sudah ada (EXIST lalu
    // SENTINEL): hanya Find+GetTask, ret awal.
    script(c,
           {"GetTaskJetPack[sink](intel=INTEL0,ret=EXIST,",
            "GetTaskJetPack[sink](intel=INTEL0,ret=SENTINEL,",
            "state find=2 getTask=2 alloc=0 jetCtor=0 "
            "eventCtor=0 add=0 eventDtor=0"},
           {"TaskNew[sink]", "EventCtor[sink]"},
           "w158 jet existing", [&](int side) {
               g_pre.existingSel = 0;
               invoke(side);
               g_pre.existingSel = 1;
               invoke(side);
           });
    // PED1 kedua Find; lalu urutan PED0->PED1
    // (gate INTEL0, Add GROUP1) dan PED1->PED0.
    script(c,
           {"GetTaskJetPack[sink](intel=INTEL1,ret=NULL,",
            "EventGroupAdd[sink](group=GROUP1,",
            "state find=2 getTask=1 alloc=1"},
           {},
           "w158 jet ped1", [&](int side) {
               g_pre.pedSeq[0] = 1;
               g_pre.pedSeq[1] = 1;
               invoke(side);
           });
    script(c,
           {"GetTaskJetPack[sink](intel=INTEL0,ret=NULL,",
            "EventGroupAdd[sink](group=GROUP1,",
            "state find=4 getTask=2 alloc=2"},
           {},
           "w158 jet ped seq 01 10", [&](int side) {
               g_pre.pedSeq[0] = 0;
               g_pre.pedSeq[1] = 1;
               invoke(side);
               seedAll(side);
               g_pre.pedSeq[0] = 1;
               g_pre.pedSeq[1] = 0;
               invoke(side);
           });
    // Alokasi null diteruskan apa adanya; alokasi
    // TASK1 jadi task event.
    script(c,
           {"TaskNew[sink](size=144,ret=NULL,",
            "JetPackCtor[sink](task=NULL,",
            "EventCtor[sink](event=EVENT0,type=3,task=NULL,"},
           {},
           "w158 jet alloc null", [&](int side) {
               g_pre.allocSel = -1;
               invoke(side);
           });
    script(c,
           {"TaskNew[sink](size=144,ret=TASK1,",
            "JetPackCtor[sink](task=TASK1,",
            "EventCtor[sink](event=EVENT0,type=3,task=TASK1,"},
           {},
           "w158 jet alloc task1", [&](int side) {
               g_pre.allocSel = 1;
               invoke(side);
           });
    // Hasil kembali ctor JetPack diabaikan: null,
    // TASK1, EXIST -- task event tetap TASK0.
    script(c,
           {"JetPackCtor[sink](task=TASK0,pos=NULL,"
            "a=41200000,b=0,ent=NULL,ret=NULL,",
            "ret=TASK1,", "ret=EXIST,",
            "state find=6 getTask=3 alloc=3 jetCtor=3 "
            "eventCtor=3 add=3 eventDtor=3"},
           {"task=TASK1,a=0", "task=EXIST"},
           "w158 jet ctor ret diabaikan", [&](int side) {
               for (int sel = 1; sel <= 3; ++sel) {
                   seedAll(side);
                   g_pre.ctorRetSel = sel;
                   invoke(side);
               }
           });
    // Intelligence null: GetTask null, Add
    // GROUPNULL (null+0xC8). Intelligence
    // sentinel: Add GROUPSENT.
    script(c,
           {"GetTaskJetPack[sink](intel=NULL,ret=NULL,",
            "EventGroupAdd[sink](group=GROUPNULL,",
            "ped0intel=NULL,"},
           {},
           "w158 jet intel null", [&](int side) {
               setPtrAt(g_ped[side][0], kIntelOff, nullptr);
               invoke(side);
           });
    script(c,
           {"GetTaskJetPack[sink](intel=SENTINEL,ret=NULL,",
            "EventGroupAdd[sink](group=GROUPSENT,",
            "ped0intel=SENTINEL,"},
           {},
           "w158 jet intel sentinel", [&](int side) {
               setPtrAt(g_ped[side][0], kIntelOff,
                        reinterpret_cast<void*>(
                            static_cast<uintptr_t>(0xDEAD0000u)));
               invoke(side);
           });
    // Mutasi intel ditukar INTEL1 di Find pertama
    // (terlihat GetTask+Add), di GetTask/alloc/
    // ctor JetPack (terlihat Add), di Add/dtor
    // (hanya state akhir).
    for (int mode : {11, 21, 32, 43, 73, 82}) {
        std::vector<std::string> want = {
            "mutasi(mode=" + num(mode) + ")",
            "ped0intel=INTEL1,"};
        if (mode == 11)
            want.push_back(
                "GetTaskJetPack[sink](intel=INTEL1,ret=NULL,");
        if (mode != 73 && mode != 82)
            want.push_back("EventGroupAdd[sink](group=GROUP1,");
        else
            want.push_back("EventGroupAdd[sink](group=GROUP0,");
        script(c, want, {}, "w158 jet mutasi intel",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
    // Mutasi Find kedua ditukar PED1 di Find
    // pertama/GetTask/alloc/ctor JetPack/ctor
    // event: Add GROUP1.
    for (int mode : {12, 22, 31, 42, 52}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "FindPlayerPed[sink](player=-1,ret=PED1,",
                "EventGroupAdd[sink](group=GROUP1,"},
               {},
               "w158 jet mutasi find kedua", [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
    // Mutasi 61 intel ped hasil Find kedua
    // ditukar INTEL1 di Find kedua: Add GROUP1.
    script(c,
           {"mutasi(mode=61)",
            "EventGroupAdd[sink](group=GROUP1,",
            "ped0intel=INTEL1,"},
           {},
           "w158 jet mutasi find2 intel", [&](int side) {
               g_pre.mutateMode = 61;
               invoke(side);
           });
    // Mutasi byte task di ctor JetPack/ctor
    // event/Add: hash task akhir berubah, urutan
    // sink tetap.
    for (int mode : {41, 53, 72}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "state find=2 getTask=1 alloc=1 jetCtor=1 "
                "eventCtor=1 add=1 eventDtor=1"},
               {},
               "w158 jet mutasi task byte", [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
    // Mutasi byte event di ctor event/Find
    // kedua/Add: hash event Add/dtor berubah.
    for (int mode : {51, 62, 71}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "state find=2 getTask=1 alloc=1 jetCtor=1 "
                "eventCtor=1 add=1 eventDtor=1"},
               {},
               "w158 jet mutasi event byte", [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
    // Reentransi JetpackCheat di tiap sink:
    // bersarang penuh, luar lanjut sampai dtor.
    for (int mode : {13, 23, 33, 44, 54, 63, 74, 81}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai",
                "state find=4 getTask=2 alloc=2 jetCtor=2 "
                "eventCtor=2 add=2 eventDtor=2"},
               {"asing"},
               "w158 jet reentransi", [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
}

void runBreak(dt::Ctx& c) {
    auto invoke = [&](int side) {
        using Fn = int (*)();
        (void)side;
        g_inClaim = true;
        int r = reinterpret_cast<Fn>(g_claimFn[kBreak][g_side])();
        g_inClaim = false;
        out("invoke ret=" + num(r) +
            " plugin=" + num(*g_plugin[g_side]));
        dumpBreakState();
    };
    // Dasar reg 5 stream 0: callback literal
    // per sisi, return 1, global 5; panggilan
    // kedua tanpa seed ulang mengulang persis.
    script(c,
           {"RegisterPlugin[sink](size=8,id=0253f2fd,"
            "ctor=CB_CTOR,dtor=CB_DTOR,copy=NULL,ret=5,",
            "plugin=777)",
            "RegisterStream[sink](id=0253f2fd,read=CB_READ,"
            "write=CB_WRITE,getSize=CB_GETSIZE,ret=0,",
            "plugin=5)",
            "invoke ret=1 plugin=5",
            "state reg=2 stream=2"},
           {"asing"},
           "w158 break dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Reg -1: return 0, global -1, tanpa stream.
    script(c,
           {"RegisterPlugin[sink](size=8,id=0253f2fd,"
            "ctor=CB_CTOR,dtor=CB_DTOR,copy=NULL,ret=-1,",
            "invoke ret=0 plugin=-1", "state reg=1 stream=0"},
           {"RegisterStream[sink]"},
           "w158 break reg -1", [&](int side) {
               g_pre.regRet = -1;
               invoke(side);
           });
    // Reg 0 (offset valid quirk), -2 (bukan -1,
    // stream jalan, return 1), INT_MAX, INT_MIN.
    script(c,
           {"invoke ret=1 plugin=0", "invoke ret=1 plugin=-2",
            "invoke ret=1 plugin=2147483647",
            "invoke ret=1 plugin=-2147483648",
            "state reg=4 stream=4"},
           {},
           "w158 break reg variants", [&](int side) {
               const int regs[4] = {0, -2, 2147483647,
                                    -2147483647 - 1};
               for (int r : regs) {
                   seedAll(side);
                   g_pre.regRet = r;
                   invoke(side);
               }
           });
    // Stream -1/-2/INT_MIN: return 0 global -1;
    // stream 3/INT_MAX: return 1 global tetap 5.
    script(c,
           {"invoke ret=0 plugin=-1", "invoke ret=1 plugin=5",
            "state reg=5 stream=5"},
           {},
           "w158 break stream variants", [&](int side) {
               const int streams[5] = {-1, -2, -2147483647 - 1,
                                       3, 2147483647};
               for (int r : streams) {
                   seedAll(side);
                   g_pre.streamRet = r;
                   invoke(side);
               }
           });
    // Global awal -999 ditimpa store hasil reg.
    script(c,
           {"plugin=-999)", "invoke ret=1 plugin=5"},
           {},
           "w158 break global awal", [&](int side) {
               *g_plugin[side] = -999;
               invoke(side);
           });
    // Mutasi 111/112 global ditukar di
    // RegisterPlugin: ditimpa store hasil (5).
    for (int mode : {111, 112}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "invoke ret=1 plugin=5", "state reg=1 stream=1"},
               {},
               "w158 break mutasi reg global", [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
    // Mutasi 121 global -1 di RegisterStream:
    // muat ulang return 0. 122 global 42:
    // return 1 akhir 42.
    script(c,
           {"mutasi(mode=121)", "invoke ret=0 plugin=-1"},
           {},
           "w158 break mutasi stream global -1",
           [&](int side) {
               g_pre.mutateMode = 121;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=122)", "invoke ret=1 plugin=42"},
           {},
           "w158 break mutasi stream global 42",
           [&](int side) {
               g_pre.mutateMode = 122;
               invoke(side);
           });
    // Mutasi 124 global 999 di RegisterStream
    // gagal: ditimpa -1, return 0.
    script(c,
           {"mutasi(mode=124)", "invoke ret=0 plugin=-1"},
           {},
           "w158 break mutasi stream gagal global",
           [&](int side) {
               g_pre.streamRet = -1;
               g_pre.mutateMode = 124;
               invoke(side);
           });
    // Reentransi di RegisterPlugin/RegisterStream:
    // bersarang penuh, luar lanjut.
    for (int mode : {113, 123}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai ret=1",
                "invoke ret=1 plugin=5", "state reg=2 stream=2"},
               {"asing"},
               "w158 break reentransi", [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
}

} // namespace wave158

// ------------------------------------------------------------- case
DT_TEST(wave158, w158_cheat_jetpack,
        "_ZN6CCheat12JetpackCheatEv") {
    using namespace wave158;
    Sides sides;
    if (!setup(c, sides)) return;
    runJet(c);
}

DT_TEST(wave158, w158_breakable_plugin_attach,
        "_Z21BreakablePluginAttachv") {
    using namespace wave158;
    Sides sides;
    if (!setup(c, sides)) return;
    runBreak(c);
}
