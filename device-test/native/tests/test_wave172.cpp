// Differential A/B wave 172: audit ulang sisa
// sesudah wave171 menilai ulang kantong
// blanket-label (preseden wave140-171) dan
// jujur -- RQ_Command_rqTextureWrap(char*&)
// (236, TU asal RWMBR/SDK/rq/es2/RQES2Texture.cpp,
// rev source/game/Renderer/RQES2Texture.cpp)
// = 1 simbol, 236 byte, 1 badan, 1 case. HEAD
// 19e95df (wave171), verified 12.636/18.265
// (69,18%), cases 15.377, ADB offline saat
// ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.287 baris / 1.263 nama
// unik / 884.408 byte, semuanya `reversed`;
// sesudah file ini 1.286 / 1.262 / 884.172,
// cases 15.377 -> 15.378. Rekonsiliasi: klaim
// DT_TEST menutup 16.978 baris (12.636 verified
// + 4.342 reversed menunggu lulus perangkat);
// sesudah file ini 16.979 (12.636 + 4.343).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan simbol di
// bawah tidak ada di case tak-terlihat mana pun.
// Tepat 1 baris ledger.
//
// Penilaian ulang (alasan baru terhadap label
// blanket RQES2Texture di daftar hindari
// wave39-171; kandidat wave170-171, tidak pernah
// ditolak per simbol direct-bl/gate): badan ini
// daun texture-param terakhir TU yang sama
// dengan MipMode/Aniso wave170, berbagi
// BindScratch ter-inline dan global
// ES2Texture::curActiveTexture/boundTextures
// yang sama, bukan orkestrasi keluarga itu --
// satu setup wave170 menutupnya. Semantik:
// tex=qword di cursor, xWrap=int32 cursor+8,
// yWrap=int32 cursor+12, cursor+=16,
// texID=tex[+0x30] dimuat sebelum sink mana pun;
// curActiveTexture != 5 -> glActiveTexture
// (0x84C5) lalu curActiveTexture=5 (menimpa
// mutasi sink); glBindTexture(0xDE1, texID);
// boundTextures[5]=texID sesudah Bind (menimpa
// mutasi Bind atas slot itu) sebelum param mana
// pun. xWrap 0/1 -> glTexParameteri(0xDE1,
// 0x2802, 0x2901/0x812F), selain itu tanpa param
// S (quirk); yWrap 0/1 -> tail glTexParameteri
// (0xDE1, 0x2803, 0x2901/0x812F), selain itu
// kembali tanpa param T. Seluruh badan teramati
// persis di perekam GOT kedua DSO + global
// curActiveTexture/boundTextures[8] di-seed
// in-place per sisi + fabrikasi tex/payload per
// sisi (3 tex + 2 payload per sisi untuk mutasi
// tukar dan reentransi). Isi seberang sink (gl*
// sungguhan) tidak diklaim.
//
// Bukti badan, tanpa divergensi terbukti, tanpa
// fix source gelombang ini (TERAMATI disasm/
// dynsym/relokasi libGTASA.so ab39a4ce di
// samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian
// slot ini + kompilasi NDK clang -O2 -fPIC TU
// rev RQES2Texture.cpp, badan rev Wrap 200 byte
// urutan sink/global sama; beda jadwal tak
// teramati pada domain fabrikasi: orig cursor
// disimpan +8 lalu +12 lalu +16 sebelum texID
// dimuat, rev cursor sekali +16 sesudah payload
// dan curActiveTexture dibaca sebelum texID --
// tidak ada sink di antaranya; rev banding
// unsigned xWrap/yWrap > 1 + csel, orig rantai
// cbz/cmp #1 -- setara untuk semua int32):
// orig rqTextureWrap 0x2659E8: x8=[x0], x12=[x8]
// (tex, post-inc cursor+16 di x9), cursor+8/+12
// tersimpan, w21=[x8,#8] xWrap, w20=[x8,#12]
// yWrap, cursor+16 tersimpan; x22=[GOT 0x84CBB0
// -> curActiveTexture 0x852338
// _ZN10ES2Texture16curActiveTextureE],
// w19=[x12,#0x30] texID, w8=[x22], cmp #5, b.eq
// lewati; w0=0x84C5 bl PLT glActiveTexture
// (JUMP_SLOT 0x840C10, UND), str 5,[x22]; w0=
// 0xDE1,w1=w19 bl PLT glBindTexture (JUMP_SLOT
// 0x844EA0, UND); x8=[GOT 0x84E398 ->
// boundTextures 0x85233C
// _ZN10ES2Texture13boundTexturesE], str
// w19,[x8,#0x14] bound[5]; xWrap 0 -> ParamI
// (JUMP_SLOT 0x845AC8, UND) (0xDE1,0x2802,
// 0x2901), 1 -> (0xDE1,0x2802,0x812F), selain
// itu lewati; yWrap 0/1 -> tail PLT sama
// (0xDE1,0x2803,0x2901/0x812F), selain itu ret.
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case; kode lain
// pemakai slot tidak jalan selama case kecuali
// kode test sendiri yang berbagi slot rev --
// perekam bukan-klaim di luar klaim; setup gagal
// eksplisit bila slot/global rev hilang, slot
// GOT data/fungsi orig tidak menunjuk target
// ledger, slot curActiveTexture/boundTextures
// polos di DSO rev menunjuk storage selain rev,
// storage global tumpang-tindih, slot UND orig
// null, atau fn orig bukan base+alamat ledger
// persis). Global orig di-seed in-place
// base+0x852338 dan base+0x85233C, bukan slotnya
// yang dipatch; rev via revNamedFn
// rev__ZN10ES2Texture16curActiveTextureE +
// rev__ZN10ES2Texture13boundTexturesE; nilai
// curActiveTexture + kedelapan boundTextures
// kedua sisi disimpan dan dipulihkan utuh
// sesudah case. Flag reentransi perekam
// disimpan/dipulihkan di invokeClaim agar sink
// luar sesudah reentransi tetap terekam
// (pelajaran wave167-171). Asimetri dinyatakan:
// alamat storage global/fabrikasi berbeda antar
// sisi secara inheren, perekam hanya mencatat
// nilai/hash ternormalisasi persis. Oracle
// log+state persis + model-check hadir/absen per
// skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, di sink pemilik
// mode pada hitungan pertama -- mode 16/20 pada
// glTexParameteri kedua -- pada fabrikasi/
// global klaim yang sedang jalan; panggilan
// kedua memakai fabrikasi yang sama tanpa seed
// ulang): 11 curActiveTexture ditukar di Active
// (ditulis ulang 5 sesudah sink), 12 texID tex0
// + xWrap/yWrap payload ditukar di Active
// (Bind/param nilai lama), 13 curActiveTexture
// + bound[5] ditukar di Bind (cur tetap mutasi,
// bound ditimpa texID), 14 texID + xWrap/yWrap
// ditukar di Bind (bound/param nilai lama), 15
// cur/bound[5]/texID/xWrap/yWrap ditukar di
// ParamI pertama (param T nilai lama bila xWrap
// valid; mutasi bound tidak ditimpa lagi), 16
// pertukaran sama di ParamI kedua (tidak dibaca
// sesudahnya; tidak pernah terpicu bila hanya
// satu ParamI), 17 reentransi Wrap tex1 (1,1) di
// Active (dalam Active lagi karena cur belum
// ditulis 5, bound akhir milik luar), 18
// reentransi di Bind (bound akhir milik luar),
// 19 reentransi di ParamI pertama (param T luar
// tetap jalan bila xWrap valid, bound akhir
// milik dalam), 20 reentransi di ParamI kedua
// (tail, bound akhir milik dalam). Jadwal/
// reload lain tidak diskrip.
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
// hindari wave39-171 utuh (CCheat selain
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
// Target wave167 + Bind/Shutdown wave168 +
// BindShadow/glViewport wave171,
// Interior Shop/BreakObject selain
// BreakablePluginAttach wave158 + Destructor
// wave160/clouds/fluff selain badan daun
// Shutdown wave152, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader selain badan
// daun rqTargetDelete wave167 + Select/Scissor
// wave169 + MipMode/Aniso wave170 + Wrap ini,
// CGlass/C3dMarkers/
// CMirrors selain badan daun wave152/161/164/
// 165, im3dpipe, callback traversal Clump/Ped/
// Models, CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects selain badan daun Close wave151 --
// _ColEntityCache_Add tetap ditolak per simbol
// direct-bl di atas, WaterLevel selain badan
// daun wave160-162, CFileLoader, CAEAudio
// Hardware selain PauseAllSounds wave154, p2core
// selain _rxPipelineClose wave163, MP3Bank,
// AEStream selain Pause wave159, ColStore/
// IplStore selain AddCollisionNeededAtPosn
// wave150 + badan daun wave166, Shopping, D0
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
// kantong wave92-170 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.286
// ala wave92/111/114/117-172; CStreaming::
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
// diklaim gelombang ini): RQ_Command_
// rqDrawNonIndexed 200. Simbol besar berikut
// tetap keluarga hindari: CCamera::CamControl
// 13048, NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: isi seberang sink tidak diklaim
// (perekam menggantikannya), sink memutasi slot
// GOT itu sendiri, payload/cursor/global/tex
// yang beralias satu sama lain (fabrikasi
// terpisah; muat payload tak-sejajar tidak
// diskrip -- orig ldr qword, rev memcpy),
// tex null (crash muat texID yang sama kedua
// sisi, tidak diskrip), slot GOT/global rev di
// DSO terkunci 12527bfd belum teruji (setup
// gagal eksplisit bila hilang), dynamic-init
// libdtrev dineuter infra, fabrikasi di-seed per
// skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w172_rq_texture_wrap
//     _Z24RQ_Command_rqTextureWrapRPc 0x2659E8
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

