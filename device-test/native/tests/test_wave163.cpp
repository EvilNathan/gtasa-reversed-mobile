// Differential A/B wave 163: audit ulang sisa
// sesudah wave162 menilai ulang kantong
// blanket-label (preseden wave140-162) dan
// jujur -- _rxPipelineClose (120, TU asal
// RWMBR/SDK/src/pipe/p2/p2core.cpp, rev source/
// game/Renderer/P2Core.cpp) + OALSource::Update
// (124, TU asal Audio/OALManagement.cpp, rev
// source/game/Audio/OALSource.cpp) = 2 simbol,
// 244 byte, 2 badan, 2 case. HEAD 0fd7048
// (wave162), verified 12.636/18.265 (69,18%),
// cases 15.359, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.305 baris / 1.281 nama
// unik / 887.112 byte, semuanya `reversed`;
// sesudah file ini 1.303 / 1.279 / 886.868,
// cases 15.359 -> 15.361. Rekonsiliasi: klaim
// DT_TEST menutup 16.960 baris (12.636 verified
// + 4.324 reversed menunggu lulus perangkat);
// sesudah file ini 16.962 (12.636 + 4.326).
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
// pun. Pemakaian helper lama _rxPipelineClose
// (wave22/27) dan OALSource::Update (wave20)
// bukan klaim DT_TEST. Masing-masing tepat 1
// baris ledger.
//
// Penilaian ulang (alasan baru terhadap label
// blanket p2core/OpenAL-OAL di daftar hindari
// wave39-162; keduanya hanya kandidat wave162,
// tidak pernah ditolak per simbol direct-bl/
// gate): _rxPipelineClose bukan orkestrasi
// p2core -- RxPipelineInstanced == 0 -> return 1
// tanpa sink dan tanpa membaca global lain;
// != 0 (termasuk negatif) -> tepat 2 sink PLT:
// RwFreeListDestroy(*(void**)((char*)RwEngine
// Instance + _rxPipelineGlobalsOffset)), slot
// itu DIMUAT ULANG (engine + offset dibaca lagi
// sesudah sink) lalu di-nol-kan, RxHeapDestroy
// (_rxHeapGlobal), _rxHeapGlobal = nullptr,
// RxPipelineInstanced = 0, return 1 di semua
// jalur. OALSource::Update bukan orkestrasi
// OpenAL -- curState (+0x38) di-nol-kan tanpa
// syarat, type (+0x10) != 2 -> return tanpa
// sink; type == 2 -> tepat 3 sink PLT:
// alGetSourcei(sourceId +0xC, 0x1016, &processed
// stack terinisialisasi 0), lalu selama nilai
// processed lama != 0 (post-decrement, jadi
// tepat processed kali untuk processed >= 0):
// alSourceUnqueueBuffers(sourceId DIMUAT ULANG
// tiap iterasi, 1, &bufferId stack terinisiali
// sasi 0 tiap iterasi; nilai tulis perekam
// diabaikan badan) dan alSourceQueueBuffers
// (sourceId dimuat ulang, 1, &oalBuffer->buffer
// Id dengan oalBuffer +0x18 dimuat ulang tiap
// iterasi, bufferId di +0xC). Seluruh kedua
// badan teramati persis di perekam GOT kedua
// DSO + global rx di-seed in-place per sisi +
// fabrikasi engine/source/buffer per sisi. Isi
// seberang sink (RwFreeListDestroy/RxHeapDestroy/
// al* sungguhan) tidak diklaim. Tanpa cek null:
// engine/offset tak valid saat instanced != 0,
// this null, dan oalBuffer null saat processed
// > 0 adalah crash -- tidak diskrip (oalBuffer
// null hanya diskrip type != 2 / processed 0).
// processed negatif/raksasa tidak diskrip:
// post-decrement unsigned-32 badan berputar
// ~2^32 kali sebelum berhenti.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix gelombang ini (TERAMATI disasm/dynsym/
// relokasi libGTASA.so ab39a4ce di samptest,
// alamat+ukuran sama ledger; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini
// + kompilasi NDK clang -O2 -fPIC kedua TU rev):
// orig _rxPipelineClose 0x2773C4: x19=[GOT
// 0x84CE00 -> RxPipelineInstanced 0x89A7D0], ldr
// w8,[x19] cbz ke return 1; x20=[GOT 0x84F318 ->
// RwEngineInstance 0x89A358], x21=[GOT 0x84E188
// -> _rxPipelineGlobalsOffset 0x89A778], x8=[x20],
// x9=ldrsw [x21], x0=[x8+x9], bl PLT RwFreeList
// Destroy mangled (JUMP_SLOT 0x842038 -> 0x27F4AC);
// x8=[x20] x9=ldrsw [x21] dimuat ulang, str xzr
// [x8+x9]; x20=[GOT 0x851F78 -> _rxHeapGlobal
// 0x89A7D8], x0=[x20], bl PLT RxHeapDestroy
// mangled (JUMP_SLOT 0x83D9C0 -> 0x27BDA8), str
// xzr [x20], str wzr [x19], w0=1. Rev badan
// 0x78 byte: cbz yang sama, muat-ulang engine+
// offset sesudah sink pertama yang sama, urutan
// nol-kan yang sama (alamat slot GOT heap rev
// di-cache sebelum store nol pipesFreeList
// sedangkan orig memuatnya sesudah -- beda hanya
// bila sink memutasi slot GOT itu sendiri,
// tidak diskrip, di luar klaim). Orig
// OALSource::Update 0x339D6C: w8=[this+0x10],
// str wzr [this+0x38], cmp w8,#2 b.ne return;
// stack processed=0, w0=[this+0xC], w1=0x1016,
// bl PLT alGetSourcei (JUMP_SLOT 0x8417D0 ->
// 0x30C7B8); loop: w8=processed, processed=w8-1,
// cbnz w8 badan: stack bufferId=0, alSource
// UnqueueBuffers (JUMP_SLOT 0x8431F8 -> 0x30FF84,
// w1=1), x8=[this+0x18], x2=x8+0xC, w0=[this+0xC]
// dimuat ulang, alSourceQueueBuffers (JUMP_SLOT
// 0x83EE00 -> 0x30DFAC, w1=1). Rev badan 0x7C
// byte dengan urutan muat/store yang sama persis
// (type dibaca sebelum curState di-nol-kan di
// kedua sisi). Sink GOT diganti perekam kedua
// DSO (rev dicoba nama rev_ + nama polos/mangled,
// semua slot bernama itu dipatch dan dipulihkan
// sesudah case; kode lain pemakai slot tidak
// jalan selama case kecuali kode test sendiri
// yang berbagi slot rev -- perekam bukan-klaim
// di luar klaim; setup gagal eksplisit bila slot/
// global rev hilang, slot GOT data/fungsi orig
// tidak menunjuk target ledger, atau fn orig
// bukan base+alamat ledger persis). Global orig
// di-seed in-place base+alamat ledger, bukan
// slotnya yang dipatch; rev via revNamedFn
// rev_<nama>; kedua sisi disimpan dan dipulihkan
// utuh sesudah case. Asimetri dinyatakan: alamat
// storage global dan fabrikasi berbeda antar
// sisi secara inheren, perekam hanya mencatat
// tag fabrikasi/global + isi/hash persis (hash
// engine/source menolkan slot pointer fabrikasi
// di salinan hash, nilai slotnya dicatat tag).
// Oracle log+state persis + model-check hadir/
// absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Rx 11 offset diganti
// 0x80 di RwFreeListDestroy (store nol pergi ke
// slot 0x80, slot 0x40 bertahan), 12 engine
// diganti engine-alt di sink yang sama (store
// nol ke engine-alt), 13 _rxHeapGlobal diganti
// heap-alt (RxHeapDestroy menerima heap-alt),
// 14 instanced=7 di sink pertama (tetap di-nol-
// kan di akhir), 15 reentransi _rxPipelineClose
// di RwFreeListDestroy (badan dalam jalan penuh
// karena instanced belum di-reset; badan luar
// lalu RxHeapDestroy(nullptr)), 16 byte freeList
// ditukar, 17 byte heap ditukar; 21 heap diganti
// heap-alt di RxHeapDestroy (ditimpa nullptr),
// 22 instanced=9 di RxHeapDestroy (ditimpa 0),
// 23 slot pipesFreeList diisi sentinel di
// RxHeapDestroy (bertahan), 24 reentransi di
// RxHeapDestroy (dalam: RwFreeListDestroy
// (nullptr) + RxHeapDestroy(heap lagi)), 25
// offset / 26 engine diganti di RxHeapDestroy
// (tanpa efek, sudah lewat). OAL: perekam
// alGetSourcei menulis processed preset DULU
// (kecuali mode noWrite) baru memutasi; 31 type
// =0 / 32 sourceId diganti / 33 oalBuffer
// diganti buffer-alt / 34 curState=55 / 35
// reentransi Update di alGetSourcei. 41 oalBuffer
// alt / 42 sourceId / 43 type=0 / 44 curState=55
// / 45 reentransi / 46 byte buffer ditukar di
// alSourceUnqueueBuffers pertama (queue sesudah
// nya membaca keadaan baru). 51 oalBuffer alt /
// 52 sourceId / 53 reentransi / 54 curState=55 /
// 55 type=0 di alSourceQueueBuffers pertama
// (iterasi berikutnya membaca keadaan baru;
// processed stack tidak bisa dimutasi sink).
// Jadwal/reload lain tidak diskrip.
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
// hindari wave39-162 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL selain OALSource::Update ini,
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
// RenderHiLightPolys wave161, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding
// gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects selain badan daun
// Close wave151/WaterLevel selain GetGroundLevel
// wave160 + RenderAndEmpty wave161 +
// GetGroundLevel_WS wave162, CFileLoader,
// CAEAudioHardware selain PauseAllSounds wave154,
// p2core selain _rxPipelineClose ini, MP3Bank,
// AEStream selain Pause wave159,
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
// kantong wave92-162 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.303
// ala wave92/111/114/117-163; TextureDatabase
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
// sah bila badan daun terbukti): CGlass::Render
// ShatteredPolys 192 / RenderReflectionPolys 200
// (saudara RenderHiLightPolys wave161, texture
// dimuat sebelum sink pertama, counter basis
// 0x400/0x800 dan 0x600/0xC00). Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: processed negatif/raksasa (loop
// ~2^32 kali), this/engine null dan offset tak
// valid di jalur yang mendereferensinya (crash
// -- tidak diskrip), oalBuffer null saat
// processed > 0 (crash), sink memutasi slot GOT
// itu sendiri, isi seberang sink tidak diklaim
// (perekam menggantikannya), slot GOT/global rev
// di DSO terkunci 12527bfd belum teruji (setup
// gagal eksplisit bila hilang), dynamic-init
// libdtrev dineuter infra, fabrikasi di-seed per
// skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w163_rx_pipeline_close
//     _Z16_rxPipelineClosev 0x2773C4
//   w163_oal_source_update
//     _ZN9OALSource6UpdateEv 0x339D6C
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

