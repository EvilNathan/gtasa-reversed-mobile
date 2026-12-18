// Differential A/B wave 160: audit ulang sisa
// sesudah wave159 menilai ulang kantong
// blanket-label (preseden wave140-159) dan
// jujur -- CWaterLevel::GetGroundLevel (164,
// TU asal Vehicles/WaterLevel.cpp, rev source/
// game/Core/WaterLevel.cpp) + Breakable
// Destructor (124, TU asal Objects/
// BreakObject.cpp, rev source/game/Objects/
// BreakObjectFree.cpp) = 2 simbol, 288 byte,
// 2 badan, 2 case. HEAD f3efced (wave159),
// verified 12.636/18.265 (69,18%), cases
// 15.353, ADB offline saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.311 baris / 1.287 nama
// unik / 888.088 byte, semuanya `reversed`;
// sesudah file ini 1.309 / 1.285 / 887.800,
// cases 15.353 -> 15.355. Rekonsiliasi: klaim
// DT_TEST menutup 16.954 baris (12.636 verified
// + 4.318 reversed menunggu lulus perangkat);
// sesudah file ini 16.956 (12.636 + 4.320).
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
// blanket WaterLevel dan BreakObject di daftar
// hindari wave39-159; GetGroundLevel hanya
// disebut kandidat wave159, BreakableDestructor
// hanya label keluarga BreakObject wave68-71/
// 121 + callback literal wave158 -- tidak pernah
// ditolak per simbol direct-bl/gate): badan
// GetGroundLevel bukan orkestrasi WaterLevel --
// tepat 1 sink PLT: start stack (pos.x+0.0f,
// pos.y+0.0f, pos.z+range), ProcessVerticalLine
// (start, -range, colPoint stack, &entity stack,
// true,false,false,false,true,false, nullptr)
// bit0 hasil mati -> return false tanpa store;
// menyala -> *pfLevel = colPoint z (+0x8),
// pColData non-null -> surface colPoint+0x23 /
// piece colPoint+0x24 disalin, return true.
// Badan BreakableDestructor bukan orkestrasi
// BreakObject -- tepat 2 sink PLT: global
// g_BreakablePlugin < 1 -> return object tanpa
// menyentuh slot; slot object+offset (sign-
// extended) null -> return object; selain itu
// loop i < numGroups (u16 info+0x38 dimuat
// ulang sesudah tiap destroy, array info+0x40
// dimuat ulang tiap iterasi) RwTextureDestroy
// tiap pTexture[i] non-null, lalu operator
// delete(info), slot TIDAK dibersihkan, return
// object; dua argumen int diabaikan. Seluruh
// kedua badan teramati persis di perekam GOT
// kedua DSO + fabrikasi per sisi + global
// g_BreakablePlugin di-seed in-place per sisi.
// Isi seberang sink (ProcessVerticalLine/
// RwTextureDestroy/operator delete sungguhan,
// termasuk hasil kembali preset perekam yang
// diabaikan badan) tidak diklaim. Byte
// fabrikasi di luar field/global tidak disentuh
// badan (sentinel + hash fabrikasi di oracle;
// info 0x60 sesuai VALIDATE_SIZE rev). Stack
// colPoint/entity orig TIDAK diinisialisasi
// (rev menolkan) -- perekam tidak membaca isi
// awal keduanya, selalu menulis pola colPoint
// 0x40 byte + entity preset sebelum kembali,
// jadi isi awal stack bukan bagian oracle;
// alamat stack tidak dibandingkan (tag STACK),
// hanya isi start + argumen persis. Tanpa cek
// null pos (crash -- tidak diskrip), pfLevel
// null hanya diskrip di jalur gagal (jalur
// sukses store ke null -- crash, tidak
// diskrip), object null hanya diskrip dengan
// plugin < 1 (plugin >= 1 deref slot null --
// tidak diskrip), numGroups dibatasi fabrikasi
// array (loop OOB tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev):
// orig GetGroundLevel 0x6BFF84: ldp s1,s2,[x0]
// ldr s3,[x0,#8], fadd s1/s2 dengan +0.0f,
// fadd s3,s3,s0, fneg s0, start sp+0x18,
// colPoint sp+0x30, entity sp+0x28, w3=1 w4-w6=0
// w7=1, stack [sp]=0 [sp+8]=0, bl PLT
// ProcessVerticalLine (JUMP_SLOT 0x840FE0 ->
// 0x50A700), tbz w0,#0 return 0; ldr w8,
// [sp,#0x38] str [x20] (*pfLevel), cbz x19
// (pColData), ldrb [sp,#0x53]/[sp,#0x54] strb
// [x19]/[x19,#1], return 1. Rev badan 0xA0 byte:
// layout stack sama persis, fadd v2.2s untuk
// x/y+0.0, colPoint+entity ditolkan, salin
// surface/piece satu strh, return and w0,#1 --
// setara teramati. Orig BreakableDestructor
// 0x53938C: x8=[GOT 0x84B9B8 -> g_Breakable
// Plugin 0xC326F0], ldrsw, cmp 1 b.lt return
// object; ldr x20,[x19,x8] cbz return; ldrh
// w8,[x20,#0x38] cbz ke delete; loop ldr
// x9,[x20,#0x40], ldr x0,[x9,x21,lsl#3], cbz
// lewati, bl PLT RwTextureDestroy (JUMP_SLOT
// 0x8456F0 -> 0x273E2C), ldrh ulang numGroups,
// i++, cmp i, w8&0xFFFF b.lt; bl PLT operator
// delete (JUMP_SLOT 0x841580, _ZdlPv), return
// object. Rev badan 0x80 byte: plugin dimuat
// ldr w8 (zero-extend, hanya dipakai sesudah
// cek >= 1), loop cmp unsigned -- setara untuk
// i >= 0 dan numGroups u16. Tanpa divergensi
// terbukti, tanpa fix source gelombang ini.
// Sink GOT diganti perekam kedua DSO (rev
// dicoba nama rev_ + nama polos, semua slot
// bernama itu dipatch dan dipulihkan sesudah
// case; kode lain pemakai slot tidak jalan
// selama case kecuali kode test sendiri yang
// berbagi slot rev -- perekam bukan-klaim
// mengembalikan preset skrip, di luar klaim;
// setup gagal eksplisit bila slot/global rev
// hilang, slot GOT data/fungsi orig tidak
// menunjuk target ledger, atau fn orig bukan
// base+alamat ledger persis). Global orig
// di-seed in-place base+0xC326F0, bukan slotnya
// yang dipatch; rev via revNamedFn
// rev_g_BreakablePlugin; kedua sisi disimpan
// dan dipulihkan utuh sesudah case. Asimetri
// dinyatakan: alamat storage global, stack,
// dan fabrikasi berbeda antar sisi secara
// inheren, perekam hanya mencatat tag
// fabrikasi/stack + isi/hash persis. Oracle
// log+state persis + model-check hadir/absen
// per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode; panggilan kedua memakai fabrikasi yang
// sama tanpa seed ulang): Ground 11 byte pos
// ditukar di ProcessVerticalLine (start sudah
// dibangun, hash akhir berubah), 12 *pfLevel
// ditukar 999.0f di sink (ditimpa salinan z),
// 13 byte surface/piece colData ditukar di sink
// (ditimpa salinan), 14 reentransi
// GetGroundLevel di sink. Breakable 21
// numGroups ditukar 1 di destroy pertama (loop
// berhenti), 22 numGroups ditukar 4 (TEX2 ikut
// dihancurkan), 23 pTexture ditukar ARR1 di
// destroy pertama (iterasi berikut membaca
// ARR1), 24 slot ditukar INFO1 di destroy
// (delete tetap INFO0 yang di-cache), 25 plugin
// ditukar 0x28 di destroy (akhir 40), 26
// reentransi BreakableDestructor di destroy
// pertama, 27 byte obj/info ditukar di destroy,
// 31 slot ditukar INFO1 di operator delete
// (bertahan), 32 plugin ditukar 999 di delete,
// 33 reentransi di delete, 34 numGroups
// ditukar 7 di delete. Jadwal/reload lain tidak
// diskrip.
//
// Yang ditolak gelombang ini:
// CWaterLevel::RenderAndEmptyRenderBuffer 120
// (4 sink PLT + 3 global temp-buffer, dan rev
// FlushTempBuffer memakai > 0 sedangkan orig
// cbz != 0 -- divergensi jalur negatif TERAMATI
// disasm gelombang ini; fix helper bersama
// menyentuh banyak pemanggil inline lain, kalah
// jujur/mahal dari BreakableDestructor 124
// 2 sink/1 global, kandidat berikut bukan
// ditolak permanen), _rxPipelineClose 120 /
// CAnimBlendAssociation D0 120 / OALSource::
// Update 124 / aluHandleDisconnect 120 /
// SetRTPriority 120 (kantong blanket p2core/
// dtor/OpenAL tanpa alasan baru per simbol
// gelombang ini), CWorld::SetWorldOnFire 140
// (direct bl se-TU, ditolak wave159 per simbol),
// CGlass::WindowRespondsToExplosion 144 (tail
// direct, ditolak wave157), RenderQueue::
// Initialize 144 (direct-bl, ditolak wave156),
// Pump_SwapBuffers 88 + SetupRoadsignAtomic 84
// (direct-bl, ditolak wave154), CdStreamOpen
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
// 292, CShadows::SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 (ditolak wave145), CDecisionMakerTypes::
// LoadEventIndices 288 / WorldSectorRender 304
// (ditolak wave144), HeapFreeBlocksNewEntry 220,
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
// 644 / NvCreateTextureFromHHDDSImage 432 (mahal
// case tak-terlihat), Models tersisa 20 baris
// jangan paksa, kantong kecil sisa (gate/
// skeleton/dtor D0 4-112 byte, CCheat 8-byte,
// Rs* stub, CFileLoader/Interior SetupPeds-
// UpdatePeds 132 direct-bl), dan sisa daftar
// hindari wave39-159 utuh (CCheat selain
// JetpackCheat wave158, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont, jpeg controller/
// wrapper selain badan daun callback wave146-
// 149, deflate/trees, png_image, mpg123,
// OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers/
// Initialize selain badan daun rqShutdown
// wave151 + Kill wave155, CdStream selain Sync
// wave156/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject selain
// BreakablePluginAttach wave158 + Destructor
// ini/clouds/fluff selain badan daun Shutdown
// wave152, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/CMirrors
// selain badan daun ShutDown wave152, im3dpipe,
// callback traversal Clump/Ped/Models,
// CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151/
// WaterLevel selain GetGroundLevel ini,
// CFileLoader, CAEAudioHardware selain
// PauseAllSounds wave154, p2core, MP3Bank,
// AEStream selain Pause wave159, ColStore/
// IplStore selain AddCollisionNeededAtPosn
// wave150, Shopping, D0 deleting-dtor, CRope/
// CRopes selain Remove wave157, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo
// selain DeletePlayerSkin wave150 +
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
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/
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
// wave158 + Destructor ini, HasLoadTask/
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
// kantong wave92-159 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.309
// ala wave92/111/114/117-160; RenderAndEmpty
// RenderBuffer 120 (divergensi != 0 vs > 0,
// perlu fix FlushTempBuffer + bukti pemanggil
// inline lain tidak berubah), GetGroundLevel_WS
// 232 (sink sama + gerbang sektor floor),
// TextureDatabaseRuntime::FullyLoad 164,
// CGlass::RenderHiLightPolys 164,
// CAEAudioHardware::Service 172, CWeapon::
// ProcessLineOfSight 172, SetWorldOnFire 140 +
// WindowRespondsToExplosion 144 +
// RenderQueue::Initialize 144 + Pump_SwapBuffers
// 88 + SetupRoadsignAtomic 84 tetap ditolak
// direct-bl/tail tanpa alasan baru, CdStreamOpen
// 148 tetap mahal loop/OOB, HDSkipInputData 16
// tetap gate forwarding, SetRenderModeForShadow
// Type 148 / SetTargetCoords 156 /
// ClumpAtomicGtaStreamRead 268 / LoadEventIndices
// 288 / WorldSectorRender 304 tetap ditolak tanpa
// alasan baru, jpeg_fdct_float 444 +
// jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: pos null + pfLevel null jalur
// sukses + object null plugin >= 1 (crash --
// tidak diskrip), isi awal stack colPoint/
// entity (tidak diinisialisasi orig, perekam
// tidak membacanya), isi seberang sink tidak
// diklaim (perekam menggantikannya; sink
// sungguhan dan hasil kembali preset yang
// diabaikan badan), slot GOT/global rev di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip
// jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w160_water_get_ground_level
//     _ZN11CWaterLevel14GetGroundLevelERK7CVectorPfP7ColDataf
//     0x6BFF84
//   w160_breakable_destructor
//     _Z19BreakableDestructorPvii
//     0x53938C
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

