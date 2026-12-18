// Differential A/B wave 166: audit ulang sisa
// sesudah wave165 menilai ulang kantong
// blanket-label (preseden wave140-165) dan
// jujur -- CColStore::LoadCol(int, const char*)
// (96, TU asal Collision/ColStore.cpp, rev
// source/game/Collision/ColStore.cpp) +
// CColStore::LoadAllCollision (108, TU asal
// sama, rev sama) = 2 simbol, 204 byte, 2
// badan, 2 case. HEAD 60a5563 (wave165),
// verified 12.636/18.265 (69,18%), cases
// 15.365, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.299 baris / 1.275 nama
// unik / 886.256 byte, semuanya `reversed`;
// sesudah file ini 1.297 / 1.273 / 886.052,
// cases 15.365 -> 15.367. Rekonsiliasi: klaim
// DT_TEST menutup 16.966 baris (12.636 verified
// + 4.330 reversed menunggu lulus perangkat);
// sesudah file ini 16.968 (12.636 + 4.332).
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
// blanket ColStore di daftar hindari wave39-165;
// keduanya hanya kandidat wave165, tidak pernah
// ditolak per simbol direct-bl/gate): kedua
// badan adalah daun pool yang sama
// (ms_pColPool), bukan orkestrasi CColStore.
// LoadCol: def = byteMap[slot] < 0 ? nullptr :
// &objects[slot] (stride ColDef 0x2C, slot
// sxtw, def dihitung SEBELUM sink), tepat 1
// sink PLT LoadCollisionFile(name, (uint8)slot),
// lalu def->loaded (byte +0x28) = 1 tanpa
// syarat -- byteMap negatif berarti strb ke
// 0x28 (crash, tidak diskrip), hasil sink
// diabaikan. LoadAllCollision: loop i=1..254
// (0 dan 255 tidak pernah dikunjungi),
// byteMap[i] < 0 lewati, selain itu tepat 3
// sink PLT berurutan RequestModel(i+25000, 16),
// LoadAllRequestedModels(1), RemoveModel
// (i+25000); objects tidak dibaca badan ini,
// hasil sink diabaikan. Seluruh kedua badan
// teramati persis di perekam GOT kedua DSO +
// global ms_pColPool di-seed in-place per sisi
// + fabrikasi pool/objects/byteMap per sisi
// (2 pool per sisi untuk mutasi tukar).
// Isi seberang sink (LoadCollisionFile/
// RequestModel/LoadAllRequestedModels/
// RemoveModel sungguhan, termasuk hasil kembali
// preset perekam yang diabaikan badan) tidak
// diklaim.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix gelombang ini (TERAMATI disasm/dynsym/
// relokasi libGTASA.so ab39a4ce di samptest,
// alamat+ukuran sama ledger; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini
// + kompilasi NDK clang -O2 -fPIC TU rev
// ColStore.cpp): orig LoadCol 0x3A573C: x8=[GOT
// 0x850CD0 -> ms_pColPool 0x976090], x9=[x8],
// x11=[[x9+8] byteMap + sxtw(slot)] ldrsb,
// tbnz bit31 -> x19=0; selain itu x19=[x9]
// objects + slot*0x2C; x0=name, w1=slot, bl PLT
// LoadCollisionFile mangled (JUMP_SLOT 0x840FA0
// -> 0x5522DC); strb 1,[x19+0x28]. Rev badan
// 0x60 byte urutan sama persis. Orig
// LoadAllCollision 0x3A6504: x21=GOT slot
// ms_pColPool yang sama, w20=1, w22=25000; per
// iterasi x8=[x21] pool dimuat ulang, ldrsb
// byteMap[i], tbnz bit31 lewati; w0=i+25000
// w1=16 bl PLT RequestModel (JUMP_SLOT 0x8420B0
// -> 0x3949E0), w0=1 bl PLT
// LoadAllRequestedModels (JUMP_SLOT 0x848CB8 ->
// 0x396B28), w0=i+25000 bl PLT RemoveModel
// (JUMP_SLOT 0x83F108 -> 0x391FF0); i++ cmp 0xff
// b.ne. Rev badan 0x78 byte sama urutan sink/
// batas loop; satu beda jadwal muat: rev
// memuat ulang ptr pool sesudah ketiga sink
// iterasi bukan-lewati dan memakai ptr cache
// melewati iterasi lewati, orig memuat ulang
// tiap iterasi -- tidak teramati beda karena
// ptr pool hanya bisa berubah di sink perekam
// (sesudah itu rev memuat ulang sebelum cek
// berikutnya; iterasi lewati tanpa sink), dan
// byteMap ptr dibaca segar dari struct pool
// tiap iterasi di kedua sisi; mutasi 23/24
// membuktikan jalur tukar itu. Sink GOT diganti
// perekam kedua DSO (rev dicoba nama rev_ +
// nama polos/mangled, semua slot bernama itu
// dipatch dan dipulihkan sesudah case; kode
// lain pemakai slot tidak jalan selama case
// kecuali kode test sendiri yang berbagi slot
// rev -- perekam bukan-klaim mengembalikan
// preset skrip, di luar klaim; setup gagal
// eksplisit bila slot/global rev hilang, slot
// GOT data/fungsi orig tidak menunjuk target
// ledger, slot polos ms_pColPool di DSO rev
// menunjuk storage selain rev, atau fn orig
// bukan base+alamat ledger persis). Global orig
// di-seed in-place base+0x976090, bukan slotnya
// yang dipatch; rev via revNamedFn
// rev__ZN9CColStore11ms_pColPoolE; nilai global
// kedua sisi disimpan dan dipulihkan utuh
// sesudah case. Asimetri dinyatakan: alamat
// storage global dan fabrikasi berbeda antar
// sisi secara inheren, perekam hanya mencatat
// tag pool/fabrikasi + isi/hash persis. Oracle
// log+state persis + model-check hadir/absen
// per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode pertama, pada fabrikasi klaim yang sedang
// jalan; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): LoadCol -- 11
// byteMap[slot] ditukar 0x80 di sink (def sudah
// dihitung, loaded tetap 1), 12 loaded+required
// ditukar 0xAB/0xCD di sink (loaded ditimpa 1,
// required bertahan), 13 global pool ditukar
// pool kedua di sink (loaded ditulis def pool
// pertama), 14 ptr objects pool pertama ditukar
// di sink (loaded tetap objects lama), 15 ptr
// byteMap ditukar di sink (tanpa efek), 16
// reentransi klaim yang sama slot sama di sink,
// 17 reentransi slot+1 di sink. LoadAll -- 21
// byteMap[2] dibuka di RequestModel pertama
// (i=2 ikut dikunjungi), 22 byteMap[3] ditutup
// di RequestModel pertama (i=3 dilewati), 23
// global pool ditukar pool kedua di
// RequestModel pertama (iterasi berikut byteMap
// pool kedua), 24 ptr byteMap pool pertama
// ditukar di RequestModel pertama (iterasi
// berikut byteMap baru), 25 ptr objects ditukar
// (badan tidak membacanya), 26 reentransi di
// RequestModel, 27 byteMap[2] dibuka di
// LoadAllRequestedModels pertama, 28 byteMap[3]
// ditutup di RemoveModel pertama, 29 reentransi
// di LoadAllRequestedModels, 30 reentransi di
// RemoveModel. Jadwal/reload lain tidak
// diskrip.
// Yang ditolak gelombang ini:
// CStreaming::MakeSpaceFor 108 (direct bl
// RemoveLeastUsedModel 0x397C70 se-TU + tail
// direct b DeleteRwObjectsBehindCamera
// 0x3984F0 -- direct-bl tidak diklaim; kandidat
// blanket wave165, kini ditolak per simbol) +
// CPlantMgr::_ColEntityCache_Add 112 (direct bl
// CPlantColEntEntry::AddEntry 0x38FFD8 se-TU --
// direct-bl tidak diklaim; kandidat blanket
// wave165, kini ditolak per simbol),
// OALSource::SetZero 108 + SetVolume 108
// (direct-bl, ditolak per simbol wave165, tetap
// tanpa alasan baru), TextureDatabaseRuntime::
// FullyLoad 164 + CAEAudioHardware::Service 172
// (direct-bl, ditolak wave161), CWorld::
// SetWorldOnFire 140 (wave159), CGlass::
// WindowRespondsToExplosion 144 (tail direct,
// wave157), RenderQueue::Initialize 144
// (wave156), Pump_SwapBuffers 88 +
// SetupRoadsignAtomic 84 (wave154), CdStreamOpen
// 148 (mahal loop/OOB) / CdStreamRemoveImages
// 172 / CdStreamShutdown 172 / CdStreamRead
// 200, CPlayerInfo Clear 260 /
// StreamParachuteWeapon 296 / Save 332 /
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
// hindari wave39-165 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL selain OALSource::Update wave163,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers/Initialize selain
// badan daun rqShutdown wave151 + Kill wave155,
// CdStream selain Sync wave156/CStreaming
// sebagai klaim -- MakeSpaceFor kini ditolak
// per simbol direct-bl di atas,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader selain kandidat emu_ClearAltRender
// Target di bawah, InteriorShop/BreakObject
// selain BreakablePluginAttach wave158 +
// Destructor wave160/clouds/fluff selain badan
// daun Shutdown wave152, Rs*/skeleton,
// baintogl/basprigl, RQES2Texture/Shader selain
// kandidat rqTargetDelete di bawah, CGlass/
// C3dMarkers/CMirrors selain badan daun wave152/
// 161/164/165, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151 --
// _ColEntityCache_Add kini ditolak per simbol
// direct-bl di atas, WaterLevel selain badan
// daun wave160-162, CFileLoader, CAEAudio
// Hardware selain PauseAllSounds wave154, p2core
// selain _rxPipelineClose wave163, MP3Bank,
// AEStream selain Pause wave159, ColStore/
// IplStore selain AddCollisionNeededAtPosn
// wave150 + kedua badan daun ini, Shopping, D0
// deleting-dtor, CRope/CRopes selain Remove
// wave157, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo selain badan
// daun wave150-153/156, Fire selain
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
// kantong wave92-165 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.297
// ala wave92/111/114/117-166; CStreaming::
// MakeSpaceFor 108 + CPlantMgr::
// _ColEntityCache_Add 112 tetap ditolak
// direct-bl per simbol gelombang ini tanpa
// alasan baru, OALSource::SetZero 108 +
// SetVolume 108 tetap ditolak direct-bl per
// simbol wave165 tanpa alasan baru,
// TextureDatabaseRuntime::FullyLoad 164 +
// CAEAudioHardware::Service 172 tetap ditolak
// direct-bl per simbol wave161 tanpa alasan
// baru, SetWorldOnFire 140 +
// WindowRespondsToExplosion 144 +
// RenderQueue::Initialize 144 + Pump_SwapBuffers
// 88 + SetupRoadsignAtomic 84 tetap ditolak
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
// dinilai gelombang ini): emu_ClearAltRender
// Target 108, RQ_Command_rqTargetDelete 112.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit
// 8912, CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: byteMap[slot] negatif di LoadCol
// (def null, sink tetap dipanggil lalu strb ke
// 0x28 crash -- tidak diskrip), slot jauh di
// luar fabrikasi (OOB baca byteMap/tulis loaded
// -- hanya slot dalam guard fabrikasi
// -16..367 yang diskrip), ms_pColPool null
// (deref crash kedua badan), isi seberang sink
// tidak diklaim (perekam menggantikannya; sink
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
//   w166_colstore_load_col
//     _ZN9CColStore7LoadColEiPKc 0x3A573C
//   w166_colstore_load_all_collision
//     _ZN9CColStore16LoadAllCollisionEv 0x3A6504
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

