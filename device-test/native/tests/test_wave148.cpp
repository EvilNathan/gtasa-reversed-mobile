// Differential A/B wave 148: audit ulang sisa
// sesudah wave147 menilai ulang kandidat bernama
// wave147 per sink/state dan jujur --
// HDFillInputBuffer (104, TU asal jpeg/jpeg.cpp,
// rev source/library/jpeg/L07Jpeg.cpp) = 1
// simbol, 104 byte, 1 badan, 1 case. HEAD
// 73903f1 (wave147), verified 12.636/18.265
// (69,18%), cases 15.329.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.335 baris / 1.311 nama
// unik / 890.564 byte, semuanya `reversed`;
// sesudah file ini 1.334 / 1.310 / 890.460,
// cases 15.329 -> 15.330. Rekonsiliasi: klaim
// DT_TEST menutup 16.930 baris (12.636 verified
// + 4.294 reversed menunggu lulus perangkat);
// sesudah file ini 16.931 (12.636 + 4.295).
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
// Penilaian ulang HDFillInputBuffer (kandidat
// wave147): perekam prefiks wave146/147 menjawab
// soal transfer 0x32000 -- badan hanya meneruskan
// pointer jpegBuffer + len tetap 0x32000 ke sink
// dan membaca hasil int32-nya; perekam mencatat
// handle/len persis dan hanya mengisi/membaca
// prefiks min(preset,0x400), jadi byte jpegBuffer
// di luar prefiks 0x400 dan isi seberang sink
// (CFileMgr::Read_old sungguhan) tidak diklaim.
// Bukti penugasan callback literal dicari ulang
// dan TIDAK ditemukan, dinyatakan apa adanya:
// orig tidak punya relokasi GLOB_DAT/RELATIVE
// untuk HDFillInputBuffer (beda HDEmptyOutput
// Buffer 0x84E8F0 / HDTermDestination 0x84C1E8 /
// InitDestination 0x851728 / InitSource 0x84D330 /
// TermSource 0x84ED00), tidak ada pola adrp+add
// membentuk 0x573D68 di seluruh disasm, dan rev
// L07Jpeg.cpp tidak pernah memasang
// src.fill_input_buffer = HDFillInputBuffer
// (yang dipasang hanya BufferFillInputBuffer di
// JPegDecompressToVramFromBuffer; tidak ada
// padanan HD untuk dekompresi dari file, beda
// JPegCompressScreenToFile yang memasang callback
// HD dest). Jadi klaim ini BUKAN klaim penugasan/
// pemasangan callback: yang diklaim hanya badan
// daunnya, dipanggil literal langsung di case
// ini, seluruhnya teramati persis di sink perekam
// GOT kedua DSO + fabrikasi cinfo/src per sisi +
// global jpegBuffer/jpegFileHandle di-seed
// in-place per sisi. Bukan controller/wrapper
// jpeg: badan bukan orkestrasi dekompresi, hanya
// isi ulang buffer sumber berbentuk callback
// fill_input_buffer (slot src+0x18) yang di orig
// maupun rev tampak tak terpasang (ekspor dynsym
// GLOBAL tetap ada). Isi badan: bytes =
// CFileMgr::Read_old(jpegFileHandle, jpegBuffer,
// 0x32000); bytes < 1 -> kembali 0, src tidak
// disentuh; selain itu src->next_input_byte =
// jpegBuffer, src->bytes_in_buffer = (size_t)
// bytes (hasil di atas 0x32000 diterima apa
// adanya, quirk), kembali 1. Nilai awal next/
// bytes tidak dibaca badan (hanya ditimpa pada
// cabang sukses, dipertahankan pada cabang
// gagal; next null diskrip), field src lain
// (lima slot callback) dan byte cinfo selain src
// tidak disentuh badan (sentinel + hash fabrikasi
// di oracle). Tanpa cek null cinfo/src (quirk:
// Read_old tetap jalan; cabang gagal kembali 0
// tanpa crash, cabang sukses crash saat src
// dibaca -- tidak diskrip).
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// L07Jpeg.cpp: badan 0x5C byte, setara):
// orig 0x573D68: ldr x8,[0xC87BB0]
// (jpegFileHandle), x20=0xC55BA8 (jpegBuffer),
// w2=0x32000, bl PLT CFileMgr::Read_old
// (JUMP_SLOT 0x843B28, _ZN8CFileMgr8Read_oldEyPci);
// cmp w0,#1, b.lt -> w0=0 ret; ldr x8,[x19,#0x28]
// (src), sxtw x9,w0, w0=1, str x20,[x8] (next),
// ldr x8,[x19,#0x28] lagi, str x9,[x8,#8]
// (bytes), ret. Rev urutan sink/cabang/store
// sama modulo relokasi .bss (jpegBuffer
// _ZL10jpegBuffer, jpegFileHandle
// _ZL14jpegFileHandle, keduanya definisi tunggal
// di source), nama sink rev
// _ZN8CFileMgr8Read_oldEmPci (uint64 = unsigned
// long di deklarasi L07Jpeg.h vs unsigned long
// long orig; kedua nama dicoba di kedua DSO),
// ekstensi bytes rev zero-extend w9 (orig sxtw;
// identik pada wilayah terdefinisi bytes >= 1
// karena w0 positif di cabang store), dan
// pasangan store rev digabung stp next+bytes
// sesudah satu load src (orig load src dua kali;
// tanpa panggilan di antara store, beda hanya
// teramati pada alias src == &cinfo->src --
// dinyatakan unchecked di bawah, bukan divergensi
// wilayah terdefinisi fabrikasi biasa). Tanpa
// divergensi terbukti, tanpa fix source. Sink GOT
// diganti perekam kedua DSO (rev dicoba nama rev_
// + nama polos, semua slot bernama itu dipatch
// dan dipulihkan sesudah case, kode lain pemakai
// slot tidak jalan selama case; kode test sendiri
// tidak memakai CFileMgr::Read_old selama case;
// setup gagal eksplisit bila slot/global rev
// hilang atau fn orig bukan base+alamat ledger
// persis). Global orig di-seed in-place
// base+0xC55BA8 (prefiks 0x400 dari jpegBuffer
// 0x32000) dan base+0xC87BB0 (handle), rev via
// revNamedFn rev__ZL10jpegBuffer /
// rev__ZL14jpegFileHandle (preseden wave143/146/
// 147); prefiks + handle disimpan dan dipulihkan
// utuh sesudah case. Asimetri dinyatakan: alamat
// storage global + fabrikasi cinfo/src berbeda
// antar sisi secara inheren, perekam hanya
// mencatat tag JPEG-BUF + handle/len/preset +
// hash isi prefiks persis. Oracle log+state
// persis + model-check hadir/absen per skrip.
// Preset hasil Read_old antrean per skrip,
// ditangkap perekam saat masuk sebelum mutasi
// (preset luar tidak digeser panggilan bersarang;
// preset itulah yang dibaca badan sebagai bytes).
// Perekam mensimulasikan isi sink secara terbatas
// dan dinyatakan: preset > 0 mengisi prefiks
// min(preset,0x400) pola deterministik dari
// preset (byte di luar prefiks tetap seed,
// tidak diklaim), preset < 1 tidak mengisi.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip, semua di Read_old
// pertama sesudah pengisian prefiks, panggilan
// kedua memakai fabrikasi yang sama tanpa seed
// ulang): 11 handle global diganti (panggilan
// kedua membaca handle baru); 12 src next/bytes
// diganti di dalam Read_old (next=+7, bytes=999)
// lalu ditimpa store badan pada cabang sukses
// (next=0, bytes=preset -- bukti urutan
// sink->store) dan dipertahankan apa adanya pada
// cabang gagal preset 0 (store dilewati); 13 byte
// awal jpegBuffer diganti "MUT!" sesudah pengisian
// prefiks (hash buffer berubah); 15 cinfo->src
// ditukar ke src nested (store badan masuk
// nested, src luar mempertahankan nilai awalnya);
// 16 byte cinfo[0] diganti di dalam Read_old (hash
// cinfo berubah, store src tetap); 17 slot
// callback src+0x18 diganti di dalam Read_old
// (hash src berubah, store next/bytes tetap);
// 14 reentransi klaim di Read_old pertama
// (bersarang penuh dengan src nested sebelum
// store luar, preset luar yang ditangkap saat
// masuk tetap jadi bytes luar). Jadwal/reload
// lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// HDSkipInputData 16 (forwarding gate Seek +
// handle global; penugasan literalnya juga tidak
// ditemukan, dan badannya gate murni),
// JPegCompressScreenToFile 120 / ToBuffer 128
// (direct-bl JPegCompressScreen se-TU),
// JPegDecompressToVramFromBuffer 164 (direct-bl
// JPegDecompressToRaster + memcpy 0x32000 +
// global FrontEndMenuManager), PluginAttach 184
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
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal),
// NvCreateTextureFromHHDDSImage 432 (mahal),
// Models tersisa 20 baris jangan paksa, kantong
// kecil sisa (gate/skeleton/dtor D0 4-112 byte,
// CCheat 8-byte, Rs* stub, RenderQueue/
// CFileLoader/Interior SetupPeds-UpdatePeds 132
// direct-bl), dan sisa daftar hindari
// wave39-147 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper selain badan daun HD
// wave146-148 ini, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close,
// RQ draw/texture-target-shader/rqInit/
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
// kantong wave92-147 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.334
// ala wave92/111/114/117-148; HDSkipInputData 16
// tetap gate forwarding walau saudara HD tuntas,
// SetRenderModeForShadowType 148 /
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
// Unchecked: cinfo/src null (Read_old jalan;
// cabang gagal kembali 0, cabang sukses orig+rev
// sama-sama crash -- tidak diskrip), alias
// src == &cinfo->src (load src orig dua kali vs
// stp rev -- tidak diskrip), isi jpegBuffer di
// luar prefiks ter-seed/terisi 0x400 dan isi
// seberang sink tidak diklaim (perekam membatasi
// pengisian prefiks), penugasan/pemasangan
// callback fill_input_buffer tidak diklaim
// (tidak ditemukan di orig maupun rev), slot
// GOT/global rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w148_hd_fill_input_buffer
//     _Z17HDFillInputBufferP22jpeg_decompress_struct
//     0x573D68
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

