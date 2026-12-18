// Differential A/B wave 149: audit ulang sisa
// sesudah wave148 menilai ulang kandidat bernama
// wave145 per sink/state dan jujur --
// BufferFillInputBuffer (128, callback literal
// src.fill_input_buffer, TU asal jpeg/jpeg.cpp,
// rev source/library/jpeg/L07Jpeg.cpp) = 1
// simbol, 128 byte, 1 badan, 1 case. HEAD
// e408342 (wave148), verified 12.636/18.265
// (69,18%), cases 15.330.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.334 baris / 1.310 nama
// unik / 890.460 byte, semuanya `reversed`;
// sesudah file ini 1.333 / 1.309 / 890.332,
// cases 15.330 -> 15.331. Rekonsiliasi: klaim
// DT_TEST menutup 16.931 baris (12.636 verified
// + 4.295 reversed menunggu lulus perangkat);
// sesudah file ini 16.932 (12.636 + 4.296).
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
// Simbol tepat 1 baris ledger.
//
// Penilaian ulang BufferFillInputBuffer
// (ditolak wave145: "memcpy 0x32000"): perekam
// prefiks wave146-148 menjawab soal transfer
// 0x32000 -- badan hanya meneruskan dst
// jpegBuffer + src GalleryBuffer()+jpegBuffer
// Offset + len tetap 0x32000 ke sink memcpy;
// perekam mencatat dst/srcOff/len persis dan
// hanya menyalin prefiks min(len,0x400) dari
// fabrikasi galeri (src di luar fabrikasi diisi
// pola deterministik dari srcOff, dinyatakan),
// jadi byte jpegBuffer di luar prefiks 0x400
// dan isi seberang sink (memcpy libc sungguhan,
// termasuk crash/OOB-nya pada src ekstrem/null)
// tidak diklaim. Kenapa jujur, bukan gate/
// orkestrasi murni atau keluarga hindari:
// dipanggil literal langsung dan seluruh badan
// teramati persis di sink perekam GOT kedua DSO
// + fabrikasi cinfo/src/galeri/FrontEnd per
// sisi + global jpegBuffer/jpegBufferOffset
// di-seed in-place per sisi. Bukan controller/
// wrapper jpeg: badan bukan orkestrasi
// dekompresi, hanya callback fill_input_buffer
// literal (orig JPegDecompressToVramFromBuffer
// 0x573B28 memuat GOT 0x851E68 GLOB_DAT ->
// 0x573AA4 dan menyimpannya di src+0x18 lewat
// stp di sp+0x18 dengan src=sp+8; rev
// L07Jpeg.cpp src.fill_input_buffer =
// BufferFillInputBuffer; saudara HD wave146-148
// dan BufferEmptyOutputBuffer/BufferSkipInput
// Data sudah terklaim). Isi badan:
// memcpy(jpegBuffer, *(FrontEndMenuManager+
// 0x60) + jpegBufferOffset, 0x32000);
// src->next_input_byte = jpegBuffer;
// src->bytes_in_buffer = 0x32000;
// jpegBufferOffset += 0x32000 (int32 wrap);
// kembali 1 selalu. jpegBufferOffset dibaca
// SEBELUM memcpy dan disimpan SESUDAH store
// src (mutasi 11/14 membuktikannya). Nilai awal
// next/bytes tidak dibaca badan (next null dan
// bytes ekstrem diskrip, keduanya ditimpa),
// field src lain (lima slot callback) dan byte
// cinfo selain src tidak disentuh badan
// (sentinel + hash fabrikasi di oracle). Tanpa
// cek null cinfo/src/galeri (quirk: memcpy
// tetap jalan; galeri null diskrip hanya
// terhadap perekam, cinfo/src null crash saat
// src dibaca sesudah memcpy -- tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// L07Jpeg.cpp: badan 0x78 byte, setara):
// orig 0x573AA4: ldr x8,[GOT 0x84F488]
// (FrontEndMenuManager GLOB_DAT -> 0xC1DE40),
// ldrsw x22,[0xC87BA8] (jpegBufferOffset),
// x20=0xC55BA8 (jpegBuffer), ldr x8,[x8,#0x60]
// (galeri), x1=x8+x22, w2=0x32000, bl PLT
// memcpy (JUMP_SLOT 0x83EF70, satu-satunya slot
// memcpy orig); ldr x8,[x19,#0x28] (src),
// w9=w22+0x32000, w0=1, str x20,[x8] (next),
// ldr x8,[x19,#0x28] lagi, str 0x32000,[x8,#8]
// (bytes), str w9,[0xC87BA8], ret. Rev urutan
// load/sink/store sama modulo relokasi .bss
// (jpegBuffer _ZL10jpegBuffer, jpegBufferOffset
// _ZL16jpegBufferOffset tepat sesudah buffer
// 0x32000, keduanya definisi tunggal di source;
// FrontEndMenuManager extern tak-termangle di
// L07Jpeg.cpp) dan pasangan store rev digabung
// stp next+bytes sesudah satu load src (orig
// load src dua kali; tanpa panggilan di antara
// store, beda hanya teramati pada alias
// src == &cinfo->src -- dinyatakan unchecked di
// bawah, bukan divergensi wilayah terdefinisi
// fabrikasi biasa). Tanpa divergensi terbukti,
// tanpa fix source. Sink GOT memcpy diganti
// perekam kedua DSO (rev dicoba nama rev_ +
// nama polos, semua slot bernama itu dipatch
// dan dipulihkan sesudah case; kode lain
// pemakai slot tidak jalan selama case kecuali
// kode test sendiri di libdtrev yang berbagi
// slot memcpy rev -- perekam meneruskan
// panggilan bukan-klaim, yaitu di luar klaim
// berjalan atau dst != jpegBuffer sisi aktif
// atau len != 0x32000, sebagai salin byte asli
// loop volatile agar tidak rekursif lewat PLT
// yang dipatch, dan hanya panggilan klaim
// persis yang dicatat + dibatasi prefiks;
// setup gagal eksplisit bila slot/global rev
// hilang atau fn orig bukan base+alamat ledger
// persis). Slot data GOT FrontEndMenuManager /
// _Z19FrontEndMenuManager kedua DSO (rev dicoba
// rev_ + polos; orig tepat 1 slot polos
// 0x84F488) dipatch ke objek fabrikasi
// FrontEnd yang sama, +0x60-nya di-seed per
// skrip ke galeri fabrikasi per sisi, dipulih
// kan sesudah case (preseden wave102). Global
// orig di-seed in-place base+0xC55BA8 (prefiks
// 0x400 dari jpegBuffer 0x32000) dan
// base+0xC87BA8 (offset), rev via revNamedFn
// rev__ZL10jpegBuffer / rev__ZL16jpegBuffer
// Offset (preseden wave143/146-148); prefiks +
// offset disimpan dan dipulihkan utuh sesudah
// case. Asimetri dinyatakan: alamat storage
// global + fabrikasi cinfo/src/galeri berbeda
// antar sisi secara inheren, perekam hanya
// mencatat tag JPEG-BUF/GAL/GAL2/NULL + srcOff/
// len + hash isi prefiks persis. Oracle
// log+state persis + model-check hadir/absen
// per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, semua di memcpy
// klaim pertama sesudah salin prefiks,
// panggilan kedua memakai fabrikasi yang sama
// tanpa seed ulang): 11 jpegBufferOffset
// diganti 777 di dalam memcpy lalu ditimpa
// store badan old+0x32000 (bukti load sebelum
// sink + store sesudah sink; panggilan kedua
// srcOff=old+0x32000); 12 src next/bytes
// diganti di dalam memcpy (next=+7, bytes=999)
// lalu ditimpa store badan (next=0,
// bytes=0x32000 -- bukti urutan sink->store);
// 13 FrontEnd+0x60 ditukar ke galeri kedua
// (panggilan kedua menyalin dari GAL2); 18 byte
// awal jpegBuffer diganti "MUT!" sesudah salin
// prefiks (hash buffer berubah, panggilan
// kedua menyalin ulang); 15 cinfo->src ditukar
// ke src nested (store badan masuk nested, src
// luar mempertahankan nilai awalnya); 16 byte
// cinfo[0] diganti di dalam memcpy (hash cinfo
// berubah, store src tetap); 17 slot callback
// src+0x18 diganti di dalam memcpy (hash src
// berubah, store next/bytes tetap); 14
// reentransi klaim di memcpy pertama (bersarang
// penuh dengan src nested sebelum store luar;
// offset akhir old+0x32000, BUKAN old+0x64000,
// karena store luar menimpa kemajuan nested).
// Jadwal/reload lain tidak diskrip.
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
// DoGameRestart 240 / DoGameState 800
// (orkestrasi GameState), load_file 320 (nv
// libs + alokasi + AAsset/ftell), CEntity::Add
// 76 (gate direct-bl GetBoundRect/Add(rect)
// se-TU), C3dMarkers::PlaceMarkerSet 72 (gate
// direct-bl PlaceMarker se-TU), Interior_c::
// Furnish 64 (dispatch direct-bl) / Exit 84
// (direct-bl Unfurnish), TheGame 48 /
// Render2dStuffAfterFade 52 / RenderMenus 68 /
// InitialiseGame 68 / DoRWStuffEndOfFrame 72
// (orkestrasi Main), CWeapon::InitialiseWeapons
// 60 / ShutdownWeapons 44 / UpdateWeapons 28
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
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal),
// NvCreateTextureFromHHDDSImage 432 (mahal),
// Models tersisa 20 baris jangan paksa, kantong
// kecil sisa (gate/skeleton/dtor D0 4-112 byte,
// CCheat 8-byte, Rs* stub, RenderQueue/
// CFileLoader/Interior SetupPeds-UpdatePeds 132
// direct-bl), dan sisa daftar hindari
// wave39-148 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper selain badan daun
// callback wave146-149 ini, deflate/trees,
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
// ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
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
// kantong wave92-148 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.333
// ala wave92/111/114/117-149; HDSkipInputData 16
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
// Unchecked: cinfo/src null (memcpy jalan lalu
// orig+rev sama-sama crash saat src dibaca --
// tidak diskrip), galeri null/offset ekstrem
// hanya terhadap perekam (memcpy asli crash/
// OOB -- seberang sink tidak diklaim), alias
// src == &cinfo->src (load src orig dua kali vs
// stp rev -- tidak diskrip), isi jpegBuffer di
// luar prefiks tersalin 0x400 dan isi seberang
// sink tidak diklaim (perekam membatasi salin
// prefiks; src luar fabrikasi diisi pola),
// slot GOT/global rev di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w149_buffer_fill_input_buffer
//     _Z21BufferFillInputBufferP22jpeg_decompress_struct
//     0x573AA4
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

