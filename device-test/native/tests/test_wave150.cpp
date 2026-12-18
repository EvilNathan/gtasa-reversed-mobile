// Differential A/B wave 150: audit ulang sisa
// sesudah wave149 menilai ulang kantong
// blanket-label (preseden wave140-142) dan
// jujur -- CColStore::AddCollisionNeededAtPosn
// (40, TU asal Collision/ColStore.cpp, rev
// source/game/Collision/ColStore.cpp) +
// CPlayerInfo::DeletePlayerSkin (44, TU asal
// Core/player.cpp, rev source/game/Core/
// PlayerInfo.cpp) = 2 simbol, 84 byte, 2 badan,
// 2 case. HEAD ca2e046 (wave149), verified
// 12.636/18.265 (69,18%), cases 15.331.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.333 baris / 1.309 nama
// unik / 890.332 byte, semuanya `reversed`;
// sesudah file ini 1.331 / 1.307 / 890.248,
// cases 15.331 -> 15.333. Rekonsiliasi: klaim
// DT_TEST menutup 16.932 baris (12.636 verified
// + 4.296 reversed menunggu lulus perangkat);
// sesudah file ini 16.934 (12.636 + 4.298).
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
// blanket ColStore/IplStore dan CPlayerInfo di
// daftar hindari wave39-149; kedua simbol ini
// tidak pernah ditolak per simbol, hanya kena
// label keluarganya): badan AddCollisionNeeded
// AtPosn bukan orkestrasi ColStore (tanpa pool,
// quad-tree, sink, atau panggilan apa pun) --
// hanya dua store global file-static:
// gCheckCollisionPosn = true; gCollisionPosn =
// posn (salin bitwise 12 byte, tanpa aritmetika
// FP: NaN payload/-0/denormal/inf diskrip).
// Nilai awal kedua global tidak dibaca (check
// awal 0/1/0x7F/0xFF dan posn awal sentinel
// diskrip, keduanya ditimpa). Input tidak
// dimutasi badan (hash fabrikasi + ekor sentinel
// di oracle). Tanpa cek null posn (quirk: bool
// ditulis dulu di orig lalu posn dibaca --
// posn null crash sesudah store bool, tidak
// diskrip). Badan DeletePlayerSkin bukan
// orkestrasi CPlayerInfo/CPlayerSkin -- hanya:
// if (m_pSkinTexture) { RwTextureDestroy(
// m_pSkinTexture); m_pSkinTexture = nullptr; }
// (field +0x1C8). Seluruh badan teramati persis
// di sink perekam GOT kedua DSO + fabrikasi
// player/texture per sisi; isi seberang sink
// (RwTextureDestroy sungguhan, termasuk hasil
// kembalinya yang diabaikan badan) tidak
// diklaim. Byte player di luar field dan byte
// texture tidak disentuh badan (sentinel +
// hash fabrikasi di oracle). Tanpa cek null
// this (quirk: crash saat field dibaca, tidak
// diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev):
// orig AddCollisionNeededAtPosn 0x3A5904:
// adrp 0x976000, strb #1,[+0xB8]
// (gCheckCollisionPosn 0x9760B8), ldr w8,
// [x0,#8] (z), adrp+add 0x9760AC
// (gCollisionPosn), str w8,[+8], ldr x8,[x0]
// (x/y), str x8,[posn], ret -- tanpa bl/PLT.
// Rev ColStore.cpp badan 0x28 byte: load x/y+z
// dulu, lalu strb #1, str x/y, str z -- urutan
// load/store beda hanya teramati pada alias
// posn tumpang-tindih global itu sendiri;
// dinyatakan unchecked di bawah, bukan
// divergensi wilayah terdefinisi fabrikasi
// biasa (pemanggil rev Streaming.cpp meneruskan
// playerPosn lokal). Global rev simbol lokal
// anonymous-namespace _ZN12_GLOBAL__N_114
// gCollisionPosnE / _ZN12_GLOBAL__N_119
// gCheckCollisionPosnE (preseden wave122/123),
// di-seed in-place via revNamedFn rev_+nama;
// orig di-seed in-place base+0x9760AC /
// base+0x9760B8 (global adrp, bukan GOT);
// keduanya disimpan dan dipulihkan utuh
// sesudah case. Asimetri dinyatakan: alamat
// storage global + fabrikasi input berbeda
// antar sisi secara inheren, oracle hanya
// mencatat bit posn/check persis + hash input.
// Orig DeletePlayerSkin 0x4F0C68: ldr x0,
// [x19,#0x1C8], cbz -> ret; bl PLT
// RwTextureDestroy (JUMP_SLOT tunggal
// 0x8456F0, _Z16RwTextureDestroyP9RwTexture);
// str xzr,[x19,#0x1C8], ret. Rev PlayerInfo.cpp
// badan 0x2C byte identik modulo frame
// (ldr/cbz/bl _Z16RwTextureDestroyP9RwTexture/
// str xzr). Tanpa divergensi terbukti, tanpa
// fix source. Sink GOT diganti perekam kedua
// DSO (rev dicoba nama rev_ + nama polos, semua
// slot bernama itu dipatch dan dipulihkan
// sesudah case; kode lain pemakai slot tidak
// jalan selama case kecuali kode test sendiri
// yang berbagi slot rev -- perekam di luar
// klaim berjalan mengembalikan argumen apa
// adanya tanpa mencatat, dinyatakan; setup
// gagal eksplisit bila slot/global rev hilang
// atau fn orig bukan base+alamat ledger
// persis). Oracle log+state persis +
// model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, semua di
// RwTextureDestroy pertama; panggilan kedua
// memakai fabrikasi yang sama tanpa seed
// ulang): 11 field m_pSkinTexture diganti
// TEX2 di dalam sink lalu ditimpa null store
// badan sesudah sink (bukti urutan sink->store;
// field saat masuk sink masih TEX lama); 12
// byte player[0] diganti di dalam sink (hash
// player berubah, field tetap null); 13 byte
// texture[0] diganti di dalam sink (hash
// texture berubah); 14 reentransi klaim di
// sink pertama (bersarang penuh dengan player
// nested + TEX2 sebelum store luar; kedua
// field akhir null, destroy tercatat dua kali
// berurutan TEX lalu TEX2). Hasil kembali
// perekam di-preset per skrip (null/TEX/
// sentinel) dan diabaikan badan. Jadwal/reload
// lain tidak diskrip. AddCollisionNeededAtPosn
// tanpa sink: mutasi hanya antar-panggilan
// oleh test sendiri (input diganti di antara
// dua panggilan fabrikasi yang sama, check
// tetap 1, posn mengikuti input kedua);
// reentransi tidak ada jalurnya di badan.
//
// Yang ditolak gelombang ini:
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
// wave39-149 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper selain badan daun
// callback wave146-149, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai
// klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware, p2core, MP3Bank, AEStream,
// ColStore/IplStore selain badan daun
// AddCollisionNeededAtPosn ini, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo
// selain badan daun DeletePlayerSkin ini,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World selain utilitas bebas,
// Roadsign/MobileMenu, nested Init/Fx Init,
// loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_System
// Initialize, CAEStreamingChannel, CAESound
// Manager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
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
// kantong wave92-149 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.331
// ala wave92/111/114/117-150; HDSkipInputData 16
// tetap gate forwarding walau saudara callback
// tuntas, SetRenderModeForShadowType 148 /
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
// Unchecked: posn null (orig store bool lalu
// crash saat posn dibaca, rev crash saat load
// sebelum store -- tidak diskrip), alias posn
// tumpang-tindih gCollisionPosn/
// gCheckCollisionPosn (urutan load/store orig
// vs rev beda -- tidak diskrip), this null
// DeletePlayerSkin (crash saat field dibaca --
// tidak diskrip), isi seberang sink
// RwTextureDestroy tidak diklaim (perekam
// menggantikannya; hasil kembali preset
// diabaikan badan), slot GOT/global rev di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip
// jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w150_add_collision_needed_at_posn
//     _ZN9CColStore24AddCollisionNeededAtPosnERK7CVector
//     0x3A5904
//   w150_delete_player_skin
//     _ZN11CPlayerInfo16DeletePlayerSkinEv
//     0x4F0C68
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