namespace wave148 {

constexpr size_t kCinfoSize = 0x100;
constexpr size_t kSrcSize = 0x40;
constexpr size_t kSeedSize = 0x400;
constexpr size_t kSrcOff = 0x28; // cinfo->src
constexpr uint64_t kHandleDefault = 0x1122334455667788ull;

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
    return hex64(h);
}

alignas(8) static unsigned char g_cinfo[2][kCinfoSize];
alignas(8) static unsigned char g_src[2][kSrcSize];
alignas(8) static unsigned char g_cinfoNested[kCinfoSize];
alignas(8) static unsigned char g_srcNested[kSrcSize];
unsigned char* g_buf[2] = {nullptr, nullptr};
uint64_t* g_handle[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};
unsigned char* g_curCinfo = nullptr;
unsigned char* g_curSrc = nullptr;

struct Preset {
    // Antrean hasil CFileMgr::Read_old (int32
    // bytes; dibaca badan untuk cabang + store).
    std::vector<int32_t> readQueue;
    size_t readIdx = 0;
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_readCount = 0;

void seedBuffer(int side) {
    for (size_t i = 0; i < kSeedSize; ++i)
        g_buf[side][i] =
            (unsigned char)((i * 37 + 11) & 0xFF);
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
    // Hash cinfo di luar field src: sentinel
    // fabrikasi harus utuh kecuali mutasi 16.
    std::string cinfoHash =
        hashBytes(cinfo, kSrcOff) + "/" +
        hashBytes(cinfo + kSrcOff + 8,
                  kCinfoSize - kSrcOff - 8);
    out("state read=" + num(g_readCount) +
        " handle=0x" + hex64(*g_handle[g_side]) +
        " src=" + srcTag(src) +
        " aktif[" + srcFields(src) + "]" +
        " luar[" + srcFields(g_src[g_side]) + "]" +
        " nested[" + srcFields(g_srcNested) + "]" +
        " cinfoHash=" + cinfoHash +
        " bufHash=" + hashBytes(g_buf[g_side],
                                kSeedSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-17. Preset ditangkap saat masuk,
// sebelum mutasi.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11: // handle global diganti
        *g_handle[g_side] = 0xDEAD000000000001ull;
        break;
    case 12: { // next/bytes diganti di dalam Read_old
        unsigned char* next = g_buf[g_side] + 7;
        uint64_t bytesIn = 999;
        std::memcpy(g_curSrc, &next, sizeof next);
        std::memcpy(g_curSrc + 0x08, &bytesIn,
                    sizeof bytesIn);
        break;
    }
    case 13: // byte awal jpegBuffer diganti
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
int32_t rec_read(uint64_t file, char* buf, int32_t len) {
    ++g_readCount;
    int32_t preset = g_pre.readIdx < g_pre.readQueue.size()
                         ? g_pre.readQueue[g_pre.readIdx++]
                         : 0;
    bool isBuf =
        buf == reinterpret_cast<char*>(g_buf[g_side]);
    // Isi sink disimulasikan terbatas: preset > 0
    // mengisi prefiks min(preset,0x400) pola
    // deterministik dari preset; di luar prefiks
    // tidak diklaim. preset < 1 tidak mengisi.
    std::string isi = "-";
    std::string isiHash = "-";
    if (isBuf && preset > 0) {
        size_t cap = (size_t)preset < kSeedSize
                         ? (size_t)preset
                         : kSeedSize;
        for (size_t i = 0; i < cap; ++i)
            g_buf[g_side][i] = (unsigned char)(
                (i * 31 + (size_t)preset * 7) & 0xFF);
        isiHash = hashBytes(g_buf[g_side], cap);
        size_t esc = cap < 32 ? cap : 32;
        isi = escapeBytes(g_buf[g_side], esc);
    }
    out("Read_old[sink](file=0x" + hex64(file) +
        ",buf=" + (isBuf ? "JPEG-BUF" : "asing") +
        ",len=" + num(len) +
        ",preset=" + num(preset) +
        ",isi=" + isi +
        ",isiHash=" + isiHash + ")");
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(13);
    maybeMutate(15);
    maybeMutate(16);
    maybeMutate(17);
    maybeMutate(14);
    return preset;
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
    // Prefiks jpegBuffer + handle kedua sisi
    // disimpan/dipulihkan utuh.
    unsigned char savedBuf[2][kSeedSize];
    uint64_t savedHandle[2] = {0, 0};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_buf[i], savedBuf[i],
                            kSeedSize);
                *g_handle[i] = savedHandle[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled =
        "_Z17HDFillInputBufferP22jpeg_decompress_struct";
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
                  base + 0x573D68u;
    c.check(ok, "w148 orig HDFillInputBuffer alamat ledger");
    if (!ok) return false;
    g_buf[0] =
        reinterpret_cast<unsigned char*>(base + 0xC55BA8);
    g_handle[0] =
        reinterpret_cast<uint64_t*>(base + 0xC87BB0);
    g_buf[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZL10jpegBuffer"));
    g_handle[1] = static_cast<uint64_t*>(
        c.revNamedFn("rev__ZL14jpegFileHandle"));
    ok = g_buf[1] && g_handle[1];
    c.check(ok, "w148 global rev jpegBuffer/jpegFileHandle");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedBuf[i], g_buf[i], kSeedSize);
        s.savedHandle[i] = *g_handle[i];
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
    // Nama sink beda antar sisi (unsigned long long
    // orig Ey, unsigned long rev Em); kedua nama
    // dicoba di kedua DSO.
    patchBoth({"_ZN8CFileMgr8Read_oldEyPci",
               "_ZN8CFileMgr8Read_oldEmPci"},
              reinterpret_cast<void*>(&rec_read),
              "w148 slot GOT CFileMgr::Read_old");
    c.check(ok, "w148 GOT patch hd-fill-input-buffer");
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
        g_readCount = 0;
        seedBuffer(side);
        *g_handle[side] = kHandleDefault;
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

void runHdFillInputBuffer(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, int64_t offset,
                    uint64_t bytesIn,
                    uint64_t handle = kHandleDefault,
                    bool nextNull = false) {
        seedSrc(g_src[side], side, offset, bytesIn,
                nextNull);
        seedCinfo(g_cinfo[side], g_src[side]);
        *g_handle[side] = handle;
        g_curCinfo = g_cinfo[side];
        g_curSrc = g_src[side];
        using Fn = uint8_t (*)(void*);
        uint8_t r = reinterpret_cast<Fn>(fn[side])(
            g_cinfo[side]);
        out("kembali=" + num(r));
        dumpState();
    };
    // Panggilan ulang fabrikasi yang sama persis
    // (tanpa seed ulang): mutasi perekam terlihat.
    auto callSame = [&](int side) {
        using Fn = uint8_t (*)(void*);
        uint8_t r = reinterpret_cast<Fn>(fn[side])(
            g_cinfo[side]);
        out("kembali=" + num(r));
        dumpState();
    };
    // Dasar sukses: Read_old len tetap 0x32000,
    // bytes preset jadi bytes_in_buffer persis
    // termasuk di atas ukuran buffer (quirk) dan
    // INT32_MAX, next ditimpa jpegBuffer, kembali
    // 1. Nilai awal next/bytes tidak dibaca.
    script(c,
           {"Read_old[sink](file=0x1122334455667788,"
            "buf=JPEG-BUF,len=204800,preset=1,",
            "preset=204800,", "preset=204801,",
            "preset=2147483647,",
            "kembali=1",
            "state read=4",
            "aktif[nextOff=0 bytes=2147483647"},
           {}, "w148 fill dasar sukses", [&](int side) {
               g_pre.readQueue = {1, 0x32000, 0x32001,
                                  INT32_MAX};
               call(side, 5, 12345);
               call(side, 0, 0);
               call(side, -5, UINT64_MAX);
               call(side, 0x32000, 1);
           });
    // Dasar gagal: preset < 1 (0, negatif,
    // INT32_MIN) kembali 0 dan src dipertahankan
    // apa adanya, buffer tidak diisi perekam.
    script(c,
           {"preset=0,isi=-,isiHash=-)",
            "preset=-1,", "preset=-2147483648,",
            "kembali=0",
            "state read=3",
            "aktif[nextOff=5 bytes=12345"},
           {"kembali=1"},
           "w148 fill dasar gagal", [&](int side) {
               g_pre.readQueue = {0, -1, INT32_MIN};
               call(side, 5, 12345);
               call(side, 5, 12345);
               call(side, 5, 12345);
           });
    // next awal null tidak dibaca badan: cabang
    // sukses menimpanya, cabang gagal
    // mempertahankannya.
    script(c,
           {"preset=42,", "kembali=1",
            "aktif[nextOff=0 bytes=42",
            "preset=0,", "kembali=0",
            "aktif[nextOff=null bytes=42",
            "state read=2"},
           {},
           "w148 fill next awal null",
           [&](int side) {
               g_pre.readQueue = {42, 0};
               call(side, 0, 42, kHandleDefault,
                    true);
               call(side, 0, 42, kHandleDefault,
                    true);
           });
    // Handle diteruskan apa adanya termasuk 0 dan
    // bit atas penuh.
    script(c,
           {"file=0x0000000000000000",
            "file=0x0000000000000001",
            "file=0xffffffffffffffff",
            "file=0x8000000000000000",
            "state read=4"},
           {}, "w148 fill handle", [&](int side) {
               g_pre.readQueue = {1, 1, 1, 1};
               call(side, 4, 9, 0);
               call(side, 4, 9, 1);
               call(side, 4, 9, UINT64_MAX);
               call(side, 4, 9,
                    0x8000000000000000ull);
           });
    // Mutasi 11 di Read_old pertama: handle global
    // diganti, panggilan kedua memakainya.
    script(c,
           {"mutasi(mode=11)",
            "file=0xdead000000000001",
            "state read=2",
            "aktif[nextOff=0 bytes=20"},
           {}, "w148 fill mutasi handle",
           [&](int side) {
               g_pre.readQueue = {10, 20};
               g_pre.mutateMode = 11;
               call(side, 6, 100);
               callSame(side);
           });
    // Mutasi 12 cabang sukses: next/bytes diganti
    // di dalam sink lalu ditimpa store badan
    // sesudah sink (urutan sink->store).
    script(c,
           {"mutasi(mode=12)",
            "state read=1",
            "aktif[nextOff=0 bytes=10"},
           {"nextOff=7", "bytes=999"},
           "w148 fill mutasi next-bytes sukses",
           [&](int side) {
               g_pre.readQueue = {10};
               g_pre.mutateMode = 12;
               call(side, 6, 100);
           });
    // Mutasi 12 cabang gagal preset 0: store
    // dilewati, nilai mutasi dipertahankan persis,
    // kembali 0.
    script(c,
           {"mutasi(mode=12)",
            "kembali=0",
            "state read=1",
            "aktif[nextOff=7 bytes=999"},
           {"kembali=1"},
           "w148 fill mutasi next-bytes gagal",
           [&](int side) {
               g_pre.readQueue = {0};
               g_pre.mutateMode = 12;
               call(side, 6, 100);
           });
    // Mutasi 13 di Read_old pertama: byte buffer
    // diganti sesudah pengisian prefiks; panggilan
    // kedua mengisi ulang prefiks pola preset-nya.
    script(c,
           {"mutasi(mode=13)",
            "preset=10,", "preset=20,",
            "state read=2",
            "aktif[nextOff=0 bytes=20"},
           {}, "w148 fill mutasi buffer",
           [&](int side) {
               g_pre.readQueue = {10, 20};
               g_pre.mutateMode = 13;
               call(side, 4, 100);
               callSame(side);
           });
    // Mutasi 15 di Read_old pertama: cinfo->src
    // ditukar ke nested; store masuk nested, src
    // luar mempertahankan nilai awal.
    script(c,
           {"mutasi(mode=15)",
            "src=SRC-NESTED",
            "nested[nextOff=0 bytes=10",
            "luar[nextOff=6 bytes=100",
            "state read=1"},
           {}, "w148 fill mutasi src",
           [&](int side) {
               g_pre.readQueue = {10};
               g_pre.mutateMode = 15;
               call(side, 6, 100);
           });
    // Mutasi 16 di Read_old pertama: byte cinfo
    // diganti, store src tetap persis.
    script(c,
           {"mutasi(mode=16)",
            "state read=1",
            "aktif[nextOff=0 bytes=10"},
           {}, "w148 fill mutasi cinfo",
           [&](int side) {
               g_pre.readQueue = {10};
               g_pre.mutateMode = 16;
               call(side, 6, 100);
           });
    // Mutasi 17 di Read_old pertama: slot callback
    // src diganti, store next/bytes tetap.
    script(c,
           {"mutasi(mode=17)",
            "state read=1",
            "aktif[nextOff=0 bytes=10"},
           {}, "w148 fill mutasi callback",
           [&](int side) {
               g_pre.readQueue = {10};
               g_pre.mutateMode = 17;
               call(side, 6, 100);
           });
    // Mutasi 14 reentransi di Read_old pertama:
    // bersarang penuh (Read_old + store nested
    // bytes=3) sebelum store luar; preset luar
    // yang ditangkap saat masuk tetap bytes=100.
    script(c,
           {"mutasi(mode=14)",
            "bersarang-kembali=1",
            "reentransi-selesai",
            "kembali=1",
            "nested[nextOff=0 bytes=3",
            "luar[nextOff=0 bytes=100",
            "state read=2"},
           {}, "w148 fill reentransi",
           [&](int side) {
               g_pre.readQueue = {100, 3};
               g_pre.mutateMode = 14;
               call(side, 6, 100);
           });
    // Dua panggilan fabrikasi sama: sukses lalu
    // gagal mempertahankan hasil sukses pertama.
    script(c,
           {"preset=50,", "kembali=1",
            "preset=0,", "kembali=0",
            "state read=2",
            "aktif[nextOff=0 bytes=50"},
           {}, "w148 fill dua panggilan",
           [&](int side) {
               g_pre.readQueue = {50, 0};
               call(side, 10, 3);
               callSame(side);
           });
}

} // namespace wave148

// ------------------------------------------------------------- case
DT_TEST(wave148, w148_hd_fill_input_buffer,
        "_Z17HDFillInputBufferP22jpeg_decompress_struct") {
    using namespace wave148;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runHdFillInputBuffer(c, fn);
}