namespace wave163 {

constexpr size_t kEngSize = 0x200;
constexpr size_t kObjSize = 0x40;
enum Claim { kRx = 0, kOal = 1 };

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

alignas(8) static unsigned char g_eng[2][kEngSize];
alignas(8) static unsigned char g_engAlt[2][kEngSize];
alignas(8) static unsigned char g_free[2][kObjSize];
alignas(8) static unsigned char g_freeAlt[2][kObjSize];
alignas(8) static unsigned char g_heapObj[2][kObjSize];
alignas(8) static unsigned char g_heapAlt[2][kObjSize];
alignas(8) static unsigned char g_src[2][kObjSize];
alignas(8) static unsigned char g_buf[2][kObjSize];
alignas(8) static unsigned char g_bufAlt[2][kObjSize];
// Global rx per sisi (orig in-place, rev rev_<nama>).
int32_t* g_inst[2] = {nullptr, nullptr};
void** g_heap[2] = {nullptr, nullptr};
void** g_engine[2] = {nullptr, nullptr};
int32_t* g_offset[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kRx;
int g_lastRet = 0;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int processed = 1;
    bool noWrite = false;
};
Preset g_pre;
int g_freeCount = 0, g_heapCount = 0, g_getCount = 0,
    g_unqCount = 0, g_queueCount = 0;

void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, 4);
}
uint32_t u32At(const unsigned char* base, size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, base + off, 4);
    return v;
}
int32_t i32At(const unsigned char* base, size_t off) {
    return (int32_t)u32At(base, off);
}
void setPtrAt(unsigned char* base, size_t off, void* p) {
    std::memcpy(base + off, &p, sizeof p);
}
void* ptrAt(const unsigned char* base, size_t off) {
    void* p = nullptr;
    std::memcpy(&p, base + off, sizeof p);
    return p;
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    fillPattern(g_eng[side], kEngSize, 1);
    fillPattern(g_engAlt[side], kEngSize, 2);
    fillPattern(g_free[side], kObjSize, 3);
    fillPattern(g_freeAlt[side], kObjSize, 4);
    fillPattern(g_heapObj[side], kObjSize, 5);
    fillPattern(g_heapAlt[side], kObjSize, 6);
    setPtrAt(g_eng[side], 0x40, g_free[side]);
    setPtrAt(g_eng[side], 0x80, g_freeAlt[side]);
    setPtrAt(g_engAlt[side], 0x40, g_freeAlt[side]);
    setPtrAt(g_engAlt[side], 0x80, g_free[side]);
    *g_inst[side] = 1;
    *g_heap[side] = g_heapObj[side];
    *g_engine[side] = g_eng[side];
    *g_offset[side] = 0x40;
    fillPattern(g_src[side], kObjSize, 7);
    fillPattern(g_buf[side], kObjSize, 8);
    fillPattern(g_bufAlt[side], kObjSize, 9);
    setU32At(g_src[side], 0xC, 0x1234u);   // sourceId
    setU32At(g_src[side], 0x10, 2u);       // type Preloop
    setPtrAt(g_src[side], 0x18, g_buf[side]); // oalBuffer
    setU32At(g_src[side], 0x38, 0x5678u);  // curState
    setU32At(g_buf[side], 0xC, 0xBEEFu);   // bufferId
    setU32At(g_bufAlt[side], 0xC, 0xF00Du);
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (p == g_free[g_side]) return "FREE";
    if (p == g_freeAlt[g_side]) return "FREEALT";
    if (p == g_heapObj[g_side]) return "HEAP";
    if (p == g_heapAlt[g_side]) return "HEAPALT";
    if (p == g_eng[g_side]) return "ENG";
    if (p == g_engAlt[g_side]) return "ENGALT";
    if (p == g_src[g_side]) return "SRC";
    if (p == g_buf[g_side]) return "BUF";
    if (p == g_bufAlt[g_side]) return "BUFALT";
    const unsigned char* q = (const unsigned char*)p;
    if (q > g_eng[g_side] && q < g_eng[g_side] + kEngSize)
        return "ENG+" + num(q - g_eng[g_side]);
    if (q > g_engAlt[g_side] &&
        q < g_engAlt[g_side] + kEngSize)
        return "ENGALT+" + num(q - g_engAlt[g_side]);
    if (q > g_buf[g_side] && q < g_buf[g_side] + kObjSize)
        return "BUF+" + num(q - g_buf[g_side]);
    if (q > g_bufAlt[g_side] && q < g_bufAlt[g_side] + kObjSize)
        return "BUFALT+" + num(q - g_bufAlt[g_side]);
    return "asing";
}
// Hash engine/source menolkan slot pointer
// fabrikasi (alamat beda antar sisi); nilai
// slotnya sendiri dicatat sebagai tag di snap.
std::string hashEng(unsigned char* base) {
    unsigned char tmp[kEngSize];
    std::memcpy(tmp, base, kEngSize);
    std::memset(tmp + 0x40, 0, 8);
    std::memset(tmp + 0x80, 0, 8);
    return hashBytes(tmp, kEngSize);
}
std::string snapRx() {
    return "inst=" + num(*g_inst[g_side]) +
           ",heap=" + ptrTag(*g_heap[g_side]) +
           ",engine=" + ptrTag(*g_engine[g_side]) +
           ",offset=" + num(*g_offset[g_side]) +
           ",slot40=" + ptrTag(ptrAt(g_eng[g_side], 0x40)) +
           ",slot80=" + ptrTag(ptrAt(g_eng[g_side], 0x80)) +
           ",alt40=" + ptrTag(ptrAt(g_engAlt[g_side], 0x40)) +
           ",alt80=" + ptrTag(ptrAt(g_engAlt[g_side], 0x80)) +
           ",engHash=" + hashEng(g_eng[g_side]) +
           ",engAltHash=" + hashEng(g_engAlt[g_side]) +
           ",freeHash=" + hashBytes(g_free[g_side], kObjSize) +
           ",freeAltHash=" +
           hashBytes(g_freeAlt[g_side], kObjSize) +
           ",heapHash=" +
           hashBytes(g_heapObj[g_side], kObjSize) +
           ",heapAltHash=" +
           hashBytes(g_heapAlt[g_side], kObjSize);
}
std::string snapOal() {
    unsigned char tmp[kObjSize];
    std::memcpy(tmp, g_src[g_side], kObjSize);
    std::memset(tmp + 0x18, 0, 8);
    return "sourceId=" + hex32(u32At(g_src[g_side], 0xC)) +
           ",type=" + num(i32At(g_src[g_side], 0x10)) +
           ",curState=" + num(i32At(g_src[g_side], 0x38)) +
           ",oalBuffer=" + ptrTag(ptrAt(g_src[g_side], 0x18)) +
           ",srcHash=" + hashBytes(tmp, kObjSize) +
           ",bufId=" + hex32(u32At(g_buf[g_side], 0xC)) +
           ",bufAltId=" + hex32(u32At(g_bufAlt[g_side], 0xC)) +
           ",bufHash=" + hashBytes(g_buf[g_side], kObjSize) +
           ",bufAltHash=" +
           hashBytes(g_bufAlt[g_side], kObjSize);
}
void dumpRxState() {
    out("state free=" + num(g_freeCount) +
        " heap=" + num(g_heapCount) +
        " ret=" + num(g_lastRet) + " " + snapRx());
}
void dumpOalState() {
    out("state get=" + num(g_getCount) +
        " unq=" + num(g_unqCount) +
        " queue=" + num(g_queueCount) + " " + snapOal());
}
void invokeClaim() {
    g_inClaim = true;
    if (g_curClaim == kRx) {
        using Fn = int (*)();
        g_lastRet =
            reinterpret_cast<Fn>(g_claimFn[kRx][g_side])();
    } else {
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_claimFn[kOal][g_side])(
            g_src[g_side]);
    }
    g_inClaim = false;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-17, 21-26, 31-35, 41-46,