namespace wave150 {

constexpr size_t kInputSize = 0x20;
constexpr size_t kPlayerSize = 0x200;
constexpr size_t kTexSize = 0x40;
constexpr size_t kFieldOff = 0x1C8; // m_pSkinTexture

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

alignas(8) static unsigned char g_input[2][kInputSize];
alignas(8) static unsigned char g_player[2][kPlayerSize];
alignas(8) static unsigned char g_playerNested[kPlayerSize];
alignas(8) static unsigned char g_tex[2][kTexSize];
alignas(8) static unsigned char g_tex2[2][kTexSize];
unsigned char* g_posn[2] = {nullptr, nullptr};  // 12 byte
unsigned char* g_check[2] = {nullptr, nullptr}; // 1 byte
int g_side = 0;
void* g_deleteFn[2] = {nullptr, nullptr};
unsigned char* g_curPlayer = nullptr;
bool g_inClaim = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int returnMode = 0; // 0 null, 1 TEX, 2 sentinel
};
Preset g_pre;
int g_destroyCount = 0;

void seedInput(int side, uint32_t x, uint32_t y, uint32_t z) {
    std::memset(g_input[side], 0xA5, kInputSize);
    std::memcpy(g_input[side], &x, 4);
    std::memcpy(g_input[side] + 4, &y, 4);
    std::memcpy(g_input[side] + 8, &z, 4);
}
void seedGlobals(int side, unsigned char checkInit,
                 unsigned char posnSeed) {
    *g_check[side] = checkInit;
    std::memset(g_posn[side], posnSeed, 12);
}
std::string posnBits(int side) {
    uint32_t v[3];
    std::memcpy(v, g_posn[side], 12);
    return hex32(v[0]) + "," + hex32(v[1]) + "," +
           hex32(v[2]);
}
void dumpAddState(int side) {
    out("state check=" + num(*g_check[side]) +
        " posn=" + posnBits(side) +
        " inputHash=" +
        hashBytes(g_input[side], kInputSize));
}