namespace wave149 {

constexpr size_t kCinfoSize = 0x100;
constexpr size_t kSrcSize = 0x40;
constexpr size_t kSeedSize = 0x400;
constexpr size_t kGallerySize = 0x80000;
constexpr size_t kFrontSize = 0x100;
constexpr size_t kSrcOff = 0x28; // cinfo->src
constexpr size_t kGalleryPtrOff = 0x60;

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

alignas(8) static unsigned char g_cinfo[2][kCinfoSize];
alignas(8) static unsigned char g_src[2][kSrcSize];
alignas(8) static unsigned char g_cinfoNested[kCinfoSize];
alignas(8) static unsigned char g_srcNested[kSrcSize];
alignas(8) static unsigned char g_front[kFrontSize];
alignas(8) static unsigned char g_gallery[2][kGallerySize];
alignas(8) static unsigned char g_gallery2[kGallerySize];
unsigned char* g_buf[2] = {nullptr, nullptr};
int32_t* g_offset[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};
unsigned char* g_curCinfo = nullptr;
unsigned char* g_curSrc = nullptr;
unsigned char* g_curGallery = nullptr; // nullptr = galeri null
bool g_inClaim = false;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_memcpyCount = 0;

void seedBuffer(int side) {
    for (size_t i = 0; i < kSeedSize; ++i)
        g_buf[side][i] =
            (unsigned char)((i * 37 + 11) & 0xFF);
}
void seedGallery(int side) {
    for (size_t i = 0; i < kGallerySize; ++i)
        g_gallery[side][i] =
            (unsigned char)((i * 53 + 7) & 0xFF);
    for (size_t i = 0; i < kGallerySize; ++i)
        g_gallery2[i] =
            (unsigned char)((i * 29 + 3) & 0xFF);
}
void seedFront(unsigned char* gallery) {
    for (size_t i = 0; i < kFrontSize; ++i)
        g_front[i] = (unsigned char)((i * 17 + 5) & 0xFF);
    std::memcpy(g_front + kGalleryPtrOff, &gallery,
                sizeof gallery);
    g_curGallery = gallery;
}
void seedSrc(unsigned char* src, int side,
             int64_t offset, uint64_t bytesIn,
             bool nextNull = false) {
    std::memset(src, 0xD0, kSrcSize);
    unsigned char* next =
        nextNull ? nullptr : g_buf[side] + offset;
    std::memcpy(src, &next, sizeof next);
    std::memcpy(src + 0x08, &bytesIn, sizeof bytesIn);
    for (int i = 0; i < 5; ++i) {
        uint64_t cb = 0xCB00000000000000ull + (uint64_t)i;
        std::memcpy(src + 0x10 + i * 8, &cb, sizeof cb);
    }
}
void seedCinfo(unsigned char* cinfo, unsigned char* src) {
    for (size_t i = 0; i < kCinfoSize; ++i)
        cinfo[i] = (unsigned char)((i * 13 + 7) & 0xFF);
    std::memcpy(cinfo + kSrcOff, &src, sizeof src);
}
std::string srcTag(const unsigned char* src) {
    if (src == g_src[g_side]) return "SRC";
    if (src == g_srcNested) return "SRC-NESTED";
    return "asing";
}
std::string galleryTag(const unsigned char* p) {
    if (!p) return "NULL";
    if (p == g_gallery[g_side]) return "GAL";
    if (p == g_gallery2) return "GAL2";
    return "asing";
}
std::string srcFields(const unsigned char* src) {
    unsigned char* next = nullptr;
    uint64_t bytesIn = 0;
    std::memcpy(&next, src, sizeof next);
    std::memcpy(&bytesIn, src + 0x08, sizeof bytesIn);
    std::string nextOff =
        next ? num((long long)(next - g_buf[g_side]))
             : std::string("null");
    return "nextOff=" + nextOff +
           " bytes=" + num((long long)bytesIn) +
           " hash=" + hashBytes(src + 0x10,
                                kSrcSize - 0x10);
}
void dumpState() {
    unsigned char* cinfo = g_curCinfo;
    unsigned char* src = nullptr;
    std::memcpy(&src, cinfo + kSrcOff, sizeof src);
    unsigned char* gallery = nullptr;
    std::memcpy(&gallery, g_front + kGalleryPtrOff,
                sizeof gallery);
    // Hash cinfo/FrontEnd di luar field pointer:
    // sentinel fabrikasi harus utuh kecuali
    // mutasi 16 (cinfo) -- FrontEnd tidak dimutasi
    // selain ptr galeri mutasi 13.
    std::string cinfoHash =
        hashBytes(cinfo, kSrcOff) + "/" +
        hashBytes(cinfo + kSrcOff + 8,
                  kCinfoSize - kSrcOff - 8);
    std::string frontHash =
        hashBytes(g_front, kGalleryPtrOff) + "/" +
        hashBytes(g_front + kGalleryPtrOff + 8,
                  kFrontSize - kGalleryPtrOff - 8);
    out("state memcpy=" + num(g_memcpyCount) +
        " offset=" + num(*g_offset[g_side]) +
        " galeri=" + galleryTag(gallery) +
        " src=" + srcTag(src) +
        " aktif[" + srcFields(src) + "]" +
        " luar[" + srcFields(g_src[g_side]) + "]" +
        " nested[" + srcFields(g_srcNested) + "]" +
        " cinfoHash=" + cinfoHash +
        " frontHash=" + frontHash +
        " bufHash=" + hashBytes(g_buf[g_side],
                                kSeedSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-18.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11: // offset global diganti di dalam memcpy
        *g_offset[g_side] = 777;
        break;
    case 12: { // next/bytes diganti di dalam memcpy
        unsigned char* next = g_buf[g_side] + 7;
        uint64_t bytesIn = 999;
        std::memcpy(g_curSrc, &next, sizeof next);
        std::memcpy(g_curSrc + 0x08, &bytesIn,
                    sizeof bytesIn);
        break;
    }
    case 13: { // FrontEnd+0x60 ditukar ke galeri kedua
        unsigned char* gallery = g_gallery2;
        std::memcpy(g_front + kGalleryPtrOff, &gallery,
                    sizeof gallery);
        g_curGallery = gallery;
        break;
    }
    case 18: // byte awal jpegBuffer diganti
        std::memcpy(g_buf[g_side], "MUT!", 4);
        break;
    case 15: { // cinfo->src ditukar ke nested
        unsigned char* src = g_srcNested;
        std::memcpy(g_curCinfo + kSrcOff, &src,
                    sizeof src);
        break;
    }
    case 16: // byte cinfo[0] diganti
        g_curCinfo[0] ^= 0xFF;
        break;
    case 17: { // slot callback src+0x18 diganti
        uint64_t cb = 0xCB11111111111111ull;
        std::memcpy(g_curSrc + 0x18, &cb, sizeof cb);
        break;
    }
    case 14: { // reentransi klaim src nested
        seedSrc(g_srcNested, g_side, 9, 777);
        seedCinfo(g_cinfoNested, g_srcNested);
        unsigned char* savedCinfo = g_curCinfo;
        unsigned char* savedSrc = g_curSrc;
        g_curCinfo = g_cinfoNested;
        g_curSrc = g_srcNested;
        using Fn = uint8_t (*)(void*);
        uint8_t r = reinterpret_cast<Fn>(
            g_claimFn[g_side])(g_cinfoNested);
        out("bersarang-kembali=" + num(r));
        g_curCinfo = savedCinfo;
        g_curSrc = savedSrc;
        out("reentransi-selesai");
        break;
    }
    default:
        break;
    }
}
// Salin asli untuk panggilan bukan-klaim yang
// berbagi slot memcpy libdtrev: loop volatile
// agar kompiler tidak mengubahnya jadi panggilan
// memcpy rekursif lewat PLT yang sedang dipatch.
void* realCopy(void* dst, const void* src, size_t len) {
    volatile unsigned char* d =
        static_cast<volatile unsigned char*>(dst);
    const volatile unsigned char* s =
        static_cast<const volatile unsigned char*>(src);
    for (size_t i = 0; i < len; ++i) d[i] = s[i];
    return dst;
}
bool inGallery(const unsigned char* p, size_t need) {
    const unsigned char* bases[2] = {g_gallery[g_side],
                                     g_gallery2};
    for (const unsigned char* base : bases) {
        if (p >= base &&
            (size_t)(p - base) + need <= kGallerySize)
            return true;
    }
    return false;
}
void* rec_memcpy(void* dst, const void* src, size_t len) {
    bool isClaim = g_inClaim &&
                   dst == static_cast<void*>(g_buf[g_side]) &&
                   len == 0x32000;
    if (!isClaim) return realCopy(dst, src, len);
    ++g_memcpyCount;
    const unsigned char* s =
        static_cast<const unsigned char*>(src);
    // srcOff terhadap galeri yang terpasang saat
    // klaim mulai (g_curGallery); galeri null ->
    // src adalah offset itu sendiri.
    long long srcOff = g_curGallery
                           ? (long long)(s - g_curGallery)
                           : (long long)(uintptr_t)s;
    std::string tag = g_curGallery
                          ? galleryTag(g_curGallery)
                          : std::string("NULL");
    // Isi sink disimulasikan terbatas: prefiks
    // 0x400 disalin persis dari fabrikasi galeri
    // bila src di dalamnya; src di luar fabrikasi
    // (offset ekstrem/null) diisi pola
    // deterministik dari srcOff, dinyatakan --
    // byte di luar prefiks tidak diklaim.
    if (inGallery(s, kSeedSize)) {
        realCopy(g_buf[g_side], s, kSeedSize);
    } else {
        for (size_t i = 0; i < kSeedSize; ++i)
            g_buf[g_side][i] = (unsigned char)(
                (i * 31 + (size_t)(uint64_t)srcOff * 7) &
                0xFF);
    }
    out("memcpy[sink](dst=JPEG-BUF,src=" + tag + "+" +
        num(srcOff) + ",len=" + num((long long)len) +
        ",isi=" + escapeBytes(g_buf[g_side], 32) +
        ",isiHash=" + hashBytes(g_buf[g_side], kSeedSize) +
        ")");
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(13);
    maybeMutate(18);
    maybeMutate(15);
    maybeMutate(16);
    maybeMutate(17);
    maybeMutate(14);
    return dst;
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
    // Prefiks jpegBuffer + offset kedua sisi
    // disimpan/dipulihkan utuh.
    unsigned char savedBuf[2][kSeedSize];
    int32_t savedOffset[2] = {0, 0};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_buf[i], savedBuf[i],
                            kSeedSize);
                *g_offset[i] = savedOffset[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled =
        "_Z21BufferFillInputBufferP22jpeg_decompress_struct";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    uintptr_t base = dsoBase(fn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(fn[0]) ==
                  base + 0x573AA4u;
    c.check(ok, "w149 orig BufferFillInputBuffer alamat ledger");
    if (!ok) return false;
    g_buf[0] =
        reinterpret_cast<unsigned char*>(base + 0xC55BA8);
    g_offset[0] =
        reinterpret_cast<int32_t*>(base + 0xC87BA8);
    g_buf[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZL10jpegBuffer"));
    g_offset[1] = static_cast<int32_t*>(
        c.revNamedFn("rev__ZL16jpegBufferOffset"));
    ok = g_buf[1] && g_offset[1];
    c.check(ok, "w149 global rev jpegBuffer/jpegBufferOffset");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedBuf[i], g_buf[i], kSeedSize);
        s.savedOffset[i] = *g_offset[i];
    }
    s.saved = true;
    auto patchName = [&](int side, const std::string& name,
                         void* value, int& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            ++found;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    auto patchBoth = [&](const std::vector<const char*>& names,
                         void* value, const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            for (const char* name : names) {
                if (side)
                    patchName(side, std::string("rev_") + name,
                              value, found);
                patchName(side, name, value, found);
            }
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    patchBoth({"memcpy"},
              reinterpret_cast<void*>(&rec_memcpy),
              "w149 slot GOT memcpy");
    // FrontEndMenuManager: orig nama polos (extern
    // tak-termangle L07), rev juga slot termangle
    // berprefix rev_ dari TU lain; semua dipatch
    // ke fabrikasi yang sama selama case.
    patchBoth({"FrontEndMenuManager",
               "_Z19FrontEndMenuManager"},
              static_cast<void*>(g_front),
              "w149 slot GOT FrontEndMenuManager");
    c.check(ok, "w149 GOT patch buffer-fill-input-buffer");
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
        g_memcpyCount = 0;
        g_inClaim = false;
        seedBuffer(side);
        seedGallery(side);
        seedFront(g_gallery[side]);
        *g_offset[side] = 0;
        seedSrc(g_src[side], side, 5, 12345);
        seedCinfo(g_cinfo[side], g_src[side]);
        seedSrc(g_srcNested, side, 9, 777);
        seedCinfo(g_cinfoNested, g_srcNested);
        g_curCinfo = g_cinfo[side];
        g_curSrc = g_src[side];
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

void runBufferFillInputBuffer(dt::Ctx& c, void* fn[2]) {
    auto invoke = [&](int side) {
        using Fn = uint8_t (*)(void*);
        g_inClaim = true;
        uint8_t r = reinterpret_cast<Fn>(fn[side])(
            g_cinfo[side]);
        g_inClaim = false;
        out("kembali=" + num(r));
        dumpState();
    };
    auto call = [&](int side, int32_t offset,
                    int64_t nextOff = 5,
                    uint64_t bytesIn = 12345,
                    bool nextNull = false,
                    bool galleryNull = false) {
        seedSrc(g_src[side], side, nextOff, bytesIn,
                nextNull);
        seedCinfo(g_cinfo[side], g_src[side]);
        seedFront(galleryNull ? nullptr
                              : g_gallery[side]);
        *g_offset[side] = offset;
        g_curCinfo = g_cinfo[side];
        g_curSrc = g_src[side];
        invoke(side);
    };
    // Panggilan ulang fabrikasi yang sama persis
    // (tanpa seed ulang): offset maju + mutasi
    // perekam terlihat.
    auto callSame = [&](int side) { invoke(side); };
    // Dasar: memcpy len tetap 0x32000 dari
    // galeri+offset, next/bytes ditimpa
    // jpegBuffer/0x32000, offset maju 0x32000 per
    // panggilan, kembali 1 selalu. Nilai awal
    // next/bytes tidak dibaca.
    script(c,
           {"memcpy[sink](dst=JPEG-BUF,src=GAL+0,"
            "len=204800,",
            "src=GAL+204800,",
            "src=GAL+1,", "src=GAL+-5,",
            "kembali=1",
            "state memcpy=4 offset=204795",
            "aktif[nextOff=0 bytes=204800"},
           {}, "w149 fill dasar", [&](int side) {
               call(side, 0);
               callSame(side);
               call(side, 1);
               call(side, -5);
           });
    // Offset ekstrem: src diteruskan apa adanya
    // (perekam pola, memcpy asli tidak diklaim),
    // offset wrap int32 persis.
    script(c,
           {"src=GAL+2147483647,",
            "state memcpy=1 offset=-2147278849",
            "src=GAL+-2147483648,",
            "offset=-2147278848",
            "src=GAL+-204800,",
            "offset=0",
            "kembali=1"},
           {}, "w149 fill offset ekstrem",
           [&](int side) {
               call(side, INT32_MAX);
               call(side, INT32_MIN);
               call(side, -204800);
           });
    // next awal null / bytes ekstrem tidak dibaca
    // badan: keduanya ditimpa store.
    script(c,
           {"kembali=1",
            "state memcpy=2 offset=204800",
            "aktif[nextOff=0 bytes=204800"},
           {}, "w149 fill next awal null",
           [&](int side) {
               call(side, 0, 0, UINT64_MAX, true);
               call(side, 0, 0x32000, 0);
           });
    // Galeri null: src = offset itu sendiri ke
    // perekam (memcpy asli crash, tidak diklaim),
    // store + offset tetap jalan.
    script(c,
           {"src=NULL+123,",
            "galeri=NULL",
            "state memcpy=1 offset=204923",
            "aktif[nextOff=0 bytes=204800",
            "kembali=1"},
           {}, "w149 fill galeri null",
           [&](int side) {
               call(side, 123, 5, 12345, false, true);
           });
    // Mutasi 11 di memcpy pertama: offset diganti
    // 777 lalu ditimpa store old+0x32000;
    // panggilan kedua srcOff=204800, bukan 777.
    script(c,
           {"mutasi(mode=11)",
            "src=GAL+0,", "src=GAL+204800,",
            "state memcpy=2 offset=409600"},
           {"src=GAL+777", "offset=777"},
           "w149 fill mutasi offset",
           [&](int side) {
               g_pre.mutateMode = 11;
               call(side, 0);
               callSame(side);
           });
    // Mutasi 12: next/bytes diganti di dalam sink
    // lalu ditimpa store badan sesudah sink
    // (urutan sink->store).
    script(c,
           {"mutasi(mode=12)",
            "state memcpy=1 offset=204800",
            "aktif[nextOff=0 bytes=204800"},
           {"nextOff=7", "bytes=999"},
           "w149 fill mutasi next-bytes",
           [&](int side) {
               g_pre.mutateMode = 12;
               call(side, 0);
           });
    // Mutasi 13 di memcpy pertama: galeri ditukar
    // ke GAL2; panggilan kedua menyalin dari GAL2
    // pada offset maju.
    script(c,
           {"mutasi(mode=13)",
            "src=GAL+0,", "src=GAL2+204800,",
            "galeri=GAL2",
            "state memcpy=2 offset=409600"},
           {}, "w149 fill mutasi galeri",
           [&](int side) {
               g_pre.mutateMode = 13;
               call(side, 0);
               callSame(side);
           });
    // Mutasi 18 di memcpy pertama: byte buffer
    // diganti sesudah salin prefiks; panggilan
    // kedua menyalin ulang prefiks galeri.
    script(c,
           {"mutasi(mode=18)",
            "src=GAL+0,", "src=GAL+204800,",
            "state memcpy=2 offset=409600"},
           {}, "w149 fill mutasi buffer",
           [&](int side) {
               g_pre.mutateMode = 18;
               call(side, 0);
               callSame(side);
           });
    // Mutasi 15 di memcpy pertama: cinfo->src
    // ditukar ke nested; store masuk nested, src
    // luar mempertahankan nilai awal.
    script(c,
           {"mutasi(mode=15)",
            "src=SRC-NESTED",
            "nested[nextOff=0 bytes=204800",
            "luar[nextOff=6 bytes=100",
            "state memcpy=1 offset=204800"},
           {}, "w149 fill mutasi src",
           [&](int side) {
               g_pre.mutateMode = 15;
               call(side, 0, 6, 100);
           });
    // Mutasi 16 di memcpy pertama: byte cinfo
    // diganti, store src tetap persis.
    script(c,
           {"mutasi(mode=16)",
            "state memcpy=1 offset=204800",
            "aktif[nextOff=0 bytes=204800"},
           {}, "w149 fill mutasi cinfo",
           [&](int side) {
               g_pre.mutateMode = 16;
               call(side, 0);
           });
    // Mutasi 17 di memcpy pertama: slot callback
    // src diganti, store next/bytes tetap.
    script(c,
           {"mutasi(mode=17)",
            "state memcpy=1 offset=204800",
            "aktif[nextOff=0 bytes=204800"},
           {}, "w149 fill mutasi callback",
           [&](int side) {
               g_pre.mutateMode = 17;
               call(side, 0);
           });
    // Mutasi 14 reentransi di memcpy pertama:
    // bersarang penuh (memcpy srcOff sama +
    // store nested + offset maju) sebelum store
    // luar; offset akhir 204800, bukan 409600,
    // karena store luar menimpa kemajuan nested.
    script(c,
           {"mutasi(mode=14)",
            "bersarang-kembali=1",
            "reentransi-selesai",
            "kembali=1",
            "nested[nextOff=0 bytes=204800",
            "luar[nextOff=0 bytes=204800",
            "state memcpy=2 offset=204800"},
           {"offset=409600"},
           "w149 fill reentransi",
           [&](int side) {
               g_pre.mutateMode = 14;
               call(side, 0);
           });
}

} // namespace wave149

// ------------------------------------------------------------- case
DT_TEST(wave149, w149_buffer_fill_input_buffer,
        "_Z21BufferFillInputBufferP22jpeg_decompress_struct") {
    using namespace wave149;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runBufferFillInputBuffer(c, fn);
}