// 51-55. Mode hanya dikonsumsi sink pemiliknya,
// hanya di sink pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11: case 25:
        *g_offset[g_side] = 0x80;
        break;
    case 12: case 26:
        *g_engine[g_side] = g_engAlt[g_side];
        break;
    case 13: case 21:
        *g_heap[g_side] = g_heapAlt[g_side];
        break;
    case 14:
        *g_inst[g_side] = 7;
        break;
    case 22:
        *g_inst[g_side] = 9;
        break;
    case 23:
        setPtrAt(g_eng[g_side], 0x40,
                 reinterpret_cast<void*>((uintptr_t)0xDEAD0000u));
        break;
    case 16:
        g_free[g_side][0] ^= 0xFF;
        break;
    case 17:
        g_heapObj[g_side][0] ^= 0xFF;
        break;
    case 31: case 43: case 55:
        setU32At(g_src[g_side], 0x10, 0u);
        break;
    case 32: case 42: case 52:
        setU32At(g_src[g_side], 0xC, 0x9999u);
        break;
    case 33: case 41: case 51:
        setPtrAt(g_src[g_side], 0x18, g_bufAlt[g_side]);
        break;
    case 34: case 44: case 54:
        setU32At(g_src[g_side], 0x38, 55u);
        break;
    case 46:
        g_buf[g_side][0] ^= 0xFF;
        break;
    case 15: case 24: case 35: case 45: case 53: {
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

void rec_RwFreeListDestroy(void* freeList) {
    if (!recActive()) return;
    ++g_freeCount;
    g_inRecorder = true;
    out("RwFreeListDestroy[sink](freeList=" +
        ptrTag(freeList) + "," + snapRx() + ")");
    g_inRecorder = false;
    if (g_freeCount == 1)
        tryMutate({11, 12, 13, 14, 15, 16, 17});
}
void rec_RxHeapDestroy(void* heap) {
    if (!recActive()) return;
    ++g_heapCount;
    g_inRecorder = true;
    out("RxHeapDestroy[sink](heap=" + ptrTag(heap) + "," +
        snapRx() + ")");
    g_inRecorder = false;
    if (g_heapCount == 1)
        tryMutate({21, 22, 23, 24, 25, 26});
}
void rec_alGetSourcei(uint32_t source, int param, int* value) {
    if (!recActive()) return;
    ++g_getCount;
    g_inRecorder = true;
    out("alGetSourcei[sink](source=" + hex32(source) +
        ",param=" + hex32((uint32_t)param) +
        ",value=" + std::string(value ? "STACK" : "NULL") +
        ",inVal=" + num(value ? *value : -1) +
        ",write=" +
        num(g_pre.noWrite ? -1 : g_pre.processed) + "," +
        snapOal() + ")");
    g_inRecorder = false;
    if (value && !g_pre.noWrite) *value = g_pre.processed;
    if (g_getCount == 1) tryMutate({31, 32, 33, 34, 35});
}
void rec_alSourceUnqueueBuffers(uint32_t source, int n,
                                uint32_t* buffers) {
    if (!recActive()) return;
    ++g_unqCount;
    uint32_t written = 0xB000u + (uint32_t)g_unqCount;
    g_inRecorder = true;
    out("alSourceUnqueueBuffers[sink](source=" +
        hex32(source) + ",n=" + num(n) +
        ",buffers=" + std::string(buffers ? "STACK" : "NULL") +
        ",inVal=" + hex32(buffers ? *buffers : 0xFFFFFFFFu) +
        ",write=" + hex32(written) + "," + snapOal() + ")");
    g_inRecorder = false;
    if (buffers) *buffers = written;
    if (g_unqCount == 1)
        tryMutate({41, 42, 43, 44, 45, 46});
}
void rec_alSourceQueueBuffers(uint32_t source, int n,
                              const uint32_t* buffers) {
    if (!recActive()) return;
    ++g_queueCount;
    g_inRecorder = true;
    out("alSourceQueueBuffers[sink](source=" + hex32(source) +
        ",n=" + num(n) + ",buffers=" + ptrTag(buffers) +
        ",bufVal=" +
        hex32(buffers ? *buffers : 0xFFFFFFFFu) + "," +
        snapOal() + ")");
    g_inRecorder = false;
    if (g_queueCount == 1)
        tryMutate({51, 52, 53, 54, 55});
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
    const char* mangled[2] = {"_Z16_rxPipelineClosev",
                              "_ZN9OALSource6UpdateEv"};
    const uintptr_t addr[2] = {0x2773C4u, 0x339D6Cu};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w163 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(g_claimFn[i][0]) ==
                       base + addr[i];
    c.check(ok, "w163 orig alamat ledger");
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
    G globals[4] = {
        {"RxPipelineInstanced", 0x89A7D0u, 0x84CE00u, {}},
        {"_rxHeapGlobal", 0x89A7D8u, 0x851F78u, {}},
        {"RwEngineInstance", 0x89A358u, 0x84F318u, {}},
        {"_rxPipelineGlobalsOffset", 0x89A778u, 0x84E188u, {}},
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
    c.check(ok, "w163 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    g_inst[0] = (int32_t*)globals[0].dst[0];
    g_inst[1] = (int32_t*)globals[0].dst[1];
    g_heap[0] = (void**)globals[1].dst[0];
    g_heap[1] = (void**)globals[1].dst[1];
    g_engine[0] = (void**)globals[2].dst[0];
    g_engine[1] = (void**)globals[2].dst[1];
    g_offset[0] = (int32_t*)globals[3].dst[0];
    g_offset[1] = (int32_t*)globals[3].dst[1];
    // Slot GOT fungsi orig harus menunjuk target
    // ledger persis sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x842038) ==
             reinterpret_cast<void*>(base + 0x27F4AC) &&
         *reinterpret_cast<void**>(base + 0x83D9C0) ==
             reinterpret_cast<void*>(base + 0x27BDA8) &&
         *reinterpret_cast<void**>(base + 0x8417D0) ==
             reinterpret_cast<void*>(base + 0x30C7B8) &&
         *reinterpret_cast<void**>(base + 0x8431F8) ==
             reinterpret_cast<void*>(base + 0x30FF84) &&
         *reinterpret_cast<void**>(base + 0x83EE00) ==
             reinterpret_cast<void*>(base + 0x30DFAC);
    c.check(ok, "w163 slot GOT fungsi orig target ledger");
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
    c.check(ok, "w163 slot GOT data global kedua DSO");
    if (!ok) return false;
    auto patchSink = [&](const char* name, void* value,
                         int found[2]) {
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                name, std::string("rev_") + name};
            for (const std::string& n : names) {
                for (void** slot : findGotSlots(g_claimFn[0][side],
                                                n.c_str())) {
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
    requireSink("_Z17RwFreeListDestroyP10RwFreeList",
                reinterpret_cast<void*>(&rec_RwFreeListDestroy),
                "w163 slot GOT RwFreeListDestroy");
    requireSink("_Z13RxHeapDestroyP6RxHeap",
                reinterpret_cast<void*>(&rec_RxHeapDestroy),
                "w163 slot GOT RxHeapDestroy");
    requireSink("alGetSourcei",
                reinterpret_cast<void*>(&rec_alGetSourcei),
                "w163 slot GOT alGetSourcei");
    requireSink("alSourceUnqueueBuffers",
                reinterpret_cast<void*>(
                    &rec_alSourceUnqueueBuffers),
                "w163 slot GOT alSourceUnqueueBuffers");
    requireSink("alSourceQueueBuffers",
                reinterpret_cast<void*>(
                    &rec_alSourceQueueBuffers),
                "w163 slot GOT alSourceQueueBuffers");
    c.check(ok, "w163 GOT patch wave163");
    return ok;
}

struct SavedGlobals {
    int32_t inst[2];
    void* heap[2];
    void* engine[2];
    int32_t offset[2];
    void save() {
        for (int side = 0; side < 2; ++side) {
            inst[side] = *g_inst[side];
            heap[side] = *g_heap[side];
            engine[side] = *g_engine[side];
            offset[side] = *g_offset[side];
        }
    }
    void restore() {
        for (int side = 0; side < 2; ++side) {
            *g_inst[side] = inst[side];
            *g_heap[side] = heap[side];
            *g_engine[side] = engine[side];
            *g_offset[side] = offset[side];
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
        g_freeCount = g_heapCount = g_getCount = g_unqCount =
            g_queueCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        g_lastRet = -999;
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

void runRx(dt::Ctx& c) {
    g_curClaim = kRx;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpRxState();
    };
    // Dasar instanced=1: FreeList(FREE) lalu
    // Heap(HEAP), semua di-nol-kan, ret 1;
    // panggilan kedua tanpa seed ulang gerbang
    // instanced=0 tanpa sink.
    script(c,
           {"RwFreeListDestroy[sink](freeList=FREE,inst=1,",
            "RxHeapDestroy[sink](heap=HEAP,inst=1,heap=HEAP,"
            "engine=ENG,offset=64,slot40=NULL,",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"
            "engine=ENG,offset=64,slot40=NULL,slot80=FREEALT,",
            "state free=1 heap=1 ret=1 inst=0,"},
           {"asing", "alGetSourcei[sink]"}, "w163 rx dasar",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Gerbang instanced=0: tanpa sink, global
    // lain tidak dibaca/diubah -- termasuk engine
    // null + offset sampah + heap sentinel.
    script(c,
           {"state free=0 heap=0 ret=1 inst=0,heap=SENTINEL,"
            "engine=NULL,offset=-12345,slot40=FREE,"},
           {"asing", "[sink]"}, "w163 rx gerbang nol",
           [&](int side) {
               *g_inst[side] = 0;
               *g_heap[side] = reinterpret_cast<void*>(
                   (uintptr_t)0xDEAD0000u);
               *g_engine[side] = nullptr;
               *g_offset[side] = -12345;
               invoke(side);
           });
    // Instanced negatif/INT_MAX tetap jalan penuh.
    script(c,
           {"RwFreeListDestroy[sink](freeList=FREE,inst=-1,",
            "RwFreeListDestroy[sink](freeList=FREE,"
            "inst=2147483647,",
            "state free=2 heap=2 ret=1 inst=0,"},
           {"asing"}, "w163 rx instanced varian",
           [&](int side) {
               *g_inst[side] = -1;
               invoke(side);
               seedAll(side);
               *g_inst[side] = 2147483647;
               invoke(side);
           });
    // pipesFreeList null + heap null diteruskan
    // apa adanya ke kedua sink.
    script(c,
           {"RwFreeListDestroy[sink](freeList=NULL,",
            "RxHeapDestroy[sink](heap=NULL,",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"},
           {"asing"}, "w163 rx null null", [&](int side) {
               setPtrAt(g_eng[side], 0x40, nullptr);
               *g_heap[side] = nullptr;
               invoke(side);
           });
    // Offset 0 / 0x180 / negatif (engine digeser
    // +0x48, offset -8 -> slot 0x40): slot yang
    // dibaca+dinolkan mengikuti offset persis.
    script(c,
           {"RwFreeListDestroy[sink](freeList=FREEALT,inst=1,"
            "heap=HEAP,engine=ENG,offset=0,",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"
            "engine=ENG,offset=0,slot40=FREE,",
            "offset=384,slot40=FREE,slot80=FREEALT,",
            "engine=ENG+72,offset=-8,slot40=NULL,"},
           {"asing"}, "w163 rx offset varian",
           [&](int side) {
               setPtrAt(g_eng[side], 0, g_freeAlt[side]);
               *g_offset[side] = 0;
               invoke(side);
               seedAll(side);
               setPtrAt(g_eng[side], 0x180, g_freeAlt[side]);
               *g_offset[side] = 0x180;
               invoke(side);
               seedAll(side);
               *g_engine[side] = g_eng[side] + 0x48;
               *g_offset[side] = -8;
               invoke(side);
           });
    // Mutasi 11 offset->0x80 di sink pertama:
    // store nol ke slot80, slot40 bertahan.
    script(c,
           {"mutasi(mode=11)",
            "RxHeapDestroy[sink](heap=HEAP,inst=1,heap=HEAP,"
            "engine=ENG,offset=128,slot40=FREE,slot80=NULL,",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"
            "engine=ENG,offset=128,slot40=FREE,slot80=NULL,"},
           {"asing"}, "w163 rx mutasi 11", [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12 engine->alt di sink pertama:
    // store nol ke alt40, slot40 bertahan.
    script(c,
           {"mutasi(mode=12)",
            "engine=ENGALT,offset=64,slot40=FREE,slot80=FREEALT,"
            "alt40=NULL,alt80=FREE,",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"
            "engine=ENGALT,"},
           {"asing"}, "w163 rx mutasi 12", [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13 heap->alt / 14 instanced=7 /
    // 16 byte free / 17 byte heap di sink pertama.
    script(c,
           {"mutasi(mode=13)", "RxHeapDestroy[sink](heap=HEAPALT,",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"},
           {"asing"}, "w163 rx mutasi 13", [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=14)",
            "RxHeapDestroy[sink](heap=HEAP,inst=7,",
            "state free=1 heap=1 ret=1 inst=0,"},
           {"asing"}, "w163 rx mutasi 14", [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
    script(c, {"mutasi(mode=16)", "state free=1 heap=1 ret=1 "},
           {"asing"}, "w163 rx mutasi 16", [&](int side) {
               g_pre.mutateMode = 16;
               invoke(side);
           });
    script(c, {"mutasi(mode=17)", "state free=1 heap=1 ret=1 "},
           {"asing"}, "w163 rx mutasi 17", [&](int side) {
               g_pre.mutateMode = 17;
               invoke(side);
           });
    // Reentransi 15 di RwFreeListDestroy: dalam
    // jalan penuh, luar RxHeapDestroy(NULL).
    script(c,
           {"mutasi(mode=15)", "reentransi-selesai",
            "RxHeapDestroy[sink](heap=NULL,",
            "state free=2 heap=2 ret=1 inst=0,heap=NULL,"
            "engine=ENG,offset=64,slot40=NULL,"},
           {"asing"}, "w163 rx reentransi 15",
           [&](int side) {
               g_pre.mutateMode = 15;
               invoke(side);
           });
    // Mutasi di RxHeapDestroy: 21 heap alt ditimpa
    // nullptr, 22 instanced=9 ditimpa 0, 23 slot
    // sentinel bertahan, 25/26 offset/engine
    // diganti tanpa efek.
    script(c,
           {"mutasi(mode=21)",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"},
           {"asing"}, "w163 rx mutasi 21", [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=22)",
            "state free=1 heap=1 ret=1 inst=0,"},
           {"asing"}, "w163 rx mutasi 22", [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=23)",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"
            "engine=ENG,offset=64,slot40=SENTINEL,"},
           {"asing"}, "w163 rx mutasi 23", [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=25)",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"
            "engine=ENG,offset=128,slot40=NULL,slot80=FREEALT,"},
           {"asing"}, "w163 rx mutasi 25", [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=26)",
            "state free=1 heap=1 ret=1 inst=0,heap=NULL,"
            "engine=ENGALT,offset=64,slot40=NULL,"},
           {"asing"}, "w163 rx mutasi 26", [&](int side) {
               g_pre.mutateMode = 26;
               invoke(side);
           });
    // Reentransi 24 di RxHeapDestroy: dalam
    // FreeList(NULL) + Heap(HEAP lagi).
    script(c,
           {"mutasi(mode=24)", "reentransi-selesai",
            "RwFreeListDestroy[sink](freeList=NULL,",
            "state free=2 heap=2 ret=1 inst=0,heap=NULL,"},
           {"asing"}, "w163 rx reentransi 24",
           [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
}

void runOal(dt::Ctx& c) {
    g_curClaim = kOal;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpOalState();
    };
    // Dasar type=2 processed=2: get(0x1234,0x1016,
    // inVal 0 stack) lalu 2x unqueue(inVal 0,
    // tulis diabaikan)+queue(BUF+12,0xBEEF),
    // curState 0x5678 -> 0.
    script(c,
           {"alGetSourcei[sink](source=00001234,param=00001016,"
            "value=STACK,inVal=0,write=2,sourceId=00001234,"
            "type=2,curState=0,",
            "alSourceUnqueueBuffers[sink](source=00001234,n=1,"
            "buffers=STACK,inVal=00000000,write=0000b001,",
            "alSourceQueueBuffers[sink](source=00001234,n=1,"
            "buffers=BUF+12,bufVal=0000beef,",
            "write=0000b002,",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=2,curState=0,oalBuffer=BUF,"},
           {"asing", "RwFreeListDestroy[sink]"},
           "w163 oal dasar", [&](int side) {
               g_pre.processed = 2;
               invoke(side);
           });
    // Type != 2 (0/1/3/-1): tanpa sink, curState
    // tetap di-nol-kan; oalBuffer null aman di sini.
    script(c,
           {"state get=0 unq=0 queue=0 sourceId=00001234,"
            "type=0,curState=0,",
            "type=1,curState=0,", "type=3,curState=0,",
            "type=-1,curState=0,oalBuffer=NULL,"},
           {"asing", "[sink]"}, "w163 oal type varian",
           [&](int side) {
               setU32At(g_src[side], 0x10, 0u);
               invoke(side);
               seedAll(side);
               setU32At(g_src[side], 0x10, 1u);
               invoke(side);
               seedAll(side);
               setU32At(g_src[side], 0x10, 3u);
               invoke(side);
               seedAll(side);
               setU32At(g_src[side], 0x10, 0xFFFFFFFFu);
               setPtrAt(g_src[side], 0x18, nullptr);
               invoke(side);
           });
    // Processed 0 / 1 / 3 tepat sebanyak itu;
    // oalBuffer null aman processed=0.
    script(c,
           {"write=0,", "state get=1 unq=0 queue=0 ",
            "oalBuffer=NULL,", "write=1,",
            "state get=2 unq=1 queue=1 ", "write=3,",
            "state get=3 unq=4 queue=4 "},
           {"asing"}, "w163 oal processed varian",
           [&](int side) {
               g_pre.processed = 0;
               setPtrAt(g_src[side], 0x18, nullptr);
               invoke(side);
               seedAll(side);
               g_pre.processed = 1;
               invoke(side);
               seedAll(side);
               g_pre.processed = 3;
               invoke(side);
           });
    // Perekam tidak menulis processed: stack awal
    // 0 kedua sisi -> tanpa loop.
    script(c,
           {"inVal=0,write=-1,", "state get=1 unq=0 queue=0 "},
           {"asing", "alSourceUnqueueBuffers[sink]"},
           "w163 oal noWrite", [&](int side) {
               g_pre.processed = 5;
               g_pre.noWrite = true;
               invoke(side);
           });
    // SourceId 0/0xFFFFFFFF + bufferId 0 diteruskan
    // apa adanya.
    script(c,
           {"alGetSourcei[sink](source=00000000,",
            "alSourceQueueBuffers[sink](source=00000000,n=1,"
            "buffers=BUF+12,bufVal=00000000,",
            "alGetSourcei[sink](source=ffffffff,",
            "state get=2 unq=2 queue=2 "},
           {"asing"}, "w163 oal id varian", [&](int side) {
               setU32At(g_src[side], 0xC, 0u);
               setU32At(g_buf[side], 0xC, 0u);
               g_pre.processed = 1;
               invoke(side);
               seedAll(side);
               setU32At(g_src[side], 0xC, 0xFFFFFFFFu);
               g_pre.processed = 1;
               invoke(side);
           });
    // Mutasi di alGetSourcei (sesudah tulis
    // processed=2): 31 type=0 loop tetap jalan,
    // 32 sourceId baru dipakai unqueue/queue,
    // 33 buffer alt di-queue, 34 curState=55
    // bertahan.
    script(c,
           {"mutasi(mode=31)", "type=0,curState=0,",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=0,curState=0,"},
           {"asing"}, "w163 oal mutasi 31", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 31;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=32)",
            "alSourceUnqueueBuffers[sink](source=00009999,",
            "alSourceQueueBuffers[sink](source=00009999,",
            "state get=1 unq=2 queue=2 sourceId=00009999,"},
           {"asing"}, "w163 oal mutasi 32", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 32;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=33)",
            "buffers=BUFALT+12,bufVal=0000f00d,",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=2,curState=0,oalBuffer=BUFALT,"},
           {"asing"}, "w163 oal mutasi 33", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 33;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=34)", "curState=55,",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=2,curState=55,"},
           {"asing"}, "w163 oal mutasi 34", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 34;
               invoke(side);
           });
    // Reentransi 35 di alGetSourcei processed=1:
    // dalam+luar masing-masing 1 unqueue/queue.
    script(c,
           {"mutasi(mode=35)", "reentransi-selesai",
            "state get=2 unq=2 queue=2 "},
           {"asing"}, "w163 oal reentransi 35",
           [&](int side) {
               g_pre.processed = 1;
               g_pre.mutateMode = 35;
               invoke(side);
           });
    // Mutasi di unqueue pertama: 41 queue memakai
    // buffer alt, 42 queue sourceId baru, 43
    // type=0 loop lanjut, 44 curState=55, 46 byte
    // buffer ditukar.
    script(c,
           {"mutasi(mode=41)",
            "buffers=BUFALT+12,bufVal=0000f00d,",
            "state get=1 unq=2 queue=2 "},
           {"asing"}, "w163 oal mutasi 41", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 41;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=42)",
            "alSourceQueueBuffers[sink](source=00009999,",
            "alSourceUnqueueBuffers[sink](source=00009999,",
            "state get=1 unq=2 queue=2 sourceId=00009999,"},
           {"asing"}, "w163 oal mutasi 42", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 42;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=43)",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=0,curState=0,"},
           {"asing"}, "w163 oal mutasi 43", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 43;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=44)",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=2,curState=55,"},
           {"asing"}, "w163 oal mutasi 44", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 44;
               invoke(side);
           });
    script(c, {"mutasi(mode=46)", "state get=1 unq=1 queue=1 "},
           {"asing"}, "w163 oal mutasi 46", [&](int side) {
               g_pre.processed = 1;
               g_pre.mutateMode = 46;
               invoke(side);
           });
    // Reentransi 45 di unqueue processed=1.
    script(c,
           {"mutasi(mode=45)", "reentransi-selesai",
            "state get=2 unq=2 queue=2 "},
           {"asing"}, "w163 oal reentransi 45",
           [&](int side) {
               g_pre.processed = 1;
               g_pre.mutateMode = 45;
               invoke(side);
           });
    // Mutasi di queue pertama processed=2: 51
    // iterasi kedua buffer alt, 52 sourceId baru,
    // 54 curState=55, 55 type=0 loop lanjut.
    script(c,
           {"mutasi(mode=51)",
            "buffers=BUFALT+12,bufVal=0000f00d,",
            "state get=1 unq=2 queue=2 "},
           {"asing"}, "w163 oal mutasi 51", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 51;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=52)",
            "alSourceUnqueueBuffers[sink](source=00009999,",
            "state get=1 unq=2 queue=2 sourceId=00009999,"},
           {"asing"}, "w163 oal mutasi 52", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 52;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=54)",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=2,curState=55,"},
           {"asing"}, "w163 oal mutasi 54", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 54;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=55)",
            "state get=1 unq=2 queue=2 sourceId=00001234,"
            "type=0,curState=0,"},
           {"asing"}, "w163 oal mutasi 55", [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 55;
               invoke(side);
           });
    // Reentransi 53 di queue pertama processed=2:
    // dalam get+2 pasang, luar lanjut iterasi 2
    // (total get=2 unq=4 queue=4).
    script(c,
           {"mutasi(mode=53)", "reentransi-selesai",
            "state get=2 unq=4 queue=4 "},
           {"asing"}, "w163 oal reentransi 53",
           [&](int side) {
               g_pre.processed = 2;
               g_pre.mutateMode = 53;
               invoke(side);
           });
}

} // namespace wave163

// ------------------------------------------------------------- case
DT_TEST(wave163, w163_rx_pipeline_close,
        "_Z16_rxPipelineClosev") {
    using namespace wave163;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runRx(c);
    saved.restore();
}

DT_TEST(wave163, w163_oal_source_update,
        "_ZN9OALSource6UpdateEv") {
    using namespace wave163;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runOal(c);
    saved.restore();
}