void seedPlayer(unsigned char* player, unsigned char* tex) {
    for (size_t i = 0; i < kPlayerSize; ++i)
        player[i] = (unsigned char)((i * 19 + 3) & 0xFF);
    std::memcpy(player + kFieldOff, &tex, sizeof tex);
}
void seedTex(unsigned char* tex, unsigned char base) {
    for (size_t i = 0; i < kTexSize; ++i)
        tex[i] = (unsigned char)((i * 23 + base) & 0xFF);
}
std::string texTag(const unsigned char* p) {
    if (!p) return "NULL";
    if (p == g_tex[g_side]) return "TEX";
    if (p == g_tex2[g_side]) return "TEX2";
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
void dumpDeleteState() {
    out("state destroy=" + num(g_destroyCount) +
        " field=" + texTag(fieldOf(g_player[g_side])) +
        " nestedField=" + texTag(fieldOf(g_playerNested)) +
        " playerHash=" + playerHash(g_player[g_side]) +
        " nestedHash=" + playerHash(g_playerNested) +
        " texHash=" + hashBytes(g_tex[g_side], kTexSize) +
        " tex2Hash=" + hashBytes(g_tex2[g_side], kTexSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-14.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11: { // field diganti TEX2 di dalam sink
        unsigned char* tex = g_tex2[g_side];
        std::memcpy(g_curPlayer + kFieldOff, &tex,
                    sizeof tex);
        break;
    }
    case 12: // byte player[0] diganti di dalam sink
        g_curPlayer[0] ^= 0xFF;
        break;
    case 13: // byte texture[0] diganti di dalam sink
        g_tex[g_side][0] ^= 0xFF;
        break;
    case 14: { // reentransi klaim player nested
        seedPlayer(g_playerNested, g_tex2[g_side]);
        unsigned char* saved = g_curPlayer;
        g_curPlayer = g_playerNested;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(g_deleteFn[g_side])(
            g_playerNested);
        g_curPlayer = saved;
        out("reentransi-selesai");
        break;
    }
    default:
        break;
    }
}
void* rec_RwTextureDestroy(void* tex) {
    // Panggilan bukan-klaim yang berbagi slot rev:
    // kembalikan argumen apa adanya, tanpa mencatat
    // (isi seberang sink tidak diklaim).
    if (!g_inClaim) return tex;
    ++g_destroyCount;
    out("RwTextureDestroy[sink](tex=" +
        texTag(static_cast<unsigned char*>(tex)) +
        ",fieldSaatMasuk=" +
        texTag(fieldOf(g_curPlayer)) + ")");
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(13);
    maybeMutate(14);
    if (g_pre.returnMode == 1)
        return static_cast<void*>(g_tex[g_side]);
    if (g_pre.returnMode == 2)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(0xDEAD0000u));
    return nullptr;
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
    // Global posn/check kedua sisi disimpan/
    // dipulihkan utuh.
    unsigned char savedPosn[2][12];
    unsigned char savedCheck[2] = {0, 0};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_posn[i], savedPosn[i], 12);
                *g_check[i] = savedCheck[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* addFn[2],
           void* deleteFn[2]) {
    const char* addMangled =
        "_ZN9CColStore24AddCollisionNeededAtPosnERK7CVector";
    const char* deleteMangled =
        "_ZN11CPlayerInfo16DeletePlayerSkinEv";
    addFn[0] = c.origFn(addMangled);
    addFn[1] = c.revFn(addMangled);
    deleteFn[0] = c.origFn(deleteMangled);
    deleteFn[1] = c.revFn(deleteMangled);
    if (!addFn[0] || !addFn[1] || !deleteFn[0] ||
        !deleteFn[1]) {
        c.check(false, "w150 fn orig/rev");
        return false;
    }
    g_deleteFn[0] = deleteFn[0];
    g_deleteFn[1] = deleteFn[1];
    uintptr_t base = dsoBase(addFn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(addFn[0]) ==
                  base + 0x3A5904u &&
              reinterpret_cast<uintptr_t>(deleteFn[0]) ==
                  base + 0x4F0C68u;
    c.check(ok, "w150 orig alamat ledger");
    if (!ok) return false;
    g_posn[0] =
        reinterpret_cast<unsigned char*>(base + 0x9760AC);
    g_check[0] =
        reinterpret_cast<unsigned char*>(base + 0x9760B8);
    g_posn[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZN12_GLOBAL__N_114gCollisionPosnE"));
    g_check[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZN12_GLOBAL__N_119gCheckCollisionPosnE"));
    ok = g_posn[1] && g_check[1];
    c.check(ok, "w150 global rev gCollisionPosn/"
                "gCheckCollisionPosn");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedPosn[i], g_posn[i], 12);
        s.savedCheck[i] = *g_check[i];
    }
    s.saved = true;
    // Sink RwTextureDestroy kedua DSO (rev dicoba
    // nama rev_ + nama polos).
    for (int side = 0; side < 2; ++side) {
        int found = 0;
        const char* names[2] = {
            "_Z16RwTextureDestroyP9RwTexture",
            "rev__Z16RwTextureDestroyP9RwTexture"};
        for (const char* name : names) {
            for (void** slot :
                 findGotSlots(deleteFn[side], name)) {
                ++found;
                bool dup = false;
                for (auto& p : s.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(
                        slot, reinterpret_cast<void*>(
                                  &rec_RwTextureDestroy)))
                    ok = false;
            }
        }
        c.check(found >= 1, "w150 slot GOT RwTextureDestroy");
        if (found < 1) ok = false;
    }
    c.check(ok, "w150 GOT patch delete-player-skin");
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
        g_destroyCount = 0;
        g_inClaim = false;
        seedGlobals(side, 0, 0x5A);
        seedInput(side, 0, 0, 0);
        seedTex(g_tex[side], 7);
        seedTex(g_tex2[side], 41);
        seedPlayer(g_player[side], g_tex[side]);
        seedPlayer(g_playerNested, g_tex2[side]);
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

void runAddCollision(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, uint32_t x, uint32_t y,
                    uint32_t z, unsigned char checkInit,
                    unsigned char posnSeed) {
        seedGlobals(side, checkInit, posnSeed);
        seedInput(side, x, y, z);
        using Fn = void (*)(const void*);
        reinterpret_cast<Fn>(fn[side])(g_input[side]);
        dumpAddState(side);
    };
    // Dasar: check 0->1, posn salin bitwise
    // (1.5f,-2.25f,3.125f), input tidak dimutasi.
    // Panggilan kedua fabrikasi yang sama tanpa
    // seed global ulang, input diganti test di
    // antara panggilan: check tetap 1, posn
    // mengikuti input kedua.
    script(c,
           {"state check=1 posn=3fc00000,c0100000,40480000",
            "state check=1 posn=00000000,80000000,7f800000"},
           {"check=0", "check=255"},
           "w150 add dasar", [&](int side) {
               call(side, 0x3FC00000u, 0xC0100000u,
                    0x40480000u, 0, 0x5A);
               seedInput(side, 0x00000000u, 0x80000000u,
                         0x7F800000u);
               using Fn = void (*)(const void*);
               reinterpret_cast<Fn>(fn[side])(
                   g_input[side]);
               dumpAddState(side);
           });
    // Bit ekstrem: NaN payload, -inf, denormal
    // terkecil disalin bitwise tanpa aritmetika
    // FP; check awal 0xFF/0x7F/1 semua ditimpa 1
    // (nilai awal tidak dibaca); posn awal
    // sentinel berbeda tidak berpengaruh.
    script(c,
           {"state check=1 posn=7fc00001,ff800000,00000001",
            "state check=1 posn=7f7fffff,ff7fffff,00800000",
            "state check=1 posn=00000000,00000000,00000000"},
           {"check=255", "check=127"},
           "w150 add bit ekstrem", [&](int side) {
               call(side, 0x7FC00001u, 0xFF800000u,
                    0x00000001u, 0xFF, 0x11);
               call(side, 0x7F7FFFFFu, 0xFF7FFFFFu,
                    0x00800000u, 0x7F, 0x22);
               call(side, 0, 0, 0, 1, 0x33);
           });
}

void runDeletePlayerSkin(dt::Ctx& c, void* fn[2]) {
    auto invoke = [&](int side) {
        g_curPlayer = g_player[side];
        using Fn = void (*)(void*);
        g_inClaim = true;
        reinterpret_cast<Fn>(fn[side])(g_player[side]);
        g_inClaim = false;
        dumpDeleteState();
    };
    auto call = [&](int side, unsigned char* tex) {
        seedTex(g_tex[side], 7);
        seedTex(g_tex2[side], 41);
        seedPlayer(g_player[side], tex);
        seedPlayer(g_playerNested, g_tex2[side]);
        invoke(side);
    };
    // Field null: sink tidak jalan, field tetap
    // null; panggilan kedua fabrikasi yang sama
    // juga tanpa sink.
    script(c,
           {"state destroy=0 field=NULL"},
           {"RwTextureDestroy[sink]"},
           "w150 delete field null", [&](int side) {
               call(side, nullptr);
               invoke(side);
           });
    // Field TEX: sink sekali dengan argumen TEX
    // dan field saat masuk masih TEX (store null
    // sesudah sink), field akhir null; panggilan
    // kedua tanpa seed ulang tidak menyink lagi.
    // Hasil kembali perekam preset TEX diabaikan.
    script(c,
           {"RwTextureDestroy[sink](tex=TEX,"
            "fieldSaatMasuk=TEX)",
            "state destroy=1 field=NULL"},
           {"destroy=2"},
           "w150 delete dasar", [&](int side) {
               g_pre.returnMode = 1;
               call(side, g_tex[side]);
               invoke(side);
           });
    // Field TEX2 + hasil kembali sentinel
    // diabaikan badan, field tetap null.
    script(c,
           {"RwTextureDestroy[sink](tex=TEX2,"
            "fieldSaatMasuk=TEX2)",
            "state destroy=1 field=NULL"},
           {},
           "w150 delete tex2 sentinel", [&](int side) {
               g_pre.returnMode = 2;
               call(side, g_tex2[side]);
           });
    // Mutasi 11 di sink pertama: field diganti
    // TEX2 lalu ditimpa null store badan.
    script(c,
           {"mutasi(mode=11)",
            "state destroy=1 field=NULL"},
           {"field=TEX2"},
           "w150 delete mutasi field", [&](int side) {
               g_pre.mutateMode = 11;
               call(side, g_tex[side]);
           });
    // Mutasi 12/13: byte player/texture diganti
    // di dalam sink (hash berubah), field null.
    script(c,
           {"mutasi(mode=12)",
            "state destroy=1 field=NULL"},
           {},
           "w150 delete mutasi player", [&](int side) {
               g_pre.mutateMode = 12;
               call(side, g_tex[side]);
           });
    script(c,
           {"mutasi(mode=13)",
            "state destroy=1 field=NULL"},
           {},
           "w150 delete mutasi texture", [&](int side) {
               g_pre.mutateMode = 13;
               call(side, g_tex[side]);
           });
    // Mutasi 14 reentransi di sink pertama:
    // bersarang penuh (destroy TEX2 + field
    // nested null) sebelum store luar; destroy
    // tercatat TEX lalu TEX2, kedua field null.
    script(c,
           {"mutasi(mode=14)",
            "RwTextureDestroy[sink](tex=TEX,"
            "fieldSaatMasuk=TEX)",
            "RwTextureDestroy[sink](tex=TEX2,"
            "fieldSaatMasuk=TEX2)",
            "reentransi-selesai",
            "state destroy=2 field=NULL nestedField=NULL"},
           {},
           "w150 delete reentransi", [&](int side) {
               g_pre.mutateMode = 14;
               call(side, g_tex[side]);
           });
}

} // namespace wave150

// ------------------------------------------------------------- case
DT_TEST(wave150, w150_add_collision_needed_at_posn,
        "_ZN9CColStore24AddCollisionNeededAtPosnERK7CVector") {
    using namespace wave150;
    Sides sides;
    void* addFn[2];
    void* deleteFn[2];
    if (!setup(c, sides, addFn, deleteFn)) return;
    runAddCollision(c, addFn);
}

DT_TEST(wave150, w150_delete_player_skin,
        "_ZN11CPlayerInfo16DeletePlayerSkinEv") {
    using namespace wave150;
    Sides sides;
    void* addFn[2];
    void* deleteFn[2];
    if (!setup(c, sides, addFn, deleteFn)) return;
    runDeletePlayerSkin(c, deleteFn);
}