namespace wave172 {

constexpr size_t kTexSize = 0x38;
constexpr size_t kPaySize = 0x40;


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
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}

alignas(8) static unsigned char g_tex[2][3][kTexSize];
alignas(8) static unsigned char g_pay[2][2][kPaySize];
uint32_t* g_cur[2] = {nullptr, nullptr};
uint32_t* g_bound[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
char** g_cursorSlot = nullptr;
int g_curPay = 0;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_activeCount = 0, g_bindCount = 0, g_paramICount = 0;

void setPtrAt(unsigned char* base, size_t off, const void* v) {
    std::memcpy(base + off, &v, sizeof v);
}
void* getPtrAt(const unsigned char* base, size_t off) {
    void* v = nullptr;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void setU32At(unsigned char* base, size_t off, uint32_t v) {
    std::memcpy(base + off, &v, sizeof v);
}
uint32_t getU32At(const unsigned char* base, size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, base + off, sizeof v);
    return v;
}
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}

void seedAll(int side) {
    for (int i = 0; i < 3; ++i) {
        fillPattern(g_tex[side][i], kTexSize, 79 + i);
        setU32At(g_tex[side][i], 0x30, 0xA1000001u + (uint32_t)i);
    }
    for (int i = 0; i < 2; ++i)
        fillPattern(g_pay[side][i], kPaySize, 83 + i);
    *g_cur[side] = 0;
    for (int i = 0; i < 8; ++i)
        g_bound[side][i] = 0xB0000000u + (uint32_t)i;
    g_curPay = 0;
    g_cursorSlot = nullptr;
}
std::string snap() {
    std::string s = "cur=" + hex32(*g_cur[g_side]) + ",bound=[";
    for (int i = 0; i < 8; ++i) {
        if (i) s += ",";
        s += hex32(g_bound[g_side][i]);
    }
    s += "],cursor=";
    if (g_cursorSlot && *g_cursorSlot) {
        long off = (long)(reinterpret_cast<unsigned char*>(
                              *g_cursorSlot) -
                          g_pay[g_side][g_curPay]);
        s += "PAY" + num(g_curPay) + "+" + num(off);
    } else {
        s += "none";
    }
    for (int i = 0; i < 3; ++i)
        s += ",tex" + num(i) + "id=" +
             hex32(getU32At(g_tex[g_side][i], 0x30));
    // Hash ternormalisasi: qword sejajar yang
    // menunjuk fabrikasi sisi ini diganti indeks
    // tag-nya, agar alamat fabrikasi yang berbeda
    // antar sisi tidak membedakan log.
    auto hashNorm = [](const unsigned char* src, size_t n) {
        unsigned char buf[kPaySize];
        std::memcpy(buf, src, n);
        for (size_t off = 0; off + 8 <= n; off += 8) {
            void* q = getPtrAt(buf, off);
            uint64_t tag = 0;
            for (int i = 0; i < 3; ++i)
                if (q == (void*)g_tex[g_side][i])
                    tag = 0x2000 + (uint64_t)i;
            for (int i = 0; i < 2; ++i)
                if (q == (void*)g_pay[g_side][i])
                    tag = 0x3000 + (uint64_t)i;
            if (tag) std::memcpy(buf + off, &tag, 8);
        }
        return hashBytes(buf, n);
    };
    for (int i = 0; i < 3; ++i)
        s += ",texHash" + num(i) + "=" +
             hashNorm(g_tex[g_side][i], kTexSize);
    for (int i = 0; i < 2; ++i)
        s += ",payHash" + num(i) + "=" +
             hashNorm(g_pay[g_side][i], kPaySize);
    return s;
}
void dumpState() {
    out("state active=" + num(g_activeCount) +
        " bind=" + num(g_bindCount) +
        " parami=" + num(g_paramICount) + " " + snap());
}
void invokeClaim() {
    // Flag disimpan/dipulihkan: sink luar sesudah
    // reentransi tetap terekam.
    bool saved = g_inClaim;
    g_inClaim = true;
    using Fn = void (*)(char*&);
    reinterpret_cast<Fn>(g_claimFn[g_side])(*g_cursorSlot);
    g_inClaim = saved;
}
void invoke(int pay, int off) {
    char* cursor =
        reinterpret_cast<char*>(g_pay[g_side][pay]) + off;
    char** savedSlot = g_cursorSlot;
    int savedPay = g_curPay;
    g_cursorSlot = &cursor;
    g_curPay = pay;
    invokeClaim();
    dumpState();
    g_cursorSlot = savedSlot;
    g_curPay = savedPay;
}
void setPayload(int pay, int off, int tex, int32_t xWrap,
                int32_t yWrap) {
    setPtrAt(g_pay[g_side][pay], (size_t)off,
             (const void*)g_tex[g_side][tex]);
    setU32At(g_pay[g_side][pay], (size_t)off + 8,
             (uint32_t)xWrap);
    setU32At(g_pay[g_side][pay], (size_t)off + 12,
             (uint32_t)yWrap);
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// lihat header 11-20. Mode hanya dikonsumsi sink
// pemiliknya, pada hitungan pertama (16/20 pada
// ParamI kedua), dan selalu pada fabrikasi/
// global klaim yang sedang jalan.
void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 11:
        *g_cur[g_side] = 9;
        break;
    case 12:
    case 14:
        setU32At(g_tex[g_side][0], 0x30, 0x66660001u);
        setPayload(0, 0, 0, 1, 1);
        break;
    case 13:
        *g_cur[g_side] = 9;
        g_bound[g_side][5] = 0x66660005u;
        break;
    case 15:
    case 16:
        *g_cur[g_side] = 9;
        g_bound[g_side][5] = 0x66660005u;
        setU32At(g_tex[g_side][0], 0x30, 0x66660001u);
        setPayload(0, 0, 0, 1, 1);
        break;
    case 17:
    case 18:
    case 19:
    case 20:
        invoke(1, 0);
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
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

void rec_Active(uint32_t texture) {
    if (!recActive()) return;
    ++g_activeCount;
    g_inRecorder = true;
    out("glActiveTexture[sink](texture=" + hex32(texture) +
        "," + snap() + ")");
    g_inRecorder = false;
    if (g_activeCount == 1)
        tryMutate({11, 12, 17});
}
void rec_Bind(uint32_t target, uint32_t texture) {
    if (!recActive()) return;
    ++g_bindCount;
    g_inRecorder = true;
    out("glBindTexture[sink](target=" + hex32(target) +
        ",tex=" + hex32(texture) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_bindCount == 1)
        tryMutate({13, 14, 18});
}
void rec_ParamI(uint32_t target, uint32_t pname, int32_t param) {
    if (!recActive()) return;
    ++g_paramICount;
    g_inRecorder = true;
    out("glTexParameteri[sink](target=" + hex32(target) +
        ",pname=" + hex32(pname) +
        ",param=" + hex32((uint32_t)param) + "," + snap() + ")");
    g_inRecorder = false;
    if (g_paramICount == 1) tryMutate({15, 19});
    if (g_paramICount == 2) tryMutate({16, 20});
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
    const char* mangled = "_Z24RQ_Command_rqTextureWrapRPc";
    g_claimFn[0] = c.origFn(mangled);
    g_claimFn[1] = c.revFn(mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, "w172 fn orig/rev");
        return false;
    }
    uintptr_t base = dsoBase(g_claimFn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  base + 0x2659E8u;
    c.check(ok, "w172 orig alamat ledger");
    if (!ok) return false;
    // Global per sisi: orig base+alamat symtab
    // (diakses via GOT), rev rev_<nama>; slot GOT
    // data orig harus menunjuk storage itu sebelum
    // di-seed.
    g_cur[0] = reinterpret_cast<uint32_t*>(base + 0x852338u);
    g_bound[0] = reinterpret_cast<uint32_t*>(base + 0x85233Cu);
    g_cur[1] = reinterpret_cast<uint32_t*>(c.revNamedFn(
        "rev__ZN10ES2Texture16curActiveTextureE"));
    g_bound[1] = reinterpret_cast<uint32_t*>(c.revNamedFn(
        "rev__ZN10ES2Texture13boundTexturesE"));
    if (!g_cur[1] || !g_bound[1]) ok = false;
    // Rentang storage kedua global kedua sisi tidak
    // tumpang-tindih (seed satu tidak menimpa lain,
    // rev bukan orig).
    if (ok) {
        struct Range {
            uintptr_t lo, hi;
        };
        const Range ranges[4] = {
            {reinterpret_cast<uintptr_t>(g_cur[0]),
             reinterpret_cast<uintptr_t>(g_cur[0]) + 4},
            {reinterpret_cast<uintptr_t>(g_bound[0]),
             reinterpret_cast<uintptr_t>(g_bound[0]) + 32},
            {reinterpret_cast<uintptr_t>(g_cur[1]),
             reinterpret_cast<uintptr_t>(g_cur[1]) + 4},
            {reinterpret_cast<uintptr_t>(g_bound[1]),
             reinterpret_cast<uintptr_t>(g_bound[1]) + 32}};
        for (int i = 0; i < 4; ++i)
            for (int j = i + 1; j < 4; ++j)
                if (ranges[i].lo < ranges[j].hi &&
                    ranges[j].lo < ranges[i].hi)
                    ok = false;
    }
    ok = ok &&
         *reinterpret_cast<void**>(base + 0x84CBB0u) ==
             reinterpret_cast<void*>(g_cur[0]) &&
         *reinterpret_cast<void**>(base + 0x84E398u) ==
             reinterpret_cast<void*>(g_bound[0]);
    c.check(ok, "w172 global orig/rev + slot GOT data orig");
    if (!ok) return false;
    // Slot GOT fungsi orig: gl* UND wajib non-null
    // sebelum dipatch perekam.
    ok = *reinterpret_cast<void**>(base + 0x840C10u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x844EA0u) !=
             nullptr &&
         *reinterpret_cast<void**>(base + 0x845AC8u) !=
             nullptr;
    c.check(ok, "w172 slot GOT fungsi orig target ledger");
    if (!ok) return false;
    // Slot GOT data global: nama mangled orig semua
    // menunjuk storage orig, rev nama rev_ ada dan
    // semua menunjuk storage rev, nama polos di DSO
    // rev (bila ada) wajib menunjuk storage rev
    // juga -- selain itu badan rev bisa membaca
    // global orig, setup gagal eksplisit.
    {
        struct DataName {
            const char* orig;
            const char* rev;
            void* storage[2];
        };
        const DataName data[2] = {
            {"_ZN10ES2Texture16curActiveTextureE",
             "rev__ZN10ES2Texture16curActiveTextureE",
             {reinterpret_cast<void*>(g_cur[0]),
              reinterpret_cast<void*>(g_cur[1])}},
            {"_ZN10ES2Texture13boundTexturesE",
             "rev__ZN10ES2Texture13boundTexturesE",
             {reinterpret_cast<void*>(g_bound[0]),
              reinterpret_cast<void*>(g_bound[1])}}};
        for (const DataName& d : data) {
            int foundOrig = 0, foundRev = 0;
            for (void** slot :
                 findGotSlots(g_claimFn[0], d.orig)) {
                ++foundOrig;
                if (*slot != d.storage[0]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[1], d.rev)) {
                ++foundRev;
                if (*slot != d.storage[1]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[1], d.orig)) {
                if (*slot != d.storage[1]) ok = false;
            }
            if (foundOrig < 1 || foundRev < 1) ok = false;
        }
    }
    c.check(ok, "w172 slot GOT data global kedua DSO");
    if (!ok) return false;
    auto patchSink = [&](std::initializer_list<const char*> aliases,
                         void* value, int found[2]) {
        for (const char* name : aliases) {
            for (int side = 0; side < 2; ++side) {
                const std::string names[2] = {
                    name, std::string("rev_") + name};
                for (const std::string& n : names) {
                    for (void** slot : findGotSlots(
                             g_claimFn[side], n.c_str())) {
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
    requireSink({"glActiveTexture"},
                reinterpret_cast<void*>(&rec_Active),
                "w172 slot GOT glActiveTexture");
    requireSink({"glBindTexture"},
                reinterpret_cast<void*>(&rec_Bind),
                "w172 slot GOT glBindTexture");
    requireSink({"glTexParameteri"},
                reinterpret_cast<void*>(&rec_ParamI),
                "w172 slot GOT glTexParameteri");
    c.check(ok, "w172 GOT patch");
    return ok;
}

struct SavedGlobals {
    uint32_t cur[2];
    uint32_t bound[2][8];
    void save() {
        for (int side = 0; side < 2; ++side) {
            cur[side] = *g_cur[side];
            for (int i = 0; i < 8; ++i)
                bound[side][i] = g_bound[side][i];
        }
    }
    void restore() {
        for (int side = 0; side < 2; ++side) {
            *g_cur[side] = cur[side];
            for (int i = 0; i < 8; ++i)
                g_bound[side][i] = bound[side][i];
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
        g_activeCount = g_bindCount = g_paramICount = 0;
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

std::string counts(int active, int bind, int parami) {
    return "state active=" + num(active) +
           " bind=" + num(bind) +
           " parami=" + num(parami) + " ";
}
const char* kBoundSeed =
    "bound=[b0000000,b0000001,b0000002,b0000003,"
    "b0000004,b0000005,b0000006,b0000007]";

void runWrap(dt::Ctx& c) {
    // Dasar (0,0)/(1,1)/(0,1)/(1,0): Active sekali
    // (cur 0->5), S/T REPEAT/CLAMP per sumbu tiap
    // panggilan, bound[5] mengikuti tex terakhir,
    // slot bound lain tidak disentuh.
    script(c,
           {"glActiveTexture[sink](texture=000084c5,"
            "cur=00000000,",
            "glBindTexture[sink](target=00000de1,"
            "tex=a1000001,cur=00000005,",
            std::string(kBoundSeed) + ",cursor=PAY0+16,",
            "glTexParameteri[sink](target=00000de1,"
            "pname=00002802,param=00002901,",
            "pname=00002803,param=00002901,",
            "pname=00002802,param=0000812f,",
            "pname=00002803,param=0000812f,",
            counts(1, 4, 8), "cur=00000005,",
            "b0000004,a1000001,b0000006,b0000007]",
            "cursor=PAY0+64,"},
           {},
           "w172 wrap dasar",
           [&](int side) {
               (void)side;
               setPayload(0, 0, 0, 0, 0);
               setPayload(0, 16, 1, 1, 1);
               setPayload(0, 32, 2, 0, 1);
               setPayload(0, 48, 0, 1, 0);
               invoke(0, 0);
               invoke(0, 16);
               invoke(0, 32);
               invoke(0, 48);
           });
    // Cur sudah 5: tanpa Active.
    script(c,
           {"glBindTexture[sink](target=00000de1,"
            "tex=a1000001,cur=00000005,",
            "pname=00002802,param=0000812f,",
            "pname=00002803,param=00002901,",
            counts(0, 1, 2)},
           {"glActiveTexture[sink]"},
           "w172 wrap cur lima",
           [&](int side) {
               *g_cur[side] = 5;
               setPayload(0, 0, 0, 1, 0);
               invoke(0, 0);
           });
    // Cur ekstrem 255/6/-1: Active tiap panggilan,
    // ditulis ulang 5 sesudah sink.
    script(c,
           {"glActiveTexture[sink](texture=000084c5,"
            "cur=000000ff,",
            "glActiveTexture[sink](texture=000084c5,"
            "cur=00000006,",
            "glActiveTexture[sink](texture=000084c5,"
            "cur=ffffffff,",
            counts(3, 3, 6), "cur=00000005,"},
           {},
           "w172 wrap cur ekstrem",
           [&](int side) {
               setPayload(0, 0, 0, 0, 0);
               *g_cur[side] = 255;
               invoke(0, 0);
               *g_cur[side] = 6;
               invoke(0, 0);
               *g_cur[side] = 0xFFFFFFFFu;
               invoke(0, 0);
           });
    // Wrap tak dikenal/campuran: (2,-1) dan
    // (INT_MAX,INT_MIN) bind+bound[5] saja tanpa
    // param (quirk); (2,0) hanya T REPEAT; (1,3)
    // hanya S CLAMP.
    script(c,
           {"pname=00002803,param=00002901,",
            "pname=00002802,param=0000812f,",
            counts(0, 4, 2), "cur=00000005,",
            "b0000004,a1000001,b0000006,b0000007]",
            "cursor=PAY0+64,"},
           {"glActiveTexture[sink]",
            "pname=00002802,param=00002901",
            "pname=00002803,param=0000812f"},
           "w172 wrap tak dikenal",
           [&](int side) {
               *g_cur[side] = 5;
               setPayload(0, 0, 0, 2, -1);
               setPayload(0, 16, 1, 2147483647,
                          -2147483647 - 1);
               setPayload(0, 32, 2, 2, 0);
               setPayload(0, 48, 0, 1, 3);
               invoke(0, 0);
               invoke(0, 16);
               invoke(0, 32);
               invoke(0, 48);
           });
    // texID 0 / 0xFFFFFFFF diteruskan bit persis.
    script(c,
           {"glBindTexture[sink](target=00000de1,"
            "tex=00000000,",
            "glBindTexture[sink](target=00000de1,"
            "tex=ffffffff,",
            counts(0, 2, 4),
            "b0000004,ffffffff,b0000006,b0000007]"},
           {"glActiveTexture[sink]"},
           "w172 wrap texid ekstrem",
           [&](int side) {
               *g_cur[side] = 5;
               setU32At(g_tex[side][0], 0x30, 0);
               setPayload(0, 0, 0, 0, 1);
               invoke(0, 0);
               setU32At(g_tex[side][0], 0x30, 0xFFFFFFFFu);
               setPayload(0, 0, 0, 1, 0);
               invoke(0, 0);
           });
    // Mutasi 11 cur ditukar di Active: ditulis
    // ulang 5. Mutasi 12 texID/xWrap/yWrap ditukar
    // di Active: Bind/param nilai lama.
    script(c,
           {"mutasi(mode=11)",
            "glBindTexture[sink](target=00000de1,"
            "tex=a1000001,cur=00000005,",
            counts(1, 1, 2)},
           {"cur=00000009"},
           "w172 wrap mutasi 11",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 11;
               setPayload(0, 0, 0, 0, 0);
               invoke(0, 0);
           });
    script(c,
           {"mutasi(mode=12)", "tex=a1000001,",
            "pname=00002802,param=00002901,",
            "pname=00002803,param=00002901,",
            counts(1, 1, 2), "tex0id=66660001,"},
           {"tex=66660001", "param=0000812f"},
           "w172 wrap mutasi 12",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 12;
               setPayload(0, 0, 0, 0, 0);
               invoke(0, 0);
           });
    // Mutasi 13 cur/bound[5] ditukar di Bind: cur
    // tetap mutasi, bound ditimpa texID. Mutasi 14
    // texID/xWrap/yWrap ditukar di Bind:
    // bound/param nilai lama.
    script(c,
           {"mutasi(mode=13)",
            "pname=00002802,param=00002901,cur=00000009,"
            "bound=[b0000000,b0000001,b0000002,b0000003,"
            "b0000004,a1000001,",
            counts(1, 1, 2), "cur=00000009,"},
           {"66660005"},
           "w172 wrap mutasi 13",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 13;
               setPayload(0, 0, 0, 0, 1);
               invoke(0, 0);
           });
    script(c,
           {"mutasi(mode=14)",
            "b0000004,a1000001,b0000006,b0000007]",
            "pname=00002802,param=00002901,",
            "pname=00002803,param=00002901,",
            counts(1, 1, 2), "tex0id=66660001,"},
           {"param=0000812f"},
           "w172 wrap mutasi 14",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 14;
               setPayload(0, 0, 0, 0, 0);
               invoke(0, 0);
           });
    // Mutasi 15 di ParamI pertama (S): param T
    // nilai lama, mutasi bound tidak ditimpa lagi.
    // Varian xWrap tak dikenal: ParamI pertama
    // adalah T, mutasi sesudahnya tanpa param lain.
    script(c,
           {"mutasi(mode=15)",
            "pname=00002803,param=00002901,cur=00000009,"
            "bound=[b0000000,b0000001,b0000002,b0000003,"
            "b0000004,66660005,",
            counts(1, 1, 2), "tex0id=66660001,"},
           {"param=0000812f"},
           "w172 wrap mutasi 15",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 15;
               setPayload(0, 0, 0, 0, 0);
               invoke(0, 0);
           });
    script(c,
           {"mutasi(mode=15)",
            "pname=00002803,param=0000812f,cur=00000005,",
            counts(1, 1, 1), "cur=00000009,",
            "b0000004,66660005,b0000006,b0000007]"},
           {"pname=00002802"},
           "w172 wrap mutasi 15 x tak dikenal",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 15;
               setPayload(0, 0, 0, 2, 1);
               invoke(0, 0);
           });
    // Mutasi 16 di ParamI kedua (T tail): tidak
    // dibaca sesudahnya. Varian satu ParamI saja:
    // mode 16 tidak pernah terpicu.
    script(c,
           {"mutasi(mode=16)",
            "pname=00002803,param=00002901,cur=00000005,",
            counts(1, 1, 2), "cur=00000009,",
            "b0000004,66660005,b0000006,b0000007]"},
           {"param=0000812f"},
           "w172 wrap mutasi 16",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 16;
               setPayload(0, 0, 0, 0, 0);
               invoke(0, 0);
           });
    script(c,
           {"pname=00002803,param=00002901,",
            counts(1, 1, 1), "cur=00000005,",
            "b0000004,a1000001,b0000006,b0000007]"},
           {"mutasi(mode=16)", "pname=00002802"},
           "w172 wrap mutasi 16 tak terpicu",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 16;
               setPayload(0, 0, 0, 2, 0);
               invoke(0, 0);
           });
    // Reentransi Wrap tex1 (1,1) di Active: dalam
    // Active lagi (cur luar belum ditulis 5),
    // bersarang penuh, luar lanjut dan bound[5]
    // akhir milik luar; sink luar sesudah
    // reentransi terekam.
    script(c,
           {"mutasi(mode=17)", "reentransi-selesai",
            "pname=00002802,param=0000812f,",
            counts(2, 2, 4), "cur=00000005,",
            "b0000004,a1000001,b0000006,b0000007]"},
           {},
           "w172 wrap reentransi active",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 17;
               setPayload(0, 0, 0, 0, 0);
               setPayload(1, 0, 1, 1, 1);
               invoke(0, 0);
           });
    // Reentransi di Bind: dalam penuh, bound[5]
    // akhir milik luar.
    script(c,
           {"mutasi(mode=18)", "reentransi-selesai",
            "pname=00002802,param=0000812f,",
            counts(1, 2, 4), "cur=00000005,",
            "b0000004,a1000001,b0000006,b0000007]"},
           {},
           "w172 wrap reentransi bind",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 18;
               setPayload(0, 0, 0, 0, 0);
               setPayload(1, 0, 1, 1, 1);
               invoke(0, 0);
           });
    // Reentransi di ParamI pertama (S): dalam
    // penuh, param T luar sesudahnya, bound[5]
    // akhir milik dalam. Varian xWrap tak dikenal:
    // ParamI pertama adalah T luar, tanpa param
    // luar sesudah reentransi.
    script(c,
           {"mutasi(mode=19)", "reentransi-selesai",
            "pname=00002803,param=00002901,",
            counts(1, 2, 4), "cur=00000005,",
            "b0000004,a1000002,b0000006,b0000007]"},
           {},
           "w172 wrap reentransi parami pertama",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 19;
               setPayload(0, 0, 0, 0, 0);
               setPayload(1, 0, 1, 1, 1);
               invoke(0, 0);
           });
    script(c,
           {"mutasi(mode=19)", "reentransi-selesai",
            counts(1, 2, 3), "cur=00000005,",
            "b0000004,a1000002,b0000006,b0000007]"},
           {},
           "w172 wrap reentransi parami x tak dikenal",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 19;
               setPayload(0, 0, 0, 2, 0);
               setPayload(1, 0, 1, 1, 1);
               invoke(0, 0);
           });
    // Reentransi di ParamI kedua (T tail): dalam
    // penuh, bound[5] akhir milik dalam.
    script(c,
           {"mutasi(mode=20)", "reentransi-selesai",
            "pname=00002802,param=0000812f,",
            counts(1, 2, 4), "cur=00000005,",
            "b0000004,a1000002,b0000006,b0000007]"},
           {},
           "w172 wrap reentransi parami kedua",
           [&](int side) {
               (void)side;
               g_pre.mutateMode = 20;
               setPayload(0, 0, 0, 0, 0);
               setPayload(1, 0, 1, 1, 1);
               invoke(0, 0);
           });
}

} // namespace wave172

// ------------------------------------------------------------- case
DT_TEST(wave172, w172_rq_texture_wrap,
        "_Z24RQ_Command_rqTextureWrapRPc") {
    using namespace wave172;
    Sides sides;
    if (!setup(c, sides)) return;
    SavedGlobals saved;
    saved.save();
    runWrap(c);
    saved.restore();
}