namespace wave160 {

constexpr size_t kPosSize = 0xC;
constexpr size_t kLevelSize = 0x10;
constexpr size_t kColSize = 0x10;
constexpr size_t kEntSize = 0x20;
constexpr size_t kObjSize = 0x80;
constexpr size_t kInfoSize = 0x60;
constexpr size_t kArrSize = 0x20;
constexpr size_t kTexSize = 0x20;
constexpr size_t kSlotOff = 0x20;
constexpr size_t kSlot2Off = 0x28;
enum Claim { kGround = 0, kBreak = 1 };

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

alignas(8) static unsigned char g_pos[2][kPosSize];
alignas(8) static unsigned char g_level[2][kLevelSize];
alignas(8) static unsigned char g_col[2][kColSize];
alignas(8) static unsigned char g_ent[2][kEntSize];
alignas(8) static unsigned char g_obj[2][kObjSize];
alignas(8) static unsigned char g_info[2][2][kInfoSize];
alignas(8) static unsigned char g_arr[2][2][kArrSize];
alignas(8) static unsigned char g_tex[2][4][kTexSize];
int32_t* g_plugin[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2][2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
int g_curClaim = kGround;
void* g_curLevel = nullptr;
void* g_curCol = nullptr;
uint32_t g_curRangeBits = 0;
int g_lastRet = 0;
void* g_lastRetPtr = nullptr;
int g_curArg1 = 0x0253F2FD;
int g_curArg2 = 8;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int lineRet = 1;
    float colZ = 3.25f;
    int entSel = 0; // -1 null, 0 ENT, 1 sentinel
    int destroyRet = 0x555;
};
Preset g_pre;
int g_lineCount = 0, g_destroyCount = 0, g_deleteCount = 0;

void* ptrAt(unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setPtrAt(unsigned char* base, size_t off, void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
int32_t i32At(unsigned char* base, size_t off) {
    int32_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setI32At(unsigned char* base, size_t off, int32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
uint32_t u32At(unsigned char* base, size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
void setF32At(unsigned char* base, size_t off, float v) {
    std::memcpy(base + off, &v, sizeof v);
}
uint16_t u16At(unsigned char* base, size_t off) {
    uint16_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setU16At(unsigned char* base, size_t off, uint16_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    fillPattern(g_pos[side], kPosSize, 1);
    setF32At(g_pos[side], 0, 1.5f);
    setF32At(g_pos[side], 4, -2.25f);
    setF32At(g_pos[side], 8, 10.0f);
    fillPattern(g_level[side], kLevelSize, 2);
    setF32At(g_level[side], 4, -777.0f);
    fillPattern(g_col[side], kColSize, 3);
    g_col[side][4] = 0x11;
    g_col[side][5] = 0x22;
    fillPattern(g_ent[side], kEntSize, 4);
    fillPattern(g_obj[side], kObjSize, 5);
    setPtrAt(g_obj[side], kSlotOff, g_info[side][0]);
    setPtrAt(g_obj[side], kSlot2Off, g_info[side][1]);
    for (int i = 0; i < 2; ++i) {
        fillPattern(g_info[side][i], kInfoSize, 6 + i);
        setU16At(g_info[side][i], 0x38, i == 0 ? 3 : 2);
        setPtrAt(g_info[side][i], 0x40, g_arr[side][i]);
        for (int j = 0; j < 4; ++j)
            setPtrAt(g_arr[side][i], (size_t)j * 8, nullptr);
    }
    setPtrAt(g_arr[side][0], 0, g_tex[side][0]);
    setPtrAt(g_arr[side][0], 16, g_tex[side][1]);
    setPtrAt(g_arr[side][0], 24, g_tex[side][2]);
    setPtrAt(g_arr[side][1], 0, g_tex[side][3]);
    setPtrAt(g_arr[side][1], 8, g_tex[side][2]);
    setPtrAt(g_arr[side][1], 24, g_tex[side][1]);
    for (int i = 0; i < 4; ++i)
        fillPattern(g_tex[side][i], kTexSize, 8 + i);
    if (g_plugin[side]) *g_plugin[side] = (int32_t)kSlotOff;
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v == 0xDEAD0000u) return "SENTINEL";
    if (p == g_pos[g_side]) return "POS";
    if (p == g_level[g_side] + 4) return "LEVEL";
    if (p == g_col[g_side] + 4) return "COLDATA";
    if (p == g_ent[g_side]) return "ENT";
    if (p == g_obj[g_side]) return "OBJ";
    for (int i = 0; i < 2; ++i) {
        if (p == g_info[g_side][i]) return "INFO" + num(i);
        if (p == g_arr[g_side][i]) return "ARR" + num(i);
    }
    for (int i = 0; i < 4; ++i)
        if (p == g_tex[g_side][i]) return "TEX" + num(i);
    return "asing";
}
std::string groundSnap() {
    return "level=" + hex32(u32At(g_level[g_side], 4)) +
           ",surf=" + num(g_col[g_side][4]) +
           ",piece=" + num(g_col[g_side][5]) +
           ",posHash=" + hashBytes(g_pos[g_side], kPosSize) +
           ",levelHash=" + hashBytes(g_level[g_side], 4) + "/" +
           hashBytes(g_level[g_side] + 8, kLevelSize - 8) +
           ",colHash=" + hashBytes(g_col[g_side], 4) + "/" +
           hashBytes(g_col[g_side] + 6, kColSize - 6) +
           ",entHash=" + hashBytes(g_ent[g_side], kEntSize);
}
std::string arrTags(int a) {
    std::string s;
    for (int j = 0; j < 4; ++j) {
        if (j) s += "/";
        s += ptrTag(ptrAt(g_arr[g_side][a], (size_t)j * 8));
    }
    return s;
}
std::string breakSnap() {
    unsigned char* o = g_obj[g_side];
    std::string s =
        "plugin=" + num(g_plugin[g_side] ? *g_plugin[g_side] : -99999) +
        ",slot=" + ptrTag(ptrAt(o, kSlotOff)) +
        ",slot2=" + ptrTag(ptrAt(o, kSlot2Off)) + ",";
    for (int i = 0; i < 2; ++i) {
        unsigned char* inf = g_info[g_side][i];
        s += "info" + num(i) + "groups=" +
             num(u16At(inf, 0x38)) + ",info" + num(i) +
             "arr=" + ptrTag(ptrAt(inf, 0x40)) + ",info" +
             num(i) + "hash=" + hashBytes(inf, 0x38) + "/" +
             hashBytes(inf + 0x3A, 0x40 - 0x3A) + "/" +
             hashBytes(inf + 0x48, kInfoSize - 0x48) + ",";
    }
    s += "arr0=" + arrTags(0) + ",arr1=" + arrTags(1) +
         ",objHash=" + hashBytes(o, kSlotOff) + "/" +
         hashBytes(o + kSlot2Off + 8, kObjSize - kSlot2Off - 8) +
         ",";
    for (int i = 0; i < 4; ++i)
        s += "tex" + num(i) + "hash=" +
             hashBytes(g_tex[g_side][i], kTexSize) + ",";
    return s;
}
void dumpGroundState() {
    out("state line=" + num(g_lineCount) +
        " ret=" + num(g_lastRet) + " " + groundSnap());
}
void dumpBreakState() {
    out("state destroy=" + num(g_destroyCount) +
        " delete=" + num(g_deleteCount) +
        " ret=" + ptrTag(g_lastRetPtr) + " " + breakSnap());
}
void invokeClaim() {
    g_inClaim = true;
    if (g_curClaim == kGround) {
        using Fn = int (*)(void*, void*, void*, float);
        float range = 0.0f;
        std::memcpy(&range, &g_curRangeBits, 4);
        g_lastRet = reinterpret_cast<Fn>(g_claimFn[kGround][g_side])(
            g_pos[g_side], g_curLevel, g_curCol, range);
    } else {
        using Fn = void* (*)(void*, int, int);
        g_lastRetPtr =
            reinterpret_cast<Fn>(g_claimFn[kBreak][g_side])(
                g_obj[g_side], g_curArg1, g_curArg2);
    }
    g_inClaim = false;
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-14, 21-34. Mode hanya
// dikonsumsi sink pemiliknya, hanya di sink
// pertama.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11:
        g_pos[g_side][0] ^= 0xFF;
        break;
    case 12:
        setF32At(g_level[g_side], 4, 999.0f);
        break;
    case 13:
        g_col[g_side][4] = 0xEE;
        g_col[g_side][5] = 0xDD;
        break;
    case 21:
        setU16At(g_info[g_side][0], 0x38, 1);
        break;
    case 22:
        setU16At(g_info[g_side][0], 0x38, 4);
        break;
    case 23:
        setPtrAt(g_info[g_side][0], 0x40, g_arr[g_side][1]);
        break;
    case 24: case 31:
        setPtrAt(g_obj[g_side], kSlotOff, g_info[g_side][1]);
        break;
    case 25:
        if (g_plugin[g_side]) *g_plugin[g_side] = 0x28;
        break;
    case 27:
        g_obj[g_side][0] ^= 0xFF;
        g_info[g_side][0][0] ^= 0xFF;
        break;
    case 32:
        if (g_plugin[g_side]) *g_plugin[g_side] = 999;
        break;
    case 34:
        setU16At(g_info[g_side][0], 0x38, 7);
        break;
    case 14: case 26: case 33: { // reentransi klaim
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
void tryMutate(int lo, int hi) {
    if (!g_pre.mutated && g_pre.mutateMode >= lo &&
        g_pre.mutateMode <= hi)
        doMutate(g_pre.mutateMode);
}
bool recActive() { return g_inClaim && !g_inRecorder; }

int rec_ProcessVerticalLine(const void* start, float range,
                            void* colPoint, void** entity, int a,
                            int b, int c, int d, int e, int f,
                            void* poly) {
    if (!recActive()) return 0;
    ++g_lineCount;
    uint32_t sbits[3] = {0, 0, 0};
    if (start) std::memcpy(sbits, start, sizeof sbits);
    uint32_t rbits = 0;
    std::memcpy(&rbits, &range, 4);
    void* entWritten = g_pre.entSel < 0
                           ? nullptr
                           : g_pre.entSel > 0
                                 ? reinterpret_cast<void*>(
                                       (uintptr_t)0xDEAD0000u)
                                 : static_cast<void*>(g_ent[g_side]);
    g_inRecorder = true;
    out("ProcessVerticalLine[sink](start=" +
        std::string(start ? "STACK" : "NULL") +
        ",sx=" + hex32(sbits[0]) + ",sy=" + hex32(sbits[1]) +
        ",sz=" + hex32(sbits[2]) + ",range=" + hex32(rbits) +
        ",col=" + std::string(colPoint ? "STACK" : "NULL") +
        ",ent=" + std::string(entity ? "STACK" : "NULL") +
        ",bools=" + num(a) + "/" + num(b) + "/" + num(c) + "/" +
        num(d) + "/" + num(e) + "/" + num(f) +
        ",poly=" + ptrTag(poly) +
        ",entWritten=" + ptrTag(entWritten) +
        ",ret=" + num(g_pre.lineRet) + "," + groundSnap() + ")");
    g_inRecorder = false;
    // Isi awal colPoint/entity tidak dibaca
    // (stack orig tak terinisialisasi); perekam
    // selalu menulis pola penuh + entity preset.
    if (colPoint) {
        unsigned char* cp = static_cast<unsigned char*>(colPoint);
        fillPattern(cp, 0x40, 77);
        setF32At(cp, 8, g_pre.colZ);
        cp[0x23] = 0xAB;
        cp[0x24] = 0xCD;
    }
    if (entity) *entity = entWritten;
    if (g_lineCount == 1) tryMutate(11, 14);
    return g_pre.lineRet;
}
int rec_RwTextureDestroy(void* tex) {
    if (!recActive()) return 0;
    ++g_destroyCount;
    g_inRecorder = true;
    out("RwTextureDestroy[sink](tex=" + ptrTag(tex) +
        ",ret=" + num(g_pre.destroyRet) + "," + breakSnap() + ")");
    g_inRecorder = false;
    if (g_destroyCount == 1) tryMutate(21, 27);
    return g_pre.destroyRet;
}
void rec_OperatorDelete(void* p) {
    if (!recActive()) return;
    ++g_deleteCount;
    g_inRecorder = true;
    out("OperatorDelete[sink](p=" + ptrTag(p) + "," +
        breakSnap() + ")");
    g_inRecorder = false;
    if (g_deleteCount == 1) tryMutate(31, 34);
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
        "_ZN11CWaterLevel14GetGroundLevelERK7CVectorPfP7ColDataf",
        "_Z19BreakableDestructorPvii"};
    const uintptr_t addr[2] = {0x6BFF84u, 0x53938Cu};
    for (int i = 0; i < 2; ++i) {
        g_claimFn[i][0] = c.origFn(mangled[i]);
        g_claimFn[i][1] = c.revFn(mangled[i]);
        if (!g_claimFn[i][0] || !g_claimFn[i][1]) {
            c.check(false, "w160 fn orig/rev");
            return false;
        }
    }
    uintptr_t base = dsoBase(g_claimFn[0][0]);
    bool ok = base != 0;
    for (int i = 0; i < 2; ++i)
        ok = ok && reinterpret_cast<uintptr_t>(
                       g_claimFn[i][0]) == base + addr[i];
    c.check(ok, "w160 orig alamat ledger");
    if (!ok) return false;
    g_plugin[0] = reinterpret_cast<int32_t*>(base + 0xC326F0);
    // Slot GOT orig badan harus menunjuk target
    // ledger persis sebelum dipatch.
    ok = *reinterpret_cast<void**>(base + 0x84B9B8) ==
             static_cast<void*>(g_plugin[0]) &&
         *reinterpret_cast<void**>(base + 0x840FE0) ==
             reinterpret_cast<void*>(base + 0x50A700) &&
         *reinterpret_cast<void**>(base + 0x8456F0) ==
             reinterpret_cast<void*>(base + 0x273E2C);
    c.check(ok, "w160 slot GOT orig target ledger");
    if (!ok) return false;
    g_plugin[1] = static_cast<int32_t*>(
        c.revNamedFn("rev_g_BreakablePlugin"));
    ok = g_plugin[1] != nullptr;
    c.check(ok, "w160 global rev");
    if (!ok) return false;
    // Semua slot GOT data bernama global di kedua
    // DSO harus menunjuk storage per sisi.
    for (int side = 0; side < 2; ++side) {
        const std::string names[2] = {"g_BreakablePlugin",
                                      "rev_g_BreakablePlugin"};
        int found = 0;
        for (const std::string& n : names)
            for (void** slot :
                 findGotSlots(g_claimFn[0][side], n.c_str())) {
                ++found;
                if (*slot != static_cast<void*>(g_plugin[side]))
                    ok = false;
            }
        if (found < 1) ok = false;
    }
    c.check(ok, "w160 slot GOT data global kedua DSO");
    if (!ok) return false;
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
    requireSink(
        "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7"
        "CEntitybbbbbbP15CStoredCollPoly",
        reinterpret_cast<void*>(&rec_ProcessVerticalLine),
        "w160 slot GOT ProcessVerticalLine");
    requireSink("_Z16RwTextureDestroyP9RwTexture",
                reinterpret_cast<void*>(&rec_RwTextureDestroy),
                "w160 slot GOT RwTextureDestroy");
    requireSink("_ZdlPv",
                reinterpret_cast<void*>(&rec_OperatorDelete),
                "w160 slot GOT operator delete");
    c.check(ok, "w160 GOT patch wave160");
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
        g_lineCount = g_destroyCount = g_deleteCount = 0;
        g_inClaim = false;
        g_inRecorder = false;
        g_curLevel = g_level[side] + 4;
        g_curCol = g_col[side] + 4;
        float range = 30.0f;
        std::memcpy(&g_curRangeBits, &range, 4);
        g_curArg1 = 0x0253F2FD;
        g_curArg2 = 8;
        g_lastRet = -999;
        g_lastRetPtr = nullptr;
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

void runGround(dt::Ctx& c) {
    g_curClaim = kGround;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpGroundState();
    };
    // Dasar sukses: start (1.5,-2.25,40),
    // range -30, bools 1/0/0/0/1/0, poly NULL,
    // level 3.25, surface 0xAB piece 0xCD;
    // panggilan kedua tanpa seed ulang.
    script(c,
           {"ProcessVerticalLine[sink](start=STACK,"
            "sx=3fc00000,sy=c0100000,sz=42200000,"
            "range=c1f00000,col=STACK,ent=STACK,"
            "bools=1/0/0/0/1/0,poly=NULL,entWritten=ENT,ret=1,",
            "state line=2 ret=1 level=40500000,surf=171,"
            "piece=205,"},
           {"asing"},
           "w160 ground dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Bit0 mati (0/2/0x100/-2): return 0, level/
    // col bertahan walau perekam menulis pola.
    script(c,
           {"state line=4 ret=0 level=c4424000,surf=17,"
            "piece=34,"},
           {},
           "w160 ground gagal", [&](int side) {
               for (int r : {0, 2, 0x100, -2}) {
                   seedAll(side);
                   g_pre.lineRet = r;
                   invoke(side);
               }
           });
    // Bit0 menyala (3/0x101/-1): return 1 persis,
    // salinan tetap.
    script(c,
           {"state line=3 ret=1 level=40500000,surf=171,"
            "piece=205,"},
           {},
           "w160 ground bit0 varian", [&](int side) {
               for (int r : {3, 0x101, -1}) {
                   seedAll(side);
                   g_pre.lineRet = r;
                   invoke(side);
               }
           });
    // pColData null sukses + gagal: level tetap
    // disalin di sukses, col fabrikasi utuh.
    script(c,
           {"state line=2 ret=0 level=40500000,surf=17,"
            "piece=34,"},
           {},
           "w160 ground coldata null", [&](int side) {
               g_curCol = nullptr;
               invoke(side);
               g_pre.lineRet = 0;
               invoke(side);
           });
    // pfLevel null jalur gagal saja.
    script(c,
           {"state line=1 ret=0 level=c4424000,surf=17,"
            "piece=34,"},
           {},
           "w160 ground level null gagal", [&](int side) {
               g_curLevel = nullptr;
               g_pre.lineRet = 0;
               invoke(side);
           });
    // Entity preset null/sentinel ditulis perekam,
    // diabaikan badan.
    script(c,
           {"entWritten=NULL,", "entWritten=SENTINEL,",
            "state line=2 ret=1 level=40500000,"},
           {},
           "w160 ground entity varian", [&](int side) {
               g_pre.entSel = -1;
               invoke(side);
               seedAll(side);
               g_pre.entSel = 1;
               invoke(side);
           });
    // colZ varian disalin persis bitnya.
    script(c,
           {"level=00000000,", "level=80000000,",
            "level=7f800000,", "level=ff800000,",
            "state line=4 ret=1 level=ff800000,"},
           {},
           "w160 ground colz varian", [&](int side) {
               const uint32_t bits[4] = {0x00000000u, 0x80000000u,
                                         0x7F800000u, 0xFF800000u};
               for (uint32_t b : bits) {
                   seedAll(side);
                   std::memcpy(&g_pre.colZ, &b, 4);
                   invoke(side);
               }
           });
    // Pos/range varian: -0+0.0 = +0 di start,
    // range 0/-0/negatif/NaN/inf diteruskan
    // -range persis; log kedua sisi identik.
    script(c,
           {"sx=00000000,", "range=00000000,",
            "range=80000000,", "range=40a00000,",
            "state line=5 ret=1 level=40500000,"},
           {"asing"},
           "w160 ground pos range varian", [&](int side) {
               setU32At(g_pos[side], 0, 0x80000000u); // -0
               g_curRangeBits = 0x80000000u;          // range -0
               invoke(side);
               seedAll(side);
               g_curRangeBits = 0x00000000u; // range 0
               invoke(side);
               seedAll(side);
               g_curRangeBits = 0xC0A00000u; // range -5
               invoke(side);
               seedAll(side);
               setU32At(g_pos[side], 0, 0x7FC00000u); // NaN x
               g_curRangeBits = 0x7FC00000u;          // range NaN
               invoke(side);
               seedAll(side);
               setU32At(g_pos[side], 8, 0x7F800000u); // inf z
               g_curRangeBits = 0x7F800000u;          // range inf
               invoke(side);
           });
    // Mutasi 11 byte pos di sink: start sudah
    // dibangun, hash pos akhir berubah.
    script(c,
           {"mutasi(mode=11)", "sx=3fc00000,",
            "state line=1 ret=1 level=40500000,"},
           {},
           "w160 ground mutasi 11", [&](int side) {
               g_pre.mutateMode = 11;
               invoke(side);
           });
    // Mutasi 12 level 999 di sink: ditimpa
    // salinan z sesudah sink kembali.
    script(c,
           {"mutasi(mode=12)",
            "state line=1 ret=1 level=40500000,"},
           {},
           "w160 ground mutasi 12", [&](int side) {
               g_pre.mutateMode = 12;
               invoke(side);
           });
    // Mutasi 13 surface/piece colData di sink:
    // ditimpa salinan.
    script(c,
           {"mutasi(mode=13)",
            "state line=1 ret=1 level=40500000,surf=171,"
            "piece=205,"},
           {},
           "w160 ground mutasi 13", [&](int side) {
               g_pre.mutateMode = 13;
               invoke(side);
           });
    // Reentransi di sink: bersarang penuh, luar
    // menyalin sesudahnya.
    script(c,
           {"mutasi(mode=14)", "reentransi-selesai",
            "state line=2 ret=1 level=40500000,surf=171,"
            "piece=205,"},
           {"asing"},
           "w160 ground reentransi", [&](int side) {
               g_pre.mutateMode = 14;
               invoke(side);
           });
}

void runBreak(dt::Ctx& c) {
    g_curClaim = kBreak;
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpBreakState();
    };
    // Dasar plugin 0x20 groups 3: destroy TEX0,
    // lewati null, destroy TEX1, delete INFO0,
    // slot tidak dibersihkan, return OBJ;
    // panggilan kedua tanpa seed ulang.
    script(c,
           {"RwTextureDestroy[sink](tex=TEX0,ret=1365,",
            "RwTextureDestroy[sink](tex=TEX1,ret=1365,",
            "OperatorDelete[sink](p=INFO0,",
            "state destroy=4 delete=2 ret=OBJ plugin=32,"
            "slot=INFO0,slot2=INFO1,info0groups=3,"},
           {"asing", "tex=TEX2", "tex=TEX3"},
           "w160 break dasar", [&](int side) {
               invoke(side);
               invoke(side);
           });
    // Plugin < 1 (0/-1/INT_MIN): tanpa sink,
    // return OBJ, fabrikasi utuh.
    script(c,
           {"state destroy=0 delete=0 ret=OBJ plugin=-2147483648,"
            "slot=INFO0,"},
           {"[sink]"},
           "w160 break plugin kecil", [&](int side) {
               for (int v : {0, -1, -2147483647 - 1}) {
                   seedAll(side);
                   *g_plugin[side] = v;
                   invoke(side);
               }
           });
    // Plugin 0x28: slot INFO1 groups 2, destroy
    // TEX3+TEX2, delete INFO1.
    script(c,
           {"RwTextureDestroy[sink](tex=TEX3,",
            "RwTextureDestroy[sink](tex=TEX2,",
            "OperatorDelete[sink](p=INFO1,",
            "state destroy=2 delete=1 ret=OBJ plugin=40,"},
           {},
           "w160 break plugin slot2", [&](int side) {
               *g_plugin[side] = 0x28;
               invoke(side);
           });
    // Slot null: tanpa sink.
    script(c,
           {"state destroy=0 delete=0 ret=OBJ plugin=32,"
            "slot=NULL,"},
           {"[sink]"},
           "w160 break slot null", [&](int side) {
               setPtrAt(g_obj[side], kSlotOff, nullptr);
               invoke(side);
           });
    // numGroups 0: delete saja. numGroups 1:
    // TEX0 saja. numGroups 4: TEX0/TEX1/TEX2.
    script(c,
           {"state destroy=4 delete=3 ret=OBJ plugin=32,"
            "slot=INFO0,slot2=INFO1,info0groups=4,"},
           {},
           "w160 break groups varian", [&](int side) {
               setU16At(g_info[side][0], 0x38, 0);
               invoke(side);
               seedAll(side);
               setU16At(g_info[side][0], 0x38, 1);
               invoke(side);
               seedAll(side);
               setU16At(g_info[side][0], 0x38, 4);
               invoke(side);
           });
    // Semua entri array null groups 3: delete
    // saja.
    script(c,
           {"state destroy=0 delete=1 ret=OBJ plugin=32,"},
           {"RwTextureDestroy[sink]"},
           "w160 break array null", [&](int side) {
               for (int j = 0; j < 4; ++j)
                   setPtrAt(g_arr[side][0], (size_t)j * 8, nullptr);
               invoke(side);
           });
    // Argumen int diabaikan; hasil destroy sampah
    // diabaikan.
    script(c,
           {"RwTextureDestroy[sink](tex=TEX0,ret=-12345,",
            "state destroy=4 delete=2 ret=OBJ plugin=32,"},
           {},
           "w160 break argumen diabaikan", [&](int side) {
               g_pre.destroyRet = -12345;
               g_curArg1 = -1;
               g_curArg2 = -2147483647 - 1;
               invoke(side);
               g_curArg1 = 0;
               g_curArg2 = 0;
               invoke(side);
           });
    // Mutasi 21 numGroups 1 di destroy pertama:
    // loop berhenti, delete INFO0.
    script(c,
           {"mutasi(mode=21)",
            "state destroy=1 delete=1 ret=OBJ plugin=32,"
            "slot=INFO0,slot2=INFO1,info0groups=1,"},
           {"tex=TEX1"},
           "w160 break mutasi 21", [&](int side) {
               g_pre.mutateMode = 21;
               invoke(side);
           });
    // Mutasi 22 numGroups 4 di destroy pertama:
    // TEX2 ikut dihancurkan.
    script(c,
           {"mutasi(mode=22)", "tex=TEX2,",
            "state destroy=3 delete=1 ret=OBJ plugin=32,"},
           {},
           "w160 break mutasi 22", [&](int side) {
               g_pre.mutateMode = 22;
               invoke(side);
           });
    // Mutasi 23 array ditukar ARR1 di destroy
    // pertama: iterasi berikut TEX2 lalu null.
    script(c,
           {"mutasi(mode=23)", "tex=TEX2,",
            "state destroy=2 delete=1 ret=OBJ plugin=32,"},
           {"tex=TEX1"},
           "w160 break mutasi 23", [&](int side) {
               g_pre.mutateMode = 23;
               invoke(side);
           });
    // Mutasi 24 slot INFO1 di destroy: delete
    // tetap INFO0 yang di-cache.
    script(c,
           {"mutasi(mode=24)", "OperatorDelete[sink](p=INFO0,",
            "state destroy=2 delete=1 ret=OBJ plugin=32,"
            "slot=INFO1,"},
           {},
           "w160 break mutasi 24", [&](int side) {
               g_pre.mutateMode = 24;
               invoke(side);
           });
    // Mutasi 25 plugin 0x28 di destroy: badan
    // lanjut dengan info yang di-cache.
    script(c,
           {"mutasi(mode=25)",
            "state destroy=2 delete=1 ret=OBJ plugin=40,"
            "slot=INFO0,"},
           {},
           "w160 break mutasi 25", [&](int side) {
               g_pre.mutateMode = 25;
               invoke(side);
           });
    // Mutasi 27 byte obj/info di destroy: hash
    // akhir berubah, alur sama.
    script(c,
           {"mutasi(mode=27)",
            "state destroy=2 delete=1 ret=OBJ plugin=32,"},
           {},
           "w160 break mutasi 27", [&](int side) {
               g_pre.mutateMode = 27;
               invoke(side);
           });
    // Mutasi 31 slot INFO1 di delete: bertahan.
    script(c,
           {"mutasi(mode=31)",
            "state destroy=2 delete=1 ret=OBJ plugin=32,"
            "slot=INFO1,"},
           {},
           "w160 break mutasi 31", [&](int side) {
               g_pre.mutateMode = 31;
               invoke(side);
           });
    // Mutasi 32 plugin 999 di delete: bertahan.
    script(c,
           {"mutasi(mode=32)",
            "state destroy=2 delete=1 ret=OBJ plugin=999,"},
           {},
           "w160 break mutasi 32", [&](int side) {
               g_pre.mutateMode = 32;
               invoke(side);
           });
    // Mutasi 34 numGroups 7 di delete: bertahan
    // di hash/state.
    script(c,
           {"mutasi(mode=34)",
            "state destroy=2 delete=1 ret=OBJ plugin=32,"
            "slot=INFO0,slot2=INFO1,info0groups=7,"},
           {},
           "w160 break mutasi 34", [&](int side) {
               g_pre.mutateMode = 34;
               invoke(side);
           });
    // Reentransi di destroy pertama: bersarang
    // TEX0+TEX1+delete, luar lanjut TEX1+delete.
    script(c,
           {"mutasi(mode=26)", "reentransi-selesai",
            "state destroy=4 delete=2 ret=OBJ plugin=32,"},
           {"asing"},
           "w160 break reentransi destroy", [&](int side) {
               g_pre.mutateMode = 26;
               invoke(side);
           });
    // Reentransi di delete: bersarang penuh
    // sesudah loop luar, luar return OBJ.
    script(c,
           {"mutasi(mode=33)", "reentransi-selesai",
            "state destroy=4 delete=2 ret=OBJ plugin=32,"},
           {"asing"},
           "w160 break reentransi delete", [&](int side) {
               g_pre.mutateMode = 33;
               invoke(side);
           });
}

} // namespace wave160

// ------------------------------------------------------------- case
DT_TEST(wave160, w160_water_get_ground_level,
        "_ZN11CWaterLevel14GetGroundLevelERK7CVectorPfP7ColDataf") {
    using namespace wave160;
    Sides sides;
    if (!setup(c, sides)) return;
    int32_t saved[2] = {*g_plugin[0], *g_plugin[1]};
    runGround(c);
    *g_plugin[0] = saved[0];
    *g_plugin[1] = saved[1];
}

DT_TEST(wave160, w160_breakable_destructor,
        "_Z19BreakableDestructorPvii") {
    using namespace wave160;
    Sides sides;
    if (!setup(c, sides)) return;
    int32_t saved[2] = {*g_plugin[0], *g_plugin[1]};
    runBreak(c);
    *g_plugin[0] = saved[0];
    *g_plugin[1] = saved[1];
}