namespace wave166 {

constexpr int kGuard = 16;
constexpr int kCap = 384; // indeks -16..367
constexpr size_t kDefSize = 0x2C;
constexpr size_t kPoolSize = 0x20;
enum Claim { kLoadCol = 0, kLoadAll = 1 };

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

alignas(8) static unsigned char g_pool[2][2][kPoolSize];
alignas(8) static unsigned char g_objects[2][2][kCap * kDefSize];
static unsigned char g_byteMap[2][2][kCap];
void** g_poolGlobal[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kLoadCol;
int32_t g_curSlot = 1;
const char* g_curName = "col/a.col";

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_loadFileCount = 0, g_requestCount = 0,
    g_loadAllCount = 0, g_removeCount = 0;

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
unsigned char* objectsPtr(int side, int pool) {
    return g_objects[side][pool] + kGuard * kDefSize;
}
unsigned char* byteMapPtr(int side, int pool) {
    return g_byteMap[side][pool] + kGuard;
}
void setBM(int side, int pool, int idx, unsigned char v) {
    byteMapPtr(side, pool)[idx] = v;
}
unsigned char* defPtr(int side, int pool, int idx) {
    return objectsPtr(side, pool) + idx * (int)kDefSize;
}

void seedAll(int side) {
    for (int pool = 0; pool < 2; ++pool) {
        fillPattern(g_pool[side][pool], kPoolSize, 61 + pool);
        fillPattern(g_objects[side][pool], kCap * kDefSize,
                    67 + pool);
        std::memset(g_byteMap[side][pool], 0x80, kCap);
        setPtrAt(g_pool[side][pool], 0x00,
                 objectsPtr(side, pool));
        setPtrAt(g_pool[side][pool], 0x08,
                 byteMapPtr(side, pool));
        setU32At(g_pool[side][pool], 0x10, 255);
        setU32At(g_pool[side][pool], 0x14, 7);
        g_pool[side][pool][0x18] = 1;
    }
    if (g_poolGlobal[side])
        *g_poolGlobal[side] = g_pool[side][0];
    g_curSlot = 1;
    g_curName = "col/a.col";
}
std::string poolTag(const void* p) {
    if (!p) return "NULL";
    for (int pool = 0; pool < 2; ++pool) {
        if (p == g_pool[g_side][pool])
            return "POOL" + num(pool);
        if (p == objectsPtr(g_side, pool))
            return "OBJ" + num(pool);
        if (p == byteMapPtr(g_side, pool))
            return "BM" + num(pool);
    }
    return "asing";
}
std::string snap() {
    std::string s =
        "global=" +
        poolTag(g_poolGlobal[g_side] ? *g_poolGlobal[g_side]
                                     : nullptr);
    for (int pool = 0; pool < 2; ++pool) {
        s += ",pool" + num(pool) + ".objects=" +
             poolTag(ptrAt(g_pool[g_side][pool], 0x00)) +
             ",pool" + num(pool) + ".byteMap=" +
             poolTag(ptrAt(g_pool[g_side][pool], 0x08)) +
             ",pool" + num(pool) + "Tail=" +
             hashBytes(g_pool[g_side][pool] + 0x10,
                       kPoolSize - 0x10) +
             ",bmHash" + num(pool) + "=" +
             hashBytes(g_byteMap[g_side][pool], kCap) +
             ",objHash" + num(pool) + "=" +
             hashBytes(g_objects[g_side][pool],
                       kCap * kDefSize);
    }
    if (g_curSlot >= -kGuard && g_curSlot < kCap - kGuard)
        s += ",loadedCur=" +
             hex32(u32At(defPtr(g_side, 0, g_curSlot), 0x28));
    return s;
}
void dumpState() {
    out("state loadFile=" + num(g_loadFileCount) +
        " request=" + num(g_requestCount) +
        " loadAll=" + num(g_loadAllCount) +
        " remove=" + num(g_removeCount) + " " + snap());
}
void invokeClaim() {
    g_inClaim = true;
    if (g_curClaim == kLoadCol) {
        using Fn = void (*)(int32_t, const char*);
        reinterpret_cast<Fn>(g_claimFn[kLoadCol][g_side])(
            g_curSlot, g_curName);
    } else {
        using Fn = void (*)();
        reinterpret_cast<Fn>(g_claimFn[kLoadAll][g_side])();
    }
    g_inClaim = false;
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
    case 11: setBM(g_side, 0, g_curSlot, 0x80); break;
    case 12:
        defPtr(g_side, 0, g_curSlot)[0x28] = 0xAB;
        defPtr(g_side, 0, g_curSlot)[0x29] = 0xCD;
        break;
    case 13:
    case 23:
        *g_poolGlobal[g_side] = g_pool[g_side][1];
        break;
    case 14:
    case 25:
        setPtrAt(g_pool[g_side][0], 0x00,
                 objectsPtr(g_side, 1));
        break;
    case 15:
    case 24:
        setPtrAt(g_pool[g_side][0], 0x08,
                 byteMapPtr(g_side, 1));
        break;
    case 21:
    case 27: setBM(g_side, 0, 2, 0); break;
    case 22:
    case 28: setBM(g_side, 0, 3, 0x80); break;
    case 16: case 26: case 29: case 30: {
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    }
    case 17: {
        ++g_curSlot;
        invokeClaim();
        --g_curSlot;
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

int rec_LoadCollisionFile(const char* name,
                          unsigned char slot) {
    if (!recActive()) return 0;
    ++g_loadFileCount;
    g_inRecorder = true;
    out(std::string("LoadCollisionFile[sink](name=") +
        (name ? std::string("\"") + name + "\""
              : std::string("NULL")) +
        ",slot=" + num(slot) + ",ret=1379," + snap() + ")");
    g_inRecorder = false;
    if (g_loadFileCount == 1)
        tryMutate({11, 12, 13, 14, 15, 16, 17});
    return 1379;
}
int rec_RequestModel(int model, int flags) {
    if (!recActive()) return 0;
    ++g_requestCount;
    g_inRecorder = true;
    out("RequestModel[sink](model=" + num(model) +
        ",flags=" + num(flags) + ",ret=1031," + snap() + ")");
    g_inRecorder = false;
    if (g_requestCount == 1)
        tryMutate({21, 22, 23, 24, 25, 26});
    return 1031;
}
int rec_LoadAllRequestedModels(int arg) {
    if (!recActive()) return 0;
    ++g_loadAllCount;
    g_inRecorder = true;
    out("LoadAllRequestedModels[sink](arg=" + num(arg) +
        ",ret=1193," + snap() + ")");
    g_inRecorder = false;
    if (g_loadAllCount == 1) tryMutate({27, 29});
    return 1193;
}
int rec_RemoveModel(int model) {
    if (!recActive()) return 0;
    ++g_removeCount;
    g_inRecorder = true;
    out("RemoveModel[sink](model=" + num(model) +
        ",ret=1021," + snap() + ")");
    g_inRecorder = false;
    if (g_removeCount == 1) tryMutate({28, 30});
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
        "_ZN9CColStore7LoadColEiPKc",
        "_ZN9CColStore16LoadAllCollisionEv"};
    const uintptr_t addr[2] = {0x3A573Cu, 0x3A6504u};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w166 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w166 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat ledger,
    // rev rev_<mangled>; slot GOT data orig harus
    // menunjuk storage itu sebelum di-seed.
    const char* gname = "_ZN9CColStore11ms_pColPoolE";
    g_poolGlobal[0] =
        reinterpret_cast<void**>(base + 0x976090u);
    g_poolGlobal[1] = reinterpret_cast<void**>(
        c.revNamedFn((std::string("rev_") + gname).c_str()));
    if (!g_poolGlobal[1]) ok = false;
    if (*reinterpret_cast<void**>(base + 0x850CD0u) !=
        reinterpret_cast<void*>(g_poolGlobal[0]))
        ok = false;
    c.check(ok, "w166 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    // Slot GOT fungsi orig harus menunjuk target
    // ledger persis sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x840FA0u) ==
             reinterpret_cast<void*>(base + 0x5522DCu) &&
         *reinterpret_cast<void**>(base + 0x8420B0u) ==
             reinterpret_cast<void*>(base + 0x3949E0u) &&
         *reinterpret_cast<void**>(base + 0x848CB8u) ==
             reinterpret_cast<void*>(base + 0x396B28u) &&
         *reinterpret_cast<void**>(base + 0x83F108u) ==
             reinterpret_cast<void*>(base + 0x391FF0u);
    c.check(ok, "w166 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    // Slot GOT data ms_pColPool: orig nama polos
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
                reinterpret_cast<void*>(g_poolGlobal[0]))
                ok = false;
        }
        const std::string revName =
            std::string("rev_") + gname;
        for (void** slot : findGotSlots(g_claimFn[0][1],
                                        revName.c_str())) {
            ++foundRev;
            if (*slot !=
                reinterpret_cast<void*>(g_poolGlobal[1]))
                ok = false;
        }
        for (void** slot :
             findGotSlots(g_claimFn[0][1], gname)) {
            if (*slot !=
                reinterpret_cast<void*>(g_poolGlobal[1]))
                ok = false;
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
    }
    c.check(ok, "w166 slot GOT data global kedua DSO");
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
    requireSink({"_ZN11CFileLoader17LoadCollisionFileEPKch"},
                reinterpret_cast<void*>(
                    &rec_LoadCollisionFile),
                "w166 slot GOT LoadCollisionFile");
    requireSink({"_ZN10CStreaming12RequestModelEii"},
                reinterpret_cast<void*>(&rec_RequestModel),
                "w166 slot GOT RequestModel");
    requireSink({"_ZN10CStreaming22LoadAllRequestedModelsEb"},
                reinterpret_cast<void*>(
                    &rec_LoadAllRequestedModels),
                "w166 slot GOT LoadAllRequestedModels");
    requireSink({"_ZN10CStreaming11RemoveModelEi"},
                reinterpret_cast<void*>(&rec_RemoveModel),
                "w166 slot GOT RemoveModel");
    c.check(ok, "w166 GOT patch wave166");
    return ok;
}

struct SavedGlobals {
    void* pool[2];
    void save() {
        for (int side = 0; side < 2; ++side)
            pool[side] = *g_poolGlobal[side];
    }
    void restore() {
        for (int side = 0; side < 2; ++side)
            *g_poolGlobal[side] = pool[side];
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
        g_loadFileCount = g_requestCount = g_loadAllCount =
            g_removeCount = 0;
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

void runLoadCol(dt::Ctx& c) {
    g_curClaim = kLoadCol;
    auto invoke = [&](int side, int32_t slot,
                      const char* name) {
        g_curSlot = slot;
        g_curName = name;
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int lf) {
        return "state loadFile=" + num(lf) +
               " request=0 loadAll=0 remove=0 ";
    };
    // Dasar slot 1: 1 sink name/slot persis,
    // loaded 1; panggilan kedua sink lagi.
    script(c,
           {"LoadCollisionFile[sink](name=\"col/a.col\","
            "slot=1,ret=1379,",
            counts(2), "global=POOL0,", "loadedCur=01"},
           {"asing"},
           "w166 loadcol dasar",
           [&](int side) {
               setBM(side, 0, 1, 0);
               invoke(side, 1, "col/a.col");
               invoke(side, 1, "col/a.col");
           });
    // Slot varian dalam guard fabrikasi: 0, 254,
    // 255, 300 (arg uint8 44), -1 (255), -16
    // (240); loaded tiap def 1 (hash objects).
    script(c,
           {"slot=0,", "slot=254,", "slot=255,", "slot=44,",
            "slot=240,", counts(6), "loadedCur=01"},
           {"asing"},
           "w166 loadcol slot varian",
           [&](int side) {
               for (int slot : {0, 254, 255, 300, -1, -16}) {
                   setBM(side, 0, slot, 0);
                   invoke(side, slot, "col/b.col");
               }
           });
    // Nama kosong / null / panjang diteruskan
    // persis ke sink.
    script(c,
           {"name=\"\",slot=2,", "name=NULL,slot=2,",
            "name=\"col/panjang-sekali/nama.col\",slot=2,",
            counts(3)},
           {"asing"},
           "w166 loadcol nama",
           [&](int side) {
               setBM(side, 0, 2, 0);
               invoke(side, 2, "");
               invoke(side, 2, nullptr);
               invoke(side, 2, "col/panjang-sekali/nama.col");
           });
    // byteMap 0x01/0x7f bukan-negatif: def ada.
    // loaded preset 0xAB ditimpa 1.
    script(c,
           {counts(3), "loadedCur=01"},
           {"asing"},
           "w166 loadcol bytemap nilai",
           [&](int side) {
               setBM(side, 0, 3, 0x01);
               invoke(side, 3, "col/c.col");
               setBM(side, 0, 4, 0x7F);
               invoke(side, 4, "col/c.col");
               setBM(side, 0, 5, 0);
               defPtr(side, 0, 5)[0x28] = 0xAB;
               invoke(side, 5, "col/c.col");
           });
    // Mutasi 11 byteMap ditutup di sink: def
    // sudah dihitung, loaded tetap 1. Mutasi 12
    // loaded/required ditukar di sink: loaded
    // ditimpa 1, required 0xCD bertahan.
    script(c,
           {"mutasi(mode=11)", counts(1), "loadedCur=01"},
           {"asing"},
           "w166 loadcol mutasi 11",
           [&](int side) {
               setBM(side, 0, 6, 0);
               g_pre.mutateMode = 11;
               invoke(side, 6, "col/d.col");
           });
    script(c,
           {"mutasi(mode=12)", counts(1), "loadedCur=01cd"},
           {"asing"},
           "w166 loadcol mutasi 12",
           [&](int side) {
               setBM(side, 0, 6, 0);
               g_pre.mutateMode = 12;
               invoke(side, 6, "col/d.col");
           });
    // Mutasi 13 global pool ditukar di sink:
    // loaded ditulis def pool pertama, global
    // akhir POOL1. Mutasi 14 ptr objects ditukar:
    // loaded tetap objects lama. Mutasi 15 ptr
    // byteMap ditukar: tanpa efek.
    script(c,
           {"mutasi(mode=13)", counts(1), "global=POOL1,",
            "loadedCur=01"},
           {"asing"},
           "w166 loadcol mutasi 13",
           [&](int side) {
               setBM(side, 0, 6, 0);
               setBM(side, 1, 6, 0);
               g_pre.mutateMode = 13;
               invoke(side, 6, "col/d.col");
           });
    script(c,
           {"mutasi(mode=14)", counts(1),
            "pool0.objects=OBJ1,", "loadedCur=01"},
           {"asing"},
           "w166 loadcol mutasi 14",
           [&](int side) {
               setBM(side, 0, 6, 0);
               g_pre.mutateMode = 14;
               invoke(side, 6, "col/d.col");
           });
    script(c,
           {"mutasi(mode=15)", counts(1),
            "pool0.byteMap=BM1,", "loadedCur=01"},
           {"asing"},
           "w166 loadcol mutasi 15",
           [&](int side) {
               setBM(side, 0, 6, 0);
               g_pre.mutateMode = 15;
               invoke(side, 6, "col/d.col");
           });
    // Reentransi slot sama / slot+1 di sink:
    // bersarang sink lagi + loaded, luar loaded
    // lagi; total 2 sink.
    script(c,
           {"mutasi(mode=16)", "reentransi-selesai",
            counts(2), "loadedCur=01"},
           {"asing"},
           "w166 loadcol reentransi sama",
           [&](int side) {
               setBM(side, 0, 7, 0);
               g_pre.mutateMode = 16;
               invoke(side, 7, "col/e.col");
           });
    script(c,
           {"mutasi(mode=17)", "reentransi-selesai",
            "slot=7,", "slot=8,", counts(2),
            "loadedCur=01"},
           {"asing"},
           "w166 loadcol reentransi slot+1",
           [&](int side) {
               setBM(side, 0, 7, 0);
               setBM(side, 0, 8, 0);
               g_pre.mutateMode = 17;
               invoke(side, 7, "col/e.col");
           });
}

void runLoadAll(dt::Ctx& c) {
    g_curClaim = kLoadAll;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    auto counts = [](int rq, int la, int rm) {
        return "state loadFile=0 request=" + num(rq) +
               " loadAll=" + num(la) + " remove=" + num(rm) +
               " ";
    };
    // Kosong: hanya slot 0 + 255 terbuka (di luar
    // loop 1..254), tanpa sink.
    script(c,
           {counts(0, 0, 0), "global=POOL0,"},
           {"[sink]"},
           "w166 loadall kosong",
           [&](int side) {
               setBM(side, 0, 0, 0);
               setBM(side, 0, 255, 0);
               invoke(side);
           });
    // Sparse 1/2/3(0x7f)/254: triple sink persis
    // model i+25000, flags 16, arg 1; 0/255/4
    // tidak dikunjungi.
    script(c,
           {"RequestModel[sink](model=25001,flags=16,",
            "LoadAllRequestedModels[sink](arg=1,",
            "RemoveModel[sink](model=25001,",
            "model=25002,", "model=25003,", "model=25254,",
            counts(4, 4, 4)},
           {"model=25000,", "model=25255,", "model=25004,",
            "asing"},
           "w166 loadall sparse",
           [&](int side) {
               setBM(side, 0, 0, 0);
               setBM(side, 0, 1, 0);
               setBM(side, 0, 2, 0);
               setBM(side, 0, 3, 0x7F);
               setBM(side, 0, 254, 0);
               setBM(side, 0, 255, 0);
               invoke(side);
           });
    // Genap 2..254: 127 triple. Semua 1..254:
    // 254 triple, panggilan kedua pola sama lagi.
    script(c,
           {"model=25002,", "model=25254,", counts(127, 127, 127)},
           {"model=25001,", "asing"},
           "w166 loadall genap",
           [&](int side) {
               for (int i = 2; i <= 254; i += 2)
                   setBM(side, 0, i, 0);
               invoke(side);
           });
    script(c,
           {"model=25001,", "model=25254,", counts(508, 508, 508)},
           {"asing"},
           "w166 loadall semua dua kali",
           [&](int side) {
               for (int i = 1; i <= 254; ++i)
                   setBM(side, 0, i, 0);
               invoke(side);
               invoke(side);
           });
    // Mutasi 21 byteMap[2] dibuka di Request
    // pertama: i=2 ikut. Mutasi 22 byteMap[3]
    // ditutup di Request pertama: i=3 dilewati.
    script(c,
           {"mutasi(mode=21)", "model=25001,", "model=25002,",
            counts(2, 2, 2)},
           {"asing"},
           "w166 loadall mutasi 21",
           [&](int side) {
               setBM(side, 0, 1, 0);
               g_pre.mutateMode = 21;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=22)", "model=25001,",
            counts(1, 1, 1)},
           {"model=25003,", "asing"},
           "w166 loadall mutasi 22",
           [&](int side) {
               setBM(side, 0, 1, 0);
               setBM(side, 0, 3, 0);
               g_pre.mutateMode = 22;
               invoke(side);
           });
    // Mutasi 23 global pool ditukar di Request
    // pertama: iterasi berikut byteMap pool
    // kedua (3+254, bukan 2). Mutasi 24 ptr
    // byteMap ditukar: iterasi berikut byteMap
    // baru (2+5). Mutasi 25 ptr objects ditukar:
    // tanpa efek kunjungan.
    script(c,
           {"mutasi(mode=23)", "model=25001,", "model=25003,",
            "model=25254,", counts(3, 3, 3), "global=POOL1,"},
           {"model=25002,", "asing"},
           "w166 loadall mutasi 23",
           [&](int side) {
               setBM(side, 0, 1, 0);
               setBM(side, 0, 2, 0);
               setBM(side, 1, 3, 0);
               setBM(side, 1, 254, 0);
               g_pre.mutateMode = 23;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=24)", "model=25001,", "model=25002,",
            "model=25005,", counts(3, 3, 3),
            "pool0.byteMap=BM1,"},
           {"asing"},
           "w166 loadall mutasi 24",
           [&](int side) {
               setBM(side, 0, 1, 0);
               setBM(side, 0, 2, 0);
               setBM(side, 1, 2, 0);
               setBM(side, 1, 5, 0);
               g_pre.mutateMode = 24;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=25)", "model=25001,", "model=25002,",
            counts(2, 2, 2), "pool0.objects=OBJ1,"},
           {"asing"},
           "w166 loadall mutasi 25",
           [&](int side) {
               setBM(side, 0, 1, 0);
               setBM(side, 0, 2, 0);
               g_pre.mutateMode = 25;
               invoke(side);
           });
    // Mutasi 27 byteMap[2] dibuka di
    // LoadAllRequestedModels pertama; 28
    // byteMap[3] ditutup di RemoveModel pertama.
    script(c,
           {"mutasi(mode=27)", "model=25002,",
            counts(2, 2, 2)},
           {"asing"},
           "w166 loadall mutasi 27",
           [&](int side) {
               setBM(side, 0, 1, 0);
               g_pre.mutateMode = 27;
               invoke(side);
           });
    script(c,
           {"mutasi(mode=28)", "model=25001,",
            counts(1, 1, 1)},
           {"model=25003,", "asing"},
           "w166 loadall mutasi 28",
           [&](int side) {
               setBM(side, 0, 1, 0);
               setBM(side, 0, 3, 0);
               g_pre.mutateMode = 28;
               invoke(side);
           });
    // Reentransi di Request / LoadAll / Remove:
    // bersarang loop penuh pola sparse 1+254,
    // luar lanjut; total 4 triple.
    for (int mode : {26, 29, 30}) {
        script(c,
               {"mutasi(mode=" + num(mode) + ")",
                "reentransi-selesai", "model=25001,",
                "model=25254,", counts(4, 4, 4)},
               {"asing"},
               mode == 26 ? "w166 loadall reentransi request"
               : mode == 29 ? "w166 loadall reentransi loadall"
                            : "w166 loadall reentransi remove",
               [&](int side) {
                   setBM(side, 0, 1, 0);
                   setBM(side, 0, 254, 0);
                   g_pre.mutateMode = mode;
                   invoke(side);
               });
    }
}

} // namespace wave166

// ------------------------------------------------------------- case
DT_TEST(wave166, w166_colstore_load_col,
        "_ZN9CColStore7LoadColEiPKc") {
    using namespace wave166;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runLoadCol(c);
    saved.restore();
}

DT_TEST(wave166, w166_colstore_load_all_collision,
        "_ZN9CColStore16LoadAllCollisionEv") {
    using namespace wave166;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runLoadAll(c);
    saved.restore();
}
